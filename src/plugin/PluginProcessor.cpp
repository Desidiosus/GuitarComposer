// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginProcessor.h"

#include "BinaryData.h"
#include "plugin/PluginState.h"
#include "plugin/lab/LabEditor.h"

namespace guitarcomposer::plugin
{
namespace
{

constexpr int kMidiBufferBytes = 16384;
constexpr int kMidiChannelCount = 16;

// The embedded data never changes, so every plugin instance in the process shares one parse.
const std::expected<theory::Catalogue, theory::LoadError>& embeddedCatalogue()
{
    static const auto kCatalogue =
        theory::Catalogue::fromJson(std::string_view(BinaryData::chords_json, BinaryData::chords_jsonSize),
                                    std::string_view(BinaryData::scales_json, BinaryData::scales_jsonSize));
    return kCatalogue;
}

} // namespace

GuitarComposerProcessor::GuitarComposerProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state_(makeDefaultState())
{
}

void GuitarComposerProcessor::prepareToPlay(const double sampleRate, int)
{
    player_.prepare(sampleRate);
    synth_.prepare(sampleRate);
    generated_.ensureSize(kMidiBufferBytes);
    synthInput_.ensureSize(kMidiBufferBytes);
}

bool GuitarComposerProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::stereo() || output == juce::AudioChannelSet::mono();
}

void GuitarComposerProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    processCalls_.fetch_add(1, std::memory_order_relaxed);

    updateTempoFromHost();
    trackInputNotes(midi);

    generated_.clear();
    const bool panicNow = panicRequested_.exchange(false);
    if (panicNow)
    {
        player_.requestStop();
        releaseHeldNotes();
    }

    player_.process(generated_, buffer.getNumSamples(), currentBpm_.load());

    if (panicNow)
    {
        emitPanic(generated_);
    }

    renderPreview(buffer, midi);
    midi.addEvents(generated_, 0, -1, 0);
}

void GuitarComposerProcessor::updateTempoFromHost()
{
    if (const auto* head = getPlayHead())
    {
        if (const auto position = head->getPosition())
        {
            if (const auto bpm = position->getBpm())
            {
                currentBpm_.store(*bpm);
            }
        }
    }
}

void GuitarComposerProcessor::renderPreview(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
{
    const bool previewNow = previewSound_.load();
    if (previewNow != previewWasOn_)
    {
        synth_.allNotesOff();
        previewWasOn_ = previewNow;
    }
    if (!previewNow)
    {
        return;
    }

    synthInput_.clear();
    synthInput_.addEvents(midi, 0, -1, 0);
    synthInput_.addEvents(generated_, 0, -1, 0);
    synth_.render(buffer, synthInput_);
}

void GuitarComposerProcessor::trackInputNotes(const juce::MidiBuffer& midi)
{
    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();
        if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            releaseHeldNotes();
            continue;
        }
        if (!message.isNoteOnOrOff())
        {
            continue;
        }

        const auto note = static_cast<unsigned>(message.getNoteNumber());
        const auto bit = std::uint64_t{1} << (note % kNotesPerHeldWord);
        auto& word = heldNotes_[note / kNotesPerHeldWord];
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

void GuitarComposerProcessor::releaseHeldNotes()
{
    for (auto& word : heldNotes_)
    {
        word.store(0);
    }
}

void GuitarComposerProcessor::emitPanic(juce::MidiBuffer& output)
{
    for (int channel = 1; channel <= kMidiChannelCount; ++channel)
    {
        output.addEvent(juce::MidiMessage::allNotesOff(channel), 0);
        output.addEvent(juce::MidiMessage::allSoundOff(channel), 0);
    }
    synth_.allNotesOff();
}

std::array<bool, theory::kMidiNoteCount> GuitarComposerProcessor::heldInputNotes() const
{
    std::array<bool, theory::kMidiNoteCount> result{};
    for (std::size_t note = 0; note < result.size(); ++note)
    {
        result[note] = (heldNotes_[note / kNotesPerHeldWord].load() >> (note % kNotesPerHeldWord)) & 1u;
    }
    return result;
}

void GuitarComposerProcessor::audition(const MidiClip& clip)
{
    player_.publish(makeAuditionSnapshot(clip));
}

void GuitarComposerProcessor::stopAudition()
{
    player_.requestStop();
}

void GuitarComposerProcessor::panic()
{
    panicRequested_.store(true);
}

void GuitarComposerProcessor::collectGarbage()
{
    player_.collectGarbage();
}

juce::ValueTree GuitarComposerProcessor::stateSnapshot() const
{
    const juce::ScopedLock lock(stateLock_);
    return state_.createCopy();
}

void GuitarComposerProcessor::readState(const std::function<void(const juce::ValueTree&)>& read) const
{
    const juce::ScopedLock lock(stateLock_);
    read(state_);
}

void GuitarComposerProcessor::updateState(const std::function<void(juce::ValueTree&)>& change)
{
    const juce::ScopedLock lock(stateLock_);
    change(state_);
}

void GuitarComposerProcessor::setPreviewSoundEnabled(bool enabled)
{
    previewSound_.store(enabled);
    updateState([enabled](juce::ValueTree& s) { s.setProperty(ids::kPreviewSound, enabled, nullptr); });
}

const theory::Catalogue* GuitarComposerProcessor::catalogue()
{
    const auto& loaded = embeddedCatalogue();
    return loaded ? &*loaded : nullptr;
}

const theory::LoadError* GuitarComposerProcessor::catalogueError()
{
    const auto& loaded = embeddedCatalogue();
    return loaded ? nullptr : &loaded.error();
}

theory::DisplayOptions GuitarComposerProcessor::displayOptions() const
{
    const juce::ScopedLock lock(stateLock_);
    return displayOptionsFrom(state_.getChildWithName(ids::kPreferences));
}

void GuitarComposerProcessor::setDisplayOptions(const theory::DisplayOptions& options)
{
    updateState([&options](const juce::ValueTree& s)
                { storeDisplayOptions(s.getChildWithName(ids::kPreferences), options); });
}

void GuitarComposerProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    const juce::ScopedLock lock(stateLock_);
    if (const auto xml = state_.createXml())
    {
        copyXmlToBinary(*xml, destination);
    }
}

void GuitarComposerProcessor::setStateInformation(const void* data, const int size)
{
    const auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr)
    {
        return;
    }

    const auto restored = restoreState(*xml);
    if (!restored)
    {
        return;
    }

    {
        const juce::ScopedLock lock(stateLock_);
        state_ = *restored;
        previewSound_.store(state_.getProperty(ids::kPreviewSound, true));
    }
    sendChangeMessage();
}

juce::String GuitarComposerProcessor::formatName() const
{
    if (is_clap)
    {
        return "CLAP";
    }
    return getWrapperTypeDescription(wrapperType);
}

juce::AudioProcessorEditor* GuitarComposerProcessor::createEditor()
{
    return new LabEditor(*this);
}

} // namespace guitarcomposer::plugin

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new guitarcomposer::plugin::GuitarComposerProcessor();
}
