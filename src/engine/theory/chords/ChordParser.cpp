// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/ChordParser.h"

#include "engine/text/Characters.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Tokens.h"
#include "engine/theory/chords/ChordQualityParser.h"
#include "engine/theory/chords/Harte.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

enum class BaseQuality
{
    None,
    Minor,
    Diminished,
    HalfDiminished,
    Augmented,
    Power
};

struct QualitySpec
{
    BaseQuality base = BaseQuality::None;
    bool majorSeventh = false;
    std::int32_t symbolNumber = 0;
    bool sixNine = false;
    bool sus2 = false;
    bool sus4 = false;
    bool altered = false;
    std::vector<Interval> alterations;
    std::vector<Interval> additions;
    std::vector<std::int32_t> omissions;
};

bool isSeparator(const char c)
{
    return c == ' ' || c == '(' || c == ')' || c == ',';
}

constexpr std::array<std::string_view, 3> kSymbolicMajorMarkers{"Δ", "△", "^"};
constexpr std::array<std::string_view, 3> kWordMajorMarkers{"maj", "Maj", "MAJ"};
constexpr std::array<std::string_view, 2> kShortMajorMarkers{"ma", "Ma"};
constexpr std::string_view kLetterMajorMarker = "M";
constexpr std::array<std::string_view, 3> kMinorMarkers{"min", "mi", "m"};
constexpr std::array<std::string_view, 2> kDiminishedMarkers{"dim", "°"};
constexpr std::array<std::string_view, 2> kHalfDiminishedMarkers{"ø", "Ø"};
constexpr std::array<std::string_view, 2> kOmissionMarkers{"omit", "no"};

constexpr std::array kSeventhSymbolNumbers{7, 9, 11, 13};
constexpr std::array kAlterableNumbers{5, 9, 11, 13};
constexpr std::array kAddableNumbers{2, 4, 6, 9, 11, 13};

enum class MajorMarker
{
    None,
    Word,
    Symbolic
};

class QualityParser
{
  public:
    QualityParser(const std::string_view input, const std::size_t start) : text_(input), position_(start) {}

    std::expected<QualitySpec, ParseError> parse()
    {
        bool firstToken = true;
        while (position_ < text_.size())
        {
            const std::size_t start = position_;
            const char c = text_[position_];

            if (c == '/')
            {
                if (consumeSixNineSlash())
                {
                    continue;
                }
                break;
            }

            if (isSeparator(c))
            {
                ++position_;
                continue;
            }

            if (auto handled = parseToken(start, c, firstToken); !handled)
            {
                return std::unexpected(handled.error());
            }
            firstToken = false;
        }
        return spec_;
    }

    [[nodiscard]] std::size_t end() const { return position_; }

  private:
    [[nodiscard]] std::string_view rest() const { return text_.substr(position_); }

    bool consume(const std::string_view token)
    {
        if (!rest().starts_with(token))
        {
            return false;
        }
        position_ += token.size();
        return true;
    }

    bool consumeAny(const std::span<const std::string_view> tokens)
    {
        return std::ranges::any_of(tokens, [this](const std::string_view token) { return consume(token); });
    }

    void skipSpaces()
    {
        while (consume(" "))
        {
        }
    }

    bool consumeSixNineSlash()
    {
        if (spec_.symbolNumber != 6 || spec_.sixNine || !rest().starts_with("/9"))
        {
            return false;
        }
        position_ += 2;
        spec_.sixNine = true;
        return true;
    }

    [[nodiscard]] std::unexpected<ParseError> error(const std::size_t start, const std::string_view message) const
    {
        const auto length = std::max<std::size_t>(position_ - start, 1);
        return parseFailure(start, text_.substr(start, length), std::string(message));
    }

    std::expected<void, ParseError> setFlag(bool& flag, const std::size_t start,
                                            const std::string_view duplicateMessage) const
    {
        if (flag)
        {
            return error(start, duplicateMessage);
        }
        flag = true;
        return {};
    }

    std::expected<void, ParseError> addUnique(std::vector<Interval>& intervals, const Interval interval,
                                              const std::size_t start, const std::string_view duplicateMessage) const
    {
        if (std::ranges::contains(intervals, interval))
        {
            return error(start, duplicateMessage);
        }
        intervals.push_back(interval);
        return {};
    }

    [[nodiscard]] bool digitAhead(const std::size_t offset = 0) const
    {
        const auto at = position_ + offset;
        return at < text_.size() && text::isDigit(text_[at]);
    }

    std::optional<std::int32_t> readNumber()
    {
        const auto begin = position_;
        while (digitAhead())
        {
            ++position_;
        }
        if (begin == position_)
        {
            return std::nullopt;
        }
        std::int32_t value = 0;
        std::from_chars(text_.data() + begin, text_.data() + position_, value);
        return value;
    }

    std::expected<void, ParseError> setBase(const BaseQuality base, const std::size_t start)
    {
        if (spec_.base == base)
        {
            return error(start, "duplicate quality");
        }
        if (spec_.base != BaseQuality::None)
        {
            return error(start, "conflicting quality");
        }
        spec_.base = base;
        return {};
    }

    std::expected<void, ParseError> setSymbolNumber(const std::int32_t number, const std::size_t start)
    {
        if (spec_.symbolNumber != 0)
        {
            return error(start, "duplicate extension");
        }
        spec_.symbolNumber = number;
        return {};
    }

    std::expected<void, ParseError> parseSymbolNumber(const std::size_t start, const bool firstToken)
    {
        switch (const auto number = readNumber(); *number)
        {
        case 5:
            if (!firstToken)
            {
                return error(start, "a 5 here is not a chord extension");
            }
            return setBase(BaseQuality::Power, start);
        case 6:
        case 7:
        case 9:
        case 11:
        case 13:
            return setSymbolNumber(*number, start);
        case 69:
        {
            auto result = setSymbolNumber(6, start);
            spec_.sixNine = true;
            return result;
        }
        default:
            return error(start, "unknown extension");
        }
    }

    bool consumeShortMajorMarker()
    {
        for (const std::string_view token : kShortMajorMarkers)
        {
            if (rest().starts_with(token) && digitAhead(token.size()))
            {
                return consume(token);
            }
        }
        return false;
    }

    MajorMarker consumeMajorMarker()
    {
        if (consumeAny(kSymbolicMajorMarkers))
        {
            return MajorMarker::Symbolic;
        }
        if (consumeAny(kWordMajorMarkers) || consumeShortMajorMarker() || consume(kLetterMajorMarker))
        {
            return MajorMarker::Word;
        }
        return MajorMarker::None;
    }

    std::expected<void, ParseError> parseMajorMarker(const std::size_t start, const MajorMarker marker)
    {
        if (auto marked = setFlag(majorMarker_, start, "duplicate major marker"); !marked)
        {
            return marked;
        }
        skipMarkerGap();

        if (digitAhead())
        {
            return parseMajorSymbolNumber(start);
        }

        if (marker == MajorMarker::Symbolic)
        {
            spec_.majorSeventh = true;
            return setSymbolNumber(7, start);
        }
        return {};
    }

    void skipMarkerGap()
    {
        while (position_ < text_.size() && (text_[position_] == ' ' || text_[position_] == '('))
        {
            ++position_;
        }
    }

    std::expected<void, ParseError> parseMajorSymbolNumber(const std::size_t start)
    {
        const auto number = readNumber();
        if (*number == 6)
        {
            return setSymbolNumber(6, start);
        }
        if (!std::ranges::contains(kSeventhSymbolNumbers, *number))
        {
            return error(start, "unknown extension");
        }
        spec_.majorSeventh = true;
        return setSymbolNumber(*number, start);
    }

    std::optional<std::int32_t> consumeAlterationSign()
    {
        static constexpr std::array<std::pair<std::string_view, std::int32_t>, 6> kAlterationSigns{
            {{kUnicodeFlat, kFlat},
             {kUnicodeSharp, kSharp},
             {kAsciiFlat, kFlat},
             {kAsciiSharp, kSharp},
             {"-", kFlat},
             {"+", kSharp}}};
        for (const auto& [token, alteration] : kAlterationSigns)
        {
            if (consume(token))
            {
                return alteration;
            }
        }
        return std::nullopt;
    }

    std::expected<void, ParseError> parseAlteration(const std::size_t start, const std::int32_t alteration)
    {
        const auto number = readNumber();
        if (!number || !std::ranges::contains(kAlterableNumbers, *number))
        {
            return error(start, "only 5, 9, 11 and 13 can be altered");
        }
        return addUnique(spec_.alterations, Interval(*number, alteration), start, "duplicate alteration");
    }

    std::expected<void, ParseError> parseAddition(const std::size_t start)
    {
        skipSpaces();
        const auto [alteration, length] = helpers::parseAccidentals(rest());
        position_ += length;
        const auto number = readNumber();
        if (!number || !std::ranges::contains(kAddableNumbers, *number))
        {
            return error(start, "only 2, 4, 6, 9, 11 and 13 can be added");
        }
        return addUnique(spec_.additions, Interval(*number, alteration), start, "duplicate addition");
    }

    std::expected<void, ParseError> parseOmission(const std::size_t start)
    {
        skipSpaces();
        const auto number = readNumber();
        if (!number || !std::ranges::contains(kOmissibleIntervalNumbers, *number))
        {
            return error(start, "only the 3rd or the 5th can be omitted");
        }
        spec_.omissions.push_back(*number);
        return {};
    }

    std::expected<void, ParseError> parseSus(const std::size_t start)
    {
        const bool second = consume("2");
        if (!second)
        {
            consume("4");
        }
        return setFlag(second ? spec_.sus2 : spec_.sus4, start, "duplicate sus");
    }

    std::expected<void, ParseError> parseToken(const std::size_t start, const char c, const bool firstToken)
    {
        if (consume("add"))
        {
            return parseAddition(start);
        }
        if (consumeAny(kOmissionMarkers))
        {
            return parseOmission(start);
        }
        if (consume("sus"))
        {
            return parseSus(start);
        }
        if (consume("alt"))
        {
            return setFlag(spec_.altered, start, "duplicate alt");
        }
        if (consume("aug"))
        {
            return setBase(BaseQuality::Augmented, start);
        }
        if (consumeAny(kDiminishedMarkers) || (firstToken && consume("o")))
        {
            return setBase(BaseQuality::Diminished, start);
        }
        if (consumeAny(kHalfDiminishedMarkers))
        {
            return setBase(BaseQuality::HalfDiminished, start);
        }

        if (const auto marker = consumeMajorMarker(); marker != MajorMarker::None)
        {
            return parseMajorMarker(start, marker);
        }

        if (consumeAny(kMinorMarkers))
        {
            return setBase(BaseQuality::Minor, start);
        }

        if (firstToken && (c == '-' || c == '+'))
        {
            ++position_;
            return setBase(c == '-' ? BaseQuality::Minor : BaseQuality::Augmented, start);
        }

        if (const auto alteration = consumeAlterationSign())
        {
            return parseAlteration(start, *alteration);
        }

        if (text::isDigit(c))
        {
            return parseSymbolNumber(start, firstToken);
        }

        position_ += text::firstCharacter(rest()).size();
        return error(start, "unknown token");
    }

    std::string_view text_;
    std::size_t position_;
    QualitySpec spec_;
    bool majorMarker_ = false;
};

void removeNumber(std::vector<Interval>& formula, std::int32_t number)
{
    std::erase_if(formula, [number](const Interval& interval) { return interval.number() == number; });
}

bool isPlainDominantSeventh(const QualitySpec& spec)
{
    return spec.base == BaseQuality::None && !spec.majorSeventh && (spec.symbolNumber == 0 || spec.symbolNumber == 7) &&
           spec.alterations.empty();
}

bool hasExtensions(const QualitySpec& spec)
{
    return spec.symbolNumber != 0 || spec.majorSeventh || spec.sus2 || spec.sus4 || !spec.alterations.empty();
}

bool hasMinorThird(const BaseQuality base)
{
    return base == BaseQuality::Minor || base == BaseQuality::Diminished || base == BaseQuality::HalfDiminished;
}

void addThird(std::vector<Interval>& formula, const QualitySpec& spec)
{
    if (spec.sus2)
    {
        formula.emplace_back(2);
    }
    if (spec.sus4)
    {
        formula.emplace_back(4);
    }
    if (!spec.sus2 && !spec.sus4)
    {
        formula.push_back(hasMinorThird(spec.base) ? kMinorThird : kMajorThird);
    }
}

Interval fifthOf(const BaseQuality base)
{
    if (base == BaseQuality::Diminished || base == BaseQuality::HalfDiminished)
    {
        return kDiminishedFifth;
    }
    if (base == BaseQuality::Augmented)
    {
        return kAugmentedFifth;
    }
    return kPerfectFifth;
}

Interval seventhOf(const QualitySpec& spec)
{
    if (spec.majorSeventh)
    {
        return kMajorSeventh;
    }
    if (spec.base == BaseQuality::Diminished)
    {
        return kDiminishedSeventh;
    }
    return kMinorSeventh;
}

std::int32_t symbolNumberOf(const QualitySpec& spec)
{
    return spec.base == BaseQuality::HalfDiminished && spec.symbolNumber == 0 ? 7 : spec.symbolNumber;
}

void addExtensions(std::vector<Interval>& formula, const QualitySpec& spec)
{
    const std::int32_t number = symbolNumberOf(spec);
    if (number == 6)
    {
        formula.emplace_back(6);
        if (spec.sixNine)
        {
            formula.emplace_back(9);
        }
        return;
    }
    if (number < 7)
    {
        return;
    }

    formula.push_back(seventhOf(spec));
    if (number >= 9)
    {
        formula.emplace_back(9);
    }
    if (number == 11 || (number == 13 && hasMinorThird(spec.base)))
    {
        formula.emplace_back(11);
    }
    if (number == 13)
    {
        formula.emplace_back(13);
    }
}

void addIfMissing(std::vector<Interval>& formula, const Interval interval)
{
    if (!std::ranges::contains(formula, interval))
    {
        formula.push_back(interval);
    }
}

void applyAlterations(std::vector<Interval>& formula, const std::vector<Interval>& alterations)
{
    for (const auto& alteration : alterations)
    {
        std::erase(formula, Interval(alteration.number()));
        addIfMissing(formula, alteration);
    }
}

std::vector<Interval> tertianFormula(const QualitySpec& spec)
{
    std::vector formula{kPerfectUnison};
    addThird(formula, spec);
    formula.push_back(fifthOf(spec.base));
    addExtensions(formula, spec);
    applyAlterations(formula, spec.alterations);
    return formula;
}

std::expected<std::vector<Interval>, std::string> baseFormula(const QualitySpec& spec)
{
    if (spec.altered)
    {
        if (!isPlainDominantSeventh(spec))
        {
            return std::unexpected("alt only applies to a plain dominant seventh");
        }
        return std::vector{kPerfectUnison, kMajorThird, kMinorSeventh, kMinorNinth, kAugmentedNinth, kMinorThirteenth};
    }
    if (spec.base == BaseQuality::Power)
    {
        if (hasExtensions(spec))
        {
            return std::unexpected("a power chord takes no extensions");
        }
        return std::vector{kPerfectUnison, kPerfectFifth};
    }
    return tertianFormula(spec);
}

std::expected<std::vector<Interval>, ParseError> buildFormula(const QualitySpec& spec, const std::string_view text,
                                                              const std::size_t qualityStart)
{
    auto formula = baseFormula(spec);
    if (!formula)
    {
        return parseFailure(qualityStart, text.substr(qualityStart), std::move(formula.error()));
    }

    for (const auto& addition : spec.additions)
    {
        addIfMissing(*formula, addition);
    }

    for (const std::int32_t omitted : spec.omissions)
    {
        removeNumber(*formula, omitted);
    }

    return *std::move(formula);
}

std::expected<Note, ParseError> parseSlashBass(const std::string_view text, const std::size_t position)
{
    return helpers::parseNoteOnly(text.substr(position), position,
                                  {.missing = "missing bass note",
                                   .unknownLetter = "expected a bass note",
                                   .trailing = "unexpected text after bass note"});
}

std::expected<Chord, ParseError> parseSymbol(std::string_view text, const helpers::NotePrefix& root)
{
    QualityParser quality(text, root.length);
    const auto spec = quality.parse();
    if (!spec)
    {
        return std::unexpected(spec.error());
    }

    const auto formula = buildFormula(*spec, text, root.length);
    if (!formula)
    {
        return std::unexpected(formula.error());
    }

    std::optional<Note> bass;
    if (const auto slash = quality.end(); slash < text.size())
    {
        const auto parsed = parseSlashBass(text, slash + 1);
        if (!parsed)
        {
            return std::unexpected(parsed.error());
        }
        bass = *parsed;
    }
    return Chord(root.note, *formula, bass);
}

} // namespace

std::expected<Chord, ParseError> helpers::parseQuality(const Note root, const std::string_view quality)
{
    return parseSymbol(quality, NotePrefix{.note = root, .length = 0});
}

bool helpers::isMajorMarker(const std::string_view text)
{
    return std::ranges::contains(kSymbolicMajorMarkers, text) || std::ranges::contains(kWordMajorMarkers, text) ||
           std::ranges::contains(kShortMajorMarkers, text) || text == kLetterMajorMarker;
}

std::expected<ParsedChord, ParseError> parseChord(const std::string_view text)
{
    if (text == "N" || text == "NC" || text == "N.C." || text == "N.C")
    {
        return NoChord{};
    }

    if (text.empty())
    {
        return parseFailure(0, "", "missing chord root");
    }

    auto root = helpers::readNotePrefix(text, 0, "expected a chord root A-G");
    if (!root)
    {
        return std::unexpected(std::move(root.error()));
    }

    if (root->length < text.size() && text[root->length] == ':')
    {
        return helpers::parseHarte(text, *root);
    }

    return parseSymbol(text, *root);
}

std::optional<Chord> parsePlayableChord(const std::string_view text)
{
    const auto parsed = parseChord(text);
    if (!parsed || !std::holds_alternative<Chord>(*parsed))
    {
        return std::nullopt;
    }
    return std::get<Chord>(*parsed);
}

std::expected<std::vector<Chord>, ParseError> parseChordSequence(const std::string_view text)
{
    return readTokens<Chord>(
        text, " ",
        [](const std::string_view symbol, const std::size_t position) -> std::expected<Chord, ParseError>
        {
            const auto parsed = parseChord(symbol);
            if (parsed && std::holds_alternative<Chord>(*parsed))
            {
                return std::get<Chord>(*parsed);
            }
            return parseFailure(position, symbol, parsed ? "expected a chord" : parsed.error().message);
        });
}

} // namespace guitarcomposer::theory
