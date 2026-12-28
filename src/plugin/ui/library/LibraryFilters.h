// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "engine/guitar/instrument/Tuning.h"
#include "engine/theory/DisplayOptions.h"
#include "plugin/Utf8Text.h"
#include "plugin/ui/components/SearchField.h"
#include "plugin/ui/components/ValueChoice.h"
#include "plugin/ui/components/ValueMenu.h"
#include "plugin/ui/library/ChordGroupMenu.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

class LibraryFilters final : public juce::Component
{
  public:
    explicit LibraryFilters(std::function<void(const guitar::LibraryFilter&)> onChange);

    void setCounts(guitar::KnownCounts counts);
    void setDisplayOptions(const theory::DisplayOptions& options);
    void setTuningAndCapo(const guitar::Tuning& tuning, std::int32_t capo);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;

  private:
    void searchChanged(const juce::String& text);
    void followSearchedChord();
    void notify() const;
    [[nodiscard]] juce::String knownText() const;

    std::function<void(const guitar::LibraryFilter&)> onChange_;
    guitar::LibraryFilter filter_;
    guitar::KnownCounts counts_;

    SearchField search_;
    ValueChoice<guitar::ShowFilter> show_{{{.value = guitar::ShowFilter::All, .option = {"All"}},
                                           {.value = guitar::ShowFilter::Common, .option = {"Common"}},
                                           {.value = guitar::ShowFilter::Open, .option = {"Open"}},
                                           {.value = guitar::ShowFilter::Movable, .option = {"Movable"}}}};
    ValueMenu<std::optional<std::int32_t>> root_;
    ChordGroupMenu chordType_;
    ValueChoice<guitar::NeckPosition> position_{{{.value = guitar::NeckPosition::Any, .option = {"Any"}},
                                                 {.value = guitar::NeckPosition::Open, .option = {"Open"}},
                                                 {.value = guitar::NeckPosition::FirstFrets,
                                                  .option = textOf("Frets 1\xe2\x80\x93"
                                                                   "5")},
                                                 {.value = guitar::NeckPosition::MiddleFrets,
                                                  .option = textOf("5\xe2\x80\x93"
                                                                   "9")},
                                                 {.value = guitar::NeckPosition::HighFrets, .option = {"9+"}}}};
    ValueChoice<guitar::KnownFilter> known_{{{.value = guitar::KnownFilter::All, .option = {"All"}},
                                             {.value = guitar::KnownFilter::Known, .option = {"Known only"}},
                                             {.value = guitar::KnownFilter::NotKnown, .option = {"Not yet"}}}};
    std::vector<std::pair<juce::String, juce::Rectangle<std::int32_t>>> labels_;
    juce::String tuningAndCapo_;
    juce::Rectangle<std::int32_t> tuningAndCapoArea_;
    juce::Rectangle<std::int32_t> countArea_;
};

} // namespace guitarcomposer::plugin
