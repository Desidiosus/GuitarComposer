// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/ChordTab.h"

#include "engine/theory/ChordParser.h"
#include "engine/theory/Naming.h"
#include "plugin/PluginProcessor.h"
#include "plugin/lab/Voicing.h"

#include <array>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::array<std::pair<theory::SymbolStyle, const char*>, 4> kStyles{{
    {theory::SymbolStyle::Pop, "Pop:      "},
    {theory::SymbolStyle::Jazz, "Jazz:     "},
    {theory::SymbolStyle::Long, "Long:     "},
    {theory::SymbolStyle::Harte, "Harte:    "},
}};

std::string chordFacts(const theory::Chord& chord, const VoicedChord& voiced,
                       const theory::DisplayOptions& options)
{
    const auto formatted = [&](const theory::Note& note)
    { return theory::formatNote(note, options.accidentals); };
    const auto token = [](const theory::Interval& interval) { return interval.token(); };
    const auto number = [](const int note) { return std::to_string(note); };
    const auto notes = joined(chord.notes() | std::views::transform(formatted), " ");
    const auto formula = joined(chord.formula() | std::views::transform(token), " ");
    const auto midi = joined(voiced.notes | std::views::transform(number), " ");

    std::string lines = "Notes:    " + notes + "\nFormula:  " + formula;
    if (const auto bass = chord.bass())
    {
        lines += "\nBass:     " + theory::formatNote(*bass, options.accidentals);
    }
    lines += "\nShape:    " + (voiced.shape ? guitar::formatShape(*voiced.shape) : std::string(kNoPosition));
    return lines + "\nMIDI:     " + midi + "\n\n";
}

std::string nameInEveryStyle(const theory::ChordName& name, const theory::DisplayOptions& options)
{
    std::string lines;
    for (const auto& [style, label] : kStyles)
    {
        auto styled = options;
        styled.symbolStyle = style;
        lines += std::string(label) + theory::renderName(name, styled) + "\n";
    }
    return lines;
}

std::string qualityLine(const theory::ChordName& name)
{
    if (name.quality == nullptr)
    {
        return "\nQuality:  not in the dictionary";
    }
    return "\nQuality:  " + name.quality->id + " (complexity " + std::to_string(name.quality->complexity) +
           ")";
}

} // namespace

ChordTab::ChordTab(LabContext& labContext)
    : LabTab(labContext), actions_(labContext, [this] { return currentClip(); })
{
    hint_.setText(juce::String::fromUTF8(
                      "Type a chord in any style, like Cmaj7, C-7, CΔ9, F#7(b9,#11), Bb/D or C:min7/b3"),
                  juce::dontSendNotification);
    input_.setFont(monospaceFont());
    input_.onTextChange = [this] { requestAnalysis(); };
    caret_.setFont(monospaceFont());
    caret_.setColour(juce::Label::textColourId, juce::Colours::orangered);
    caret_.setBorderSize(juce::BorderSize(0, 5, 0, 0));
    makeReadout(details_);

    for (auto* component : std::initializer_list<Component*>{&hint_, &input_, &caret_, &actions_, &details_})
    {
        addAndMakeVisible(component);
    }
    refresh();
}

void ChordTab::refresh()
{
    input_.setText(labProperty(ids::kChordInput).toString(), juce::dontSendNotification);
    requestAnalysis();
}

void ChordTab::requestAnalysis()
{
    const auto text = input_.getText();
    storeLab({{ids::kChordInput, text}});

    const auto& loaded = GuitarComposerProcessor::catalogue();
    if (!loaded)
    {
        details_.setText(kChordCatalogueLoadFailed, false);
        return;
    }

    runAnalysis<Analysis>(
        [text = text.toStdString(), &catalogue = *loaded, options = context_.processor.displayOptions(),
         setup = context_.processor.guitarSetup()] { return analyse(text, catalogue, options, setup); },
        [this](const Analysis& analysis) { show(analysis); });
}

ChordTab::Analysis ChordTab::analyse(const std::string& text, const theory::Catalogue& catalogue,
                                     theory::DisplayOptions options, const GuitarSetup& setup)
{
    Analysis analysis;
    const auto parsed = theory::parseChord(text);
    if (!parsed)
    {
        const auto& error = parsed.error();
        analysis.error = parseErrorText(error);
        analysis.errorColumn = juce::String::fromUTF8(text.data(), static_cast<int>(error.position)).length();
        return analysis;
    }
    if (std::holds_alternative<theory::NoChord>(*parsed))
    {
        analysis.details = "No chord";
        return analysis;
    }

    const auto& parsedChord = std::get<theory::Chord>(*parsed);
    const auto described = theory::describeChord(parsedChord, catalogue, options);
    const auto voiced = voiceChord(parsedChord, catalogue, setup);
    analysis.notes = voiced.notes;
    analysis.name = described.text;
    analysis.details = chordFacts(parsedChord, voiced, options) + nameInEveryStyle(described, options) +
                       qualityLine(described);
    return analysis;
}

void ChordTab::show(const Analysis& analysis)
{
    notes_ = analysis.notes;
    chordName_ = analysis.name;

    const bool failed = !analysis.error.empty();
    caret_.setVisible(failed);
    if (failed)
    {
        caret_.setText(juce::String::repeatedString(" ", analysis.errorColumn) + "^",
                       juce::dontSendNotification);
        details_.setText(juce::String(analysis.error), false);
        return;
    }
    details_.setText(juce::String(analysis.details), false);
}

std::optional<MidiClip> ChordTab::currentClip() const
{
    if (notes_.empty())
    {
        return std::nullopt;
    }
    return MidiClip{.name = juce::String(chordName_), .chords = {notes_}, .beatsPerChord = 4.0};
}

void ChordTab::resized()
{
    auto area = getLocalBounds().reduced(10);
    hint_.setBounds(area.removeFromTop(24));
    input_.setBounds(area.removeFromTop(28));
    caret_.setBounds(area.removeFromTop(18));
    actions_.setBounds(area.removeFromTop(32));
    area.removeFromTop(8);
    details_.setBounds(area);
}

} // namespace guitarcomposer::plugin
