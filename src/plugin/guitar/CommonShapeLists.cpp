// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/guitar/CommonShapeLists.h"

#include "plugin/EmbeddedData.h"

#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

std::vector<guitar::CommonShapeList>& generatedCommonShapeLists()
{
    // The lists outlive the editor window, so reopening it doesn't generate them again.
    static std::vector<guitar::CommonShapeList> lists;
    return lists;
}

const guitar::CommonShapeList* commonShapesFor(const guitar::Tuning& tuning)
{
    if (const auto* stored = embeddedData().commonShapes.listFor(tuning))
    {
        return stored;
    }
    return guitar::findListFor(generatedCommonShapeLists(), tuning);
}

} // namespace

bool hasCommonShapes(const guitar::Tuning& tuning)
{
    return commonShapesFor(tuning) != nullptr;
}

guitar::CommonShapeList commonShapesOrEmpty(const guitar::Tuning& tuning)
{
    const auto* common = commonShapesFor(tuning);
    return common != nullptr ? *common : guitar::CommonShapeList{.tuning = tuning, .shapes = {}};
}

void addGeneratedCommonShapes(guitar::CommonShapeList list)
{
    generatedCommonShapeLists().push_back(std::move(list));
}

} // namespace guitarcomposer::plugin
