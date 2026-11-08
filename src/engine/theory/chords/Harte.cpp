// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/Harte.h"

#include "engine/text/Join.h"

#include <algorithm>
#include <array>
#include <optional>
#include <ranges>
#include <utility>

namespace guitarcomposer::theory::detail
{
namespace
{

struct Shorthand
{
    std::string_view name;
    std::string_view formula;
};

constexpr std::array<Shorthand, 24> kShorthands{{
    {.name = "maj", .formula = "1 3 5"},
    {.name = "min", .formula = "1 b3 5"},
    {.name = "dim", .formula = "1 b3 b5"},
    {.name = "aug", .formula = "1 3 #5"},
    {.name = "maj7", .formula = "1 3 5 7"},
    {.name = "min7", .formula = "1 b3 5 b7"},
    {.name = "7", .formula = "1 3 5 b7"},
    {.name = "dim7", .formula = "1 b3 b5 bb7"},
    {.name = "hdim7", .formula = "1 b3 b5 b7"},
    {.name = "minmaj7", .formula = "1 b3 5 7"},
    {.name = "maj6", .formula = "1 3 5 6"},
    {.name = "min6", .formula = "1 b3 5 6"},
    {.name = "9", .formula = "1 3 5 b7 9"},
    {.name = "maj9", .formula = "1 3 5 7 9"},
    {.name = "min9", .formula = "1 b3 5 b7 9"},
    {.name = "sus2", .formula = "1 2 5"},
    {.name = "sus4", .formula = "1 4 5"},
    {.name = "11", .formula = "1 3 5 b7 9 11"},
    {.name = "min11", .formula = "1 b3 5 b7 9 11"},
    {.name = "13", .formula = "1 3 5 b7 9 11 13"},
    {.name = "maj13", .formula = "1 3 5 7 9 11 13"},
    {.name = "min13", .formula = "1 b3 5 b7 9 11 13"},
    {.name = "1", .formula = "1"},
    {.name = "5", .formula = "1 5"},
}};

std::vector<Interval> intervalsOf(std::string_view formula)
{
    std::vector<Interval> intervals;
    std::size_t start = 0;
    while (start < formula.size())
    {
        const auto end = std::min(formula.find(' ', start), formula.size());
        intervals.push_back(parseInterval(formula.substr(start, end - start)).value());
        start = end + 1;
    }
    std::ranges::sort(intervals);
    return intervals;
}

const std::array<std::vector<Interval>, kShorthands.size()>& shorthandFormulas()
{
    static const auto kFormulas = []
    {
        std::array<std::vector<Interval>, kShorthands.size()> result;
        std::ranges::transform(kShorthands, result.begin(),
                               [](const Shorthand& shorthand) { return intervalsOf(shorthand.formula); });
        return result;
    }();
    return kFormulas;
}

std::unexpected<ParseError> fail(const std::string_view text, const std::size_t position, const std::size_t length,
                                 std::string message)
{
    return std::unexpected(ParseError{
        .position = position, .token = std::string(text.substr(position, length)), .message = std::move(message)});
}

std::optional<std::vector<Interval>> shorthandFormula(const std::string_view name)
{
    const auto found = std::ranges::find(kShorthands, name, &Shorthand::name);
    if (found == kShorthands.end())
    {
        return std::nullopt;
    }
    return shorthandFormulas()[static_cast<std::size_t>(found - kShorthands.begin())];
}

std::expected<void, ParseError> applyDegree(const std::string_view text, const std::size_t start, const std::size_t end,
                                            std::vector<Interval>& formula)
{
    const auto item = text.substr(start, end - start);
    const bool omit = item.starts_with('*');
    const auto tokenStart = start + (omit ? 1 : 0);
    const auto interval = parseInterval(omit ? item.substr(1) : item);
    if (!interval)
    {
        return fail(text, tokenStart, end - tokenStart, "invalid Harte degree");
    }

    if (omit)
    {
        std::erase(formula, *interval);
    }
    else
    {
        formula.push_back(*interval);
    }
    return {};
}

std::expected<std::size_t, ParseError> applyDegreeList(const std::string_view text, const std::size_t open,
                                                       std::vector<Interval>& formula)
{
    const auto close = text.find(')', open);
    if (close == std::string_view::npos)
    {
        return fail(text, text.size(), 0, "missing closing parenthesis");
    }

    for (std::size_t itemStart = open + 1; itemStart < close;)
    {
        const auto itemEnd = std::min(text.find(',', itemStart), close);
        if (const auto applied = applyDegree(text, itemStart, itemEnd, formula); !applied)
        {
            return std::unexpected(applied.error());
        }
        itemStart = itemEnd + 1;
    }
    return close + 1;
}

std::expected<std::optional<Note>, ParseError> parseBass(const std::string_view text, std::size_t position,
                                                         const Note root)
{
    if (position >= text.size())
    {
        return std::nullopt;
    }
    if (text[position] != '/')
    {
        return fail(text, position, 1, "unexpected text after Harte chord");
    }
    ++position;
    const auto degree = parseInterval(text.substr(position));
    if (!degree)
    {
        return fail(text, position, text.size() - position, "invalid bass degree");
    }
    return transpose(root, *degree);
}

std::string degreeList(const std::vector<Interval>& formula)
{
    const auto degrees = formula |
                         std::views::filter([](const Interval& interval) { return interval != kPerfectUnison; }) |
                         std::views::transform([](const Interval& interval) { return interval.token(); }) |
                         std::ranges::to<std::vector>();
    return "(" + text::joined(degrees, ",") + ")";
}

std::string harteQuality(const std::vector<Interval>& formula)
{
    const auto& formulas = shorthandFormulas();
    if (const auto found = std::ranges::find(formulas, formula); found != formulas.end())
    {
        return std::string(kShorthands[static_cast<std::size_t>(found - formulas.begin())].name);
    }
    return degreeList(formula);
}

} // namespace

std::expected<Chord, ParseError> parseHarte(const std::string_view text, const NotePrefix& root)
{
    std::size_t position = root.length + 1;
    const auto shorthandEnd = std::min(text.find_first_of("(/", position), text.size());
    const auto shorthandText = text.substr(position, shorthandEnd - position);
    const bool hasDegreeList = shorthandEnd < text.size() && text[shorthandEnd] == '(';

    std::vector<Interval> formula;
    if (!shorthandText.empty())
    {
        auto shorthand = shorthandFormula(shorthandText);
        if (!shorthand)
        {
            return fail(text, position, shorthandText.size(), "unknown Harte shorthand");
        }
        formula = *std::move(shorthand);
    }
    else if (!hasDegreeList)
    {
        return fail(text, position, 1, "missing Harte quality");
    }
    position = shorthandEnd;

    if (hasDegreeList)
    {
        const auto end = applyDegreeList(text, position, formula);
        if (!end)
        {
            return std::unexpected(end.error());
        }
        position = *end;
    }

    const auto bass = parseBass(text, position, root.note);
    if (!bass)
    {
        return std::unexpected(bass.error());
    }
    return Chord(root.note, formula, *bass);
}

std::string harteSymbol(const Chord& chord)
{
    std::string result = formatNote(chord.root(), Accidentals::Ascii) + ":" + harteQuality(chord.formula());
    if (const auto bass = chord.bass())
    {
        result += "/" + intervalBetween(chord.root(), *bass).token();
    }
    return result;
}

} // namespace guitarcomposer::theory::detail
