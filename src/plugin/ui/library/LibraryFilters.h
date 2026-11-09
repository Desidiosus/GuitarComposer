// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "engine/theory/DisplayOptions.h"
#include "plugin/ui/components/ChipChoice.h"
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
    explicit LibraryFilters(std::function<void(const guitar::LibraryFilter&)> changed);

    void setCounts(guitar::KnownCounts counts);
    void setDisplayOptions(const theory::DisplayOptions& options);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override;

  private:
    class ClearButton final : public juce::Button
    {
      public:
        ClearButton();

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
    };

    void searchChanged();
    void followSearchedChord();
    void clearSearch();
    void notify() const;
    [[nodiscard]] juce::String knownText() const;
    [[nodiscard]] std::int32_t headingHeight() const;

    std::function<void(const guitar::LibraryFilter&)> changed_;
    guitar::LibraryFilter filter_;
    theory::DisplayOptions options_;
    guitar::KnownCounts counts_;

    juce::TextEditor search_;
    ClearButton clear_;
    ValueChoice<guitar::ShowFilter, ChipChoice> show_{{{.value = guitar::ShowFilter::All, .option = "All"},
                                                       {.value = guitar::ShowFilter::Common, .option = "Common"},
                                                       {.value = guitar::ShowFilter::Open, .option = "Open"},
                                                       {.value = guitar::ShowFilter::Movable, .option = "Movable"}}};
    ValueMenu<std::optional<std::int32_t>> root_;
    ChordGroupMenu chordType_;
    ValueChoice<guitar::NeckPosition, ChipChoice> position_{
        {{.value = guitar::NeckPosition::Any, .option = "Any"},
         {.value = guitar::NeckPosition::Open, .option = "Open"},
         {.value = guitar::NeckPosition::FirstFrets,
          .option = juce::String::fromUTF8("Frets 1\xe2\x80\x93"
                                           "5")},
         {.value = guitar::NeckPosition::MiddleFrets,
          .option = juce::String::fromUTF8("5\xe2\x80\x93"
                                           "9")},
         {.value = guitar::NeckPosition::HighFrets, .option = "9+"}}};
    ValueChoice<guitar::KnownFilter, ChipChoice> known_{{{.value = guitar::KnownFilter::All, .option = "All"},
                                                         {.value = guitar::KnownFilter::Known, .option = "Known only"},
                                                         {.value = guitar::KnownFilter::NotYet, .option = "Not yet"}}};
    std::vector<std::pair<juce::String, juce::Rectangle<std::int32_t>>> headings_;
    juce::Rectangle<std::int32_t> countArea_;
};

} // namespace guitarcomposer::plugin
