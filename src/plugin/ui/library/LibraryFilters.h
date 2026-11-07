// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "engine/theory/DisplayOptions.h"
#include "plugin/ui/library/ChordGroupMenu.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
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
    class Chips final : public Component
    {
      public:
        explicit Chips(const std::vector<juce::String>& names);

        std::function<void(std::size_t)> onChange;
        [[nodiscard]] std::int32_t heightFor(std::int32_t width) const;
        void resized() override;

      private:
        class Chip final : public juce::Button
        {
          public:
            explicit Chip(const juce::String& name);

          protected:
            void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;
        };

        void chipClicked(std::size_t index);
        [[nodiscard]] std::vector<juce::Rectangle<std::int32_t>> chipBounds(std::int32_t rowWidth) const;

        std::vector<std::unique_ptr<Chip>> chips_;
        std::size_t chosen_ = 0;
    };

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
    void rootChanged();
    void notify() const;
    [[nodiscard]] juce::String knownText() const;
    [[nodiscard]] std::int32_t headingHeight() const;

    std::function<void(const guitar::LibraryFilter&)> changed_;
    guitar::LibraryFilter filter_;
    theory::DisplayOptions options_;
    guitar::KnownCounts counts_;

    juce::TextEditor search_;
    ClearButton clear_;
    Chips show_;
    juce::ComboBox root_;
    ChordGroupMenu chordType_;
    Chips position_;
    Chips known_;
    std::vector<std::pair<juce::String, juce::Rectangle<std::int32_t>>> headings_;
    juce::Rectangle<std::int32_t> countArea_;
};

} // namespace guitarcomposer::plugin
