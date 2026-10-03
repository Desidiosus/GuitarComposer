// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/NotesTab.h"

#include "engine/theory/Pitch.h"
#include "plugin/PluginProcessor.h"
#include "plugin/PluginState.h"

namespace guitarcomposer::plugin
{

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

    midiNotes_.clear();
    juce::StringArray tokens;
    tokens.addTokens(text, " ", "");
    tokens.removeEmptyStrings();

    for (const auto& token : tokens)
    {
        if (token.containsOnly("0123456789"))
        {
            // Three digits at most, because getIntValue wraps longer numbers around to negatives.
            const int midi = token.length() <= 3 ? token.getIntValue() : -1;
            if (midi < 0 || midi > 127)
            {
                result_.setText("MIDI note out of range: " + token, juce::dontSendNotification);
                midiNotes_.clear();
                return;
            }
            midiNotes_.push_back(midi);
            continue;
        }

        const auto pitch = theory::parsePitch(token.toStdString());
        if (!pitch)
        {
            result_.setText("Can't read \"" + token + "\": " + juce::String(pitch.error().message),
                            juce::dontSendNotification);
            midiNotes_.clear();
            return;
        }
        midiNotes_.push_back(pitch->midi());
    }

    juce::StringArray shown;
    for (const int midi : midiNotes_)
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
