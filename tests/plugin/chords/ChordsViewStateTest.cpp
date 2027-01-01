// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordsViewState.h"

#include "GuitarTestData.h"
#include "MidiPitches.h"
#include "SessionTestData.h"
#include "plugin/state/ProjectStore.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

using namespace guitarcomposer::plugin;
using namespace testdata;
namespace guitar = guitarcomposer::guitar;
namespace progression = guitarcomposer::progression;
namespace session = guitarcomposer::session;
namespace theory = guitarcomposer::theory;

namespace
{

constexpr auto kStep = "Edit";

const guitar::Shape kOpenD{{guitar::kMutedString, guitar::kMutedString, 0, 2, 3, 2}};
const theory::Scale kDDorian = key(theory::Letter::D, 0, "dorian");

struct StateHarness
{
    explicit StateHarness(session::Section section)
    {
        store.editSession(kStep, [&section](session::Session& session)
                          { session.sections.front().slots = std::move(section.slots); });
    }

    [[nodiscard]] ChordsViewState state(const std::optional<ChordsViewState>& previous = std::nullopt) const
    {
        return readChordsViewState(UserSettings{}, store, kCommonTime, {}, previous, shippedCatalogue());
    }
    [[nodiscard]] ChordsViewState stateWithSelectedSlot(const std::optional<std::size_t> slotIndex) const
    {
        return readChordsViewState(UserSettings{}, store, kCommonTime, {.sections = {}, .slotIndex = slotIndex},
                                   std::nullopt, shippedCatalogue());
    }

    ProjectStore store{{.onUpdateNeeded = [] {}, .onSaveNeeded = [] {}}};
};

progression::Chord openD()
{
    return {.midiNotes = {kD3, kA3, kD4, kFSharp4}, .shape = kOpenD, .name = chordOf("D")};
}

session::Section sectionWithSecondSlot(const std::optional<progression::Chord>& chord)
{
    return {.slots = {slot("G", kCommonTimeBarBeats), {.chord = chord, .lengthBeats = kCommonTimeBarBeats}}};
}

ChordsViewState withScale(ChordsViewState state, const theory::Scale& scale)
{
    state.scale = scale;
    return state;
}

} // namespace

TEST_CASE("the song scale is not detected again when only lengths change", "[chords-view-state]")
{
    StateHarness harness(oneBarChords({"C", "F", "G", "C"}));
    REQUIRE(harness.state().scale == cMajor());
    const auto previous = withScale(harness.state(), kDDorian);

    harness.store.editSession(kStep, [](session::Session& session)
                              { session.sections.front().slots.front().lengthBeats = kTwoBars; });

    CHECK(harness.state(previous).scale == kDDorian);
}

TEST_CASE("the song scale is detected again when the chords change", "[chords-view-state]")
{
    StateHarness harness(oneBarChords({"Am", "F"}));
    const auto previous = withScale(harness.state(), kDDorian);

    harness.store.editSession(kStep, [](session::Session& session)
                              { session.sections.front().slots = oneBarChords({"C", "F", "G", "C"}).slots; });

    CHECK(harness.state(previous).scale == cMajor());
}

TEST_CASE("a picked scale is the song scale whatever the chords are", "[chords-view-state]")
{
    StateHarness harness(oneBarChords({"C", "F", "G", "C"}));
    const auto previous = harness.state();

    harness.store.editSession(kStep, [](session::Session& session) { session.scale = kDDorian; });

    CHECK(harness.state(previous).scale == kDDorian);
}

TEST_CASE("the current section is always selected", "[chords-view-state]")
{
    const StateHarness harness(fourChords());
    const auto state = harness.state();

    CHECK(state.selection.sections == std::vector{state.currentSection});
}

TEST_CASE("the selected slot gives its chord and shape", "[chords-view-state]")
{
    const StateHarness harness(sectionWithSecondSlot(openD()));
    const auto state = harness.stateWithSelectedSlot(1);

    REQUIRE(selectedSlotIn(state) != nullptr);
    CHECK(selectedSlotIn(state)->chord == openD());
    CHECK(selectedFretboardChordIn(state) ==
          FretboardChord{.midiNotes = openD().midiNotes, .shape = kOpenD, .problem = std::nullopt});
}

TEST_CASE("the selected chord's shape follows the capo", "[chords-view-state]")
{
    StateHarness harness(sectionWithSecondSlot(openD()));

    harness.store.changeSettings([](ProjectSettings& settings)
                                 { settings.instrument = settings.instrument.withCapo(2); });

    const auto chord = selectedFretboardChordIn(harness.stateWithSelectedSlot(1));
    REQUIRE(chord.has_value());
    CHECK(chord->shape == guitar::Shape{{guitar::kMutedString, 3, guitar::kMutedString, 0, 1, 0}});
}

TEST_CASE("a selected chord that can't be played gives the reason", "[chords-view-state]")
{
    const StateHarness harness(sectionWithSecondSlot(progression::Chord{.midiNotes = {kD2, kA3}}));
    const auto chord = selectedFretboardChordIn(harness.stateWithSelectedSlot(1));

    REQUIRE(chord.has_value());
    CHECK_FALSE(chord->shape.has_value());
    REQUIRE(chord->problem.has_value());
    CHECK(chord->problem->problem == guitar::PlacementProblem::TooLow);
}

TEST_CASE("a selected rest has no notes and no shape", "[chords-view-state]")
{
    const StateHarness harness(sectionWithSecondSlot(std::nullopt));
    const auto state = harness.stateWithSelectedSlot(1);

    CHECK(selectedSlotIn(state) != nullptr);
    CHECK(selectedFretboardChordIn(state) == FretboardChord{});
}

TEST_CASE("no chord is selected without a slot or after its slot is gone", "[chords-view-state]")
{
    const StateHarness harness(sectionWithSecondSlot(openD()));

    for (const auto slotIndex : {std::optional<std::size_t>(), std::optional<std::size_t>(2)})
    {
        const auto state = harness.stateWithSelectedSlot(slotIndex);
        CHECK(selectedSlotIn(state) == nullptr);
        CHECK_FALSE(selectedFretboardChordIn(state).has_value());
    }
}
