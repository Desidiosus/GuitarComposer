// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/SessionState.h"

#include "engine/analysis/NoteEvent.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/progression/Chord.h"
#include "engine/progression/Repeat.h"
#include "engine/session/Moods.h"
#include "engine/text/Number.h"
#include "engine/theory/Constants.h"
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
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{
namespace
{

namespace sessionIds = ids::session;

constexpr std::int32_t kHexBase = 16;

constexpr Names<session::SectionRole, 9> kRoleNames{{
    {session::SectionRole::Intro, "intro"},
    {session::SectionRole::Verse, "verse"},
    {session::SectionRole::PreChorus, "preChorus"},
    {session::SectionRole::Chorus, "chorus"},
    {session::SectionRole::Bridge, "bridge"},
    {session::SectionRole::Break, "break"},
    {session::SectionRole::Solo, "solo"},
    {session::SectionRole::Interlude, "interlude"},
    {session::SectionRole::Outro, "outro"},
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
    juce::ValueTree tree(sessionIds::kChordName);
    tree.setProperty(sessionIds::kRoot, juce::String(theory::formatNote(name.root())), nullptr);
    tree.setProperty(sessionIds::kIntervals, intervalsText(name), nullptr);
    if (const auto bass = name.bass())
    {
        tree.setProperty(sessionIds::kBass, juce::String(theory::formatNote(*bass)), nullptr);
    }
    return tree;
}

std::optional<theory::Chord> restoreChordName(const juce::ValueTree& saved)
{
    const auto root = noteFrom(saved.getProperty(sessionIds::kRoot));
    auto intervals = intervalsFrom(saved.getProperty(sessionIds::kIntervals));
    const auto bass = noteFrom(saved.getProperty(sessionIds::kBass));
    if (!root || !intervals || (saved.hasProperty(sessionIds::kBass) && !bass))
    {
        return std::nullopt;
    }
    return theory::Chord(*root, *std::move(intervals), bass);
}

juce::ValueTree chordTree(const progression::Chord& chord)
{
    juce::ValueTree tree(sessionIds::kChord);
    tree.setProperty(sessionIds::kNotes, spaceJoined(chord.midiNotes), nullptr);
    if (chord.shape)
    {
        tree.setProperty(sessionIds::kShape, juce::String(guitar::formatShape(*chord.shape)), nullptr);
    }
    if (chord.name)
    {
        tree.appendChild(chordNameTree(*chord.name), nullptr);
    }
    return tree;
}

std::optional<progression::Chord> restoreChord(const juce::ValueTree& saved, const theory::Catalogue& catalogue)
{
    auto notes = integersFrom(saved.getProperty(sessionIds::kNotes));
    if (!notes)
    {
        return std::nullopt;
    }
    progression::Chord chord{.midiNotes = *std::move(notes),
                             .shape =
                                 guitar::parseShape(saved.getProperty(sessionIds::kShape).toString().toStdString())};
    if (!progression::hasPlayableNotes(chord))
    {
        return std::nullopt;
    }
    if (auto name = restoreChordName(saved.getChildWithName(sessionIds::kChordName));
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

juce::ValueTree slotTree(const progression::ChordSlot& slot)
{
    juce::ValueTree tree(sessionIds::kSlot);
    tree.setProperty(sessionIds::kLength, doubleText(slot.lengthBeats), nullptr);
    if (slot.chord)
    {
        tree.appendChild(chordTree(*slot.chord), nullptr);
    }
    return tree;
}

std::optional<progression::ChordSlot> restoreSlot(const juce::ValueTree& saved, const theory::Catalogue& catalogue)
{
    const auto length = doubleFrom(saved.getProperty(sessionIds::kLength));
    if (!length || !progression::isValidSlotLength(*length))
    {
        return std::nullopt;
    }
    return progression::ChordSlot{.chord = restoreChild(saved, sessionIds::kChord, restoreChord, catalogue),
                                  .lengthBeats = *length};
}

juce::ValueTree meterTree(const theory::Meter& meter)
{
    juce::ValueTree tree(sessionIds::kMeter);
    for (const auto& [startBeats, numerator, denominator] : meter.changes)
    {
        tree.appendChild(
            juce::ValueTree(sessionIds::kTimeSignature, {{.name = sessionIds::kStart, .value = doubleText(startBeats)},
                                                         {.name = sessionIds::kNumerator, .value = numerator},
                                                         {.name = sessionIds::kDenominator, .value = denominator}}),
            nullptr);
    }
    return tree;
}

std::optional<theory::Meter> restoreMeter(const juce::ValueTree& saved)
{
    theory::Meter meter;
    for (const auto& change : childrenOfType(saved, sessionIds::kTimeSignature))
    {
        const auto start = doubleFrom(change.getProperty(sessionIds::kStart));
        const auto numerator = integerFrom(change.getProperty(sessionIds::kNumerator));
        const auto denominator = integerFrom(change.getProperty(sessionIds::kDenominator));
        if (!start || !numerator || !denominator)
        {
            return std::nullopt;
        }
        meter.changes.push_back({.startBeats = *start, .numerator = *numerator, .denominator = *denominator});
    }
    return theory::isValid(meter) ? std::optional(meter) : std::nullopt;
}

std::optional<theory::Meter> restoreSectionMeter(const juce::ValueTree& saved)
{
    const auto meter = restoreMeter(saved);
    return meter && session::isValidSectionMeter(*meter) ? meter : std::nullopt;
}

juce::ValueTree repeatTree(const progression::Repeat& repeat)
{
    return {sessionIds::kRepeat,
            {{.name = sessionIds::kStart, .value = static_cast<std::int32_t>(repeat.startSlot)},
             {.name = sessionIds::kBody, .value = static_cast<std::int32_t>(repeat.bodySlotCount)},
             {.name = sessionIds::kFirstEnding, .value = static_cast<std::int32_t>(repeat.firstEndingSlotCount)},
             {.name = sessionIds::kPasses, .value = repeat.passCount}}};
}

std::optional<progression::Repeat> restoreRepeat(const juce::ValueTree& saved)
{
    const auto start = countFrom(saved.getProperty(sessionIds::kStart));
    const auto body = countFrom(saved.getProperty(sessionIds::kBody));
    const auto firstEnding = countFrom(saved.getProperty(sessionIds::kFirstEnding));
    const auto passCount = integerFrom(saved.getProperty(sessionIds::kPasses));
    if (!start || !body || !firstEnding || !passCount)
    {
        return std::nullopt;
    }
    return progression::Repeat{
        .startSlot = *start, .bodySlotCount = *body, .passCount = *passCount, .firstEndingSlotCount = *firstEnding};
}

struct RestoredSlots
{
    std::vector<progression::ChordSlot> slots;
    std::optional<std::size_t> firstDropped;
};

RestoredSlots restoreSlots(const juce::ValueTree& section, const theory::Catalogue& catalogue)
{
    RestoredSlots restored;
    std::size_t savedIndex = 0;
    for (const auto& saved : childrenOfType(section, sessionIds::kSlot))
    {
        if (auto slot = restoreSlot(saved, catalogue))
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

bool keepsItsChords(const progression::Repeat& repeat, const RestoredSlots& restored)
{
    return progression::isValidRepeat(repeat, restored.slots.size()) &&
           (!restored.firstDropped || *restored.firstDropped >= repeat.end());
}

std::vector<std::string> restoreMoods(const juce::ValueTree& section)
{
    std::vector<std::string> words;
    for (const auto& mood : childrenOfType(section, sessionIds::kMood))
    {
        words.push_back(mood.getProperty(sessionIds::kText).toString().toStdString());
    }
    return session::validMoods(words);
}

juce::ValueTree sectionTree(const session::Section& section)
{
    juce::ValueTree tree(sessionIds::kSection);
    tree.setProperty(sessionIds::kId, sectionIdText(section.id), nullptr);
    tree.setProperty(sessionIds::kName, juce::String(section.name), nullptr);
    if (section.role)
    {
        writeChoice(tree, sessionIds::kRole, kRoleNames, *section.role);
    }
    for (const auto& mood : section.moods)
    {
        tree.appendChild(juce::ValueTree(sessionIds::kMood, {{.name = sessionIds::kText, .value = juce::String(mood)}}),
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

session::Section restoreSection(const juce::ValueTree& saved, const theory::Catalogue& catalogue)
{
    auto restored = restoreSlots(saved, catalogue);
    session::Section section{
        .name = session::sectionNameFrom(saved.getProperty(sessionIds::kName).toString().toStdString()),
        .role = findChoice(saved.getProperty(sessionIds::kRole), kRoleNames),
        .moods = restoreMoods(saved)};
    section.meter = restoreChild(saved, sessionIds::kMeter, restoreSectionMeter);
    if (auto repeat = restoreChild(saved, sessionIds::kRepeat, restoreRepeat);
        repeat && keepsItsChords(*repeat, restored))
    {
        section.repeat = *std::move(repeat);
    }
    section.slots = std::move(restored.slots);
    return section;
}

bool isValidRecordedNote(const analysis::NoteEvent& note)
{
    return note.startBeats >= 0.0 && note.durationBeats > 0.0 && note.note >= theory::kLowestMidiNote &&
           note.note <= theory::kHighestMidiNote && note.velocity > 0 && note.velocity <= theory::kHighestMidiVelocity;
}

std::optional<analysis::NoteEvent> restoreRecordedNote(const juce::ValueTree& saved)
{
    const auto start = doubleFrom(saved.getProperty(sessionIds::kStart));
    const auto length = doubleFrom(saved.getProperty(sessionIds::kLength));
    const auto note = integerFrom(saved.getProperty(sessionIds::kNoteNumber));
    const auto velocity = integerFrom(saved.getProperty(sessionIds::kVelocity));
    if (!start || !length || !note || !velocity)
    {
        return std::nullopt;
    }
    const analysis::NoteEvent restored{
        .startBeats = *start, .durationBeats = *length, .note = *note, .velocity = *velocity};
    return isValidRecordedNote(restored) ? std::optional(restored) : std::nullopt;
}

std::optional<theory::Scale> restoreScale(const juce::ValueTree& saved, const theory::Catalogue& catalogue)
{
    const auto tonic = noteFrom(saved.getProperty(sessionIds::kTonic));
    const auto* type = catalogue.scale(saved.getProperty(sessionIds::kType).toString().toStdString());
    if (!tonic || type == nullptr)
    {
        return std::nullopt;
    }
    return theory::Scale(*tonic, *type);
}

} // namespace

juce::String sectionIdText(const session::SectionId id)
{
    return {std::format("{:016x}", std::to_underlying(id))};
}

std::optional<session::SectionId> sectionIdFrom(const juce::var& value)
{
    const auto text = value.toString().toStdString();
    std::uint64_t id = 0;
    const auto* const end = text.data() + text.size();
    if (const auto [stop, error] = std::from_chars(text.data(), end, id, kHexBase);
        error != std::errc{} || stop != end || id == 0)
    {
        return std::nullopt;
    }
    return session::SectionId{id};
}

juce::ValueTree sessionTree(const session::Session& session)
{
    juce::ValueTree tree(sessionIds::kSession);
    if (session.scale)
    {
        tree.appendChild(
            juce::ValueTree(
                sessionIds::kScale,
                {{.name = sessionIds::kTonic, .value = juce::String(theory::formatNote(session.scale->tonic()))},
                 {.name = sessionIds::kType, .value = juce::String(session.scale->type().id)}}),
            nullptr);
    }
    for (const auto& section : session.sections)
    {
        tree.appendChild(sectionTree(section), nullptr);
    }
    return tree;
}

session::Session restoreSession(const juce::ValueTree& saved, const theory::Catalogue& catalogue)
{
    session::Session session{.sections = {}};
    session.scale = restoreChild(saved, sessionIds::kScale, restoreScale, catalogue);
    for (const auto& section : childrenOfType(saved, sessionIds::kSection) | std::views::take(session::kMaxSections))
    {
        auto restoredSection = restoreSection(section, catalogue);
        const auto id = sectionIdFrom(section.getProperty(sessionIds::kId));
        restoredSection.id =
            id && !std::ranges::contains(session.sections, *id, &session::Section::id) ? *id : session::newSectionId();
        if (restoredSection.name.empty())
        {
            restoredSection.name = session::newSectionName(session.sections);
        }
        session.sections.push_back(std::move(restoredSection));
    }
    if (session.sections.empty())
    {
        session.sections = session::newSession().sections;
    }
    return session;
}

juce::ValueTree recordingTree(const session::Recording& recording)
{
    juce::ValueTree tree(sessionIds::kRecording);
    tree.appendChild(meterTree(recording.meter), nullptr);
    for (const auto& note : recording.notes)
    {
        tree.appendChild(juce::ValueTree(sessionIds::kRecordedNote,
                                         {{.name = sessionIds::kStart, .value = doubleText(note.startBeats)},
                                          {.name = sessionIds::kLength, .value = doubleText(note.durationBeats)},
                                          {.name = sessionIds::kNoteNumber, .value = note.note},
                                          {.name = sessionIds::kVelocity, .value = note.velocity}}),
                         nullptr);
    }
    return tree;
}

session::Recording restoreRecording(const juce::ValueTree& saved)
{
    session::Recording recording;
    recording.meter = restoreChild(saved, sessionIds::kMeter, restoreMeter).value_or(theory::Meter{});
    for (const auto& savedNote : childrenOfType(saved, sessionIds::kRecordedNote))
    {
        if (const auto note = restoreRecordedNote(savedNote))
        {
            recording.notes.push_back(*note);
        }
    }
    return recording;
}

} // namespace guitarcomposer::plugin
