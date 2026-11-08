// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/harmony/Roman.h"

#include "engine/theory/Constants.h"
#include "engine/theory/Tokens.h"
#include "engine/theory/chords/ChordParserDetail.h"
#include "engine/theory/chords/SymbolSuffix.h"
#include "engine/theory/harmony/Diatonic.h"
#include "engine/theory/pitch/Interval.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace guitarcomposer::theory
{
namespace
{

constexpr std::string_view kDiminishedMark = "°";
constexpr std::string_view kHalfDiminishedMark = "ø";
constexpr std::string_view kAugmentedMark = "+";
constexpr std::array<std::string_view, 5> kNumeralMarks{kDiminishedMark, "o", kHalfDiminishedMark, "Ø", kAugmentedMark};

constexpr std::array<std::string_view, kLettersPerOctave> kUpperNumerals{"I", "II", "III", "IV", "V", "VI", "VII"};
constexpr std::array<std::string_view, kLettersPerOctave> kLowerNumerals{"i", "ii", "iii", "iv", "v", "vi", "vii"};

enum class Shape
{
    MajorTriad,
    MinorTriad,
    DiminishedTriad,
    AugmentedTriad,
    Dominant7,
    Major7,
    Minor7,
    HalfDiminished7,
    Diminished7,
    MinorMajor7,
    Other
};

Shape shapeOf(const Chord& chord)
{
    static const std::array<std::pair<Shape, std::vector<Interval>>, 10> kShapes{{
        {Shape::MajorTriad, {kPerfectUnison, kMajorThird, kPerfectFifth}},
        {Shape::MinorTriad, {kPerfectUnison, kMinorThird, kPerfectFifth}},
        {Shape::DiminishedTriad, {kPerfectUnison, kMinorThird, kDiminishedFifth}},
        {Shape::AugmentedTriad, {kPerfectUnison, kMajorThird, kAugmentedFifth}},
        {Shape::Dominant7, {kPerfectUnison, kMajorThird, kPerfectFifth, kMinorSeventh}},
        {Shape::Major7, {kPerfectUnison, kMajorThird, kPerfectFifth, kMajorSeventh}},
        {Shape::Minor7, {kPerfectUnison, kMinorThird, kPerfectFifth, kMinorSeventh}},
        {Shape::HalfDiminished7, {kPerfectUnison, kMinorThird, kDiminishedFifth, kMinorSeventh}},
        {Shape::Diminished7, {kPerfectUnison, kMinorThird, kDiminishedFifth, kDiminishedSeventh}},
        {Shape::MinorMajor7, {kPerfectUnison, kMinorThird, kPerfectFifth, kMajorSeventh}},
    }};
    for (const auto& [shape, formula] : kShapes)
    {
        if (chord.formula() == formula)
        {
            return shape;
        }
    }
    return Shape::Other;
}

bool isTriad(const Shape shape)
{
    return shape <= Shape::AugmentedTriad;
}

bool isSeventh(const Shape shape)
{
    return shape >= Shape::Dominant7 && shape <= Shape::MinorMajor7;
}

std::string triadMark(const Shape shape)
{
    if (shape == Shape::DiminishedTriad)
    {
        return std::string(kDiminishedMark);
    }
    if (shape == Shape::AugmentedTriad)
    {
        return std::string(kAugmentedMark);
    }
    return "";
}

std::string seventhMark(const Shape shape, const SymbolStyle style, const bool inverted)
{
    std::string seven = inverted ? "" : "7";
    switch (shape)
    {
    case Shape::Major7:
    case Shape::MinorMajor7:
        return std::string(majorSeventhMark(style)) + seven;
    case Shape::HalfDiminished7:
        return std::string(kHalfDiminishedMark) + seven;
    case Shape::Diminished7:
        return std::string(kDiminishedMark) + seven;
    default:
        return seven;
    }
}

std::optional<Interval> toneWithNumber(const std::vector<Interval>& formula, const std::int32_t simpleNumber)
{
    const auto found = std::ranges::find(formula, simpleNumber, &Interval::simpleNumber);
    return found == formula.end() ? std::nullopt : std::optional(*found);
}

std::int32_t scaleAlteration(const Scale& key, const std::int32_t degree)
{
    const auto tone = toneWithNumber(key.type().formula, degree);
    return tone ? tone->alteration() : kNatural;
}

std::int32_t chordToneNumber(const std::int32_t inversion)
{
    return 2 * inversion + 1;
}

std::int32_t inversionOf(const Chord& chord)
{
    const auto bassInterval = chord.bassInterval();
    if (!bassInterval)
    {
        return 0;
    }
    const std::int32_t offset = bassInterval->pitchClassOffset();
    const auto found = std::ranges::find(chord.formula(), offset, &Interval::pitchClassOffset);
    if (found == chord.formula().end())
    {
        return -1;
    }
    const std::int32_t number = found->simpleNumber();
    return number == 3 || number == 5 || number == 7 ? (number - 1) / 2 : -1;
}

struct Figure
{
    std::string_view text;
    std::int32_t inversion;
    bool seventh;
};

constexpr std::array<Figure, 5> kFigures{{
    {.text = "65", .inversion = 1, .seventh = true},
    {.text = "43", .inversion = 2, .seventh = true},
    {.text = "42", .inversion = 3, .seventh = true},
    {.text = "64", .inversion = 2, .seventh = false},
    {.text = "6", .inversion = 1, .seventh = false},
}};

DisplayOptions symbolOptionsFor(const DisplayOptions& options)
{
    DisplayOptions symbolOptions = options;
    symbolOptions.symbolStyle = options.symbolStyle == SymbolStyle::Jazz ? SymbolStyle::Jazz : SymbolStyle::Pop;
    return symbolOptions;
}

void removeMinorMarker(std::string& suffix)
{
    if ((suffix.starts_with('m') && !suffix.starts_with("maj")) || suffix.starts_with('-'))
    {
        suffix.erase(0, 1);
    }
}

std::string takeTriadMark(std::string& suffix)
{
    for (const auto& [name, symbol] : {std::pair{"dim", kDiminishedMark}, std::pair{"aug", kAugmentedMark}})
    {
        if (suffix.starts_with(name))
        {
            suffix.erase(0, std::string_view(name).size());
            return std::string(symbol);
        }
    }
    return "";
}

bool endsWithFigure(const std::string_view text)
{
    return std::ranges::any_of(kFigures, [&](const Figure& figure) { return text.ends_with(figure.text); });
}

std::string symbolSuffix(const Chord& chord, const bool upperCase, const Catalogue& catalogue,
                         const DisplayOptions& options)
{
    auto suffix = chordSuffix(chord, catalogue, symbolOptionsFor(options));
    if (!upperCase)
    {
        removeMinorMarker(suffix);
    }
    const auto mark = takeTriadMark(suffix);

    if (endsWithFigure(suffix))
    {
        return mark + "(" + suffix + ")";
    }
    return mark + suffix;
}

std::string_view figureText(const std::int32_t inversion, const bool seventh)
{
    const auto found = std::ranges::find_if(kFigures, [&](const Figure& figure)
                                            { return figure.inversion == inversion && figure.seventh == seventh; });
    return found == kFigures.end() ? "" : found->text;
}

bool measuresFromScale(const Scale& key, const DisplayOptions& options)
{
    return options.numeralReference == NumeralReference::CurrentScale && key.isHeptatonic();
}

struct NumeralDegree
{
    std::int32_t degree;
    bool upperCase;
    std::size_t length;
};

std::optional<NumeralDegree> parseDegree(const std::string_view text)
{
    for (std::int32_t index = kLettersPerOctave - 1; index >= 0; --index)
    {
        const auto i = static_cast<std::size_t>(index);
        if (text.starts_with(kUpperNumerals[i]))
        {
            return NumeralDegree{.degree = index + 1, .upperCase = true, .length = kUpperNumerals[i].size()};
        }
        if (text.starts_with(kLowerNumerals[i]))
        {
            return NumeralDegree{.degree = index + 1, .upperCase = false, .length = kLowerNumerals[i].size()};
        }
    }
    return std::nullopt;
}

std::optional<Figure> takeFigure(std::string_view& text)
{
    for (const auto& figure : kFigures)
    {
        if (text.ends_with(figure.text))
        {
            text.remove_suffix(figure.text.size());
            return figure;
        }
    }
    return std::nullopt;
}

std::string takeNumeralMark(std::string& body)
{
    for (const std::string_view mark : kNumeralMarks)
    {
        if (body.starts_with(mark))
        {
            body.erase(0, mark.size());
            return std::string(mark);
        }
    }
    return "";
}

std::string qualitySymbol(const std::string_view text, const bool upperCase, const std::optional<Figure>& figure)
{
    std::string body(text);
    std::string base = takeNumeralMark(body);
    if (figure && figure->seventh && body.find('7') == std::string::npos)
    {
        body = detail::isMajorMarker(body) ? body + "7" : "7" + body;
    }
    if (base.empty() && !upperCase)
    {
        base = "m";
    }
    return base + body;
}

Note numeralRoot(const Scale& key, const std::int32_t degree, const std::int32_t alteration,
                 const DisplayOptions& options)
{
    const std::int32_t scaleOffset = measuresFromScale(key, options) ? scaleAlteration(key, degree) : 0;
    return transpose(key.tonic(), Interval(degree, alteration + scaleOffset));
}

std::optional<Chord> withInversion(const Chord& chord, const std::int32_t inversion)
{
    const auto tone = toneWithNumber(chord.formula(), chordToneNumber(inversion));
    if (!tone)
    {
        return std::nullopt;
    }
    return chord.withBass(transpose(chord.root(), *tone));
}

Chord withBassDegree(const Chord& chord, const Interval degree)
{
    const auto tone = toneWithNumber(chord.formula(), degree.simpleNumber());
    return chord.withBass(transpose(chord.root(), tone && degree.alteration() == kNatural ? *tone : degree));
}

std::optional<Interval> appliedResolution(const Chord& chord, const Shape shape)
{
    if (shape == Shape::DiminishedTriad || shape == Shape::Diminished7 || shape == Shape::HalfDiminished7)
    {
        return kMinorSecond;
    }
    if (shape == Shape::MajorTriad || (chord.hasInterval(kMajorThird) && chord.hasInterval(kMinorSeventh)))
    {
        return kPerfectFourth;
    }
    return std::nullopt;
}

std::optional<Scale> tonicisedKey(const Catalogue& catalogue, const Note tonic, const bool major)
{
    const ScaleType* type = catalogue.scale(major ? "major" : "harmonic-minor");
    if (!type)
    {
        return std::nullopt;
    }
    return Scale(tonic, *type);
}

DisplayOptions appliedOptions(const DisplayOptions& options)
{
    DisplayOptions applied = options;
    applied.numeralReference = NumeralReference::CurrentScale;
    return applied;
}

struct TonicisableTriad
{
    Chord triad;
    bool major;
};

std::optional<TonicisableTriad> tonicisableTriad(const Scale& key, const Note root)
{
    const auto degree = key.degreeOf(root.pitchClass());
    if (!degree || *degree == 1)
    {
        return std::nullopt;
    }
    auto triad = diatonicChord(key, *degree, Stack::Triads);
    if (!triad || triad->root() != root)
    {
        return std::nullopt;
    }
    const Shape shape = shapeOf(*triad);
    if (shape != Shape::MajorTriad && shape != Shape::MinorTriad)
    {
        return std::nullopt;
    }
    return TonicisableTriad{.triad = *std::move(triad), .major = shape == Shape::MajorTriad};
}

struct SecondaryTargetNumeral
{
    std::int32_t degree;
    std::int32_t alteration;
    bool upperCase;
};

struct SecondarySplit
{
    std::size_t slash;
    std::optional<SecondaryTargetNumeral> target;
};

std::optional<SecondarySplit> splitSecondary(const std::string_view token)
{
    const auto slash = token.rfind('/');
    if (slash == std::string_view::npos)
    {
        return std::nullopt;
    }
    const auto text = token.substr(slash + 1);
    const auto [alteration, length] = detail::parseAccidentals(text);
    const auto numeral = parseDegree(text.substr(length));
    if (!numeral)
    {
        return std::nullopt;
    }
    if (length + numeral->length != text.size())
    {
        return SecondarySplit{.slash = slash, .target = std::nullopt};
    }
    return SecondarySplit{.slash = slash,
                          .target = SecondaryTargetNumeral{
                              .degree = numeral->degree, .alteration = alteration, .upperCase = numeral->upperCase}};
}

std::unexpected<ParseError> parseFailure(const std::string_view token, const std::size_t offset, const std::size_t at,
                                         std::string message)
{
    return std::unexpected(
        ParseError{.position = offset + at, .token = std::string(token), .message = std::move(message)});
}

std::expected<Chord, ParseError> parsePlainNumeral(const std::string_view token, const std::size_t offset,
                                                   const Scale& key, const DisplayOptions& options)
{
    const auto fail = [&](const std::size_t at, std::string message)
    { return parseFailure(token, offset, at, std::move(message)); };

    const auto [alteration, length] = detail::parseAccidentals(token);
    std::size_t position = length;
    const auto numeral = parseDegree(token.substr(position));
    if (!numeral)
    {
        return fail(position, "expected a roman numeral I-VII");
    }
    position += numeral->length;

    auto rest = token.substr(position);
    std::optional<Interval> slashDegree;
    if (const auto slash = rest.find('/'); slash != std::string_view::npos)
    {
        const auto parsed = parseInterval(rest.substr(slash + 1));
        if (!parsed)
        {
            return fail(position + slash + 1, "invalid bass degree");
        }
        slashDegree = *parsed;
        rest = rest.substr(0, slash);
    }

    const auto figure = takeFigure(rest);
    if (figure && slashDegree)
    {
        return fail(position, "an inversion figure and a bass degree both set the bass");
    }

    const Note root = numeralRoot(key, numeral->degree, alteration, options);
    const auto chord = detail::parseQuality(root, qualitySymbol(rest, numeral->upperCase, figure));
    if (!chord)
    {
        return fail(position, "unknown chord quality \"" + std::string(rest) + "\"");
    }

    if (figure)
    {
        const auto inverted = withInversion(*chord, figure->inversion);
        if (!inverted)
        {
            return fail(position, "the chord has no tone for this inversion");
        }
        return *inverted;
    }
    if (slashDegree)
    {
        return withBassDegree(*chord, *slashDegree);
    }
    return *chord;
}

std::expected<Chord, ParseError> parseNumeral(const std::string_view token, const std::size_t offset, const Scale& key,
                                              const Catalogue& catalogue, const DisplayOptions& options)
{
    const auto secondary = splitSecondary(token);
    if (!secondary)
    {
        return parsePlainNumeral(token, offset, key, options);
    }
    const auto& target = secondary->target;
    if (!target)
    {
        return parseFailure(token, offset, secondary->slash + 1,
                            "a secondary target is a plain numeral such as V or ii");
    }
    const auto applied = token.substr(0, secondary->slash);
    if (const auto inner = splitSecondary(applied))
    {
        return parseFailure(token, offset, inner->slash + 1, "a secondary numeral has one slash level");
    }

    const Note targetRoot = numeralRoot(key, target->degree, target->alteration, options);
    const auto tonicised = tonicisedKey(catalogue, targetRoot, target->upperCase);
    if (!tonicised)
    {
        return parseFailure(token, offset, secondary->slash + 1, "the catalogue has no scale to tonicise");
    }
    auto chord = parsePlainNumeral(applied, offset, *tonicised, appliedOptions(options));
    if (!chord)
    {
        chord.error().token = std::string(token);
    }
    return chord;
}

FunctionName functionOf(const Interval fromTonic)
{
    constexpr std::array kFunctions{FunctionName::Tonic,       FunctionName::Supertonic, FunctionName::Mediant,
                                    FunctionName::Subdominant, FunctionName::Dominant,   FunctionName::Submediant,
                                    FunctionName::LeadingTone};
    if (fromTonic.number() == 7 && fromTonic.pitchClassOffset() != kMajorSeventh.pitchClassOffset())
    {
        return FunctionName::Subtonic;
    }
    return kFunctions[static_cast<std::size_t>(fromTonic.number() - 1)];
}

std::string numeralText(const RomanNumeral& numeral, const Accidentals accidentals)
{
    const auto& numerals = numeral.upperCase ? kUpperNumerals : kLowerNumerals;
    return formatAlteration(numeral.alteration, accidentals) +
           std::string(numerals[static_cast<std::size_t>(numeral.degree - 1)]);
}

bool hasFigure(const Shape shape, const std::int32_t inversion)
{
    return (isTriad(shape) && inversion >= 0 && inversion <= 2) || (isSeventh(shape) && inversion >= 0);
}

std::string figuredSuffix(const Shape shape, const std::int32_t inversion, const SymbolStyle style)
{
    const auto mark = isTriad(shape) ? triadMark(shape) : seventhMark(shape, style, inversion != 0);
    return mark + std::string(figureText(inversion, isSeventh(shape)));
}

std::string slashSuffix(const Chord& chord, const Shape shape, const bool upperCase, const Catalogue& catalogue,
                        const DisplayOptions& options)
{
    std::string suffix;
    if (isTriad(shape))
    {
        suffix = triadMark(shape);
    }
    else if (isSeventh(shape))
    {
        suffix = seventhMark(shape, options.symbolStyle, false);
    }
    else
    {
        suffix = symbolSuffix(chord, upperCase, catalogue, options);
    }

    if (const auto bassInterval = chord.bassInterval())
    {
        suffix += "/" + bassInterval->token(options.accidentals);
    }
    return suffix;
}

RomanNumeral numeralFields(const Chord& chord, const Scale& key, const DisplayOptions& options)
{
    RomanNumeral result;
    const bool fromScale = measuresFromScale(key, options);
    result.fellBack = options.numeralReference == NumeralReference::CurrentScale && !fromScale;

    const Interval fromTonic = intervalBetween(key.tonic(), chord.root());
    result.degree = fromTonic.number();
    result.alteration = fromTonic.alteration() - (fromScale ? scaleAlteration(key, result.degree) : kNatural);
    result.upperCase = !isMinor(chord.formula());
    result.inversion = inversionOf(chord);
    result.function = functionOf(fromTonic);
    return result;
}

std::string plainNumeralText(const RomanNumeral& numeral, const Chord& chord, const Shape shape,
                             const Catalogue& catalogue, const DisplayOptions& options)
{
    const bool figured = options.inversionStyle == InversionStyle::FiguredBass && hasFigure(shape, numeral.inversion);
    return numeralText(numeral, options.accidentals) +
           (figured ? figuredSuffix(shape, numeral.inversion, options.symbolStyle)
                    : slashSuffix(chord, shape, numeral.upperCase, catalogue, options));
}

bool isPlainTonicOrSubdominantTriad(const Chord& chord, const Scale& key, const Shape shape)
{
    if (shape != Shape::MajorTriad)
    {
        return false;
    }
    const auto degree = key.degreeOf(chord.root().pitchClass());
    return degree == 1 || degree == 4;
}

struct Secondary
{
    std::string text;
    SecondaryTarget target;
};

std::optional<Secondary> secondaryNumeral(const Chord& chord, const Shape shape, const Scale& key,
                                          const Catalogue& catalogue, const DisplayOptions& options)
{
    if (!options.secondaryNumerals || !key.isHeptatonic() || chord.pitchClasses().isSubsetOf(key.pitchClasses()))
    {
        return std::nullopt;
    }
    if (isPlainTonicOrSubdominantTriad(chord, key, shape))
    {
        return std::nullopt;
    }
    const auto resolution = appliedResolution(chord, shape);
    if (!resolution)
    {
        return std::nullopt;
    }
    const auto target = tonicisableTriad(key, transpose(chord.root(), *resolution));
    if (!target)
    {
        return std::nullopt;
    }

    const auto tonicised = tonicisedKey(catalogue, target->triad.root(), target->major);
    if (!tonicised)
    {
        return std::nullopt;
    }
    const auto applied = appliedOptions(options);
    const auto appliedNumeral = numeralFields(chord, *tonicised, applied);

    const auto targetNumeral = numeralFields(target->triad, key, options);
    return Secondary{.text = plainNumeralText(appliedNumeral, chord, shape, catalogue, applied) + "/" +
                             numeralText(targetNumeral, options.accidentals),
                     .target = {.degree = targetNumeral.degree, .alteration = targetNumeral.alteration}};
}

} // namespace

std::string_view functionNameText(const FunctionName name)
{
    switch (name)
    {
    case FunctionName::Tonic:
        return "Tonic";
    case FunctionName::Supertonic:
        return "Supertonic";
    case FunctionName::Mediant:
        return "Mediant";
    case FunctionName::Subdominant:
        return "Subdominant";
    case FunctionName::Dominant:
        return "Dominant";
    case FunctionName::Submediant:
        return "Submediant";
    case FunctionName::Subtonic:
        return "Subtonic";
    case FunctionName::LeadingTone:
        return "Leading tone";
    }
    return "";
}

RomanNumeral romanNumeral(const Chord& chord, const Scale& key, const Catalogue& catalogue,
                          const DisplayOptions& options)
{
    RomanNumeral result = numeralFields(chord, key, options);
    const Shape shape = shapeOf(chord);
    if (auto secondary = secondaryNumeral(chord, shape, key, catalogue, options))
    {
        result.text = std::move(secondary->text);
        result.secondary = secondary->target;
        return result;
    }
    result.text = plainNumeralText(result, chord, shape, catalogue, options);
    return result;
}

std::expected<std::vector<Chord>, ParseError> parseRoman(const std::string_view text, const Scale& key,
                                                         const Catalogue& catalogue, const DisplayOptions& options)
{
    auto chords = readTokens<Chord>(text, " ,", [&](const std::string_view token, const std::size_t position)
                                    { return parseNumeral(token, position, key, catalogue, options); });
    if (chords && chords->empty())
    {
        return std::unexpected(ParseError{.position = 0, .token = "", .message = "no roman numerals"});
    }
    return chords;
}

} // namespace guitarcomposer::theory
