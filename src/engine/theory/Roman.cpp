// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/Roman.h"

#include "engine/theory/ChordParserDetail.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Diatonic.h"
#include "engine/theory/Interval.h"
#include "engine/theory/Naming.h"
#include "engine/theory/Tokens.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace guitarcomposer::theory
{
namespace
{

constexpr std::string_view kDiminishedMark = "°";
constexpr std::string_view kHalfDiminishedMark = "ø";
constexpr std::string_view kAugmentedMark = "+";
constexpr std::array<std::string_view, 5> kNumeralMarks{kDiminishedMark, "o", kHalfDiminishedMark, "Ø",
                                                        kAugmentedMark};

constexpr std::array<std::string_view, kLettersPerOctave> kUpperNumerals{"I", "II", "III", "IV",
                                                                         "V", "VI", "VII"};
constexpr std::array<std::string_view, kLettersPerOctave> kLowerNumerals{"i", "ii", "iii", "iv",
                                                                         "v", "vi", "vii"};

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
    using I = Interval;
    static const std::array<std::pair<Shape, std::vector<Interval>>, 10> kShapes{{
        {Shape::MajorTriad, {I(1), I(3), I(5)}},
        {Shape::MinorTriad, {I(1), I(3, -1), I(5)}},
        {Shape::DiminishedTriad, {I(1), I(3, -1), I(5, -1)}},
        {Shape::AugmentedTriad, {I(1), I(3), I(5, 1)}},
        {Shape::Dominant7, {I(1), I(3), I(5), I(7, -1)}},
        {Shape::Major7, {I(1), I(3), I(5), I(7)}},
        {Shape::Minor7, {I(1), I(3, -1), I(5), I(7, -1)}},
        {Shape::HalfDiminished7, {I(1), I(3, -1), I(5, -1), I(7, -1)}},
        {Shape::Diminished7, {I(1), I(3, -1), I(5, -1), I(7, -2)}},
        {Shape::MinorMajor7, {I(1), I(3, -1), I(5), I(7)}},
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
        return (style == SymbolStyle::Jazz ? "Δ" : "maj") + seven;
    case Shape::HalfDiminished7:
        return std::string(kHalfDiminishedMark) + seven;
    case Shape::Diminished7:
        return std::string(kDiminishedMark) + seven;
    default:
        return seven;
    }
}

std::optional<Interval> toneWithNumber(const std::vector<Interval>& formula, const int simpleNumber)
{
    const auto found = std::ranges::find(formula, simpleNumber, &Interval::simpleNumber);
    return found == formula.end() ? std::nullopt : std::optional(*found);
}

int scaleAlteration(const Scale& key, const int degree)
{
    const auto tone = toneWithNumber(key.type().formula, degree);
    return tone ? tone->alteration() : kNatural;
}

int chordToneNumber(const int inversion)
{
    return 2 * inversion + 1;
}

int inversionOf(const Chord& chord)
{
    if (!chord.bass())
    {
        return 0;
    }
    const int offset = intervalBetween(chord.root(), *chord.bass()).pitchClassOffset();
    const auto found = std::ranges::find(chord.formula(), offset, &Interval::pitchClassOffset);
    if (found == chord.formula().end())
    {
        return -1;
    }
    const int number = found->simpleNumber();
    return number == 3 || number == 5 || number == 7 ? (number - 1) / 2 : -1;
}

std::string intervalSuffix(const Interval interval, const Accidentals accidentals)
{
    switch (interval.number())
    {
    case 3:
        return interval.alteration() < 0 ? "mno5" : "no5";
    case 5:
        return interval.alteration() == kNatural ? "5" : interval.token(accidentals) + "no3";
    case 7:
        if (interval.alteration() == kNatural)
        {
            return "maj7no3no5";
        }
        return interval.alteration() <= kDoubleFlat ? "dim7no3no5" : "7no3no5";
    default:
        return "add" + interval.token(accidentals) + "no3no5";
    }
}

struct Figure
{
    std::string_view text;
    int inversion;
    bool seventh;
};

constexpr std::array<Figure, 5> kFigures{{
    {.text = "65", .inversion = 1, .seventh = true},
    {.text = "43", .inversion = 2, .seventh = true},
    {.text = "42", .inversion = 3, .seventh = true},
    {.text = "64", .inversion = 2, .seventh = false},
    {.text = "6", .inversion = 1, .seventh = false},
}};

const ChordQuality* qualityWithFormula(const Chord& chord, const Catalogue& catalogue)
{
    for (const auto* quality : catalogue.qualitiesWithMask(chord.rootRelativeMask()))
    {
        if (quality->formula == chord.formula())
        {
            return quality;
        }
    }
    return nullptr;
}

bool lacksToneNumber(const Chord& chord, const int number)
{
    return !std::ranges::contains(chord.formula(), number, &Interval::number);
}

std::optional<std::vector<Interval>> omittedTones(const ChordQuality& quality, const Chord& chord)
{
    if (!std::ranges::includes(quality.formula, chord.formula()))
    {
        return std::nullopt;
    }
    std::vector<Interval> missing;
    std::ranges::set_difference(quality.formula, chord.formula(), std::back_inserter(missing));
    const auto omissible = [&](const Interval interval)
    {
        return (interval.number() == 3 || interval.number() == 5) &&
               lacksToneNumber(chord, interval.number());
    };
    if (missing.empty() || !std::ranges::all_of(missing, omissible))
    {
        return std::nullopt;
    }
    return missing;
}

std::string omissionText(const std::vector<Interval>& omitted)
{
    std::string text;
    for (const int number : {3, 5})
    {
        if (std::ranges::contains(omitted, number, &Interval::number))
        {
            text += "no" + std::to_string(number);
        }
    }
    return text;
}

std::optional<std::string> omissionSuffix(const Chord& chord, const Catalogue& catalogue,
                                          const DisplayOptions& options)
{
    const ChordQuality* best = nullptr;
    std::vector<Interval> bestOmitted;
    for (const auto& quality : catalogue.qualities())
    {
        auto omitted = omittedTones(quality, chord);
        if (!omitted)
        {
            continue;
        }
        if (best != nullptr && std::tuple{bestOmitted.size(), best->complexity, !best->preferred} <=
                                   std::tuple{omitted->size(), quality.complexity, !quality.preferred})
        {
            continue;
        }
        best = &quality;
        bestOmitted = *std::move(omitted);
    }
    if (best == nullptr)
    {
        return std::nullopt;
    }
    return renderSymbol(*best, options) + omissionText(bestOmitted);
}

class FormulaSuffixWriter
{
  public:
    FormulaSuffixWriter(const Chord& chord, const DisplayOptions& options)
        : rest_(chord.formula().begin() + 1, chord.formula().end()), options_(options)
    {
    }

    std::string write()
    {
        if (take(kDiminishedSeventh))
        {
            writeDiminishedSeventh();
        }
        else
        {
            writeSeventh();
            writeThird();
            writeFifth();
        }
        writeAdditions();
        return suffix_ + omissions_;
    }

  private:
    bool take(const Interval interval) { return std::erase(rest_, interval) > 0; }

    void writeDiminishedSeventh()
    {
        suffix_ += "dim7";
        if (!take(kMinorThird))
        {
            omissions_ += "no3";
        }
        if (!take(kDiminishedFifth))
        {
            omissions_ += "no5";
        }
        if (take(kAugmentedFifth))
        {
            suffix_ += kAugmentedFifth.token(options_.accidentals);
        }
    }

    void writeSeventh()
    {
        if (take(kMinorSeventh))
        {
            suffix_ += '7';
        }
        else if (take(kMajorSeventh))
        {
            suffix_ += options_.symbolStyle == SymbolStyle::Jazz ? "Δ7" : "maj7";
        }
    }

    void writeThird()
    {
        if (take(kMajorThird) || take(kMinorThird))
        {
            return;
        }
        if (take(kPerfectFourth))
        {
            suffix_ += "sus4";
        }
        else if (take(kMajorSecond))
        {
            suffix_ += "sus2";
        }
        else
        {
            omissions_ += "no3";
        }
    }

    void writeFifth()
    {
        if (take(kPerfectFifth))
        {
            return;
        }
        bool altered = false;
        for (const Interval fifth : {kDiminishedFifth, kAugmentedFifth})
        {
            if (take(fifth))
            {
                suffix_ += fifth.token(options_.accidentals);
                altered = true;
            }
        }
        if (!altered)
        {
            omissions_ += "no5";
        }
    }

    void writeAdditions()
    {
        for (const auto& interval : rest_)
        {
            suffix_ += "add" + interval.token(options_.accidentals);
        }
    }

    std::vector<Interval> rest_;
    const DisplayOptions& options_;
    std::string suffix_;
    std::string omissions_;
};

bool isMinor(const std::vector<Interval>& formula)
{
    return std::ranges::contains(formula, kMinorThird) && !std::ranges::contains(formula, kMajorThird);
}

std::string chordSuffix(const Chord& chord, const Catalogue& catalogue, const DisplayOptions& options)
{
    if (const auto* quality = qualityWithFormula(chord, catalogue))
    {
        return renderSymbol(*quality, options);
    }
    if (chord.rootRelativeMask().size() == 2)
    {
        return intervalSuffix(chord.formula().back(), options.accidentals);
    }
    if (auto suffix = omissionSuffix(chord, catalogue, options))
    {
        return *std::move(suffix);
    }
    if (const auto* sameNotes = catalogue.bestQualityWithMask(chord.rootRelativeMask());
        sameNotes != nullptr && isMinor(sameNotes->formula) == isMinor(chord.formula()))
    {
        return renderSymbol(*sameNotes, options);
    }
    return FormulaSuffixWriter(chord, options).write();
}

DisplayOptions symbolOptionsFor(const DisplayOptions& options)
{
    DisplayOptions symbolOptions = options;
    symbolOptions.symbolStyle =
        options.symbolStyle == SymbolStyle::Jazz ? SymbolStyle::Jazz : SymbolStyle::Pop;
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

std::string_view figureText(const int inversion, const bool seventh)
{
    const auto found =
        std::ranges::find_if(kFigures, [&](const Figure& figure)
                             { return figure.inversion == inversion && figure.seventh == seventh; });
    return found == kFigures.end() ? "" : found->text;
}

bool measuresFromScale(const Scale& key, const DisplayOptions& options)
{
    return options.numeralReference == NumeralReference::CurrentScale && key.isHeptatonic();
}

struct NumeralDegree
{
    int degree;
    bool upperCase;
    std::size_t length;
};

std::optional<NumeralDegree> parseDegree(const std::string_view text)
{
    for (int index = kLettersPerOctave - 1; index >= 0; --index)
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

std::string qualitySymbol(const std::string_view text, const bool upperCase,
                          const std::optional<Figure>& figure)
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

Note numeralRoot(const Scale& key, const int degree, const int alteration, const DisplayOptions& options)
{
    const int scaleOffset = measuresFromScale(key, options) ? scaleAlteration(key, degree) : 0;
    return transpose(key.tonic(), Interval(degree, alteration + scaleOffset));
}

std::optional<Chord> withInversion(const Chord& chord, const int inversion)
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

const ScaleType* tonicisedScale(const Catalogue& catalogue, const bool major)
{
    return catalogue.scale(major ? "major" : "harmonic-minor");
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
    int degree;
    int alteration;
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
                          .target = SecondaryTargetNumeral{.degree = numeral->degree,
                                                           .alteration = alteration,
                                                           .upperCase = numeral->upperCase}};
}

std::unexpected<ParseError> parseFailure(const std::string_view token, const std::size_t offset,
                                         const std::size_t at, std::string message)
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

std::expected<Chord, ParseError> parseNumeral(const std::string_view token, const std::size_t offset,
                                              const Scale& key, const Catalogue& catalogue,
                                              const DisplayOptions& options)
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

    const ScaleType* type = tonicisedScale(catalogue, target->upperCase);
    if (!type)
    {
        return parseFailure(token, offset, secondary->slash + 1, "the catalogue has no scale to tonicise");
    }

    const Note targetRoot = numeralRoot(key, target->degree, target->alteration, options);
    const Scale tonicised(targetRoot, *type);
    auto chord = parsePlainNumeral(applied, offset, tonicised, appliedOptions(options));
    if (!chord)
    {
        chord.error().token = std::string(token);
    }
    return chord;
}

FunctionName functionOf(const Interval fromTonic)
{
    constexpr std::array kFunctions{
        FunctionName::Tonic,    FunctionName::Supertonic, FunctionName::Mediant,    FunctionName::Subdominant,
        FunctionName::Dominant, FunctionName::Submediant, FunctionName::LeadingTone};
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

bool hasFigure(const Shape shape, const int inversion)
{
    return (isTriad(shape) && inversion >= 0 && inversion <= 2) || (isSeventh(shape) && inversion >= 0);
}

std::string figuredSuffix(const Shape shape, const int inversion, const SymbolStyle style)
{
    const auto mark = isTriad(shape) ? triadMark(shape) : seventhMark(shape, style, inversion != 0);
    return mark + std::string(figureText(inversion, isSeventh(shape)));
}

std::string slashSuffix(const Chord& chord, const Shape shape, const bool upperCase,
                        const Catalogue& catalogue, const DisplayOptions& options)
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

    if (chord.bass())
    {
        suffix += "/" + intervalBetween(chord.root(), *chord.bass()).token(options.accidentals);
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
    const bool figured =
        options.inversionStyle == InversionStyle::FiguredBass && hasFigure(shape, numeral.inversion);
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
    if (!options.secondaryNumerals || !key.isHeptatonic() ||
        chord.pitchClasses().isSubsetOf(key.pitchClasses()))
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

    const ScaleType* type = tonicisedScale(catalogue, target->major);
    if (!type)
    {
        return std::nullopt;
    }
    const Scale tonicised(target->triad.root(), *type);
    const auto applied = appliedOptions(options);
    const auto appliedNumeral = numeralFields(chord, tonicised, applied);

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
                                                         const Catalogue& catalogue,
                                                         const DisplayOptions& options)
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
