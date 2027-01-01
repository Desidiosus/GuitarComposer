// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "engine/guitar/shapes/Shape.h"
#include "engine/guitar/shapes/ShapeLibrary.h"
#include "engine/progression/Chord.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/EngineWorker.h"
#include "plugin/chords/ShapeList.h"
#include "plugin/ui/chords/ChordCards.h"
#include "plugin/ui/chords/ShapesPopup.h"
#include "plugin/ui/components/StepperField.h"
#include "plugin/ui/components/WordButton.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct EditedChord
{
    std::size_t slotIndex = 0;
    theory::Chord name;
    std::string nameText;
    std::optional<guitar::Shape> shape;
    guitar::LibraryContext context;
    guitar::KnownShapes knownShapes;
    bool knownShapesOnly = false;
    bool hasPendingEdit = false;
    bool mirrored = false;
    std::optional<theory::Scale> scale;

    bool operator==(const EditedChord&) const = default;
};

class EditChordPanel final : public juce::Component
{
  public:
    struct Callbacks
    {
        std::function<void(const progression::Chord& chord)> onShapeChange;
        std::function<void(const guitar::LibraryCard& card)> onToggleKnown;
        std::function<void(bool knownShapesOnly)> onKnownShapesOnlyChange;
        std::function<void()> onKeep;
        std::function<void()> onCancel;
        std::function<void()> onClose;
        ChordCards::Callbacks variantCards;
    };

    explicit EditChordPanel(Callbacks callbacks);
    ~EditChordPanel() override;

    void setChord(EditedChord chord);
    void clearChord();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

  private:
    struct DisplayedShape
    {
        guitar::Shape shape;
        guitar::Fingering fingering;
    };

    [[nodiscard]] ShapeListRequest shapeListRequest() const;
    void requestShapes(const ShapeListRequest& request);
    [[nodiscard]] bool hasShapes() const;
    [[nodiscard]] std::optional<DisplayedShape> displayedShape() const;
    [[nodiscard]] bool isShapeListEmpty() const;
    void step(std::int32_t change) const;
    void applyPendingShape(const guitar::Shape& shape) const;
    void openShapesPopup();
    void updatePopupList();
    [[nodiscard]] std::vector<std::int32_t> rootStringsOf(const guitar::Shape& shape) const;
    [[nodiscard]] ShapesPopup::Model shapesPopupModel() const;
    void updateVariants();
    void updateDisplay();
    void layOutVariants();
    [[nodiscard]] juce::Rectangle<std::int32_t> headerArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> contentArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> shapeArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> variantsArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> variantsHeadingArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> nameArea() const;
    [[nodiscard]] juce::Rectangle<float> diagramArea() const;
    [[nodiscard]] juce::Rectangle<std::int32_t> stepperBarArea() const;
    [[nodiscard]] std::int32_t nameHeight() const;
    [[nodiscard]] std::int32_t stepperBarHeight() const;
    [[nodiscard]] std::int32_t gridCentreX() const;

    Callbacks callbacks_;
    std::optional<EditedChord> chord_;
    EditedChordShapes shapes_;
    std::optional<ShapeList> popupList_;
    std::optional<std::size_t> displayedShapeIndex_;
    std::optional<DisplayedShape> displayedShape_;
    WordButton close_;
    WordButton cancel_;
    WordButton keep_;
    StepperField stepper_;
    ChordCards variants_;
    juce::Viewport variantsViewport_;
    ShapesPopup shapesPopup_;
    LatestRequest latestListRequest_;
    EngineWorker worker_;
};

} // namespace guitarcomposer::plugin
