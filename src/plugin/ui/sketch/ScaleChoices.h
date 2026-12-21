// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Sketch.h"
#include "engine/sketch/SketchChord.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/scales/ScaleFinder.h"
#include "plugin/PluginProcessor.h"
#include "plugin/sketch/SectionSelection.h"
#include "plugin/ui/AuditionHandle.h"
#include "plugin/ui/sketch/ScalesPanel.h"
#include "plugin/ui/sketch/SketchViewState.h"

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
        std::function<void()> editStarted;
        std::function<void()> edited;
    };

    ScaleChoices(GuitarComposerProcessor& processor, Callbacks callbacks);

    [[nodiscard]] ScalesPanel& panel();

    void show(const SketchViewState& state);
    void detectFrom(std::vector<sketch::SectionId> sections);
    void showPlayback();

  private:
    [[nodiscard]] ScalesPanel::Callbacks panelCallbacks();
    void showRows();
    [[nodiscard]] bool rerankedByChords(const SketchViewState& state) const;
    [[nodiscard]] std::string rankingLine() const;
    [[nodiscard]] AvailableDetectSources detectChoicesNow() const;
    void pick(const theory::Scale& scale);
    void setSongScale(std::string_view stepName, const theory::Scale& scale) const;
    void audition(const theory::Scale& scale);

    GuitarComposerProcessor& processor_;
    Callbacks callbacks_;
    ScalesPanel panel_;
    std::optional<SketchViewState> state_;
    theory::ScaleFilters filters_;
    std::vector<sketch::SectionId> rankedBy_;
    std::optional<std::vector<sketch::SketchChord>> rankedChords_;
    AuditionHandle scaleAudition_;
};

} // namespace guitarcomposer::plugin
