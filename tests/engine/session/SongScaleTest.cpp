// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/SongScale.h"

#include "SessionTestData.h"

#include <array>
#include <catch2/catch_test_macros.hpp>
#include <initializer_list>
#include <string_view>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::session;
using namespace testdata;

namespace
{

Section sectionOf(const std::initializer_list<std::string_view> symbols)
{
    Section section{.id = newSectionId()};
    for (const auto symbol : symbols)
    {
        section.slots.push_back(slot(symbol, kCommonTimeBarBeats));
    }
    return section;
}

Session sessionOf(const std::initializer_list<Section> sections)
{
    return {.scale = std::nullopt, .sections = sections};
}

const theory::Scale kAMinor = key(theory::Letter::A, 0, "aeolian");
const theory::Scale kDDorian = key(theory::Letter::D, 0, "dorian");

} // namespace

TEST_CASE("an empty session has no song scale", "[song-scale]")
{
    CHECK_FALSE(songScale(Session{}, shippedCatalogue()).has_value());
}

TEST_CASE("C F G C detects C major", "[song-scale]")
{
    CHECK(songScale(sessionOf({sectionOf({"C", "F", "G", "C"})}), shippedCatalogue()) == cMajor());
}

TEST_CASE("Am F C G detects A minor", "[song-scale]")
{
    CHECK(songScale(sessionOf({sectionOf({"Am", "F", "C", "G"})}), shippedCatalogue()) == kAMinor);
}

TEST_CASE("detection reads every section", "[song-scale]")
{
    CHECK(songScale(sessionOf({sectionOf({"Am", "F"}), sectionOf({"C", "G"})}), shippedCatalogue()) == kAMinor);
}

TEST_CASE("a minor four reads as harmonic major", "[song-scale]")
{
    const auto cHarmonicMajor = key(theory::Letter::C, 0, "harmonic-major");
    CHECK(songScale(sessionOf({sectionOf({"C", "Fm", "C", "G"})}), shippedCatalogue()) == cHarmonicMajor);
}

TEST_CASE("a flat seven chord reads as mixolydian", "[song-scale]")
{
    const auto cMixolydian = key(theory::Letter::C, 0, "mixolydian");
    CHECK(songScale(sessionOf({sectionOf({"C", "Bb", "F", "C"})}), shippedCatalogue()) == cMixolydian);
}

TEST_CASE("the scale holding the most notes wins over the first chord", "[song-scale]")
{
    const auto gSharpPersian = key(theory::Letter::G, 1, "persian");
    CHECK(songScale(sessionOf({sectionOf({"E", "G", "A", "C"})}), shippedCatalogue()) == gSharpPersian);
}

TEST_CASE("a picked scale wins over the chords", "[song-scale]")
{
    auto session = sessionOf({sectionOf({"C", "F", "G", "C"})});
    session.scale = kDDorian;

    CHECK(songScale(session, shippedCatalogue()) == kDDorian);
}

TEST_CASE("rests are skipped", "[song-scale]")
{
    auto withRest = sectionOf({"C", "F", "G", "C"});
    withRest.slots.insert(withRest.slots.begin() + 1, noChord(kCommonTimeBarBeats));
    CHECK(songScale(sessionOf({withRest}), shippedCatalogue()) == cMajor());

    const auto restsOnly = sessionOf({Section{.slots = {noChord(kCommonTimeBarBeats), noChord(kCommonTimeBarBeats)}}});
    CHECK_FALSE(songScale(restsOnly, shippedCatalogue()).has_value());
}

TEST_CASE("scale input can come from included sections", "[song-scale]")
{
    const auto minor = sectionOf({"Am", "F", "C", "G"});
    const auto major = sectionOf({"C", "F", "G", "C"});
    const auto session = sessionOf({minor, major});
    const std::array included{major.id};

    CHECK(detectedScale(scaleInputOf(chordsIn(session, included), shippedCatalogue()), shippedCatalogue()) == cMajor());
}

TEST_CASE("scale input can come from chords outside the sections", "[song-scale]")
{
    const std::vector chords{chordNamed("Am"), chordNamed("F"), chordNamed("C"), chordNamed("G")};

    CHECK(detectedScale(scaleInputOf(chords, shippedCatalogue()), shippedCatalogue()) == kAMinor);
}
