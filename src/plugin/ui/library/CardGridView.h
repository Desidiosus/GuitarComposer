// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/PixelGrid.h"
#include "plugin/ui/library/CardGridLayout.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

struct CardMarks
{
    std::optional<std::size_t> ringedCard;
    std::optional<std::size_t> outlinedCard;
};

class CardGridView final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(const guitar::LibraryCard&)> onClick;
        /// Leave empty for cards without the star.
        std::function<void(const guitar::LibraryCard&)> onToggleKnown;
    };

    /// The label of \p clickHint names the cards without a name.
    CardGridView(Callbacks callbacks, Hint clickHint, juce::String emptyText);

    void setCards(std::vector<guitar::LibraryCard> cards, bool withHeadings, bool mirrored);
    void setMarks(const CardMarks& marks);
    [[nodiscard]] const CardMarks& marks() const;
    [[nodiscard]] std::optional<juce::Rectangle<std::int32_t>> cardBounds(std::size_t card) const;
    void setWaitingForCards(bool waiting);
    void layOut(const juce::Viewport& viewport);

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

    [[nodiscard]] bool isEmptyTextVisible() const;
    [[nodiscard]] bool isStarVisible() const;
    [[nodiscard]] static CardGroups cardGroups(const std::vector<guitar::LibraryCard>& cards, bool byCategory);
    [[nodiscard]] std::int32_t tallestCardHeight(std::int32_t cardWidth) const;
    [[nodiscard]] std::optional<Target> targetAt(juce::Point<std::int32_t> position) const;
    void setHovered(const std::optional<Target>& target);
    void hoverUnderMouse();
    void repaintCard(std::size_t card);
    void setHintFor(const std::optional<Target>& target);
    void paintEmptyText(juce::Graphics& g) const;
    void paintHeading(juce::Graphics& g, const GridItem& item) const;
    void paintCard(juce::Graphics& g, const GridItem& item) const;
    void paintName(juce::Graphics& g, const guitar::LibraryCard& card, juce::Rectangle<std::int32_t> area,
                   juce::Rectangle<std::int32_t> star) const;
    void paintCardBorder(juce::Graphics& g, std::size_t card, juce::Rectangle<float> frame,
                         const PixelGrid& pixels) const;

    Callbacks callbacks_;
    Hint clickHint_;
    juce::String emptyText_;
    CardMarks marks_;
    std::vector<guitar::LibraryCard> cards_;
    CardGroups groups_;
    bool mirrored_ = false;
    bool waitingForCards_ = false;
    CardGrid grid_;
    std::optional<Target> hovered_;
    std::optional<std::size_t> pressedStar_;
};

} // namespace guitarcomposer::plugin
