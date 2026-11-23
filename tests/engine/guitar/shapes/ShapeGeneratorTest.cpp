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
#include <ranges>
#include <set>
#include <string>
#include <utility>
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
    return Profile{.tuning = tuningNamed(tuningId)};
}

std::vector<Shape> shapesOf(const std::vector<RankedShape>& ranked)
{
    return ranked | std::views::transform(&RankedShape::shape) | std::ranges::to<std::vector>();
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
    const std::vector<std::pair<std::string, Shape>> openChords{{"C", Shape{{kMutedString, 3, 2, 0, 1, 0}}},
                                                                {"G", Shape{{3, 2, 0, 0, 0, 3}}},
                                                                {"D", Shape{{kMutedString, kMutedString, 0, 2, 3, 2}}},
                                                                {"A", Shape{{kMutedString, 0, 2, 2, 2, 0}}},
                                                                {"E", Shape{{0, 2, 2, 1, 0, 0}}},
                                                                {"Am", Shape{{kMutedString, 0, 2, 2, 1, 0}}},
                                                                {"Em", Shape{{0, 2, 2, 0, 0, 0}}},
                                                                {"Dm", Shape{{kMutedString, kMutedString, 0, 2, 3, 1}}},
                                                                {"C#m7", Shape{{kMutedString, 4, 2, 1, 0, 0}}}};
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
    CHECK(shapesFor("B").front().shape == Shape{{kMutedString, 2, 4, 4, 4, 2}});
    CHECK(shapesFor("F#").front().shape == Shape{{2, 4, 4, 3, 2, 2}});
    CHECK(shapesFor("Bb").front().shape == Shape{{kMutedString, 1, 3, 3, 3, 1}});
}

TEST_CASE("minor chords start with their full barre near the nut", "[generator]")
{
    const std::vector<std::pair<std::string, Shape>> barres{{"Bm", Shape{{kMutedString, 2, 4, 4, 3, 2}}},
                                                            {"C#m", Shape{{kMutedString, 4, 6, 6, 5, 4}}},
                                                            {"Bbm", Shape{{kMutedString, 1, 3, 3, 2, 1}}},
                                                            {"Cm", Shape{{kMutedString, 3, 5, 5, 4, 3}}},
                                                            {"Gm", Shape{{3, 5, 5, 3, 3, 3}}},
                                                            {"F#m", Shape{{2, 4, 4, 2, 2, 2}}}};
    for (const auto& [symbol, shape] : barres)
    {
        INFO(symbol);
        CHECK(shapesFor(symbol).front().shape == shape);
    }
}

TEST_CASE("the generator finds the chords-db shapes for their chords", "[generator][chords-db]")
{
    std::ifstream stream(std::string(GUITARCOMPOSER_FIXTURES_DIR) + "/chords-db-guitar.json");
    REQUIRE(stream.good());
    const auto fixture = nlohmann::json::parse(stream);
    const std::set<std::pair<std::string, std::vector<std::int32_t>>> elevenChordsWithoutThird{
        {"D11", {kMutedString, kMutedString, kMutedString, 7, 8, 8}}};

    const Profile upToFifteenthFret{.highestFret = 15, .preferences = {.partialShapes = true}};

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
    const Profile threeFingers{.maxFingers = 3};
    const auto shapes = shapesFor("C", threeFingers);
    CHECK(rankOf(shapes, Shape{{kMutedString, 3, 5, 5, 5, kMutedString}}) < shapes.size());
    for (const auto& ranked : shapes)
    {
        CHECK(ranked.fingering.fingerCount() <= 3);
    }
}

TEST_CASE("the same chord always gives the same order", "[generator]")
{
    CHECK(shapesOf(shapesFor("Cmaj9")) == shapesOf(shapesFor("Cmaj9")));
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
    const Profile capo2{.capo = 2, .highestFret = 14};
    const auto withCapo = shapesFor("D", capo2);
    CHECK(shapesOf(withCapo) == shapesOf(shapesFor("C")));
    CHECK(withCapo.front().shape.midiNotes(capo2.tuning, capo2.capo) == std::vector{50, 54, 57, 62, 66});
}

TEST_CASE("the capo leaves fewer frets above it", "[generator][capo]")
{
    for (const Profile capo7{.capo = 7}; const auto& ranked : shapesFor("A", capo7))
    {
        CHECK(ranked.shape.highestFret().value_or(0) <= 5);
    }
}

TEST_CASE("a known shape ranks above where it ranked before", "[generator][familiarity]")
{
    const Shape cAtThirdFret{{kMutedString, 3, 5, 5, 5, kMutedString}};
    const auto before = rankOf(shapesFor("C"), cAtThirdFret);
    const KnownShapes known{standardKey(cAtThirdFret)};
    const auto shapes = shapesFor("C", {}, &known);
    const auto after = rankOf(shapes, cAtThirdFret);
    CHECK(after < before);
    CHECK(shapes[after].facts.familiarity == Familiarity::Known);
}

TEST_CASE("a known movable shape is known on every fret", "[generator][familiarity]")
{
    const Shape dAtFifthFret{{kMutedString, 5, 7, 7, 7, kMutedString}};
    const KnownShapes known{standardKey(Shape{{kMutedString, 3, 5, 5, 5, kMutedString}})};
    const auto shapes = shapesFor("D", {}, &known);
    CHECK(shapes[rankOf(shapes, dAtFifthFret)].facts.familiarity == Familiarity::Known);
    CHECK(rankOf(shapes, dAtFifthFret) < rankOf(shapesFor("D"), dAtFifthFret));
}

TEST_CASE("a known D grip from standard ranks as known in drop D", "[generator][familiarity]")
{
    const Shape dChord{{kMutedString, kMutedString, 0, 2, 3, 2}};
    const KnownShapes known{standardKey(dChord)};
    const Profile dropD{.tuning = parseTuning("D2 A2 D3 G3 B3 E4").value()};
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
    const Profile easy{.preferences = {.difficulties = DifficultySet::of({Difficulty::Easy})}};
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
    const Profile harder{.preferences = {.difficulties = DifficultySet::of({Difficulty::Medium, Difficulty::Hard})}};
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

TEST_CASE("power chords take the three-finger grip near the nut", "[generator]")
{
    const std::vector<std::pair<std::string, Shape>> grips{
        {"C5", Shape{{kMutedString, 3, 5, 5, kMutedString, kMutedString}}},
        {"Db5", Shape{{kMutedString, 4, 6, 6, kMutedString, kMutedString}}},
        {"D5", Shape{{kMutedString, 5, 7, 7, kMutedString, kMutedString}}},
        {"Eb5", Shape{{kMutedString, 6, 8, 8, kMutedString, kMutedString}}},
        {"E5", Shape{{0, 2, 2, kMutedString, kMutedString, kMutedString}}},
        {"F5", Shape{{1, 3, 3, kMutedString, kMutedString, kMutedString}}},
        {"F#5", Shape{{2, 4, 4, kMutedString, kMutedString, kMutedString}}},
        {"G5", Shape{{3, 5, 5, kMutedString, kMutedString, kMutedString}}},
        {"Ab5", Shape{{4, 6, 6, kMutedString, kMutedString, kMutedString}}},
        {"A5", Shape{{kMutedString, 0, 2, 2, kMutedString, kMutedString}}},
        {"Bb5", Shape{{kMutedString, 1, 3, 3, kMutedString, kMutedString}}},
        {"B5", Shape{{kMutedString, 2, 4, 4, kMutedString, kMutedString}}}};
    for (const auto& [symbol, shape] : grips)
    {
        INFO(symbol);
        CHECK(shapesFor(symbol).front().shape == shape);
    }
}

TEST_CASE("an E-shape barre stays medium up to the 12th fret", "[generator][preferences]")
{
    const Shape barre{{12, 14, 14, 13, 12, 12}};
    const auto fingering = fingerShape(barre, kHandFingers);
    REQUIRE(fingering);
    const RankingWeights weights;
    CHECK(difficultyLevel(shapeDifficulty(barre, *fingering, weights), weights) == Difficulty::Medium);
}

TEST_CASE("the open or barre preference reorders shapes", "[generator][preferences]")
{
    const Profile barre{.preferences = {.style = ShapeStyle::Barre}};
    CHECK_FALSE(shapesFor("C", barre).front().shape.usesOpenStrings());

    const Profile open{.preferences = {.style = ShapeStyle::Open}};
    CHECK(shapesFor("Bm", open).front().shape.usesOpenStrings());
}

TEST_CASE("a preferred region pulls shapes towards it", "[generator][preferences]")
{
    const Profile region{.preferences = {.region = FretRegion{.low = 7, .high = 10}}};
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
