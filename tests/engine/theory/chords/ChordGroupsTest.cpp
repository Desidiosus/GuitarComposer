// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/ChordGroups.h"

#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>
#include <initializer_list>
#include <string_view>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

ChordGroupSet groupsOf(const std::string_view id)
{
    const auto* quality = shippedCatalogue().quality(id);
    REQUIRE(quality != nullptr);
    return chordGroupsOf(*quality);
}

ChordGroupSet only(const std::initializer_list<ChordGroup> groups)
{
    ChordGroupSet set;
    for (const auto group : groups)
    {
        set = set.with(group);
    }
    return set;
}

} // namespace

TEST_CASE("major and minor triads are only major and minor", "[chord-groups]")
{
    CHECK(groupsOf("maj") == only({ChordGroup::MajorMinor}));
    CHECK(groupsOf("m") == only({ChordGroup::MajorMinor}));
}

TEST_CASE("a fifth with no third is a power chord", "[chord-groups]")
{
    CHECK(groupsOf("5") == only({ChordGroup::Power}));
}

TEST_CASE("sus chords are suspended", "[chord-groups]")
{
    CHECK(groupsOf("sus2") == only({ChordGroup::Suspended}));
    CHECK(groupsOf("sus4") == only({ChordGroup::Suspended}));
}

TEST_CASE("sixths and add chords are added notes", "[chord-groups]")
{
    CHECK(groupsOf("6") == only({ChordGroup::SixthsAndAdded}));
    CHECK(groupsOf("m6") == only({ChordGroup::SixthsAndAdded}));
    CHECK(groupsOf("add9") == only({ChordGroup::SixthsAndAdded}));
    CHECK(groupsOf("madd9") == only({ChordGroup::SixthsAndAdded}));
    CHECK(groupsOf("add4") == only({ChordGroup::SixthsAndAdded}));
}

TEST_CASE("four-note seventh chords are sevenths", "[chord-groups]")
{
    CHECK(groupsOf("7") == only({ChordGroup::Sevenths}));
    CHECK(groupsOf("maj7") == only({ChordGroup::Sevenths}));
    CHECK(groupsOf("m7") == only({ChordGroup::Sevenths}));
}

TEST_CASE("ninths elevenths and thirteenths are extended", "[chord-groups]")
{
    CHECK(groupsOf("9") == only({ChordGroup::Extended}));
    CHECK(groupsOf("m11") == only({ChordGroup::Extended}));
    CHECK(groupsOf("13") == only({ChordGroup::Extended}));
}

TEST_CASE("diminished and augmented triads share a group", "[chord-groups]")
{
    CHECK(groupsOf("dim") == only({ChordGroup::DiminishedAugmented}));
    CHECK(groupsOf("aug") == only({ChordGroup::DiminishedAugmented}));
}

TEST_CASE("altered notes put a chord in the altered group", "[chord-groups]")
{
    CHECK(groupsOf("7b9") == only({ChordGroup::Altered}));
    CHECK(groupsOf("7s9") == only({ChordGroup::Altered}));
    CHECK(groupsOf("7b5") == only({ChordGroup::Altered, ChordGroup::Sevenths}));
}

TEST_CASE("a chord with two kinds of notes is in both groups", "[chord-groups]")
{
    CHECK(groupsOf("7sus4") == only({ChordGroup::Suspended, ChordGroup::Sevenths}));
    CHECK(groupsOf("m7b5") == only({ChordGroup::DiminishedAugmented, ChordGroup::Sevenths}));
    CHECK(groupsOf("dim7") == only({ChordGroup::DiminishedAugmented, ChordGroup::Sevenths}));
    CHECK(groupsOf("9sus4") == only({ChordGroup::Suspended, ChordGroup::Extended}));
}
