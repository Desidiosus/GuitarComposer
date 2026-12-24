// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/ScaleChoices.h"

#include "engine/session/SongScale.h"
#include "plugin/EmbeddedData.h"
#include "plugin/Utf8Text.h"
#include "plugin/chords/ScaleRows.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/midi/ScaleRun.h"
#include "plugin/ui/Hint.h"

#include <algorithm>
#include <optional>
#include <span>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kChangeScaleStep = "Change scale";
constexpr std::string_view kDetectScaleStep = "Detect scale";
constexpr auto kDetectedScaleMessage =
    "The best fit for what you selected. Click another scale to use it, or undo to go back.";
constexpr auto kDetectedCurrentScaleMessage = "The best fit for what you selected. Click another scale to use it.";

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

std::optional<theory::Scale> detectScale(const std::span<const progression::Chord> chords)
{
    const auto& catalogue = embeddedCatalogue();
    return session::detectScale(session::scaleInputOf(chords, catalogue), catalogue);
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
    if (state_ && state.session != state_->session)
    {
        clearStatusMessage(panel_);
    }
    auto rankingSource = state.scaleRankingSource;
    rankingSource.sections = existingSections(rankingSource.sections, *state.session);
    const bool rankingSourceChanged = rankingSource != rankingSource_;
    rankingSource_ = std::move(rankingSource);
    const bool rowsChanged = !state_ || rankingSourceChanged || rerankedByChords(state);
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

void ScaleChoices::detectFromSections(std::vector<session::SectionId> sections)
{
    callbacks_.onEditStart();
    const auto scale = detectScale(session::chordsIn(*processor_.session(), sections));
    if (!scale)
    {
        return;
    }
    processor_.setScaleRankingSections(sections);
    rankingSource_ = {.sections = std::move(sections), .recordedChords = std::nullopt};
    useDetectedScale(*scale);
}

void ScaleChoices::detectFromRecordedChords(std::vector<progression::Chord> chords)
{
    callbacks_.onEditStart();
    const auto scale = detectScale(chords);
    if (!scale)
    {
        return;
    }
    // Opening the panel stops the recording. Its undo step must come before the one for the scale.
    callbacks_.onPanelChange(WorkAreaPanel::Scales);
    processor_.setScaleRankingRecordedChords(chords);
    rankingSource_.recordedChords = std::move(chords);
    const bool isCurrentScale = processor_.session()->scale == *scale;
    useDetectedScale(*scale);
    setStatusMessage(panel_, {.label = textOf(theory::formatKey(*scale, theory::Accidentals::Unicode)),
                              .text = isCurrentScale ? kDetectedCurrentScaleMessage : kDetectedScaleMessage});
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
            { detectFromSections(detectSections(source, state_->currentSection, state_->selectedSections)); },
            .onPanelChange = callbacks_.onPanelChange};
}

void ScaleChoices::showRows()
{
    if (!state_)
    {
        return;
    }
    const auto& catalogue = embeddedCatalogue();
    rankingChords_ = scaleRankingChords(rankingSource_, *state_->session);
    panel_.setModel({.rows = scaleRows(session::scaleInputOf(*rankingChords_, catalogue), filters_, catalogue),
                     .current = state_->scale,
                     .ranking = rankingLine(),
                     .detect = detectChoicesNow()});
}

// A picked scale keeps the list still while the chords change.
bool ScaleChoices::rerankedByChords(const ChordsViewState& state) const
{
    return !state.session->scale && rankingChords_ != scaleRankingChords(rankingSource_, *state.session);
}

std::string ScaleChoices::rankingLine() const
{
    if (rankingSource_.recordedChords)
    {
        return recordedChordsRankingText(*rankingSource_.recordedChords);
    }
    return sectionsRankingText(sectionNames(*state_->session, rankingSource_.sections));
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

void ScaleChoices::useDetectedScale(const theory::Scale& scale)
{
    setSongScale(kDetectScaleStep, scale);
    showRows();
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
