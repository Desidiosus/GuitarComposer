// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/NotesTab.h"

#include "engine/theory/Pitch.h"
#include "plugin/PluginProcessor.h"

#include <charconv>
#include <expected>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{
namespace
{

std::optional<int> midiNumber(const juce::String& token)
{
    const auto text = token.toStdString();
    const char* const end = text.data() + text.size();
    int number = 0;
    const auto [stop, error] = std::from_chars(text.data(), end, number);
    if (stop != end || error == std::errc::invalid_argument)
    {
        return std::nullopt;
    }
    if (error == std::errc::result_out_of_range)
    {
        return text.starts_with('-') ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    }
    return number;
}

std::expected<std::vector<int>, juce::String> parseNotes(const juce::String& text,
                                                         const theory::OctaveConvention octaves)
{
    juce::StringArray tokens;
    tokens.addTokens(text, " ", "");
    tokens.removeEmptyStrings();

    std::vector<int> notes;
    for (const auto& token : tokens)
    {
        if (const auto number = midiNumber(token))
        {
            notes.push_back(*number);
            continue;
        }
        const auto pitch = theory::parsePitch(token.toStdString(), octaves);
        if (!pitch)
        {
            return std::unexpected("Can't read \"" + token +
                                   "\": " + juce::String(parseErrorText(pitch.error())));
        }
        notes.push_back(pitch->midi());
    }
    return notes;
}

} // namespace

NotesTab::NotesTab(LabContext& labContext)
    : LabTab(labContext), actions_(labContext, [this] { return currentClip(); })
{
    hint_.setText("Type note names or MIDI numbers with spaces between them, like C3 E3 G3 or 48 52 55",
                  juce::dontSendNotification);
    input_.onTextChange = [this] { update(); };

    for (auto* component : std::initializer_list<Component*>{&hint_, &input_, &result_, &actions_})
    {
        addAndMakeVisible(component);
    }

    refresh();
}

void NotesTab::refresh()
{
    input_.setText(labProperty(ids::kNotesInput).toString(), juce::dontSendNotification);
    update();
}

void NotesTab::update()
{
    const auto text = input_.getText();
    storeLab({{ids::kNotesInput, text}});

    auto notes = parseNotes(text, context_.processor.displayOptions().octaves);
    if (!notes)
    {
        midiNotes_.clear();
        result_.setText(notes.error(), juce::dontSendNotification);
        return;
    }
    midiNotes_ = *std::move(notes);

    juce::StringArray shown;
    for (const int midi : playableNotes(midiNotes_))
    {
        shown.add(juce::String(midi));
    }
    result_.setText("MIDI: " + shown.joinIntoString(" "), juce::dontSendNotification);
}

std::optional<MidiClip> NotesTab::currentClip() const
{
    if (midiNotes_.empty())
    {
        return std::nullopt;
    }
    return MidiClip{.name = "notes", .chords = {midiNotes_}, .beatsPerChord = 4.0};
}

void NotesTab::resized()
{
    auto area = getLocalBounds().reduced(10);
    hint_.setBounds(area.removeFromTop(24));
    input_.setBounds(area.removeFromTop(28));
    area.removeFromTop(8);
    result_.setBounds(area.removeFromTop(24));
    area.removeFromTop(8);
    actions_.setBounds(area.removeFromTop(32));
}

} // namespace guitarcomposer::plugin
