// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PluginProcessor.h"

#include "plugin/EmbeddedData.h"
#include "plugin/InstrumentState.h"
#include "plugin/PluginState.h"
#include "plugin/lab/LabEditor.h"
#include "plugin/lab/LabSettings.h"

namespace guitarcomposer::plugin
{
namespace
{

constexpr int kMidiBufferBytes = 16384;
constexpr int kMidiChannelCount = 16;

} // namespace

GuitarComposerProcessor::GuitarComposerProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state_(makeDefaultState()), labSettings_(makeDefaultLabSettings())
{
    userSettings_->addChangeListener(this);
}

GuitarComposerProcessor::~GuitarComposerProcessor()
{
    userSettings_->removeChangeListener(this);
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

void GuitarComposerProcessor::readLabSettings(const std::function<void(const juce::ValueTree&)>& read) const
{
    const juce::ScopedLock lock(stateLock_);
    read(labSettings_);
}

void GuitarComposerProcessor::updateLabSettings(const std::function<void(juce::ValueTree&)>& change)
{
    const juce::ScopedLock lock(stateLock_);
    change(labSettings_);
}

void GuitarComposerProcessor::updateState(const std::function<void(juce::ValueTree&)>& change)
{
    const juce::ScopedLock lock(stateLock_);
    change(state_);
}

void GuitarComposerProcessor::updateInstrument(const std::function<void(juce::ValueTree&)>& change)
{
    updateState(
        [&change](const juce::ValueTree& s)
        {
            auto instrument = s.getChildWithName(ids::kInstrument);
            change(instrument);
        });
}

void GuitarComposerProcessor::setPreviewSoundEnabled(bool enabled)
{
    previewSound_.store(enabled);
    updateState([enabled](juce::ValueTree& s) { s.setProperty(ids::kPreviewSound, enabled, nullptr); });
}

guitar::Profile GuitarComposerProcessor::profile() const
{
    HandSettings hand;
    userSettings_->read([&hand](const UserSettings& settings) { hand = settings.hand; });
    const juce::ScopedLock lock(stateLock_);
    return profileFrom(state_.getChildWithName(ids::kInstrument), hand, embeddedTunings());
}

void GuitarComposerProcessor::setProfile(const guitar::Profile& profile)
{
    const auto before = this->profile();
    bool songChanged = false;
    updateInstrument([&](juce::ValueTree& instrument)
                     { songChanged = storeSongChanges(instrument, before, profile); });
    const auto hand = changedHand(before, profile);
    if (hand)
    {
        userSettings_->update([from = handOf(before), to = *hand](UserSettings& settings)
                              { applyChanges(settings.hand, from, to); });
    }
    if (songChanged || !hand)
    {
        sendSynchronousChangeMessage();
    }
}

void GuitarComposerProcessor::setCapo(const int capo)
{
    updateInstrument([capo](juce::ValueTree& instrument) { storeCapo(instrument, capo); });
    sendSynchronousChangeMessage();
}

bool GuitarComposerProcessor::leftHanded() const
{
    bool leftHanded = false;
    userSettings_->read([&leftHanded](const UserSettings& settings) { leftHanded = settings.leftHanded; });
    return leftHanded;
}

void GuitarComposerProcessor::setLeftHanded(const bool leftHanded) const
{
    userSettings_->update([leftHanded](UserSettings& settings) { settings.leftHanded = leftHanded; });
}

guitar::Setup GuitarComposerProcessor::guitarSetup() const
{
    guitar::KnownShapes known;
    userSettings_->read([&known](const UserSettings& settings) { known = settings.knownShapes; });
    return guitar::Setup{.profile = profile(), .known = std::move(known), .library = &embeddedData().shapes};
}

void GuitarComposerProcessor::setShapeKnown(const guitar::ShapeKey& key, const bool known) const
{
    userSettings_->update(
        [key, known](UserSettings& settings)
        {
            if (known)
            {
                settings.knownShapes.insert(key);
            }
            else
            {
                settings.knownShapes.erase(key);
            }
        });
}

theory::DisplayOptions GuitarComposerProcessor::displayOptions() const
{
    theory::DisplayOptions options;
    userSettings_->read([&options](const UserSettings& settings) { options = settings.display; });
    return options;
}

void GuitarComposerProcessor::setDisplayOptions(const theory::DisplayOptions& options) const
{
    userSettings_->update([before = displayOptions(), options](UserSettings& settings)
                          { applyChanges(settings.display, before, options); });
}

void GuitarComposerProcessor::changeListenerCallback(juce::ChangeBroadcaster*)
{
    sendChangeMessage();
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

    const auto restored = restoreState(*xml, embeddedTunings());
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
