// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/CommonShapes.h"

#include "GuitarTestData.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/pitch/Arithmetic.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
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

constexpr std::size_t kOpenAIndex = 2;
constexpr std::size_t kOpenAmIndex = 3;
constexpr std::size_t kSlashChordIndex = 8;
constexpr std::int32_t kCapoOne = 1;
constexpr std::int32_t kCapoTwo = 2;
constexpr std::int32_t kCapoFour = 4;
constexpr std::size_t kFirstDropDGrips = 3;
const std::vector<std::int32_t> kOpenEGrip{0, 2, 2, 1, 0, 0};
const std::vector<std::int32_t> kAllFirstFretGrip{1, 1, 1, 1, 1, 1};
const std::vector<std::int32_t> kMinorThirdsBSeventhGrip{-1, 0, 3, 2, 3, 0};

CommonShapeList generatedFor(const std::string& tuningId)
{
    static std::map<std::string, CommonShapeList> generated;
    if (const auto found = generated.find(tuningId); found != generated.end())
    {
        return found->second;
    }
    return generated
        .emplace(tuningId, generateCommonShapes(tuningNamed(tuningId), shippedCommonShapes().standard(),
                                                shippedCatalogue(), shippedShapes()))
        .first->second;
}

std::string nameOf(const CommonShape& shape, const std::string& tuningId, const std::int32_t capo = 0,
                   const theory::DisplayOptions& options = {})
{
    const auto chord = commonShapeChord(shape, tuningNamed("standard"), tuningNamed(tuningId), capo, options);
    return theory::describeChord(chord, shippedCatalogue(), options).text;
}

Profile generatorProfile(const Tuning& tuning)
{
    Profile profile;
    profile.tuning = tuning;
    profile.highestFret = kCommonShapeHighestFret;
    return profile;
}

bool isStandardGrip(const CommonShape& shape)
{
    return std::ranges::contains(shippedCommonShapes().standard().shapes, shape.shape, &CommonShape::shape);
}

bool repeatsAGrip(const CommonShapeList& list, const Tuning& tuning)
{
    std::set<ShapeKey> keys;
    return std::ranges::any_of(list.shapes, [&](const CommonShape& shape)
                               { return !keys.insert(ShapeKey::of(shape.shape, tuning)).second; });
}

bool repeatsAChord(const CommonShapeList& list)
{
    std::set<std::pair<std::uint16_t, std::int32_t>> chords;
    return std::ranges::any_of(
        list.shapes, [&](const CommonShape& shape)
        { return !chords.insert({shape.chord.pitchClasses().mask(), shape.chord.bassPitchClass()}).second; });
}

std::optional<theory::ChordName> notesName(const CommonShape& shape, const Tuning& tuning)
{
    return theory::nameNotes(theory::NoteInput::fromMidi(shape.shape.midiNotes(tuning, 0)), shippedCatalogue(), {}, {});
}

std::string listJson(const std::string& lists)
{
    return R"({"format": "guitarcomposer.commonShapes", "version": 1, "lists": [)" + lists + "]}";
}

std::string singleShapeList(const std::string& tuning, const std::string& name)
{
    return R"({"tuning": ")" + tuning + R"(", "shapes": [{"name": ")" + name + R"(", "frets": [0, 2, 2, 1, 0, 0]}]})";
}

} // namespace

TEST_CASE("the standard list holds the 25 chart grips in order", "[common-shapes]")
{
    const auto& shapes = shippedCommonShapes().standard().shapes;

    REQUIRE(shapes.size() == kCommonShapeCount);
    CHECK(shapes.front().name == "E");
    CHECK(shapes.front().shape.frets == std::vector<std::int32_t>{0, 2, 2, 1, 0, 0});
    CHECK(shapes[kSlashChordIndex].name == "F/C");
    CHECK(shapes[kSlashChordIndex].shape.frets == std::vector<std::int32_t>{-1, 3, 3, 2, 1, -1});
    CHECK(shapes.back().name == "Dsus2");
}

TEST_CASE("eb standard uses the standard list", "[common-shapes]")
{
    CHECK(shippedCommonShapes().listFor(tuningNamed("eb-standard")) == &shippedCommonShapes().standard());
}

TEST_CASE("common names follow the capo", "[common-shapes]")
{
    CHECK(nameOf(shippedCommonShapes().standard().shapes.front(), "standard", kCapoTwo) == "F#");
}

TEST_CASE("common names follow the sharps spelling setting", "[common-shapes]")
{
    theory::DisplayOptions sharps;
    sharps.spelling = theory::SpellingPolicy::Sharps;

    CHECK(nameOf(shippedCommonShapes().standard().shapes[kOpenAIndex], "standard", kCapoOne, sharps) == "A#");
}

TEST_CASE("common names are spelled like the notes they play", "[common-shapes]")
{
    const auto& grip = shippedCommonShapes().standard().shapes[kOpenAmIndex];
    const auto notes = theory::nameNotes(theory::NoteInput::fromMidi(grip.shape.midiNotes(standardTuning(), kCapoFour)),
                                         shippedCatalogue(), {}, {});

    REQUIRE(notes.has_value());
    CHECK(nameOf(grip, "standard", kCapoFour) == notes->text);
    CHECK(notes->text == "C#m");
}

TEST_CASE("common names follow a lowered tuning", "[common-shapes]")
{
    const auto& shapes = shippedCommonShapes().standard().shapes;

    CHECK(nameOf(shapes.front(), "eb-standard") == "Eb");
    CHECK(nameOf(shapes[kSlashChordIndex], "eb-standard") == "E/B");
}

TEST_CASE("common lists without a standard list fail to load", "[common-shapes]")
{
    CHECK_FALSE(CommonShapes::fromJson(listJson(singleShapeList("eb-standard", "E")), shippedTunings()).has_value());
}

TEST_CASE("a common name that is not a chord fails to load", "[common-shapes]")
{
    CHECK_FALSE(CommonShapes::fromJson(listJson(singleShapeList("standard", "nope")), shippedTunings()).has_value());
}

TEST_CASE("two common lists with equal gaps fail to load", "[common-shapes]")
{
    const auto lists = singleShapeList("standard", "E") + "," + singleShapeList("eb-standard", "E");

    CHECK_FALSE(CommonShapes::fromJson(listJson(lists), shippedTunings()).has_value());
}

TEST_CASE("a common shape with every string muted fails to load", "[common-shapes]")
{
    const auto json =
        listJson(R"({"tuning": "standard", "shapes": [{"name": "E", "frets": [-1, -1, -1, -1, -1, -1]}]})");

    CHECK_FALSE(CommonShapes::fromJson(json, shippedTunings()).has_value());
}

TEST_CASE("drop d keeps the standard grips that skip the low string", "[common-shapes]")
{
    const auto [tuning, shapes] = generatedFor("drop-d");

    REQUIRE(shapes.size() >= kFirstDropDGrips);
    CHECK(shapes[0].name == "A");
    CHECK(shapes[0].shape.frets == std::vector<std::int32_t>{-1, 0, 2, 2, 2, 0});
    CHECK(shapes[1].name == "Am");
    CHECK(shapes[1].shape.frets == std::vector<std::int32_t>{-1, 0, 2, 2, 1, 0});
    CHECK(shapes[2].name == "D");
    CHECK(shapes[2].shape.frets == std::vector<std::int32_t>{-1, -1, 0, 2, 3, 2});
    CHECK(std::ranges::none_of(shapes, [](const CommonShape& shape) { return shape.shape.frets == kOpenEGrip; }));
}

TEST_CASE("generated lists hold 25 grips no higher than fret 5", "[common-shapes]")
{
    const auto [tuning, shapes] = generatedFor("dadgad");

    CHECK(shapes.size() == kCommonShapeCount);
    CHECK(std::ranges::all_of(shapes, [](const CommonShape& shape)
                              { return shape.shape.highestFret().value_or(0) <= kCommonShapeHighestFret; }));
}

TEST_CASE("a stopped generation returns a shorter list", "[common-shapes]")
{
    const auto [tuning, shapes] = generateCommonShapes(tuningNamed("dadgad"), shippedCommonShapes().standard(),
                                                       shippedCatalogue(), shippedShapes(), [] { return false; });

    CHECK(shapes.size() < kCommonShapeCount);
}

TEST_CASE("generated lists never repeat a grip", "[common-shapes]")
{
    const auto dadgad = tuningNamed("dadgad");

    CHECK_FALSE(repeatsAGrip(generatedFor("dadgad"), dadgad));
}

TEST_CASE("stored common lists never repeat a grip", "[common-shapes]")
{
    for (const auto& list : shippedCommonShapes().lists())
    {
        INFO(list.tuning.id);
        CHECK_FALSE(repeatsAGrip(list, list.tuning));
    }
}

TEST_CASE("every supported shipped tuning has a common list", "[common-shapes]")
{
    for (const auto& tuning : shippedTunings().supportedTunings())
    {
        INFO(tuning.id);
        CHECK(shippedCommonShapes().listFor(tuning) != nullptr);
    }
}

TEST_CASE("generated grips are added from the easiest to the hardest", "[common-shapes]")
{
    for (const auto* id : {"dadgad", "drop-d"})
    {
        INFO(id);
        const auto [tuning, shapes] = generatedFor(id);
        const auto profile = generatorProfile(tuningNamed(id));
        const auto added = std::ranges::find_if_not(shapes, isStandardGrip);

        double previous = 0.0;
        for (auto shape = added; shape != shapes.end(); ++shape)
        {
            const auto ranked = generateShapes(shape->chord, profile, shippedSources());
            const auto found = std::ranges::find(ranked, shape->shape, &RankedShape::shape);
            REQUIRE(found != ranked.end());
            CHECK(found->difficulty >= previous);
            previous = found->difficulty;
        }
    }
}

TEST_CASE("every generated grip plays the chord it is named for", "[common-shapes]")
{
    for (const auto& tuning : shippedTunings().supportedTunings())
    {
        for (const auto [_, shapes] = generatedFor(tuning.id); const auto& [name, chord, shape] : shapes)
        {
            INFO(tuning.id << " " << name << " " << formatShape(shape));
            CHECK(chordOf(name) == chord);

            const auto chordClasses = chord.pitchClasses();
            bool rootSounds = false;
            for (const auto midi : shape.midiNotes(tuning, 0))
            {
                const auto pitchClass = theory::pitchClassOf(midi);
                CHECK(chordClasses.contains(pitchClass));
                rootSounds = rootSounds || pitchClass == chord.root().pitchClass();
            }
            CHECK(rootSounds);
        }
    }
}

TEST_CASE("the catalogue holds every quality the generator uses", "[common-shapes]")
{
    for (const auto* id : kGeneratedCommonQualities)
    {
        INFO(id);
        CHECK(shippedCatalogue().quality(id) != nullptr);
    }
}

TEST_CASE("generated names put their bass on the lowest note", "[common-shapes]")
{
    for (const auto& tuning : shippedTunings().supportedTunings())
    {
        for (const auto& [name, chord, shape] : generatedFor(tuning.id).shapes)
        {
            INFO(tuning.id << " " << name << " " << formatShape(shape));
            CHECK(chord.bassPitchClass() == shape.bassPitchClass(generatorProfile(tuning)));
        }
    }
}

TEST_CASE("generated grips keep the root in the bass when they can", "[common-shapes]")
{
    for (const auto* id : {"dadgad", "drop-d"})
    {
        const auto tuning = tuningNamed(id);
        for (const auto& [name, chord, shape] :
             generatedFor(id).shapes | std::views::filter(std::not_fn(isStandardGrip)))
        {
            INFO(id << " " << name << " " << formatShape(shape));
            const auto rootPitchClass = chord.root().pitchClass();
            const auto options = generateShapes(chord.withoutBass(), generatorProfile(tuning), shippedSources());
            const auto hasRootInBass = std::ranges::any_of(
                options, [&](const RankedShape& ranked)
                { return ranked.shape.bassPitchClass(generatorProfile(tuning)) == rootPitchClass; });
            if (hasRootInBass)
            {
                CHECK(shape.bassPitchClass(generatorProfile(tuning)) == rootPitchClass);
            }
        }
    }
}

TEST_CASE("stored common lists never repeat a chord", "[common-shapes]")
{
    for (const auto& list : shippedCommonShapes().lists())
    {
        INFO(list.tuning.id);
        CHECK_FALSE(repeatsAChord(list));
    }
}

TEST_CASE("generated lists never repeat a chord", "[common-shapes]")
{
    for (const auto& tuning : shippedTunings().supportedTunings())
    {
        INFO(tuning.id);
        CHECK_FALSE(repeatsAChord(generatedFor(tuning.id)));
    }
}

TEST_CASE("drop c keeps 25 grips after skipping a repeated chord", "[common-shapes]")
{
    CHECK(generatedFor("drop-c").shapes.size() == kCommonShapeCount);
}

TEST_CASE("dadgad names the all first fret grip from its notes", "[common-shapes]")
{
    const auto [tuning, shapes] = generatedFor("dadgad");
    const auto grip =
        std::ranges::find(shapes, kAllFirstFretGrip, [](const CommonShape& shape) { return shape.shape.frets; });

    REQUIRE(grip != shapes.end());
    CHECK(grip->name == "Ebsus4");
}

TEST_CASE("a grip whose notes keep the root keeps its chord type", "[common-shapes]")
{
    const auto [tuning, shapes] = generatedFor("minor-thirds");
    const auto grip =
        std::ranges::find(shapes, kMinorThirdsBSeventhGrip, [](const CommonShape& shape) { return shape.shape.frets; });

    REQUIRE(grip != shapes.end());
    CHECK(grip->name == "B7/D#");
}

TEST_CASE("generated slash names only where the notes name no root chord", "[common-shapes]")
{
    for (const auto& tuning : shippedTunings().supportedTunings())
    {
        for (const auto& grip : generatedFor(tuning.id).shapes | std::views::filter(std::not_fn(isStandardGrip)))
        {
            INFO(tuning.id << " " << grip.name << " " << formatShape(grip.shape));
            const auto named = notesName(grip, tuning);
            REQUIRE(named.has_value());
            const bool notesNameARootChord = named->quality != nullptr && !named->chord.bass();
            CHECK_FALSE((grip.chord.bass().has_value() && notesNameARootChord));
        }
    }
}
