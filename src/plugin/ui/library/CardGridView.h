// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "plugin/ui/library/CardGridLayout.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

class CardGridView final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(const guitar::LibraryCard&)> onPlay;
        std::function<void(const guitar::LibraryCard&)> onToggleKnown;
    };

    explicit CardGridView(Callbacks callbacks);

    void setCards(std::vector<guitar::LibraryCard> cards, bool withHeadings, bool mirrored);
    void setWaitingForCards(bool waiting);
    void layOut(std::int32_t width);

    void paint(juce::Graphics& g) override;
    void moved() override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

  private:
    struct Target
    {
        std::size_t card = 0;
        bool star = false;

        bool operator==(const Target&) const = default;
    };

    struct CardGroups
    {
        std::vector<std::size_t> sizes;
        std::vector<juce::String> headings;
    };

    [[nodiscard]] bool isNoMatchVisible() const;
    [[nodiscard]] static CardGroups cardGroups(const std::vector<guitar::LibraryCard>& cards, bool byCategory);
    [[nodiscard]] std::int32_t tallestCardHeight(std::int32_t cardWidth) const;
    [[nodiscard]] std::optional<Target> targetAt(juce::Point<std::int32_t> position) const;
    void setHovered(const std::optional<Target>& target);
    void hoverUnderMouse();
    void repaintCard(std::size_t card);
    void setHintFor(const std::optional<Target>& target);
    void paintNoMatch(juce::Graphics& g) const;
    void paintHeading(juce::Graphics& g, const GridItem& item) const;
    void paintCard(juce::Graphics& g, const GridItem& item) const;

    Callbacks callbacks_;
    std::vector<guitar::LibraryCard> cards_;
    CardGroups groups_;
    bool mirrored_ = false;
    bool waitingForCards_ = false;
    CardGrid grid_;
    std::optional<Target> hovered_;
    std::optional<std::size_t> pressedStar_;
};

} // namespace guitarcomposer::plugin
