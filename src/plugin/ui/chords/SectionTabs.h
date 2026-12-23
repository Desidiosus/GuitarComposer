// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
#include "plugin/chords/TabRowLayout.h"
#include "plugin/ui/components/HoverScrollViewport.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct PixelGrid;

inline constexpr auto kSectionsHintLabel = "Sections";

struct SectionTab
{
    session::SectionId id{};
    std::string name;
    std::optional<session::SectionRole> role{};
    bool cleared = false;
    bool hasChords = false;

    bool operator==(const SectionTab&) const = default;
};

struct SectionTabsModel
{
    std::vector<SectionTab> tabs;
    session::SectionId currentSection{};
    std::vector<session::SectionId> selectedSections;

    bool operator==(const SectionTabsModel&) const = default;
};

class SectionTabs final : public juce::Component, public juce::FileDragAndDropTarget
{
  public:
    struct Callbacks
    {
        std::function<void(session::SectionId)> onOpen;
        std::function<void(session::SectionId)> onSelectionToggle;
        std::function<void(session::SectionId)> onDetectRequest;
        std::function<void()> onAdd;
        std::function<void(session::SectionId, std::string)> onRename;
        std::function<void(session::SectionId)> onDuplicate;
        std::function<void(session::SectionId)> onClearRequest;
        std::function<void(session::SectionId)> onDeleteRequest;
        std::function<void(const juce::File&)> onFileDrop;
    };

    explicit SectionTabs(Callbacks callbacks);

    void setModel(SectionTabsModel model);
    /// Excludes Metrics::kOpenTabOverlap. Make the tabs that much taller, so the open tab extends into the
    /// section bar.
    [[nodiscard]] std::int32_t preferredHeight() const;
    [[nodiscard]] std::int32_t spaceAboveTabs() const;

    void resized() override;
    void lookAndFeelChanged() override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, std::int32_t x, std::int32_t y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, std::int32_t x, std::int32_t y) override;

  private:
    class Strip final : public Component
    {
      public:
        explicit Strip(SectionTabs& owner);

        void paint(juce::Graphics& g) override;
        void mouseMove(const juce::MouseEvent& event) override;
        void mouseExit(const juce::MouseEvent& event) override;
        void mouseDown(const juce::MouseEvent& event) override;
        void mouseUp(const juce::MouseEvent& event) override;
        void mouseDoubleClick(const juce::MouseEvent& event) override;

      private:
        SectionTabs& owner_;
        std::optional<session::SectionId> pressed_;
    };

    class AddTab final : public juce::Button
    {
      public:
        explicit AddTab(SectionTabs& owner);

        void mouseUp(const juce::MouseEvent& event) override;

      protected:
        void paintButton(juce::Graphics& g, bool highlighted, bool down) override;

      private:
        SectionTabs& owner_;
    };

    class NameField final : public juce::TextEditor
    {
      public:
        explicit NameField(SectionTabs& owner) : owner_(owner) {}

        bool canModalEventBeSentToComponent(const Component* target) override;
        void inputAttemptWhenModal() override;

      private:
        SectionTabs& owner_;
    };

    void relayout();
    void scrollIntoView(std::size_t index);
    [[nodiscard]] std::optional<std::size_t> tabAt(juce::Point<float> position) const;
    [[nodiscard]] std::optional<std::size_t> indexOf(session::SectionId id) const;
    [[nodiscard]] juce::Rectangle<float> tabBounds(std::size_t index) const;
    [[nodiscard]] float tabHeight() const;
    [[nodiscard]] float roleLineAreaHeight() const;
    [[nodiscard]] float roleLineHeight() const;
    [[nodiscard]] bool full() const;
    [[nodiscard]] std::optional<session::SectionId> idAt(juce::Point<float> position) const;
    void setHover(std::optional<session::SectionId> id);
    void setFileHovering(bool hovering);
    void repaintTab(std::optional<session::SectionId> id);
    void showHoverHint();
    void showTabMenu(std::size_t index);
    void startRename(session::SectionId id);
    void placeNameField();
    std::optional<session::SectionId> endRename();
    void commitRename();
    void paintTab(juce::Graphics& g, std::size_t index) const;
    void paintAddTab(juce::Graphics& g, juce::Rectangle<float> area, bool highlighted) const;
    void paintBlockedAddTab(juce::Graphics& g, juce::Rectangle<float> tab, const PixelGrid& pixels) const;

    Callbacks callbacks_;
    SectionTabsModel model_;
    TabRowLayout layout_;
    std::optional<session::SectionId> hovered_;
    bool fileHovering_ = false;
    HoverScrollViewport viewport_;
    Strip strip_{*this};
    AddTab add_{*this};
    NameField nameField_{*this};
    std::optional<session::SectionId> renaming_;
};

} // namespace guitarcomposer::plugin
