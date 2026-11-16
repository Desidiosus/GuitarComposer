// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleFit.h"

namespace guitarcomposer::plugin
{

ScaleFit scaleFitOf(const theory::PitchClassSet notes, const theory::Scale& scale)
{
    switch ((notes - scale.pitchClasses()).size())
    {
    case 0:
        return ScaleFit::Inside;
    case 1:
        return ScaleFit::OneNoteOutside;
    default:
        return ScaleFit::Outside;
    }
}

} // namespace guitarcomposer::plugin
