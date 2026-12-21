// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/analysis/ChordGrouping.h"

#include "TestHelpers.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/scales/ScaleFinder.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

using namespace guitarcomposer::analysis;
namespace theory = guitarcomposer::theory;
using testdata::shippedCatalogue;

namespace
{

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

std::vector<NoteEvent> strum(const double start, const double duration, const std::initializer_list<std::int32_t> notes)
{
    constexpr double kStrumStep = 0.03;
    std::vector<NoteEvent> events;
    double offset = 0.0;
    for (const std::int32_t midiNote : notes)
    {
        events.push_back(note(start + offset, duration - offset, midiNote));
        offset += kStrumStep;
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

std::vector<DetectedChord> grouped(const std::vector<NoteEvent>& events)
{
    return detectChords(events, shippedCatalogue(), {}).chords;
}

std::vector<Grouped> detectedSummary(const std::vector<NoteEvent>& events)
{
    std::vector<Grouped> chords;
    for (const auto& [startBeats, lengthBeats, name, notes] : grouped(events))
    {
        chords.push_back({.startBeats = startBeats, .lengthBeats = lengthBeats, .name = name.text});
    }
    return chords;
}

std::vector<std::string> detectedNames(const std::vector<NoteEvent>& events)
{
    std::vector<std::string> names;
    for (const auto& chord : grouped(events))
    {
        names.push_back(chord.name.text);
    }
    return names;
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
    const auto events = joined({{note(0.0, 2.0, 40)}, block(0.0, 1.1, {47, 52}), block(1.0, 1.0, {50, 55})});

    CHECK(detectedNames(events) == std::vector<std::string>{"E5", "Em7no5"});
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

    const auto groups = groupNotes(events);

    REQUIRE(groups.size() == 1);
    CHECK(groups.front().notes == std::vector{48, 52, 55});
    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 4.0, "C"}});
}

TEST_CASE("a legato change to a new pitch class starts a new chord", "[chord-grouping]")
{
    const std::vector events{note(0.0, 4.0, 48), note(0.0, 4.0, 52), note(0.0, 2.0, 55), note(2.0, 2.0, 57)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 2.0, "C"}, {2.0, 2.0, "Am/C"}});
}

TEST_CASE("an octave of a held pitch class changes nothing", "[chord-grouping]")
{
    const std::vector events{note(0.0, 4.0, 48), note(0.0, 4.0, 52), note(0.0, 1.0, 55), note(2.0, 2.0, 60)};

    const auto groups = groupNotes(events);

    REQUIRE(groups.size() == 1);
    CHECK(groups.front().notes == std::vector{48, 52, 55});
    CHECK(groups.front().lengthBeats == 4.0);
}

TEST_CASE("arpeggio notes that do not overlap give one-note chords", "[chord-grouping]")
{
    const std::vector events{note(0.0, 1.0, 48), note(1.0, 1.0, 52), note(2.0, 1.0, 55)};

    CHECK(detectedSummary(events) == std::vector<Grouped>{{0.0, 1.0, "C"}, {1.0, 1.0, "E"}, {2.0, 1.0, "G"}});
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

    const auto scales = detectChords(events, shippedCatalogue(), {}).scales;

    REQUIRE_FALSE(scales.empty());
    CHECK(theory::formatKey(scales.front().scale) == "A Minor");
}

TEST_CASE("notes skipped by grouping leave the scale search alone", "[chord-grouping]")
{
    const auto events = joined({block(0.0, 2.0, {48, 52, 55}), {note(2.0, 0.0, 61), note(2.0, 1e-7, 66)}});

    const auto scales = detectChords(events, shippedCatalogue(), {}).scales;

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
