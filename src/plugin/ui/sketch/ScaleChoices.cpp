// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ScaleChoices.h"

#include "engine/sketch/SongScale.h"
#include "plugin/EmbeddedData.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/midi/ScaleRun.h"
#include "plugin/sketch/ScaleRows.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kChangeScaleStep = "Change scale";
constexpr std::string_view kDetectScaleStep = "Detect scale";

std::vector<std::string> sectionNames(const sketch::Sketch& sketch, const std::vector<sketch::SectionId>& ids)
{
    std::vector<std::string> names;
    for (const auto& section : sketch.sections)
    {
        if (std::ranges::contains(ids, section.id))
        {
            names.push_back(section.name);
        }
    }
    return names;
}

} // namespace

ScaleChoices::ScaleChoices(GuitarComposerProcessor& processor, Callbacks callbacks)
    : processor_(processor), callbacks_(std::move(callbacks)), panel_(panelCallbacks(), embeddedCatalogue()),
      scaleAudition_(processor, [this] { panel_.showPlaying(std::nullopt); })
{
}

ScalesPanel& ScaleChoices::panel()
{
    return panel_;
}

void ScaleChoices::show(const SketchViewState& state)
{
    auto existing = existingSections(state.scaleRankingSections, *state.sketch);
    const bool rankedByChanged = existing != rankedBy_;
    rankedBy_ = std::move(existing);
    const bool rowsChanged = !state_ || rankedByChanged || rerankedByChords(state);
    state_ = state;
    if (rowsChanged)
    {
        showRows();
    }
    else
    {
        panel_.setStatus(state_->scale, rankingLine(), detectChoicesNow());
    }
}

void ScaleChoices::detectFrom(std::vector<sketch::SectionId> sections)
{
    callbacks_.editStarted();
    const auto& catalogue = embeddedCatalogue();
    const auto scale =
        sketch::detectedScale(sketch::scaleInputOf(*processor_.sketch(), sections, catalogue), catalogue);
    if (!scale)
    {
        return;
    }
    processor_.setScaleRankingSections(sections);
    rankedBy_ = std::move(sections);
    setSongScale(kDetectScaleStep, *scale);
    showRows();
}

ScalesPanel::Callbacks ScaleChoices::panelCallbacks()
{
    return {.filtersChanged =
                [this](const theory::ScaleFilters& filters)
            {
                filters_ = filters;
                showRows();
            },
            .picked = [this](const theory::Scale& scale) { pick(scale); },
            .auditioned = [this](const theory::Scale& scale) { audition(scale); },
            .auditionStopped = [this] { scaleAudition_.stop(); },
            .detect = [this](const DetectSource source)
            { detectFrom(detectSections(source, state_->currentSection, state_->selectedSections)); }};
}

void ScaleChoices::showRows()
{
    if (!state_)
    {
        return;
    }
    const auto& catalogue = embeddedCatalogue();
    rankedChords_ = sketch::chordsIn(*state_->sketch, rankedBy_);
    panel_.setModel(
        {.rows = scaleRows(sketch::scaleInputOf(*state_->sketch, rankedBy_, catalogue), filters_, catalogue),
         .current = state_->scale,
         .ranking = rankingLine(),
         .detect = detectChoicesNow()});
}

// A picked scale keeps the list still while the chords change.
bool ScaleChoices::rerankedByChords(const SketchViewState& state) const
{
    return !state.sketch->scale && rankedChords_ != sketch::chordsIn(*state.sketch, rankedBy_);
}

std::string ScaleChoices::rankingLine() const
{
    return rankingText(sectionNames(*state_->sketch, rankedBy_));
}

AvailableDetectSources ScaleChoices::detectChoicesNow() const
{
    return availableDetectSources(*state_->sketch, state_->currentSection, state_->selectedSections);
}

void ScaleChoices::pick(const theory::Scale& scale)
{
    callbacks_.editStarted();
    setSongScale(kChangeScaleStep, scale);
}

void ScaleChoices::setSongScale(const std::string_view stepName, const theory::Scale& scale) const
{
    processor_.editSketch(stepName, [&scale](sketch::Sketch& sketch) { sketch.scale = scale; });
    callbacks_.edited();
}

void ScaleChoices::audition(const theory::Scale& scale)
{
    scaleAudition_.play(MidiClip{.name = {}, .chords = scaleRun(scale), .beatsPerChord = kBeatsPerScaleNote});
    panel_.showPlaying(scale);
}

void ScaleChoices::showPlayback()
{
    scaleAudition_.checkEnded();
}

} // namespace guitarcomposer::plugin
