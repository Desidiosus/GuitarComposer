// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordsViewState.h"

#include "SessionTestData.h"
#include "plugin/state/ProjectStore.h"

#include <catch2/catch_test_macros.hpp>
#include <optional>
#include <utility>

using namespace guitarcomposer::plugin;
using namespace testdata;
namespace session = guitarcomposer::session;
namespace theory = guitarcomposer::theory;

namespace
{

constexpr auto kStep = "Edit";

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

    ProjectStore store{{.onUpdateNeeded = [] {}, .onSaveNeeded = [] {}}};
};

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
