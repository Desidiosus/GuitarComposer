// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/ChordLibraryView.h"

#include "plugin/EmbeddedData.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"

#include <functional>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

// The lists outlive the editor window so reopening it doesn't generate them again. Message thread only.
std::vector<guitar::CommonShapeList>& generatedCommonShapes()
{
    static std::vector<guitar::CommonShapeList> lists;
    return lists;
}

const guitar::CommonShapeList* commonShapesFor(const guitar::Tuning& tuning)
{
    if (const auto* stored = embeddedData().commonShapes.listFor(tuning))
    {
        return stored;
    }
    return guitar::findListFor(generatedCommonShapes(), tuning);
}

} // namespace

ChordLibraryView::ChordLibraryView(GuitarComposerProcessor& processor)
    : processor_(processor), filters_([this](const guitar::LibraryFilter& filter) { filterChanged(filter); }),
      grid_({.onPlay = [this](const guitar::LibraryCard& card) { play(card); },
             .onToggleKnown = [this](const guitar::LibraryCard& card) { toggleKnown(card); }})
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
    if (!contextChanged && setup.known == known_ && leftHanded == leftHanded_)
    {
        return;
    }
    known_ = std::move(setup.known);
    leftHanded_ = leftHanded;
    if (contextChanged)
    {
        context_ = context;
        filters_.setDisplayOptions(context_.options);
        rebuildEntries();
        searched_.reset();
        requestGeneratedEntries();
    }
    updateCards();
}

void ChordLibraryView::rebuildEntries()
{
    const auto& tuning = context_.profile.tuning;
    const auto* common = commonShapesFor(tuning);
    if (common == nullptr)
    {
        requestCommonShapes();
    }
    listed_ = guitar::libraryEntries(
        context_, common != nullptr ? *common : guitar::CommonShapeList{.tuning = tuning, .shapes = {}});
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
            generatedCommonShapes().push_back(std::move(list));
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
        [chord = *chord, context = context_] { return guitar::generatedEntries(chord, context); },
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
    requestGeneratedEntries();
    updateCards();
    viewport_.setViewPosition(0, 0);
}

void ChordLibraryView::updateCards()
{
    grid_.setWaitingForCards(generating_ || commonShapesPending());
    grid_.setCards(guitar::libraryCards(listed_, generated_, filter_, known_, context_),
                   filter_.show == guitar::ShowFilter::All, leftHanded_);
    filters_.setCounts(guitar::countKnown(known_, context_.profile.tuning));
    layOutGrid();
}

void ChordLibraryView::layOutGrid()
{
    grid_.layOut(viewport_.getWidth() - viewport_.getScrollBarThickness() - Metrics::kGap);
}

void ChordLibraryView::play(const guitar::LibraryCard& card) const
{
    processor_.playback().audition(
        MidiClip{.name = juce::String(card.name), .chords = {card.shape.midiNotes(context_.profile)}});
}

void ChordLibraryView::toggleKnown(const guitar::LibraryCard& card) const
{
    processor_.userSettings().update(
        [id = guitar::ShapeId::of(card.shape, context_.profile.tuning), known = !card.known](UserSettings& settings)
        { setShapeKnown(settings, id, known); });
}

void ChordLibraryView::paint(juce::Graphics& g)
{
    paintSurfaceShadow(g, paletteOf(*this), filters_.getBounds().toFloat());
}

void ChordLibraryView::lookAndFeelChanged()
{
    resized();
}

void ChordLibraryView::resized()
{
    auto area = viewContent(*this);
    filters_.setBounds(area.removeFromLeft(scaledToFont(*this, Metrics::kFilterPanelWidth)));
    area.removeFromLeft(Metrics::kGutter);
    area.removeFromRight(Metrics::kGutter);
    viewport_.setScrollBarThickness(scaledToFont(*this, Metrics::kScrollThumbThickness));
    viewport_.setBounds(area);
    layOutGrid();
}

} // namespace guitarcomposer::plugin
