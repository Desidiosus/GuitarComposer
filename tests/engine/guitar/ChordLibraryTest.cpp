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
const Shape kOpenEGrip{{0, 2, 2, 1, 0, 0}};
const Shape kSlashCGrip{{-1, 3, 2, 2, 1, 0}};
const Shape kOpenAm7Grip{{-1, 0, 2, 0, 1, 0}};
const Shape kEShapeBarre{{1, 3, 3, 2, 1, 1}};
const Shape kAShapeBarre{{-1, 1, 3, 3, 3, 1}};
const Shape kEShapeMinorSeventhBarre{{1, 3, 1, 1, 1, 1}};
const Shape kFOverCGrip{{-1, 3, 3, 2, 1, -1}};
const Shape kOpenGGrip{{3, 2, 0, 0, 3, 3}};
const Shape kOpenDGrip{{-1, -1, 0, 2, 3, 2}};
const Shape kBbMinorOverDbGrip{{-1, 4, 3, 3, 2, -1}};
const Shape kOctaveGrip{{3, -1, 5, -1, 8, 3}};
const Shape kPowerChordGrip{{3, 3, 3, -1, 3, 3}};
const Shape kThreeStringFragment{{-1, -1, -1, 1, 1, 1}};
const Shape kOpenCGrip{{-1, 3, 2, 0, 1, 0}};
const Shape kCOverGGrip{{3, 3, 2, 0, 1, 0}};
const Shape kEOverBGrip{{-1, 2, 2, 1, 0, 0}};
const Shape kSmallFGrip{{-1, -1, 3, 2, 1, 1}};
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
constexpr std::int32_t kMinMovableStrings = 4;
constexpr std::int32_t kSmallHandSpan = 3;
constexpr std::int32_t kPlainTriadHighestFret = 5;
const Shape kHighOpenAGrip{{-1, 0, 7, 9, 10, 9}};

LibraryContext standardContext()
{
    LibraryContext context;
    context.catalogue = &shippedCatalogue();
    context.library = &shippedShapes();
    return context;
}

std::vector<Grip> standardGrips(const LibraryContext& context)
{
    return libraryGrips(context, shippedCommonShapes().standard());
}

const std::vector<Grip>& defaultGrips()
{
    static const auto kGrips = standardGrips(standardContext());
    return kGrips;
}

const Shape kOneFrettedNoteGrip{{3, -1, 0, 0, 0, 0}};

std::vector<const Grip*> gripsWhere(const std::vector<Grip>& grips, const std::function<bool(const Grip&)>& predicate)
{
    std::vector<const Grip*> found;
    for (const auto& grip : grips)
    {
        if (predicate(grip))
        {
            found.push_back(&grip);
        }
    }
    return found;
}

std::vector<const Grip*> gripsIn(const std::vector<Grip>& grips, const CardSection section)
{
    return gripsWhere(grips, [section](const Grip& grip) { return grip.section == section; });
}

bool isRootPositionTriad(const Grip* grip)
{
    if (grip->quality == nullptr || !grip->chord || (grip->quality->id != "maj" && grip->quality->id != "m"))
    {
        return false;
    }
    return grip->shape.bassPitchClass(Profile{}) == grip->chord->root().pitchClass();
}

bool isPlainTriad(const Grip* grip)
{
    return isRootPositionTriad(grip) && grip->shape.highestFret().value_or(0) <= kPlainTriadHighestFret;
}

ShapeLibrary libraryHolding(const Shape& shape, const std::string& tuningId)
{
    std::string frets;
    for (const auto fret : shape.frets)
    {
        frets += (frets.empty() ? "" : ", ") + std::to_string(fret);
    }
    const auto json = shapesJson(shapeEntry({.tuning = '"' + tuningId + '"',
                                             .frets = "[" + frets + "]",
                                             .fingers = "[0, 0, 0, 0, 0, 0]",
                                             .openFingers = "[0, 0, 0, 0, 0, 0]",
                                             .barres = "[-1, -1, -1, -1, -1, -1]"}));
    return ShapeLibrary::fromJson(json, shippedTunings(), shippedCatalogue()).value();
}

std::vector<Grip> gripsFromLibraryOnly(const ShapeLibrary& library, const Tuning& tuning)
{
    auto context = standardContext();
    context.library = &library;
    context.profile.tuning = tuning;
    return libraryGrips(context, CommonShapeList{.tuning = tuning, .shapes = {}});
}

ShapeKey standardKey(const Shape& shape)
{
    return ShapeKey::of(shape, standardTuning());
}

std::vector<const Grip*> gripsWithKey(const std::vector<Grip>& grips, const Shape& shape)
{
    return gripsWhere(grips, [&shape](const Grip& grip) { return standardKey(grip.shape) == standardKey(shape); });
}

const Grip& onlyGripWithKey(const std::vector<Grip>& grips, const Shape& shape)
{
    const auto found = gripsWithKey(grips, shape);
    REQUIRE(found.size() == 1);
    return *found.front();
}

LibraryFilter searchFor(const std::string& text)
{
    LibraryFilter filter;
    filter.search = text;
    return filter;
}

LibraryFilter rootFilter(const std::int32_t pitchClass)
{
    LibraryFilter filter;
    filter.rootPitchClass = pitchClass;
    return filter;
}

LibraryFilter groupsFilter(const std::initializer_list<theory::ChordGroup> groups)
{
    LibraryFilter filter;
    filter.chordGroups = {};
    for (const auto group : groups)
    {
        filter.chordGroups = filter.chordGroups.with(group);
    }
    return filter;
}

LibraryFilter showFilter(const ShowFilter show)
{
    LibraryFilter filter;
    filter.show = show;
    return filter;
}

LibraryFilter positionFilter(const NeckPosition position)
{
    LibraryFilter filter;
    filter.position = position;
    return filter;
}

LibraryFilter knownFilter(const KnownFilter known)
{
    LibraryFilter filter;
    filter.known = known;
    return filter;
}

LibraryFilter rootAndGroupsFilter(const std::int32_t pitchClass, const std::initializer_list<theory::ChordGroup> groups)
{
    auto filter = groupsFilter(groups);
    filter.rootPitchClass = pitchClass;
    return filter;
}

std::vector<Shape> shapesOf(const std::vector<LibraryCard>& cards)
{
    std::vector<Shape> shapes;
    std::ranges::transform(cards, std::back_inserter(shapes), &LibraryCard::shape);
    return shapes;
}

bool hasCardWithKey(const std::vector<LibraryCard>& cards, const Shape& shape)
{
    return std::ranges::any_of(cards,
                               [&](const LibraryCard& card) { return standardKey(card.shape) == standardKey(shape); });
}

bool hasPlacedCardWithKey(const std::vector<LibraryCard>& cards, const Shape& shape)
{
    const auto placed = cards | std::views::filter(&LibraryCard::placed) | std::ranges::to<std::vector>();
    return hasCardWithKey(placed, shape);
}

std::vector<LibraryCard> cardsFor(const LibraryFilter& filter, const KnownShapes& known = {})
{
    return libraryCards(defaultGrips(), {}, filter, known, standardContext());
}

std::vector<LibraryCard> cardsFor(const LibraryFilter& filter, const LibraryContext& context,
                                  const std::vector<Grip>& grips)
{
    return libraryCards(grips, {}, filter, {}, context);
}

bool hasCardWith(const std::vector<LibraryCard>& cards, const Shape& shape)
{
    return std::ranges::contains(cards, shape, &LibraryCard::shape);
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
                                            const std::vector<Grip>& grips)
{
    const auto chord = searchedChord(filter.search, context.options);
    const auto generated = chord ? generatedGrips(*chord, context) : std::vector<Grip>{};
    return libraryCards(grips, generated, filter, {}, context);
}

LibraryContext contextSpelling(const theory::SpellingPolicy spelling)
{
    auto context = standardContext();
    context.options.spelling = spelling;
    return context;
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

TEST_CASE("the common section comes first in list order", "[chord-library]")
{
    const auto& grips = defaultGrips();

    REQUIRE(grips.size() > kCommonShapeCount);
    CHECK(std::ranges::all_of(grips | std::views::take(kCommonShapeCount),
                              [](const Grip& grip) { return grip.section == CardSection::Common; }));
    CHECK(grips[kCommonShapeCount].section != CardSection::Common);
    CHECK(grips.front().name == "E");
    CHECK(grips.front().shape == kOpenEGrip);
}

TEST_CASE("library grips are not repeated", "[chord-library]")
{
    std::set<ShapeKey> keys;
    for (const auto& grip : defaultGrips())
    {
        CHECK(keys.insert(standardKey(grip.shape)).second);
    }
}

TEST_CASE("open grips are named from their notes", "[chord-library]")
{
    const auto& grips = defaultGrips();

    const auto& slashC = onlyGripWithKey(grips, kSlashCGrip);
    CHECK(slashC.section == CardSection::Open);
    CHECK(slashC.name == "Am/C");

    const auto& am7 = onlyGripWithKey(grips, kOpenAm7Grip);
    CHECK(am7.section == CardSection::Common);
    CHECK(am7.name == "Am7");
}

TEST_CASE("common grips carry the chord they are named for", "[chord-library]")
{
    const auto& grips = defaultGrips();
    const auto& fOverC = onlyGripWithKey(grips, kFOverCGrip);

    REQUIRE(fOverC.chord.has_value());
    CHECK(nameOf(*fOverC.chord) == "F/C");
    REQUIRE(fOverC.quality != nullptr);
    CHECK(fOverC.quality->id == "maj");
}

TEST_CASE("movable grips get caged names in standard tuning", "[chord-library]")
{
    const auto& grips = defaultGrips();

    const auto& eShape = onlyGripWithKey(grips, kEShapeBarre);
    CHECK(eShape.section == CardSection::Movable);
    CHECK(eShape.name == "E-shape major");
    CHECK(onlyGripWithKey(grips, kAShapeBarre).name == "A-shape major");
}

TEST_CASE("other movable grips are named by chord type only", "[chord-library]")
{
    const auto& grips = defaultGrips();
    const auto& minor = onlyGripWithKey(grips, kBbMinorOverDbGrip);

    CHECK(minor.section == CardSection::Movable);
    CHECK(minor.name == "m");
}

TEST_CASE("caged names need strings tuned like standard", "[chord-library]")
{
    const auto library = libraryHolding(kPowerChordGrip, "dadgad");
    const auto grips = gripsFromLibraryOnly(library, tuningNamed("dadgad"));

    REQUIRE(grips.size() == 1);
    CHECK(cagedFamily(kPowerChordGrip, kSixthString) == 'E');
    CHECK(grips.front().name == "5");
}

TEST_CASE("movable grips without a chord type keep their note name", "[chord-library]")
{
    const auto library = libraryHolding(kOctaveGrip, "standard");
    const auto grips = gripsFromLibraryOnly(library, standardTuning());

    REQUIRE(grips.size() == 1);
    CHECK(grips.front().section == CardSection::Movable);
    CHECK(grips.front().quality == nullptr);
    CHECK(grips.front().name == "G octave");
}

TEST_CASE("library grips that need other string gaps are left out", "[chord-library]")
{
    const auto dropD = tuningNamed("drop-d");
    auto context = standardContext();
    context.profile.tuning = dropD;
    const auto* common = shippedCommonShapes().listFor(dropD);
    REQUIRE(common != nullptr);
    const auto grips = libraryGrips(context, *common);

    CHECK(std::ranges::none_of(grips, [](const Grip& grip) { return grip.shape == kOpenEGrip; }));
    CHECK(std::ranges::count(grips, kOpenDGrip, &Grip::shape) == 1);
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
    const auto& grips = defaultGrips();
    const auto movable = gripsIn(grips, CardSection::Movable);
    REQUIRE(movable.size() >= kStandardBarres.size());

    for (std::size_t i = 0; i < kStandardBarres.size(); ++i)
    {
        CHECK(standardKey(movable[i]->shape) == standardKey(kStandardBarres[i]));
    }
}

TEST_CASE("movable variations go simplest chord type first", "[chord-library]")
{
    const auto& grips = defaultGrips();
    const auto movable = gripsIn(grips, CardSection::Movable);
    const auto firstVariation = std::ranges::find_if_not(movable, isRootPositionTriad);
    REQUIRE(firstVariation != movable.end());

    CHECK(std::ranges::none_of(firstVariation, movable.end(), isRootPositionTriad));
    const auto complexities = std::ranges::subrange(firstVariation, movable.end()) |
                              std::views::filter([](const Grip* grip) { return grip->quality != nullptr; }) |
                              std::views::transform([](const Grip* grip) { return grip->quality->complexity; }) |
                              std::ranges::to<std::vector>();
    CHECK(std::ranges::is_sorted(complexities));
}

TEST_CASE("open shapes fret at least two notes", "[chord-library]")
{
    const auto& grips = defaultGrips();
    const auto open = gripsIn(grips, CardSection::Open);

    CHECK_FALSE(open.empty());
    for (const auto* grip : open)
    {
        CHECK(std::ranges::count_if(grip->shape.frets, [](const std::int32_t fret) { return fret > 0; }) >= 2);
    }
    CHECK(gripsWithKey(grips, kOneFrettedNoteGrip).empty());
}

TEST_CASE("open shapes list plain triads first", "[chord-library]")
{
    const auto& grips = defaultGrips();
    const auto open = gripsIn(grips, CardSection::Open);

    const auto firstVariation = std::ranges::find_if_not(open, isPlainTriad);
    REQUIRE(firstVariation != open.begin());
    CHECK(std::ranges::none_of(firstVariation, open.end(), isPlainTriad));
    for (const auto* triad : std::ranges::subrange(open.begin(), firstVariation))
    {
        CHECK(triad->shape.highestFret().value_or(0) <= kPlainTriadHighestFret);
    }
    const auto highA = std::ranges::find(open, kHighOpenAGrip, &Grip::shape);
    REQUIRE(highA != open.end());
    CHECK(highA >= firstVariation);
    const auto triadDifficulties = std::ranges::subrange(open.begin(), firstVariation) |
                                   std::views::transform([](const Grip* grip) { return grip->difficulty; }) |
                                   std::ranges::to<std::vector>();
    CHECK(std::ranges::is_sorted(triadDifficulties));
}

TEST_CASE("open variations go simplest chord type first", "[chord-library]")
{
    const auto& grips = defaultGrips();
    const auto open = gripsIn(grips, CardSection::Open);
    const auto firstVariation = std::ranges::find_if_not(open, isPlainTriad);

    const Grip* previous = nullptr;
    for (auto it = firstVariation; it != open.end(); ++it)
    {
        const auto* grip = *it;
        if (previous != nullptr)
        {
            REQUIRE((previous->quality == nullptr) <= (grip->quality == nullptr));
            if (previous->quality != nullptr && grip->quality != nullptr)
            {
                CHECK(previous->quality->complexity <= grip->quality->complexity);
                if (previous->quality->complexity == grip->quality->complexity)
                {
                    CHECK(previous->difficulty <= grip->difficulty);
                }
            }
            else if (previous->quality == nullptr)
            {
                CHECK(previous->difficulty <= grip->difficulty);
            }
        }
        previous = grip;
    }
}

TEST_CASE("grips stay below the highest fret above the capo", "[chord-library]")
{
    auto context = standardContext();
    context.profile.capo = kCapoTen;
    const auto fretsAboveCapo = context.profile.highestFret - context.profile.capo;
    const auto grips = standardGrips(context);

    CHECK(gripsWithKey(grips, kOpenGGrip).empty());
    CHECK(onlyGripWithKey(grips, kOpenEGrip).section == CardSection::Common);
    for (const auto& grip : grips)
    {
        CHECK(grip.shape.highestFret().value_or(0) <= fretsAboveCapo);
    }
}

TEST_CASE("capo 2 names open e as f sharp", "[chord-library]")
{
    auto context = standardContext();
    context.profile.capo = kCapoTwo;

    CHECK(standardGrips(context).front().name == "F#");
}

TEST_CASE("known counts split open and movable grips", "[chord-library]")
{
    const KnownShapes known{standardKey(kOpenEGrip), standardKey(kFOverCGrip), standardKey(kEShapeBarre)};

    CHECK(countKnown(known, standardTuning()) == KnownCounts{.open = 1, .movable = 2});
    CHECK(countKnown(known, tuningNamed("dadgad")) == KnownCounts{});
}

TEST_CASE("searching bm9 places movable grips at b", "[chord-library]")
{
    const auto context = standardContext();
    const auto bm9 = chordOf("Bm9");
    const auto cards = cardsFor(searchFor("Bm9"));

    REQUIRE_FALSE(cards.empty());
    CHECK(std::ranges::all_of(cards, [&](const LibraryCard& card) { return playsChord(card.shape, bm9, context); }));
    CHECK(std::ranges::any_of(cards, [](const LibraryCard& card) { return card.placed && card.name == "Bm9"; }));
}

TEST_CASE("searching c6 finds the am7 grip", "[chord-library]")
{
    CHECK(hasCardWith(cardsFor(searchFor("C6")), kOpenAm7Grip));
}

TEST_CASE("a chord search on a slash chord needs that bass", "[chord-library]")
{
    const auto cards = cardsFor(searchFor("C/G"));

    CHECK(hasCardWith(cards, kCOverGGrip));
    CHECK_FALSE(hasCardWith(cards, kOpenCGrip));
}

TEST_CASE("root alone places movable grips at that root", "[chord-library]")
{
    const auto cards = cardsFor(rootFilter(kPitchClassB));

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::placed));
    for (const auto& card : cards | std::views::filter(&LibraryCard::placed))
    {
        CHECK(card.section == CardSection::Movable);
        CHECK(notesRoot(card.shape) == kPitchClassB);
    }
}

TEST_CASE("chord groups keep grips whose types are in them", "[chord-library]")
{
    const auto cards = cardsFor(groupsFilter({theory::ChordGroup::Sevenths}));

    CHECK(hasCardNamed(cards, "Em7"));
    CHECK(hasCardNamed(cards, "Am7"));
    CHECK(hasCardNamed(cards, "E-shape m7"));
    CHECK_FALSE(hasCardNamed(cards, "E"));
    CHECK(std::ranges::none_of(cards, &LibraryCard::placed));
}

TEST_CASE("show open includes common open grips", "[chord-library]")
{
    const auto open = cardsFor(showFilter(ShowFilter::Open));
    const auto movable = cardsFor(showFilter(ShowFilter::Movable));

    CHECK(hasCardWith(open, kOpenEGrip));
    CHECK_FALSE(hasCardWith(open, kFOverCGrip));
    CHECK(hasCardWith(movable, kFOverCGrip));
    CHECK_FALSE(hasCardWith(movable, kOpenEGrip));
}

TEST_CASE("neck position skips unplaced movable grips", "[chord-library]")
{
    const auto cards = cardsFor(positionFilter(NeckPosition::HighFrets));

    CHECK(std::ranges::any_of(cards, movesFreely));
    CHECK_FALSE(hasCardWith(cards, kOpenEGrip));
    for (const auto& card : cards)
    {
        if (!movesFreely(card))
        {
            CHECK(card.shape.lowestFret().value_or(0) >= kHighFretsStart);
            CHECK_FALSE(card.shape.usesOpenStrings());
        }
    }
}

TEST_CASE("known only keeps known grips", "[chord-library]")
{
    const KnownShapes known{standardKey(kOpenEGrip), standardKey(kEShapeBarre)};
    const auto cards = cardsFor(knownFilter(KnownFilter::Known), known);

    REQUIRE(cards.size() == known.size());
    CHECK(std::ranges::all_of(cards, &LibraryCard::known));
    CHECK(hasCardWith(cards, kOpenEGrip));
}

TEST_CASE("not yet drops known grips", "[chord-library]")
{
    const KnownShapes known{standardKey(kOpenEGrip), standardKey(kEShapeBarre)};
    const auto cards = cardsFor(knownFilter(KnownFilter::NotYet), known);

    CHECK_FALSE(cards.empty());
    CHECK(std::ranges::none_of(cards, &LibraryCard::known));
    CHECK(
        std::ranges::none_of(cards, [&](const LibraryCard& card) { return known.contains(standardKey(card.shape)); }));
}

TEST_CASE("text that matches nothing gives no cards", "[chord-library]")
{
    CHECK(cardsFor(searchFor("zzz")).empty());
}

TEST_CASE("text search ignores case", "[chord-library]")
{
    const auto cards = cardsFor(searchFor("e-SHAPE"));

    CHECK(hasCardNamed(cards, "E-shape major"));
    CHECK(std::ranges::all_of(cards, movesFreely));
}

TEST_CASE("a grip that cannot be placed below the highest fret is dropped", "[chord-library]")
{
    auto context = standardContext();
    context.profile.capo = kCapoNine;
    const auto fretsAboveCapo = context.profile.highestFret - context.profile.capo;
    const auto cards = cardsFor(searchFor("Bm9"), context, standardGrips(context));

    REQUIRE_FALSE(cards.empty());
    for (const auto& card : cards)
    {
        CHECK(card.shape.highestFret().value_or(0) <= fretsAboveCapo);
    }
}

TEST_CASE("generated grips are not repeated after library grips", "[chord-library]")
{
    const auto context = standardContext();
    const auto generated = generatedGrips(chordOf("Bm9"), context);
    REQUIRE_FALSE(generated.empty());
    const auto cards = libraryCards(defaultGrips(), generated, searchFor("Bm9"), {}, context);

    std::set<Shape> shapes;
    CHECK(std::ranges::all_of(cards, [&](const LibraryCard& card) { return shapes.insert(card.shape).second; }));
    const auto firstGenerated = std::ranges::find(cards, CardSection::Generated, &LibraryCard::section);
    REQUIRE(firstGenerated != cards.end());
    CHECK(std::all_of(firstGenerated, cards.end(),
                      [](const LibraryCard& card) { return card.section == CardSection::Generated; }));
}

TEST_CASE("generated grips stay inside the player's hand span", "[chord-library]")
{
    const auto widestSpan = [](const std::vector<Grip>& grips)
    { return std::ranges::max(grips | std::views::transform([](const Grip& grip) { return grip.shape.span(); })); };
    auto context = standardContext();
    REQUIRE(widestSpan(generatedGrips(chordOf("Bm9"), context)) > kSmallHandSpan);

    context.profile.maxSpan = kSmallHandSpan;
    const auto grips = generatedGrips(chordOf("Bm9"), context);

    REQUIRE_FALSE(grips.empty());
    CHECK(widestSpan(grips) <= kSmallHandSpan);
}

TEST_CASE("root and neck position place movable grips inside the range", "[chord-library]")
{
    auto context = standardContext();
    context.profile.highestFret = kHighestFretUpTheNeck;
    auto filter = rootFilter(kPitchClassB);
    filter.position = NeckPosition::HighFrets;
    const auto cards = cardsFor(filter, context, standardGrips(context));

    CHECK(hasPlacedCardWithKey(cards, kEShapeBarre));
    CHECK(hasPlacedCardWithKey(cards, kAShapeBarre));
    for (const auto& card : cards | std::views::filter(&LibraryCard::placed))
    {
        CHECK(card.shape.lowestFret().value_or(0) >= kHighFretsStart);
        CHECK(notesRoot(card.shape) == kPitchClassB);
    }
}

TEST_CASE("a chord search places movable grips inside the neck position", "[chord-library]")
{
    auto context = standardContext();
    context.profile.highestFret = kHighestFretUpTheNeck;
    auto filter = searchFor("B");
    filter.position = NeckPosition::HighFrets;
    const auto cards = cardsFor(filter, context, standardGrips(context));

    CHECK(hasPlacedCardWithKey(cards, kEShapeBarre));
    CHECK(hasPlacedCardWithKey(cards, kAShapeBarre));
    for (const auto& card : cards)
    {
        CHECK(card.shape.lowestFret().value_or(0) >= kHighFretsStart);
    }
}

TEST_CASE("a chord type in two groups needs both", "[chord-library]")
{
    const auto sevenths = cardsFor(groupsFilter({theory::ChordGroup::Sevenths}));
    const auto both = cardsFor(groupsFilter({theory::ChordGroup::Sevenths, theory::ChordGroup::Suspended}));

    CHECK_FALSE(hasCardNamed(sevenths, "A7sus4"));
    CHECK(hasCardNamed(both, "A7sus4"));
}

TEST_CASE("no chord groups show no cards", "[chord-library]")
{
    CHECK(cardsFor(groupsFilter({})).empty());
}

TEST_CASE("search text narrows a root and chord group filter", "[chord-library]")
{
    auto filter = rootAndGroupsFilter(kPitchClassB, {theory::ChordGroup::Sevenths});
    filter.search = "E-shape";
    const auto cards = cardsFor(filter);

    REQUIRE(hasPlacedCardWithKey(cards, kEShapeMinorSeventhBarre));
    CHECK(std::ranges::all_of(cards, &LibraryCard::placed));
    CHECK(std::ranges::all_of(cards, [](const LibraryCard& card) { return notesRoot(card.shape) == kPitchClassB; }));
}

TEST_CASE("root c sharp with flats spelling names cards d flat", "[chord-library]")
{
    const auto context = contextSpelling(theory::SpellingPolicy::Flats);
    const auto cards = cardsFor(rootAndGroupsFilter(kPitchClassCSharp, {theory::ChordGroup::MajorMinor}), context,
                                standardGrips(context));

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::placed));
    for (const auto& card : cards)
    {
        INFO(card.name);
        CHECK(namesRoot(card.name, "Db"));
    }
}

TEST_CASE("root c sharp with sharps spelling names cards c sharp", "[chord-library]")
{
    const auto context = contextSpelling(theory::SpellingPolicy::Sharps);
    const auto cards = cardsFor(rootAndGroupsFilter(kPitchClassCSharp, {theory::ChordGroup::MajorMinor}), context,
                                standardGrips(context));

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::placed));
    for (const auto& card : cards)
    {
        INFO(card.name);
        CHECK(namesRoot(card.name, "C#"));
    }
}

TEST_CASE("root alone names placed grips with the spelling setting", "[chord-library]")
{
    const auto context = contextSpelling(theory::SpellingPolicy::Sharps);
    const auto cards = cardsFor(rootFilter(kPitchClassBFlat), context, standardGrips(context));

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::placed));
    for (const auto& card : cards | std::views::filter(&LibraryCard::placed))
    {
        INFO(card.name);
        CHECK(namesRoot(card.name, "A#"));
    }
}

TEST_CASE("search ignores surrounding spaces", "[chord-library]")
{
    const auto bm9 = cardsFor(searchFor("Bm9"));

    REQUIRE_FALSE(bm9.empty());
    CHECK(shapesOf(cardsFor(searchFor("Bm9 "))) == shapesOf(bm9));
    CHECK(shapesOf(cardsFor(searchFor("   "))) == shapesOf(cardsFor(searchFor(""))));
}

TEST_CASE("a lowercase note letter starts a chord search", "[chord-library]")
{
    CHECK(searchedChord("bm9", {}) == chordOf("Bm9"));
    CHECK(shapesOf(cardsFor(searchFor("bm9"))) == shapesOf(cardsFor(searchFor("Bm9"))));
}

TEST_CASE("placed movable grips keep the barres first", "[chord-library]")
{
    const auto cards = cardsFor(searchFor("C"));
    const auto placed = std::ranges::find_if(cards, &LibraryCard::placed);
    REQUIRE(std::distance(placed, cards.end()) > 1);

    CHECK(placed[0].shape == kEShapeBarre.movedBy(kCBarreMove));
    CHECK(placed[1].shape == kAShapeBarre.movedBy(kAShapeCMove));
}

TEST_CASE("a grip one string apart from a listed grip is left out", "[chord-library]")
{
    const auto cards = cardsFor({});

    CHECK(hasCardWith(cards, kOpenEGrip));
    CHECK_FALSE(hasCardWith(cards, kEOverBGrip));
    CHECK(hasCardWith(cards, kOpenCGrip));
    CHECK_FALSE(hasCardWith(cards, kCOverGGrip));
    CHECK_FALSE(hasCardWithKey(cards, kAShapeMinorWithoutTopString));
}

TEST_CASE("a grip two strings apart from a listed grip stays", "[chord-library]")
{
    const auto cards = cardsFor({});

    CHECK(hasCardWithKey(cards, kSmallFGrip));
}

TEST_CASE("a slash chord search finds a grip left out of the full list", "[chord-library]")
{
    CHECK(hasCardWith(cardsFor(searchFor("E/B")), kEOverBGrip));
}

TEST_CASE("cards mark the strings that sound the root", "[chord-library]")
{
    const auto cards = cardsFor({});
    const auto openE = std::ranges::find(cards, kOpenEGrip, &LibraryCard::shape);
    REQUIRE(openE != cards.end());

    CHECK(openE->rootStrings == std::vector{kSixthString, kFourthString, kFirstString});
}

TEST_CASE("searched cards mark the searched root", "[chord-library]")
{
    const auto cards = cardsFor(searchFor("C6"));
    const auto c6 = std::ranges::find(cards, kOpenAm7Grip, &LibraryCard::shape);
    REQUIRE(c6 != cards.end());

    CHECK(c6->rootStrings == std::vector{kSecondString});
}

TEST_CASE("a filtered out grip leaves its variation listed", "[chord-library]")
{
    const KnownShapes known{standardKey(kEOverBGrip)};

    CHECK(hasCardWith(cardsFor(knownFilter(KnownFilter::Known), known), kEOverBGrip));
}

TEST_CASE("a chord search names every placed grip as that chord", "[chord-library]")
{
    const auto cards = cardsFor(searchFor("Bm9"));

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::placed));
    for (const auto& card : cards | std::views::filter(&LibraryCard::placed))
    {
        INFO(card.name);
        CHECK(namesSearchedChord(card.name, "Bm9"));
    }
}

TEST_CASE("root alone names placed grips from that root", "[chord-library]")
{
    const auto cards = cardsFor(rootFilter(kPitchClassB));

    REQUIRE(std::ranges::any_of(cards, &LibraryCard::placed));
    for (const auto& card : cards | std::views::filter(&LibraryCard::placed))
    {
        INFO(card.name);
        CHECK(namesRoot(card.name, "B"));
    }
}

TEST_CASE("movable grips sound at least four strings", "[chord-library]")
{
    const auto& grips = defaultGrips();

    CHECK(gripsWithKey(grips, kThreeStringFragment).empty());
    for (const auto* grip : gripsIn(grips, CardSection::Movable))
    {
        CHECK(grip->shape.soundingCount() >= kMinMovableStrings);
    }
}

TEST_CASE("c sharp add sharp nine with sharps has no double accidental", "[chord-library]")
{
    const auto context = contextSpelling(theory::SpellingPolicy::Sharps);
    const auto cards = cardsWithGenerated(searchFor("C#add#9"), context, standardGrips(context));

    REQUIRE_FALSE(cards.empty());
    for (const auto& card : cards)
    {
        INFO(card.name << " " << formatShape(card.shape));
        CHECK_FALSE(hasDoubleAccidental(card.name));
    }
}

TEST_CASE("a g sharp minor search names every card g sharp minor", "[chord-library]")
{
    const auto cards = cardsWithGenerated(searchFor("G#m"), standardContext(), defaultGrips());

    REQUIRE(std::ranges::any_of(cards, std::not_fn(&LibraryCard::placed)));
    for (const auto& card : cards)
    {
        INFO(card.name << " " << formatShape(card.shape));
        CHECK(namesSearchedChord(card.name, "G#m"));
        CHECK_FALSE(card.name.contains('b'));
    }
}

TEST_CASE("a chord search names a card without the root in the bass as a slash chord", "[chord-library]")
{
    const auto cards = cardsWithGenerated(searchFor("G#m"), standardContext(), defaultGrips());

    CHECK(hasCardNamed(cards, "G#m/B"));
}

TEST_CASE("library names never use double accidentals", "[chord-library]")
{
    for (const auto spelling : {theory::SpellingPolicy::Sharps, theory::SpellingPolicy::Flats})
    {
        const auto context = contextSpelling(spelling);
        const auto grips = standardGrips(context);
        for (std::int32_t root = 0; root < theory::kSemitonesPerOctave; ++root)
        {
            const auto rootName = theory::formatNote(theory::spell(root, {}, spelling));
            for (const auto* symbol : {"", "m", "7", "m7", "add9", "sus4"})
            {
                for (const auto& card : cardsWithGenerated(searchFor(rootName + symbol), context, grips))
                {
                    INFO(rootName << symbol << " " << card.name << " " << formatShape(card.shape));
                    CHECK_FALSE(hasDoubleAccidental(card.name));
                }
            }
            for (const auto& card : cardsFor(rootFilter(root), context, grips))
            {
                INFO(root << " " << card.name << " " << formatShape(card.shape));
                CHECK_FALSE(hasDoubleAccidental(card.name));
            }
        }
    }
}

TEST_CASE("a typed double accidental searches by the simpler name", "[chord-library]")
{
    CHECK(searchedChord("C##m", {}) == chordOf("Dm"));
}
