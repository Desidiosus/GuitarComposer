// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/ChordLibraryView.h"

#include "plugin/EmbeddedData.h"
#include "plugin/guitar/CommonShapeLists.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/ui/ContentArea.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"

#include <functional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kNoMatchText = "No shapes match. Try another search or fewer filters.";

} // namespace

ChordLibraryView::ChordLibraryView(GuitarComposerProcessor& processor)
    : processor_(processor), filters_([this](const guitar::LibraryFilter& filter) { filterChanged(filter); }),
      grid_({.onClick = [this](const guitar::LibraryCard& card) { play(card); },
             .onToggleKnown = [this](const guitar::LibraryCard& card) { toggleKnown(card); }},
            {.label = {}, .text = "Click to hear this shape."}, kNoMatchText)
{
    addAndMakeVisible(filters_);
    viewport_.setViewedComponent(&grid_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);

    processor_.addChangeListener(this);
}

ChordLibraryView::~ChordLibraryView()
{
    commonRequest_.cancel();
    generatedRequest_.cancel();
    processor_.removeChangeListener(this);
}

void ChordLibraryView::changeListenerCallback(juce::ChangeBroadcaster*)
{
    refresh();
}

void ChordLibraryView::visibilityChanged()
{
    knownShapesWhenFiltered_.reset();
    refresh();
}

void ChordLibraryView::refresh()
{
    if (!isVisible())
    {
        return;
    }
    auto setup = processor_.guitarSetup();
    const auto leftHanded =
        processor_.userSettings().read([](const UserSettings& settings) { return settings.leftHanded; });
    const guitar::LibraryContext context{.catalogue = &embeddedCatalogue(),
                                         .library = &embeddedData().shapes,
                                         .profile = setup.profile,
                                         .options = processor_.displayOptions()};
    const bool contextChanged = context != context_;
    if (!contextChanged && knownShapesWhenFiltered_ && setup.known == known_ && leftHanded == leftHanded_)
    {
        return;
    }
    known_ = std::move(setup.known);
    leftHanded_ = leftHanded;
    if (contextChanged)
    {
        context_ = context;
        filters_.setDisplayOptions(context_.options);
        filters_.setTuningAndCapo(context_.profile.tuning, context_.profile.capo);
        rebuildEntries();
        searched_.reset();
        requestGeneratedEntries();
    }
    updateCards();
}

void ChordLibraryView::rebuildEntries()
{
    const auto& tuning = context_.profile.tuning;
    if (!hasCommonShapes(tuning))
    {
        requestCommonShapes();
    }
    listed_ = guitar::libraryEntries(context_, commonShapesOrEmpty(tuning));
}

bool ChordLibraryView::commonShapesPending() const
{
    return commonShapesPendingFor_ && guitar::sameStringIntervals(*commonShapesPendingFor_, context_.profile.tuning);
}

void ChordLibraryView::requestCommonShapes()
{
    if (commonShapesPending())
    {
        return;
    }
    commonShapesPendingFor_ = context_.profile.tuning;
    commonWorker_.submitStoppable<guitar::CommonShapeList>(
        commonRequest_, *this,
        [tuning = context_.profile.tuning](const std::function<bool()>& stillWanted)
        {
            const auto& data = embeddedData();
            return guitar::generateCommonShapes(tuning, data.commonShapes.standard(), data.catalogue, data.shapes,
                                                stillWanted);
        },
        [this](guitar::CommonShapeList list)
        {
            commonShapesPendingFor_.reset();
            const bool forCurrentTuning = guitar::sameStringIntervals(list.tuning, context_.profile.tuning);
            addGeneratedCommonShapes(std::move(list));
            if (forCurrentTuning)
            {
                rebuildEntries();
                updateCards();
            }
        });
}

void ChordLibraryView::requestGeneratedEntries()
{
    const auto chord = guitar::searchedChord(filter_.search);
    if (chord == searched_)
    {
        return;
    }
    searched_ = chord;
    generated_.clear();
    generatedRequest_.cancel();
    generating_ = chord.has_value();
    if (!chord)
    {
        return;
    }
    searchWorker_.submitLatest<std::vector<guitar::LibraryEntry>>(
        generatedRequest_, *this,
        [searched = *chord, context = context_] { return guitar::generatedEntries(searched, context); },
        [this](std::vector<guitar::LibraryEntry> entries)
        {
            generated_ = std::move(entries);
            generating_ = false;
            updateCards();
        });
}

void ChordLibraryView::filterChanged(const guitar::LibraryFilter& filter)
{
    filter_ = filter;
    knownShapesWhenFiltered_.reset();
    requestGeneratedEntries();
    updateCards();
    viewport_.setViewPosition(0, 0);
}

void ChordLibraryView::updateCards()
{
    if (!knownShapesWhenFiltered_)
    {
        knownShapesWhenFiltered_ = known_;
    }
    // A card stays when its star is clicked, so the user can click it again after a mistake.
    auto cards = guitar::libraryCards(listed_, generated_, filter_, *knownShapesWhenFiltered_, context_);
    for (auto& card : cards)
    {
        card.known = known_.contains(guitar::ShapeId::of(card.shape, context_.profile.tuning));
    }
    grid_.setWaitingForCards(generating_ || commonShapesPending());
    grid_.setCards(std::move(cards), filter_.show == guitar::ShowFilter::All, leftHanded_);
    filters_.setCounts(guitar::countKnown(known_, context_.profile.tuning));
    grid_.layOut(viewport_);
}

void ChordLibraryView::play(const guitar::LibraryCard& card) const
{
    processor_.playback().audition(
        MidiClip{.name = juce::String(card.name), .chords = {card.shape.midiNotes(context_.profile)}});
}

void ChordLibraryView::toggleKnown(const guitar::LibraryCard& card) const
{
    processor_.userSettings().setShapeKnown(guitar::ShapeId::of(card.shape, context_.profile.tuning), !card.known);
}

void ChordLibraryView::paint(juce::Graphics& g)
{
    paintSurfaceShadow(g, paletteOf(*this), filters_.getBounds().toFloat());
}

void ChordLibraryView::resized()
{
    auto area = viewContentArea(getLocalBounds());
    filters_.setBounds(area.removeFromLeft(scaledToFont(*this, Metrics::kFilterPanelWidth)));
    area.removeFromLeft(Metrics::kGutter);
    area.removeFromRight(Metrics::kGutter);
    viewport_.setScrollBarThickness(scaledToFont(*this, Metrics::kScrollThumbThickness));
    viewport_.setBounds(area);
    grid_.layOut(viewport_);
}

} // namespace guitarcomposer::plugin
