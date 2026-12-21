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

enum class NumeralQuality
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

NumeralQuality numeralQualityOf(const Chord& chord)
{
    static const std::array<std::pair<NumeralQuality, std::vector<Interval>>, 10> kNumeralQualities{{
        {NumeralQuality::MajorTriad, {kPerfectUnison, kMajorThird, kPerfectFifth}},
        {NumeralQuality::MinorTriad, {kPerfectUnison, kMinorThird, kPerfectFifth}},
        {NumeralQuality::DiminishedTriad, {kPerfectUnison, kMinorThird, kDiminishedFifth}},
        {NumeralQuality::AugmentedTriad, {kPerfectUnison, kMajorThird, kAugmentedFifth}},
        {NumeralQuality::Dominant7, {kPerfectUnison, kMajorThird, kPerfectFifth, kMinorSeventh}},
        {NumeralQuality::Major7, {kPerfectUnison, kMajorThird, kPerfectFifth, kMajorSeventh}},
        {NumeralQuality::Minor7, {kPerfectUnison, kMinorThird, kPerfectFifth, kMinorSeventh}},
        {NumeralQuality::HalfDiminished7, {kPerfectUnison, kMinorThird, kDiminishedFifth, kMinorSeventh}},
        {NumeralQuality::Diminished7, {kPerfectUnison, kMinorThird, kDiminishedFifth, kDiminishedSeventh}},
        {NumeralQuality::MinorMajor7, {kPerfectUnison, kMinorThird, kPerfectFifth, kMajorSeventh}},
    }};
    for (const auto& [quality, formula] : kNumeralQualities)
    {
        if (chord.formula() == formula)
        {
            return quality;
        }
    }
    return NumeralQuality::Other;
}

bool isTriad(const NumeralQuality quality)
{
    return quality <= NumeralQuality::AugmentedTriad;
}

bool isSeventh(const NumeralQuality quality)
{
    return quality >= NumeralQuality::Dominant7 && quality <= NumeralQuality::MinorMajor7;
}

std::string triadMark(const NumeralQuality quality)
{
    if (quality == NumeralQuality::DiminishedTriad)
    {
        return std::string(kDiminishedMark);
    }
    if (quality == NumeralQuality::AugmentedTriad)
    {
        return std::string(kAugmentedMark);
    }
    return "";
}

std::string seventhMark(const NumeralQuality quality, const SymbolStyle style, const bool inverted)
{
    std::string seven = inverted ? "" : "7";
    switch (quality)
    {
    case NumeralQuality::Major7:
    case NumeralQuality::MinorMajor7:
        return std::string(majorSeventhMark(style)) + seven;
    case NumeralQuality::HalfDiminished7:
        return std::string(kHalfDiminishedMark) + seven;
    case NumeralQuality::Diminished7:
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
    return number == kThird || number == kFifth || number == kSeventh ? (number - 1) / 2 : -1;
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

bool endsWithFigure(std::string_view text)
{
    return takeFigure(text).has_value();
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

Note numeralRoot(const Scale& key, const std::int32_t degree, const std::int32_t alteration)
{
    const std::int32_t scaleOffset = key.isHeptatonic() ? scaleAlteration(key, degree) : 0;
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

std::optional<Interval> appliedResolution(const Chord& chord, const NumeralQuality quality)
{
    if (quality == NumeralQuality::DiminishedTriad || quality == NumeralQuality::Diminished7 ||
        quality == NumeralQuality::HalfDiminished7)
    {
        return kMinorSecond;
    }
    if (quality == NumeralQuality::MajorTriad || (chord.hasInterval(kMajorThird) && chord.hasInterval(kMinorSeventh)))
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
    auto triad = diatonicChord(key, *degree, DiatonicChordType::Triads);
    if (!triad || triad->root() != root)
    {
        return std::nullopt;
    }
    const NumeralQuality quality = numeralQualityOf(*triad);
    if (quality != NumeralQuality::MajorTriad && quality != NumeralQuality::MinorTriad)
    {
        return std::nullopt;
    }
    return TonicisableTriad{.triad = *std::move(triad), .major = quality == NumeralQuality::MajorTriad};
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

std::expected<Chord, ParseError> parsePlainNumeral(const std::string_view token, const Scale& key)
{
    const auto [alteration, length] = detail::parseAccidentals(token);
    std::size_t position = length;
    const auto numeral = parseDegree(token.substr(position));
    if (!numeral)
    {
        return parseFailure(position, token, "expected a roman numeral I-VII");
    }
    position += numeral->length;

    auto remaining = token.substr(position);
    std::optional<Interval> slashDegree;
    if (const auto slash = remaining.find('/'); slash != std::string_view::npos)
    {
        const auto parsed = parseInterval(remaining.substr(slash + 1));
        if (!parsed)
        {
            return parseFailure(position + slash + 1, token, "invalid bass degree");
        }
        slashDegree = *parsed;
        remaining = remaining.substr(0, slash);
    }

    const auto figure = takeFigure(remaining);
    if (figure && slashDegree)
    {
        return parseFailure(position, token, "an inversion figure and a bass degree both set the bass");
    }

    const Note root = numeralRoot(key, numeral->degree, alteration);
    const auto chord = detail::parseQuality(root, qualitySymbol(remaining, numeral->upperCase, figure));
    if (!chord)
    {
        return parseFailure(position, token, "unknown chord quality \"" + std::string(remaining) + "\"");
    }

    if (figure)
    {
        const auto inverted = withInversion(*chord, figure->inversion);
        if (!inverted)
        {
            return parseFailure(position, token, "the chord has no tone for this inversion");
        }
        return *inverted;
    }
    if (slashDegree)
    {
        return withBassDegree(*chord, *slashDegree);
    }
    return *chord;
}

std::expected<Chord, ParseError> parseNumeral(const std::string_view token, const Scale& key,
                                              const Catalogue& catalogue)
{
    const auto secondary = splitSecondary(token);
    if (!secondary)
    {
        return parsePlainNumeral(token, key);
    }
    const auto& target = secondary->target;
    if (!target)
    {
        return parseFailure(secondary->slash + 1, token, "a secondary target is a plain numeral such as V or ii");
    }
    const auto applied = token.substr(0, secondary->slash);
    if (const auto inner = splitSecondary(applied))
    {
        return parseFailure(inner->slash + 1, token, "a secondary numeral has one slash level");
    }

    const Note targetRoot = numeralRoot(key, target->degree, target->alteration);
    const auto tonicised = tonicisedKey(catalogue, targetRoot, target->upperCase);
    if (!tonicised)
    {
        return parseFailure(secondary->slash + 1, token, "the catalogue has no scale to tonicise");
    }
    auto chord = parsePlainNumeral(applied, *tonicised);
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
    if (fromTonic.number() == kSeventh && fromTonic.pitchClassOffset() != kMajorSeventh.pitchClassOffset())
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

bool hasFigure(const NumeralQuality quality, const std::int32_t inversion)
{
    return (isTriad(quality) && inversion >= 0 && inversion <= 2) || (isSeventh(quality) && inversion >= 0);
}

std::string qualityMark(const NumeralQuality quality, const SymbolStyle style, const bool inverted)
{
    return isTriad(quality) ? triadMark(quality) : seventhMark(quality, style, inverted);
}

std::string figuredSuffix(const NumeralQuality quality, const std::int32_t inversion, const SymbolStyle style)
{
    return qualityMark(quality, style, inversion != 0) + std::string(figureText(inversion, isSeventh(quality)));
}

std::string slashSuffix(const Chord& chord, const NumeralQuality quality, const bool upperCase,
                        const Catalogue& catalogue, const DisplayOptions& options)
{
    auto suffix = quality == NumeralQuality::Other ? symbolSuffix(chord, upperCase, catalogue, options)
                                                   : qualityMark(quality, options.symbolStyle, false);

    if (const auto bassInterval = chord.bassInterval())
    {
        suffix += "/" + bassInterval->token(options.accidentals);
    }
    return suffix;
}

RomanNumeral numeralFields(const Chord& chord, const Scale& key)
{
    RomanNumeral result;
    const bool fromScale = key.isHeptatonic();
    result.countedFromTonic = !fromScale;

    const Interval fromTonic = intervalBetween(key.tonic(), chord.root());
    result.degree = fromTonic.number();
    result.alteration = fromTonic.alteration() - (fromScale ? scaleAlteration(key, result.degree) : kNatural);
    result.upperCase = !isMinor(chord.formula());
    result.inversion = inversionOf(chord);
    result.function = functionOf(fromTonic);
    return result;
}

NumeralText plainNumeralParts(const RomanNumeral& numeral, const Chord& chord, const NumeralQuality quality,
                              const Catalogue& catalogue, const DisplayOptions& options)
{
    const bool figured = options.inversionStyle == InversionStyle::FiguredBass && hasFigure(quality, numeral.inversion);
    return {.base = numeralText(numeral, options.accidentals),
            .suffix = figured ? figuredSuffix(quality, numeral.inversion, options.symbolStyle)
                              : slashSuffix(chord, quality, numeral.upperCase, catalogue, options)};
}

bool isPlainTonicOrSubdominantTriad(const Chord& chord, const Scale& key, const NumeralQuality quality)
{
    if (quality != NumeralQuality::MajorTriad)
    {
        return false;
    }
    const auto degree = key.degreeOf(chord.root().pitchClass());
    return degree == 1 || degree == 4;
}

struct Secondary
{
    NumeralText parts;
    SecondaryTarget targetDegree;
};

std::optional<Secondary> secondaryNumeral(const Chord& chord, const NumeralQuality quality, const Scale& key,
                                          const Catalogue& catalogue, const DisplayOptions& options)
{
    if (!options.secondaryNumerals || !key.isHeptatonic() || chord.pitchClasses().isSubsetOf(key.pitchClasses()))
    {
        return std::nullopt;
    }
    if (isPlainTonicOrSubdominantTriad(chord, key, quality))
    {
        return std::nullopt;
    }
    const auto resolution = appliedResolution(chord, quality);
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
    const auto appliedNumeral = numeralFields(chord, *tonicised);

    const auto targetNumeral = numeralFields(target->triad, key);
    auto parts = plainNumeralParts(appliedNumeral, chord, quality, catalogue, options);
    parts.target = "/" + numeralText(targetNumeral, options.accidentals);
    return Secondary{.parts = std::move(parts),
                     .targetDegree = {.degree = targetNumeral.degree, .alteration = targetNumeral.alteration}};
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
    RomanNumeral result = numeralFields(chord, key);
    const NumeralQuality quality = numeralQualityOf(chord);
    if (auto secondary = secondaryNumeral(chord, quality, key, catalogue, options))
    {
        result.parts = std::move(secondary->parts);
        result.secondary = secondary->targetDegree;
        return result;
    }
    result.parts = plainNumeralParts(result, chord, quality, catalogue, options);
    return result;
}

std::expected<std::vector<Chord>, ParseError> parseRoman(const std::string_view text, const Scale& key,
                                                         const Catalogue& catalogue)
{
    auto chords = parseTokens<Chord>(text, " ,",
                                     [&](const std::string_view token) { return parseNumeral(token, key, catalogue); });
    if (chords && chords->empty())
    {
        return parseFailure(0, "", "no roman numerals");
    }
    return chords;
}

} // namespace guitarcomposer::theory
