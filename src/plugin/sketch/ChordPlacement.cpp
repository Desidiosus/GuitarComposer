// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ChordPlacement.h"

namespace guitarcomposer::plugin
{

bool placeDroppedChord(sketch::Section& section, const RowDrop drop, const sketch::SketchChord& chord,
                       const analysis::Meter& songMeter)
{
    if (drop.kind == DropKind::Fill && sketch::isRestAt(section, drop.index))
    {
        section.slots[drop.index].chord = chord;
        return true;
    }
    return sketch::insertChord(section, drop.index, chord, songMeter);
}

} // namespace guitarcomposer::plugin
