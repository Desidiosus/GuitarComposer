// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/SectionTabs.h"

#include "engine/sketch/Sketch.h"
#include "plugin/ScrollRange.h"
#include "plugin/midi/MidiFileImport.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/sketch/RoleColours.h"

#include <algorithm>
#include <format>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

const juce::String kTabHint{std::format(
    "Click to show this section's chords. {} to select several. Double-click to rename it. Right-click for more.",
    kCommandClick)};
constexpr auto kAddHint = "Add an empty section.";
const juce::String kFullHint{std::format("A sketch holds up to {} sections.", sketch::kMaxSections)};
constexpr auto kAddLabel = "+";
constexpr std::int32_t kAddTabWidth = 40;
constexpr std::int32_t kWheelScrollStep = 21;
constexpr float kClosedLineMix = 0.5f;
constexpr float kHoveredFillMix = 0.5f;

enum class TabMenuItem : std::int32_t
{
    Detect = 1,
    Rename,
    Duplicate,
    Clear,
    Delete
};

std::int32_t idOf(const TabMenuItem item)
{
    return static_cast<std::int32_t>(item);
}

juce::Path topRoundedTab(const juce::Rectangle<float> area)
{
    auto path = topRoundedEdge(area);
    path.closeSubPath();
    return path;
}

juce::Rectangle<float> outlineArea(const juce::Rectangle<float> area, const float lineWidth)
{
    return area.reduced(lineWidth / 2, 0.0f).withTrimmedTop(lineWidth / 2);
}

enum class TabLook
{
    Open,
    Selected,
    Closed,
    Hovered
};

TabLook lookOf(const SectionTabsModel& model, const sketch::SectionId id, const bool hovered)
{
    if (id == model.open)
    {
        return TabLook::Open;
    }
    if (std::ranges::contains(model.selected, id))
    {
        return TabLook::Selected;
    }
    return hovered ? TabLook::Hovered : TabLook::Closed;
}

juce::Colour tabFill(const Palette& palette, const TabLook look)
{
    switch (look)
    {
    case TabLook::Open:
        return palette.barTop;
    case TabLook::Selected:
        return palette.selectedRow;
    case TabLook::Closed:
        return palette.closedTab;
    case TabLook::Hovered:
        return palette.closedTab.interpolatedWith(palette.barTop, kHoveredFillMix);
    }
    std::unreachable();
}

juce::Colour nameColour(const Palette& palette, const TabLook look)
{
    switch (look)
    {
    case TabLook::Open:
    case TabLook::Hovered:
        return palette.bone;
    case TabLook::Selected:
        return palette.onSelectedRow;
    case TabLook::Closed:
        return palette.parchment;
    }
    std::unreachable();
}

juce::Rectangle<float> tabShapeArea(const juce::Rectangle<float> bounds, const TabLook look)
{
    if (look == TabLook::Open)
    {
        return bounds.withBottom(bounds.getBottom() + static_cast<float>(Metrics::kOpenSectionTabOverlap));
    }
    return bounds.withTrimmedBottom(Metrics::kOutlineWidth);
}

} // namespace

SectionTabs::Strip::Strip(SectionTabs& owner) : owner_(owner)
{
    setHint(*this, {.label = kSectionsHintLabel, .text = kTabHint});
}

void SectionTabs::Strip::paint(juce::Graphics& g)
{
    for (std::size_t index = 0; index < owner_.model_.tabs.size(); ++index)
    {
        owner_.paintTab(g, index);
    }
}

void SectionTabs::Strip::mouseMove(const juce::MouseEvent& event)
{
    owner_.setHover(owner_.idAt(event.position));
}

void SectionTabs::Strip::mouseExit(const juce::MouseEvent&)
{
    owner_.setHover(std::nullopt);
}

void SectionTabs::Strip::mouseDown(const juce::MouseEvent& event)
{
    const auto tab = owner_.tabAt(event.position);
    pressed_ = tab ? std::optional(owner_.model_.tabs[*tab].id) : std::nullopt;
    owner_.commitRename();
    if (tab && event.mods.isPopupMenu())
    {
        owner_.showTabMenu(*tab);
    }
}

void SectionTabs::Strip::mouseDoubleClick(const juce::MouseEvent& event)
{
    if (const auto tab = owner_.tabAt(event.position); tab && !event.mods.isPopupMenu() && !event.mods.isCommandDown())
    {
        owner_.startRename(owner_.model_.tabs[*tab].id);
    }
}

// Committing a rename on mouse down can resize the tabs, so open the tab that was pressed.
void SectionTabs::Strip::mouseUp(const juce::MouseEvent& event)
{
    const auto pressed = std::exchange(pressed_, std::nullopt);
    if (!pressed || event.mods.isPopupMenu() || event.mouseWasDraggedSinceMouseDown())
    {
        return;
    }
    if (const auto& callback =
            event.mods.isCommandDown() ? owner_.callbacks_.selectionToggled : owner_.callbacks_.opened)
    {
        callback(*pressed);
    }
}

SectionTabs::AddTab::AddTab(SectionTabs& owner) : Button({}), owner_(owner)
{
    setWantsKeyboardFocus(false);
    onClick = [this]
    {
        owner_.commitRename();
        if (!owner_.full() && owner_.callbacks_.added)
        {
            owner_.callbacks_.added();
        }
    };
}

void SectionTabs::AddTab::mouseUp(const juce::MouseEvent& event)
{
    Button::mouseUp(event);
    owner_.commitRename();
}

void SectionTabs::AddTab::paintButton(juce::Graphics& g, const bool highlighted, bool)
{
    owner_.paintAddTab(g, getLocalBounds().toFloat(), highlighted);
}

// Committing can resize the tabs, so the strip and the add button get the click first.
bool SectionTabs::NameField::canModalEventBeSentToComponent(const Component* target)
{
    return target == &owner_.strip_ || target == &owner_.add_;
}

void SectionTabs::NameField::inputAttemptWhenModal()
{
    owner_.commitRename();
}

SectionTabs::SectionTabs(Callbacks callbacks) : callbacks_(std::move(callbacks))
{
    viewport_.setWantsKeyboardFocus(false);
    viewport_.setScrollBarPosition(true, false);
    viewport_.setSingleStepSizes(kWheelScrollStep, kWheelScrollStep);
    viewport_.setViewedComponent(&strip_, false);
    addAndMakeVisible(viewport_);
    addAndMakeVisible(add_);

    nameField_.setMultiLine(false);
    centreTextVertically(nameField_, juce::Justification::centredLeft);
    nameField_.setInputRestrictions(sketch::kMaxSectionNameLength);
    nameField_.setSelectAllWhenFocused(true);
    nameField_.onReturnKey = [this] { commitRename(); };
    nameField_.onEscapeKey = [this] { endRename(); };
    nameField_.onFocusLost = [this] { commitRename(); };
    strip_.addChildComponent(nameField_);
}

void SectionTabs::showTabMenu(const std::size_t index)
{
    const bool onlyTab = model_.tabs.size() == 1;
    auto menu = themedMenu(*this);
    menu.addItem(idOf(TabMenuItem::Detect), "Detect scale from this section", model_.tabs[index].hasChords);
    menu.addSeparator();
    menu.addItem(idOf(TabMenuItem::Rename), "Rename");
    menu.addItem(idOf(TabMenuItem::Duplicate), "Duplicate", !full());
    menu.addItem(idOf(TabMenuItem::Clear), "Clear", !model_.tabs[index].cleared);
    menu.addSeparator();
    menu.addItem(idOf(TabMenuItem::Delete), "Delete", !onlyTab);
    const auto area = strip_.localAreaToGlobal(tabBounds(index)).toNearestInt();
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&strip_).withTargetScreenArea(area),
                       [safe = SafePointer(this), id = model_.tabs[index].id](const std::int32_t chosen)
                       {
                           if (safe == nullptr || !safe->indexOf(id))
                           {
                               return;
                           }
                           const auto& callbacks = safe->callbacks_;
                           switch (static_cast<TabMenuItem>(chosen))
                           {
                           case TabMenuItem::Detect:
                               callbacks.detectAsked(id);
                               break;
                           case TabMenuItem::Rename:
                               safe->startRename(id);
                               break;
                           case TabMenuItem::Duplicate:
                               callbacks.duplicated(id);
                               break;
                           case TabMenuItem::Clear:
                               callbacks.clearAsked(id);
                               break;
                           case TabMenuItem::Delete:
                               callbacks.deleteAsked(id);
                               break;
                           default:
                               break;
                           }
                       });
}

void SectionTabs::startRename(const sketch::SectionId id)
{
    const auto index = indexOf(id);
    if (!index)
    {
        return;
    }
    scrollToShow(*index);
    renaming_ = id;
    nameField_.setFont(boldFont(*this));
    nameField_.setText(juce::String(model_.tabs[*index].name), juce::dontSendNotification);
    nameField_.setBounds(tabBounds(*index)
                             .withTrimmedTop(roleLineHeight())
                             .reduced(Metrics::kOutlineWidth * 2, Metrics::kOutlineWidth)
                             .toNearestInt());
    nameField_.setVisible(true);
    nameField_.enterModalState();
    nameField_.selectAll();
}

std::optional<sketch::SectionId> SectionTabs::endRename()
{
    const auto id = std::exchange(renaming_, std::nullopt);
    if (id)
    {
        nameField_.exitModalState();
        nameField_.setVisible(false);
    }
    return id;
}

void SectionTabs::commitRename()
{
    if (const auto id = endRename(); id && callbacks_.renamed)
    {
        callbacks_.renamed(*id, nameField_.getText().toStdString());
    }
}

void SectionTabs::setModel(SectionTabsModel model)
{
    if (model == model_)
    {
        return;
    }
    const bool countChanged = model.tabs.size() != model_.tabs.size();
    const bool opened = model.open != model_.open || countChanged;
    model_ = std::move(model);
    if (renaming_ && !indexOf(*renaming_))
    {
        endRename();
    }
    setHint(add_, {.label = kSectionsHintLabel, .text = full() ? kFullHint : juce::String(kAddHint)});
    add_.setMouseCursor(full() ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
    relayout();
    hovered_ = strip_.isMouseOver() ? idAt(strip_.getMouseXYRelative().toFloat()) : std::nullopt;
    showHoverHint();
    if (const auto open = indexOf(model_.open); open && opened)
    {
        scrollToShow(*open);
    }
    strip_.repaint();
    add_.repaint();
}

float SectionTabs::tabHeight() const
{
    return static_cast<float>(widthForFont(*this, Metrics::kSectionTabHeight));
}

float SectionTabs::lineBandHeight() const
{
    return static_cast<float>(widthForFont(*this, Metrics::kScrollBarThickness));
}

float SectionTabs::roleLineHeight() const
{
    return static_cast<float>(widthForFont(*this, Metrics::kSectionTabLineHeight));
}

bool SectionTabs::full() const
{
    return model_.tabs.size() >= sketch::kMaxSections;
}

std::int32_t SectionTabs::preferredHeight() const
{
    return juce::roundToInt(lineBandHeight() + tabHeight());
}

std::int32_t SectionTabs::spaceAboveTabs() const
{
    return juce::roundToInt(lineBandHeight());
}

void SectionTabs::lookAndFeelChanged()
{
    relayout();
}

void SectionTabs::resized()
{
    relayout();
}

void SectionTabs::relayout()
{
    const auto font = boldFont(*this);
    const auto inset = static_cast<float>(2 * widthForFont(*this, Metrics::kTextInset));
    const auto minWidth = static_cast<float>(widthForFont(*this, Metrics::kSectionTabMinWidth));
    const auto maxWidth = static_cast<float>(widthForFont(*this, Metrics::kSectionTabMaxWidth));
    std::vector<float> widths;
    for (const auto& tab : model_.tabs)
    {
        widths.push_back(
            std::clamp(static_cast<float>(textWidth(font, juce::String(tab.name))) + inset, minWidth, maxWidth));
    }
    const auto addWidth = static_cast<float>(widthForFont(*this, kAddTabWidth));
    const auto gap = static_cast<float>(widthForFont(*this, Metrics::kSectionTabGap));
    layout_ = layoutTabRow(widths, addWidth, gap, static_cast<float>(getWidth()));

    const auto band = lineBandHeight();
    const auto height = tabHeight();
    viewport_.setScrollBarThickness(juce::roundToInt(band));
    const auto overlap = static_cast<float>(Metrics::kOpenSectionTabOverlap);
    viewport_.setBounds(juce::Rectangle(0.0f, 0.0f, layout_.viewWidth, band + height + overlap).toNearestInt());
    add_.setBounds(juce::Rectangle(layout_.addLeft, band, addWidth, height).toNearestInt());
    strip_.setSize(juce::roundToInt(layout_.stripWidth), juce::roundToInt(height + overlap));
}

void SectionTabs::scrollToShow(const std::size_t index)
{
    if (index >= layout_.tabLefts.size())
    {
        return;
    }
    const auto tab = tabBounds(index);
    const auto left = scrolledToShow(static_cast<float>(viewport_.getViewPositionX()), layout_.viewWidth,
                                     {.left = tab.getX(), .right = tab.getRight()});
    viewport_.setViewPosition(juce::roundToInt(left), 0);
}

juce::Rectangle<float> SectionTabs::tabBounds(const std::size_t index) const
{
    return {layout_.tabLefts[index], 0.0f, layout_.tabWidths[index], tabHeight()};
}

std::optional<std::size_t> SectionTabs::indexOf(const sketch::SectionId id) const
{
    const auto found = std::ranges::find(model_.tabs, id, &SectionTab::id);
    if (found == model_.tabs.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - model_.tabs.begin());
}

std::optional<std::size_t> SectionTabs::tabAt(const juce::Point<float> position) const
{
    for (std::size_t index = 0; index < layout_.tabLefts.size(); ++index)
    {
        if (tabBounds(index).contains(position))
        {
            return index;
        }
    }
    return std::nullopt;
}

std::optional<sketch::SectionId> SectionTabs::idAt(const juce::Point<float> position) const
{
    if (const auto index = tabAt(position))
    {
        return model_.tabs[*index].id;
    }
    return std::nullopt;
}

void SectionTabs::setHover(const std::optional<sketch::SectionId> id)
{
    if (id == hovered_)
    {
        return;
    }
    repaintTab(std::exchange(hovered_, id));
    repaintTab(hovered_);
    showHoverHint();
}

void SectionTabs::repaintTab(const std::optional<sketch::SectionId> id)
{
    if (const auto index = id ? indexOf(*id) : std::nullopt)
    {
        strip_.repaint(tabBounds(*index).getSmallestIntegerContainer());
    }
}

void SectionTabs::showHoverHint()
{
    const auto index = hovered_ ? indexOf(*hovered_) : std::nullopt;
    const auto label = index ? juce::String(model_.tabs[*index].name) : juce::String(kSectionsHintLabel);
    setHint(strip_, {.label = label, .text = kTabHint});
}

void SectionTabs::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    if (fileHovering_)
    {
        g.setColour(palette.controlHover);
        g.fillRoundedRectangle(getLocalBounds().withTrimmedBottom(Metrics::kOpenSectionTabOverlap).toFloat(),
                               Metrics::kCornerRadius);
    }
}

bool SectionTabs::isInterestedInFileDrag(const juce::StringArray& files)
{
    return firstMidiFile(files).has_value();
}

void SectionTabs::setFileHovering(const bool hovering)
{
    fileHovering_ = hovering;
    repaint();
}

void SectionTabs::fileDragEnter(const juce::StringArray&, const std::int32_t, const std::int32_t)
{
    setFileHovering(true);
}

void SectionTabs::fileDragExit(const juce::StringArray&)
{
    setFileHovering(false);
}

void SectionTabs::filesDropped(const juce::StringArray& files, const std::int32_t, const std::int32_t)
{
    setFileHovering(false);
    const auto midi = firstMidiFile(files);
    if (midi && callbacks_.fileDropped)
    {
        callbacks_.fileDropped(*midi);
    }
}

void SectionTabs::paintTab(juce::Graphics& g, const std::size_t index) const
{
    const auto& palette = paletteOf(*this);
    const auto& tab = model_.tabs[index];
    const auto look = lookOf(model_, tab.id, hovered_ == tab.id);
    const bool open = look == TabLook::Open;
    const auto pixels = pixelGridOf(g, strip_);
    const auto area = onPixels(pixels, tabShapeArea(tabBounds(index), look));
    const auto fill = tabFill(palette, look);
    g.setColour(fill);
    g.fillPath(topRoundedTab(area));

    const auto lineWidth = pixels.size(Metrics::kOutlineWidth);
    if (!open)
    {
        g.setColour(look == TabLook::Selected ? palette.parchment : palette.tabLine);
        g.strokePath(topRoundedEdge(outlineArea(area, lineWidth)), juce::PathStrokeType(lineWidth));
    }

    const auto role = roleColour(palette, tab.role);
    const auto lineHeight = pixels.size(roleLineHeight());
    {
        const juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(topRoundedTab(area.reduced(open ? 0.0f : lineWidth, 0.0f)));
        g.setColour(open || look == TabLook::Hovered ? role : role.interpolatedWith(fill, kClosedLineMix));
        g.fillRect(area.withTrimmedTop(look == TabLook::Selected ? lineWidth : 0.0f).withHeight(lineHeight));
    }

    g.setColour(nameColour(palette, look));
    g.setFont(open ? boldFont(*this) : textFont(*this));
    const auto inset = static_cast<float>(widthForFont(*this, Metrics::kTextInset));
    g.drawText(juce::String(tab.name), area.withTrimmedTop(lineHeight).reduced(inset, 0.0f),
               juce::Justification::centred, true);
}

void SectionTabs::paintAddTab(juce::Graphics& g, const juce::Rectangle<float> area, const bool highlighted) const
{
    const auto& palette = paletteOf(*this);
    const auto tab = outlineArea(area.withTrimmedBottom(Metrics::kOutlineWidth), Metrics::kOutlineWidth);
    const auto alpha = full() ? Metrics::kDisabledAlpha : 1.0f;
    const bool bright = highlighted && !full();
    g.setColour((bright ? palette.bone : palette.tabLine).withMultipliedAlpha(alpha));
    strokeDashed(g, topRoundedEdge(tab), Metrics::kOutlineWidth);
    g.setColour((bright ? palette.bone : palette.parchment).withMultipliedAlpha(alpha));
    g.setFont(boldFont(*this));
    g.drawText(kAddLabel, tab, juce::Justification::centred);
}

} // namespace guitarcomposer::plugin
