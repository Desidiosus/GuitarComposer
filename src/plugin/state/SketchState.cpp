// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/SketchState.h"

#include "engine/guitar/shapes/Shape.h"
#include "engine/sketch/Repeat.h"
#include "engine/sketch/SketchChord.h"
#include "engine/text/Number.h"
#include "engine/theory/Tokens.h"
#include "engine/theory/chords/ChordTones.h"
#include "engine/theory/pitch/Interval.h"
#include "plugin/state/StateValues.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <ranges>
#include <set>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{
namespace
{

namespace sketchIds = ids::sketch;

constexpr std::int32_t kHexBase = 16;

constexpr Names<sketch::SectionRole, 9> kRoleNames{{
    {sketch::SectionRole::Intro, "intro"},
    {sketch::SectionRole::Verse, "verse"},
    {sketch::SectionRole::PreChorus, "preChorus"},
    {sketch::SectionRole::Chorus, "chorus"},
    {sketch::SectionRole::Bridge, "bridge"},
    {sketch::SectionRole::Break, "break"},
    {sketch::SectionRole::Solo, "solo"},
    {sketch::SectionRole::Interlude, "interlude"},
    {sketch::SectionRole::Outro, "outro"},
}};

constexpr std::size_t kDoubleTextCapacity = 32;

juce::String doubleText(const double value)
{
    std::array<char, kDoubleTextCapacity> buffer{};
    const auto end = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value).ptr;
    return {buffer.data(), static_cast<std::size_t>(end - buffer.data())};
}

std::optional<double> doubleFrom(const juce::var& value)
{
    return text::parseNumber<double>(value.toString().toStdString());
}

std::optional<std::size_t> countFrom(const juce::var& value)
{
    const auto number = integerFrom(value);
    if (!number || *number < 0)
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(*number);
}

std::optional<std::set<std::int32_t>> passesFrom(const juce::var& value)
{
    const auto passes = integersFrom(value);
    return passes ? std::optional(std::set(passes->begin(), passes->end())) : std::nullopt;
}

juce::String intervalsText(const theory::Chord& chord)
{
    return spaceJoined(chord.formula() |
                       std::views::transform([](const theory::Interval& interval) { return interval.token(); }));
}

std::optional<theory::Note> noteFrom(const juce::var& value)
{
    const auto note = theory::parseNote(value.toString().toStdString());
    return note ? std::optional(*note) : std::nullopt;
}

std::optional<std::vector<theory::Interval>> intervalsFrom(const juce::var& value)
{
    auto intervals = theory::parseTokens<theory::Interval>(value.toString().toStdString(), " ", theory::parseInterval);
    if (!intervals || intervals->empty())
    {
        return std::nullopt;
    }
    return *std::move(intervals);
}

juce::ValueTree chordNameTree(const theory::Chord& name)
{
    juce::ValueTree tree(sketchIds::kChordName);
    tree.setProperty(sketchIds::kRoot, juce::String(theory::formatNote(name.root())), nullptr);
    tree.setProperty(sketchIds::kIntervals, intervalsText(name), nullptr);
    if (const auto bass = name.bass())
    {
        tree.setProperty(sketchIds::kBass, juce::String(theory::formatNote(*bass)), nullptr);
    }
    return tree;
}

std::optional<theory::Chord> restoreChordName(const juce::ValueTree& saved)
{
    const auto root = noteFrom(saved.getProperty(sketchIds::kRoot));
    auto intervals = intervalsFrom(saved.getProperty(sketchIds::kIntervals));
    const auto bass = noteFrom(saved.getProperty(sketchIds::kBass));
    if (!root || !intervals || (saved.hasProperty(sketchIds::kBass) && !bass))
    {
        return std::nullopt;
    }
    return theory::Chord(*root, *std::move(intervals), bass);
}

juce::ValueTree chordTree(const sketch::SketchChord& chord)
{
    juce::ValueTree tree(sketchIds::kChord);
    tree.setProperty(sketchIds::kNotes, spaceJoined(chord.midiNotes), nullptr);
    if (chord.shape)
    {
        tree.setProperty(sketchIds::kShape, juce::String(guitar::formatShape(*chord.shape)), nullptr);
    }
    if (chord.name)
    {
        tree.appendChild(chordNameTree(*chord.name), nullptr);
    }
    return tree;
}

std::optional<sketch::SketchChord> restoreChord(const juce::ValueTree& saved, const theory::Catalogue& catalogue)
{
    auto notes = integersFrom(saved.getProperty(sketchIds::kNotes));
    if (!notes)
    {
        return std::nullopt;
    }
    sketch::SketchChord chord{.midiNotes = *std::move(notes),
                              .shape =
                                  guitar::parseShape(saved.getProperty(sketchIds::kShape).toString().toStdString())};
    if (!sketch::hasPlayableNotes(chord))
    {
        return std::nullopt;
    }
    if (auto name = restoreChordName(saved.getChildWithName(sketchIds::kChordName));
        name && theory::agreesWithNotes(*name, chord.midiNotes, catalogue))
    {
        chord.name = std::move(name);
    }
    return chord;
}

template <typename Restore, typename... Context>
std::invoke_result_t<Restore, const juce::ValueTree&, const Context&...>
restoreChild(const juce::ValueTree& parent, const juce::Identifier& type, Restore restore, const Context&... context)
{
    const auto child = parent.getChildWithName(type);
    if (!child.isValid())
    {
        return std::nullopt;
    }
    return restore(child, context...);
}

juce::ValueTree slotTree(const sketch::ChordSlot& slot)
{
    juce::ValueTree tree(sketchIds::kSlot);
    tree.setProperty(sketchIds::kLength, doubleText(slot.lengthBeats), nullptr);
    if (slot.chord)
    {
        tree.appendChild(chordTree(*slot.chord), nullptr);
    }
    return tree;
}

std::optional<sketch::ChordSlot> restoreSlot(const juce::ValueTree& saved, const theory::Catalogue& catalogue)
{
    const auto length = doubleFrom(saved.getProperty(sketchIds::kLength));
    if (!length || !sketch::isValidSlotLength(*length))
    {
        return std::nullopt;
    }
    return sketch::ChordSlot{.chord = restoreChild(saved, sketchIds::kChord, restoreChord, catalogue),
                             .lengthBeats = *length};
}

juce::ValueTree meterTree(const analysis::Meter& meter)
{
    juce::ValueTree tree(sketchIds::kMeter);
    for (const auto& [startBeats, numerator, denominator] : meter.changes)
    {
        tree.appendChild(
            juce::ValueTree(sketchIds::kTimeSignature, {{.name = sketchIds::kStart, .value = doubleText(startBeats)},
                                                        {.name = sketchIds::kNumerator, .value = numerator},
                                                        {.name = sketchIds::kDenominator, .value = denominator}}),
            nullptr);
    }
    return tree;
}

std::optional<analysis::Meter> restoreMeter(const juce::ValueTree& saved)
{
    analysis::Meter meter;
    for (const auto& change : childrenOfType(saved, sketchIds::kTimeSignature))
    {
        const auto start = doubleFrom(change.getProperty(sketchIds::kStart));
        const auto numerator = integerFrom(change.getProperty(sketchIds::kNumerator));
        const auto denominator = integerFrom(change.getProperty(sketchIds::kDenominator));
        if (!start || !numerator || !denominator)
        {
            return std::nullopt;
        }
        meter.changes.push_back({.startBeats = *start, .numerator = *numerator, .denominator = *denominator});
    }
    return sketch::isValidSectionMeter(meter) ? std::optional(meter) : std::nullopt;
}

juce::ValueTree repeatTree(const sketch::Repeat& repeat)
{
    juce::ValueTree tree(sketchIds::kRepeat,
                         {{.name = sketchIds::kStart, .value = static_cast<std::int32_t>(repeat.startSlot)},
                          {.name = sketchIds::kBody, .value = static_cast<std::int32_t>(repeat.bodySlotCount)},
                          {.name = sketchIds::kPasses, .value = repeat.passCount}});
    for (const auto& [slotCount, passes] : repeat.endings)
    {
        tree.appendChild(juce::ValueTree(sketchIds::kEnding,
                                         {{.name = sketchIds::kSlots, .value = static_cast<std::int32_t>(slotCount)},
                                          {.name = sketchIds::kPasses, .value = spaceJoined(passes)}}),
                         nullptr);
    }
    return tree;
}

std::optional<sketch::Repeat> restoreRepeat(const juce::ValueTree& saved)
{
    const auto start = countFrom(saved.getProperty(sketchIds::kStart));
    const auto body = countFrom(saved.getProperty(sketchIds::kBody));
    const auto passCount = integerFrom(saved.getProperty(sketchIds::kPasses));
    if (!start || !body || !passCount)
    {
        return std::nullopt;
    }
    sketch::Repeat repeat{.startSlot = *start, .bodySlotCount = *body, .passCount = *passCount};
    for (const auto& ending : childrenOfType(saved, sketchIds::kEnding))
    {
        const auto slotCount = countFrom(ending.getProperty(sketchIds::kSlots));
        auto passes = passesFrom(ending.getProperty(sketchIds::kPasses));
        if (!slotCount || !passes)
        {
            return std::nullopt;
        }
        repeat.endings.push_back({.slotCount = *slotCount, .passes = *std::move(passes)});
    }
    return repeat;
}

struct RestoredSlots
{
    std::vector<sketch::ChordSlot> slots;
    std::optional<std::size_t> firstDropped;
};

RestoredSlots restoreSlots(const juce::ValueTree& section, const theory::Catalogue& catalogue)
{
    RestoredSlots restored;
    std::size_t savedIndex = 0;
    for (const auto& saved : childrenOfType(section, sketchIds::kSlot))
    {
        if (auto slot = savedIndex < sketch::kMaxSlotsPerSection ? restoreSlot(saved, catalogue) : std::nullopt)
        {
            restored.slots.push_back(*std::move(slot));
        }
        else if (!restored.firstDropped)
        {
            restored.firstDropped = savedIndex;
        }
        ++savedIndex;
    }
    return restored;
}

bool keepsItsChords(const sketch::Repeat& repeat, const RestoredSlots& restored)
{
    return sketch::fitsSection(repeat, restored.slots.size()) &&
           (!restored.firstDropped || *restored.firstDropped >= repeat.end());
}

std::vector<std::string> restoreMoods(const juce::ValueTree& section)
{
    std::vector<std::string> moods;
    for (const auto& mood : childrenOfType(section, sketchIds::kMood))
    {
        if (auto text = mood.getProperty(sketchIds::kText).toString().toStdString();
            !text.empty() && !std::ranges::contains(moods, text))
        {
            moods.push_back(std::move(text));
        }
    }
    return moods;
}

juce::ValueTree sectionTree(const sketch::Section& section)
{
    juce::ValueTree tree(sketchIds::kSection);
    tree.setProperty(sketchIds::kId, sectionIdText(section.id), nullptr);
    tree.setProperty(sketchIds::kName, juce::String(section.name), nullptr);
    if (section.role)
    {
        writeChoice(tree, sketchIds::kRole, kRoleNames, *section.role);
    }
    for (const auto& mood : section.moods)
    {
        tree.appendChild(juce::ValueTree(sketchIds::kMood, {{.name = sketchIds::kText, .value = juce::String(mood)}}),
                         nullptr);
    }
    if (section.meter)
    {
        tree.appendChild(meterTree(*section.meter), nullptr);
    }
    for (const auto& slot : section.slots)
    {
        tree.appendChild(slotTree(slot), nullptr);
    }
    if (section.repeat)
    {
        tree.appendChild(repeatTree(*section.repeat), nullptr);
    }
    return tree;
}

sketch::Section restoreSection(const juce::ValueTree& saved, const theory::Catalogue& catalogue)
{
    auto restored = restoreSlots(saved, catalogue);
    sketch::Section section{.name =
                                sketch::sectionNameFrom(saved.getProperty(sketchIds::kName).toString().toStdString()),
                            .role = findChoice(saved.getProperty(sketchIds::kRole), kRoleNames),
                            .moods = restoreMoods(saved)};
    section.meter = restoreChild(saved, sketchIds::kMeter, restoreMeter);
    if (auto repeat = restoreChild(saved, sketchIds::kRepeat, restoreRepeat);
        repeat && keepsItsChords(*repeat, restored))
    {
        section.repeat = *std::move(repeat);
    }
    section.slots = std::move(restored.slots);
    return section;
}

std::optional<theory::Scale> restoreScale(const juce::ValueTree& saved, const theory::Catalogue& catalogue)
{
    const auto tonic = noteFrom(saved.getProperty(sketchIds::kTonic));
    const auto* type = catalogue.scale(saved.getProperty(sketchIds::kType).toString().toStdString());
    if (!tonic || type == nullptr)
    {
        return std::nullopt;
    }
    return theory::Scale(*tonic, *type);
}

} // namespace

juce::String sectionIdText(const sketch::SectionId id)
{
    return {std::format("{:016x}", std::to_underlying(id))};
}

std::optional<sketch::SectionId> sectionIdFrom(const juce::var& value)
{
    const auto text = value.toString().toStdString();
    std::uint64_t id = 0;
    const auto* const end = text.data() + text.size();
    if (const auto [stop, error] = std::from_chars(text.data(), end, id, kHexBase);
        error != std::errc{} || stop != end || id == 0)
    {
        return std::nullopt;
    }
    return sketch::SectionId{id};
}

juce::ValueTree sketchTree(const sketch::Sketch& sketch)
{
    juce::ValueTree tree(sketchIds::kSketch);
    if (sketch.scale)
    {
        tree.appendChild(juce::ValueTree(sketchIds::kScale,
                                         {{.name = sketchIds::kTonic,
                                           .value = juce::String(theory::formatNote(sketch.scale->tonic()))},
                                          {.name = sketchIds::kType, .value = juce::String(sketch.scale->type().id)}}),
                         nullptr);
    }
    for (const auto& section : sketch.sections)
    {
        tree.appendChild(sectionTree(section), nullptr);
    }
    return tree;
}

sketch::Sketch restoreSketch(const juce::ValueTree& saved, const theory::Catalogue& catalogue)
{
    sketch::Sketch sketch{.sections = {}};
    sketch.scale = restoreChild(saved, sketchIds::kScale, restoreScale, catalogue);
    for (const auto& section : childrenOfType(saved, sketchIds::kSection) | std::views::take(sketch::kMaxSections))
    {
        auto restoredSection = restoreSection(section, catalogue);
        if (const auto id = sectionIdFrom(section.getProperty(sketchIds::kId));
            id && !std::ranges::contains(sketch.sections, *id, &sketch::Section::id))
        {
            restoredSection.id = *id;
        }
        if (restoredSection.name.empty())
        {
            restoredSection.name = sketch::newSectionName(sketch.sections);
        }
        sketch.sections.push_back(std::move(restoredSection));
    }
    if (sketch.sections.empty())
    {
        sketch.sections = sketch::Sketch{}.sections;
    }
    return sketch;
}

} // namespace guitarcomposer::plugin
