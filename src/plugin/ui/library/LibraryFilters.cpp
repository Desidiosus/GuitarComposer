// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/LibraryFilters.h"

#include "engine/theory/Constants.h"
#include "plugin/guitar/FretboardNotes.h"
#include "plugin/state/InstrumentState.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

const Hint kRootHint{.label = "Root", .text = "Show chords on this note. Movable shapes move to it."};
const Hint kSearchedRootHint{.label = "Root",
                             .text = "Your search picks the root. Clear the search to choose one here."};
const Hint kChordTypeHint{.label = "Chord type",
                          .text = "Pick the kinds of chords to show, like sevenths or suspended."};
const Hint kSearchedChordTypeHint{.label = "Chord type",
                                  .text = "Your search picks the chord type. Clear the search to choose here."};

constexpr std::int32_t kCountLines = 3;

} // namespace

LibraryFilters::LibraryFilters(std::function<void(const guitar::LibraryFilter&)> onChange)
    : onChange_(std::move(onChange)),
      search_("Search chords and shapes",
              {.label = "Search", .text = "Find shapes by chord, like Bm9 or C6, or by shape name, like E-shape."},
              [this](const juce::String& text) { searchChanged(text); })
{
    addAndMakeVisible(search_);

    const auto choosing = [this]<typename Value>(Value& field)
    {
        return [this, &field](const Value value)
        {
            field = value;
            notify();
        };
    };

    show_.onChange = choosing(filter_.show);
    setHint(show_, {.label = "Show",
                    .text = "Pick common chords, shapes with open strings or shapes you can move along the neck."});
    addAndMakeVisible(show_);

    root_.onChoose = choosing(filter_.rootPitchClass);
    addAndMakeVisible(root_);

    chordType_.onGroupsChange = choosing(filter_.chordGroups);
    addAndMakeVisible(chordType_);

    position_.onChange = choosing(filter_.position);
    setHint(position_, {.label = "Neck position", .text = "Show shapes near the nut or further up the neck."});
    addAndMakeVisible(position_);

    known_.onChange = choosing(filter_.known);
    setHint(known_, {.label = "Known", .text = "Show the shapes you know or the ones you haven't marked yet."});
    addAndMakeVisible(known_);

    setDisplayOptions({});
}

void LibraryFilters::setDisplayOptions(const theory::DisplayOptions& options)
{
    std::vector<ValueMenu<std::optional<std::int32_t>>::Entry> roots{{.value = std::nullopt, .label = "All"}};
    for (std::int32_t pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        roots.push_back({.value = pitchClass, .label = noteLabel(pitchClass, std::nullopt, options)});
    }
    root_.setItems(std::move(roots));
    root_.setValue(filter_.rootPitchClass);
    followSearchedChord();
}

void LibraryFilters::setTuningAndCapo(const guitar::Tuning& tuning, const std::int32_t capo)
{
    tuningAndCapo_ = textOf(tuningAndCapoText(tuning, capo));
    repaint(tuningAndCapoArea_);
}

void LibraryFilters::setCounts(const guitar::KnownCounts counts)
{
    if (counts != counts_)
    {
        counts_ = counts;
        repaint(countArea_);
    }
}

juce::String LibraryFilters::knownText() const
{
    if (counts_.open == 0 && counts_.movable == 0)
    {
        return "You haven't marked any shapes yet.";
    }
    return "You know " + countText(counts_.open, "open chord") + " and " + countText(counts_.movable, "movable shape") +
           ".";
}

void LibraryFilters::searchChanged(const juce::String& text)
{
    filter_.search = text.toStdString();
    followSearchedChord();
    notify();
}

void LibraryFilters::followSearchedChord()
{
    const bool searchPicksChord = guitar::searchedChord(filter_.search).has_value();
    root_.setEnabled(!searchPicksChord);
    setHint(root_, searchPicksChord ? kSearchedRootHint : kRootHint);
    chordType_.setEnabled(!searchPicksChord);
    setHint(chordType_, searchPicksChord ? kSearchedChordTypeHint : kChordTypeHint);
}

void LibraryFilters::notify() const
{
    onChange_(filter_);
}

void LibraryFilters::lookAndFeelChanged()
{
    resized();
}

void LibraryFilters::parentHierarchyChanged()
{
    lookAndFeelChanged();
}

void LibraryFilters::resized()
{
    const auto controlHeight = scaledToFont(*this, Metrics::kControlHeight);
    const auto filterGap = scaledToFont(*this, Metrics::kFilterGap);
    const auto labelHeight = scaledToFont(*this, Metrics::kFilterLabelHeight);
    const auto labelGap = scaledToFont(*this, Metrics::kFilterLabelGap);
    auto area = getLocalBounds().reduced(Metrics::kGutter);
    search_.setBounds(area.removeFromTop(controlHeight));

    labels_.clear();
    const auto placeLabel = [&](const juce::String& label)
    {
        area.removeFromTop(filterGap);
        labels_.emplace_back(label, area.removeFromTop(labelHeight));
        area.removeFromTop(labelGap);
    };
    const auto placeUnderLabel = [&](const juce::String& label, Component& control)
    {
        placeLabel(label);
        control.setBounds(area.removeFromTop(controlHeight));
    };
    placeLabel("Tuning");
    tuningAndCapoArea_ = area.removeFromTop(labelHeight);
    placeUnderLabel("Show", show_);
    placeUnderLabel("Root", root_);
    placeUnderLabel("Chord type", chordType_);
    placeUnderLabel("Neck position", position_);
    placeUnderLabel("Known", known_);
    area.removeFromTop(filterGap);
    countArea_ = area;
}

void LibraryFilters::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    paintRaisedSurface(g, palette, getLocalBounds().toFloat());
    g.setColour(palette.secondaryText);
    g.setFont(textFont(*this));
    for (const auto& [label, area] : labels_)
    {
        g.drawText(label, area, juce::Justification::centredLeft);
    }
    g.setColour(palette.text);
    g.drawText(tuningAndCapo_, tuningAndCapoArea_, juce::Justification::centredLeft);
    g.setColour(palette.secondaryText);
    g.drawFittedText(knownText(), countArea_, juce::Justification::topLeft, kCountLines, 1.0f);
}

} // namespace guitarcomposer::plugin
