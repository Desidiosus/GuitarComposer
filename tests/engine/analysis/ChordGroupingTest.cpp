// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/ChordGrouping.h"

#include "TestHelpers.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/scales/ScaleFinder.h"
#include "engine/theory/time/Meter.h"

#include <algorithm>
#include <array>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <ranges>
#include <string>
#include <vector>

using namespace guitarcomposer::analysis;
namespace theory = guitarcomposer::theory;
using testdata::shippedCatalogue;

namespace
{

constexpr std::initializer_list<std::int32_t> kArpeggioWithRepeatedNotes{54, 66, 55, 64, 58, 55, 64, 54};
constexpr double kSlowStrumStep = 0.07;

struct Grouped
{
    double startBeats;
    double lengthBeats;
    std::string name;

    bool operator==(const Grouped&) const = default;
};

std::ostream& operator<<(std::ostream& stream, const Grouped& chord)
{
    return stream << chord.name << " at " << chord.startBeats << " for " << chord.lengthBeats;
}

NoteEvent note(const double start, const double duration, const std::int32_t midiNote)
{
    return {.startBeats = start, .durationBeats = duration, .note = midiNote};
}

std::vector<NoteEvent> block(const double start, const double duration, const std::initializer_list<std::int32_t> notes)
{
    std::vector<NoteEvent> events;
    for (const std::int32_t midiNote : notes)
    {
        events.push_back(note(start, duration, midiNote));
    }
    return events;
}

std::vector<NoteEvent> strum(const double start, const double duration, const std::initializer_list<std::int32_t> notes,
                             const double strumStep = 0.03)
{
    std::vector<NoteEvent> events;
    double offset = 0.0;
    for (const std::int32_t midiNote : notes)
    {
        events.push_back(note(start + offset, duration - offset, midiNote));
        offset += strumStep;
    }
    return events;
}

std::vector<NoteEvent> singleNotes(const double start, const double noteLength,
                                   const std::initializer_list<std::int32_t> notes)
{
    std::vector<NoteEvent> events;
    double noteStart = start;
    for (const std::int32_t midiNote : notes)
    {
        events.push_back(note(noteStart, noteLength, midiNote));
        noteStart += noteLength;
    }
    return events;
}

std::vector<NoteEvent> ringingArpeggio(const double firstBarStart, const std::initializer_list<std::int32_t> notes,
                                       const double gapBeforeSameNote = 0.0, const double beatsBetweenNotes = 0.5)
{
    constexpr double kBarLength = 4.0;
    const double barCount = std::ceil(static_cast<double>(notes.size()) * beatsBetweenNotes / kBarLength);
    const double lastBarEnd = firstBarStart + barCount * kBarLength;
    std::vector<NoteEvent> events;
    double start = firstBarStart;
    for (const std::int32_t midiNote : notes)
    {
        const auto previous = std::ranges::find(events.rbegin(), events.rend(), midiNote, &NoteEvent::note);
        if (previous != events.rend())
        {
            previous->durationBeats = start - gapBeforeSameNote - previous->startBeats;
        }
        events.push_back(note(start, lastBarEnd - start, midiNote));
        start += beatsBetweenNotes;
    }
    return events;
}

std::vector<NoteEvent> joined(const std::initializer_list<std::vector<NoteEvent>> parts)
{
    std::vector<NoteEvent> events;
    for (const auto& part : parts)
    {
        events.insert(events.end(), part.begin(), part.end());
    }
    return events;
}

std::vector<DetectedChord> grouped(const std::vector<NoteEvent>& events, const theory::Meter& meter = {},
                                   const DetectionMode mode = DetectionMode::Complex)
{
    return detectChords(events, meter, mode, shippedCatalogue(), {}).chords;
}

std::vector<Grouped> detectedSummary(const std::vector<NoteEvent>& events, const theory::Meter& meter = {},
                                     const DetectionMode mode = DetectionMode::Complex)
{
    std::vector<Grouped> chords;
    for (const auto& [startBeats, lengthBeats, name, notes] : grouped(events, meter, mode))
    {
        chords.push_back({.startBeats = startBeats, .lengthBeats = lengthBeats, .name = name.text});
    }
    return chords;
}

std::vector<std::string> detectedNames(const std::vector<NoteEvent>& events,
                                       const DetectionMode mode = DetectionMode::Complex)
{
    std::vector<std::string> names;
    for (const auto& chord : grouped(events, {}, mode))
    {
        names.push_back(chord.name.text);
    }
    return names;
}

std::vector<Grouped> simpleDetectionSummary(const std::vector<NoteEvent>& events)
{
    return detectedSummary(events, {}, DetectionMode::Simple);
}

} // namespace

TEST_CASE("block chords give one chord each with their real timing", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 2.0, {48, 52, 55}), block(2.0, 1.5, {53, 57, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 1.5, "F"}});
}

TEST_CASE("back to back strums give one chord each", "[chord-grouping]")
{
    const auto events = joined({strum(0.0, 2.0, {40, 47, 52, 55, 59, 64}), strum(2.0, 2.0, {43, 47, 50, 55, 59, 67}),
                                strum(4.0, 2.0, {45, 52, 57, 60, 64}), strum(6.0, 2.0, {41, 48, 53, 57, 60, 65})});

    CHECK(detectedSummary(events) ==
          std::vector<Grouped>{{0.0, 2.0, "Em"}, {2.0, 2.0, "G"}, {4.0, 2.0, "Am"}, {6.0, 2.0, "F"}});
}

TEST_CASE("strums over a held bass give one chord each", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)}, strum(0.0, 2.0, {52, 55, 60}), strum(2.0, 2.0, {64, 69, 72})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/C"}});
}

TEST_CASE("slow strums over a held bass give one chord each", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)},
                                strum(0.0, 2.0, {52, 55, 60}, kSlowStrumStep),
                                strum(2.0, 2.0, {64, 69, 72}, kSlowStrumStep)});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/C"}});
}

TEST_CASE("two voicings of a chord over a held bass give the chord twice", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 43)}, block(0.0, 2.0, {59, 62, 67}), block(2.0, 2.0, {62, 67, 71})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "G"}, {2.0, 2.0, "G"}});
}

TEST_CASE("a strum that repeats a note over a held bass gives a new chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)}, strum(0.0, 2.0, {52, 55, 60}), strum(2.0, 2.0, {48, 53, 57})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "F/C"}});
}

TEST_CASE("a chord struck again over a held bass gives the chord twice", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 4.0, 36)};
    const std::vector<Grouped> twice{{0.0, 2.0, "C"}, {2.0, 2.0, "C"}};

    CHECK(detectedSummary(joined({bass, block(0.0, 2.0, {52, 55, 60}), block(2.0, 2.0, {52, 55, 60})})) == twice);
    CHECK(detectedSummary(joined({bass, strum(0.0, 2.0, {52, 55, 60}), strum(2.0, 2.0, {52, 55, 60})})) == twice);
    CHECK(detectedSummary(joined({bass, strum(0.0, 2.0, {52, 55, 64}), strum(2.0, 2.0, {52, 55, 64})})) == twice);
}

TEST_CASE("strums that repeat the notes of a held chord give one chord each", "[chord-grouping]")
{
    const auto overTriad =
        joined({block(0.0, 8.0, {48, 52, 55}), strum(0.0, 2.0, {60, 64, 67}), strum(2.0, 2.0, {60, 64, 67}),
                strum(4.0, 2.0, {60, 64, 67}), strum(6.0, 2.0, {60, 64, 67})});
    const auto overPowerChord =
        joined({block(0.0, 8.0, {40, 47}), strum(0.0, 2.0, {52, 59, 64}), strum(2.0, 2.0, {52, 59, 64}),
                strum(4.0, 2.0, {52, 59, 64}), strum(6.0, 2.0, {52, 59, 64})});

    CHECK(detectedSummary(overTriad) ==
          std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "C"}, {4.0, 2.0, "C"}, {6.0, 2.0, "C"}});
    CHECK(detectedSummary(overPowerChord) ==
          std::vector<Grouped>{{0.0, 2.0, "E5"}, {2.0, 2.0, "E5"}, {4.0, 2.0, "E5"}, {6.0, 2.0, "E5"}});
}

TEST_CASE("a strum over a held bass and a ringing chord note gives a new chord", "[chord-grouping]")
{
    const auto events = joined(
        {{note(0.0, 4.0, 36), note(1.0, 3.0, 67)}, strum(0.0, 1.0, {52, 55, 60}), strum(2.0, 2.0, {52, 55, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "C"}});
}

TEST_CASE("a new bass note under a held one starts a chord that the next strum joins", "[chord-grouping]")
{
    const auto events = joined(
        {{note(0.0, 4.0, 48), note(2.0, 2.0, 43)}, strum(1.0, 1.0, {52, 55, 60}), strum(3.0, 1.0, {52, 55, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "C/G"}});
}

TEST_CASE("a held bass note joins the first strum after it", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 3.0, 36)}, strum(1.0, 1.0, {52, 55, 60}), strum(2.0, 1.0, {52, 55, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 1.0, "C"}});
}

TEST_CASE("two notes struck again over a held bass stay in the same chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)}, block(0.0, 2.0, {52, 55}), block(2.0, 2.0, {52, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a dyad doubled on two tracks counts as a dyad", "[chord-grouping]")
{
    const auto struckTwice = joined({{note(0.0, 4.0, 36)}, block(0.0, 2.0, {53, 55}), block(2.0, 2.0, {53, 55})});
    const auto completingTriad = joined({{note(0.0, 4.0, 48), note(0.0, 2.0, 62)}, block(2.0, 2.0, {65, 69})});
    const auto addingSeventh = joined({{note(0.0, 4.0, 45)}, block(0.0, 2.0, {52, 57}), block(2.0, 2.0, {60, 67})});

    CHECK(detectedSummary(joined({struckTwice, struckTwice})) == std::vector<Grouped>{{0.0, 4.0, "Csus4"}});
    CHECK(detectedSummary(joined({completingTriad, completingTriad})) == std::vector<Grouped>{{0.0, 4.0, "F6/C"}});
    CHECK(detectedNames(joined({addingSeventh, addingSeventh})) == std::vector<std::string>{"A5", "Am7no5"});
}

TEST_CASE("two arpeggio notes struck together over a held bass stay in the chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 2.0, 48)}, singleNotes(0.0, 0.5, {64, 55, 60}), block(1.5, 0.5, {55, 64})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}});
}

TEST_CASE("a new dyad over a held bass that shares a chord note gives a new chord", "[chord-grouping]")
{
    const auto events =
        joined({{note(0.0, 4.0, 36)}, block(0.0, 2.0, {52, 55}), {note(2.0, 2.0, 64), note(2.03, 1.97, 69)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/C"}});
}

TEST_CASE("two voicings of a chord under a held high note give the chord twice", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 79)}, strum(0.0, 2.0, {48, 52, 55}), strum(2.0, 2.0, {60, 64, 67})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "C"}});
}

TEST_CASE("a grace note before a block chord stays out of the chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 0.05, 63)}, block(0.05, 1.95, {60, 64, 67})});

    const auto chords = grouped(events);

    REQUIRE(chords.size() == 2);
    CHECK(chords.back().name.text == "C");
}

TEST_CASE("a riff of block power chords keeps each power chord", "[chord-grouping]")
{
    const auto events = joined(
        {block(0.0, 1.0, {40, 47}), block(1.0, 1.0, {43, 50}), block(2.0, 1.0, {45, 52}), block(3.0, 1.0, {40, 47})});

    CHECK(detectedSummary(events) ==
          std::vector<Grouped>{{0.0, 1.0, "E5"}, {1.0, 1.0, "G5"}, {2.0, 1.0, "A5"}, {3.0, 1.0, "E5"}});
}

TEST_CASE("a block chord struck again gives the chord twice", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 1.0, {48, 52, 55}), block(1.0, 1.0, {48, 52, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.0, "C"}, {1.0, 1.0, "C"}});
}

TEST_CASE("the order of the notes does not change the chords", "[chord-grouping]")
{
    const auto events = joined(
        {strum(0.0, 2.0, {48, 52, 55, 60}), {note(2.0, 1.0, 57), note(3.0, 1.0, 64)}, block(4.0, 2.0, {53, 57, 60})});
    const std::vector reversed(events.rbegin(), events.rend());

    CHECK(detectedSummary(reversed) == detectedSummary(events));
}

TEST_CASE("a chord held slightly into the next gives two chords", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 2.1, {48, 52, 55}), block(2.0, 1.5, {53, 57, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 1.5, "F"}});
}

TEST_CASE("a strum held slightly into the next gives two chords", "[chord-grouping]")
{
    const auto events = joined({strum(0.0, 2.1, {40, 47, 52, 55, 59, 64}), strum(2.0, 2.0, {43, 47, 50, 55, 59, 67})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "Em"}, {2.0, 2.0, "G"}});
}

TEST_CASE("a chord held slightly into the next over a held bass gives two chords", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)}, block(0.0, 2.1, {48, 52, 55}), block(2.0, 2.0, {53, 57, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "F/C"}});
}

TEST_CASE("a chord note held slightly into its replacement gives two chords", "[chord-grouping]")
{
    const std::vector events{note(0.0, 4.0, 48), note(0.0, 4.0, 52), note(0.0, 2.1, 55), note(2.0, 2.0, 57)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/C"}});
}

TEST_CASE("an arpeggio held slightly into a block chord over a held bass gives two", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36), note(0.5, 1.6, 52), note(1.0, 1.1, 55), note(1.5, 0.6, 60)},
                                block(2.0, 2.0, {53, 57, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "F/C"}});
}

TEST_CASE("an arpeggio held slightly into the next arpeggio gives two chords", "[chord-grouping]")
{
    const std::vector events{note(0.0, 2.1, 48), note(0.5, 1.6, 52), note(1.0, 1.1, 55), note(1.5, 0.6, 60),
                             note(2.0, 2.0, 53), note(2.5, 1.5, 57), note(3.0, 1.0, 60)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "F"}});
}

TEST_CASE("an arpeggio held under half of a block chord's length gives two chords", "[chord-grouping]")
{
    const auto events =
        joined({{note(0.0, 2.4, 48), note(0.5, 1.9, 52), note(1.0, 1.4, 55)}, block(2.0, 1.0, {53, 57, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 1.0, "F"}});
}

TEST_CASE("dyads held slightly into the next over a held bass stay apart", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 2.0, 40)}, block(0.0, 1.1, {47, 52}), block(1.0, 1.0, {57, 60})});

    CHECK(detectedNames(events) == std::vector<std::string>{"E5", "Am/E"});
}

TEST_CASE("a chord struck again while it rings gives the chord twice", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 1.1, {48, 52, 55}), block(1.0, 1.0, {48, 52, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.0, "C"}, {1.0, 1.0, "C"}});
}

TEST_CASE("a scale run with slight overlaps stays single notes", "[chord-grouping]")
{
    const std::vector events{note(0.0, 1.1, 60), note(1.0, 1.1, 62), note(2.0, 1.1, 64), note(3.0, 1.1, 65),
                             note(4.0, 1.0, 67)};

    CHECK(detectedSummary(events) ==
          std::vector<Grouped>{{0.0, 1.0, "C"}, {1.0, 1.0, "D"}, {2.0, 1.0, "E"}, {3.0, 1.0, "F"}, {4.0, 1.0, "G"}});
}

TEST_CASE("a triplet scale run with each note overlapping half the next stays single", "[chord-grouping]")
{
    constexpr double kTriplet = 1.0 / 3;
    const std::vector events{note(0.0, 2 * kTriplet, 60), note(kTriplet, 2 * kTriplet, 62),
                             note(2 * kTriplet, 2 * kTriplet, 64), note(1.0, 2 * kTriplet, 65)};

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "D", "E", "F"});
}

TEST_CASE("a fast scale run with slight overlaps stays single notes", "[chord-grouping]")
{
    const std::vector events{note(0.0, 0.15, 60), note(0.125, 0.15, 62), note(0.25, 0.15, 64), note(0.375, 0.15, 65)};

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "D", "E", "F"});
}

TEST_CASE("a melody with slight overlaps over a held bass gives no triads", "[chord-grouping]")
{
    const std::vector events{note(0.0, 4.0, 48), note(0.0, 1.1, 64), note(1.0, 1.1, 65), note(2.0, 1.1, 67),
                             note(3.0, 1.0, 69)};

    CHECK(detectedNames(events) == std::vector<std::string>{"Cno5", "F5/C", "C5", "Amno5/C"});
}

TEST_CASE("a first note that rings under the third joins the arpeggio chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 2.4, 48), note(1.0, 3.0, 52), note(2.0, 2.0, 55)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a strum with staggered note-ons is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 4.0, 40),   note(0.05, 3.95, 45), note(0.1, 3.9, 52),
                             note(0.15, 3.85, 57), note(0.2, 3.8, 61),   note(0.25, 3.75, 64)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "A/E"}});
}

TEST_CASE("a short strum with equally long notes is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 0.2, 40),  note(0.03, 0.2, 47), note(0.06, 0.2, 52),
                             note(0.09, 0.2, 56), note(0.12, 0.2, 62), note(0.15, 0.2, 66)};

    const auto chords = grouped(events);

    REQUIRE(chords.size() == 1);
    CHECK(chords.front().name.text == "E9");
    CHECK(chords.front().notes == std::vector<std::int32_t>{40, 47, 52, 56, 62, 66});
}

TEST_CASE("an arpeggio that lets its notes ring grows into one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 4.0, 48), note(1.0, 3.0, 52), note(2.0, 2.0, 55)};

    const auto groups = groupNotesForComplexDetection(events, {});

    REQUIRE(groups.size() == 1);
    CHECK(groups.front().notes == std::vector{48, 52, 55});
    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a ringing arpeggio keeps a bass note that ends early", "[chord-grouping]")
{
    const std::vector events{note(0.0, 2.5, 48), note(1.0, 6.0, 52), note(2.0, 5.0, 55), note(3.0, 4.0, 60),
                             note(4.0, 3.0, 64)};

    const auto chords = grouped(events);

    REQUIRE(chords.size() == 1);
    CHECK(chords.front().name.text == "C");
    CHECK(chords.front().notes == std::vector<std::int32_t>{48, 52, 55, 60, 64});
}

TEST_CASE("a legato change to a new pitch class starts a new chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 4.0, 48), note(0.0, 4.0, 52), note(0.0, 2.0, 55), note(2.0, 2.0, 57)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/C"}});
}

TEST_CASE("a new note after a repeated one over two held notes gives a new chord", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 4.0, {48, 52}), singleNotes(0.0, 1.0, {55, 55}), {note(2.0, 2.0, 57)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/C"}});
}

TEST_CASE("an octave of a held note joins its chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 4.0, 48), note(0.0, 4.0, 52), note(0.0, 1.0, 55), note(2.0, 2.0, 60)};

    const auto groups = groupNotesForComplexDetection(events, {});

    REQUIRE(groups.size() == 1);
    CHECK(groups.front().notes == std::vector{48, 52, 55, 60});
    CHECK(groups.front().lengthBeats == 4.0);
}

TEST_CASE("an arpeggio with notes that stop before the next is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 0.5, 48), note(1.0, 0.5, 52), note(2.0, 0.5, 55)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.5, "C"}});
}

TEST_CASE("an arpeggio with each note overlapping the next is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 1.5, 48), note(1.0, 1.5, 52), note(2.0, 1.5, 55), note(3.0, 1.0, 60)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("an arpeggio with each note ringing over the next two is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 1.25, 48), note(0.5, 1.25, 52), note(1.0, 1.25, 55),
                             note(1.5, 1.25, 60), note(2.0, 1.25, 64), note(2.5, 1.25, 67)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.75, "C"}});
}

TEST_CASE("an arpeggio with each note ringing over the next three is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 2.0, 48), note(0.5, 2.0, 52), note(1.0, 2.0, 55), note(1.5, 2.0, 60)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.5, "C"}});
}

TEST_CASE("a ringing arpeggio with two notes struck together is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 1.75, 48), note(0.5, 1.75, 52), note(1.0, 1.75, 55), note(1.0, 1.75, 60),
                             note(1.5, 1.75, 64)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.25, "C"}});
}

TEST_CASE("a ringing arpeggio that starts with two notes struck together is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 1.25, 45), note(0.0, 1.25, 52), note(0.5, 1.25, 57), note(1.0, 1.25, 60)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.25, "Am"}});
}

TEST_CASE("a ringing arpeggio with a chord struck twice in it is one chord", "[chord-grouping]")
{
    const std::vector arpeggio{note(0.5, 1.75, 60), note(1.0, 1.75, 64), note(1.5, 1.75, 67)};
    const std::vector<Grouped> oneChord{{0.0, 3.75, "C"}};

    CHECK(detectedSummary(joined({block(0.0, 1.75, {48, 64, 67}), arpeggio, block(2.0, 1.75, {48, 64, 67})})) ==
          oneChord);
    CHECK(detectedSummary(joined({strum(0.0, 1.75, {48, 64, 67}), arpeggio, strum(2.0, 1.75, {48, 64, 67})})) ==
          oneChord);
}

TEST_CASE("a seventh arpeggio that rings on after its bass note ends is one chord", "[chord-grouping]")
{
    const std::vector arpeggio{note(0.0, 2.5, 45), note(0.5, 2.5, 48), note(1.0, 2.5, 52), note(1.5, 2.5, 55)};
    const std::vector arpeggioWithDyad{note(0.0, 1.5, 45), note(0.5, 1.5, 48), note(0.5, 1.5, 52), note(1.0, 1.5, 55)};
    const auto arpeggioFromOctave = joined({{note(0.0, 2.5, 33)}, arpeggio});

    CHECK(detectedSummary(arpeggio) == std::vector<Grouped>{{0.0, 4.0, "Am7"}});
    CHECK(detectedSummary(arpeggioWithDyad) == std::vector<Grouped>{{0.0, 2.5, "Am7"}});
    CHECK(detectedSummary(arpeggioFromOctave) == std::vector<Grouped>{{0.0, 4.0, "Am7"}});
}

TEST_CASE("a ringing seventh arpeggio that repeats a note that ended is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 2.0, 48), note(0.5, 2.0, 52), note(1.0, 2.0, 55), note(1.5, 2.0, 59),
                             note(2.0, 2.0, 60)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Cmaj7"}});
}

TEST_CASE("a ringing arpeggio that strikes notes again is one chord", "[chord-grouping]")
{
    const auto events = ringingArpeggio(0.0, kArpeggioWithRepeatedNotes);

    const auto groups = groupNotesForComplexDetection(events, {});

    REQUIRE(groups.size() == 1);
    CHECK(groups.front().lengthBeats == 4.0);
    CHECK(groups.front().notes == std::vector{54, 55, 58, 64, 66});
    CHECK(groupNotesForComplexDetection(ringingArpeggio(0.0, {52, 64, 55, 56, 55, 64, 52, 64}), {}).size() == 1);
}

TEST_CASE("a ringing arpeggio that strikes a note again before a new one is one chord", "[chord-grouping]")
{
    CHECK(groupNotesForComplexDetection(ringingArpeggio(0.0, {54, 55, 54, 58, 64, 66}), {}).size() == 1);
    CHECK(groupNotesForComplexDetection(ringingArpeggio(0.0, {54, 55, 64, 55, 58, 55, 66}), {}).size() == 1);
    CHECK(groupNotesForComplexDetection(ringingArpeggio(0.0, {54, 64, 55, 56, 55, 56, 66}), {}).size() == 1);
}

TEST_CASE("a ringing arpeggio that starts with a repeated note is one chord", "[chord-grouping]")
{
    CHECK(groupNotesForComplexDetection(ringingArpeggio(0.0, {54, 54, 55, 58, 64, 55, 54, 66}), {}).size() == 1);
    CHECK(groupNotesForComplexDetection(ringingArpeggio(0.0, {54, 54, 54, 55, 64}), {}).size() == 1);
}

TEST_CASE("a note struck several times on its own gives single notes", "[chord-grouping]")
{
    const std::vector heldNote{note(0.0, 4.0, 52)};
    const std::vector<std::string> singleNoteEachTime{"E", "E", "E"};

    CHECK(detectedNames(ringingArpeggio(0.0, {52, 52, 52})) == singleNoteEachTime);
    CHECK(detectedNames(joined({heldNote, singleNotes(0.0, 1.0, {52, 52, 52})})) == singleNoteEachTime);
}

TEST_CASE("a repeated bass note stays out of the next bar's arpeggio", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 1.0, {40, 40, 40, 40}), ringingArpeggio(4.0, {40, 47, 52, 55})});

    CHECK(detectedSummary(events) ==
          std::vector<Grouped>{{0.0, 1.0, "E"}, {1.0, 1.0, "E"}, {2.0, 1.0, "E"}, {3.0, 1.0, "E"}, {4.0, 4.0, "Em"}});
}

TEST_CASE("notes repeated over a bass held for two bars give a chord in each bar", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 8.0, 40)};
    const auto repeatedThird = singleNotes(0.0, 1.0, {55, 55, 55, 55, 55, 55, 55, 55});
    const auto repeatedFifth = singleNotes(0.0, 1.0, {59, 59, 59, 59, 59, 59, 59, 59});

    CHECK(detectedSummary(joined({bass, repeatedThird})) ==
          std::vector<Grouped>{{0.0, 4.0, "Emno5"}, {4.0, 4.0, "Emno5"}});
    CHECK(detectedSummary(joined({bass, repeatedThird, repeatedFifth})) ==
          std::vector<Grouped>{{0.0, 4.0, "Em"}, {4.0, 4.0, "Em"}});
}

TEST_CASE("a note repeated over a bass note from the previous bar is one chord", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 8.0, 40)};

    CHECK(detectedSummary(joined({bass, singleNotes(4.0, 1.0, {55, 55, 55, 55})})) ==
          std::vector<Grouped>{{0.0, 8.0, "Emno5"}});
}

TEST_CASE("a ringing arpeggio over a bass note from the previous bar is one chord", "[chord-grouping]")
{
    const std::vector pickupBass{note(3.5, 4.5, 42)};

    const auto groups =
        groupNotesForComplexDetection(joined({pickupBass, ringingArpeggio(4.0, kArpeggioWithRepeatedNotes)}), {});

    REQUIRE(groups.size() == 1);
    CHECK(groups.front().startBeats == 3.5);
    CHECK(groups.front().notes == std::vector{42, 54, 55, 58, 64, 66});
}

TEST_CASE("arpeggios that ring over the bar line give one chord per bar", "[chord-grouping]")
{
    const auto events = ringingArpeggio(0.0, {50, 57, 62, 64, 62, 57, 62, 57, 50, 57, 62, 67, 62, 57, 62, 57});

    const auto groups = groupNotesForComplexDetection(events, {});

    REQUIRE(groups.size() == 2);
    CHECK(groups.front().lengthBeats == 4.0);
    CHECK(groups.back().startBeats == 4.0);
    CHECK(groups.back().lengthBeats == 4.0);
}

TEST_CASE("a power chord struck again gives the chord twice", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 1.0, {40, 47}), block(1.0, 1.0, {40, 47})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.0, "E5"}, {1.0, 1.0, "E5"}});
}

TEST_CASE("a ringing arpeggio that repeats a note along with a new one is one chord", "[chord-grouping]")
{
    const auto events = joined({ringingArpeggio(0.0, {54, 55, 64, 55, 66}), {note(1.5, 2.5, 58)}});

    CHECK(groupNotesForComplexDetection(events, {}).size() == 1);
}

TEST_CASE("a ringing bar played four times gives one chord per bar", "[chord-grouping]")
{
    const auto groups = groupNotesForComplexDetection(
        joined({ringingArpeggio(0.0, kArpeggioWithRepeatedNotes), ringingArpeggio(4.0, kArpeggioWithRepeatedNotes),
                ringingArpeggio(8.0, kArpeggioWithRepeatedNotes), ringingArpeggio(12.0, kArpeggioWithRepeatedNotes)}),
        {});

    REQUIRE(groups.size() == 4);
    for (const auto& group : groups)
    {
        CHECK(group.lengthBeats == 4.0);
        CHECK(group.notes == std::vector{54, 55, 58, 64, 66});
    }
}

TEST_CASE("chords stay on the bar lines after a bar where a note ends early", "[chord-grouping]")
{
    const double firstNoteStart = GENERATE(0.0, 0.01);
    auto events = ringingArpeggio(firstNoteStart, {54, 66, 55, 64, 58, 55, 64, 54, 54, 66, 55, 64,
                                                   58, 55, 64, 54, 54, 66, 55, 64, 58, 55, 64, 54});
    events[2].durationBeats = 1.0;

    const auto groups = groupNotesForComplexDetection(events, {});

    REQUIRE(groups.size() == 4);
    CHECK(groups[2].startBeats == firstNoteStart + 4.0);
    CHECK(groups[3].startBeats == firstNoteStart + 8.0);
}

TEST_CASE("a slightly early first note belongs to the bar it leads into", "[chord-grouping]")
{
    const double earlyStart = GENERATE(3.98, 3.9, 3.88);
    auto arpeggios = joined({singleNotes(0.0, 0.5, {48, 52, 55, 60, 55, 52, 55, 60}),
                             singleNotes(4.0, 0.5, {43, 50, 55, 59, 55, 50, 55, 59})});
    arpeggios[8].startBeats = earlyStart;
    auto ringingArpeggios =
        joined({ringingArpeggio(0.0, kArpeggioWithRepeatedNotes), ringingArpeggio(4.0, kArpeggioWithRepeatedNotes)});
    ringingArpeggios[8].startBeats = earlyStart;
    ringingArpeggios[8].durationBeats += 4.0 - earlyStart;

    CHECK(detectedNames(arpeggios) == std::vector<std::string>{"C", "G"});
    const auto groups = groupNotesForComplexDetection(ringingArpeggios, {});
    REQUIRE(groups.size() == 2);
    CHECK(groups.back().startBeats == earlyStart);
}

TEST_CASE("an arpeggio that repeats its slightly early first note is one chord", "[chord-grouping]")
{
    constexpr double kEarlyOffset = 0.1;
    auto arpeggio = ringingArpeggio(4.0, {54, 55, 54, 58, 64, 66});
    arpeggio.front().startBeats -= kEarlyOffset;
    arpeggio.front().durationBeats += kEarlyOffset;

    CHECK(groupNotesForComplexDetection(joined({{note(3.5, 4.5, 42)}, arpeggio}), {}).size() == 1);
}

TEST_CASE("bars of fast evenly timed notes give one chord per bar", "[chord-grouping]")
{
    const std::int32_t notesPerBar = GENERATE(24, 32);
    const double noteLength = 4.0 / notesPerBar;
    constexpr std::array kCMajor{48, 52, 55};
    constexpr std::array kGMajor{43, 47, 50};
    std::vector<NoteEvent> events;
    for (std::int32_t index = 0; index < 2 * notesPerBar; ++index)
    {
        const auto& triad = index < notesPerBar ? kCMajor : kGMajor;
        events.push_back(note(index * noteLength, noteLength, triad[index % triad.size()]));
    }

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "G"});
}

TEST_CASE("the last sixteenth note of a bar stays in the chord of that bar", "[chord-grouping]")
{
    const auto events =
        joined({singleNotes(0.0, 1.0, {48, 52, 55}), {note(3.75, 0.25, 67)}, singleNotes(4.0, 1.0, {45, 48, 52, 57})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "Am"});
}

TEST_CASE("a ringing arpeggio doubled on two tracks is one chord", "[chord-grouping]")
{
    const auto events = ringingArpeggio(0.0, kArpeggioWithRepeatedNotes);

    CHECK(groupNotesForComplexDetection(joined({events, events}), {}).size() == 1);
}

TEST_CASE("a ringing arpeggio splits if the gap before a repeated note is too long", "[chord-grouping]")
{
    constexpr double kLongestGap = 0.08;
    constexpr double kTooLongGap = 0.1;

    CHECK(groupNotesForComplexDetection(ringingArpeggio(0.0, kArpeggioWithRepeatedNotes, kLongestGap), {}).size() == 1);
    CHECK(groupNotesForComplexDetection(ringingArpeggio(0.0, kArpeggioWithRepeatedNotes, kTooLongGap), {}).size() > 1);
}

TEST_CASE("a short note struck again and left ringing starts a new chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 0.4, 56), note(0.5, 1.5, 56), note(1.0, 1.0, 66)};

    const auto groups = groupNotesForComplexDetection(events, {});

    REQUIRE(groups.size() == 2);
    CHECK(groups.front().notes == std::vector{56});
    CHECK(groups.back().startBeats == 0.5);
    CHECK(groups.back().notes == std::vector{56, 66});
}

TEST_CASE("a note struck again as the bass note ends stays a single note", "[chord-grouping]")
{
    const std::vector events{note(0.0, 1.0, 41), note(0.5, 0.5, 52), note(1.0, 1.5, 52)};

    const auto groups = groupNotesForComplexDetection(events, {});

    REQUIRE(groups.size() == 2);
    CHECK(groups.front().notes == std::vector{41, 52});
    CHECK(groups.back().startBeats == 1.0);
    CHECK(groups.back().notes == std::vector{52});
}

TEST_CASE("a ringing arpeggio with notes that overlap their next strike is one chord", "[chord-grouping]")
{
    constexpr double kOverlap = 0.1;

    CHECK(groupNotesForComplexDetection(ringingArpeggio(0.0, kArpeggioWithRepeatedNotes, -kOverlap), {}).size() == 1);
}

TEST_CASE("a chord change between arpeggios that strike notes again gives two chords", "[chord-grouping]")
{
    const std::vector events{note(0.0, 1.5, 48), note(0.5, 1.5, 52), note(1.0, 1.0, 55), note(1.5, 0.5, 48),
                             note(2.0, 1.5, 53), note(2.5, 1.5, 57), note(3.0, 1.0, 60), note(3.5, 0.5, 53)};
    const auto overHeldBass = joined({{note(0.0, 4.0, 40)},
                                      {note(0.0, 1.0, 55), note(0.5, 1.5, 59), note(1.0, 1.0, 55)},
                                      {note(2.0, 1.0, 57), note(2.5, 1.5, 60), note(3.0, 1.0, 57)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "F"}});
    CHECK(detectedSummary(overHeldBass) == std::vector<Grouped>{{0.0, 2.0, "Em"}, {2.0, 2.0, "Am/E"}});
}

TEST_CASE("a legato melody that returns to a note stays single notes", "[chord-grouping]")
{
    constexpr double kLegatoLength = 0.8;
    const std::vector events{note(0.0, kLegatoLength, 64), note(0.5, kLegatoLength, 62), note(1.0, kLegatoLength, 60),
                             note(1.5, kLegatoLength, 62), note(2.0, kLegatoLength, 64), note(2.5, kLegatoLength, 62),
                             note(3.0, kLegatoLength, 64)};

    CHECK(detectedNames(events) == std::vector<std::string>{"E", "D", "C", "D", "E", "D", "E"});
}

TEST_CASE("a new ringing arpeggio after the bar line gives a new chord", "[chord-grouping]")
{
    constexpr double kRingingLength = 1.25;
    std::vector<NoteEvent> events;
    double start = 0.0;
    for (const std::int32_t midiNote : {48, 52, 55, 60, 64, 60, 55, 52, 52, 48, 57, 60, 64, 60, 57, 52})
    {
        events.push_back(note(start, kRingingLength, midiNote));
        start += 0.5;
    }

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "Am/C"});
}

TEST_CASE("a half note bass joins the arpeggio that rings on above it", "[chord-grouping]")
{
    const std::vector events{note(0.0, 2.0, 48), note(0.5, 3.5, 52), note(1.0, 3.0, 55), note(1.5, 2.5, 60)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a half note bass joins an arpeggio in overlapping quarter notes", "[chord-grouping]")
{
    const std::vector events{note(0.0, 2.0, 48), note(0.5, 1.0, 52), note(1.0, 1.0, 55), note(1.5, 1.0, 60)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.5, "C"}});
}

TEST_CASE("notes one after another over a held bass that make a triad give it", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 2.0, 48), note(2.0, 2.0, 43)},
                                singleNotes(0.5, 0.5, {52, 55, 60}),
                                singleNotes(2.5, 0.5, {50, 55, 59})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "G"}});
}

TEST_CASE("an arpeggio over a bass note struck twice is one chord", "[chord-grouping]")
{
    const auto events =
        joined({singleNotes(0.0, 2.0, {36, 36}), singleNotes(0.5, 0.5, {52, 52}), singleNotes(2.0, 0.5, {64, 55, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a bass note struck again with the last note of a triad joins the chord", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 1.0, {48, 48}), singleNotes(0.0, 0.5, {64, 60, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}});
}

TEST_CASE("an octave of the held bass before the notes of a triad joins it", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)}, singleNotes(0.0, 1.0, {48, 52, 55, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("notes one after another over a held bass that make a seventh chord give it", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 2.0, 45)};
    const std::vector<Grouped> oneChord{{0.0, 2.0, "Am7"}};

    CHECK(detectedSummary(joined({bass, singleNotes(0.5, 0.5, {48, 52, 55})})) == oneChord);
    CHECK(detectedSummary(joined({bass, singleNotes(0.5, 0.5, {48, 55, 52})})) == oneChord);
}

TEST_CASE("a seventh played after the bar line over a held bass stays apart", "[chord-grouping]")
{
    const auto events = joined({{note(2.0, 4.0, 45)}, singleNotes(2.0, 1.0, {48, 52, 55})});

    CHECK(detectedNames(events) == std::vector<std::string>{"Am", "A–G (minor seventh)"});
}

TEST_CASE("dyads over a held bass that make a triad give it", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 48)}, block(0.0, 2.0, {55, 60}), block(2.0, 2.0, {52, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a dyad between single notes over a held bass that make a triad joins them", "[chord-grouping]")
{
    const auto events =
        joined({{note(0.0, 4.0, 45), note(0.0, 1.0, 57)}, block(1.0, 1.0, {52, 69}), {note(2.0, 2.0, 60)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Am"}});
}

TEST_CASE("dyads over a held bass that make a seventh chord stay two chords", "[chord-grouping]")
{
    const auto overA = joined({{note(0.0, 4.0, 45)}, block(0.0, 2.0, {52, 57}), block(2.0, 2.0, {60, 65})});
    const auto overE = joined({{note(0.0, 4.0, 40)}, block(0.0, 2.0, {47, 52}), block(2.0, 2.0, {50, 55})});

    CHECK(detectedSummary(overA) == std::vector<Grouped>{{0.0, 2.0, "A5"}, {2.0, 2.0, "F/A"}});
    CHECK(detectedSummary(overE) == std::vector<Grouped>{{0.0, 2.0, "E5"}, {2.0, 2.0, "Em7no5"}});
}

TEST_CASE("a dyad that makes a triad with a single note over a held bass joins it", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 4.0, 48)};
    const std::vector<Grouped> oneChord{{0.0, 4.0, "F6/C"}};

    CHECK(detectedSummary(joined({bass, {note(1.0, 1.0, 62)}, block(2.0, 2.0, {65, 69})})) == oneChord);
    CHECK(detectedSummary(joined({bass, {note(0.0, 1.0, 62)}, block(1.0, 3.0, {65, 69})})) == oneChord);
    CHECK(detectedSummary(joined({bass, {note(1.0, 1.0, 65)}, block(2.0, 2.0, {57, 62})})) == oneChord);
    CHECK(detectedSummary(joined({bass, {note(1.0, 1.0, 62)}, block(2.0, 2.0, {41, 45})})) ==
          std::vector<Grouped>{{0.0, 4.0, "F6"}});
    CHECK(detectedSummary(joined({bass, singleNotes(1.0, 1.0, {65, 62}), block(3.0, 1.0, {57, 74})})) == oneChord);
}

TEST_CASE("a single note that makes a triad with a dyad over a held bass joins it", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 48)}, block(1.0, 1.0, {65, 69}), {note(2.0, 2.0, 62)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "F6/C"}});
}

TEST_CASE("notes over a held bass that make a triad without the bass note join", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 4.0, 48)};
    const std::vector<Grouped> oneChord{{0.0, 4.0, "Cmaj7sus2"}};

    CHECK(detectedSummary(joined({bass, singleNotes(1.0, 1.0, {62, 67, 71})})) == oneChord);
    CHECK(detectedSummary(joined({bass, {note(0.0, 1.0, 62)}, block(1.0, 3.0, {67, 71})})) == oneChord);
    CHECK(detectedSummary(joined({bass, block(0.0, 1.0, {67, 71}), {note(1.0, 3.0, 62)}})) == oneChord);
}

TEST_CASE("a dyad below a held note joins the single note it makes a triad with", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 60), note(0.0, 1.0, 74)}, block(1.0, 3.0, {55, 59})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Gadd4"}});
}

TEST_CASE("an arpeggio on a triad without the held bass note gives a new chord", "[chord-grouping]")
{
    const auto events = joined(
        {{note(0.0, 4.0, 36)}, singleNotes(0.0, 0.5, {52, 55, 60, 55}), singleNotes(2.0, 0.5, {50, 55, 59, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Cmaj7sus2"}});
}

TEST_CASE("a note a semitone above a held bass stays out of a strummed chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 40)}, strum(0.0, 2.0, {52, 56, 59}), {note(2.0, 2.0, 65)}});

    CHECK(detectedNames(events) == std::vector<std::string>{"E", "E–F (minor second)"});
}

TEST_CASE("a note outside a complete triad over a held bass stays apart", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 4.0, 45)};
    const std::vector minorThird{note(2.0, 2.0, 68)};
    const std::vector<std::string> triadThenMinorThird{"F/A", "A–G# (major seventh)"};

    CHECK(detectedNames(joined({bass, strum(0.0, 2.0, {60, 65, 69}), minorThird})) == triadThenMinorThird);
    CHECK(detectedNames(joined({bass, block(0.0, 2.0, {60, 65}), minorThird})) == triadThenMinorThird);
}

TEST_CASE("notes after a complete triad over a held bass do not join as another triad", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 45)}, strum(0.0, 2.0, {60, 65, 69}), singleNotes(2.0, 1.0, {68, 72})});

    CHECK(detectedNames(events).front() == "F/A");
}

TEST_CASE("notes that first make an augmented or diminished triad with the bass join", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 4.0, 48)};

    CHECK(detectedSummary(joined({bass, singleNotes(1.0, 1.0, {64, 68, 71})})) ==
          std::vector<Grouped>{{0.0, 4.0, "Cmaj7#5"}});
    CHECK(detectedSummary(joined({bass, singleNotes(1.0, 1.0, {66, 69, 73})})) ==
          std::vector<Grouped>{{0.0, 4.0, "F#madd#11/B#"}});
}

TEST_CASE("a note outside a triad over a bass held from the second beat stays apart", "[chord-grouping]")
{
    const auto events =
        joined({{note(0.0, 1.0, 64), note(1.0, 3.0, 48), note(1.0, 1.0, 55)}, singleNotes(2.0, 1.0, {64, 63})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.0, "C"}, {3.0, 1.0, "Cmno5"}});
}

TEST_CASE("a dyad that makes a triad with a note of another dyad gives a new chord", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 4.0, 48)};

    CHECK(detectedNames(joined({bass, block(0.0, 2.0, {62, 69}), block(2.0, 2.0, {65, 69})})) ==
          std::vector<std::string>{"D7no3/C", "F/C"});
    CHECK(detectedNames(joined({bass, block(0.0, 2.0, {65, 69}), block(2.0, 2.0, {62, 69})})) ==
          std::vector<std::string>{"F/C", "D7no3/C"});
    CHECK(detectedNames(joined({bass, block(0.0, 1.0, {62, 69}), {note(1.0, 1.0, 62)}, block(2.0, 2.0, {65, 69})})) ==
          std::vector<std::string>{"D7no3/C", "F/C"});
}

TEST_CASE("a dyad that makes a triad with the held bass gives a new chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 48)}, singleNotes(0.0, 1.0, {64, 60}), block(2.0, 2.0, {65, 69})});

    CHECK(detectedNames(events) == std::vector<std::string>{"Cno5", "F/C"});
}

TEST_CASE("a dyad that adds a seventh to an arpeggio over a held bass stays apart", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 48)}, singleNotes(0.0, 1.0, {64, 67}), block(2.0, 2.0, {55, 71})});
    const auto withHigherFifth =
        joined({{note(0.0, 4.0, 48)}, singleNotes(0.0, 1.0, {64, 67}), block(2.0, 2.0, {79, 83})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "Cmaj7no3"});
    CHECK(detectedNames(withHigherFifth) == std::vector<std::string>{"C", "Cmaj7no3"});
}

TEST_CASE("a dyad after the bar line over a held bass gives a new chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 8.0, 48), note(2.0, 2.0, 62)}, block(4.0, 4.0, {65, 69})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C–D (major second)", "F/C"});
}

TEST_CASE("a dyad over a held bass that adds a seventh after the root starts a chord", "[chord-grouping]")
{
    const auto events =
        joined({{note(0.0, 4.0, 45)}, block(0.0, 2.0, {48, 52}), {note(2.0, 2.0, 57), note(2.03, 1.97, 67)}});

    CHECK(detectedNames(events) == std::vector<std::string>{"Am", "A–G (minor seventh)"});
}

TEST_CASE("a single note over a held bass that adds a seventh to a dyad joins it", "[chord-grouping]")
{
    const std::vector<Grouped> oneChord{{0.0, 4.0, "Am7"}};
    const auto bassAndDyad = joined({{note(0.0, 4.0, 45)}, block(0.0, 2.0, {48, 52})});

    CHECK(detectedSummary(joined({bassAndDyad, {note(2.0, 2.0, 55)}})) == oneChord);
    CHECK(detectedSummary(joined({bassAndDyad, {note(2.0, 2.0, 55), note(2.0, 2.0, 55)}})) == oneChord);
}

TEST_CASE("a bass note doubled on two tracks is held until the longer one ends", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 1.0, 45), note(0.0, 4.0, 45)};
    const auto events = joined({bass, block(1.0, 1.0, {60, 64}), {note(2.0, 2.0, 67)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Am7"}});
}

TEST_CASE("a dyad over a held bass that repeats seventh chord notes stays in the chord", "[chord-grouping]")
{
    const auto afterTriad =
        joined({{note(0.0, 4.0, 45)}, singleNotes(0.0, 1.0, {48, 52, 55}), block(3.0, 1.0, {48, 52})});
    const auto afterDyad =
        joined({{note(0.0, 4.0, 36), note(0.0, 1.0, 52)}, block(1.0, 1.0, {55, 59}), block(2.0, 2.0, {52, 55})});

    CHECK(detectedSummary(afterTriad) == std::vector<Grouped>{{0.0, 4.0, "Am7"}});
    CHECK(detectedSummary(afterDyad) == std::vector<Grouped>{{0.0, 4.0, "Cmaj7"}});
}

TEST_CASE("a dyad over a held bass with a note outside the chord gives a new chord", "[chord-grouping]")
{
    const auto events =
        joined({{note(0.0, 4.0, 45)}, block(0.0, 2.0, {52, 57}), {note(2.0, 2.0, 60), note(2.03, 1.97, 62)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "A5"}, {2.0, 2.0, "D7no3/A"}});
}

TEST_CASE("a strum over a held bass that adds a seventh gives a new chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 33)}, strum(0.0, 2.0, {57, 60, 64}), strum(2.0, 2.0, {55, 60, 64})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "Am"}, {2.0, 2.0, "Am7"}});
}

TEST_CASE("a sixth after a strum over a held bass joins the chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)}, strum(0.0, 2.0, {52, 55, 60}), {note(2.0, 2.0, 69)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C6"}});
}

TEST_CASE("two triad arpeggios over a held bass stay two chords", "[chord-grouping]")
{
    const auto events = joined(
        {{note(0.0, 4.0, 36)}, singleNotes(0.0, 0.5, {52, 55, 60, 55}), singleNotes(2.0, 0.5, {57, 60, 64, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/C"}});
}

TEST_CASE("arpeggios with slight overlaps over a held bass stay two chords", "[chord-grouping]")
{
    const std::vector events{note(0.0, 4.0, 36), note(0.0, 0.6, 52), note(0.5, 0.6, 55),
                             note(1.0, 0.6, 60), note(1.5, 0.6, 55), note(2.0, 0.6, 57),
                             note(2.5, 0.6, 60), note(3.0, 0.6, 64), note(3.5, 0.5, 60)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/C"}});
}

TEST_CASE("octaves over a held bass that make two triads stay two chords", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)},
                                block(0.0, 0.5, {52, 64}),
                                block(0.5, 0.5, {55, 67}),
                                block(1.0, 1.0, {52, 64}),
                                block(2.0, 1.0, {57, 69}),
                                block(3.0, 1.0, {52, 64})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/C"}});
}

TEST_CASE("dyads that alternate between two triads over a held bass stay apart", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)},
                                block(0.0, 1.0, {52, 55}),
                                block(1.0, 1.0, {57, 64}),
                                block(2.0, 1.0, {52, 55}),
                                block(3.0, 1.0, {57, 64})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "Am/C", "C", "Am/C"});
}

TEST_CASE("a sixth between the notes of a triad over a held bass joins the chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)}, singleNotes(0.0, 0.5, {52, 55, 57, 64, 55, 52})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C6"});
}

TEST_CASE("a melody moving by step over a held bass gives no triads", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 48)}, singleNotes(0.0, 1.0, {64, 65, 67, 69})});

    CHECK(detectedNames(events) == std::vector<std::string>{"Cno5", "F5/C", "C5", "Amno5/C"});
}

TEST_CASE("a new arpeggio after the bar line over a held bass gives a new chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 8.0, 36)},
                                singleNotes(0.0, 0.5, {52, 55, 60, 55, 52, 55, 60, 55}),
                                singleNotes(4.0, 0.5, {64, 60, 57, 60, 64, 60, 57, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}, {4.0, 4.0, "Am/C"}});
}

TEST_CASE("an arpeggio repeated over a held bass gives a chord in each bar", "[chord-grouping]")
{
    const std::vector bass{note(0.0, 8.0, 36)};
    const auto firstBar = singleNotes(0.0, 0.5, {52, 55, 60, 55, 52, 55, 60, 55});
    const std::vector<Grouped> chordInEachBar{{0.0, 4.0, "C"}, {4.0, 4.0, "C"}};

    CHECK(detectedSummary(joined({bass, firstBar, singleNotes(4.0, 0.5, {52, 55, 60, 55, 52, 55, 60, 55})})) ==
          chordInEachBar);
    CHECK(detectedSummary(joined({bass, firstBar, singleNotes(4.0, 0.5, {55, 52, 55, 60, 55, 52, 55, 60})})) ==
          chordInEachBar);
    CHECK(detectedSummary(joined({bass, firstBar, singleNotes(4.0, 0.5, {60, 55, 52, 55, 60, 55, 52, 55})})) ==
          chordInEachBar);
}

TEST_CASE("a chord note repeated after the bar line over two held notes starts a chord", "[chord-grouping]")
{
    const auto events =
        joined({{note(0.0, 8.0, 36), note(0.0, 8.0, 43)}, singleNotes(0.0, 2.0, {52, 60}), {note(4.0, 4.0, 52)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}, {4.0, 4.0, "C"}});
}

TEST_CASE("an octave of one of two held notes after the bar line stays in the chord", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 8.0, {36, 43}), singleNotes(0.0, 2.0, {52, 60}), {note(4.0, 4.0, 55)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 8.0, "C"}});
}

TEST_CASE("an octave of the held bass after the bar line starts a chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 8.0, 36)}, singleNotes(0.0, 2.0, {52, 55}), {note(4.0, 4.0, 48)}});
    const std::vector<Grouped> chordInEachBar{{0.0, 4.0, "C"}, {4.0, 4.0, "C octave"}};

    CHECK(detectedSummary(events) == chordInEachBar);
    CHECK(detectedSummary(joined({events, events})) == chordInEachBar);
}

TEST_CASE("a ringing arpeggio that starts on the last beat of a bar is one chord", "[chord-grouping]")
{
    const std::vector events{note(3.0, 5.0, 48), note(4.0, 4.0, 52), note(5.0, 3.0, 55)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{3.0, 5.0, "C"}});
}

TEST_CASE("a bass line under a held high note gives a chord for each bass note", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 3.0, 67)}, singleNotes(0.0, 1.0, {48, 45, 52})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C5", "A–G (minor seventh)", "Emno5"});
}

TEST_CASE("whole notes over a held bass stay apart", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 8.0, 36)}, singleNotes(0.0, 4.0, {52, 55})});

    CHECK(detectedNames(events) == std::vector<std::string>{"Cno5", "C5"});
}

TEST_CASE("a staccato arpeggio is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 0.125, 48), note(0.5, 0.125, 52), note(1.0, 0.125, 55), note(1.5, 0.125, 60)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.625, "C"}});
}

TEST_CASE("notes one after another that make a sus chord give it", "[chord-grouping]")
{
    CHECK(detectedSummary(singleNotes(0.0, 0.5, {45, 52, 57, 62, 64, 62, 57, 52})) ==
          std::vector<Grouped>{{0.0, 4.0, "Asus4"}});
    CHECK(detectedSummary(singleNotes(0.0, 0.5, {45, 52, 57, 59, 64, 59, 57, 52})) ==
          std::vector<Grouped>{{0.0, 4.0, "Asus2"}});
    CHECK(detectedSummary(singleNotes(0.0, 0.5, {45, 52, 55, 62, 64, 62, 55, 52})) ==
          std::vector<Grouped>{{0.0, 4.0, "A7sus4"}});
}

TEST_CASE("notes one after another over a held bass that make a sus chord give it", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 45)}, singleNotes(0.5, 0.5, {52, 57, 62, 64, 62, 57, 52})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Asus4"}});
}

TEST_CASE("a sus arpeggio that resolves within a bar gives two chords", "[chord-grouping]")
{
    CHECK(detectedSummary(singleNotes(0.0, 0.5, {50, 57, 62, 67, 50, 57, 62, 66})) ==
          std::vector<Grouped>{{0.0, 2.0, "Dsus4"}, {2.0, 2.0, "D"}});
}

TEST_CASE("three different notes that make a sus chord stay single notes", "[chord-grouping]")
{
    CHECK(detectedNames(singleNotes(0.0, 1.0, {36, 43, 38, 43})) == std::vector<std::string>{"C", "G", "D", "G"});
}

TEST_CASE("notes one after another that make a seventh chord give it", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 1.0, {48, 52, 55, 59});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Cmaj7"}});
}

TEST_CASE("an arpeggio with a grace note is one chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 1.0, 48), note(1.0, 0.05, 52), note(1.05, 0.95, 55), note(2.0, 1.0, 59)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.0, "Cmaj7"}});
}

TEST_CASE("a riff on the notes of one chord gives that chord", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {52, 55, 59, 55, 52, 59});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.0, "Em"}});
}

TEST_CASE("a bass line in whole notes stays single notes", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 4.0, {36, 45, 41, 43});

    CHECK(detectedSummary(events) ==
          std::vector<Grouped>{{0.0, 4.0, "C"}, {4.0, 4.0, "A"}, {8.0, 4.0, "F"}, {12.0, 4.0, "G"}});
}

TEST_CASE("a riff crossing a bar line in waltz time gives a chord on each side", "[chord-grouping]")
{
    const auto events = joined({singleNotes(1.5, 0.5, {52, 55, 59}), singleNotes(3.0, 0.25, {52, 55, 59})});
    const theory::Meter threeFour{.changes = {{.startBeats = 0.0, .numerator = 3, .denominator = 4}}};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{1.5, 2.25, "Em"}});
    CHECK(detectedSummary(events, threeFour) == std::vector<Grouped>{{1.5, 1.5, "Em"}, {3.0, 0.75, "Em"}});
}

TEST_CASE("back to back arpeggios give one chord each", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 0.5, {48, 52, 55}), singleNotes(1.5, 0.5, {53, 57, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.5, "C"}, {1.5, 1.5, "F"}});
}

TEST_CASE("an arpeggio after one whose seventh it starts on keeps its notes", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 0.5, {48, 52, 55}), singleNotes(1.5, 0.5, {47, 50, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.5, "C"}, {1.5, 1.5, "G/B"}});
}

TEST_CASE("arpeggios that could share a note split evenly", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 0.5, {48, 52, 55, 60}), singleNotes(2.0, 0.5, {43, 47, 50, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "G"}});
}

TEST_CASE("a note that two arpeggios could share goes to the first", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {48, 52, 55, 60, 53, 57, 60});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 1.5, "F"}});
}

TEST_CASE("two equally long arpeggios that add up to a seventh chord stay two chords", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 0.5, {48, 52, 55, 52}), singleNotes(2.0, 0.5, {45, 48, 52, 48})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am"}});
}

TEST_CASE("a dyad joins an earlier single note it makes a triad with", "[chord-grouping]")
{
    const auto dyadLast = joined({{note(0.0, 1.0, 50)}, block(1.0, 1.0, {53, 57})});
    const auto dyadAfterRest = joined({{note(0.0, 0.5, 50)}, block(2.0, 1.0, {53, 57})});
    const auto dyadAfterTwoNotes = joined({singleNotes(0.0, 1.0, {50, 57}), block(2.0, 1.0, {53, 57})});

    CHECK(detectedSummary(dyadLast) == std::vector<Grouped>{{0.0, 2.0, "Dm"}});
    CHECK(detectedSummary(dyadAfterRest) == std::vector<Grouped>{{0.0, 3.0, "Dm"}});
    CHECK(detectedSummary(dyadAfterTwoNotes) == std::vector<Grouped>{{0.0, 3.0, "Dm"}});
}

TEST_CASE("a dyad joins an earlier single note it makes a diminished triad with", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 1.0, 47)}, block(1.0, 1.0, {50, 53})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "Bdim"}});
}

TEST_CASE("a single note outside the triad that a dyad completes stays apart", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 1.0, {55, 60}), block(2.0, 1.0, {56, 63})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.0, "G"}, {1.0, 2.0, "Ab"}});
}

TEST_CASE("a single note after a dyad with no bass held does not complete a triad", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 1.0, 50)}, block(1.0, 1.0, {50, 53}), {note(2.0, 1.0, 57)}});

    CHECK(detectedNames(events) == std::vector<std::string>{"D", "Dmno5", "A"});
}

TEST_CASE("a new note and one still ringing from the last chord count as a dyad", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 3.0, 52)}, block(0.0, 2.0, {48, 55}), singleNotes(2.0, 1.0, {45, 60})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "A5", "C"});
}

TEST_CASE("an octave that completes a triad with single notes joins them", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 1.0, {55, 60}), block(2.0, 1.0, {40, 64})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.0, "C/E"}});
}

TEST_CASE("notes that repeat a chord's notes with no bass held stay in the chord", "[chord-grouping]")
{
    const auto noteThenDyad = joined({{note(0.0, 1.0, 50)}, block(1.0, 1.0, {65, 69})});
    const std::vector<Grouped> threeBeats{{0.0, 3.0, "Dm"}};

    CHECK(detectedSummary(joined({noteThenDyad, block(2.0, 1.0, {65, 69})})) == threeBeats);
    CHECK(detectedSummary(joined({noteThenDyad, {note(2.0, 1.0, 50)}})) == threeBeats);
    CHECK(detectedSummary(joined({noteThenDyad, {note(2.0, 1.0, 57)}, block(3.0, 1.0, {65, 69})})) ==
          std::vector<Grouped>{{0.0, 4.0, "Dm"}});
}

TEST_CASE("an arpeggio that goes on after its bass note ends is one chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 2.0, 36)}, singleNotes(0.5, 0.5, {52, 55, 60, 64, 60, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.5, "C"}});
}

TEST_CASE("notes struck together that do not complete a triad stay apart", "[chord-grouping]")
{
    const auto addingSeventh = joined({singleNotes(0.0, 1.0, {48, 52, 55}), block(3.0, 1.0, {55, 59})});
    const auto afterBarLine = joined({{note(3.0, 1.0, 50)}, block(4.0, 1.0, {53, 57})});
    const auto afterDyad = joined({block(0.0, 1.0, {50, 57}), block(1.0, 1.0, {53, 57})});
    const auto beforeStrum = joined({{note(0.0, 1.0, 50)}, strum(1.0, 1.0, {50, 53, 57})});

    CHECK(detectedNames(addingSeventh) == std::vector<std::string>{"C", "Gno5"});
    CHECK(detectedNames(afterBarLine) == std::vector<std::string>{"D", "Fno5"});
    CHECK(detectedNames(afterDyad) == std::vector<std::string>{"D5", "Fno5"});
    CHECK(detectedNames(beforeStrum) == std::vector<std::string>{"D", "Dm"});
}

TEST_CASE("a seventh arpeggio played twice in a bar is one chord", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 0.5, {45, 48, 52, 55}), singleNotes(2.0, 0.5, {45, 48, 52, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Am7"}});
}

TEST_CASE("a seventh arpeggio with a triad in only one half is one chord", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {45, 48, 52, 57, 55, 52, 55, 52});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Am7"}});
}

TEST_CASE("a triad arpeggio joins the seventh arpeggio that contains it", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 0.5, {48, 52, 55, 60}), singleNotes(2.0, 0.5, {45, 48, 52, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Am7"}});
}

TEST_CASE("a seventh arpeggio with an odd number of notes is one chord", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {45, 48, 52, 55, 52, 48, 55});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.5, "Am7"}});
}

TEST_CASE("back to back seventh arpeggios stay seventh chords", "[chord-grouping]")
{
    const auto events = joined({singleNotes(0.0, 0.5, {48, 52, 55, 59}), singleNotes(2.0, 0.5, {50, 53, 57, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "Cmaj7"}, {2.0, 2.0, "Dm7"}});
}

TEST_CASE("a melody moving by step stays single notes", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 1.0, {64, 62, 60, 62, 64, 64});

    CHECK(detectedSummary(events) ==
          std::vector<Grouped>{
              {0.0, 1.0, "E"}, {1.0, 1.0, "D"}, {2.0, 1.0, "C"}, {3.0, 1.0, "D"}, {4.0, 1.0, "E"}, {5.0, 1.0, "E"}});
}

TEST_CASE("notes that make no triad stay single notes", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 1.0, {40, 47, 52, 47});

    CHECK(detectedSummary(events) ==
          std::vector<Grouped>{{0.0, 1.0, "E"}, {1.0, 1.0, "B"}, {2.0, 1.0, "E"}, {3.0, 1.0, "B"}});
}

TEST_CASE("a note outside the arpeggio's chord stays a single note", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 1.0, {48, 52, 55, 62});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.0, "C"}, {3.0, 1.0, "D"}});
}

TEST_CASE("a note outside the chord before an arpeggio stays a single note", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 1.0, {53, 52, 56, 59});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.0, "F"}, {1.0, 3.0, "E"}});
}

TEST_CASE("a note that could start a chord stays single to leave fewer chords", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {49, 52, 55, 60, 64});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 0.5, "Db"}, {0.5, 2.0, "C/E"}});
}

TEST_CASE("a block chord between single notes keeps them apart", "[chord-grouping]")
{
    const auto events =
        joined({singleNotes(0.0, 0.5, {48, 52}), block(1.0, 1.0, {55, 59, 62}), singleNotes(2.0, 0.5, {62, 55})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "E", "G", "D", "G"});
}

TEST_CASE("a melody over held chords is left out of them", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 4.0, {48, 52, 55}), block(4.0, 4.0, {45, 52, 57, 60}),
                                singleNotes(0.0, 1.0, {76, 74, 72, 74, 72, 71, 69, 71})});
    const auto chords = grouped(events);

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}, {4.0, 4.0, "Am"}});
    CHECK(chords.front().notes == std::vector<std::int32_t>{48, 52, 55});
}

TEST_CASE("a melody over chords struck on every beat is left out of them", "[chord-grouping]")
{
    const auto events =
        joined({block(0.0, 0.9, {48, 52, 55, 60}), block(1.0, 0.9, {48, 52, 55, 60}), strum(2.0, 0.9, {45, 52, 57, 60}),
                strum(3.0, 0.9, {45, 52, 57, 60}), singleNotes(0.0, 0.5, {76, 77, 79, 77, 76, 74, 72, 74})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "C", "Am", "Am"});
}

TEST_CASE("a short top note struck with a power chord stays in the chord", "[chord-grouping]")
{
    const auto d5 = block(0.0, 4.0, {50, 57, 62});
    const auto c5 = block(0.0, 4.0, {48, 55, 60});

    CHECK(detectedSummary(joined({d5, {note(0.0, 1.0, 66), note(1.0, 1.0, 67), note(2.0, 2.0, 66)}})) ==
          std::vector<Grouped>{{0.0, 4.0, "D"}});
    CHECK(detectedSummary(joined({d5, singleNotes(0.0, 2.0, {67, 66})})) == std::vector<Grouped>{{0.0, 4.0, "Dsus4"}});
    CHECK(detectedSummary(joined({c5, singleNotes(0.0, 1.0, {76, 74, 72, 79})})) ==
          std::vector<Grouped>{{0.0, 4.0, "C"}});
    CHECK(detectedSummary(joined({c5, singleNotes(1.0, 1.0, {76, 74, 72})})) == std::vector<Grouped>{{0.0, 4.0, "C5"}});
}

TEST_CASE("a short top note struck with a third and an octave stays in the chord", "[chord-grouping]")
{
    CHECK(detectedNames(joined({block(0.0, 4.0, {48, 52, 60}), {note(0.0, 1.0, 67)}})) ==
          std::vector<std::string>{"C"});
}

TEST_CASE("a short top note struck with octaves stays in the chord", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 4.0, {36, 48, 60}), singleNotes(0.0, 1.0, {64, 62, 67, 64})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Cno5"}});
}

TEST_CASE("a legato melody over a power chord leaves only its first note in the chord", "[chord-grouping]")
{
    const auto d5 = block(0.0, 4.0, {50, 57, 62});
    const auto c5 = block(0.0, 4.0, {48, 55, 60});
    const auto legato = [](std::vector<NoteEvent> melody)
    {
        for (auto& melodyNote : melody)
        {
            melodyNote.durationBeats += 0.25;
        }
        return melody;
    };

    CHECK(detectedSummary(joined({c5, legato(singleNotes(0.0, 1.0, {76, 74, 72, 74}))})) ==
          std::vector<Grouped>{{0.0, 4.0, "C"}});
    CHECK(detectedSummary(joined({c5, legato(singleNotes(0.0, 1.0, {72, 74, 76, 79}))})) ==
          std::vector<Grouped>{{0.0, 4.0, "C5"}});
    CHECK(detectedSummary(joined({d5, legato(singleNotes(0.0, 1.0, {66, 67, 66, 67}))})) ==
          std::vector<Grouped>{{0.0, 4.0, "D"}});
}

TEST_CASE("a melody that doubles the top note of a chord leaves the note in it", "[chord-grouping]")
{
    const auto am7 = block(0.0, 4.0, {45, 48, 52, 55});
    const auto cmaj7 = block(0.0, 4.0, {48, 52, 55, 59});
    const auto cMajor = block(0.0, 4.0, {48, 52, 55});

    CHECK(detectedNames(joined({am7, {note(0.0, 1.0, 55)}})) == std::vector<std::string>{"Am7"});
    CHECK(detectedNames(joined({cmaj7, singleNotes(0.0, 1.0, {59, 60, 62, 60})})) == std::vector<std::string>{"Cmaj7"});
    CHECK(detectedNames(joined({cMajor, {note(0.0, 3.0, 57), note(0.0, 1.0, 57)}})) == std::vector<std::string>{"C6"});
}

TEST_CASE("a melody over a chord with notes released early is left out of it", "[chord-grouping]")
{
    const auto melody = singleNotes(0.0, 0.5, {76, 74, 72, 74, 72, 71, 69, 71});
    const std::vector<Grouped> onlyC{{0.0, 4.0, "C"}};

    for (const std::size_t releasedIndex : {0, 1, 2})
    {
        CAPTURE(releasedIndex);
        auto chord = block(0.0, 4.0, {48, 52, 55});
        chord[releasedIndex].durationBeats = 3.6;
        CHECK(detectedSummary(joined({chord, melody})) == onlyC);
    }
    CHECK(detectedSummary(joined({block(0.0, 4.0, {48, 52}), block(0.0, 3.6, {55, 60}), melody})) == onlyC);
    CHECK(detectedSummary(
              joined({block(0.0, 4.0, {48, 55, 60}), {note(0.0, 1.2, 52)}, singleNotes(0.0, 1.0, {76, 74, 72, 71})})) ==
          onlyC);
}

TEST_CASE("a new top note over two held chord notes changes the chord", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 4.0, {48, 52}), singleNotes(0.0, 2.0, {55, 57})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "Am/C"});
}

TEST_CASE("an arpeggio over one held chord note is a new chord", "[chord-grouping]")
{
    const auto events =
        joined({{note(0.0, 8.0, 48)}, block(0.0, 4.0, {52, 55}), singleNotes(4.0, 1.0, {57, 60, 64, 69})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "Am/C"});
}

TEST_CASE("a legato melody over a held chord is left out of it", "[chord-grouping]")
{
    const std::vector melody{note(0.0, 1.1, 76), note(1.0, 1.1, 74), note(2.0, 1.1, 71), note(3.0, 1.0, 69)};

    CHECK(detectedSummary(joined({block(0.0, 4.0, {48, 52, 55}), melody})) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a melody over a held chord with its own bass is left out of it", "[chord-grouping]")
{
    const auto chord = block(1.0, 3.0, {52, 55, 60});
    const auto melody = singleNotes(2.0, 0.5, {74, 76, 77, 76});

    CHECK(detectedSummary(joined({{note(0.0, 4.0, 36)}, chord, melody})) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a melody over a moving bass is left out of the chords", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 4.0, {52, 55, 60}), singleNotes(0.0, 2.0, {36, 33}),
                                singleNotes(0.0, 0.5, {67, 69, 71, 72, 74, 72, 71, 69})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am7"}});
}

TEST_CASE("a short bass note below a held chord joins it", "[chord-grouping]")
{
    CHECK(detectedNames(joined({block(0.0, 4.0, {52, 55, 60}), {note(1.0, 1.0, 45)}})) ==
          std::vector<std::string>{"Am7"});
}

TEST_CASE("a melody note held into the next chord splits neither chord", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 2.0, {48, 52, 55}), block(2.0, 2.0, {53, 57, 60}), {note(1.5, 1.0, 72)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "F"}});
}

TEST_CASE("a melody note held into a power chord splits neither chord", "[chord-grouping]")
{
    const double firstChordLength = GENERATE(2.0, 2.05);
    const auto events =
        joined({block(0.0, firstChordLength, {48, 52, 55}), block(2.0, 2.0, {57, 64}), {note(1.75, 0.75, 72)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "A5"}});
}

TEST_CASE("a chord released slightly late leaves the next chord complete", "[chord-grouping]")
{
    for (const double lateRelease : {0.02, 0.1, 0.2})
    {
        CAPTURE(lateRelease);
        const auto chord = block(0.0, 4.0 + lateRelease, {48, 52, 55});
        const std::vector ringingNotes{note(4.0, 4.0, 57), note(4.5, 3.5, 60), note(5.0, 3.0, 64)};

        CHECK(detectedSummary(joined({chord, block(4.0, 1.0, {57, 64})})) ==
              std::vector<Grouped>{{0.0, 4.0, "C"}, {4.0, 1.0, "A5"}});
        CHECK(detectedSummary(joined({chord, singleNotes(4.0, 1.0, {57, 60, 64, 69})})) ==
              std::vector<Grouped>{{0.0, 4.0, "C"}, {4.0, 4.0, "Am"}});
        CHECK(detectedSummary(joined({chord, ringingNotes})) ==
              std::vector<Grouped>{{0.0, 4.0, "C"}, {4.0, 4.0, "Am"}});
    }
}

TEST_CASE("a fast melody over short strums is left out of them", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 0.9, {48, 52, 55, 60}), block(1.0, 0.9, {48, 52, 55, 60}),
                                singleNotes(0.0, 0.25, {76, 77, 79, 77, 76, 74, 72, 74})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "C"});
}

TEST_CASE("a note held over most of a chord joins it", "[chord-grouping]")
{
    const auto chord = block(0.0, 4.0, {48, 52, 55});

    CHECK(detectedNames(joined({chord, {note(1.0, 3.0, 57)}})) == std::vector<std::string>{"C6"});
    CHECK(detectedNames(joined({chord, {note(0.0, 4.0, 62)}})) == std::vector<std::string>{"Cadd9"});
}

TEST_CASE("two notes struck together over a chord join it", "[chord-grouping]")
{
    const auto chords = grouped(joined({block(0.0, 4.0, {48, 52, 55}), block(2.0, 1.0, {76, 79})}));

    REQUIRE(chords.size() == 1);
    CHECK(chords.front().notes == std::vector<std::int32_t>{48, 52, 55, 76, 79});
}

TEST_CASE("a melody note is left out when another chord is struck above the held one", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 4.0, {48, 52, 55}), block(2.0, 2.0, {60, 64, 67}), {note(1.5, 1.5, 74)}});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a passing tone in an arpeggio is left out of its chord", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {48, 52, 55, 57, 55, 52, 48, 52});
    const auto chords = grouped(events);

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
    CHECK(chords.front().notes == std::vector<std::int32_t>{48, 52, 55});
    CHECK(detectedSummary(singleNotes(0.0, 1.0, {48, 50, 52, 55})) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a passing tone stays out of the chord before a chord change in a bar", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.25, {48, 52, 53, 52, 55, 52, 48, 52, 53, 57, 60, 65, 60, 57, 53, 57});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "F"}});
}

TEST_CASE("a walk up to the next chord stays in the arpeggio before it", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {43, 47, 50, 55, 50, 47, 45, 47, 48, 52, 55, 60, 55, 52, 48, 48});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "G"}, {4.0, 4.0, "C"}});
}

TEST_CASE("a passing tone at the end of a bar counts in the length of its chord", "[chord-grouping]")
{
    const auto events =
        joined({singleNotes(0.0, 0.5, {48, 52, 55, 48, 55, 52, 48, 50}), block(4.0, 4.0, {52, 55, 59})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}, {4.0, 4.0, "Em"}});
}

TEST_CASE("an arpeggio can start a step from the note before it", "[chord-grouping]")
{
    const auto gBar = singleNotes(0.0, 1.0, {43, 47, 50, 47});
    const auto cBar = singleNotes(0.0, 1.0, {48, 52, 55, 43});

    CHECK(detectedNames(joined({gBar, singleNotes(4.0, 1.0, {48, 50, 52, 55})})) == std::vector<std::string>{"G", "C"});
    CHECK(detectedNames(joined({cBar, singleNotes(4.0, 0.5, {45, 47, 48, 52, 48, 52, 55, 52})})) ==
          std::vector<std::string>{"C/G", "Am7"});
}

TEST_CASE("a passing tone over a held bass is left out of the chord", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 4.0, 36)}, singleNotes(0.0, 0.5, {52, 55, 60, 62, 60, 55, 52, 55})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a scale run stays single notes", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {60, 62, 64, 65, 67, 69, 71, 72});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "D", "E", "F", "G", "A", "B", "C"});
}

TEST_CASE("a line with too many passing tones stays single notes", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {48, 50, 52, 53, 55, 52});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "D", "E", "F", "G", "E"});
}

TEST_CASE("a chord with passing tones ends at the bar line", "[chord-grouping]")
{
    const auto events =
        joined({{note(0.0, 8.0, 36)}, singleNotes(2.0, 0.5, {52, 55, 64, 60, 62, 64, 60, 55, 64, 60, 55, 52})});

    CHECK(detectedSummary(events).front() == Grouped{0.0, 4.0, "C"});
}

TEST_CASE("two notes struck together are not passing tones", "[chord-grouping]")
{
    const auto events = joined(
        {singleNotes(0.0, 0.5, {48, 52, 55}), block(1.5, 0.5, {57, 60}), singleNotes(2.0, 0.5, {55, 52, 48, 52})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "Amno5", "C"});
}

TEST_CASE("a passing tone after a chord change stays out of the second chord", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {48, 52, 55, 45, 48, 50, 52});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "Am"});
}

TEST_CASE("a note that moves by step to only one neighbour stays in the chord", "[chord-grouping]")
{
    CHECK(detectedNames(singleNotes(0.0, 0.5, {48, 52, 55, 57, 52, 48, 52, 55})) == std::vector<std::string>{"C6"});
}

TEST_CASE("a repeated note beside a step stays in the chord", "[chord-grouping]")
{
    CHECK(detectedNames(singleNotes(0.0, 0.5, {48, 52, 55, 57, 57, 55, 52, 48})) == std::vector<std::string>{"C6"});
}

TEST_CASE("a passing tone that rings on joins the chord", "[chord-grouping]")
{
    CHECK(detectedNames(ringingArpeggio(0.0, {48, 52, 55, 57, 55, 52, 48, 52})) == std::vector<std::string>{"C6"});
}

TEST_CASE("single notes with a passing tone after a block chord stay out of it", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 0.5, {48, 52, 55}), singleNotes(0.5, 0.5, {55, 57, 55})});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "G", "A", "G"});
}

TEST_CASE("arpeggios on every beat give one chord per beat", "[chord-grouping]")
{
    const std::vector<Grouped> chords{{0.0, 1.0, "C"}, {1.0, 1.0, "Am"}, {2.0, 1.0, "F"}, {3.0, 1.0, "G"}};
    const auto bass = singleNotes(0.0, 1.0, {36, 33, 29, 31});

    CHECK(detectedSummary(singleNotes(0.0, 0.25, {48, 52, 55, 60, 45, 48, 52, 57, 41, 45, 48, 53, 43, 47, 50, 55})) ==
          chords);
    CHECK(detectedSummary(joined(
              {bass, singleNotes(0.0, 0.25, {48, 52, 55, 60, 45, 48, 52, 57, 41, 45, 48, 53, 43, 47, 50, 55})})) ==
          chords);
}

TEST_CASE("arpeggios on every beat over one held bass give one chord per beat", "[chord-grouping]")
{
    const auto events =
        joined({{note(0.0, 3.0, 36)}, singleNotes(0.0, 0.25, {48, 52, 55, 60, 57, 60, 64, 69, 53, 57, 60, 65})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.0, "C"}, {1.0, 1.0, "Am/C"}, {2.0, 1.0, "F/C"}});
}

TEST_CASE("arpeggios on every beat of a compound meter give one chord per beat", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {48, 52, 55, 45, 48, 52, 41, 45, 48, 43, 47, 50});
    const theory::Meter meter{{{.startBeats = 0.0, .numerator = 12, .denominator = 8}}};

    CHECK(detectedSummary(events, meter) ==
          std::vector<Grouped>{{0.0, 1.5, "C"}, {1.5, 1.5, "Am"}, {3.0, 1.5, "F"}, {4.5, 1.5, "G"}});
}

TEST_CASE("arpeggios played slightly before their beats give one chord per beat", "[chord-grouping]")
{
    const auto events = singleNotes(3.95, 0.25, {48, 52, 55, 60, 45, 48, 52, 57, 41, 45, 48, 53, 43, 47, 50, 55});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "Am", "F", "G"});
}

TEST_CASE("arpeggios on every beat in 6/4 give one chord per beat", "[chord-grouping]")
{
    const auto events = singleNotes(
        0.0, 0.25, {48, 52, 55, 60, 45, 48, 52, 57, 41, 45, 48, 53, 43, 47, 50, 55, 48, 52, 55, 60, 45, 48, 52, 57});
    const theory::Meter meter{{{.startBeats = 0.0, .numerator = 6, .denominator = 4}}};

    CHECK(detectedSummary(events, meter) ==
          std::vector<Grouped>{
              {0.0, 1.0, "C"}, {1.0, 1.0, "Am"}, {2.0, 1.0, "F"}, {3.0, 1.0, "G"}, {4.0, 1.0, "C"}, {5.0, 1.0, "Am"}});
}

TEST_CASE("arpeggios on every beat in 5/8 give one chord per beat", "[chord-grouping]")
{
    const auto events =
        singleNotes(0.0, 0.125, {48, 52, 55, 60, 45, 48, 52, 57, 41, 45, 48, 53, 43, 47, 50, 55, 48, 52, 55, 60});
    const theory::Meter meter{{{.startBeats = 0.0, .numerator = 5, .denominator = 8}}};

    CHECK(detectedSummary(events, meter) ==
          std::vector<Grouped>{{0.0, 0.5, "C"}, {0.5, 0.5, "Am"}, {1.0, 0.5, "F"}, {1.5, 0.5, "G"}, {2.0, 0.5, "C"}});
}

TEST_CASE("arpeggios on every eighth note in 3/8 give one chord per bar", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 1.0 / 6.0, {48, 52, 55, 45, 48, 52, 48, 52, 55});
    const theory::Meter meter{{{.startBeats = 0.0, .numerator = 3, .denominator = 8}}};

    CHECK(detectedSummary(events, meter) == std::vector<Grouped>{{0.0, 1.5, "Am7"}});
}

TEST_CASE("an arpeggio on the same triad on two beats is one chord", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.25, {48, 52, 55, 60, 64, 60, 55, 52, 45, 48, 52, 57, 60, 57, 52, 48});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am"}});
}

TEST_CASE("an arpeggio up and down a seventh chord over two beats is one chord", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {45, 48, 52, 55, 52, 48});
    const theory::Meter meter{{{.startBeats = 0.0, .numerator = 6, .denominator = 8}}};

    CHECK(detectedSummary(events, meter) == std::vector<Grouped>{{0.0, 3.0, "Am7"}});
}

TEST_CASE("an arpeggio up and down a seventh chord twice in a bar is one chord", "[chord-grouping]")
{
    const theory::Meter twelveEight{{{.startBeats = 0.0, .numerator = 12, .denominator = 8}}};

    CHECK(detectedSummary(singleNotes(0.0, 0.5, {48, 52, 55, 59, 55, 52, 48, 52, 55, 59, 55, 52}), twelveEight) ==
          std::vector<Grouped>{{0.0, 6.0, "Cmaj7"}});
    CHECK(detectedSummary(singleNotes(0.0, 0.25, {45, 48, 52, 48, 55, 52, 48, 52, 45, 48, 52, 48, 55, 52, 48, 52})) ==
          std::vector<Grouped>{{0.0, 4.0, "Am7"}});
    CHECK(detectedNames(singleNotes(0.0, 1.0 / 3.0, {48, 52, 55, 58, 55, 52, 48, 52, 55, 58, 55, 52})) ==
          std::vector<std::string>{"C7"});
}

TEST_CASE("an arpeggio up and down a seventh chord every beat and a half is one chord", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.25, {45, 48, 52, 55, 52, 48, 45, 48, 52, 55, 52, 48, 45, 48, 52, 55});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Am7"}});
}

TEST_CASE("triads inside the seventh chord before them join it", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.25, {45, 48, 52, 55, 48, 52, 55, 60, 45, 48, 52, 57, 41, 45, 48, 53});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.0, "Am7"}, {3.0, 1.0, "F"}});
}

TEST_CASE("a seventh chord ends at the first triad outside it", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.25, {45, 48, 52, 55, 41, 45, 48, 53, 45, 48, 52, 57, 41, 45, 48, 53});

    CHECK(detectedSummary(events) ==
          std::vector<Grouped>{{0.0, 1.0, "Am7"}, {1.0, 1.0, "F"}, {2.0, 1.0, "Am"}, {3.0, 1.0, "F"}});
}

TEST_CASE("arpeggios on every beat after an up and down bar give one chord per beat", "[chord-grouping]")
{
    const auto events =
        joined({singleNotes(0.0, 0.25, {45, 48, 52, 48, 55, 52, 48, 52, 45, 48, 52, 48, 55, 52, 48, 52}),
                singleNotes(4.0, 0.25, {48, 52, 55, 60, 45, 48, 52, 57, 48, 52, 55, 60, 41, 45, 48, 53})});

    CHECK(detectedNames(events) == std::vector<std::string>{"Am7", "C", "Am", "C", "F"});
}

TEST_CASE("arpeggios on every beat after a lick give one chord per beat", "[chord-grouping]")
{
    const auto arpeggios = singleNotes(1.0, 0.25, {48, 52, 55, 60, 45, 48, 52, 57, 41, 45, 48, 53});

    CHECK(detectedNames(joined({singleNotes(0.0, 0.25, {62, 64, 67, 69}), arpeggios})) ==
          std::vector<std::string>{"A7sus4/D", "C", "Am", "F"});
}

TEST_CASE("a held note before arpeggios on every beat joins the first one only", "[chord-grouping]")
{
    const auto arpeggios = singleNotes(1.0, 0.25, {48, 52, 55, 60, 45, 48, 52, 57, 41, 45, 48, 53});

    CHECK(detectedNames(joined({{note(0.0, 1.0, 57)}, arpeggios})) == std::vector<std::string>{"C6", "Am", "F"});
}

TEST_CASE("a chord change after a lick with the notes of both triads keeps both chords", "[chord-grouping]")
{
    const auto events =
        joined({singleNotes(0.0, 0.2, {60, 62, 64, 67, 69}), singleNotes(1.0, 0.25, {48, 52, 55, 60, 45, 48, 52, 57})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C6"}, {2.0, 1.0, "Am"}});
}

TEST_CASE("triads played from the top on every beat give one chord per beat", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.25, {72, 67, 64, 67, 69, 64, 60, 64, 65, 60, 57, 60, 67, 62, 59, 62});

    CHECK(detectedSummary(events) ==
          std::vector<Grouped>{{0.0, 1.0, "C/E"}, {1.0, 1.0, "Am/C"}, {2.0, 1.0, "F/A"}, {3.0, 1.0, "G/B"}});
}

TEST_CASE("triads from the top give one chord per beat when one begins higher", "[chord-grouping]")
{
    const auto alternating = singleNotes(0.0, 0.25, {72, 67, 64, 67, 69, 64, 60, 64, 72, 67, 64, 67, 69, 64, 60, 64});
    const auto rising = singleNotes(0.0, 0.25, {65, 60, 57, 60, 69, 64, 60, 64, 72, 67, 64, 67, 76, 71, 67, 71});

    CHECK(detectedNames(alternating) == std::vector<std::string>{"C/E", "Am/C", "C/E", "Am/C"});
    CHECK(detectedNames(rising) == std::vector<std::string>{"F/A", "Am/C", "C/E", "Em/G"});
}

TEST_CASE("a chord change from the top that begins higher keeps both chords", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {67, 64, 60, 69, 64, 60});
    const theory::Meter sixEight{{{.startBeats = 0.0, .numerator = 6, .denominator = 8}}};
    const std::vector<Grouped> chords{{0.0, 1.5, "C"}, {1.5, 1.5, "Am/C"}};

    CHECK(detectedSummary(events, sixEight) == chords);
    CHECK(detectedSummary(events) == chords);
}

TEST_CASE("a chord change played downwards from the top keeps both chords", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {55, 52, 48, 52, 48, 45});
    const theory::Meter sixEight{{{.startBeats = 0.0, .numerator = 6, .denominator = 8}}};
    const std::vector<Grouped> chords{{0.0, 1.5, "C"}, {1.5, 1.5, "Am"}};

    CHECK(detectedSummary(events, sixEight) == chords);
    CHECK(detectedSummary(events) == chords);
}

TEST_CASE("a chord change that begins on the top note before it keeps both chords", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {57, 60, 64, 64, 60, 55});
    const theory::Meter sixEight{{{.startBeats = 0.0, .numerator = 6, .denominator = 8}}};
    const std::vector<Grouped> chords{{0.0, 1.5, "Am"}, {1.5, 1.5, "C/G"}};

    CHECK(detectedSummary(events, sixEight) == chords);
    CHECK(detectedSummary(events) == chords);
}

TEST_CASE("a chord change that carries on upwards keeps both chords", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {48, 52, 55, 57, 60, 64});
    const theory::Meter meter{{{.startBeats = 0.0, .numerator = 6, .denominator = 8}}};

    CHECK(detectedSummary(events, meter) == std::vector<Grouped>{{0.0, 1.5, "C"}, {1.5, 1.5, "Am"}});
}

TEST_CASE("a ringing arpeggio with a triad on each beat is one chord", "[chord-grouping]")
{
    const auto events = ringingArpeggio(0.0, {48, 52, 55, 60, 64, 67, 71, 76}, 0.0, 0.25);

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Cmaj7"}});
}

TEST_CASE("a repeated bar of leaping single notes gives one chord per bar", "[chord-grouping]")
{
    const auto riffAt = [](const double start) { return singleNotes(start, 0.5, kArpeggioWithRepeatedNotes); };
    const auto riff = riffAt(0.0);

    const auto repeated = grouped(joined({riff, riffAt(4.0), riffAt(8.0)}));
    REQUIRE(repeated.size() == 3);
    CHECK(repeated[1].startBeats == 4.0);
    CHECK(repeated[1].lengthBeats == 4.0);
    CHECK(repeated[1].notes == std::vector<std::int32_t>{54, 55, 58, 64, 66});

    CHECK(grouped(riff).size() > 1);
    CHECK(grouped(joined({riff, riffAt(8.0)})).size() > 2);
}

TEST_CASE("a repeated bar with uneven playing gives one chord per bar", "[chord-grouping]")
{
    const std::vector events{note(0.0, 0.9, 40),  note(1.03, 0.9, 43), note(1.98, 0.9, 40), note(3.02, 0.9, 45),
                             note(4.04, 0.9, 40), note(4.97, 0.9, 43), note(6.05, 0.9, 40), note(6.96, 0.9, 45)};

    CHECK(grouped(events).size() == 2);
}

TEST_CASE("bars with the same notes in another rhythm stay single notes", "[chord-grouping]")
{
    const std::vector events{note(0.0, 0.9, 40), note(1.0, 0.9, 43), note(2.0, 0.9, 40), note(3.0, 0.9, 45),
                             note(4.0, 0.4, 40), note(4.5, 0.9, 43), note(5.5, 0.9, 40), note(6.5, 0.9, 45)};

    CHECK(grouped(events).size() == events.size());
}

TEST_CASE("bars with eighth notes and triplets on the same notes stay single notes", "[chord-grouping]")
{
    const auto bar = [](const double barStart, const double firstNoteLength)
    {
        return std::vector{note(barStart, firstNoteLength, 40), note(barStart + firstNoteLength, 0.4, 43),
                           note(barStart + 1.0, 0.9, 40), note(barStart + 2.0, 1.9, 45)};
    };
    const auto events = joined({bar(0.0, 0.5), bar(4.0, 1.0 / 3.0)});

    CHECK(grouped(events).size() == events.size());
}

TEST_CASE("bars with the same notes in another order stay single notes", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 1.0, {40, 43, 40, 45, 40, 45, 40, 43});

    CHECK(grouped(events).size() == events.size());
}

TEST_CASE("a repeated bar with two notes struck together is not one chord", "[chord-grouping]")
{
    const auto bar = [](const double start)
    { return joined({block(start, 1.0, {40, 47}), singleNotes(start + 1.0, 1.0, {43, 40, 45})}); };

    CHECK(detectedNames(joined({bar(0.0), bar(4.0)})) ==
          std::vector<std::string>{"E5", "G", "E", "A", "E5", "G", "E", "A"});
}

TEST_CASE("a repeated bar that mostly moves by step stays single notes", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 1.0, {60, 62, 64, 62, 60, 62, 64, 62});

    CHECK(grouped(events).size() == events.size());
}

TEST_CASE("a repeated bar with as many steps as leaps stays single notes", "[chord-grouping]")
{
    const auto bar = [](const double barStart) { return singleNotes(barStart, 1.0, {60, 62, 67}); };

    CHECK(detectedNames(joined({bar(0.0), bar(4.0)})) == std::vector<std::string>{"C", "D", "G", "C", "D", "G"});
}

TEST_CASE("a repeated bar on one note and its octave stays single notes", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 1.0, {36, 48, 36, 48, 36, 48, 36, 48});

    CHECK(grouped(events).size() == events.size());
}

TEST_CASE("a repeated bar with a chord change keeps both chords", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {48, 52, 55, 60, 57, 60, 64, 69, 48, 52, 55, 60, 57, 60, 64, 69});

    CHECK(detectedNames(events) == std::vector<std::string>{"C", "Am", "C", "Am"});
}

TEST_CASE("a repeated bar keeps its chords when a neighbouring bar is a single note", "[chord-grouping]")
{
    const auto bar = [](const double start) { return singleNotes(start, 0.5, {48, 52, 55, 60, 57, 60, 64, 69}); };

    CHECK(detectedNames(joined({{note(0.0, 4.0, 50)}, bar(4.0), bar(8.0)})) ==
          std::vector<std::string>{"D", "C", "Am", "C", "Am"});
    CHECK(detectedNames(joined({bar(0.0), bar(4.0), {note(8.0, 4.0, 50)}})) ==
          std::vector<std::string>{"C", "Am", "C", "Am", "D"});
}

TEST_CASE("a repeated bar with a chord change and single notes keeps both chords", "[chord-grouping]")
{
    const auto barEndingInSingleNote = [](const double start)
    { return joined({singleNotes(start, 0.25, {48, 52, 55, 60, 57, 60, 64, 69}), {note(start + 3.0, 1.0, 50)}}); };
    const auto barWithSingleNoteAfterEachChord = [](const double start)
    {
        return joined({singleNotes(start, 0.25, {48, 52, 55, 60}),
                       {note(start + 1.0, 1.0, 50)},
                       singleNotes(start + 2.0, 0.25, {57, 60, 64, 69}),
                       {note(start + 3.0, 1.0, 62)}});
    };

    CHECK(detectedNames(joined({barEndingInSingleNote(0.0), barEndingInSingleNote(4.0)})) ==
          std::vector<std::string>{"C", "Am", "D", "C", "Am", "D"});
    CHECK(detectedNames(joined({barWithSingleNoteAfterEachChord(0.0), barWithSingleNoteAfterEachChord(4.0)})) ==
          std::vector<std::string>{"C", "D", "Am", "D", "C", "D", "Am", "D"});
}

TEST_CASE("a repeated bar with a chord change and uneven playing keeps both chords", "[chord-grouping]")
{
    const auto bar = [](const double start, const double earlyBeats)
    {
        return joined(
            {singleNotes(start, 0.25, {48, 52, 55}),
             {note(start + 0.75, 0.25 - earlyBeats, 60), note(start + 1.0 - earlyBeats, 0.25 + earlyBeats, 57)},
             singleNotes(start + 1.25, 0.25, {60, 64, 69}),
             {note(start + 3.0, 1.0, 50)}});
    };
    const std::vector<std::string> expectedNames{"C", "Am", "D", "C", "Am", "D"};

    CHECK(detectedNames(joined({bar(0.0, 0.13), bar(4.0, 0.05)})) == expectedNames);
    CHECK(detectedNames(joined({bar(0.0, 0.05), bar(4.0, 0.13)})) == expectedNames);
}

TEST_CASE("an arpeggio chord keeps every note that was played", "[chord-grouping]")
{
    const auto events = singleNotes(0.0, 0.5, {48, 55, 64, 60, 55});

    const auto chords = grouped(events);

    REQUIRE(chords.size() == 1);
    CHECK(chords.front().notes == std::vector<std::int32_t>{48, 55, 60, 64});
}

TEST_CASE("a gap ends the chord before it", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 1.0, {48, 52, 55}), block(2.0, 1.0, {53, 57, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.0, "C"}, {2.0, 1.0, "F"}});
}

TEST_CASE("note-offs come before note-ons at the same time", "[chord-grouping]")
{
    const std::vector events{note(1.0, 1.0, 48), note(0.0, 1.0, 48)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.0, "C"}, {1.0, 1.0, "C"}});
}

TEST_CASE("a chord change at a tick-derived time is not merged", "[chord-grouping]")
{
    const auto events = joined({block(5.0 / 3, 1.0, {48, 52, 55}), block(8.0 / 3, 1.0, {53, 57, 60})});

    CHECK(detectedSummary(events).size() == 2);
}

TEST_CASE("note-ons at the same time count as one press", "[chord-grouping]")
{
    const std::vector events{note(0.0, 2.0, 48), note(0.0, 2.0, 55), note(0.0, 4.0, 64),
                             note(0.0, 4.0, 72), note(2.0, 2.0, 40), note(2.0, 2.0, 57)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/E"}});
}

TEST_CASE("an overlapping repeat of a note keeps it held until both end", "[chord-grouping]")
{
    const std::vector events{note(0.0, 2.0, 48), note(1.0, 2.0, 48), note(0.0, 3.0, 52), note(0.0, 3.0, 55)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 3.0, "C"}});
}

TEST_CASE("notes without length are skipped", "[chord-grouping]")
{
    const std::vector events{note(0.0, 0.0, 50), note(0.0, 2.0, 48), note(0.0, 2.0, 52), note(0.0, 2.0, 55)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}});
}

TEST_CASE("notes shorter than the time grid are skipped", "[chord-grouping]")
{
    const auto events = joined({{note(0.0, 1e-7, 60)}, block(1.0, 1.0, {48, 52, 55}), block(3.0, 1.0, {53, 57, 60})});

    CHECK(detectedSummary(events) == std::vector<Grouped>{{1.0, 1.0, "C"}, {3.0, 1.0, "F"}});
}

TEST_CASE("grouped chords are named like the same notes in nameNotes", "[chord-grouping]")
{
    const std::vector notes{43, 59, 62, 65};
    const std::vector events = block(0.0, 1.0, {43, 59, 62, 65});

    const auto named = theory::nameNotes(theory::NoteInput::fromMidi(notes), shippedCatalogue(), {}, {});

    REQUIRE(named.has_value());
    CHECK(grouped(events).front().name.text == named->text);
}

TEST_CASE("an empty event list gives no chords", "[chord-grouping]")
{
    CHECK(grouped({}).empty());
}

TEST_CASE("a file's notes and grouped chords detect its key", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 2.0, {57, 60, 64}), block(2.0, 2.0, {53, 57, 60}),
                                block(4.0, 2.0, {48, 52, 55}), block(6.0, 2.0, {55, 59, 62})});

    const auto scales = detectChords(events, {}, DetectionMode::Complex, shippedCatalogue(), {}).scales;

    REQUIRE_FALSE(scales.empty());
    CHECK(theory::formatKey(scales.front().scale) == "A Minor");
}

TEST_CASE("notes skipped by grouping leave the scale search alone", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 2.0, {48, 52, 55}), {note(2.0, 0.0, 61), note(2.0, 1e-7, 66)}});

    const auto scales = detectChords(events, {}, DetectionMode::Complex, shippedCatalogue(), {}).scales;

    REQUIRE_FALSE(scales.empty());
    CHECK((scales.front().matchedNotes | scales.front().otherNotes) == theory::PitchClassSet::of({0, 4, 7}));
}

TEST_CASE("chords are spelled in the detected key", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 2.0, {52, 56, 59}), block(2.0, 2.0, {56, 59, 63}),
                                block(4.0, 2.0, {57, 61, 64}), block(6.0, 2.0, {59, 63, 66})});

    CHECK(detectedSummary(events) ==
          std::vector<Grouped>{{0.0, 2.0, "E"}, {2.0, 2.0, "G#m"}, {4.0, 2.0, "A"}, {6.0, 2.0, "B"}});
}

TEST_CASE("detected chords keep the notes that were played", "[chord-grouping]")
{
    const auto chords = grouped(joined({block(0, 1, {48, 52, 55, 60}), block(1, 1, {43, 59, 62, 67})}));

    REQUIRE(chords.size() == 2);
    CHECK(chords[0].notes == std::vector<std::int32_t>{48, 52, 55, 60});
    CHECK(chords[1].notes == std::vector<std::int32_t>{43, 59, 62, 67});
}

TEST_CASE("simple detection gives one chord for each strum or block chord", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 2.0, {48, 52, 55}), strum(2.0, 2.0, {41, 48, 53, 57, 60, 65})});

    CHECK(simpleDetectionSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "F"}});
}

TEST_CASE("simple detection makes one chord of a slow strum", "[chord-grouping]")
{
    const auto events = strum(0.0, 2.0, {40, 47, 52, 55, 59, 64}, kSlowStrumStep);

    CHECK(simpleDetectionSummary(events) == std::vector<Grouped>{{0.0, 2.0, "Em"}});
}

TEST_CASE("simple detection keeps a strum whole when strings end early", "[chord-grouping]")
{
    const auto strumWithLengths = [](const std::vector<double>& lengths)
    {
        auto events = strum(0.0, 2.0, {40, 47, 52, 55, 59, 64});
        for (auto&& [event, length] : std::views::zip(events, lengths))
        {
            event.durationBeats = length;
        }
        return events;
    };
    const std::vector<std::string> names{"Em"};

    CHECK(detectedNames(strumWithLengths({0.12, 2.0, 2.0, 2.0, 2.0, 2.0}), DetectionMode::Simple) == names);
    CHECK(detectedNames(strumWithLengths({2.0, 2.0, 0.025, 2.0, 2.0, 2.0}), DetectionMode::Simple) == names);
    CHECK(detectedNames(strumWithLengths({0.14, 0.14, 0.14, 0.14, 0.14, 0.14}), DetectionMode::Simple) == names);
}

TEST_CASE("simple detection keeps fast overlapping notes as single notes", "[chord-grouping]")
{
    auto notes = singleNotes(0.0, 0.125, {60, 62, 64, 65});
    for (auto& event : notes)
    {
        event.durationBeats += 0.05;
    }

    CHECK(simpleDetectionSummary(notes).size() == 4);
}

TEST_CASE("simple detection keeps a strum whole when two strings have the same pitch", "[chord-grouping]")
{
    const std::vector events{note(0.0, 2.0, 47), note(0.03, 2.0, 54), note(0.06, 0.03, 59), note(0.09, 2.0, 59),
                             note(0.12, 2.0, 64)};

    CHECK(detectedNames(events, DetectionMode::Simple) == std::vector<std::string>{"Bsus4"});
}

TEST_CASE("simple detection makes a chord of two notes played together", "[chord-grouping]")
{
    CHECK(simpleDetectionSummary(block(0.0, 1.0, {40, 47})) == std::vector<Grouped>{{0.0, 1.0, "E5"}});
}

TEST_CASE("simple detection keeps arpeggio notes as single notes", "[chord-grouping]")
{
    const std::vector<Grouped> expectedSingleNotes{{0.0, 0.5, "C"}, {0.5, 0.5, "E"}, {1.0, 0.5, "G"}};
    const std::vector ringing{note(0.0, 1.5, 48), note(0.5, 1.0, 52), note(1.0, 0.5, 55)};

    CHECK(simpleDetectionSummary(singleNotes(0.0, 0.5, {48, 52, 55})) == expectedSingleNotes);
    CHECK(simpleDetectionSummary(ringing) == expectedSingleNotes);
}

TEST_CASE("simple detection keeps notes over a held chord as single notes", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 4.0, {48, 52, 55}), singleNotes(1.0, 1.0, {69, 71})});

    CHECK(simpleDetectionSummary(events) == std::vector<Grouped>{{0.0, 1.0, "C"}, {1.0, 1.0, "A"}, {2.0, 1.0, "B"}});
}

TEST_CASE("simple detection adds a short high note to the chord played with it", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 4.0, {48, 52, 55}), {note(0.0, 1.0, 74)}});

    CHECK(simpleDetectionSummary(events) == std::vector<Grouped>{{0.0, 4.0, "Cadd9"}});
}

TEST_CASE("simple detection keeps a repeated riff as single notes", "[chord-grouping]")
{
    const auto riff = singleNotes(0.0, 0.5, kArpeggioWithRepeatedNotes);
    const auto repeat = singleNotes(4.0, 0.5, kArpeggioWithRepeatedNotes);

    CHECK(simpleDetectionSummary(joined({riff, repeat})).size() == 2 * kArpeggioWithRepeatedNotes.size());
}

TEST_CASE("simple detection gives the same chords anywhere in the bar", "[chord-grouping]")
{
    const auto eventsAt = [](const double start)
    {
        return joined({block(start, 1.0, {48, 52, 55}), singleNotes(start + 1.0, 0.25, {45, 48, 52, 57}),
                       strum(start + 2.0, 1.0, {43, 47, 50})});
    };
    const std::vector<std::string> names{"C", "A", "C", "E", "A", "G"};
    CHECK(detectedNames(eventsAt(0.0), DetectionMode::Simple) == names);
    CHECK(detectedNames(eventsAt(2.7), DetectionMode::Simple) == names);
}
