// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/Chord.h"
#include "engine/session/Session.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/scales/ScaleFinder.h"
#include "plugin/PluginProcessor.h"
#include "plugin/chords/ScaleRanking.h"
#include "plugin/chords/SectionSelection.h"
#include "plugin/ui/AuditionHandle.h"
#include "plugin/ui/chords/ChordsViewState.h"
#include "plugin/ui/chords/ScalesPanel.h"

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::plugin
{

class ScaleChoices
{
  public:
    struct Callbacks
    {
        std::function<void()> onEditStart;
        std::function<void()> onEdit;
        std::function<void(WorkAreaPanel panel)> onPanelChange;
    };

    ScaleChoices(GuitarComposerProcessor& processor, Callbacks callbacks);

    [[nodiscard]] ScalesPanel& panel();

    void setState(const ChordsViewState& state);
    void detectFromSections(std::vector<session::SectionId> sections);
    void detectFromRecordedChords(std::vector<progression::Chord> chords);
    void checkAuditionEnded();

  private:
    [[nodiscard]] ScalesPanel::Callbacks panelCallbacks();
    void showRows();
    [[nodiscard]] bool rerankedByChords(const ChordsViewState& state) const;
    [[nodiscard]] std::string rankingLine() const;
    [[nodiscard]] AvailableDetectSources detectChoicesNow() const;
    void pick(const theory::Scale& scale);
    void setSongScale(std::string_view stepName, const theory::Scale& scale) const;
    void useDetectedScale(const theory::Scale& scale);
    void audition(const theory::Scale& scale);

    GuitarComposerProcessor& processor_;
    Callbacks callbacks_;
    ScalesPanel panel_;
    std::optional<ChordsViewState> state_;
    theory::ScaleFilters filters_;
    ScaleRankingSource rankingSource_;
    std::optional<std::vector<progression::Chord>> rankingChords_;
    AuditionHandle scaleAudition_;
};

} // namespace guitarcomposer::plugin
