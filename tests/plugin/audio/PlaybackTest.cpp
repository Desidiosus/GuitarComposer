// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/Playback.h"

#include "plugin/audio/RawSignature.h"
#include "plugin/audio/Tempo.h"

#include <algorithm>
#include <array>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstdint>
#include <initializer_list>
#include <numeric>
#include <optional>
#include <set>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;
using Catch::Matchers::WithinAbs;

namespace
{

constexpr double kSampleRate = 48000.0;
constexpr std::int32_t kBlockSize = 480;
constexpr double kBlockSeconds = kBlockSize / kSampleRate;
constexpr std::int32_t kBlocksPerSecond = static_cast<std::int32_t>(kSampleRate / kBlockSize);
constexpr double kTolerance = 1e-6;
constexpr double kHostBpm = 90.0;
constexpr double kHostBlockBeats = beatsIn(kBlockSeconds, kHostBpm);
constexpr double kBarStartPpq = 16.0;
constexpr double kLoopStartPpq = 18.0;
constexpr double kLoopEndPpq = 21.0;
constexpr double kSlowInternalBpm = 60.0;
constexpr theory::TimeSignature kSixEight{.startBeats = 0.0, .numerator = 6, .denominator = 8};
constexpr juce::AudioPlayHead::TimeSignature kHostSixEight{.numerator = kSixEight.numerator,
                                                           .denominator = kSixEight.denominator};
constexpr theory::TimeSignature kSevenEight{.startBeats = 0.0, .numerator = 7, .denominator = 8};

constexpr juce::uint8 kVelocity = 100;
constexpr std::int32_t kLongSysExDataSize = 100;
constexpr std::uint8_t kSysExDataByte = 1;
constexpr std::int32_t kInputNote = 40;
constexpr std::int32_t kFirstChordNote = 60;
constexpr std::int32_t kSecondChordNote = 62;
constexpr std::int32_t kAuditionNote = 72;
constexpr double kAuditionChordBeats = 0.5;
constexpr double kSecondChordBeat = 2.0;

struct PlayHeadStub final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override { return position; }

    juce::Optional<PositionInfo> position{PositionInfo{}};
};

std::vector<std::uint8_t> bytesOf(const juce::MidiMessage& message)
{
    return {message.getRawData(), message.getRawData() + message.getRawDataSize()};
}

struct NoteChange
{
    double seconds = 0.0;
    bool on = false;
    std::int32_t note = 0;
};

struct Output
{
    std::vector<NoteChange> noteChanges{};
    std::set<std::int32_t> silencedChannels{};
    std::vector<std::uint8_t> sysExBytes{};
    float peak = 0.0f;

    [[nodiscard]] std::optional<double> startOf(const std::int32_t note) const { return timeOf(note, true); }
    [[nodiscard]] std::optional<double> endOf(const std::int32_t note) const { return timeOf(note, false); }
    [[nodiscard]] bool startsNote() const { return std::ranges::any_of(noteChanges, &NoteChange::on); }

  private:
    [[nodiscard]] std::optional<double> timeOf(const std::int32_t note, const bool on) const
    {
        const auto found = std::ranges::find_if(noteChanges, [&](const NoteChange& change)
                                                { return change.note == note && change.on == on; });
        return found == noteChanges.end() ? std::nullopt : std::optional(found->seconds);
    }
};

class PlaybackHarness
{
  public:
    explicit PlaybackHarness(const PlaybackSettings& settings = {})
    {
        playback.prepare(kSampleRate);
        playback.setSettings(settings);
        playback.publishSection({.chords = {{.startBeats = 0.0,
                                             .endBeats = kSecondChordBeat,
                                             .notes = noteSetOf(std::array{kFirstChordNote})},
                                            {.startBeats = kSecondChordBeat,
                                             .endBeats = 2.0 * kSecondChordBeat,
                                             .notes = noteSetOf(std::array{kSecondChordNote})}},
                                 .lengthBeats = 2.0 * kSecondChordBeat});
    }

    void startHost(const double ppq = 0.0)
    {
        playHead.position->setIsPlaying(true);
        playHead.position->setBpm(kHostBpm);
        playHead.position->setPpqPosition(ppq);
    }

    void startHostAtLoopStart()
    {
        startHost(kLoopStartPpq);
        playHead.position->setPpqPositionOfLastBarStart(kBarStartPpq);
        playHead.position->setLoopPoints(
            juce::AudioPlayHead::LoopPoints{.ppqStart = kLoopStartPpq, .ppqEnd = kLoopEndPpq});
    }

    void startAudition()
    {
        playback.audition(MidiClip{
            .name = "test", .chords = {{kAuditionNote}, {kAuditionNote}}, .beatsPerChord = kAuditionChordBeats});
    }

    Output processBlockWithNoteOn() { return processBlock({juce::MidiMessage::noteOn(1, kInputNote, kVelocity)}); }
    Output processBlockWithNoteOff() { return processBlock({juce::MidiMessage::noteOff(1, kInputNote)}); }

    Output processBlock(const std::initializer_list<juce::MidiMessage> input = {})
    {
        Output output;
        processBlockInto(output, 0.0, input);
        return output;
    }

    Output processOneSecond()
    {
        Output output;
        for (std::int32_t block = 0; block < kBlocksPerSecond; ++block)
        {
            processBlockInto(output, block * kBlockSeconds, {});
        }
        return output;
    }

    Playback playback;
    PlayHeadStub playHead;

  private:
    void processBlockInto(Output& output, const double blockStartSeconds,
                          const std::initializer_list<juce::MidiMessage> input)
    {
        juce::MidiBuffer midi;
        for (const auto& message : input)
        {
            midi.addEvent(message, 0);
        }
        juce::AudioBuffer<float> audio(2, kBlockSize);
        playback.processBlock(audio, midi, &playHead);

        output.peak = std::max(output.peak, audio.getMagnitude(0, kBlockSize));
        addEvents(output, blockStartSeconds, midi);
        moveHostToNextBlock();
    }

    static void addEvents(Output& output, const double blockStartSeconds, const juce::MidiBuffer& midi)
    {
        for (const auto event : midi)
        {
            const auto message = event.getMessage();
            if (message.isAllSoundOff())
            {
                output.silencedChannels.insert(message.getChannel());
            }
            else if (message.isSysEx())
            {
                output.sysExBytes = bytesOf(message);
            }
            else if (message.isNoteOnOrOff())
            {
                output.noteChanges.push_back({.seconds = blockStartSeconds + event.samplePosition / kSampleRate,
                                              .on = message.isNoteOn(),
                                              .note = message.getNoteNumber()});
            }
        }
    }

    void moveHostToNextBlock()
    {
        if (playHead.position && playHead.position->getIsPlaying())
        {
            playHead.position->setPpqPosition(*playHead.position->getPpqPosition() + kHostBlockBeats);
        }
    }
};

} // namespace

TEST_CASE("panic stops the section and the audition in the same block", "[playback]")
{
    PlaybackHarness harness;
    harness.playback.playSection();
    harness.startAudition();
    REQUIRE(harness.processBlock().startsNote());

    harness.playback.panic();
    harness.processBlock();

    CHECK_FALSE(harness.playback.sectionPlaying());
    CHECK_FALSE(harness.processOneSecond().startsNote());
}

TEST_CASE("panic ends held notes in the same block", "[playback]")
{
    PlaybackHarness harness;
    harness.processBlockWithNoteOn();

    harness.playback.panic();
    const auto output = harness.processBlock();

    CHECK(output.silencedChannels.size() == kMidiChannelCount);
    CHECK_FALSE(harness.playback.heldInputNotes()[kInputNote]);
}

TEST_CASE("panic cuts the preview sound in the same block", "[playback]")
{
    PlaybackHarness harness;
    REQUIRE(harness.processBlockWithNoteOn().peak > 0.0f);

    harness.playback.panic();

    CHECK(harness.processBlock().peak <= 0.0f);
}

TEST_CASE("a note played in the block of a panic still ends", "[playback]")
{
    PlaybackHarness harness;
    harness.playback.panic();
    REQUIRE(harness.processBlockWithNoteOn().startOf(kInputNote));

    CHECK(harness.processBlockWithNoteOff().endOf(kInputNote));
}

TEST_CASE("a note played in the block of a panic is held", "[playback]")
{
    PlaybackHarness harness;
    harness.playback.panic();
    harness.processBlockWithNoteOn();

    CHECK(harness.playback.heldInputNotes()[kInputNote]);
}

TEST_CASE("panic ends the notes held in the current take", "[playback]")
{
    PlaybackHarness harness;
    harness.playback.startRecording();
    harness.processBlockWithNoteOn();
    harness.playback.panic();
    harness.processOneSecond();

    const auto notes = harness.playback.stopRecording().notes;

    REQUIRE(notes.size() == 1);
    CHECK(notes.front().durationBeats <= beatsIn(2.0 * kBlockSeconds, kFallbackBpm) + kTolerance);
}

TEST_CASE("a note played in the block of a panic keeps its length in the take", "[playback]")
{
    PlaybackHarness harness({.followHost = false, .internalBpm = kSlowInternalBpm});
    harness.playback.startRecording();
    harness.playback.panic();
    harness.processBlockWithNoteOn();
    harness.processOneSecond();

    const auto notes = harness.playback.stopRecording().notes;

    REQUIRE(notes.size() == 1);
    CHECK_THAT(notes.front().durationBeats, WithinAbs(beatsIn(1.0 + kBlockSeconds, kSlowInternalBpm), kTolerance));
}

TEST_CASE("notes from the track and the section and an audition all play", "[playback]")
{
    PlaybackHarness harness;
    harness.playback.playSection();
    harness.startAudition();

    const auto output = harness.processBlockWithNoteOn();

    CHECK(output.startOf(kInputNote));
    CHECK(output.startOf(kFirstChordNote));
    CHECK(output.startOf(kAuditionNote));
}

TEST_CASE("a long SysEx message comes out unchanged", "[playback]")
{
    std::array<std::uint8_t, kLongSysExDataSize> data{};
    std::ranges::iota(data, std::uint8_t{0});
    const auto sysEx = juce::MidiMessage::createSysExMessage(data.data(), kLongSysExDataSize);
    PlaybackHarness harness;

    CHECK(harness.processBlock({sysEx}).sysExBytes == bytesOf(sysEx));
}

TEST_CASE("a note after a SysEx message plays and is held and recorded", "[playback]")
{
    PlaybackHarness harness;
    harness.playback.startRecording();

    const auto output = harness.processBlock({juce::MidiMessage::createSysExMessage(&kSysExDataByte, 1),
                                              juce::MidiMessage::noteOn(1, kInputNote, kVelocity)});

    CHECK(output.startOf(kInputNote));
    CHECK(harness.playback.heldInputNotes()[kInputNote]);
    CHECK(harness.playback.stopRecording().notes.size() == 1);
}

TEST_CASE("a take keeps the time signature it was played in", "[playback]")
{
    const bool followHost = GENERATE(true, false);
    PlaybackHarness harness({.followHost = followHost, .internalSignature = kSevenEight});
    harness.playHead.position->setTimeSignature(kHostSixEight);
    harness.playback.startRecording();
    harness.processBlockWithNoteOn();
    harness.processBlockWithNoteOff();

    const auto signatures = harness.playback.stopRecording().meter.changes;

    REQUIRE(signatures.size() == 1);
    CHECK(rawOf(signatures.front()) == rawOf(followHost ? kSixEight : kSevenEight));
}

TEST_CASE("a take follows the host's bars only with Follow host on", "[playback]")
{
    const bool followHost = GENERATE(true, false);
    PlaybackHarness harness({.followHost = followHost});
    harness.startHost(kBarStartPpq + 1.0);
    harness.playback.startRecording();
    harness.processBlockWithNoteOn();
    harness.processBlockWithNoteOff();

    const auto take = harness.playback.stopRecording();

    REQUIRE(take.notes.size() == 1);
    CHECK_THAT(take.notes.front().startBeats - take.meter.changes.front().startBeats,
               WithinAbs(followHost ? 1.0 : 0.0, kTolerance));
}

TEST_CASE("the preview plays the input", "[playback]")
{
    PlaybackHarness harness;

    CHECK(harness.processBlockWithNoteOn().peak > 0.0f);
}

TEST_CASE("the preview plays the section", "[playback]")
{
    PlaybackHarness harness;
    harness.playback.playSection();

    CHECK(harness.processBlock().peak > 0.0f);
}

TEST_CASE("the preview plays the audition", "[playback]")
{
    PlaybackHarness harness;
    harness.startAudition();

    CHECK(harness.processBlock().peak > 0.0f);
}

TEST_CASE("the preview goes silent in the block it is turned off", "[playback]")
{
    PlaybackHarness harness;
    harness.processBlockWithNoteOn();

    harness.playback.setSettings({.previewSound = false});
    CHECK(harness.processBlock().peak <= 0.0f);

    harness.playback.setSettings({.previewSound = true});
    CHECK(harness.processBlock().peak <= 0.0f);
}

TEST_CASE("MIDI still goes out with the preview off", "[playback]")
{
    PlaybackHarness harness({.previewSound = false});

    const auto output = harness.processBlockWithNoteOn();

    CHECK(output.startOf(kInputNote));
    CHECK(output.peak <= 0.0f);
}

TEST_CASE("the section keeps playing past its end only when it loops", "[playback]")
{
    const bool loop = GENERATE(false, true);
    PlaybackHarness harness({.loopSection = loop});
    harness.playback.playSection();
    harness.processOneSecond();
    REQUIRE(harness.playback.sectionPlaying());

    harness.processOneSecond();
    harness.processOneSecond();

    CHECK(harness.playback.sectionPlaying() == loop);
}

TEST_CASE("with Follow host on the section plays at the host's tempo", "[playback]")
{
    PlaybackHarness harness({.internalBpm = kSlowInternalBpm});
    harness.startHost();

    harness.processOneSecond();

    CHECK_THAT(harness.playback.sectionPlayingBeat().value(), WithinAbs(beatsIn(1.0, kHostBpm), kTolerance));
    CHECK_THAT(harness.playback.tempo(), WithinAbs(kHostBpm, kTolerance));
}

TEST_CASE("with Follow host off a playing host never starts the section", "[playback]")
{
    PlaybackHarness harness({.followHost = false});
    harness.startHost();

    CHECK_FALSE(harness.processOneSecond().startsNote());
}

TEST_CASE("turning Follow host off while the host plays stops the section", "[playback]")
{
    PlaybackHarness harness;
    harness.startHost();
    REQUIRE(harness.processBlock().startOf(kFirstChordNote));

    harness.playback.setSettings({.followHost = false});

    CHECK(harness.processBlock().endOf(kFirstChordNote));
    CHECK_FALSE(harness.playback.sectionPlaying());
}

TEST_CASE("with Follow host off the section plays at the internal tempo", "[playback]")
{
    PlaybackHarness harness({.followHost = false, .internalBpm = kSlowInternalBpm});
    harness.startHost();
    harness.playback.playSection();

    harness.processOneSecond();

    CHECK_THAT(harness.playback.sectionPlayingBeat().value(), WithinAbs(beatsIn(1.0, kSlowInternalBpm), kTolerance));
}

TEST_CASE("with Follow host off an audition plays at the internal tempo", "[playback]")
{
    PlaybackHarness harness({.followHost = false, .internalBpm = kSlowInternalBpm});
    harness.startHost();
    harness.startAudition();

    const auto end = harness.processOneSecond().endOf(kAuditionNote);

    REQUIRE(end);
    CHECK_THAT(*end, WithinAbs(kAuditionChordBeats * kSecondsPerMinute / kSlowInternalBpm, kTolerance));
}

TEST_CASE("with Follow host off a take counts beats at the internal tempo", "[playback]")
{
    PlaybackHarness harness({.followHost = false, .internalBpm = kSlowInternalBpm});
    harness.startHost();
    harness.playback.startRecording();
    harness.processBlockWithNoteOn();
    harness.processOneSecond();

    const auto notes = harness.playback.stopRecording().notes;

    REQUIRE(notes.size() == 1);
    CHECK_THAT(notes.front().durationBeats, WithinAbs(beatsIn(1.0 + kBlockSeconds, kSlowInternalBpm), kTolerance));
}

TEST_CASE("a changed tempo setting applies without waiting for a block", "[playback]")
{
    PlaybackHarness harness({.followHost = false});

    harness.playback.setSettings({.followHost = false, .internalBpm = kSlowInternalBpm});

    CHECK_THAT(harness.playback.tempo(), WithinAbs(kSlowInternalBpm, kTolerance));
}

TEST_CASE("Follow host picks between the host's and the internal time signature", "[playback]")
{
    PlaybackHarness harness({.internalSignature = kSevenEight});
    harness.playHead.position->setTimeSignature(kHostSixEight);
    harness.processBlock();
    CHECK(harness.playback.timeSignature() == kSixEight);

    harness.playback.setSettings({.followHost = false, .internalSignature = kSevenEight});

    CHECK(harness.playback.timeSignature() == kSevenEight);
}

TEST_CASE("the section plays at the fallback tempo when the host gives no tempo", "[playback]")
{
    PlaybackHarness harness;
    harness.playback.playSection();

    harness.processOneSecond();

    CHECK_THAT(harness.playback.sectionPlayingBeat().value(), WithinAbs(beatsIn(1.0, kFallbackBpm), kTolerance));
    CHECK_THAT(harness.playback.tempo(), WithinAbs(kFallbackBpm, kTolerance));
}

TEST_CASE("the last tempo and time signature stay when the host stops giving them", "[playback]")
{
    PlaybackHarness harness;
    harness.startHost();
    harness.playHead.position->setTimeSignature(kHostSixEight);
    harness.processBlock();

    harness.playHead.position = juce::AudioPlayHead::PositionInfo{};
    harness.processBlock();

    CHECK_THAT(harness.playback.tempo(), WithinAbs(kHostBpm, kTolerance));
    CHECK(harness.playback.timeSignature() == kSixEight);
}

TEST_CASE("the section stops when the host stops giving its position", "[playback]")
{
    PlaybackHarness harness;
    harness.startHost();
    REQUIRE(harness.processBlock().startOf(kFirstChordNote));

    harness.playHead.position = juce::nullopt;

    CHECK(harness.processBlock().endOf(kFirstChordNote));
    CHECK_FALSE(harness.playback.sectionPlaying());
}

TEST_CASE("without a host position the section plays at the host's last tempo", "[playback]")
{
    PlaybackHarness harness;
    harness.startHost();
    harness.processBlock();
    harness.playHead.position = juce::nullopt;
    harness.processBlock();
    harness.playback.playSection();

    harness.processOneSecond();

    CHECK_THAT(harness.playback.sectionPlayingBeat().value(), WithinAbs(beatsIn(1.0, kHostBpm), kTolerance));
}

TEST_CASE("a host starting mid-bar starts the section at the same beat of the bar", "[playback]")
{
    const double reportedBarStartPpq = 5.0;
    PlaybackHarness harness;
    harness.startHost(reportedBarStartPpq + kSecondChordBeat);
    harness.playHead.position->setPpqPositionOfLastBarStart(reportedBarStartPpq);

    const auto output = harness.processBlock();

    CHECK(output.startOf(kSecondChordNote));
    CHECK_FALSE(output.startOf(kFirstChordNote));
    CHECK_THAT(harness.playback.sectionPlayingBeat().value(),
               WithinAbs(kSecondChordBeat + kHostBlockBeats, kTolerance));
}

TEST_CASE("the host's time signature gives the bar line when no bar start is reported", "[playback]")
{
    const double beatInBar = 2.0;
    PlaybackHarness harness;
    harness.startHost(theory::barLengthInBeats(kSixEight) + beatInBar);
    harness.playHead.position->setTimeSignature(kHostSixEight);

    harness.processBlock();

    CHECK_THAT(harness.playback.sectionPlayingBeat().value(), WithinAbs(beatInBar + kHostBlockBeats, kTolerance));
}

TEST_CASE("the section's first beat falls on the loop start only when the loop is on", "[playback]")
{
    const bool hostIsLooping = GENERATE(false, true);
    PlaybackHarness harness;
    harness.startHostAtLoopStart();
    harness.playHead.position->setIsLooping(hostIsLooping);

    harness.processBlock();

    const double startBeat = hostIsLooping ? 0.0 : kLoopStartPpq - kBarStartPpq;
    CHECK_THAT(harness.playback.sectionPlayingBeat().value(), WithinAbs(startBeat + kHostBlockBeats, kTolerance));
}

TEST_CASE("the section starts over when the host loops back", "[playback]")
{
    PlaybackHarness harness;
    harness.startHostAtLoopStart();
    harness.playHead.position->setIsLooping(true);
    harness.processOneSecond();
    REQUIRE(harness.processOneSecond().startOf(kSecondChordNote));

    harness.playHead.position->setPpqPosition(kLoopStartPpq);

    CHECK(harness.processBlock().startOf(kFirstChordNote));
    CHECK_THAT(harness.playback.sectionPlayingBeat().value(), WithinAbs(kHostBlockBeats, kTolerance));
}
