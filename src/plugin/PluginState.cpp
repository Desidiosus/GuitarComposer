// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginState.h"

#include "engine/theory/Constants.h"
#include "engine/theory/Diatonic.h"

#include <algorithm>
#include <array>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr int kDefaultScaleDegree = 5;
constexpr const char* kDefaultScaleId = "major";
constexpr int kStackCount = static_cast<int>(theory::Stack::Sus4) + 1;

template <typename Enum, std::size_t Size> using Names = std::array<std::pair<Enum, const char*>, Size>;

constexpr Names<theory::SymbolStyle, 4> kSymbolStyles{{{theory::SymbolStyle::Pop, "pop"},
                                                       {theory::SymbolStyle::Jazz, "jazz"},
                                                       {theory::SymbolStyle::Long, "long"},
                                                       {theory::SymbolStyle::Harte, "harte"}}};
constexpr Names<theory::Accidentals, 2> kAccidentalStyles{
    {{theory::Accidentals::Ascii, "ascii"}, {theory::Accidentals::Unicode, "unicode"}}};
constexpr Names<theory::SpellingPolicy, 3> kSpellingPolicies{{{theory::SpellingPolicy::ScaleAware, "scale"},
                                                              {theory::SpellingPolicy::Sharps, "sharps"},
                                                              {theory::SpellingPolicy::Flats, "flats"}}};
constexpr Names<theory::OctaveConvention, 2> kOctaveConventions{
    {{theory::OctaveConvention::MiddleC4, "c4"}, {theory::OctaveConvention::MiddleC3, "c3"}}};
constexpr Names<theory::NumeralReference, 2> kNumeralReferences{
    {{theory::NumeralReference::MajorOfTonic, "major"}, {theory::NumeralReference::CurrentScale, "scale"}}};
constexpr Names<theory::InversionStyle, 2> kInversionStyles{
    {{theory::InversionStyle::FiguredBass, "figured"}, {theory::InversionStyle::SlashDegree, "slash"}}};

template <typename Enum, std::size_t Size>
Enum readChoice(const juce::ValueTree& tree, const juce::Identifier& id, const Names<Enum, Size>& names,
                Enum fallback)
{
    const auto text = tree.getProperty(id).toString();
    for (const auto& [value, name] : names)
    {
        if (text == name)
        {
            return value;
        }
    }
    return fallback;
}

template <typename Enum, std::size_t Size>
void writeChoice(juce::ValueTree& tree, const juce::Identifier& id, const Names<Enum, Size>& names,
                 Enum value)
{
    for (const auto& [candidate, name] : names)
    {
        if (candidate == value)
        {
            tree.setProperty(id, juce::String(name), nullptr);
        }
    }
}

std::optional<int> integerFrom(const juce::var& value)
{
    const auto text = value.toString();
    // getIntValue wraps numbers that do not fit in an int.
    if (const auto digits = text.startsWithChar('-') ? text.substring(1) : text;
        digits.isEmpty() || digits.length() > 9 || !digits.containsOnly("0123456789"))
    {
        return std::nullopt;
    }
    return text.getIntValue();
}

bool isIntegerIn(const juce::var& value, const int min, const int max)
{
    const auto number = integerFrom(value);
    return number && *number >= min && *number <= max;
}

bool isMidiNoteList(const juce::var& value)
{
    juce::StringArray tokens;
    tokens.addTokens(value.toString(), " ", "");
    tokens.removeEmptyStrings();
    return std::ranges::all_of(
        tokens, [](const juce::String& token)
        { return isIntegerIn(token, theory::kLowestMidiNote, theory::kHighestMidiNote); });
}

bool isStackChoice(const juce::var& value)
{
    const auto stack = integerFrom(value);
    return stack && ((*stack >= 1 && *stack <= kStackCount) || *stack == kScaleNotesStack);
}

const theory::ScaleType* scaleNamed(const theory::Catalogue* catalogue, const juce::var& id)
{
    if (catalogue == nullptr)
    {
        return nullptr;
    }
    const auto found =
        std::ranges::find(catalogue->scales(), id.toString().toStdString(), &theory::ScaleType::id);
    return found == catalogue->scales().end() ? nullptr : &*found;
}

void addMissingProperties(juce::ValueTree& tree, const juce::ValueTree& defaults)
{
    for (int index = 0; index < defaults.getNumProperties(); ++index)
    {
        if (const auto id = defaults.getPropertyName(index); !tree.hasProperty(id))
        {
            tree.setProperty(id, defaults.getProperty(id), nullptr);
        }
    }
}

int scaleDegreeFor(const juce::ValueTree& lab, const theory::Catalogue* catalogue)
{
    const auto* scale = scaleNamed(catalogue, lab.getProperty(ids::kScaleId));
    const int degree = integerFrom(lab.getProperty(ids::kScaleDegree)).value_or(0);
    return scale != nullptr ? scaleDegreeWithin(scale->formula.size(), degree) : kDefaultScaleDegree;
}

void validateLab(juce::ValueTree& lab, const theory::Catalogue* catalogue)
{
    const auto defaults = makeDefaultState().getChildWithName(ids::kLab);
    addMissingProperties(lab, defaults);

    const auto keepIf = [&](const juce::Identifier& id, const bool valid)
    {
        if (!valid)
        {
            lab.setProperty(id, defaults.getProperty(id), nullptr);
        }
    };
    keepIf(ids::kNameNotesSelection, isMidiNoteList(lab.getProperty(ids::kNameNotesSelection)));
    for (const auto& id : {ids::kScaleTonic, ids::kRomanTonic})
    {
        keepIf(id, isIntegerIn(lab.getProperty(id), 0, theory::kSemitonesPerOctave - 1));
    }
    for (const auto& id : {ids::kScaleId, ids::kRomanScale})
    {
        keepIf(id, scaleNamed(catalogue, lab.getProperty(id)) != nullptr);
    }
    keepIf(ids::kScaleStack, isStackChoice(lab.getProperty(ids::kScaleStack)));

    lab.setProperty(ids::kScaleDegree, scaleDegreeFor(lab, catalogue), nullptr);
}

} // namespace

juce::ValueTree makeDefaultState()
{
    juce::ValueTree state(ids::kState);
    state.setProperty(ids::kFormatVersion, kCurrentStateVersion, nullptr);
    state.setProperty(ids::kPreviewSound, true, nullptr);
    state.appendChild(juce::ValueTree(ids::kPreferences), nullptr);

    juce::ValueTree lab(ids::kLab);
    lab.setProperty(ids::kNotesInput, "C3 E3 G3", nullptr);
    lab.setProperty(ids::kChordInput, "Cmaj7", nullptr);
    lab.setProperty(ids::kNameNotesSelection, "", nullptr);
    lab.setProperty(ids::kScaleTonic, 0, nullptr);
    lab.setProperty(ids::kScaleId, kDefaultScaleId, nullptr);
    lab.setProperty(ids::kScaleStack, static_cast<int>(theory::Stack::Sevenths) + 1, nullptr);
    lab.setProperty(ids::kScaleDegree, kDefaultScaleDegree, nullptr);
    lab.setProperty(ids::kRomanTonic, 0, nullptr);
    lab.setProperty(ids::kRomanScale, kDefaultScaleId, nullptr);
    lab.setProperty(ids::kRomanNumerals, "I vi IV V7", nullptr);
    lab.setProperty(ids::kRomanChords, "C Am F G7 Bb Fm/Ab", nullptr);
    state.appendChild(lab, nullptr);
    return state;
}

std::optional<juce::ValueTree> restoreState(const juce::XmlElement& xml, const theory::Catalogue* catalogue)
{
    if (!xml.hasTagName(ids::kState.toString()))
    {
        return std::nullopt;
    }

    if (const int version = xml.getIntAttribute(ids::kFormatVersion.toString(), 0);
        version < 1 || version > kCurrentStateVersion)
    {
        return std::nullopt;
    }

    auto state = juce::ValueTree::fromXml(xml);
    if (!state.getChildWithName(ids::kPreferences).isValid())
    {
        state.appendChild(juce::ValueTree(ids::kPreferences), nullptr);
    }

    auto lab = state.getOrCreateChildWithName(ids::kLab, nullptr);
    validateLab(lab, catalogue);
    return state;
}

int scaleDegreeWithin(const std::size_t scaleSize, const int degree)
{
    const int degrees = static_cast<int>(scaleSize);
    return degree >= 1 && degree <= degrees ? degree : std::min(kDefaultScaleDegree, degrees);
}

theory::DisplayOptions displayOptionsFrom(const juce::ValueTree& preferences)
{
    theory::DisplayOptions options;
    options.symbolStyle = readChoice(preferences, ids::kSymbolStyle, kSymbolStyles, options.symbolStyle);
    options.accidentals = readChoice(preferences, ids::kAccidentals, kAccidentalStyles, options.accidentals);
    options.showSlashBass =
        static_cast<bool>(preferences.getProperty(ids::kShowSlashBass, options.showSlashBass));
    options.spelling = readChoice(preferences, ids::kSpelling, kSpellingPolicies, options.spelling);
    options.octaves = readChoice(preferences, ids::kOctaves, kOctaveConventions, options.octaves);
    options.numeralReference =
        readChoice(preferences, ids::kNumeralReference, kNumeralReferences, options.numeralReference);
    options.inversionStyle =
        readChoice(preferences, ids::kInversionStyle, kInversionStyles, options.inversionStyle);
    return options;
}

void storeDisplayOptions(juce::ValueTree preferences, const theory::DisplayOptions& options)
{
    writeChoice(preferences, ids::kSymbolStyle, kSymbolStyles, options.symbolStyle);
    writeChoice(preferences, ids::kAccidentals, kAccidentalStyles, options.accidentals);
    preferences.setProperty(ids::kShowSlashBass, options.showSlashBass, nullptr);
    writeChoice(preferences, ids::kSpelling, kSpellingPolicies, options.spelling);
    writeChoice(preferences, ids::kOctaves, kOctaveConventions, options.octaves);
    writeChoice(preferences, ids::kNumeralReference, kNumeralReferences, options.numeralReference);
    writeChoice(preferences, ids::kInversionStyle, kInversionStyles, options.inversionStyle);
}

} // namespace guitarcomposer::plugin
