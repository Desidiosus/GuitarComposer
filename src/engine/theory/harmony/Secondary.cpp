// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/harmony/Secondary.h"

#include "engine/theory/Spelling.h"
#include "engine/theory/pitch/Interval.h"
#include "engine/theory/scales/Degrees.h"

#include <cstdint>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

bool isMajorOrMinorTriad(const Chord& chord)
{
    return chord.hasInterval(kPerfectFifth) && (chord.hasInterval(kMajorThird) || chord.hasInterval(kMinorThird));
}

std::optional<TwoFive> twoFiveInto(const Note target, const DiatonicChordType subdominantChordType,
                                   const ScaleType& major)
{
    const Scale targetMajor(target, major);
    auto subdominant = diatonicChord(targetMajor, kSupertonic, subdominantChordType);
    auto dominant = diatonicChord(targetMajor, kDominant, DiatonicChordType::Sevenths);
    if (!subdominant || !dominant)
    {
        return std::nullopt;
    }
    return TwoFive{.subdominant = *std::move(subdominant), .dominant = *std::move(dominant)};
}

} // namespace

std::optional<TwoFive> secondaryTwoFive(const Scale& scale, const std::int32_t targetDegree,
                                        const DiatonicChordType subdominantChordType, const Catalogue& catalogue)
{
    const auto* major = catalogue.scale("major");
    if (major == nullptr || !scale.isHeptatonic())
    {
        return std::nullopt;
    }
    const auto targetTriad = diatonicChord(scale, targetDegree, DiatonicChordType::Triads);
    if (!targetTriad || !isMajorOrMinorTriad(*targetTriad))
    {
        return std::nullopt;
    }

    const Note target = targetTriad->root();
    auto twoFive = twoFiveInto(target, subdominantChordType, *major);
    if (twoFive && (hasDoubleAccidental(twoFive->subdominant.root()) || hasDoubleAccidental(twoFive->dominant.root())))
    {
        return twoFiveInto(tonicSpelling(target.pitchClass(), *major), subdominantChordType, *major);
    }
    return twoFive;
}

} // namespace guitarcomposer::theory
