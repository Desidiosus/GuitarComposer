// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ScaleChoices.h"

#include "engine/session/SongScale.h"
#include "plugin/EmbeddedData.h"
#include "plugin/chords/ScaleRows.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/midi/ScaleRun.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kChangeScaleStep = "Change scale";
constexpr std::string_view kDetectScaleStep = "Detect scale";

std::vector<std::string> sectionNames(const session::Session& session, const std::vector<session::SectionId>& ids)
{
    std::vector<std::string> names;
    for (const auto& section : session.sections)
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
      scaleAudition_(processor, [this] { panel_.setPlayingScale(std::nullopt); })
{
}

ScalesPanel& ScaleChoices::panel()
{
    return panel_;
}

void ScaleChoices::setState(const ChordsViewState& state)
{
    auto existing = existingSections(state.scaleRankingSections, *state.session);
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

void ScaleChoices::detectFrom(std::vector<session::SectionId> sections)
{
    callbacks_.onEditStart();
    const auto& catalogue = embeddedCatalogue();
    const auto scale =
        session::detectedScale(session::scaleInputOf(*processor_.session(), sections, catalogue), catalogue);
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
    return {.onFiltersChange =
                [this](const theory::ScaleFilters& filters)
            {
                filters_ = filters;
                showRows();
            },
            .onPick = [this](const theory::Scale& scale) { pick(scale); },
            .onAudition = [this](const theory::Scale& scale) { audition(scale); },
            .onAuditionStop = [this] { scaleAudition_.stop(); },
            .onDetect = [this](const DetectSource source)
            { detectFrom(detectSections(source, state_->currentSection, state_->selectedSections)); },
            .onPanelChange = callbacks_.onPanelChange};
}

void ScaleChoices::showRows()
{
    if (!state_)
    {
        return;
    }
    const auto& catalogue = embeddedCatalogue();
    rankedChords_ = session::chordsIn(*state_->session, rankedBy_);
    panel_.setModel(
        {.rows = scaleRows(session::scaleInputOf(*state_->session, rankedBy_, catalogue), filters_, catalogue),
         .current = state_->scale,
         .ranking = rankingLine(),
         .detect = detectChoicesNow()});
}

// A picked scale keeps the list still while the chords change.
bool ScaleChoices::rerankedByChords(const ChordsViewState& state) const
{
    return !state.session->scale && rankedChords_ != session::chordsIn(*state.session, rankedBy_);
}

std::string ScaleChoices::rankingLine() const
{
    return rankingText(sectionNames(*state_->session, rankedBy_));
}

AvailableDetectSources ScaleChoices::detectChoicesNow() const
{
    return availableDetectSources(*state_->session, state_->currentSection, state_->selectedSections);
}

void ScaleChoices::pick(const theory::Scale& scale)
{
    callbacks_.onEditStart();
    setSongScale(kChangeScaleStep, scale);
}

void ScaleChoices::setSongScale(const std::string_view stepName, const theory::Scale& scale) const
{
    processor_.editSession(stepName, [&scale](session::Session& session) { session.scale = scale; });
    callbacks_.onEdit();
}

void ScaleChoices::audition(const theory::Scale& scale)
{
    scaleAudition_.play(MidiClip{.name = {}, .chords = scaleRun(scale), .beatsPerChord = kBeatsPerScaleNote});
    panel_.setPlayingScale(scale);
}

void ScaleChoices::checkAuditionEnded()
{
    scaleAudition_.checkEnded();
}

} // namespace guitarcomposer::plugin
