// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordPlacement.h"

namespace guitarcomposer::plugin
{

bool placeDroppedChord(sketch::Section& section, const RowDrop drop, const sketch::SketchChord& chord,
                       const analysis::Meter& songMeter)
{
    if (drop.kind == DropKind::Insert)
    {
        return sketch::insertChord(section, drop.index, chord, songMeter);
    }
    return sketch::replaceChord(section, drop.index, chord);
}

} // namespace guitarcomposer::plugin
