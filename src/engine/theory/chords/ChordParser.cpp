// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/ChordParser.h"

#include "engine/text/Characters.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Tokens.h"
#include "engine/theory/chords/ChordParserDetail.h"
#include "engine/theory/chords/Harte.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <optional>
#include <utility>

namespace guitarcomposer::theory
{
namespace
{

enum class Base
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
    Base base = Base::None;
    bool majorSeventh = false;
    std::int32_t level = 0;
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

std::size_t codePointLength(const char lead)
{
    const auto byte = static_cast<unsigned char>(lead);
    if (byte < 0x80)
    {
        return 1;
    }
    if ((byte & 0xE0) == 0xC0)
    {
        return 2;
    }
    if ((byte & 0xF0) == 0xE0)
    {
        return 3;
    }
    return 4;
}

constexpr std::array<std::string_view, 3> kSymbolicMajorMarkers{"Δ", "△", "^"};
constexpr std::array<std::string_view, 3> kWordMajorMarkers{"maj", "Maj", "MAJ"};
constexpr std::array<std::string_view, 2> kShortMajorMarkers{"ma", "Ma"};
constexpr std::string_view kLetterMajorMarker = "M";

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

    void skipSpaces()
    {
        while (consume(" "))
        {
        }
    }

    bool consumeSixNineSlash()
    {
        if (spec_.level != 6 || spec_.sixNine || !rest().starts_with("/9"))
        {
            return false;
        }
        position_ += 2;
        spec_.sixNine = true;
        return true;
    }

    [[nodiscard]] std::unexpected<ParseError> error(const std::size_t start, std::string message) const
    {
        const auto length = std::max<std::size_t>(position_ - start, 1);
        return std::unexpected(ParseError{
            .position = start, .token = std::string(text_.substr(start, length)), .message = std::move(message)});
    }

    std::optional<std::int32_t> readNumber()
    {
        const auto begin = position_;
        while (position_ < text_.size() && text::isDigit(text_[position_]))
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

    std::expected<void, ParseError> setBase(const Base base, const std::size_t start)
    {
        if (spec_.base == base)
        {
            return error(start, "duplicate quality");
        }
        if (spec_.base != Base::None)
        {
            return error(start, "conflicting quality");
        }
        spec_.base = base;
        return {};
    }

    std::expected<void, ParseError> setLevel(const std::int32_t level, const std::size_t start)
    {
        if (spec_.level != 0)
        {
            return error(start, "duplicate extension");
        }
        spec_.level = level;
        return {};
    }

    std::expected<void, ParseError> parseLevel(const std::size_t start, const bool firstToken)
    {
        switch (const auto number = readNumber(); *number)
        {
        case 5:
            if (!firstToken)
            {
                return error(start, "a 5 here is not a chord extension");
            }
            return setBase(Base::Power, start);
        case 6:
        case 7:
        case 9:
        case 11:
        case 13:
            return setLevel(*number, start);
        case 69:
        {
            auto result = setLevel(6, start);
            spec_.sixNine = true;
            return result;
        }
        default:
            return error(start, "unknown extension");
        }
    }

    bool consumeMajorMarker(bool& symbolic)
    {
        for (const std::string_view token : kSymbolicMajorMarkers)
        {
            if (consume(token))
            {
                symbolic = true;
                return true;
            }
        }
        symbolic = false;
        for (const std::string_view token : kWordMajorMarkers)
        {
            if (consume(token))
            {
                return true;
            }
        }
        for (const std::string_view token : kShortMajorMarkers)
        {
            if (rest().starts_with(token) && rest().size() > token.size() && text::isDigit(rest()[token.size()]))
            {
                return consume(token);
            }
        }
        return consume(kLetterMajorMarker);
    }

    std::expected<void, ParseError> parseMajorMarker(const std::size_t start, const bool symbolic)
    {
        if (majorMarker_)
        {
            return error(start, "duplicate major marker");
        }
        majorMarker_ = true;
        skipMarkerGap();

        if (position_ < text_.size() && text::isDigit(text_[position_]))
        {
            return parseMajorLevel(start);
        }

        if (symbolic)
        {
            spec_.majorSeventh = true;
            return setLevel(7, start);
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

    std::expected<void, ParseError> parseMajorLevel(const std::size_t start)
    {
        const auto number = readNumber();
        if (*number == 6)
        {
            return setLevel(6, start);
        }
        if (*number != 7 && *number != 9 && *number != 11 && *number != 13)
        {
            return error(start, "unknown extension");
        }
        spec_.majorSeventh = true;
        return setLevel(*number, start);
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
        if (!number || (*number != 5 && *number != 9 && *number != 11 && *number != 13))
        {
            return error(start, "only 5, 9, 11 and 13 can be altered");
        }
        const Interval interval(*number, alteration);
        if (std::ranges::find(spec_.alterations, interval) != spec_.alterations.end())
        {
            return error(start, "duplicate alteration");
        }
        spec_.alterations.push_back(interval);
        return {};
    }

    std::expected<void, ParseError> parseAddition(const std::size_t start)
    {
        skipSpaces();
        const auto [alteration, length] = detail::parseAccidentals(rest());
        position_ += length;
        const auto number = readNumber();
        if (!number || (*number != 2 && *number != 4 && *number != 6 && *number != 9 && *number != 11 && *number != 13))
        {
            return error(start, "only 2, 4, 6, 9, 11 and 13 can be added");
        }
        const Interval interval(*number, alteration);
        if (std::ranges::find(spec_.additions, interval) != spec_.additions.end())
        {
            return error(start, "duplicate addition");
        }
        spec_.additions.push_back(interval);
        return {};
    }

    std::expected<void, ParseError> parseOmission(const std::size_t start)
    {
        skipSpaces();
        const auto number = readNumber();
        if (!number || (*number != 3 && *number != 5))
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
        bool& flag = second ? spec_.sus2 : spec_.sus4;
        if (flag)
        {
            return error(start, "duplicate sus");
        }
        flag = true;
        return {};
    }

    std::expected<void, ParseError> parseAlt(const std::size_t start)
    {
        if (spec_.altered)
        {
            return error(start, "duplicate alt");
        }
        spec_.altered = true;
        return {};
    }

    std::expected<void, ParseError> parseToken(const std::size_t start, const char c, const bool firstToken)
    {
        if (consume("add"))
        {
            return parseAddition(start);
        }
        if (consume("omit") || consume("no"))
        {
            return parseOmission(start);
        }
        if (consume("sus"))
        {
            return parseSus(start);
        }
        if (consume("alt"))
        {
            return parseAlt(start);
        }
        if (consume("aug"))
        {
            return setBase(Base::Augmented, start);
        }
        if (consume("dim") || consume("°") || (firstToken && consume("o")))
        {
            return setBase(Base::Diminished, start);
        }
        if (consume("ø") || consume("Ø"))
        {
            return setBase(Base::HalfDiminished, start);
        }

        if (bool symbolic = false; consumeMajorMarker(symbolic))
        {
            return parseMajorMarker(start, symbolic);
        }

        if (consume("min") || consume("mi") || consume("m"))
        {
            return setBase(Base::Minor, start);
        }

        if (firstToken && (c == '-' || c == '+'))
        {
            ++position_;
            return setBase(c == '-' ? Base::Minor : Base::Augmented, start);
        }

        if (const auto alteration = consumeAlterationSign())
        {
            return parseAlteration(start, *alteration);
        }

        if (text::isDigit(c))
        {
            return parseLevel(start, firstToken);
        }

        position_ += codePointLength(c);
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
    return spec.base == Base::None && !spec.majorSeventh && (spec.level == 0 || spec.level == 7) &&
           spec.alterations.empty();
}

bool hasExtensions(const QualitySpec& spec)
{
    return spec.level != 0 || spec.majorSeventh || spec.sus2 || spec.sus4 || !spec.alterations.empty();
}

bool hasMinorThird(const Base base)
{
    return base == Base::Minor || base == Base::Diminished || base == Base::HalfDiminished;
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

Interval fifthOf(const Base base)
{
    if (base == Base::Diminished || base == Base::HalfDiminished)
    {
        return kDiminishedFifth;
    }
    if (base == Base::Augmented)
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
    if (spec.base == Base::Diminished)
    {
        return kDiminishedSeventh;
    }
    return kMinorSeventh;
}

std::int32_t extensionLevel(const QualitySpec& spec)
{
    return spec.base == Base::HalfDiminished && spec.level == 0 ? 7 : spec.level;
}

void addExtensions(std::vector<Interval>& formula, const QualitySpec& spec)
{
    const std::int32_t level = extensionLevel(spec);
    if (level == 6)
    {
        formula.emplace_back(6);
        if (spec.sixNine)
        {
            formula.emplace_back(9);
        }
        return;
    }
    if (level < 7)
    {
        return;
    }

    formula.push_back(seventhOf(spec));
    if (level >= 9)
    {
        formula.emplace_back(9);
    }
    if (level == 11 || (level == 13 && hasMinorThird(spec.base)))
    {
        formula.emplace_back(11);
    }
    if (level == 13)
    {
        formula.emplace_back(13);
    }
}

void applyAlterations(std::vector<Interval>& formula, const std::vector<Interval>& alterations)
{
    for (const auto& alteration : alterations)
    {
        std::erase(formula, Interval(alteration.number()));
        if (std::ranges::find(formula, alteration) == formula.end())
        {
            formula.push_back(alteration);
        }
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

std::expected<std::vector<Interval>, ParseError> buildFormula(const QualitySpec& spec, const std::string_view text,
                                                              const std::size_t qualityStart)
{
    const auto fail = [&](std::string message)
    {
        return std::unexpected(ParseError{
            .position = qualityStart, .token = std::string(text.substr(qualityStart)), .message = std::move(message)});
    };

    std::vector<Interval> formula;
    if (spec.altered)
    {
        if (!isPlainDominantSeventh(spec))
        {
            return fail("alt only applies to a plain dominant seventh");
        }
        formula = {kPerfectUnison, kMajorThird, kMinorSeventh, kMinorNinth, kAugmentedNinth, kMinorThirteenth};
    }
    else if (spec.base == Base::Power)
    {
        if (hasExtensions(spec))
        {
            return fail("a power chord takes no extensions");
        }
        formula = {kPerfectUnison, kPerfectFifth};
    }
    else
    {
        formula = tertianFormula(spec);
    }

    for (const auto& addition : spec.additions)
    {
        if (std::ranges::find(formula, addition) == formula.end())
        {
            formula.push_back(addition);
        }
    }

    for (const std::int32_t omitted : spec.omissions)
    {
        removeNumber(formula, omitted);
    }

    return formula;
}

std::expected<Note, ParseError> parseSlashBass(const std::string_view text, const std::size_t position)
{
    const auto bassText = text.substr(position);
    if (bassText.empty())
    {
        return std::unexpected(ParseError{.position = position, .token = "", .message = "missing bass note"});
    }
    const auto bassPrefix = detail::parseNotePrefix(bassText);
    if (!bassPrefix)
    {
        return std::unexpected(ParseError{.position = position,
                                          .token = std::string(bassText.substr(0, codePointLength(bassText[0]))),
                                          .message = "expected a bass note"});
    }
    if (auto error = detail::accidentalError(*bassPrefix, bassText, position))
    {
        return std::unexpected(std::move(*error));
    }
    if (bassPrefix->length != bassText.size())
    {
        return std::unexpected(ParseError{.position = position + bassPrefix->length,
                                          .token = std::string(bassText.substr(bassPrefix->length)),
                                          .message = "unexpected text after bass note"});
    }
    return bassPrefix->note;
}

std::expected<ParsedChord, ParseError> parseSymbol(std::string_view text, const detail::NotePrefix& root)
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

std::expected<Chord, ParseError> detail::parseQuality(const Note root, const std::string_view quality)
{
    const auto parsed = parseSymbol(quality, NotePrefix{.note = root, .length = 0});
    if (!parsed)
    {
        return std::unexpected(parsed.error());
    }
    return std::get<Chord>(*parsed);
}

bool detail::isMajorMarker(const std::string_view text)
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
        return std::unexpected(ParseError{.position = 0, .token = "", .message = "missing chord root"});
    }

    const auto root = detail::parseNotePrefix(text);
    if (!root)
    {
        return std::unexpected(ParseError{.position = 0,
                                          .token = std::string(text.substr(0, codePointLength(text[0]))),
                                          .message = "expected a chord root A-G"});
    }
    if (auto error = detail::accidentalError(*root, text))
    {
        return std::unexpected(std::move(*error));
    }

    if (root->length < text.size() && text[root->length] == ':')
    {
        auto chord = detail::parseHarte(text, *root);
        if (!chord)
        {
            return std::unexpected(chord.error());
        }
        return *chord;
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
            return std::unexpected(ParseError{.position = position,
                                              .token = std::string(symbol),
                                              .message = parsed ? "expected a chord" : parsed.error().message});
        });
}

} // namespace guitarcomposer::theory
