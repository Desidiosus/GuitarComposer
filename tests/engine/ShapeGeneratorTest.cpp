// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/ShapeGenerator.h"

#include "GuitarTestData.h"
#include "engine/theory/chords/ChordParser.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <limits>
#include <map>
#include <nlohmann/json.hpp>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::guitar;
using namespace testdata;

namespace
{

std::vector<RankedShape> shapesFor(const std::string& symbol, const Profile& profile = {},
                                   const KnownShapes* known = nullptr)
{
    return generateShapes(chordOf(symbol), profile, shippedSources(known));
}

std::size_t rankOf(const std::vector<RankedShape>& shapes, const Shape& shape)
{
    const auto found = std::ranges::find(shapes, shape, &RankedShape::shape);
    return static_cast<std::size_t>(found - shapes.begin());
}

Profile profileIn(const std::string& tuningId)
{
    Profile profile;
    profile.tuning = tuningNamed(tuningId);
    return profile;
}

std::int32_t lowestNote(const RankedShape& ranked, const Profile& profile)
{
    return std::ranges::min(ranked.shape.midiNotes(profile.tuning, profile.capo));
}

std::vector<std::string> omittedTokens(const RankedShape& ranked)
{
    std::vector<std::string> tokens;
    for (const auto& interval : ranked.facts.omitted)
    {
        tokens.push_back(interval.token());
    }
    return tokens;
}

} // namespace

TEST_CASE("open chords come first in standard tuning", "[generator]")
{
    const std::vector<std::pair<std::string, Shape>> openChords{
        {"C", Shape{{kMutedString, 3, 2, 0, 1, 0}}},
        {"G", Shape{{3, 2, 0, 0, 0, 3}}},
        {"D", Shape{{kMutedString, kMutedString, 0, 2, 3, 2}}},
        {"A", Shape{{kMutedString, 0, 2, 2, 2, 0}}},
        {"E", Shape{{0, 2, 2, 1, 0, 0}}},
        {"Am", Shape{{kMutedString, 0, 2, 2, 1, 0}}},
        {"Em", Shape{{0, 2, 2, 0, 0, 0}}},
        {"Dm", Shape{{kMutedString, kMutedString, 0, 2, 3, 1}}}};
    for (const auto& [symbol, shape] : openChords)
    {
        INFO(symbol);
        CHECK(rankOf(shapesFor(symbol), shape) < 2);
    }
}

TEST_CASE("Am7 starts with the open chord that rings the top string", "[generator]")
{
    CHECK(shapesFor("Am7").front().shape == Shape{{kMutedString, 0, 2, 0, 1, 0}});
}

TEST_CASE("chords without open shapes start with their barre shapes", "[generator]")
{
    CHECK(shapesFor("F").front().shape == Shape{{1, 3, 3, 2, 1, 1}});
    CHECK(shapesFor("Bm").front().shape == Shape{{kMutedString, 2, 4, 4, 3, kMutedString}});
}

TEST_CASE("the generator finds the chords-db shapes for their chords", "[generator][chords-db]")
{
    std::ifstream stream(std::string(GUITARCOMPOSER_FIXTURES_DIR) + "/chords-db-guitar.json");
    REQUIRE(stream.good());
    const auto fixture = nlohmann::json::parse(stream);
    const std::set<std::pair<std::string, std::vector<std::int32_t>>> elevenChordsWithoutThird{
        {"D11", {kMutedString, kMutedString, kMutedString, 7, 8, 8}}};

    Profile upToFifteenthFret;
    upToFifteenthFret.highestFret = 15;
    upToFifteenthFret.preferences.partialShapes = true;

    std::map<std::string, std::vector<RankedShape>> shapesBySymbol;
    std::int32_t checked = 0;
    for (const auto& entry : fixture["shapes"])
    {
        const auto symbol = entry["symbol"].get<std::string>();
        const Shape shape{entry["frets"].get<std::vector<std::int32_t>>()};
        const auto chord = chordOf(symbol);
        const auto chordTones = chord.pitchClasses();
        if (const auto notes = shape.midiNotes(standardTuning(), 0);
            !std::ranges::all_of(notes, [&](const std::int32_t note) { return chordTones.contains(note); }) ||
            !fingerShape(shape, kHandFingers) || elevenChordsWithoutThird.contains({symbol, shape.frets}))
        {
            continue;
        }

        ++checked;
        INFO(symbol << " " << formatShape(shape));
        auto [cached, added] = shapesBySymbol.try_emplace(symbol);
        if (added)
        {
            auto everyShape = shippedSources();
            everyShape.limit = std::numeric_limits<std::size_t>::max();
            cached->second = generateShapes(chord, upToFifteenthFret, everyShape);
        }
        CHECK(rankOf(cached->second, shape) < cached->second.size());
    }
    CHECK(checked > 3200);
}

TEST_CASE("a slash chord always has its bass note lowest", "[generator]")
{
    for (const auto& [symbol, bass] : {std::pair{"C/E", 4}, {"G/B", 11}, {"Am/G", 7}, {"D/F#", 6}})
    {
        INFO(symbol);
        const auto shapes = shapesFor(symbol);
        REQUIRE_FALSE(shapes.empty());
        for (const auto& ranked : shapes)
        {
            const Profile profile;
            CHECK(lowestNote(ranked, profile) % theory::kSemitonesPerOctave == bass);
        }
    }
}

TEST_CASE("a root missing from the bass costs rank but stays available", "[generator]")
{
    const auto shapes = shapesFor("C");
    CHECK(rankOf(shapes, Shape{{0, 3, 2, 0, 1, 0}}) < shapes.size());
    CHECK(rankOf(shapes, Shape{{0, 3, 2, 0, 1, 0}}) > rankOf(shapes, Shape{{kMutedString, 3, 2, 0, 1, 0}}));
}

TEST_CASE("only optional tones and the root of larger chords are left out", "[generator]")
{
    for (const auto& ranked : shapesFor("G13"))
    {
        for (const auto& token : omittedTokens(ranked))
        {
            INFO(formatShape(ranked.shape) << " omits " << token);
            CHECK((token == "1" || token == "5" || token == "9"));
        }
    }
    for (const auto& ranked : shapesFor("C"))
    {
        CHECK(ranked.facts.omitted.empty());
    }
    for (const auto& ranked : shapesFor("C7"))
    {
        for (const auto& token : omittedTokens(ranked))
        {
            CHECK((token == "1" || token == "5"));
        }
    }
}

TEST_CASE("power chords may use two strings", "[generator]")
{
    const auto shapes = shapesFor("C5");
    CHECK(rankOf(shapes, Shape{{kMutedString, 3, 5, kMutedString, kMutedString, kMutedString}}) < shapes.size());
}

TEST_CASE("no shape is returned twice and every shape is fingered string by string", "[generator]")
{
    auto everyShape = shippedSources();
    everyShape.limit = std::numeric_limits<std::size_t>::max();
    for (const auto* symbol : {"C", "Cmaj9", "G13", "D/F#"})
    {
        INFO(symbol);
        const auto shapes = generateShapes(chordOf(symbol), Profile{}, everyShape);
        std::set<Shape> distinct;
        for (const auto& ranked : shapes)
        {
            distinct.insert(ranked.shape);
            CHECK(ranked.fingering.fingers.size() == ranked.shape.frets.size());
        }
        CHECK(distinct.size() == shapes.size());
    }
}

TEST_CASE("a lower finger limit keeps shapes that share a finger", "[generator]")
{
    Profile threeFingers;
    threeFingers.maxFingers = 3;
    const auto shapes = shapesFor("C", threeFingers);
    CHECK(rankOf(shapes, Shape{{kMutedString, 3, 5, 5, 5, kMutedString}}) < shapes.size());
    for (const auto& ranked : shapes)
    {
        CHECK(ranked.fingering.fingerCount() <= 3);
    }
}

TEST_CASE("the same chord always gives the same order", "[generator]")
{
    const auto first = shapesFor("Cmaj9");
    const auto second = shapesFor("Cmaj9");
    REQUIRE(first.size() == second.size());
    for (std::size_t index = 0; index < first.size(); ++index)
    {
        CHECK(first[index].shape == second[index].shape);
    }
}

TEST_CASE("every shape in every kind of tuning is playable and complete", "[generator][tunings]")
{
    for (const auto* tuningId : {"open-g", "dadgad", "all-fourths", "ukulele", "bass-4", "seven-string", "banjo"})
    {
        for (const auto* symbol : {"C", "Am7", "D7", "Fmaj7", "Bbsus4", "E/G#"})
        {
            const auto profile = profileIn(tuningId);
            const auto chord = chordOf(symbol);
            const auto shapes = generateShapes(chord, profile, shippedSources());
            INFO(tuningId << " " << symbol);
            CHECK_FALSE(shapes.empty());
            for (const auto& ranked : shapes)
            {
                INFO(formatShape(ranked.shape));
                const auto& shape = ranked.shape;
                CHECK(shape.stringCount() == profile.tuning.stringCount());
                CHECK(shape.span() <= profile.maxSpan);
                CHECK(shape.highestFret().value_or(0) <= profile.highestFret);
                CHECK(shape.soundingCount() >= 3);
                CHECK(ranked.fingering.fingerCount() <= profile.maxFingers);
                for (const std::int32_t note : ranked.shape.midiNotes(profile.tuning, profile.capo))
                {
                    CHECK(chord.pitchClasses().contains(note));
                }
                if (chord.bass())
                {
                    CHECK(lowestNote(ranked, profile) % theory::kSemitonesPerOctave == chord.bassPitchClass());
                }
            }
        }
    }
}

TEST_CASE("open tunings give their open strings first with the root lowest", "[generator][tunings]")
{
    CHECK(generateShapes(chordOf("G"), profileIn("open-g"), shippedSources()).front().shape ==
          Shape{{kMutedString, 0, 0, 0, 0, 0}});
    CHECK(generateShapes(chordOf("D"), profileIn("open-d"), shippedSources()).front().shape ==
          Shape{{0, 0, 0, 0, 0, 0}});
}

TEST_CASE("at most the requested number of shapes is returned", "[generator]")
{
    auto sources = shippedSources();
    sources.limit = 5;
    CHECK(generateShapes(chordOf("Cmaj9"), Profile{}, sources).size() == 5);
    CHECK(shapesFor("Cmaj9").size() == kDefaultShapeLimit);
}

TEST_CASE("frets count from the capo and the chord sounds higher", "[generator][capo]")
{
    Profile capo2;
    capo2.capo = 2;
    capo2.highestFret = 14;
    const auto withCapo = shapesFor("D", capo2);
    const auto withoutCapo = shapesFor("C");
    REQUIRE(withCapo.size() == withoutCapo.size());
    for (std::size_t index = 0; index < withCapo.size(); ++index)
    {
        CHECK(withCapo[index].shape == withoutCapo[index].shape);
    }
    CHECK(withCapo.front().shape.midiNotes(capo2.tuning, capo2.capo) == std::vector{50, 54, 57, 62, 66});
}

TEST_CASE("the capo leaves fewer frets above it", "[generator][capo]")
{
    Profile capo7;
    capo7.capo = 7;
    for (const auto& ranked : shapesFor("A", capo7))
    {
        CHECK(ranked.shape.highestFret().value_or(0) <= 5);
    }
}

TEST_CASE("a known shape ranks above where it ranked before", "[generator][familiarity]")
{
    const Shape cAtThirdFret{{kMutedString, 3, 5, 5, 5, kMutedString}};
    const auto before = rankOf(shapesFor("C"), cAtThirdFret);
    const KnownShapes known{ShapeKey::of(cAtThirdFret, standardTuning())};
    const auto shapes = shapesFor("C", {}, &known);
    const auto after = rankOf(shapes, cAtThirdFret);
    CHECK(after < before);
    CHECK(shapes[after].facts.familiarity == Familiarity::Known);
}

TEST_CASE("a known movable shape is known on every fret", "[generator][familiarity]")
{
    const Shape dAtFifthFret{{kMutedString, 5, 7, 7, 7, kMutedString}};
    const KnownShapes known{ShapeKey::of(Shape{{kMutedString, 3, 5, 5, 5, kMutedString}}, standardTuning())};
    const auto shapes = shapesFor("D", {}, &known);
    CHECK(shapes[rankOf(shapes, dAtFifthFret)].facts.familiarity == Familiarity::Known);
    CHECK(rankOf(shapes, dAtFifthFret) < rankOf(shapesFor("D"), dAtFifthFret));
}

TEST_CASE("a known D grip from standard ranks as known in drop D", "[generator][familiarity]")
{
    const Shape dChord{{kMutedString, kMutedString, 0, 2, 3, 2}};
    const KnownShapes known{ShapeKey::of(dChord, standardTuning())};
    Profile dropD;
    dropD.tuning = parseTuning("D2 A2 D3 G3 B3 E4").value();
    const auto shapes = shapesFor("D", dropD, &known);
    CHECK(shapes[rankOf(shapes, dChord)].facts.familiarity == Familiarity::Known);
}

TEST_CASE("library shapes are marked familiar", "[generator][familiarity]")
{
    const auto shapes = shapesFor("C");
    CHECK(shapes[rankOf(shapes, Shape{{kMutedString, 3, 2, 0, 1, 0}})].facts.familiarity == Familiarity::Familiar);
}

TEST_CASE("the difficulty filter drops shapes of unchosen difficulties", "[generator][preferences]")
{
    Profile easy;
    easy.preferences.difficulties = DifficultySet::of({Difficulty::Easy});
    const auto shapes = shapesFor("C", easy);
    REQUIRE_FALSE(shapes.empty());
    for (const auto& ranked : shapes)
    {
        CHECK(ranked.level == Difficulty::Easy);
    }
    CHECK(rankOf(shapes, Shape{{8, 10, 10, 9, 8, 8}}) == shapes.size());
}

TEST_CASE("the difficulty filter can leave out the easier shapes", "[generator][preferences]")
{
    Profile harder;
    harder.preferences.difficulties = DifficultySet::of({Difficulty::Medium, Difficulty::Hard});
    const auto shapes = shapesFor("C", harder);
    REQUIRE_FALSE(shapes.empty());
    for (const auto& ranked : shapes)
    {
        CHECK((ranked.level == Difficulty::Medium || ranked.level == Difficulty::Hard));
    }
    CHECK(rankOf(shapes, Shape{{kMutedString, 3, 2, 0, 1, 0}}) == shapes.size());
}

TEST_CASE("barre shapes are easier than medium only when they are not", "[generator][preferences]")
{
    CHECK(shapesFor("F").front().level == Difficulty::Medium);
    CHECK(shapesFor("G").front().level == Difficulty::Easy);
}

TEST_CASE("the open or barre preference reorders shapes", "[generator][preferences]")
{
    Profile barre;
    barre.preferences.style = ShapeStyle::Barre;
    CHECK_FALSE(shapesFor("C", barre).front().shape.usesOpenStrings());

    Profile open;
    open.preferences.style = ShapeStyle::Open;
    CHECK(shapesFor("Bm", open).front().shape.usesOpenStrings());
}

TEST_CASE("a preferred region pulls shapes towards it", "[generator][preferences]")
{
    Profile region;
    region.preferences.region = FretRegion{.low = 7, .high = 10};
    const auto best = shapesFor("C", region).front().shape;
    CHECK(best.lowestFret().value_or(0) >= 7);
    CHECK(best.highestFret().value_or(0) <= 10);
}

TEST_CASE("a large chord on an eight-string guitar", "[.][benchmark]")
{
    const auto profile = profileIn("eight-string");
    const auto chord = chordOf("G13");
    const auto start = std::chrono::steady_clock::now();
    const auto shapes = generateShapes(chord, profile, shippedSources());
    const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start);
    WARN(shapes.size() << " shapes in " << elapsed.count() << " ms");
}
