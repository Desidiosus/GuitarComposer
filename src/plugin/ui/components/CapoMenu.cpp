// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/CapoMenu.h"

#include "plugin/state/InstrumentState.h"

#include <cstdint>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

void CapoMenu::setCapo(const std::int32_t capo, const std::int32_t highestCapo)
{
    setCapoItems(highestCapo);
    setValue(capo);
}

void CapoMenu::setCapoItems(const std::int32_t highestCapo)
{
    if (getNumItems() == highestCapo + 1)
    {
        return;
    }
    std::vector<Entry> entries;
    for (std::int32_t capo = 0; capo <= highestCapo; ++capo)
    {
        entries.push_back({.value = capo, .label = juce::String(capoName(capo))});
    }
    setItems(std::move(entries));
}

} // namespace guitarcomposer::plugin
