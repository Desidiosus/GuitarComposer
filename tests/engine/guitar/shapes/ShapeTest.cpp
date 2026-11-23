// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/Shape.h"

#include "MidiPitches.h"
#include "engine/guitar/instrument/Profile.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string_view>
#include <vector>

using namespace guitarcomposer::guitar;
using namespace testdata;

namespace
{

Tuning tuningOf(const char* text)
{
    return parseTuning(text).value();
}

constexpr std::int32_t kCapoTwo = 2;

} // namespace

TEST_CASE("a shape sounds its strings from the capo up", "[shape]")
{
    const Shape openC{{kMutedString, 3, 2, 0, 1, 0}};
    CHECK(openC.midiNotes(standardTuning(), 0) == std::vector{48, 52, 55, 60, 64});
    CHECK(openC.midiNotes(standardTuning(), 2) == std::vector{50, 54, 57, 62, 66});
    CHECK(openC.soundingCount() == 5);
    CHECK(openC.usesOpenStrings());
    CHECK(openC.lowestFret() == 1);
    CHECK(openC.span() == 3);
}

TEST_CASE("muted strings between sounding strings are counted", "[shape]")
{
    CHECK(Shape{{3, kMutedString, 3, 4, kMutedString, kMutedString}}.innerMutedCount() == 1);
    CHECK(Shape{{kMutedString, kMutedString, 0, 2, 3, 2}}.innerMutedCount() == 0);
    CHECK(Shape{{0, 0, 0, 0, 0, 0}}.span() == 0);
}

TEST_CASE("muted strings above the highest sounding string are counted", "[shape]")
{
    CHECK(Shape{{kMutedString, 2, 4, 4, 3, kMutedString}}.mutedTopCount() == 1);
    CHECK(Shape{{3, 2, 0, 0, kMutedString, kMutedString}}.mutedTopCount() == 2);
    CHECK(Shape{{kMutedString, kMutedString, 0, 2, 3, 2}}.mutedTopCount() == 0);
    CHECK(Shape::muted(6).mutedTopCount() == 0);
}

TEST_CASE("muted strings below the lowest sounding string are counted", "[shape]")
{
    CHECK(Shape{{kMutedString, 3, 5, kMutedString, kMutedString, kMutedString}}.mutedBassCount() == 1);
    CHECK(Shape{{kMutedString, kMutedString, 0, 2, 3, 2}}.mutedBassCount() == 2);
    CHECK(Shape{{0, 2, 2, 1, 0, 0}}.mutedBassCount() == 0);
    CHECK(Shape::muted(6).mutedBassCount() == 0);
}

TEST_CASE("shapes print like tab", "[shape]")
{
    CHECK(formatShape(Shape{{kMutedString, 3, 2, 0, 1, 0}}) == "x32010");
    CHECK(formatShape(Shape{{kMutedString, 10, 12, 12, 12, kMutedString}}) == "x-10-12-12-12-x");
}

TEST_CASE("a movable shape keeps its key anywhere on the neck", "[shape]")
{
    const auto atThird = ShapeKey::of(Shape{{3, 5, 5, 4, 3, 3}}, standardTuning());
    const auto atFifth = ShapeKey::of(Shape{{5, 7, 7, 6, 5, 5}}, standardTuning());
    CHECK(atThird == atFifth);
    CHECK(atThird.movable());
    CHECK(atThird.toString() == "5,5,5,4,5|m|0,2,2,1,0,0");
}

TEST_CASE("an open shape is its own key and differs from its barre form", "[shape]")
{
    const auto openE = ShapeKey::of(Shape{{0, 2, 2, 1, 0, 0}}, standardTuning());
    CHECK_FALSE(openE.movable());
    CHECK(openE != ShapeKey::of(Shape{{1, 3, 3, 2, 1, 1}}, standardTuning()));
    CHECK(openE.toString() == "5,5,5,4,5|o|0,2,2,1,0,0");
}

TEST_CASE("shape keys follow string intervals and not pitches", "[shape]")
{
    const Shape openG{{3, 2, 0, 0, 0, 3}};
    const auto standard = ShapeKey::of(openG, standardTuning());
    CHECK(standard == ShapeKey::of(openG, tuningOf("Eb2 Ab2 Db3 Gb3 Bb3 Eb4")));
    CHECK(standard != ShapeKey::of(openG, tuningOf("D2 A2 D3 G3 B3 E4")));
}

TEST_CASE("a grip that skips the low string matches in drop D", "[shape]")
{
    const Shape dChord{{kMutedString, kMutedString, 0, 2, 3, 2}};
    CHECK(ShapeKey::of(dChord, standardTuning()) == ShapeKey::of(dChord, tuningOf("D2 A2 D3 G3 B3 E4")));
}

TEST_CASE("a grip that uses the low string differs in drop D", "[shape]")
{
    const Shape openE{{0, 2, 2, 1, 0, 0}};
    CHECK(ShapeKey::of(openE, standardTuning()) != ShapeKey::of(openE, tuningOf("D2 A2 D3 G3 B3 E4")));
}

TEST_CASE("shape keys keep string positions", "[shape]")
{
    const auto lowStrings = ShapeKey::of(Shape{{0, 2, 2, kMutedString, kMutedString, kMutedString}}, standardTuning());
    const auto higherStrings =
        ShapeKey::of(Shape{{kMutedString, 0, 2, 2, kMutedString, kMutedString}}, standardTuning());
    CHECK(lowStrings != higherStrings);
}

TEST_CASE("trimmed keys are written as text", "[shape]")
{
    const Shape dChord{{kMutedString, kMutedString, 0, 2, 3, 2}};
    CHECK(ShapeKey::of(dChord, standardTuning()).toString() == "5,4,5|o|x,x,0,2,3,2");
    CHECK(ShapeKey::of(Shape{{0, 2, 2, 1, 0, 0}}, standardTuning()).toString() == "5,5,5,4,5|o|0,2,2,1,0,0");
}

TEST_CASE("a key fits tunings with the same gaps on its strings", "[shape]")
{
    const auto key = ShapeKey::of(Shape{{kMutedString, kMutedString, 0, 2, 3, 2}}, standardTuning());
    CHECK(key.fits(standardTuning()));
    CHECK(key.fits(tuningOf("D2 A2 D3 G3 B3 E4")));
    CHECK_FALSE(key.fits(tuningOf("D2 A2 D3 G3 A3 D4")));
    CHECK_FALSE(key.fits(tuningOf("G4 C4 E4 A4")));
}

TEST_CASE("a key for a shape with other strings than the tuning fits nothing", "[shape]")
{
    const Shape dChord{{kMutedString, kMutedString, 0, 2, 3, 2}};
    const auto ukulele = tuningOf("G4 C4 E4 A4");
    const auto key = ShapeKey::of(dChord, ukulele);
    CHECK_FALSE(key.fits(ukulele));
    CHECK_FALSE(key.fits(standardTuning()));
}

TEST_CASE("shape keys round-trip through text", "[shape]")
{
    const auto key = ShapeKey::of(Shape{{kMutedString, 3, 2, 0, 1, 0}}, standardTuning());
    CHECK(ShapeKey::parse(key.toString()) == key);
    CHECK(ShapeKey::parse("-7,4,5|o|0,0,0,3") == ShapeKey::of(Shape{{0, 0, 0, 3}}, tuningOf("G4 C4 E4 A4")));

    CHECK_FALSE(ShapeKey::parse("").has_value());
    CHECK_FALSE(ShapeKey::parse("5,5,5|q|0,0,0,0").has_value());
    CHECK_FALSE(ShapeKey::parse("5,5|o|0,0,0,0").has_value());
    CHECK_FALSE(ShapeKey::parse("5,5,5|o|0,0,y,0").has_value());
    CHECK_FALSE(ShapeKey::parse("5,5,5|o|0,0,25,0").has_value());
}

TEST_CASE("a clamped profile is always usable", "[shape]")
{
    const Profile profile{.capo = 30,
                          .highestFret = 40,
                          .maxSpan = 1,
                          .maxFingers = 9,
                          .preferences = {.region = FretRegion{.low = 9, .high = 3}}};

    const auto clamped = profile.clamped();
    CHECK(clamped.highestFret == kFretLimit);
    CHECK(clamped.capo == kFretLimit - 1);
    CHECK(clamped.maxSpan == kMinSpan);
    CHECK(clamped.maxFingers == kHandFingers);
    CHECK(clamped.preferences.region == FretRegion{.low = 9, .high = 9 + kMinRegionFrets - 1});
}

TEST_CASE("a clamped region near the last fret keeps its minimum size", "[shape]")
{
    const Profile profile{.preferences = {.region = FretRegion{.low = kFretLimit, .high = kFretLimit}}};

    CHECK(profile.clamped().preferences.region ==
          FretRegion{.low = kFretLimit - kMinRegionFrets + 1, .high = kFretLimit});
}

TEST_CASE("partial shapes may leave more strings unplayed", "[shape]")
{
    Profile profile;
    CHECK(profile.minSoundingStrings() == 4);
    profile.preferences.partialShapes = true;
    CHECK(profile.minSoundingStrings() == 3);
    profile.tuning = tuningOf("G4 C4 E4 A4");
    profile.preferences.partialShapes = false;
    CHECK(profile.minSoundingStrings() == 3);
}

TEST_CASE("a formatted shape parses back to the same shape", "[shape]")
{
    for (const Shape& shape :
         {Shape{{kMutedString, 3, 2, 0, 1, 0}}, Shape{{kMutedString, 10, 12, 12, kMutedString, 10}}})
    {
        CHECK(parseShape(formatShape(shape)) == shape);
    }
}

TEST_CASE("a broken fret string does not parse", "[shape]")
{
    for (const std::string_view text : {"", "x3201?", "x--3", "x-99-1", "x-3-"})
    {
        CHECK_FALSE(parseShape(text).has_value());
    }
}

TEST_CASE("a shape string needs four to eight strings", "[shape]")
{
    for (const std::string_view text : {"12", "000", "000000000"})
    {
        CHECK_FALSE(parseShape(text).has_value());
    }
    CHECK(parseShape("0000") == Shape{{0, 0, 0, 0}});
}

TEST_CASE("a shape plays exactly the notes its frets sound", "[shape]")
{
    const Shape em{{0, 2, 2, 0, 0, 0}};
    const std::vector emNotes{kE2, kB2, kE3, kG3, kB3, kE4};

    CHECK(playsExactly(em, emNotes, standardTuning(), 0));
    CHECK_FALSE(playsExactly(em, emNotes, standardTuning(), kCapoTwo));
    CHECK_FALSE(playsExactly(Shape{{0, 2, 2, 0, 0, 0, 0}}, emNotes, standardTuning(), 0));
}
