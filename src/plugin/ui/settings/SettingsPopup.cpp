// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/SettingsPopup.h"

#include "plugin/ui/Depth.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/TabFace.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

TabLook lookOf(const juce::Button& tab, const bool isMouseOver)
{
    if (tab.getToggleState())
    {
        return TabLook::Open;
    }
    return isMouseOver ? TabLook::Hovered : TabLook::Closed;
}

} // namespace

SettingsPopup::PageTab::PageTab(const juce::String& name) : Button(name)
{
    disableClickFocus(*this);
}

std::int32_t SettingsPopup::PageTab::preferredWidth() const
{
    return std::max(scaledToFont(*this, Metrics::kDialogTabMinWidth),
                    textWidth(boldFont(*this), getButtonText()) + 2 * scaledToFont(*this, Metrics::kDialogTabPadding));
}

void SettingsPopup::PageTab::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    const auto look = lookOf(*this, isMouseOver);
    const auto pixels = pixelGridOf(g, *this);
    const auto bounds = getLocalBounds().toFloat().withTrimmedBottom(Metrics::kOpenTabOverlap);
    const auto area = snappedToPixels(pixels, tabShapeArea(bounds, look));
    paintTabFace(g, paletteOf(*this), area, look, pixels.size(Metrics::kOutlineWidth));
    paintTabName(g, *this, getButtonText(), area, look);
}

void SettingsPopup::PageTabs::addTab(const juce::String& name, Component& page)
{
    auto& button = *tabs_.emplace_back(std::make_unique<PageTab>(name), &page).button;
    button.onClick = [this, index = static_cast<std::int32_t>(tabs_.size() - 1)] { setCurrentTabIndex(index); };
    addAndMakeVisible(button);
    setCurrentTabIndex(0);
}

void SettingsPopup::PageTabs::setCurrentTabIndex(const std::int32_t index) const
{
    for (std::size_t tab = 0; tab < tabs_.size(); ++tab)
    {
        const bool open = static_cast<std::int32_t>(tab) == index;
        tabs_[tab].button->setToggleState(open, juce::dontSendNotification);
        tabs_[tab].page->setVisible(open);
    }
}

void SettingsPopup::PageTabs::resized()
{
    std::int32_t left = scaledToFont(*this, Metrics::kGutter);
    const std::int32_t gap = scaledToFont(*this, Metrics::kSectionTabGap);
    for (const auto& tab : tabs_)
    {
        const std::int32_t width = tab.button->preferredWidth();
        tab.button->setBounds(left, 0, width, getHeight());
        left += width + gap;
    }
}

void SettingsPopup::Dialog::setPageArea(const juce::Rectangle<std::int32_t> area)
{
    page_ = area;
    repaint();
}

void SettingsPopup::Dialog::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds().toFloat();
    g.setColour(palette.background);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius);
    g.setColour(palette.popupOutline);
    strokeInside(g, area, Metrics::kCornerRadius, Metrics::kOutlineWidth);

    const auto page = page_.toFloat();
    paintSurfaceShadow(g, palette, page);
    paintRaisedSurface(g, palette, page);
}

SettingsPopup::SettingsPopup(SharedUserSettings& settings, WindowControls window)
    : settings_(settings), general_(settings, std::move(window)), guitar_(settings),
      closeButton_("Close", closeIcon(), kIconButtonStyle)
{
    settings_.addListener(*this);
    closeButton_.onClick = [this] { close(); };
    title_.setBorderSize({});
    title_.setJustificationType(juce::Justification::centredLeft);
    dialog_.addAndMakeVisible(title_);
    dialog_.addAndMakeVisible(closeButton_);
    dialog_.addChildComponent(general_);
    dialog_.addChildComponent(guitar_);
    tabs_.addTab("General", general_);
    tabs_.addTab("Guitar", guitar_);
    dialog_.addAndMakeVisible(tabs_);
    addAndMakeVisible(dialog_);
}

SettingsPopup::~SettingsPopup()
{
    settings_.removeListener(*this);
}

void SettingsPopup::userSettingsChanged()
{
    if (isVisible())
    {
        refresh();
    }
}

void SettingsPopup::open()
{
    refresh();
    showOnTop();
}

void SettingsPopup::windowResized()
{
    if (isVisible())
    {
        general_.refreshCurrentSize();
    }
}

void SettingsPopup::refresh()
{
    general_.refresh();
    guitar_.refresh();
    resized();
}

juce::Rectangle<std::int32_t> SettingsPopup::dialogArea() const
{
    const std::int32_t pageHeight = std::max(general_.preferredHeight(), guitar_.preferredHeight());
    const std::int32_t height = scaledToFont(*this, Metrics::kDialogHeaderHeight) +
                                scaledToFont(*this, Metrics::kDialogTabBarHeight) + pageHeight +
                                scaledToFont(*this, Metrics::kDialogPadding);
    return juce::Rectangle(scaledToFont(*this, Metrics::kDialogWidth), height).withCentre(getLocalBounds().getCentre());
}

void SettingsPopup::paint(juce::Graphics& g)
{
    ModalPopup::paint(g);
    paintPopupShadow(g, paletteOf(*this), dialog_.getBounds().toFloat());
}

void SettingsPopup::lookAndFeelChanged()
{
    title_.setFont(titleFont(*this));
    resized();
}

void SettingsPopup::resized()
{
    dialog_.setBounds(dialogArea());
    auto area = dialog_.getLocalBounds();
    const std::int32_t headerHeight = scaledToFont(*this, Metrics::kDialogHeaderHeight);
    const std::int32_t buttonSize = scaledToFont(*this, Metrics::kControlHeight);
    const std::int32_t padding = scaledToFont(*this, Metrics::kDialogPadding);
    auto header = area.removeFromTop(headerHeight);
    closeButton_.setBounds(header.removeFromRight(headerHeight).withSizeKeepingCentre(buttonSize, buttonSize));
    title_.setBounds(header.withTrimmedLeft(padding));

    area = area.reduced(padding, 0).withTrimmedBottom(padding);
    const auto tabBar = area.removeFromTop(scaledToFont(*this, Metrics::kDialogTabBarHeight));
    const std::int32_t tabHeight = scaledToFont(*this, Metrics::kSectionTabHeight);
    tabs_.setBounds(tabBar.withTop(tabBar.getBottom() - tabHeight).withHeight(tabHeight + Metrics::kOpenTabOverlap));
    general_.setBounds(area);
    guitar_.setBounds(area);
    dialog_.setPageArea(area);
}

} // namespace guitarcomposer::plugin
