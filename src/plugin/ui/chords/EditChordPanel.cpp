// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/EditChordPanel.h"

#include "engine/guitar/ChordShapes.h"
#include "plugin/chords/ChordVariants.h"
#include "plugin/chords/SteppedIndex.h"
#include "plugin/guitar/CommonShapeLists.h"
#include "plugin/ui/Depth.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/ChordDiagram.h"
#include "plugin/ui/components/DiagramLayout.h"

#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kTitle = "Edit chord";
constexpr auto kCloseLabel = "Close";
constexpr auto kCancelLabel = "Cancel";
constexpr auto kKeepLabel = "Keep";
constexpr auto kVariantsHeading = "Chord types";
constexpr auto kNoShapesText =
    "No shapes fit this chord on this tuning. Drag another chord type onto it to replace it.";
constexpr auto kPanelHint = "Step through the shapes to try them. Drag a chord type onto a chord to use it.";
constexpr auto kCountHint = "Click to see all the shapes.";
constexpr auto kPreviousHint = "Try the previous shape.";
constexpr auto kNextHint = "Try the next shape.";
constexpr auto kCloseHint = "Stop editing the chord.";
constexpr auto kCancelHint = "Go back to the shape the chord had.";
constexpr auto kKeepHint = "Keep the shape you are trying.";
constexpr std::int32_t kNoShapesMaxLines = 5;
constexpr std::size_t kVariantColumns = 7;
constexpr ChordCardsOptions kVariantsOptions{.chipHeight = Metrics::kVariantChipHeight,
                                             .gap = Metrics::kVariantChipGap,
                                             .sidePadding = Metrics::kVariantChipSidePadding,
                                             .topPadding = Metrics::kVariantChipTopPadding,
                                             .hint = "Click it to hear it. Drag it onto a chord to use it.",
                                             .wrapsChips = true};

std::vector<guitar::ChordShape> listShapes(const ShapeListRequest& request, const guitar::CommonShapeList& common)
{
    const auto entries = guitar::libraryEntries(request.context, common);
    return guitar::chordShapes(request.chord, request.currentShape, entries, request.context);
}

} // namespace

EditChordPanel::EditChordPanel(Callbacks callbacks)
    : callbacks_(std::move(callbacks)), close_(kCloseLabel, WordButtonStyle::Raised, closeIcon()),
      cancel_(kCancelLabel, WordButtonStyle::Outlined, closeIcon()),
      keep_(kKeepLabel, WordButtonStyle::Raised, checkIcon()),
      stepper_(
          "shape",
          {.onStep = [this](const std::int32_t change) { step(change); }, .onTextClick = [this] { openShapesPopup(); }},
          {.text = {.label = kTitle, .text = kCountHint},
           .previous = {.label = kTitle, .text = kPreviousHint},
           .next = {.label = kTitle, .text = kNextHint}}),
      variants_(callbacks_.variantCards, kVariantColumns, kVariantsOptions),
      shapesPopup_({.onPick = [this](const guitar::Shape& shape) { applyPendingShape(shape); },
                    .onToggleKnown = callbacks_.onToggleKnown,
                    .onKnownShapesOnlyChange = callbacks_.onKnownShapesOnlyChange},
                   kTitle)
{
    close_.onClick = [this] { callbacks_.onClose(); };
    cancel_.onClick = [this] { callbacks_.onCancel(); };
    keep_.onClick = [this] { callbacks_.onKeep(); };
    setHint(close_, {.label = kTitle, .text = kCloseHint});
    setHint(cancel_, {.label = kTitle, .text = kCancelHint});
    setHint(keep_, {.label = kTitle, .text = kKeepHint});
    // Focus stays with the chord row, so its keys keep acting on the chords.
    for (auto* control : std::initializer_list<juce::Component*>{&close_, &cancel_, &keep_, &stepper_})
    {
        disableClickFocus(*control);
        addChildComponent(*control);
    }
    variantsViewport_.setViewedComponent(&variants_, false);
    variantsViewport_.setScrollBarsShown(true, false);
    disableClickFocus(variantsViewport_);
    addAndMakeVisible(variantsViewport_);
}

EditChordPanel::~EditChordPanel()
{
    latestListRequest_.cancel();
}

void EditChordPanel::setChord(EditedChord chord)
{
    if (chord == chord_)
    {
        return;
    }
    const bool knownShapesOnlyChanged = chord_ && chord.knownShapesOnly != chord_->knownShapesOnly;
    chord_ = std::move(chord);
    if (const auto request = shapes_.setChord(shapeListRequest(), chord_->hasPendingEdit))
    {
        requestShapes(*request);
    }
    if (knownShapesOnlyChanged && hasShapes())
    {
        updatePopupList();
    }
    updateVariants();
    updateDisplay();
}

void EditChordPanel::clearChord()
{
    chord_.reset();
    shapes_ = {};
    updateDisplay();
}

ShapeListRequest EditChordPanel::shapeListRequest() const
{
    return {.slotIndex = chord_->slotIndex,
            .chord = chord_->name,
            .currentShape = chord_->shape,
            .context = chord_->context};
}

bool EditChordPanel::hasShapes() const
{
    const auto* list = shapes_.list();
    return list != nullptr && !list->shapes.empty();
}

void EditChordPanel::requestShapes(const ShapeListRequest& request)
{
    worker_.submitLatest<ShapeList>(
        latestListRequest_, *this, [request, common = commonShapesOrEmpty(request.context.profile.tuning)]
        { return ShapeList{.request = request, .shapes = listShapes(request, common)}; },
        [this](ShapeList list)
        {
            shapes_.setList(std::move(list));
            updateDisplay();
        });
}

std::optional<EditChordPanel::DisplayedShape> EditChordPanel::displayedShape() const
{
    if (!chord_ || !chord_->shape)
    {
        return std::nullopt;
    }
    if (displayedShapeIndex_)
    {
        const auto& shape = shapes_.list()->shapes[*displayedShapeIndex_];
        return DisplayedShape{.shape = shape.shape, .fingering = shape.fingering};
    }
    const auto& context = chord_->context;
    return DisplayedShape{.shape = *chord_->shape,
                          .fingering = guitar::fingeringFor(*chord_->shape,
                                                            guitar::ShapeId::of(*chord_->shape, context.profile.tuning),
                                                            *context.library)};
}

bool EditChordPanel::isShapeListEmpty() const
{
    const auto* list = shapes_.list();
    return list != nullptr && list->shapes.empty();
}

void EditChordPanel::step(const std::int32_t change) const
{
    if (!hasShapes())
    {
        return;
    }
    const auto& shapes = shapes_.list()->shapes;
    applyPendingShape(shapes[steppedIndex(displayedShapeIndex_, change, shapes.size())].shape);
}

void EditChordPanel::applyPendingShape(const guitar::Shape& shape) const
{
    callbacks_.onShapeChange(progression::withShape(chord_->name, shape, chord_->context.profile));
}

std::vector<std::int32_t> EditChordPanel::rootStringsOf(const guitar::Shape& shape) const
{
    return shape.stringsPlaying(chord_->name.root().pitchClass(), chord_->context.profile);
}

void EditChordPanel::openShapesPopup()
{
    if (hasShapes())
    {
        updatePopupList();
        shapesPopup_.setModel(shapesPopupModel());
        shapesPopup_.open(*this);
    }
}

// Starring a shape doesn't update the list, so a star clicked by mistake can be clicked again.
void EditChordPanel::updatePopupList()
{
    popupList_ = chord_->knownShapesOnly ? shapes_.listForKnownShapesOnly(chord_->knownShapes) : *shapes_.list();
}

ShapesPopup::Model EditChordPanel::shapesPopupModel() const
{
    const auto& context = chord_->context;
    std::vector<guitar::LibraryCard> cards;
    cards.reserve(popupList_->shapes.size());
    for (const auto& listed : popupList_->shapes)
    {
        const auto inversion = inversionOf(chord_->name, listed.shape, context.profile);
        const auto id = guitar::ShapeId::of(listed.shape, context.profile.tuning);
        cards.push_back({.shape = listed.shape,
                         .fingering = listed.fingering,
                         .category = guitar::ShapeCategory::Generated,
                         .name = inversion ? guitar::chordNameText(*inversion, context) : std::string(),
                         .nameUnderCapo = {},
                         .rootStrings = rootStringsOf(listed.shape),
                         .moved = false,
                         .known = chord_->knownShapes.contains(id)});
    }
    return {.title = textOf(guitar::chordNameText(chord_->name.withoutInversion(), context)) + " shapes",
            .cards = std::move(cards),
            .marks = {.ringedCard = popupList_->indexOf(chord_->shape),
                      .outlinedCard = popupList_->indexOf(shapes_.originalShape())},
            .knownShapesOnly = chord_->knownShapesOnly,
            .mirrored = chord_->mirrored};
}

void EditChordPanel::updateVariants()
{
    const auto& context = chord_->context;
    auto chips = chordVariants(chord_->name, chord_->scale, *context.catalogue, context.options);
    ChipMarks marks;
    for (std::size_t index = 0; index < chips.size(); ++index)
    {
        if (chips[index].chord == chord_->name.withoutBass())
        {
            marks.ringedChip = index;
        }
        if (!callbacks_.variantCards.chordOf(chips[index]).shape)
        {
            marks.chipsWithoutShape.push_back(index);
        }
    }
    variants_.setChips(std::move(chips), std::move(marks));
}

void EditChordPanel::updateDisplay()
{
    displayedShapeIndex_ = hasShapes() ? shapes_.list()->indexOf(chord_->shape) : std::nullopt;
    displayedShape_ = displayedShape();
    const bool hasPendingEdit = chord_ && chord_->hasPendingEdit;
    close_.setVisible(!hasPendingEdit);
    cancel_.setVisible(hasPendingEdit);
    keep_.setVisible(hasPendingEdit);
    stepper_.setVisible(chord_.has_value() && !isShapeListEmpty());
    stepper_.setSteppingEnabled(hasShapes());
    stepper_.setText(hasShapes() ? textOf(shapeCountText(displayedShapeIndex_, shapes_.list()->shapes.size()))
                                 : juce::String());
    if (chord_)
    {
        setHint(*this, {.label = textOf(chord_->nameText), .text = kPanelHint});
    }
    if (!hasShapes())
    {
        shapesPopup_.close();
    }
    else if (shapesPopup_.isVisible())
    {
        shapesPopup_.setModel(shapesPopupModel());
    }
    resized();
    repaint();
}

juce::Rectangle<std::int32_t> EditChordPanel::headerArea() const
{
    return getLocalBounds().withHeight(scaledToFont(*this, Metrics::kScalesHeaderHeight));
}

juce::Rectangle<std::int32_t> EditChordPanel::contentArea() const
{
    const auto gap = scaledToFont(*this, Metrics::kGap);
    return getLocalBounds()
        .withTrimmedTop(headerArea().getHeight() + gap)
        .withTrimmedBottom(gap)
        .withTrimmedLeft(scaledToFont(*this, Metrics::kShapeColumnInset))
        .withTrimmedRight(Metrics::kGutter);
}

juce::Rectangle<std::int32_t> EditChordPanel::shapeArea() const
{
    return contentArea().withWidth(scaledToFont(*this, Metrics::kShapeDiagramWidth));
}

juce::Rectangle<std::int32_t> EditChordPanel::variantsArea() const
{
    return contentArea().withLeft(shapeArea().getRight() + scaledToFont(*this, Metrics::kShapeColumnGap));
}

juce::Rectangle<std::int32_t> EditChordPanel::variantsHeadingArea() const
{
    return variantsArea()
        .withTrimmedLeft(static_cast<std::int32_t>(Metrics::kOutlineWidth) +
                         scaledToFont(*this, Metrics::kVariantsInset))
        .withHeight(scaledToFont(*this, Metrics::kVariantsHeadingHeight));
}

juce::Rectangle<std::int32_t> EditChordPanel::nameArea() const
{
    const auto area = shapeArea().withHeight(nameHeight());
    const auto centre = gridCentreX();
    return area.reduced(std::abs(centre - area.getCentreX()), 0).withCentre({centre, area.getCentreY()});
}

juce::Rectangle<std::int32_t> EditChordPanel::stepperBarArea() const
{
    const auto width =
        scaledToFont(*this, Metrics::kShapeStepperWidth) + 2 * scaledToFont(*this, Metrics::kStepperBarPadding);
    return {gridCentreX() - width / 2, juce::roundToInt(diagramArea().getBottom()), width, stepperBarHeight()};
}

std::int32_t EditChordPanel::gridCentreX() const
{
    const auto diagram = diagramArea();
    const auto centre = displayedShape_ ? chordDiagramFrame(*this, diagram, displayedShape_->shape, true).gridCentreX()
                                        : diagram.getCentreX();
    return juce::roundToInt(centre);
}

std::int32_t EditChordPanel::nameHeight() const
{
    return scaledToFont(*this, Metrics::kEditedChordNameHeight);
}

std::int32_t EditChordPanel::stepperBarHeight() const
{
    return scaledToFont(*this, Metrics::kControlHeight) + 2 * scaledToFont(*this, Metrics::kStepperBarPadding);
}

juce::Rectangle<float> EditChordPanel::diagramArea() const
{
    const auto available = shapeArea().withTrimmedTop(nameHeight()).withTrimmedBottom(stepperBarHeight()).toFloat();
    const auto strings = chord_ ? chord_->context.profile.tuning.stringCount() : 0;
    const auto height = displayedShape_
                            ? chordDiagramHeight(*this, available.getWidth(), displayedShape_->shape, true)
                            : diagramHeight(available.getWidth(), strings, kMinimumDiagramRows, fontScaleOf(*this));
    return available.withHeight(std::min(available.getHeight(), height));
}

void EditChordPanel::resized()
{
    const auto gap = scaledToFont(*this, Metrics::kGap);
    auto buttons = headerArea().reduced(Metrics::kGutter, 0);
    const auto buttonHeight = scaledToFont(*this, Metrics::kControlHeight);
    const auto placeRight = [&](WordButton& button)
    {
        button.setBounds(buttons.removeFromRight(button.preferredWidth())
                             .withSizeKeepingCentre(button.preferredWidth(), buttonHeight));
        buttons.removeFromRight(gap);
    };
    placeRight(close_);
    buttons = headerArea().reduced(Metrics::kGutter, 0);
    placeRight(keep_);
    placeRight(cancel_);
    stepper_.setBounds(stepperBarArea().reduced(scaledToFont(*this, Metrics::kStepperBarPadding)));
    layOutVariants();
}

void EditChordPanel::layOutVariants()
{
    const auto headingArea = variantsHeadingArea();
    const auto variantsGridArea = headingArea.withTop(headingArea.getBottom() + scaledToFont(*this, Metrics::kGap))
                                      .withBottom(variantsArea().getBottom());
    setScrollAreaBounds(variantsViewport_, variantsGridArea);
    const auto columns = static_cast<std::int32_t>(kVariantColumns);
    const auto maxWidth = columns * scaledToFont(*this, Metrics::kVariantChipMaxWidth) +
                          (columns - 1) * scaledToFont(*this, Metrics::kVariantChipGap);
    const auto height = variants_.preferredHeight();
    const bool needsScrollBar = height > variantsViewport_.getHeight();
    const auto visibleWidth =
        variantsViewport_.getWidth() - (needsScrollBar ? variantsViewport_.getScrollBarThickness() : 0);
    variants_.setSize(std::min({variantsGridArea.getWidth(), maxWidth, visibleWidth}), height);
}

void EditChordPanel::lookAndFeelChanged()
{
    variantsViewport_.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, paletteOf(*this).secondaryText);
}

void EditChordPanel::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    paintSurfaceShadow(g, palette, headerArea().toFloat());
    paintRaisedSurface(g, palette, headerArea().toFloat());
    drawTitle(g, *this, kTitle, headerArea().reduced(Metrics::kGutter, 0));
    if (!chord_)
    {
        return;
    }
    g.setColour(palette.outline);
    g.fillRect(variantsArea().withWidth(static_cast<std::int32_t>(Metrics::kOutlineWidth)));
    drawTitle(g, *this, kVariantsHeading, variantsHeadingArea());
    g.setColour(palette.text);
    g.setFont(scaledFont(*this, Metrics::kEditedChordNameFontSize, FontWeight::Bold));
    g.drawText(textOf(chord_->nameText), nameArea(), juce::Justification::centred, true);
    if (isShapeListEmpty())
    {
        g.setFont(textFont(*this));
        g.setColour(palette.secondaryText);
        g.drawFittedText(kNoShapesText, diagramArea().toNearestInt(), juce::Justification::centredTop,
                         kNoShapesMaxLines, 1.0f);
        return;
    }
    const auto stepperBar = stepperBarArea().toFloat();
    paintSurfaceShadow(g, palette, stepperBar);
    paintRaisedSurface(g, palette, stepperBar);
    if (const auto& shape = displayedShape_)
    {
        const auto rootStrings = rootStringsOf(shape->shape);
        auto style = diagramStyle(palette, palette.background);
        style.mirrored = chord_->mirrored;
        style.rootStrings = rootStrings;
        drawChordDiagram(g, *this, diagramArea(), shape->shape, shape->fingering, style);
    }
}

} // namespace guitarcomposer::plugin
