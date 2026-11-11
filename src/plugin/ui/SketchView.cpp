// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/SketchView.h"

#include "plugin/EmbeddedData.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/sketch/ChordText.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/ui/Theme.h"

#include <optional>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kAddRestStep = "Add rest";
constexpr std::string_view kTypeChordStep = "Type chord";
constexpr std::string_view kResizeChordStep = "Resize chord";

analysis::Meter currentSongMeter()
{
    return {};
}

ChordRowModel chordRowModel(const sketch::Sketch& sketch, const ChordNameSettings& chordNames, const GridStep grid)
{
    const auto& section = sketch.sections.front();
    const auto display = displayOptionsOf(chordNames);
    std::vector<std::string> labels;
    for (const auto& slot : section.slots)
    {
        labels.push_back(slotLabel(slot, sketch.scale, embeddedCatalogue(), display));
    }
    return {.section = section, .songMeter = currentSongMeter(), .labels = std::move(labels), .grid = grid};
}

} // namespace

SketchView::SketchView(GuitarComposerProcessor& processor)
    : processor_(processor),
      fretboard_(embeddedTunings(),
                 {.tuningChosen = [this](const guitar::Tuning& tuning) { processor_.setTuning(tuning); },
                  .capoChosen = [this](const std::int32_t capo) { processor_.setCapo(capo); },
                  .noteClicked = [this](const FretClick& click)
                  { processor_.audition(MidiClip{.name = {}, .chords = {{click.midi}}}); }}),
      chordRow_(
          chordRowCallbacks(), [this](const GridStep grid)
          { processor_.userSettings().update([grid](UserSettings& settings) { settings.chordRow.grid = grid; }); })
{
    addAndMakeVisible(fretboard_);
    addAndMakeVisible(chordRow_);
    processor_.addChangeListener(this);
    refresh();
}

SketchView::~SketchView()
{
    processor_.removeChangeListener(this);
}

ChordRow::Callbacks SketchView::chordRowCallbacks()
{
    return {
        .auditioned = [this](const std::size_t slot) { audition(slot); },
        .restAdded =
            [this](const std::size_t boundary)
        {
            editSection(kAddRestStep, [boundary](sketch::Section& section)
                        { sketch::insertNoChord(section, boundary, currentSongMeter()); });
        },
        .deleted = [this](const std::size_t slot)
        { editSection("Delete chord", [slot](sketch::Section& section) { sketch::deleteSlot(section, slot); }); },
        .typed = [this](const std::size_t index, const std::string& typed, const std::string& opened)
        { return type(index, typed, opened); },
        .checked = [this](const std::size_t index, const std::string& typed, const std::string& opened)
        { return problemWith(index, typed, opened); },
        .moved = [this](const std::size_t from, const std::size_t to)
        { editSection("Move chord", [from, to](sketch::Section& section) { sketch::moveSlot(section, from, to); }); },
        .resizeStarted = [this] { processor_.beginSketchGesture(kResizeChordStep); },
        .resizedTo =
            [this](const std::size_t slot, const double lengthBeats, const double gridStepBeats)
        {
            editSection(kResizeChordStep, [slot, lengthBeats, gridStepBeats](sketch::Section& section)
                        { sketch::resizeSlot(section, slot, lengthBeats, gridStepBeats); });
        },
        .startMovedTo =
            [this](const std::size_t slot, const double startBeats, const double gridStepBeats)
        {
            editSection(kResizeChordStep, [slot, startBeats, gridStepBeats](sketch::Section& section)
                        { sketch::moveSlotStart(section, slot, startBeats, gridStepBeats); });
        },
        .resizeEnded = [this] { processor_.endSketchGesture(); }};
}

SketchView::CheckedEntry SketchView::checkEntry(const sketch::Sketch& sketch, const std::size_t index,
                                                const std::string& typed, const std::string& opened) const
{
    const auto& slots = sketch.sections.front().slots;
    std::optional<theory::Chord> shown;
    if (index < slots.size() && slots[index].chord)
    {
        shown = sketch::shownChord(*slots[index].chord, sketch.scale, embeddedCatalogue(), processor_.displayOptions());
    }

    const auto outcome = readTyping(typed, opened, shown);
    if (const auto* problem = std::get_if<TypingProblem>(&outcome))
    {
        return *problem;
    }
    if (std::holds_alternative<TypedRest>(outcome))
    {
        return TypedRest{};
    }
    if (const auto* name = std::get_if<TypedName>(&outcome))
    {
        auto chord = sketch::chordFromName(name->chord, embeddedCatalogue(), processor_.guitarSetup());
        if (!sketch::hasPlayableNotes(chord))
        {
            return TypingProblem{std::string(kTooManyNotesMessage)};
        }
        return chord;
    }
    return TypedUnchanged{};
}

std::optional<std::string> SketchView::problemIn(const CheckedEntry& entry)
{
    if (const auto* problem = std::get_if<TypingProblem>(&entry))
    {
        return problem->message;
    }
    return std::nullopt;
}

std::optional<std::string> SketchView::problemWith(const std::size_t index, const std::string& typed,
                                                   const std::string& opened) const
{
    return problemIn(checkEntry(processor_.sketch(), index, typed, opened));
}

std::optional<std::string> SketchView::type(const std::size_t index, const std::string& typed,
                                            const std::string& opened)
{
    const auto sketch = processor_.sketch();
    const auto entry = checkEntry(sketch, index, typed, opened);
    if (auto problem = problemIn(entry))
    {
        return problem;
    }
    if (std::holds_alternative<TypedRest>(entry))
    {
        const auto step = index < sketch.sections.front().slots.size() ? kTypeChordStep : kAddRestStep;
        editSection(step, [index](sketch::Section& section)
                    { applyTyping(section, index, std::nullopt, currentSongMeter()); });
    }
    else if (const auto* chord = std::get_if<sketch::SketchChord>(&entry))
    {
        editSection(kTypeChordStep, [index, chord](sketch::Section& section)
                    { applyTyping(section, index, *chord, currentSongMeter()); });
    }
    return std::nullopt;
}

void SketchView::editSection(const std::string_view stepName, const std::function<void(sketch::Section&)>& change)
{
    processor_.editSketch(stepName, [&change](sketch::Sketch& sketch) { change(sketch.sections.front()); });
    refresh();
}

void SketchView::audition(const std::size_t slot) const
{
    const auto sketch = processor_.sketch();
    const auto& slots = sketch.sections.front().slots;
    if (slot < slots.size() && slots[slot].chord)
    {
        processor_.audition(MidiClip{.name = {}, .chords = {slots[slot].chord->midiNotes}});
    }
}

void SketchView::changeListenerCallback(juce::ChangeBroadcaster*)
{
    refresh();
}

SketchView::Shown SketchView::readShown()
{
    auto shown = processor_.userSettings().read(
        [](const UserSettings& stored)
        {
            return Shown{.hand = stored.hand,
                         .fretboard = stored.fretboard,
                         .leftHanded = stored.leftHanded,
                         .chordNames = stored.chordNames,
                         .chordRow = stored.chordRow,
                         .profile = {},
                         .sketch = {}};
        });
    shown.profile = processor_.profileWith(shown.hand);
    shown.sketch = processor_.sketch();
    return shown;
}

// ReSharper disable CppUseStructuredBinding
void SketchView::refresh()
{
    auto shown = readShown();
    if (shown == shown_)
    {
        return;
    }
    const auto& profile = shown.profile;
    const auto& look = shown.fretboard;
    fretboard_.setModel({.tuning = profile.tuning,
                         .neck = {.capo = profile.capo,
                                  .highestFret = look.frets,
                                  .spacing = look.spacing,
                                  .capoLook = look.capo,
                                  .leftHanded = shown.leftHanded},
                         .highestCapo = highestCapoBelow(profile.highestFret),
                         .scale = std::nullopt,
                         .chord = {},
                         .display = displayOptionsOf(shown.chordNames)});
    chordRow_.setModel(chordRowModel(shown.sketch, shown.chordNames, shown.chordRow.grid));
    resized();
    shown_ = std::move(shown);
}
// ReSharper restore CppUseStructuredBinding

void SketchView::resized()
{
    auto area = getLocalBounds();
    fretboard_.setBounds(area.removeFromTop(fretboard_.preferredHeight()));
    area.removeFromTop(Metrics::kGutter);
    chordRow_.setBounds(area.removeFromTop(chordRow_.preferredHeight()));
}

} // namespace guitarcomposer::plugin
