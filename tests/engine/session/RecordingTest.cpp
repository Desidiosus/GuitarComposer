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

} // namespace

TEST_CASE("the first take starts the recording at its first note", "[recording]")
{
    std::vector<NoteEvent> recording;

    appendTake(recording, std::vector{note(5.0, 1.0, 60), note(6.5, 0.5, 64)}, {});

    CHECK(recording == std::vector{note(0.0, 1.0, 60), note(1.5, 0.5, 64)});
}

TEST_CASE("a new take starts right after a recording that ends on a bar line", "[recording]")
{
    std::vector recording{note(0.0, 4.0, 48), note(1.0, 1.0, 60)};

    appendTake(recording, std::vector{note(10.0, 2.0, 62)}, {});

    CHECK(recording.back() == note(4.0, 2.0, 62));
}

TEST_CASE("a new take starts on the next bar line after a recording that ends mid-bar", "[recording]")
{
    const Meter threeFour{.changes = {{.numerator = 3}}};
    std::vector recording{note(0.0, 3.5, 48)};

    appendTake(recording, std::vector{note(10.0, 1.0, 60), note(11.0, 1.0, 64)}, threeFour);

    CHECK(recording == std::vector{note(0.0, 3.5, 48), note(6.0, 1.0, 60), note(7.0, 1.0, 64)});
}

TEST_CASE("an empty take leaves the recording as it was", "[recording]")
{
    std::vector recording{note(0.0, 1.0, 60)};

    appendTake(recording, {}, {});

    CHECK(recording == std::vector{note(0.0, 1.0, 60)});
}
