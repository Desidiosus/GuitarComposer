// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/harmony/Secondary.h"

#include "engine/theory/Constants.h"
#include "engine/theory/Spelling.h"
#include "engine/theory/pitch/Interval.h"
#include "engine/theory/scales/Degrees.h"

#include <cstdint>
#include <cstdlib>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

bool isMajorOrMinorTriad(const Chord& chord)
{
    return chord.hasInterval(kPerfectFifth) && (chord.hasInterval(kMajorThird) || chord.hasInterval(kMinorThird));
}

bool hasDoubleAccidental(const Note note)
{
    return std::abs(note.alteration()) >= kDoubleSharp;
}

std::optional<TwoFive> twoFiveInto(const Note target, const Stack preDominantStack, const ScaleType& major)
{
    const Scale targetMajor(target, major);
    auto preDominant = diatonicChord(targetMajor, kSupertonic, preDominantStack);
    auto dominant = diatonicChord(targetMajor, kDominant, Stack::Sevenths);
    if (!preDominant || !dominant)
    {
        return std::nullopt;
    }
    return TwoFive{.preDominant = *std::move(preDominant), .dominant = *std::move(dominant)};
}

} // namespace

std::optional<TwoFive> secondaryTwoFive(const Scale& scale, const std::int32_t targetDegree,
                                        const Stack preDominantStack, const Catalogue& catalogue)
{
    const auto* major = catalogue.scale("major");
    if (major == nullptr || !scale.isHeptatonic())
    {
        return std::nullopt;
    }
    const auto targetTriad = diatonicChord(scale, targetDegree, Stack::Triads);
    if (!targetTriad || !isMajorOrMinorTriad(*targetTriad))
    {
        return std::nullopt;
    }

    const Note target = targetTriad->root();
    auto twoFive = twoFiveInto(target, preDominantStack, *major);
    if (twoFive && (hasDoubleAccidental(twoFive->preDominant.root()) || hasDoubleAccidental(twoFive->dominant.root())))
    {
        return twoFiveInto(tonicSpelling(target.pitchClass(), *major), preDominantStack, *major);
    }
    return twoFive;
}

} // namespace guitarcomposer::theory
