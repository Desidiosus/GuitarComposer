// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/ChordTab.h"

#include "engine/theory/ChordParser.h"
#include "engine/theory/Naming.h"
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
    caret_.setBorderSize(juce::BorderSize<int>(0, 5, 0, 0));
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

    if (context_.catalogue == nullptr)
    {
        details_.setText(kChordCatalogueLoadFailed, false);
        return;
    }

    const int request = ++latestRequest_;
    context_.worker.submit<Analysis>(
        [text = text.toStdString(), catalogue = context_.catalogue, options = context_.options()]
        { return analyse(text, *catalogue, options); },
        [safe = SafePointer<ChordTab>(this), request](Analysis analysis)
        {
            if (safe != nullptr && safe->latestRequest_ == request)
            {
                safe->show(analysis);
            }
        });
}

ChordTab::Analysis ChordTab::analyse(const std::string& text, const theory::Catalogue& catalogue,
                                     theory::DisplayOptions options)
{
    Analysis analysis;
    const auto parsed = theory::parseChord(text);
    if (!parsed)
    {
        const auto& error = parsed.error();
        analysis.error = error.message + (error.token.empty() ? "" : " \"" + error.token + "\"");
        // Positions are byte offsets; the caret needs a character column.
        analysis.errorColumn = juce::String::fromUTF8(text.data(), static_cast<int>(error.position)).length();
        return analysis;
    }
    if (std::holds_alternative<theory::NoChord>(*parsed))
    {
        analysis.details = "No chord";
        return analysis;
    }

    const auto& parsedChord = std::get<theory::Chord>(*parsed);
    analysis.chord = parsedChord;

    const auto formatted = [&](const theory::Note& note)
    { return theory::formatNote(note, options.accidentals); };
    const auto token = [](const theory::Interval& interval) { return interval.token(); };
    const auto number = [](int note) { return std::to_string(note); };
    const auto notes = joined(parsedChord.notes() | std::views::transform(formatted), " ");
    const auto formula = joined(parsedChord.formula() | std::views::transform(token), " ");
    const auto midi = joined(blockVoicing(parsedChord) | std::views::transform(number), " ");

    std::string lines = "Notes:    " + notes + "\nFormula:  " + formula;
    if (const auto bass = parsedChord.bass())
    {
        lines += "\nBass:     " + theory::formatNote(*bass, options.accidentals);
    }
    lines += "\nMIDI:     " + midi + "\n\n";

    const auto described = theory::describeChord(parsedChord, catalogue, options);
    analysis.name = described.text;
    for (const auto& [style, label] : kStyles)
    {
        auto styled = options;
        styled.symbolStyle = style;
        lines += std::string(label) + theory::renderName(described, styled) + "\n";
    }
    lines += "\nQuality:  " + (described.quality != nullptr
                                   ? described.quality->id + " (complexity " +
                                         std::to_string(described.quality->complexity) + ")"
                                   : std::string("no dictionary match"));
    analysis.details = lines;
    return analysis;
}

void ChordTab::show(const Analysis& analysis)
{
    chord_ = analysis.chord;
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
    if (!chord_)
    {
        return std::nullopt;
    }
    return MidiClip{
        .name = juce::String(chordName_), .chords = {blockVoicing(*chord_)}, .beatsPerChord = 4.0};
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
