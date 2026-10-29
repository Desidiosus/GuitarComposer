// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginState.h"

#include "plugin/InstrumentState.h"
#include "plugin/StateValues.h"

namespace guitarcomposer::plugin
{

namespace
{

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

const juce::Identifier kRetiredLab{"Lab"};

} // namespace

juce::ValueTree makeDefaultState()
{
    juce::ValueTree state(ids::kState);
    state.setProperty(ids::kFormatVersion, kCurrentStateVersion, nullptr);
    state.setProperty(ids::kPreviewSound, true, nullptr);
    state.appendChild(juce::ValueTree(ids::kPreferences), nullptr);
    state.appendChild(makeDefaultInstrument(), nullptr);
    state.appendChild(juce::ValueTree(ids::kKnownShapes), nullptr);
    return state;
}

std::optional<juce::ValueTree> restoreState(const juce::XmlElement& xml,
                                            const guitar::TuningCatalogue& tunings)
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

    state.removeChild(state.getChildWithName(kRetiredLab), nullptr);
    auto instrument = state.getOrCreateChildWithName(ids::kInstrument, nullptr);
    validateInstrument(instrument, tunings);
    auto knownShapes = state.getOrCreateChildWithName(ids::kKnownShapes, nullptr);
    validateKnownShapes(knownShapes);
    state.setProperty(ids::kFormatVersion, kCurrentStateVersion, nullptr);
    return state;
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
    options.secondaryNumerals =
        static_cast<bool>(preferences.getProperty(ids::kSecondaryNumerals, options.secondaryNumerals));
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
    preferences.setProperty(ids::kSecondaryNumerals, options.secondaryNumerals, nullptr);
}

} // namespace guitarcomposer::plugin
