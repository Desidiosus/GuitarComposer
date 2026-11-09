// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/WindowSizeChoice.h"

#include "plugin/ui/Theme.h"

#include <cstdint>
#include <ranges>
#include <vector>

namespace guitarcomposer::plugin
{

WindowSizeChoice::WindowSizeChoice()
{
    menu_.onChoose = [this](const WindowSize size)
    {
        if (onChoose)
        {
            onChoose(size);
        }
    };
    addAndMakeVisible(menu_);
}

void WindowSizeChoice::setOffered(const std::vector<WindowSize>& offered)
{
    if (offered == offered_)
    {
        return;
    }
    offered_ = offered;
    menu_.setItems(offered_ |
                   std::views::transform([](const WindowSize size)
                                         { return Menu::Entry{.value = size, .label = windowSizeLabel(size)}; }) |
                   std::ranges::to<std::vector>());
    showNearest();
}

void WindowSizeChoice::setCurrent(const WindowSize current)
{
    current_ = current;
    showNearest();
}

void WindowSizeChoice::showNearest()
{
    if (const auto nearest = nearestWindowSize(current_, offered_))
    {
        menu_.setValue(*nearest);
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
                           box->chooseItem(id);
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
