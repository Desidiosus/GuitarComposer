// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/CapoMenu.h"

#include "plugin/state/InstrumentState.h"

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kNoCapoItemId = 1;

} // namespace

CapoMenu::CapoMenu()
{
    onChange = [this]
    {
        if (const auto id = getSelectedId(); id >= kNoCapoItemId && onCapoChosen)
        {
            onCapoChosen(id - kNoCapoItemId);
        }
    };
}

void CapoMenu::show(const std::int32_t capo, const std::int32_t highestCapo)
{
    fill(highestCapo);
    setSelectedId(capo + kNoCapoItemId, juce::dontSendNotification);
}

void CapoMenu::fill(const std::int32_t highestCapo)
{
    if (getNumItems() == highestCapo + 1)
    {
        return;
    }
    clear(juce::dontSendNotification);
    for (std::int32_t capo = 0; capo <= highestCapo; ++capo)
    {
        addItem(juce::String(capoName(capo)), capo + kNoCapoItemId);
    }
}

} // namespace guitarcomposer::plugin
