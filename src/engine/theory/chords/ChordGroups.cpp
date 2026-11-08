// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/ChordGroups.h"

#include "engine/theory/Constants.h"
#include "engine/theory/pitch/Interval.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

namespace guitarcomposer::theory
{
namespace
{

constexpr std::int32_t kSecond = 2;
constexpr std::int32_t kThird = 3;
constexpr std::int32_t kFourth = 4;
constexpr std::int32_t kFifth = 5;
constexpr std::int32_t kSixth = 6;
constexpr std::int32_t kSeventh = 7;
constexpr std::int32_t kNinth = 9;
constexpr std::int32_t kEleventh = 11;
constexpr std::int32_t kThirteenth = 13;

class FormulaDegrees
{
  public:
    explicit FormulaDegrees(const std::vector<Interval>& formula) : formula_(formula) {}

    [[nodiscard]] std::optional<std::int32_t> alterationOf(const std::int32_t number) const
    {
        const auto found = std::ranges::find(formula_, number, &Interval::number);
        return found == formula_.end() ? std::nullopt : std::optional(found->alteration());
    }

    [[nodiscard]] bool has(const std::int32_t number) const { return alterationOf(number).has_value(); }

    [[nodiscard]] bool hasExtension(const bool altered) const
    {
        return std::ranges::any_of(formula_,
                                   [altered](const Interval& interval)
                                   {
                                       const auto number = interval.number();
                                       const bool extension =
                                           number == kNinth || number == kEleventh || number == kThirteenth;
                                       return extension && (interval.alteration() != kNatural) == altered;
                                   });
    }

  private:
    const std::vector<Interval>& formula_;
};

} // namespace

ChordGroupSet chordGroupsOf(const ChordQuality& quality)
{
    const FormulaDegrees degrees(quality.formula);
    const auto third = degrees.alterationOf(kThird);
    const auto fifth = degrees.alterationOf(kFifth);
    const bool suspended = !third && (degrees.has(kSecond) || degrees.has(kFourth));
    const bool diminished = third == kFlat && fifth == kFlat;
    const bool augmented = third == kNatural && fifth == kSharp;
    const bool naturalExtension = degrees.hasExtension(false);
    const bool alteredExtension = degrees.hasExtension(true);
    const bool alteredFifth = fifth && *fifth != kNatural && !diminished && !augmented;
    const bool addedNote =
        degrees.has(kSixth) || naturalExtension || (third && (degrees.has(kSecond) || degrees.has(kFourth)));

    ChordGroupSet groups;
    if (!third && !suspended)
    {
        groups = groups.with(ChordGroup::Power);
    }
    if (suspended)
    {
        groups = groups.with(ChordGroup::Suspended);
    }
    if (diminished || augmented)
    {
        groups = groups.with(ChordGroup::DiminishedAugmented);
    }
    if (alteredExtension || alteredFifth)
    {
        groups = groups.with(ChordGroup::Altered);
    }
    if (degrees.has(kSeventh))
    {
        if (naturalExtension)
        {
            groups = groups.with(ChordGroup::Extended);
        }
        else if (!alteredExtension)
        {
            groups = groups.with(ChordGroup::Sevenths);
        }
    }
    else if (addedNote)
    {
        groups = groups.with(ChordGroup::SixthsAndAdded);
    }
    return groups.empty() ? groups.with(ChordGroup::MajorMinor) : groups;
}

} // namespace guitarcomposer::theory
