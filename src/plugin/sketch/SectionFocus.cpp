// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/SectionFocus.h"

#include <algorithm>
#include <cstddef>

namespace guitarcomposer::plugin
{

sketch::SectionId leftOfRemoved(const sketch::Sketch& sketch, const std::size_t removedIndex)
{
    const auto left = removedIndex > 0 ? removedIndex - 1 : 0;
    return sketch.sections[std::min(left, sketch.sections.size() - 1)].id;
}

sketch::SectionId stillOpen(const sketch::Sketch& sketch, const sketch::SectionId open)
{
    return sketch::indexOf(sketch, open) ? open : sketch.sections.front().id;
}

} // namespace guitarcomposer::plugin
