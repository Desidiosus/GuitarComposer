// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/scales/ScaleFinder.h"

#include "TestCatalogueJson.h"
#include "TestHelpers.h"
#include "engine/theory/Constants.h"
#include "engine/theory/chords/ChordParser.h"
#include "engine/theory/pitch/Note.h"
#include "engine/theory/scales/Scale.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <initializer_list>
#include <ranges>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace guitarcomposer::theory;
using namespace testdata;

namespace
{

PitchClassSet notesOf(const std::string_view text)
{
    return parseNoteSet(text).value();
}

std::vector<ScaleMatch> find(const ScaleQuery& query)
{
    return findScales(query, testCatalogue());
}

std::vector<ScaleMatch> findInShipped(const ScaleQuery& query)
{
    return findScales(query, shippedCatalogue());
}

std::string nameOf(const ScaleMatch& row)
{
    return formatKey(row.scale);
}

std::vector<std::string> namesOf(const std::vector<ScaleMatch>& rows)
{
    return rows | std::views::transform(nameOf) | std::ranges::to<std::vector>();
}

std::string detectedKey(const std::string_view progression)
{
    return nameOf(findInShipped({.material = {.chords = parseChordSequence(progression).value()}}).front());
}

std::set<std::string> typeNamesOf(const std::vector<ScaleMatch>& rows)
{
    return rows | std::views::transform([](const ScaleMatch& row) { return row.scale.type().name; }) |
           std::ranges::to<std::set>();
}

bool listed(const std::vector<ScaleMatch>& rows, const std::string& name)
{
    return std::ranges::contains(namesOf(rows), name);
}

ScaleMatch rowNamed(const std::vector<ScaleMatch>& rows, const std::string& name)
{
    const auto found = std::ranges::find(rows, name, nameOf);
    REQUIRE(found != rows.end());
    return *found;
}

bool ranksAbove(const std::vector<ScaleMatch>& rows, const std::string& higher, const std::string& lower)
{
    const auto names = namesOf(rows);
    const auto first = std::ranges::find(names, higher);
    const auto second = std::ranges::find(names, lower);
    return first != names.end() && second != names.end() && first < second;
}

const std::size_t kScaleTypeCount = testCatalogue().scales().size();

} // namespace

TEST_CASE("without material every scale on every root is a row with zero counts", "[scale-finder]")
{
    const auto rows = find({});
    CHECK(rows.size() == kScaleTypeCount * kSemitonesPerOctave);
    for (const auto& row : rows)
    {
        INFO(nameOf(row));
        CHECK(row.matchedNotes.empty());
        CHECK(row.otherNotes.empty());
        CHECK(row.fittingChords == 0);
        CHECK(row.evaluatedChords == 0);
    }
}

TEST_CASE("required notes keep only scales that contain all of them", "[scale-finder]")
{
    const auto required = notesOf("C E G B");
    const auto rows = find({.filters = {.requiredNotes = required}});
    CHECK(listed(rows, "C Major"));
    CHECK(listed(rows, "G Major"));
    CHECK(listed(rows, "C Lydian"));
    CHECK_FALSE(listed(rows, "F Major"));
    CHECK_FALSE(listed(rows, "C Aeolian"));
    for (const auto& row : rows)
    {
        INFO(nameOf(row));
        CHECK(required.isSubsetOf(row.scale.pitchClasses()));
    }
}

TEST_CASE("scales containing chords hold every tone of every chord", "[scale-finder]")
{
    const auto containingC = find({.filters = {.requiredChords = chordsOf({"C"})}});
    CHECK(listed(containingC, "C Major"));
    CHECK_FALSE(listed(containingC, "C Aeolian"));

    const auto containingBoth = find({.filters = {.requiredChords = chordsOf({"C", "D"})}});
    CHECK(listed(containingBoth, "G Major"));
    CHECK(listed(containingBoth, "C Lydian"));
    CHECK_FALSE(listed(containingBoth, "C Major"));
    CHECK_FALSE(listed(containingBoth, "D Major"));
}

TEST_CASE("a pinned root keeps the scales on that tonic", "[scale-finder]")
{
    const std::int32_t d = Note(Letter::D, kNatural).pitchClass();
    const auto onD = find({.filters = {.root = d}});
    CHECK(onD.size() == kScaleTypeCount);
    for (const auto& row : onD)
    {
        CHECK(row.scale.tonic().pitchClass() == d);
    }

    const std::int32_t dFlat = Note(Letter::D, kFlat).pitchClass();
    CHECK(listed(find({.filters = {.root = dFlat}}), "Db Major"));
}

TEST_CASE("the family filter keeps the scales of one family", "[scale-finder]")
{
    const auto rows = find({.filters = {.family = "major"}});
    CHECK(typeNamesOf(rows) ==
          std::set<std::string>{"Major", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Aeolian", "Locrian"});
    CHECK(rows.size() == typeNamesOf(rows).size() * kSemitonesPerOctave);
}

TEST_CASE("the mood tag filter keeps the scales with that tag", "[scale-finder]")
{
    CHECK(typeNamesOf(find({.filters = {.moodTag = "dark"}})) == std::set<std::string>{"Phrygian"});
    CHECK(find({.filters = {.moodTag = "eerie"}}).empty());
}

TEST_CASE("name search matches names and aliases ignoring case", "[scale-finder]")
{
    CHECK(typeNamesOf(find({.filters = {.nameSearch = "MINOR"}})) ==
          std::set<std::string>{"Aeolian", "Harmonic minor", "Melodic minor"});
    CHECK(typeNamesOf(find({.filters = {.nameSearch = "ionian"}})) == std::set<std::string>{"Major"});
}

TEST_CASE("name search ignores spaces around the search text", "[scale-finder]")
{
    CHECK(typeNamesOf(find({.filters = {.nameSearch = " natural minor "}})) == std::set<std::string>{"Aeolian"});
    CHECK(find({.filters = {.nameSearch = "  "}}).size() == kScaleTypeCount * kSemitonesPerOctave);
}

TEST_CASE("rows without a matched note are hidden once there is material", "[scale-finder]")
{
    const auto rows = find({.material = {.notes = notesOf("C E G")}});
    CHECK(rows.size() < kScaleTypeCount * kSemitonesPerOctave);
    CHECK_FALSE(listed(rows, "Db Major pentatonic"));
    for (const auto& row : rows)
    {
        INFO(nameOf(row));
        CHECK_FALSE(row.matchedNotes.empty());
    }
}

TEST_CASE("a leading single note doesn't hide a tonic first chord", "[scale-finder]")
{
    auto chords = chordsOf({"C", "F", "G"});
    chords.insert(chords.begin(), Chord(Note(Letter::E, kNatural), std::vector<Interval>{}));

    CHECK(rowNamed(find({.material = {.notes = {}, .chords = chords}}), "C Major").firstChordIsTonic);
}

TEST_CASE("rows count matched notes and chords with tonic and dominant evidence", "[scale-finder]")
{
    auto chords = chordsOf({"C", "D"});
    chords.emplace_back(Note(Letter::B, kNatural), std::vector<Interval>{});
    const auto rows = find({.material = {.notes = notesOf("F#"), .chords = chords}});

    const auto cMajor = rowNamed(rows, "C Major");
    CHECK(cMajor.matchedNotes == notesOf("C D E G A B"));
    CHECK(cMajor.otherNotes == notesOf("F#"));
    CHECK(cMajor.fittingChords == 1);
    CHECK(cMajor.evaluatedChords == 2);
    CHECK(cMajor.tonicChords == 1);
    CHECK(cMajor.firstChordIsTonic);

    const auto gMajor = rowNamed(rows, "G Major");
    CHECK(gMajor.matchedNotes == notesOf("C D E F# G A B"));
    CHECK(gMajor.otherNotes.empty());
    CHECK(gMajor.fittingChords == 2);
    CHECK(gMajor.tonicChords == 0);
    CHECK(gMajor.dominantChords == 1);
    CHECK(gMajor.hasTonicNote);
    CHECK(gMajor.hasDominantNote);
}

TEST_CASE("the dominant is the perfect fifth and scales without one have none", "[scale-finder]")
{
    const auto pentatonic =
        rowNamed(find({.material = {.notes = notesOf("C G"), .chords = chordsOf({"G5"})}}), "C Major pentatonic");
    CHECK(pentatonic.hasDominantNote);
    CHECK(pentatonic.dominantChords == 1);

    const auto locrian =
        rowNamed(find({.material = {.notes = notesOf("B F"), .chords = chordsOf({"F5"})}}), "B Locrian");
    CHECK_FALSE(locrian.hasDominantNote);
    CHECK(locrian.dominantChords == 0);
}

TEST_CASE("C E G ranks C major first", "[scale-finder]")
{
    CHECK(nameOf(find({.material = {.notes = notesOf("C E G")}}).front()) == "C Major");
}

TEST_CASE("each step of the order decides a tie the earlier steps leave", "[scale-finder]")
{
    const auto byNotes = [](const std::string_view notes) { return find({.material = {.notes = notesOf(notes)}}); };
    const auto byChords = [](const std::initializer_list<std::string_view> symbols)
    { return find({.material = {.chords = chordsOf(symbols)}}); };

    CHECK(ranksAbove(byNotes("C D E F# G A B"), "C Lydian", "C Major"));
    CHECK(ranksAbove(byChords({"C", "D", "Bm"}), "D Major", "C Major"));
    CHECK(ranksAbove(byChords({"Dm", "C"}), "D Dorian", "C Major"));
    CHECK(ranksAbove(byChords({"Em", "C", "G", "G"}), "G Major", "C Major"));
    CHECK(ranksAbove(byChords({"Am", "C"}), "A Aeolian", "A Dorian"));
    CHECK(ranksAbove(byNotes("D E G A B"), "G Major", "C Major"));
    CHECK(ranksAbove(byChords({"Dm", "F", "C", "Am"}), "F Major", "C Major"));
    CHECK(ranksAbove(byNotes("C D E F A"), "F Major", "C Major"));
    CHECK(ranksAbove(find({}), "B Phrygian", "C Lydian"));
    CHECK(ranksAbove(find({}), "C Major", "Db Major"));
}

TEST_CASE("a single material note ranks the scales on that tonic first", "[scale-finder]")
{
    const auto rows = find({.material = {.notes = notesOf("E")}});
    const std::int32_t e = Note(Letter::E, kNatural).pitchClass();
    CHECK(namesOf(rows).front() == "E Major");
    CHECK(namesOf(rows)[1] == "E Aeolian");
    CHECK(ranksAbove(rows, "C Major", "A Major"));
    CHECK(
        std::ranges::is_partitioned(rows, [&](const ScaleMatch& row) { return row.scale.tonic().pitchClass() == e; }));
}

TEST_CASE("common progressions detect their key", "[key-detection]")
{
    const std::vector<std::pair<std::string_view, std::string_view>> progressions{
        {"C F G C", "C Major"},      {"Am F C G", "A Minor"}, {"C Am F G", "C Major"}, {"Am G F E", "A Minor"},
        {"G F C G", "G Mixolydian"}, {"Dm G C", "D Dorian"},  {"Dm G", "D Dorian"},    {"Em A", "E Dorian"},
    };
    for (const auto& [progression, key] : progressions)
    {
        INFO(progression);
        CHECK(detectedKey(progression) == key);
    }
}

TEST_CASE("the key of Am Dm E Am is A harmonic minor", "[key-detection]")
{
    const auto rows = findInShipped({.material = {.chords = chordsOf({"Am", "Dm", "E", "Am"})}});
    CHECK(nameOf(rows.front()) == "A Harmonic minor");
    CHECK(ranksAbove(rows, "A Harmonic minor", "C Major"));
}

TEST_CASE("the key of C7sus4 C7sus2 Ebmaj7 Bb is C minor", "[key-detection]")
{
    const auto rows = findInShipped({.material = {.chords = chordsOf({"C7sus4", "C7sus2", "Ebmaj7", "Bb"})}});
    CHECK(nameOf(rows.front()) == "C Minor");
    CHECK(ranksAbove(rows, "C Minor", "C Dorian"));
}

TEST_CASE("eight-note scales rank below the detected key", "[key-detection]")
{
    const auto rows = findInShipped({.material = {.chords = chordsOf({"C", "E7", "Am", "F"})}});
    const auto names = namesOf(rows);
    CHECK(names.front() == "C Major");
    CHECK(std::ranges::contains(names, "C Bebop major"));
    CHECK(std::ranges::is_partitioned(rows, [](const ScaleMatch& row) { return row.scale.size() <= 7; }));
}
