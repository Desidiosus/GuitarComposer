// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/SectionFocus.h"

namespace guitarcomposer::plugin
{

sketch::SectionId stillOpen(const sketch::Sketch& sketch, const sketch::SectionId open)
{
    return sketch::indexOf(sketch, open) ? open : sketch.sections.front().id;
}

} // namespace guitarcomposer::plugin
