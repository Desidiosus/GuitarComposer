// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/RomanTab.h"

#include "engine/theory/ChordParser.h"
#include "engine/theory/Naming.h"
#include "engine/theory/Roman.h"
#include "plugin/PluginProcessor.h"
#include "plugin/lab/Voicing.h"

namespace guitarcomposer::plugin
{
namespace
{

std::string describeError(const theory::ParseError& error)
{
    return "can't read at position " + std::to_string(error.position) + ": " + parseErrorText(error);
}

std::string numeralFor(const std::string& symbol, const theory::Scale& key,
                       const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    const auto parsed = theory::parseChord(symbol);
    if (!parsed)
    {
        return describeError(parsed.error());
    }
    if (std::holds_alternative<theory::NoChord>(*parsed))
    {
        return "no chord";
    }
    const auto numeral = theory::romanNumeral(std::get<theory::Chord>(*parsed), key, catalogue, options);
    return numeral.text + "  (" + std::string(theory::functionNameText(numeral.function)) + ")" +
           (numeral.fellBack ? "  (relative to the major scale)" : "");
}

std::string chordsToNumerals(const juce::String& chordsText, const theory::Scale& key,
                             const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    juce::StringArray symbols;
    symbols.addTokens(chordsText, " ", "");
    symbols.removeEmptyStrings();

    std::string text;
    for (const auto& symbol : symbols)
    {
        text += "  " + symbol.toStdString() + "  ->  " +
                numeralFor(symbol.toStdString(), key, catalogue, options) + '\n';
    }
    return text;
}

} // namespace

RomanTab::RomanTab(LabContext& labContext)
    : LabTab(labContext), keyPicker_(GuitarComposerProcessor::catalogue()),
      actions_(labContext, [this] { return currentClip(); })
{
    numeralsLabel_.setText("Numerals to chords", juce::dontSendNotification);
    chordsLabel_.setText("Chords to numerals", juce::dontSendNotification);
    for (auto* editor : {&numeralsInput_, &chordsInput_})
    {
        editor->setFont(monospaceFont());
        editor->onTextChange = [this] { inputsChanged(); };
    }
    keyPicker_.onChange = [this] { inputsChanged(); };

    makeReadout(output_);

    for (auto* component :
         std::initializer_list<Component*>{&keyPicker_, &numeralsLabel_, &numeralsInput_, &chordsLabel_,
                                           &chordsInput_, &actions_, &output_})
    {
        addAndMakeVisible(component);
    }
    refresh();
}

void RomanTab::refresh()
{
    keyPicker_.select(labProperty(ids::kRomanTonic), labProperty(ids::kRomanScale).toString().toStdString());
    numeralsInput_.setText(labProperty(ids::kRomanNumerals).toString(), juce::dontSendNotification);
    chordsInput_.setText(labProperty(ids::kRomanChords).toString(), juce::dontSendNotification);
    update();
}

void RomanTab::inputsChanged()
{
    storeLab({{ids::kRomanTonic, keyPicker_.tonicPitchClass()},
              {ids::kRomanScale, juce::String(keyPicker_.scaleId())},
              {ids::kRomanNumerals, numeralsInput_.getText()},
              {ids::kRomanChords, chordsInput_.getText()}});
    update();
}

void RomanTab::update()
{
    const auto key = keyPicker_.key();
    const auto& loaded = GuitarComposerProcessor::catalogue();
    if (!key || !loaded)
    {
        cancelAnalysis();
        chordsToPlay_.clear();
        output_.setText("The catalogue failed to load.", false);
        return;
    }

    runAnalysis<Analysis>([key = *key, numerals = numeralsInput_.getText().toStdString(),
                           chords = chordsInput_.getText(), &catalogue = *loaded,
                           options = context_.processor.displayOptions(),
                           setup = context_.processor.guitarSetup()]
                          { return analyse(key, numerals, chords, catalogue, options, setup); },
                          [this](Analysis analysis)
                          {
                              chordsToPlay_ = std::move(analysis.chords);
                              output_.setText(juce::String(analysis.text), false);
                          });
}

RomanTab::Analysis RomanTab::analyse(const theory::Scale& key, const std::string& numeralsText,
                                     const juce::String& chordsText, const theory::Catalogue& catalogue,
                                     const theory::DisplayOptions& options, const GuitarSetup& setup)
{
    Analysis analysis;
    std::string text = "Key: " + theory::formatNote(key.tonic(), options.accidentals) + " " +
                       key.type().name + "\n\nNumerals to chords:\n";

    if (const auto numerals = theory::parseRoman(numeralsText, key, options); !numerals)
    {
        text += "  " + describeError(numerals.error()) + "\n";
    }
    else
    {
        std::vector<std::string> names;
        for (const auto& chord : *numerals)
        {
            names.push_back(theory::describeChord(chord, catalogue, options).text);
        }
        auto [notes, unplaced] = voiceChords(*numerals, catalogue, setup);
        analysis.chords = std::move(notes);
        text += "  " + joined(names, "  ") + "\n" + noPositionLine("  ", names, unplaced);
    }

    text += "\nChords to numerals:\n" + chordsToNumerals(chordsText, key, catalogue, options);
    analysis.text = text;
    return analysis;
}

std::optional<MidiClip> RomanTab::currentClip() const
{
    if (chordsToPlay_.empty())
    {
        return std::nullopt;
    }
    return MidiClip{.name = "numerals", .chords = chordsToPlay_, .beatsPerChord = 2.0};
}

void RomanTab::resized()
{
    auto area = getLocalBounds().reduced(10);
    keyPicker_.setBounds(area.removeFromTop(28).removeFromLeft(380));
    area.removeFromTop(8);
    numeralsLabel_.setBounds(area.removeFromTop(20));
    numeralsInput_.setBounds(area.removeFromTop(28));
    area.removeFromTop(4);
    chordsLabel_.setBounds(area.removeFromTop(20));
    chordsInput_.setBounds(area.removeFromTop(28));
    area.removeFromTop(8);
    actions_.setBounds(area.removeFromTop(32));
    area.removeFromTop(8);
    output_.setBounds(area);
}

} // namespace guitarcomposer::plugin
