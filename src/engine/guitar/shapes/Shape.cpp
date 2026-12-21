// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/Shape.h"

#include "engine/guitar/instrument/Profile.h"
#include "engine/text/Join.h"
#include "engine/text/Number.h"
#include "engine/theory/pitch/Arithmetic.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <span>
#include <string_view>
#include <utility>

namespace guitarcomposer::guitar
{
namespace
{

constexpr auto kMutedSymbol = "x";
constexpr std::int32_t kLargestSingleDigitFret = 9;
constexpr std::string_view kTwoDigitSeparator = "-";
constexpr char kFieldSeparator = '|';
constexpr std::string_view kNumberSeparator = ",";
constexpr std::string_view kMovableKind = "m";
constexpr std::string_view kOpenKind = "o";

std::optional<std::ranges::min_max_result<std::int32_t>> frettedRange(const std::vector<std::int32_t>& frets)
{
    auto fretted = frets | std::views::filter([](const std::int32_t fret) { return fret > 0; });
    if (std::ranges::empty(fretted))
    {
        return std::nullopt;
    }
    return std::ranges::minmax(fretted);
}

std::string joinedNumbers(const std::vector<std::int32_t>& numbers, const std::string_view separator,
                          const bool mutedAsX)
{
    const auto numberText = [mutedAsX](const std::int32_t number)
    { return mutedAsX && number == kMutedString ? kMutedSymbol : std::to_string(number); };
    return text::joined(numbers | std::views::transform(numberText), separator);
}

std::optional<std::int32_t> numberFrom(const std::string_view token, const bool mutedAsX)
{
    if (mutedAsX && token == kMutedSymbol)
    {
        return kMutedString;
    }
    return text::parseNumber<std::int32_t>(token);
}

std::optional<std::vector<std::int32_t>> splitNumbers(const std::string_view text, const bool mutedAsX)
{
    std::vector<std::int32_t> numbers;
    for (const auto part : text | std::views::split(kNumberSeparator))
    {
        const auto number = numberFrom(std::string_view(part.begin(), part.end()), mutedAsX);
        if (!number)
        {
            return std::nullopt;
        }
        numbers.push_back(*number);
    }
    return numbers;
}

bool isValidFretPattern(const std::vector<std::int32_t>& frets)
{
    return isValidStringCount(frets.size()) &&
           std::ranges::all_of(frets,
                               [](const std::int32_t fret) { return fret >= kMutedString && fret <= kFretLimit; });
}

struct StringRange
{
    std::size_t first = 0;
    std::size_t last = 0;

    [[nodiscard]] std::size_t gapCount() const { return last - first; }
};

std::optional<StringRange> soundingRange(const std::vector<std::int32_t>& frets)
{
    const auto first = std::ranges::find_if(frets, isSounding);
    if (first == frets.end())
    {
        return std::nullopt;
    }
    const auto last = std::ranges::find_if(frets | std::views::reverse, isSounding);
    return StringRange{.first = static_cast<std::size_t>(first - frets.begin()),
                       .last = static_cast<std::size_t>(last.base() - frets.begin()) - 1};
}

std::vector<std::int32_t> gapsBetween(const std::span<const std::int32_t> intervals, const StringRange range)
{
    const auto gaps = intervals.subspan(range.first, range.gapCount());
    return {gaps.begin(), gaps.end()};
}

} // namespace

bool Shape::sounds(const std::int32_t string) const
{
    return isSounding(fretOn(string));
}

Shape Shape::muted(const std::int32_t stringCount)
{
    return Shape{std::vector(static_cast<std::size_t>(stringCount), kMutedString)};
}

std::int32_t Shape::midiOn(const std::int32_t string, const Tuning& tuning, const std::int32_t capo) const
{
    return tuning.openMidi(string) + capo + fretOn(string);
}

std::int32_t Shape::soundingCount() const
{
    return static_cast<std::int32_t>(std::ranges::count_if(frets, isSounding));
}

bool Shape::usesOpenStrings() const
{
    return std::ranges::contains(frets, 0);
}

std::optional<std::int32_t> Shape::lowestFret() const
{
    return frettedRange(frets).transform([](const auto range) { return range.min; });
}

std::optional<std::int32_t> Shape::highestFret() const
{
    return frettedRange(frets).transform([](const auto range) { return range.max; });
}

bool Shape::fitsOnNeck(const Profile& profile) const
{
    return highestFret().value_or(0) <= profile.fretsAboveCapo();
}

std::int32_t Shape::span() const
{
    const auto range = frettedRange(frets);
    return range ? range->max - range->min + 1 : 0;
}

std::int32_t Shape::innerMutedCount() const
{
    const auto range = soundingRange(frets);
    if (!range)
    {
        return 0;
    }
    return static_cast<std::int32_t>(std::count(frets.begin() + static_cast<std::ptrdiff_t>(range->first),
                                                frets.begin() + static_cast<std::ptrdiff_t>(range->last + 1),
                                                kMutedString));
}

std::int32_t Shape::mutedTopCount() const
{
    const auto range = soundingRange(frets);
    return range ? stringCount() - 1 - static_cast<std::int32_t>(range->last) : 0;
}

std::int32_t Shape::mutedBassCount() const
{
    const auto range = soundingRange(frets);
    return range ? static_cast<std::int32_t>(range->first) : 0;
}

std::vector<std::int32_t> Shape::midiNotes(const Tuning& tuning, const std::int32_t capo) const
{
    std::vector<std::int32_t> notes;
    for (std::int32_t string = 0; string < stringCount(); ++string)
    {
        if (sounds(string))
        {
            notes.push_back(midiOn(string, tuning, capo));
        }
    }
    return notes;
}

std::vector<std::int32_t> Shape::midiNotes(const Profile& profile) const
{
    return midiNotes(profile.tuning, profile.capo);
}

std::optional<std::int32_t> Shape::bassPitchClass(const Profile& profile) const
{
    const auto notes = midiNotes(profile);
    if (notes.empty())
    {
        return std::nullopt;
    }
    return theory::pitchClassOf(std::ranges::min(notes));
}

std::vector<std::int32_t> Shape::stringsPlaying(const std::int32_t pitchClass, const Profile& profile) const
{
    std::vector<std::int32_t> strings;
    for (std::int32_t string = 0; string < stringCount(); ++string)
    {
        if (sounds(string) && theory::pitchClassOf(midiOn(string, profile.tuning, profile.capo)) == pitchClass)
        {
            strings.push_back(string);
        }
    }
    return strings;
}

Shape Shape::movedBy(const std::int32_t distance) const
{
    Shape moved = *this;
    for (auto& fret : moved.frets)
    {
        if (isSounding(fret))
        {
            fret += distance;
        }
    }
    return moved;
}

namespace
{

std::vector<std::string_view> fretTokens(const std::string_view text)
{
    if (text.contains(kTwoDigitSeparator))
    {
        return text | std::views::split(kTwoDigitSeparator) |
               std::views::transform([](const auto part) { return std::string_view(part.begin(), part.end()); }) |
               std::ranges::to<std::vector>();
    }
    return std::views::iota(std::size_t{0}, text.size()) |
           std::views::transform([text](const std::size_t index) { return text.substr(index, 1); }) |
           std::ranges::to<std::vector>();
}

} // namespace

std::optional<Shape> parseShape(const std::string_view text)
{
    Shape shape;
    for (const auto token : fretTokens(text))
    {
        const auto fret = numberFrom(token, true);
        if (!fret)
        {
            return std::nullopt;
        }
        shape.frets.push_back(*fret);
    }
    if (!isValidFretPattern(shape.frets))
    {
        return std::nullopt;
    }
    return shape;
}

bool playsExactly(const Shape& shape, const std::span<const std::int32_t> midiNotes, const Tuning& tuning,
                  const std::int32_t capo)
{
    if (shape.stringCount() != tuning.stringCount())
    {
        return false;
    }
    auto sounded = shape.midiNotes(tuning, capo);
    std::ranges::sort(sounded);
    return std::ranges::equal(sounded, midiNotes);
}

std::string formatShape(const Shape& shape)
{
    const bool twoDigits =
        std::ranges::any_of(shape.frets, [](const std::int32_t fret) { return fret > kLargestSingleDigitFret; });
    return joinedNumbers(shape.frets, twoDigits ? kTwoDigitSeparator : "", true);
}

ShapeId ShapeId::of(const Shape& shape, const Tuning& tuning)
{
    return of(shape, tuning.intervals());
}

ShapeId ShapeId::of(const Shape& shape, const std::span<const std::int32_t> stringIntervals)
{
    ShapeId id;
    id.movable_ = !shape.usesOpenStrings();
    const auto lowest = shape.lowestFret();
    id.pattern_ = id.movable_ && lowest ? shape.movedBy(-*lowest).frets : shape.frets;
    if (stringIntervals.size() + 1 != id.pattern_.size())
    {
        id.intervals_.assign(stringIntervals.begin(), stringIntervals.end());
    }
    else if (const auto range = soundingRange(id.pattern_))
    {
        id.intervals_ = gapsBetween(stringIntervals, *range);
    }
    return id;
}

std::optional<ShapeId> ShapeId::parse(const std::string_view text)
{
    const auto firstBar = text.find(kFieldSeparator);
    const auto secondBar = firstBar == std::string_view::npos ? firstBar : text.find(kFieldSeparator, firstBar + 1);
    if (secondBar == std::string_view::npos)
    {
        return std::nullopt;
    }

    const auto kind = text.substr(firstBar + 1, secondBar - firstBar - 1);
    if (kind != kMovableKind && kind != kOpenKind)
    {
        return std::nullopt;
    }
    auto intervals = splitNumbers(text.substr(0, firstBar), false);
    auto pattern = splitNumbers(text.substr(secondBar + 1), true);
    if (!intervals || !pattern || !isValidFretPattern(*pattern))
    {
        return std::nullopt;
    }

    if (const auto range = soundingRange(*pattern); intervals->size() != (range ? range->gapCount() : 0))
    {
        return std::nullopt;
    }

    ShapeId id;
    id.intervals_ = std::move(*intervals);
    id.movable_ = kind == kMovableKind;
    id.pattern_ = std::move(*pattern);
    return id;
}

bool ShapeId::matchesTuning(const Tuning& tuning) const
{
    return matchesTuning(tuning.intervals());
}

bool ShapeId::matchesTuning(const std::span<const std::int32_t> stringIntervals) const
{
    if (stringIntervals.size() + 1 != pattern_.size())
    {
        return false;
    }
    const auto range = soundingRange(pattern_);
    return !range || std::ranges::equal(stringIntervals.subspan(range->first, range->gapCount()), intervals_);
}

std::string ShapeId::toString() const
{
    return joinedNumbers(intervals_, kNumberSeparator, false) + kFieldSeparator +
           std::string(movable_ ? kMovableKind : kOpenKind) + kFieldSeparator +
           joinedNumbers(pattern_, kNumberSeparator, true);
}

} // namespace guitarcomposer::guitar
