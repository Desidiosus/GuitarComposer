// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "engine/theory/chords/Chord.h"
#include "engine/theory/harmony/Roman.h"
#include "engine/theory/scales/Scale.h"
#include "plugin/chords/ScaleChordType.h"
#include "plugin/chords/ScaleFit.h"

#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct ScaleChip
{
    theory::Chord chord;
    std::string name;
    theory::NumeralText numeral;
    ScaleFit fit = ScaleFit::Inside;

    bool operator==(const ScaleChip&) const = default;
};

std::optional<theory::Scale> chordScaleIn(const std::optional<theory::Scale>& scale,
                                          const theory::Catalogue& catalogue);

/// \p chordScale is parentScaleOf() of \p scale.
ScaleChip chipOf(const theory::Chord& chord, const theory::Scale& scale, const theory::Scale& chordScale,
                 const theory::Catalogue& catalogue, const theory::DisplayOptions& options);

/// A scale with fewer than seven notes takes the chords of the major or natural minor scale that holds it.
/// ScaleChip::fit still counts the notes of \p scale itself.
/// Sus chords sit on every degree, even where the sus note is outside the scale.
std::vector<ScaleChip> scaleChips(const theory::Scale& scale, ScaleChordType chordType,
                                  const theory::Catalogue& catalogue, const theory::DisplayOptions& options);

} // namespace guitarcomposer::plugin
