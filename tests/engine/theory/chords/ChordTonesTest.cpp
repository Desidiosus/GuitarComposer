// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/ChordTones.h"

#include "MidiPitches.h"
#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string_view>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

bool agrees(const std::string_view name, const std::vector<std::int32_t>& midiNotes)
{
    return agreesWithNotes(chordOf(name), midiNotes, shippedCatalogue());
}

} // namespace

TEST_CASE("a name agrees with notes that play its tones over its bass", "[chord-tones]")
{
    CHECK(agrees("C6", {kC3, kE3, kG3, kA3}));
    CHECK(agrees("Am7/C", {kC3, kE3, kG3, kA3}));
}

TEST_CASE("a name may leave out its optional tones", "[chord-tones]")
{
    CHECK(agrees("C7", {kC3, kE3, kBFlat3, kC4}));
}

TEST_CASE("a name disagrees with a note outside the chord", "[chord-tones]")
{
    CHECK_FALSE(agrees("C", {kC3, kE3, kG3, kA3}));
}

TEST_CASE("a name disagrees with notes over another bass", "[chord-tones]")
{
    CHECK_FALSE(agrees("C", {kE3, kG3, kC4}));
    CHECK(agrees("C/E", {kE3, kG3, kC4}));
}

TEST_CASE("a name agrees with notes that leave out its optional root", "[chord-tones]")
{
    CHECK(agrees("Cmaj9", {kE3, kG3, kB3, kD4}));
    CHECK_FALSE(agrees("Cmaj9", {kE3, kG3, kB3, kC4, kD4}));
}

TEST_CASE("a name disagrees with notes missing a required tone", "[chord-tones]")
{
    CHECK_FALSE(agrees("Cmaj7", {kC3, kE3, kG3}));
    CHECK_FALSE(agrees("C", {}));
}
