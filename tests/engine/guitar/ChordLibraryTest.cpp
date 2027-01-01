// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/ChordLibrary.h"

#include "GuitarTestData.h"
#include "engine/theory/Constants.h"
#include "engine/theory/Spelling.h"
#include "engine/theory/chords/ChordGroups.h"
#include "engine/theory/pitch/Note.h"

#include <algorithm>
#include <array>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <ranges>
#include <set>
#include <string>
#include <vector>

using namespace guitarcomposer;
using namespace guitarcomposer::guitar;
using namespace testdata;

namespace
{

constexpr std::int32_t kCapoTwo = 2;
constexpr std::int32_t kCapoTen = 10;
constexpr std::int32_t kSixthString = 0;
constexpr std::int32_t kFifthString = 1;
constexpr std::int32_t kFourthString = 2;
constexpr std::int32_t kThirdString = 3;
constexpr std::int32_t kSecondString = 4;
constexpr std::int32_t kFirstString = 5;
const Shape kOpenEShape{{0, 2, 2, 1, 0, 0}};
const Shape kSlashCShape{{-1, 3, 2, 2, 1, 0}};
const Shape kOpenAm7Shape{{-1, 0, 2, 0, 1, 0}};
const Shape kEShapeBarre{{1, 3, 3, 2, 1, 1}};
const Shape kAShapeBarre{{-1, 1, 3, 3, 3, 1}};
const Shape kEShapeMinorSeventhBarre{{1, 3, 1, 1, 1, 1}};
const Shape kFOverCShape{{-1, 3, 3, 2, 1, -1}};
const Shape kOpenGShape{{3, 2, 0, 0, 3, 3}};
const Shape kOpenDShape{{-1, -1, 0, 2, 3, 2}};
const Shape kBbMinorOverDbShape{{-1, 4, 3, 3, 2, -1}};
const Shape kOctaveShape{{3, -1, 5, -1, 8, 3}};
const Shape kPowerChordShape{{3, 3, 3, -1, 3, 3}};
const Shape kThreeStringFragment{{-1, -1, -1, 1, 1, 1}};
const Shape kOpenCShape{{-1, 3, 2, 0, 1, 0}};
const Shape kCOverGShape{{3, 3, 2, 0, 1, 0}};
const Shape kEOverBShape{{-1, 2, 2, 1, 0, 0}};
const Shape kAOverEShape{{0, 0, 2, 2, 2, 0}};
const Shape kOpenCWithoutSecondStringShape{{-1, 3, 2, 0, -1, 0}};
const Shape kOpenCWithTopGShape{{-1, 3, 2, 0, 1, 3}};
const Shape kOpenDDiminishedSeventhShape{{-1, -1, 0, 1, 0, 1}};
const Shape kCOverGWithTopGShape{{3, 3, 2, 0, 1, 3}};
const Shape kMovableCOverGShape{{3, -1, 5, 5, 5, -1}};
const Shape kMovableDOverAShape{{5, -1, 7, 7, 7, -1}};
const Shape kCommonBDiminishedShape{{-1, 2, 3, 4, 3, -1}};
const Shape kCSharpDiminishedShape{{-1, 4, 5, 6, 5, -1}};
const Shape kCOverEShape{{-1, -1, 2, 0, 1, 0}};
const Shape kDOverAShape{{-1, 0, 0, 2, 3, 2}};
const Shape kGOverBShape{{-1, 2, 0, 0, 0, 3}};
const Shape kSmallFShape{{-1, -1, 3, 2, 1, 1}};
const Shape kAShapeMinorWithoutTopString{{-1, 1, 3, 3, 2, -1}};
const std::array kStandardBarres{kEShapeBarre, Shape{{1, 3, 3, 1, 1, 1}}, kAShapeBarre, Shape{{-1, 1, 3, 3, 2, 1}}};
constexpr std::int32_t kCBarreMove = 7;
constexpr std::int32_t kAShapeCMove = 2;
constexpr std::int32_t kPitchClassB = 11;
constexpr std::int32_t kCapoNine = 9;
constexpr std::int32_t kHighFretsStart = 9;
constexpr std::int32_t kPitchClassCSharp = 1;
constexpr std::int32_t kPitchClassBFlat = 10;
constexpr std::int32_t kHighestFretUpTheNeck = 22;
constexpr std::int32_t kHighestFretOnShortNeck = 9;
constexpr std::int32_t kMinMovableStrings = 4;
constexpr std::int32_t kSmallHandSpan = 3;
constexpr std::int32_t kPlainTriadHighestFret = 5;
const Shape kHighOpenCShape{{-1, 10, 10, 9, 8, 0}};
const Shape kHighOpenAShape{{-1, 0, 7, 9, 10, 9}};

const Shape kOneFrettedNoteShape{{3, -1, 0, 0, 0, 0}};

std::vector<const LibraryEntry*> entriesWhere(const std::vector<LibraryEntry>& entries,
                                              const std::function<bool(const LibraryEntry&)>& predicate)
{
    std::vector<const LibraryEntry*> found;
    for (const auto& entry : entries)
    {
        if (predicate(entry))
        {
            found.push_back(&entry);
        }
    }
    return found;
}

std::vector<const LibraryEntry*> entriesIn(const std::vector<LibraryEntry>& entries, const ShapeCategory category)
{
    return entriesWhere(entries, [category](const LibraryEntry& entry) { return entry.category == category; });
}

bool isRootPositionTriad(const LibraryEntry* entry)
{
    if (entry->quality == nullptr || !entry->chord || (entry->quality->id != "maj" && entry->quality->id != "m"))
    {
        return false;
    }
    return entry->shape.bassPitchClass(Profile{}) == entry->chord->root().pitchClass();
}

bool isPlainTriad(const LibraryEntry* entry)
{
    return isRootPositionTriad(entry) && entry->shape.highestFret().value_or(0) <= kPlainTriadHighestFret;
}

ShapeLibrary libraryHolding(const Shape& shape, const std::string& tuningId)
{
    std::string frets;
    for (const auto fret : shape.frets)
    {
        frets += (frets.empty() ? "" : ", ") + std::to_string(fret);
    }
    return libraryFrom(shapeEntry({.tuning = '"' + tuningId + '"',
                                   .frets = "[" + frets + "]",
                                   .fingers = "[0, 0, 0, 0, 0, 0]",
                                   .openFingers = "[0, 0, 0, 0, 0, 0]",
                                   .barres = "[-1, -1, -1, -1, -1, -1]"}));
}

std::vector<LibraryEntry> entriesFromLibraryOnly(const ShapeLibrary& library, const Tuning& tuning)
{
    auto context = libraryContext();
    context.library = &library;
    context.profile.tuning = tuning;
    return libraryEntries(context, CommonShapeList{.tuning = tuning, .shapes = {}});
}

std::vector<const LibraryEntry*> entriesWithId(const std::vector<LibraryEntry>& entries, const Shape& shape)
{
    return entriesWhere(entries,
                        [&shape](const LibraryEntry& entry) { return standardId(entry.shape) == standardId(shape); });
}

const LibraryEntry& onlyEntryWithId(const std::vector<LibraryEntry>& entries, const Shape& shape)
{
    const auto found = entriesWithId(entries, shape);
    REQUIRE(found.size() == 1);
    return *found.front();
}

theory::ChordGroupSet chordGroupsOf(const std::initializer_list<theory::ChordGroup> groups)
{
    theory::ChordGroupSet set;
    for (const auto group : groups)
    {
        set = set.with(group);
    }
    return set;
}

std::vector<Shape> shapesOf(const std::vector<LibraryCard>& cards)
{
    std::vector<Shape> shapes;
    std::ranges::transform(cards, std::back_inserter(shapes), &LibraryCard::shape);
    return shapes;
}

bool hasCardWithId(const std::vector<LibraryCard>& cards, const Shape& shape)
{
    return std::ranges::any_of(cards,
                               [&](const LibraryCard& card) { return standardId(card.shape) == standardId(shape); });
}

bool hasMovedCardWithId(const std::vector<LibraryCard>& cards, const Shape& shape)
{
    const auto moved = cards | std::views::filter(&LibraryCard::moved) | std::ranges::to<std::vector>();
    return hasCardWithId(moved, shape);
}

std::vector<LibraryCard> cardsFor(const LibraryFilter& filter, const KnownShapes& known = {})
{
    return libraryCards(defaultEntries(), {}, filter, known, libraryContext());
}

std::vector<LibraryCard> cardsFor(const LibraryFilter& filter, const LibraryContext& context,
                                  const std::vector<LibraryEntry>& entries)
{
    return libraryCards(entries, {}, filter, {}, context);
}

bool hasCardWith(const std::vector<LibraryCard>& cards, const Shape& shape)
{
    return std::ranges::contains(cards, shape, &LibraryCard::shape);
}

const LibraryCard& cardWith(const std::vector<LibraryCard>& cards, const Shape& shape)
{
    const auto found = std::ranges::find(cards, shape, &LibraryCard::shape);
    REQUIRE(found != cards.end());
    return *found;
}

LibraryContext contextWithCapoTwo()
{
    auto context = libraryContext();
    context.profile.capo = kCapoTwo;
    return context;
}

bool hasCardNamed(const std::vector<LibraryCard>& cards, const std::string& name)
{
    return std::ranges::contains(cards, name, &LibraryCard::name);
}

bool namesRoot(const std::string& name, const std::string& root)
{
    const auto accidental = name.size() > root.size() ? name[root.size()] : ' ';
    return name.starts_with(root) && accidental != 'b' && accidental != '#';
}

std::int32_t notesRoot(const Shape& shape)
{
    const auto named = notesName(shape, standardTuning());
    REQUIRE(named.has_value());
    return named->chord.root().pitchClass();
}

std::vector<LibraryCard> cardsWithGenerated(const LibraryFilter& filter, const LibraryContext& context,
                                            const std::vector<LibraryEntry>& entries, const KnownShapes& known = {})
{
    const auto chord = searchedChord(filter.search);
    const auto generated = chord ? generatedEntries(*chord, context) : std::vector<LibraryEntry>{};
    return libraryCards(entries, generated, filter, known, context);
}

std::vector<std::ptrdiff_t> entryIndicesOfCards(const std::vector<LibraryCard>& cards, const ShapeCategory category,
                                                const std::vector<LibraryEntry>& entries)
{
    std::vector<std::ptrdiff_t> indices;
    for (const auto& card : cards)
    {
        if (card.category == category)
        {
            const auto entry = std::ranges::find(entries, card.shape, &LibraryEntry::shape);
            indices.push_back(std::distance(entries.begin(), entry));
        }
    }
    return indices;
}

bool hasDoubleAccidental(const std::string& name)
{
    return name.contains("##") || name.contains("bb");
}

bool namesSearchedChord(const std::string& name, const std::string& chord)
{
    return name == chord || (name.starts_with(chord + "/") && name.size() > chord.size() + 1);
}

} // namespace

TEST_CASE("common shapes come first in list order", "[chord-library]")
{
    const auto& entries = defaultEntries();
    const auto commonCount = shippedCommonShapes().standard().shapes.size();

    REQUIRE(entries.size() > commonCount);
    CHECK(std::ranges::all_of(entries | std::views::take(commonCount),
                              [](const LibraryEntry& entry) { return entry.category == ShapeCategory::Common; }));
    CHECK(entries[commonCount].category != ShapeCategory::Common);
    CHECK(entries.front().name == "E");
    CHECK(entries.front().shape == kOpenEShape);
}

TEST_CASE("library shapes are not repeated", "[chord-library]")
{
    std::set<ShapeId> ids;
    for (const auto& entry : defaultEntries())
    {
        CHECK(ids.insert(standardId(entry.shape)).second);
    }
}

TEST_CASE("open shapes are named from their notes", "[chord-library]")
{
    const auto& entries = defaultEntries();

    const auto& slashC = onlyEntryWithId(entries, kSlashCShape);
    CHECK(slashC.category == ShapeCategory::Open);
    CHECK(slashC.name == "Am/C");

    const auto& am7 = onlyEntryWithId(entries, kOpenAm7Shape);
    CHECK(am7.category == ShapeCategory::Common);
    CHECK(am7.name == "Am7");
}

TEST_CASE("common shapes carry the chord they are named for", "[chord-library]")
{
    const auto& entries = defaultEntries();
    const auto& fOverC = onlyEntryWithId(entries, kFOverCShape);

    REQUIRE(fOverC.chord.has_value());
    CHECK(nameOf(*fOverC.chord) == "F/C");
    REQUIRE(fOverC.quality != nullptr);
    CHECK(fOverC.quality->id == "maj");
}

TEST_CASE("movable shapes get caged names in standard tuning", "[chord-library]")
{
    const auto& entries = defaultEntries();

    const auto& eShape = onlyEntryWithId(entries, kEShapeBarre);
    CHECK(eShape.category == ShapeCategory::Movable);
    CHECK(eShape.name == "E-shape major");
    CHECK(onlyEntryWithId(entries, kAShapeBarre).name == "A-shape major");
}

TEST_CASE("other movable shapes are named by chord type only", "[chord-library]")
{
    const auto& entries = defaultEntries();
    const auto& minor = onlyEntryWithId(entries, kBbMinorOverDbShape);

    CHECK(minor.category == ShapeCategory::Movable);
    CHECK(minor.name == "m");
}

TEST_CASE("caged names need strings tuned like standard", "[chord-library]")
{
    const auto library = libraryHolding(kPowerChordShape, "dadgad");
    const auto entries = entriesFromLibraryOnly(library, tuningNamed("dadgad"));

    REQUIRE(entries.size() == 1);
    CHECK(cagedFamily(kPowerChordShape, kSixthString) == 'E');
    CHECK(entries.front().name == "5");
}

TEST_CASE("movable shapes without a chord type keep their note name", "[chord-library]")
{
    const auto library = libraryHolding(kOctaveShape, "standard");
    const auto entries = entriesFromLibraryOnly(library, standardTuning());

    REQUIRE(entries.size() == 1);
    CHECK(entries.front().category == ShapeCategory::Movable);
    CHECK(entries.front().quality == nullptr);
    CHECK(entries.front().name == "G octave");
}

TEST_CASE("library shapes that need other string intervals are left out", "[chord-library]")
{
    const auto dropD = tuningNamed("drop-d");
    auto context = libraryContext();
    context.profile.tuning = dropD;
    const auto* common = shippedCommonShapes().listFor(dropD);
    REQUIRE(common != nullptr);
    const auto entries = libraryEntries(context, *common);

    CHECK(std::ranges::none_of(entries, [](const LibraryEntry& entry) { return entry.shape == kOpenEShape; }));
    CHECK(std::ranges::count(entries, kOpenDShape, &LibraryEntry::shape) == 1);
}

TEST_CASE("caged family follows the root position", "[chord-library]")
{
    CHECK(cagedFamily(kEShapeBarre, kSixthString) == 'E');
    CHECK(cagedFamily(Shape{{4, 3, 1, 1, 1, 4}}, kSixthString) == 'G');
    CHECK(cagedFamily(kAShapeBarre, kFifthString) == 'A');
    CHECK(cagedFamily(Shape{{-1, 4, 3, 1, 2, 1}}, kFifthString) == 'C');
    CHECK(cagedFamily(Shape{{-1, -1, 1, 3, 4, 3}}, kFourthString) == 'D');
    CHECK(cagedFamily(Shape{{-1, -1, -1, 2, 3, 2}}, kThirdString) == std::nullopt);
}

TEST_CASE("movable shapes start with the major and minor barres", "[chord-library]")
{
    const auto& entries = defaultEntries();
    const auto movable = entriesIn(entries, ShapeCategory::Movable);
    REQUIRE(movable.size() >= kStandardBarres.size());

    for (std::size_t i = 0; i < kStandardBarres.size(); ++i)
    {
        CHECK(standardId(movable[i]->shape) == standardId(kStandardBarres[i]));
    }
}

TEST_CASE("movable variations go simplest chord type first", "[chord-library]")
{
    const auto& entries = defaultEntries();
    const auto movable = entriesIn(entries, ShapeCategory::Movable);
    const auto firstVariation = std::ranges::find_if_not(movable, isRootPositionTriad);
    REQUIRE(firstVariation != movable.end());

    CHECK(std::ranges::none_of(firstVariation, movable.end(), isRootPositionTriad));
    const auto complexities =
        std::ranges::subrange(firstVariation, movable.end()) |
        std::views::filter([](const LibraryEntry* entry) { return entry->quality != nullptr; }) |
        std::views::transform([](const LibraryEntry* entry) { return entry->quality->complexity; }) |
        std::ranges::to<std::vector>();
    CHECK(std::ranges::is_sorted(complexities));
}

TEST_CASE("open shapes fret at least two notes", "[chord-library]")
{
    const auto& entries = defaultEntries();
    const auto open = entriesIn(entries, ShapeCategory::Open);

    CHECK_FALSE(open.empty());
    for (const auto* entry : open)
    {
        CHECK(std::ranges::count_if(entry->shape.frets, [](const std::int32_t fret) { return fret > 0; }) >= 2);
    }
    CHECK(entriesWithId(entries, kOneFrettedNoteShape).empty());
}

TEST_CASE("open shapes list plain triads first", "[chord-library]")
{
    const auto& entries = defaultEntries();
    const auto open = entriesIn(entries, ShapeCategory::Open);

    const auto firstVariation = std::ranges::find_if_not(open, isPlainTriad);
    REQUIRE(firstVariation != open.begin());
    CHECK(std::ranges::none_of(firstVariation, open.end(), isPlainTriad));
    for (const auto* triad : std::ranges::subrange(open.begin(), firstVariation))
    {
        CHECK(triad->shape.highestFret().value_or(0) <= kPlainTriadHighestFret);
    }
    const auto highA = std::ranges::find(open, kHighOpenAShape, &LibraryEntry::shape);
    REQUIRE(highA != open.end());
    CHECK(highA >= firstVariation);
    const auto triadDifficulties = std::ranges::subrange(open.begin(), firstVariation) |
                                   std::views::transform([](const LibraryEntry* entry) { return entry->difficulty; }) |
                                   std::ranges::to<std::vector>();
    CHECK(std::ranges::is_sorted(triadDifficulties));
}

TEST_CASE("open variations go simplest chord type first", "[chord-library]")
{
    const auto& entries = defaultEntries();
    const auto open = entriesIn(entries, ShapeCategory::Open);
    const auto firstVariation = std::ranges::find_if_not(open, isPlainTriad);

    const LibraryEntry* previous = nullptr;
    for (auto it = firstVariation; it != open.end(); ++it)
    {
        const auto* entry = *it;
        if (previous != nullptr)
        {
            REQUIRE((previous->quality == nullptr) <= (entry->quality == nullptr));
            if (previous->quality != nullptr && entry->quality != nullptr)
            {
                CHECK(previous->quality->complexity <= entry->quality->complexity);
                if (previous->quality->complexity == entry->quality->complexity)
                {
                    CHECK(previous->difficulty <= entry->difficulty);
                }
            }
            else if (previous->quality == nullptr)
            {
                CHECK(previous->difficulty <= entry->difficulty);
            }
        }
        previous = entry;
    }
}

TEST_CASE("shapes stay below the highest fret above the capo", "[chord-library]")
{
    auto context = libraryContext();
    context.profile.capo = kCapoTen;
    const auto fretsAboveCapo = context.profile.highestFret - context.profile.capo;
    const auto entries = standardEntries(context);

    CHECK(entriesWithId(entries, kOpenGShape).empty());
    CHECK(onlyEntryWithId(entries, kOpenEShape).category == ShapeCategory::Common);
    for (const auto& entry : entries)
    {
        CHECK(entry.shape.highestFret().value_or(0) <= fretsAboveCapo);
    }
}

TEST_CASE("capo 2 names open e as f sharp", "[chord-library]")
{
    CHECK(standardEntries(contextWithCapoTwo()).front().name == "F#");
}

TEST_CASE("cards name their chord under the capo", "[chord-library]")
{
    const auto context = contextWithCapoTwo();
    const auto cards = cardsFor({}, context, standardEntries(context));

    const auto& openE = cardWith(cards, kOpenEShape);
    CHECK(openE.name == "F#");
    CHECK(openE.nameUnderCapo == "E");
    const auto& slashC = cardWith(cards, kSlashCShape);
    CHECK(slashC.name == "Bm/D");
    CHECK(slashC.nameUnderCapo == "Am/C");
    const auto& openAm7 = cardWith(cards, kOpenAm7Shape);
    CHECK(openAm7.name == "Bm7");
    CHECK(openAm7.nameUnderCapo == "Am7");
}

TEST_CASE("cards without a capo have no name under it", "[chord-library]")
{
    CHECK(std::ranges::all_of(cardsFor({}), &std::string::empty, &LibraryCard::nameUnderCapo));
    CHECK(std::ranges::all_of(cardsFor(LibraryFilter{.search = "Bm9"}), &std::string::empty,
                              &LibraryCard::nameUnderCapo));
}

TEST_CASE("a name under the capo is the name of the shape without a capo", "[chord-library]")
{
    const auto& entries = defaultEntries();
    for (const auto& entry : standardEntries(contextWithCapoTwo()))
    {
        if (entry.nameUnderCapo.empty())
        {
            continue;
        }
        INFO(entry.name);
        CHECK(entry.nameUnderCapo == onlyEntryWithId(entries, entry.shape).name);
    }
}

TEST_CASE("shapes for any root have no name under the capo", "[chord-library]")
{
    const auto context = contextWithCapoTwo();
    const auto cards = cardsFor(LibraryFilter{.show = ShowFilter::Movable}, context, standardEntries(context));

    CHECK(hasCardNamed(cards, "E-shape major"));
    CHECK(std::ranges::all_of(cards | std::views::filter(canMoveToAnyRoot), &std::string::empty,
                              &LibraryCard::nameUnderCapo));
}

TEST_CASE("a chord search goes by the sounding chord", "[chord-library]")
{
    const auto context = contextWithCapoTwo();
    const auto cards = cardsFor(LibraryFilter{.search = "F#"}, context, standardEntries(context));

    CHECK(cardWith(cards, kOpenEShape).nameUnderCapo == "E");
    REQUIRE(std::ranges::any_of(cards, &LibraryCard::moved));
    for (const auto& card : cards)
    {
        INFO(card.name);
        CHECK(namesSearchedChord(card.name, "F#"));
        CHECK(namesSearchedChord(card.nameUnderCapo, "E"));
    }
}

TEST_CASE("the root filter goes by the sounding chord", "[chord-library]")
{
    const auto context = contextWithCapoTwo();
    const auto cards = cardsFor(LibraryFilter{.rootPitchClass = kPitchClassB}, context, standardEntries(context));

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::moved));
    for (const auto& card : cards)
    {
        INFO(card.name);
        CHECK(namesRoot(card.name, "B"));
        CHECK(namesRoot(card.nameUnderCapo, "A"));
    }
}

TEST_CASE("known counts split open and movable shapes", "[chord-library]")
{
    const KnownShapes known{standardId(kOpenEShape), standardId(kFOverCShape), standardId(kEShapeBarre)};

    CHECK(countKnown(known, standardTuning()) == KnownCounts{.open = 1, .movable = 2});
    CHECK(countKnown(known, tuningNamed("dadgad")) == KnownCounts{});
}

TEST_CASE("searching bm9 finds movable shapes rooted on b", "[chord-library]")
{
    const auto context = libraryContext();
    const auto bm9 = chordOf("Bm9");
    const auto cards = cardsFor(LibraryFilter{.search = "Bm9"});

    REQUIRE_FALSE(cards.empty());
    CHECK(std::ranges::all_of(cards, [&](const LibraryCard& card) { return playsChord(card.shape, bm9, context); }));
    CHECK(std::ranges::any_of(cards, [](const LibraryCard& card) { return card.moved && card.name == "Bm9"; }));
}

TEST_CASE("searching c6 finds the am7 shape", "[chord-library]")
{
    CHECK(hasCardWith(cardsFor(LibraryFilter{.search = "C6"}), kOpenAm7Shape));
}

TEST_CASE("a chord search on a slash chord needs that bass", "[chord-library]")
{
    const auto cards = cardsFor(LibraryFilter{.search = "C/G"});

    CHECK(hasCardWith(cards, kCOverGShape));
    CHECK_FALSE(hasCardWith(cards, kOpenCShape));
}

TEST_CASE("chord groups keep shapes whose types are in them", "[chord-library]")
{
    const auto cards = cardsFor(LibraryFilter{.chordGroups = chordGroupsOf({theory::ChordGroup::Sevenths})});

    CHECK(hasCardNamed(cards, "Em7"));
    CHECK(hasCardNamed(cards, "Am7"));
    CHECK(hasCardNamed(cards, "E-shape m7"));
    CHECK_FALSE(hasCardNamed(cards, "E"));
    CHECK(std::ranges::none_of(cards, &LibraryCard::moved));
}

TEST_CASE("the open category includes common open shapes", "[chord-library]")
{
    const auto open = cardsFor(LibraryFilter{.show = ShowFilter::Open});
    const auto movable = cardsFor(LibraryFilter{.show = ShowFilter::Movable});

    CHECK(hasCardWith(open, kOpenEShape));
    CHECK_FALSE(hasCardWith(open, kFOverCShape));
    CHECK(hasCardWith(movable, kFOverCShape));
    CHECK_FALSE(hasCardWith(movable, kOpenEShape));
}

TEST_CASE("neck position skips unmoved movable shapes", "[chord-library]")
{
    const auto cards = cardsFor(LibraryFilter{.position = NeckPosition::HighFrets});

    CHECK(std::ranges::any_of(cards, canMoveToAnyRoot));
    CHECK_FALSE(hasCardWith(cards, kOpenEShape));
    for (const auto& card : cards)
    {
        if (!canMoveToAnyRoot(card))
        {
            CHECK(card.shape.lowestFret().value_or(0) >= kHighFretsStart);
            CHECK_FALSE(card.shape.usesOpenStrings());
        }
    }
}

TEST_CASE("known only keeps known shapes", "[chord-library]")
{
    const KnownShapes known{standardId(kOpenEShape), standardId(kEShapeBarre)};
    const auto cards = cardsFor(LibraryFilter{.known = KnownFilter::Known}, known);

    REQUIRE(cards.size() == known.size());
    CHECK(std::ranges::all_of(cards, &LibraryCard::known));
    CHECK(hasCardWith(cards, kOpenEShape));
}

TEST_CASE("not yet drops known shapes", "[chord-library]")
{
    const KnownShapes known{standardId(kOpenEShape), standardId(kEShapeBarre)};
    const auto cards = cardsFor(LibraryFilter{.known = KnownFilter::NotKnown}, known);

    CHECK_FALSE(cards.empty());
    CHECK(std::ranges::none_of(cards, &LibraryCard::known));
    CHECK(std::ranges::none_of(cards, [&](const LibraryCard& card) { return known.contains(standardId(card.shape)); }));
}

TEST_CASE("text that matches nothing gives no cards", "[chord-library]")
{
    CHECK(cardsFor(LibraryFilter{.search = "zzz"}).empty());
}

TEST_CASE("text search ignores case", "[chord-library]")
{
    const auto cards = cardsFor(LibraryFilter{.search = "e-SHAPE"});

    CHECK(hasCardNamed(cards, "E-shape major"));
    CHECK(std::ranges::all_of(cards, canMoveToAnyRoot));
}

TEST_CASE("text search reads typed accidentals as sharp and flat signs", "[chord-library]")
{
    auto context = libraryContext();
    context.options.accidentals = theory::Accidentals::Unicode;
    const auto entries = standardEntries(context);
    const auto shapesFor = [&](const std::string& search)
    { return shapesOf(cardsFor(LibraryFilter{.search = search}, context, entries)); };

    REQUIRE_FALSE(shapesFor("maj7♯11").empty());
    CHECK(shapesFor("maj7#11") == shapesFor("maj7♯11"));
    REQUIRE_FALSE(shapesFor("m7♭5").empty());
    CHECK(shapesFor("m7b5") == shapesFor("m7♭5"));
}

TEST_CASE("a shape that cannot be moved below the highest fret is dropped", "[chord-library]")
{
    auto context = libraryContext();
    context.profile.capo = kCapoNine;
    const auto fretsAboveCapo = context.profile.highestFret - context.profile.capo;
    const auto cards = cardsFor(LibraryFilter{.search = "Bm9"}, context, standardEntries(context));

    REQUIRE_FALSE(cards.empty());
    for (const auto& card : cards)
    {
        CHECK(card.shape.highestFret().value_or(0) <= fretsAboveCapo);
    }
}

TEST_CASE("generated shapes are not repeated after library shapes", "[chord-library]")
{
    const auto context = libraryContext();
    const auto generated = generatedEntries(chordOf("Bm9"), context);
    REQUIRE_FALSE(generated.empty());
    const auto cards = libraryCards(defaultEntries(), generated, LibraryFilter{.search = "Bm9"}, {}, context);

    std::set<Shape> shapes;
    CHECK(std::ranges::all_of(cards, [&](const LibraryCard& card) { return shapes.insert(card.shape).second; }));
    const auto firstGenerated = std::ranges::find(cards, ShapeCategory::Generated, &LibraryCard::category);
    REQUIRE(firstGenerated != cards.end());
    CHECK(std::all_of(firstGenerated, cards.end(),
                      [](const LibraryCard& card) { return card.category == ShapeCategory::Generated; }));
}

TEST_CASE("generated shapes stay inside the player's hand span", "[chord-library]")
{
    const auto widestSpan = [](const std::vector<LibraryEntry>& entries)
    {
        return std::ranges::max(entries |
                                std::views::transform([](const LibraryEntry& entry) { return entry.shape.span(); }));
    };
    auto context = libraryContext();
    REQUIRE(widestSpan(generatedEntries(chordOf("Bm9"), context)) > kSmallHandSpan);

    context.profile.maxSpan = kSmallHandSpan;
    const auto entries = generatedEntries(chordOf("Bm9"), context);

    REQUIRE_FALSE(entries.empty());
    CHECK(widestSpan(entries) <= kSmallHandSpan);
}

TEST_CASE("root and neck position move movable shapes inside the range", "[chord-library]")
{
    auto context = libraryContext();
    context.profile.highestFret = kHighestFretUpTheNeck;
    const LibraryFilter filter{.rootPitchClass = kPitchClassB, .position = NeckPosition::HighFrets};
    const auto cards = cardsFor(filter, context, standardEntries(context));

    CHECK(hasMovedCardWithId(cards, kEShapeBarre));
    CHECK(hasMovedCardWithId(cards, kAShapeBarre));
    for (const auto& card : cards | std::views::filter(&LibraryCard::moved))
    {
        CHECK(card.shape.lowestFret().value_or(0) >= kHighFretsStart);
        CHECK(notesRoot(card.shape) == kPitchClassB);
    }
}

TEST_CASE("a chord search finds movable shapes inside the neck position", "[chord-library]")
{
    auto context = libraryContext();
    context.profile.highestFret = kHighestFretUpTheNeck;
    const LibraryFilter filter{.search = "B", .position = NeckPosition::HighFrets};
    const auto cards = cardsFor(filter, context, standardEntries(context));

    CHECK(hasMovedCardWithId(cards, kEShapeBarre));
    CHECK(hasMovedCardWithId(cards, kAShapeBarre));
    for (const auto& card : cards)
    {
        CHECK(card.shape.lowestFret().value_or(0) >= kHighFretsStart);
    }
}

TEST_CASE("a chord type in two groups shows with either", "[chord-library]")
{
    const auto sevenths = cardsFor(LibraryFilter{.chordGroups = chordGroupsOf({theory::ChordGroup::Sevenths})});
    const auto suspended = cardsFor(LibraryFilter{.chordGroups = chordGroupsOf({theory::ChordGroup::Suspended})});

    CHECK(hasCardNamed(sevenths, "A7sus4"));
    CHECK(hasCardNamed(suspended, "A7sus4"));
}

TEST_CASE("several chord groups show the cards of each", "[chord-library]")
{
    const auto cards = cardsFor(
        LibraryFilter{.chordGroups = chordGroupsOf({theory::ChordGroup::Power, theory::ChordGroup::Sevenths})});

    CHECK(hasCardNamed(cards, "E5"));
    CHECK(hasCardNamed(cards, "Em7"));
    CHECK_FALSE(hasCardNamed(cards, "E"));
}

TEST_CASE("picking a chord group hides shapes without a chord type", "[chord-library]")
{
    const auto library = libraryHolding(kOctaveShape, "standard");
    const auto entries = entriesFromLibraryOnly(library, standardTuning());
    const LibraryFilter powerChords{.chordGroups = chordGroupsOf({theory::ChordGroup::Power})};

    CHECK(hasCardWithId(cardsFor(LibraryFilter{}, libraryContext(), entries), kOctaveShape));
    CHECK(cardsFor(powerChords, libraryContext(), entries).empty());
}

TEST_CASE("no picked chord group shows every chord", "[chord-library]")
{
    const auto cards = cardsFor(LibraryFilter{.chordGroups = {}});

    CHECK(hasCardNamed(cards, "E"));
    CHECK(hasCardNamed(cards, "Em7"));
    CHECK(hasCardNamed(cards, "A7sus4"));
}

TEST_CASE("search text narrows a root and chord group filter", "[chord-library]")
{
    const LibraryFilter filter{.search = "E-shape",
                               .rootPitchClass = kPitchClassB,
                               .chordGroups = chordGroupsOf({theory::ChordGroup::Sevenths})};
    const auto cards = cardsFor(filter);

    REQUIRE(hasMovedCardWithId(cards, kEShapeMinorSeventhBarre));
    CHECK(std::ranges::all_of(cards, &LibraryCard::moved));
    CHECK(std::ranges::all_of(cards, [](const LibraryCard& card) { return notesRoot(card.shape) == kPitchClassB; }));
}

TEST_CASE("root c sharp names every card c sharp", "[chord-library]")
{
    const auto context = libraryContext();
    const auto cards = cardsFor(LibraryFilter{.rootPitchClass = kPitchClassCSharp,
                                              .chordGroups = chordGroupsOf({theory::ChordGroup::MajorMinor})},
                                context, standardEntries(context));

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::moved));
    for (const auto& card : cards)
    {
        INFO(card.name);
        CHECK(namesRoot(card.name, "C#"));
    }
}

TEST_CASE("root alone names moved shapes b flat", "[chord-library]")
{
    const auto context = libraryContext();
    const auto cards = cardsFor(LibraryFilter{.rootPitchClass = kPitchClassBFlat}, context, standardEntries(context));

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::moved));
    for (const auto& card : cards | std::views::filter(&LibraryCard::moved))
    {
        INFO(card.name);
        CHECK(namesRoot(card.name, "Bb"));
    }
}

TEST_CASE("search ignores surrounding spaces", "[chord-library]")
{
    const auto bm9 = cardsFor(LibraryFilter{.search = "Bm9"});

    REQUIRE_FALSE(bm9.empty());
    CHECK(shapesOf(cardsFor(LibraryFilter{.search = "Bm9 "})) == shapesOf(bm9));
    CHECK(shapesOf(cardsFor(LibraryFilter{.search = "   "})) == shapesOf(cardsFor(LibraryFilter{.search = ""})));
}

TEST_CASE("a lowercase note letter starts a chord search", "[chord-library]")
{
    CHECK(searchedChord("bm9") == chordOf("Bm9"));
    CHECK(shapesOf(cardsFor(LibraryFilter{.search = "bm9"})) == shapesOf(cardsFor(LibraryFilter{.search = "Bm9"})));
}

TEST_CASE("moved movable shapes keep the barres first", "[chord-library]")
{
    const auto cards = cardsFor(LibraryFilter{.search = "C"});
    const auto moved = std::ranges::find_if(cards, &LibraryCard::moved);
    REQUIRE(std::distance(moved, cards.end()) > 1);

    CHECK(moved[0].shape == kEShapeBarre.movedBy(kCBarreMove));
    CHECK(moved[1].shape == kAShapeBarre.movedBy(kAShapeCMove));
}

TEST_CASE("a shape one string apart with the same finger count is left out", "[chord-library]")
{
    const auto cards = cardsFor({});

    CHECK(hasCardWith(cards, kOpenEShape));
    CHECK_FALSE(hasCardWith(cards, kEOverBShape));
    CHECK_FALSE(hasCardWith(cards, kAOverEShape));
    CHECK_FALSE(hasCardWithId(cards, kAShapeMinorWithoutTopString));
}

TEST_CASE("a shape one string apart with another finger count stays", "[chord-library]")
{
    const auto inversion = GENERATE(kCOverGShape, kCOverEShape, kDOverAShape, kGOverBShape);
    const auto cards = cardsFor(LibraryFilter{.rootPitchClass = notesRoot(inversion)});

    CHECK(hasCardWith(cards, inversion));
}

TEST_CASE("a generated shape one string apart from a listed shape is left out", "[chord-library]")
{
    const auto context = libraryContext();
    REQUIRE(std::ranges::contains(generatedEntries(chordOf("C"), context), kOpenCWithoutSecondStringShape,
                                  &LibraryEntry::shape));
    const auto cards = cardsWithGenerated(LibraryFilter{.search = "C"}, context, defaultEntries());

    CHECK(hasCardWith(cards, kOpenCShape));
    CHECK_FALSE(hasCardWith(cards, kOpenCWithoutSecondStringShape));
}

TEST_CASE("a shape two strings apart from a listed shape stays", "[chord-library]")
{
    const auto cards = cardsFor({});

    CHECK(hasCardWithId(cards, kSmallFShape));
}

TEST_CASE("a slash chord search finds a shape left out of the full list", "[chord-library]")
{
    CHECK(hasCardWith(cardsFor(LibraryFilter{.search = "E/B"}), kEOverBShape));
}

TEST_CASE("a known shape one string apart from a listed shape stays", "[chord-library]")
{
    const KnownShapes known{standardId(kOpenEShape), standardId(kEOverBShape)};
    const auto knownFilter = GENERATE(KnownFilter::All, KnownFilter::Known);
    const auto cards = cardsFor(LibraryFilter{.rootPitchClass = notesRoot(kOpenEShape), .known = knownFilter}, known);

    CHECK(hasCardWith(cards, kOpenEShape));
    CHECK(hasCardWith(cards, kEOverBShape));
}

TEST_CASE("a known shape still hides an unknown shape one string apart", "[chord-library]")
{
    const KnownShapes known{standardId(kOpenEShape)};

    CHECK_FALSE(hasCardWith(cardsFor({}, known), kEOverBShape));
}

TEST_CASE("a known shape from outside the library is listed", "[chord-library]")
{
    REQUIRE(entriesWithId(defaultEntries(), kCOverGWithTopGShape).empty());
    const KnownShapes known{standardId(kCOverGWithTopGShape)};
    const auto knownFilter = GENERATE(KnownFilter::All, KnownFilter::Known);
    const auto cards = cardsFor(LibraryFilter{.rootPitchClass = notesRoot(kOpenCShape), .known = knownFilter}, known);

    const auto& card = cardWith(cards, kCOverGWithTopGShape);
    CHECK(card.known);
    CHECK(card.name == "C/G");
    CHECK(card.category == ShapeCategory::Open);
}

TEST_CASE("a known movable shape from outside the library moves to the root", "[chord-library]")
{
    REQUIRE(entriesWithId(defaultEntries(), kMovableCOverGShape).empty());
    const KnownShapes known{standardId(kMovableCOverGShape)};
    const auto cards = cardsFor(LibraryFilter{.rootPitchClass = notesRoot(kOpenDShape)}, known);

    CHECK(cardWith(cards, kMovableDOverAShape).category == ShapeCategory::Movable);
}

TEST_CASE("a known shape with the pattern of a common chord moves to the root", "[chord-library]")
{
    const KnownShapes known{standardId(kCSharpDiminishedShape)};
    const auto knownFilter = GENERATE(KnownFilter::All, KnownFilter::Known);
    const auto cards =
        cardsFor(LibraryFilter{.rootPitchClass = notesRoot(kCSharpDiminishedShape), .known = knownFilter}, known);

    CHECK(hasCardWith(cards, kCSharpDiminishedShape));
}

TEST_CASE("a known common chord is listed once", "[chord-library]")
{
    const KnownShapes known{standardId(kCommonBDiminishedShape)};
    const auto root = GENERATE(std::optional<std::int32_t>{}, notesRoot(kCommonBDiminishedShape));
    const auto cards = cardsFor(LibraryFilter{.rootPitchClass = root, .known = KnownFilter::Known}, known);

    REQUIRE(cards.size() == 1);
    CHECK(cards.front().shape == kCommonBDiminishedShape);
    CHECK(cards.front().category == ShapeCategory::Common);
}

TEST_CASE("a known shape above the highest fret is not listed", "[chord-library]")
{
    auto context = libraryContext();
    const KnownShapes known{standardId(kHighOpenCShape)};
    REQUIRE(hasCardWith(libraryCards({}, {}, {}, known, context), kHighOpenCShape));
    context.profile.highestFret = kHighestFretOnShortNeck;

    CHECK_FALSE(hasCardWith(libraryCards({}, {}, {}, known, context), kHighOpenCShape));
}

TEST_CASE("common chords and generated shapes keep their order", "[chord-library]")
{
    const auto context = libraryContext();
    const auto generated = generatedEntries(chordOf("C"), context);
    const auto searched = cardsWithGenerated(LibraryFilter{.search = "C"}, context, defaultEntries());

    const auto commonEntryIndices = entryIndicesOfCards(cardsFor({}), ShapeCategory::Common, defaultEntries());
    const auto generatedEntryIndices = entryIndicesOfCards(searched, ShapeCategory::Generated, generated);
    REQUIRE(commonEntryIndices.size() > 1);
    REQUIRE(generatedEntryIndices.size() > 1);
    CHECK(std::ranges::is_sorted(commonEntryIndices));
    CHECK(std::ranges::is_sorted(generatedEntryIndices));
}

TEST_CASE("a known shape from outside the library is listed once in a search", "[chord-library]")
{
    const auto context = libraryContext();
    REQUIRE(
        std::ranges::contains(generatedEntries(chordOf("C/G"), context), kCOverGWithTopGShape, &LibraryEntry::shape));
    const KnownShapes known{standardId(kCOverGWithTopGShape)};
    const auto cards = cardsWithGenerated(LibraryFilter{.search = "C/G"}, context, defaultEntries(), known);

    CHECK(std::ranges::count(cards, kCOverGWithTopGShape, &LibraryCard::shape) == 1);
    CHECK(cardWith(cards, kCOverGWithTopGShape).category == ShapeCategory::Open);
    CHECK(std::ranges::is_sorted(cards, {}, &LibraryCard::category));
}

TEST_CASE("known shapes from outside the library hide no other shape", "[chord-library]")
{
    const auto context = libraryContext();
    KnownShapes known;
    for (const auto& entry : generatedEntries(chordOf(GENERATE("C", "C/E", "Am", "E7")), context))
    {
        known.insert(standardId(entry.shape));
    }
    const auto filter = GENERATE(LibraryFilter{}, LibraryFilter{.search = "C"},
                                 LibraryFilter{.rootPitchClass = notesRoot(kOpenCShape)});
    const auto cards = cardsWithGenerated(filter, context, defaultEntries(), known);

    for (const auto& card : cardsWithGenerated(filter, context, defaultEntries()))
    {
        INFO(formatShape(card.shape));
        CHECK(hasCardWith(cards, card.shape));
    }
}

TEST_CASE("a known triad from outside the library comes before sevenths", "[chord-library]")
{
    REQUIRE(entriesWithId(defaultEntries(), kOpenCWithTopGShape).empty());
    const auto shapes = shapesOf(cardsFor({}, KnownShapes{standardId(kOpenCWithTopGShape)}));

    const auto triad = std::ranges::find(shapes, kOpenCWithTopGShape);
    const auto seventh = std::ranges::find(shapes, kOpenDDiminishedSeventhShape);
    REQUIRE(seventh != shapes.end());
    CHECK(triad < seventh);
}

TEST_CASE("a known shape made for other string intervals is not listed", "[chord-library]")
{
    const KnownShapes known{ShapeId::of(kCOverGWithTopGShape, tuningNamed("dadgad"))};

    CHECK_FALSE(hasCardWith(cardsFor({}, known), kCOverGWithTopGShape));
}

TEST_CASE("cards mark the strings that sound the root", "[chord-library]")
{
    const auto cards = cardsFor({});
    const auto openE = std::ranges::find(cards, kOpenEShape, &LibraryCard::shape);
    REQUIRE(openE != cards.end());

    CHECK(openE->rootStrings == std::vector{kSixthString, kFourthString, kFirstString});
}

TEST_CASE("searched cards mark the searched root", "[chord-library]")
{
    const auto cards = cardsFor(LibraryFilter{.search = "C6"});
    const auto c6 = std::ranges::find(cards, kOpenAm7Shape, &LibraryCard::shape);
    REQUIRE(c6 != cards.end());

    CHECK(c6->rootStrings == std::vector{kSecondString});
}

TEST_CASE("a filtered out shape leaves its near-copy listed", "[chord-library]")
{
    const KnownShapes known{standardId(kEOverBShape)};

    CHECK(hasCardWith(cardsFor(LibraryFilter{.known = KnownFilter::Known}, known), kEOverBShape));
}

TEST_CASE("a chord search names every moved shape as that chord", "[chord-library]")
{
    const auto cards = cardsFor(LibraryFilter{.search = "Bm9"});

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::moved));
    for (const auto& card : cards | std::views::filter(&LibraryCard::moved))
    {
        INFO(card.name);
        CHECK(namesSearchedChord(card.name, "Bm9"));
    }
}

TEST_CASE("root alone finds and names movable shapes on that root", "[chord-library]")
{
    const auto cards = cardsFor(LibraryFilter{.rootPitchClass = kPitchClassB});

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::moved));
    for (const auto& card : cards | std::views::filter(&LibraryCard::moved))
    {
        INFO(card.name);
        CHECK(card.category == ShapeCategory::Movable);
        CHECK(notesRoot(card.shape) == kPitchClassB);
        CHECK(namesRoot(card.name, "B"));
    }
}

TEST_CASE("movable shapes sound at least four strings", "[chord-library]")
{
    const auto& entries = defaultEntries();

    CHECK(entriesWithId(entries, kThreeStringFragment).empty());
    for (const auto* entry : entriesIn(entries, ShapeCategory::Movable))
    {
        CHECK(entry->shape.soundingCount() >= kMinMovableStrings);
    }
}

TEST_CASE("c sharp add sharp nine has no double accidental", "[chord-library]")
{
    const auto context = libraryContext();
    const auto cards = cardsWithGenerated(LibraryFilter{.search = "C#add#9"}, context, standardEntries(context));

    REQUIRE_FALSE(cards.empty());
    for (const auto& card : cards)
    {
        INFO(card.name << " " << formatShape(card.shape));
        CHECK_FALSE(hasDoubleAccidental(card.name));
    }
}

TEST_CASE("a g sharp minor search names every card g sharp minor", "[chord-library]")
{
    const auto cards = cardsWithGenerated(LibraryFilter{.search = "G#m"}, libraryContext(), defaultEntries());

    REQUIRE(std::ranges::any_of(cards, std::not_fn(&LibraryCard::moved)));
    for (const auto& card : cards)
    {
        INFO(card.name << " " << formatShape(card.shape));
        CHECK(namesSearchedChord(card.name, "G#m"));
        CHECK_FALSE(card.name.contains('b'));
    }
}

TEST_CASE("a chord search names a card without the root in the bass as a slash chord", "[chord-library]")
{
    const auto cards = cardsWithGenerated(LibraryFilter{.search = "G#m"}, libraryContext(), defaultEntries());

    CHECK(hasCardNamed(cards, "G#m/B"));
}

TEST_CASE("library names never use double accidentals", "[chord-library]")
{
    const auto context = libraryContext();
    const auto entries = standardEntries(context);
    for (std::int32_t root = 0; root < theory::kSemitonesPerOctave; ++root)
    {
        for (const auto spelling : {theory::SpellingPolicy::Sharps, theory::SpellingPolicy::Flats})
        {
            const auto rootName = theory::formatNote(theory::spell(root, {}, spelling));
            for (const auto* symbol : {"", "m", "7", "m7", "add9", "sus4"})
            {
                for (const auto& card :
                     cardsWithGenerated(LibraryFilter{.search = rootName + symbol}, context, entries))
                {
                    INFO(rootName << symbol << " " << card.name << " " << formatShape(card.shape));
                    CHECK_FALSE(hasDoubleAccidental(card.name));
                }
            }
        }
        for (const auto& card : cardsFor(LibraryFilter{.rootPitchClass = root}, context, entries))
        {
            INFO(root << " " << card.name << " " << formatShape(card.shape));
            CHECK_FALSE(hasDoubleAccidental(card.name));
        }
    }
}

TEST_CASE("a typed double accidental searches by the simpler name", "[chord-library]")
{
    CHECK(searchedChord("C##m") == chordOf("Dm"));
}
