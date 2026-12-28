// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Recording.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <vector>

using namespace guitarcomposer::session;
using guitarcomposer::analysis::NoteEvent;
using guitarcomposer::theory::Meter;

namespace
{

NoteEvent note(const double start, const double duration, const std::int32_t midiNote)
{
    return {.startBeats = start, .durationBeats = duration, .note = midiNote};
}

Meter fourFourFrom(const double startBeats)
{
    return {.changes = {{.startBeats = startBeats}}};
}

Meter threeFourFrom(const double startBeats)
{
    return {.changes = {{.startBeats = startBeats, .numerator = 3}}};
}

} // namespace

TEST_CASE("the first take starts the recording at its first bar", "[recording]")
{
    Recording recording;

    appendTake(recording, {.notes = {note(5.0, 1.0, 60), note(6.5, 0.5, 64)}, .meter = threeFourFrom(4.0)});

    CHECK(recording == Recording{.notes = {note(1.0, 1.0, 60), note(2.5, 0.5, 64)}, .meter = threeFourFrom(0.0)});
}

TEST_CASE("a new take starts right after a recording that ends on a bar line", "[recording]")
{
    Recording recording{.notes = {note(0.0, 4.0, 48), note(1.0, 1.0, 60)}, .meter = fourFourFrom(0.0)};

    appendTake(recording, {.notes = {note(10.0, 2.0, 62)}, .meter = fourFourFrom(10.0)});

    CHECK(recording.notes.back() == note(4.0, 2.0, 62));
}

TEST_CASE("a new take starts on the next bar line after a recording that ends mid-bar", "[recording]")
{
    Recording recording{.notes = {note(0.0, 3.5, 48)}, .meter = threeFourFrom(0.0)};

    appendTake(recording, {.notes = {note(10.0, 1.0, 60), note(11.0, 1.0, 64)}, .meter = fourFourFrom(10.0)});

    CHECK(recording.notes == std::vector{note(0.0, 3.5, 48), note(6.0, 1.0, 60), note(7.0, 1.0, 64)});
}

TEST_CASE("each take keeps the time signatures it was played in", "[recording]")
{
    Recording recording{.notes = {note(0.0, 3.0, 48)}, .meter = threeFourFrom(0.0)};

    appendTake(recording,
               {.notes = {note(10.0, 1.0, 60), note(18.0, 1.0, 64)},
                .meter = {.changes = {{.startBeats = 10.0}, {.startBeats = 18.0, .numerator = 6, .denominator = 8}}}});

    CHECK(recording.meter == Meter{.changes = {{.startBeats = 0.0, .numerator = 3},
                                               {.startBeats = 3.0},
                                               {.startBeats = 11.0, .numerator = 6, .denominator = 8}}});
}

TEST_CASE("an empty take leaves the recording as it was", "[recording]")
{
    Recording recording{.notes = {note(0.0, 1.0, 60)}, .meter = fourFourFrom(0.0)};
    const auto before = recording;

    appendTake(recording, {});

    CHECK(recording == before);
}
