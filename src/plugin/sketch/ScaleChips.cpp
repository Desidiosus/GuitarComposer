// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/sketch/ScaleChips.h"

#include "engine/theory/chords/Naming.h"
#include "engine/theory/harmony/Diatonic.h"
#include "engine/theory/harmony/Roman.h"

namespace guitarcomposer::plugin
{

std::vector<ScaleChip> scaleChips(const theory::Scale& scale, const theory::Catalogue& catalogue,
                                  const theory::DisplayOptions& options)
{
    const auto chordScale = theory::chordScaleOf(scale, catalogue);
    std::vector<ScaleChip> chips;
    for (const auto& diatonic : theory::diatonicChords(chordScale, theory::Stack::Triads))
    {
        chips.push_back({.chord = diatonic.chord,
                         .name = theory::describeChord(diatonic.chord, catalogue, options).text,
                         .numeral = theory::romanNumeral(diatonic.chord, chordScale, catalogue, options).text,
                         .fit = scaleFitOf(diatonic.chord.pitchClasses(), scale)});
    }
    return chips;
}

} // namespace guitarcomposer::plugin
