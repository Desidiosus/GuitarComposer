// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/HeldNotes.h"

#include "plugin/midi/ChannelMessage.h"

#include <cstddef>
#include <ranges>

namespace guitarcomposer::plugin
{

void HeldNotes::track(const juce::MidiBuffer& midi)
{
    for (const auto metadata : midi | std::views::filter(isChannelMessage))
    {
        const auto message = metadata.getMessage();
        if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            releaseAll();
            continue;
        }
        if (!message.isNoteOnOrOff())
        {
            continue;
        }

        const auto note = static_cast<std::uint32_t>(message.getNoteNumber());
        const auto bit = std::uint64_t{1} << (note % kNotesPerWord);
        auto& word = words_[note / kNotesPerWord];
        if (message.isNoteOn())
        {
            word.fetch_or(bit);
        }
        else
        {
            word.fetch_and(~bit);
        }
    }
}

void HeldNotes::releaseAll()
{
    for (auto& word : words_)
    {
        word.store(0);
    }
}

std::array<bool, theory::kMidiNoteCount> HeldNotes::snapshot() const
{
    std::array<bool, theory::kMidiNoteCount> result{};
    for (std::size_t note = 0; note < result.size(); ++note)
    {
        result[note] = (words_[note / kNotesPerWord].load() >> (note % kNotesPerWord)) & 1u;
    }
    return result;
}

} // namespace guitarcomposer::plugin
