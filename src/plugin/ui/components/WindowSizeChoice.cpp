// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/WindowSizeChoice.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>

namespace guitarcomposer::plugin
{

WindowSizeChoice::WindowSizeChoice()
{
    menu_.onPick = [this](const std::int32_t id) { picked(id); };
    menu_.onChange = [this] { picked(menu_.getSelectedId()); };
    addAndMakeVisible(menu_);
}

void WindowSizeChoice::setOffered(const std::vector<WindowSize>& offered)
{
    if (offered == offered_)
    {
        return;
    }
    offered_ = offered;
    menu_.clear(juce::dontSendNotification);
    std::int32_t id = 1;
    for (const auto size : offered_)
    {
        menu_.addItem(windowSizeLabel(size), id++);
    }
    showNearest();
}

void WindowSizeChoice::setCurrent(const WindowSize current)
{
    current_ = current;
    showNearest();
}

void WindowSizeChoice::showNearest()
{
    const auto nearest = nearestWindowSize(current_, offered_);
    const std::int32_t id =
        nearest ? static_cast<std::int32_t>(std::ranges::find(offered_, *nearest) - offered_.begin()) + 1 : 0;
    menu_.setSelectedId(id, juce::dontSendNotification);
}

void WindowSizeChoice::picked(const std::int32_t id) const
{
    if (id != 0 && onChoose)
    {
        onChoose(offered_.at(static_cast<std::size_t>(id - 1)));
    }
}

void WindowSizeChoice::Menu::showPopup()
{
    auto menu = *getRootMenu();
    for (juce::PopupMenu::MenuItemIterator iterator(menu); iterator.next();)
    {
        auto& item = iterator.getItem();
        item.isTicked = item.itemID == getSelectedId();
    }
    menu.setLookAndFeel(&getLookAndFeel());
    menu.showMenuAsync(juce::PopupMenu::Options()
                           .withTargetComponent(this)
                           .withItemThatMustBeVisible(getSelectedId())
                           .withInitiallySelectedItem(getSelectedId())
                           .withMinimumWidth(getWidth())
                           .withMaximumNumColumns(1)
                           .withStandardItemHeight(getHeight()),
                       [box = SafePointer(this)](const std::int32_t id)
                       {
                           if (box == nullptr)
                           {
                               return;
                           }
                           box->hidePopup();
                           if (id != 0 && box->onPick)
                           {
                               box->onPick(id);
                           }
                       });
}

juce::Point<std::int32_t> WindowSizeChoice::preferredSize() const
{
    return {widthForFont(*this, Metrics::kWideMenuWidth), Metrics::kControlHeight};
}

void WindowSizeChoice::resized()
{
    menu_.setBounds(getLocalBounds());
}

} // namespace guitarcomposer::plugin
