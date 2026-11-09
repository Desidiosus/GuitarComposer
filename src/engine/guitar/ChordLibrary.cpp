// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/ChordLibrary.h"

#include "engine/guitar/shapes/Ranking.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/text/Search.h"
#include "engine/theory/Spelling.h"
#include "engine/theory/chords/ChordParser.h"
#include "engine/theory/chords/ChordTones.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/pitch/Arithmetic.h"
#include "engine/theory/pitch/Interval.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <ranges>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace guitarcomposer::guitar
{
namespace
{

struct CagedPosition
{
    char family;
    std::int32_t rootString;
    std::int32_t lowestAboveGrip;
    std::int32_t highestAboveGrip;
};

constexpr std::int32_t kSixthString = 0;
constexpr std::int32_t kFifthString = 1;
constexpr std::int32_t kFourthString = 2;
constexpr std::int32_t kRootAboveLow = 2;
constexpr std::int32_t kRootAboveHigh = 3;
constexpr std::array kCagedPositions{
    CagedPosition{.family = 'E', .rootString = kSixthString, .lowestAboveGrip = 0, .highestAboveGrip = 0},
    CagedPosition{.family = 'G',
                  .rootString = kSixthString,
                  .lowestAboveGrip = kRootAboveLow,
                  .highestAboveGrip = kRootAboveHigh},
    CagedPosition{.family = 'A', .rootString = kFifthString, .lowestAboveGrip = 0, .highestAboveGrip = 0},
    CagedPosition{.family = 'C',
                  .rootString = kFifthString,
                  .lowestAboveGrip = kRootAboveLow,
                  .highestAboveGrip = kRootAboveHigh},
    CagedPosition{.family = 'D', .rootString = kFourthString, .lowestAboveGrip = 0, .highestAboveGrip = 0},
};
constexpr std::array kFamilyOrder{'E', 'A', 'C', 'D', 'G'};
constexpr auto kMajorWord = "major";
constexpr std::int32_t kMinMovableStrings = 4;
constexpr std::int32_t kMinOpenFrettedNotes = 2;
constexpr auto kMajorTriadId = "maj";
constexpr auto kMinorTriadId = "m";
constexpr std::int32_t kPlainTriadHighestFret = 5;
constexpr std::int32_t kFirstToMiddleFret = 5;
constexpr std::int32_t kMiddleToHighFret = 9;

Fingering fingeringFor(const Shape& shape, const ShapeKey& key, const ShapeLibrary& library)
{
    return storedOrFingered(shape, library.fingeringFor(key), kHandFingers).value_or(Fingering{});
}

double gripDifficulty(const Shape& shape, const Fingering& fingering, const Profile& profile)
{
    return scoreShape(shape, fingering, ShapeFacts{}, profile, RankingWeights{}).difficulty;
}

Grip unnamedGrip(const Shape& shape, const ShapeKey& key, const CardSection section, const LibraryContext& context)
{
    auto fingering = fingeringFor(shape, key, *context.library);
    const auto difficulty = gripDifficulty(shape, fingering, context.profile);
    return {.shape = shape,
            .fingering = std::move(fingering),
            .section = section,
            .difficulty = difficulty,
            .chord = std::nullopt,
            .quality = nullptr,
            .name = {}};
}

Grip commonGrip(const CommonShape& common, const Tuning& listTuning, const LibraryContext& context)
{
    auto grip =
        unnamedGrip(common.shape, ShapeKey::of(common.shape, context.profile.tuning), CardSection::Common, context);
    auto named = theory::describeChord(
        commonShapeChord(common, listTuning, context.profile.tuning, context.profile.capo, context.options),
        *context.catalogue, context.options);
    grip.chord = std::move(named.chord);
    grip.quality = named.quality;
    grip.name = std::move(named.text);
    return grip;
}

std::string qualityName(const theory::ChordQuality& quality, const theory::DisplayOptions& options)
{
    auto symbol = theory::renderSymbol(quality, options);
    return symbol.empty() ? kMajorWord : symbol;
}

std::optional<std::int32_t> rootString(const Grip& grip, const LibraryContext& context)
{
    if (!grip.chord)
    {
        return std::nullopt;
    }
    const auto strings = grip.shape.stringsPlaying(grip.chord->root().pitchClass(), context.profile);
    return strings.empty() ? std::nullopt : std::optional{strings.front()};
}

std::optional<char> familyOf(const Shape& grip, const std::int32_t rootString, const LibraryContext& context)
{
    if (!ShapeKey::of(grip, context.profile.tuning).fits(standardTuning()))
    {
        return std::nullopt;
    }
    return cagedFamily(grip, rootString);
}

std::optional<std::string> movableName(const Grip& grip, const LibraryContext& context)
{
    const auto root = rootString(grip, context);
    if (!root || grip.quality == nullptr)
    {
        return std::nullopt;
    }
    const auto quality = qualityName(*grip.quality, context.options);
    if (const auto family = familyOf(grip.shape, *root, context))
    {
        return std::string(1, *family) + "-shape " + quality;
    }
    return quality;
}

void nameFromNotes(Grip& grip, const LibraryContext& context)
{
    const auto named = theory::nameNotes(theory::NoteInput::fromMidi(grip.shape.midiNotes(context.profile)),
                                         *context.catalogue, theory::SpellingContext{}, context.options);
    if (!named)
    {
        grip.name = formatShape(grip.shape);
        return;
    }
    grip.chord = named->chord;
    grip.quality = named->quality;
    const auto shapeName = grip.section == CardSection::Movable ? movableName(grip, context) : std::nullopt;
    grip.name = shapeName.value_or(named->text);
}

bool withinReach(const Shape& shape, const Profile& profile)
{
    return shape.highestFret().value_or(0) <= profile.fretsAboveCapo();
}

bool tooThinToMove(const ShapeKey& key, const Shape& shape)
{
    return key.movable() && shape.soundingCount() < kMinMovableStrings;
}

bool frettedEnoughToBeOpen(const Shape& shape)
{
    return std::ranges::count_if(shape.frets, [](const std::int32_t fret) { return fret > 0; }) >= kMinOpenFrettedNotes;
}

bool fitsLibrary(const LibraryShape& entry, const ShapeKey& key, const Profile& profile)
{
    return key.fits(entry.tuning) && withinReach(entry.shape, profile) && !tooThinToMove(key, entry.shape);
}

std::optional<CardSection> librarySection(const ShapeKey& key, const Shape& shape)
{
    if (key.movable())
    {
        return CardSection::Movable;
    }
    if (!frettedEnoughToBeOpen(shape))
    {
        return std::nullopt;
    }
    return CardSection::Open;
}

void appendCommonGrips(std::vector<Grip>& grips, std::set<ShapeKey>& listed, const CommonShapeList& common,
                       const LibraryContext& context)
{
    for (const auto& shape : common.shapes)
    {
        if (withinReach(shape.shape, context.profile) &&
            listed.insert(ShapeKey::of(shape.shape, context.profile.tuning)).second)
        {
            grips.push_back(commonGrip(shape, common.tuning, context));
        }
    }
}

auto easiestFirst(const Grip& grip)
{
    return std::tie(grip.difficulty, grip.shape);
}

bool isPlainTriad(const Grip& grip, const LibraryContext& context)
{
    if (grip.quality == nullptr || !grip.chord ||
        (grip.quality->id != kMajorTriadId && grip.quality->id != kMinorTriadId))
    {
        return false;
    }
    return grip.shape.bassPitchClass(context.profile) == grip.chord->root().pitchClass();
}

using ListRank = std::array<std::int32_t, 4>;
constexpr std::int32_t kPlainTriadTier = 0;
constexpr std::int32_t kVariationTier = 1;

std::int32_t complexityOf(const Grip& grip)
{
    return grip.quality != nullptr ? grip.quality->complexity : std::numeric_limits<std::int32_t>::max();
}

ListRank openRank(const Grip& grip, const LibraryContext& context)
{
    if (isPlainTriad(grip, context) && grip.shape.highestFret().value_or(0) <= kPlainTriadHighestFret)
    {
        return {kPlainTriadTier, 0, 0, 0};
    }
    return {kVariationTier, complexityOf(grip), 0, 0};
}

std::int32_t familyRank(const Grip& grip, const LibraryContext& context)
{
    const auto root = rootString(grip, context);
    const auto family = root ? familyOf(grip.shape, *root, context) : std::nullopt;
    const auto position = std::ranges::find(kFamilyOrder, family.value_or('\0'));
    return static_cast<std::int32_t>(std::distance(kFamilyOrder.begin(), position));
}

ListRank movableRank(const Grip& grip, const LibraryContext& context)
{
    const auto family = familyRank(grip, context);
    if (isPlainTriad(grip, context))
    {
        return {kPlainTriadTier, family, grip.quality->minor ? 1 : 0, -grip.shape.soundingCount()};
    }
    return {kVariationTier, complexityOf(grip), family, 0};
}

template <typename RankOf> void appendInListOrder(std::vector<Grip>& grips, std::vector<Grip> section, RankOf rankOf)
{
    std::vector<std::pair<ListRank, Grip>> ranked;
    for (auto& grip : section)
    {
        auto rank = rankOf(grip);
        ranked.emplace_back(rank, std::move(grip));
    }
    std::ranges::sort(ranked, {}, [](const auto& entry)
                      { return std::tuple_cat(std::tie(entry.first), easiestFirst(entry.second)); });
    std::ranges::move(ranked | std::views::values, std::back_inserter(grips));
}

bool isLowercaseNoteLetter(const char letter)
{
    return letter >= 'a' && letter <= 'g';
}

std::optional<theory::Chord> chordInSearch(const std::string_view search)
{
    std::string symbol(text::trimmed(search));
    if (!symbol.empty() && isLowercaseNoteLetter(symbol.front()))
    {
        symbol.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol.front())));
    }
    return theory::parsePlayableChord(symbol);
}

bool shows(const Grip& grip, const ShowFilter show)
{
    switch (show)
    {
    case ShowFilter::All:
        return true;
    case ShowFilter::Common:
        return grip.section == CardSection::Common;
    case ShowFilter::Open:
        return grip.shape.usesOpenStrings();
    case ShowFilter::Movable:
        return !grip.shape.usesOpenStrings();
    }
    return true;
}

bool inFretRange(const std::int32_t lowestFret, const NeckPosition position)
{
    switch (position)
    {
    case NeckPosition::Any:
        return true;
    case NeckPosition::Open:
        return false;
    case NeckPosition::FirstFrets:
        return lowestFret >= kFirstFret && lowestFret <= kFirstToMiddleFret;
    case NeckPosition::MiddleFrets:
        return lowestFret >= kFirstToMiddleFret && lowestFret <= kMiddleToHighFret;
    case NeckPosition::HighFrets:
        return lowestFret >= kMiddleToHighFret;
    }
    return true;
}

bool sitsAt(const LibraryCard& card, const NeckPosition position)
{
    if (position == NeckPosition::Any || card.section == CardSection::Movable)
    {
        return true;
    }
    if (card.shape.usesOpenStrings())
    {
        return position == NeckPosition::Open;
    }
    return inFretRange(card.shape.lowestFret().value_or(0), position);
}

bool keepsKnown(const bool known, const KnownFilter filter)
{
    switch (filter)
    {
    case KnownFilter::All:
        return true;
    case KnownFilter::Known:
        return known;
    case KnownFilter::NotYet:
        return !known;
    }
    return true;
}

struct MoveRange
{
    std::int32_t lowest = 0;
    std::int32_t highest = 0;
};

std::optional<MoveRange> movesOnTheNeck(const Shape& shape, const LibraryContext& context)
{
    const auto lowest = shape.lowestFret();
    const auto highest = shape.highestFret();
    if (!lowest || !highest)
    {
        return std::nullopt;
    }
    return MoveRange{.lowest = kFirstFret - *lowest, .highest = context.profile.fretsAboveCapo() - *highest};
}

bool inRangeAfterMove(const Shape& shape, const std::int32_t distance, const NeckPosition position)
{
    return inFretRange(shape.lowestFret().value_or(0) + distance, position);
}

std::optional<theory::NoteInput> soundingInput(const Shape& shape, const Profile& profile)
{
    const auto notes = shape.midiNotes(profile);
    if (notes.empty())
    {
        return std::nullopt;
    }
    return theory::NoteInput::fromMidi(notes);
}

bool fitsChord(const theory::PitchClassSet sounding, const std::int32_t bassPitchClass, const theory::ChordTones& chord)
{
    const auto bassFits = !chord.bass || bassPitchClass == *chord.bass;
    return sounding.contains(chord.root) && sounding.isSubsetOf(chord.allowed) && chord.required.isSubsetOf(sounding) &&
           bassFits;
}

bool playsNotes(const Shape& shape, const theory::ChordTones& chord, const Profile& profile)
{
    const auto sounding = soundingInput(shape, profile);
    return sounding && fitsChord(sounding->pitchClasses, sounding->bassPitchClass, chord);
}

template <typename Fits>
std::optional<std::int32_t> firstMove(const Shape& shape, const NeckPosition position, const LibraryContext& context,
                                      Fits fits)
{
    const auto moves = movesOnTheNeck(shape, context);
    if (!moves)
    {
        return std::nullopt;
    }
    for (auto distance = moves->lowest; distance <= moves->highest; ++distance)
    {
        if (inRangeAfterMove(shape, distance, position) && fits(distance))
        {
            return distance;
        }
    }
    return std::nullopt;
}

std::optional<std::int32_t> moveForChord(const Shape& shape, const theory::ChordTones& chord,
                                         const NeckPosition position, const LibraryContext& context)
{
    const auto sounding = soundingInput(shape, context.profile);
    if (!sounding)
    {
        return std::nullopt;
    }
    return firstMove(shape, position, context,
                     [&](const std::int32_t distance)
                     {
                         return fitsChord(sounding->pitchClasses.transposed(distance),
                                          theory::pitchClassOf(sounding->bassPitchClass + distance), chord);
                     });
}

std::optional<std::int32_t> moveToRoot(const Grip& grip, const std::int32_t rootPitchClass, const NeckPosition position,
                                       const LibraryContext& context)
{
    const auto gripRoot = grip.chord->root().pitchClass();
    return firstMove(grip.shape, position, context, [&](const std::int32_t distance)
                     { return theory::pitchClassOf(gripRoot + distance) == rootPitchClass; });
}

LibraryCard cardAsListed(const Grip& grip)
{
    return {.shape = grip.shape,
            .fingering = grip.fingering,
            .section = grip.section,
            .name = grip.name,
            .rootStrings = {},
            .placed = false,
            .known = false};
}

LibraryCard placedCard(const Grip& grip, const std::int32_t distance)
{
    auto card = cardAsListed(grip);
    card.shape = grip.shape.movedBy(distance);
    card.placed = true;
    return card;
}

struct NamedChord
{
    theory::Chord chord;
    std::string name;
    theory::ChordTones notes;
};

std::optional<NamedChord> namedSearch(const std::string_view search, const LibraryContext& context)
{
    return searchedChord(search, context.options)
        .transform(
            [&](theory::Chord searched)
            {
                auto name = theory::describeChord(searched, *context.catalogue, context.options).text;
                auto notes = theory::chordTones(searched, context.catalogue);
                return NamedChord{.chord = std::move(searched), .name = std::move(name), .notes = std::move(notes)};
            });
}

std::string nameAsSearched(const Shape& shape, const NamedChord& searched, const LibraryContext& context)
{
    const auto bassPitchClass = shape.bassPitchClass(context.profile);
    if (!bassPitchClass || *bassPitchClass == searched.chord.bassPitchClass())
    {
        return searched.name;
    }
    const auto bass = theory::spellBass(searched.chord, *bassPitchClass, {}, context.options.spelling);
    return theory::describeChord(searched.chord.withBass(bass), *context.catalogue, context.options).text;
}

std::optional<LibraryCard> cardForChord(const Grip& grip, const NamedChord& searched, const NeckPosition position,
                                        const LibraryContext& context)
{
    if (grip.section != CardSection::Movable)
    {
        if (!playsNotes(grip.shape, searched.notes, context.profile))
        {
            return std::nullopt;
        }
        auto card = cardAsListed(grip);
        card.name = nameAsSearched(grip.shape, searched, context);
        return card;
    }
    return moveForChord(grip.shape, searched.notes, position, context)
        .transform(
            [&](const std::int32_t distance)
            {
                auto card = placedCard(grip, distance);
                card.name = nameAsSearched(card.shape, searched, context);
                return card;
            });
}

std::string movedGripName(const Grip& grip, const std::int32_t distance, const LibraryContext& context)
{
    const auto moved = theory::spelledChord(grip.chord->transposed(theory::intervalForSemitones(distance)), {},
                                            context.options.spelling);
    return theory::describeChord(moved, *context.catalogue, context.options).text;
}

bool inChordGroups(const Grip& grip, const theory::ChordGroupSet shown)
{
    return shown == theory::ChordGroupSet::all() ||
           (grip.quality != nullptr && shown.containsAll(theory::chordGroupsOf(*grip.quality)));
}

std::optional<LibraryCard> cardForRootAndGroups(const Grip& grip, const LibraryFilter& filter,
                                                const LibraryContext& context)
{
    if (!inChordGroups(grip, filter.chordGroups))
    {
        return std::nullopt;
    }
    if (!filter.rootPitchClass)
    {
        return cardAsListed(grip);
    }
    if (!grip.chord)
    {
        return std::nullopt;
    }
    if (grip.section == CardSection::Movable)
    {
        return moveToRoot(grip, *filter.rootPitchClass, filter.position, context)
            .transform(
                [&](const std::int32_t distance)
                {
                    auto card = placedCard(grip, distance);
                    card.name = movedGripName(grip, distance, context);
                    return card;
                });
    }
    if (grip.chord->root().pitchClass() != *filter.rootPitchClass)
    {
        return std::nullopt;
    }
    return cardAsListed(grip);
}

struct CardChord
{
    std::int32_t rootPitchClass = 0;
    theory::PitchClassSet intervals;
};

struct ListedCard
{
    LibraryCard card;
    std::optional<CardChord> chord;
    ListRank rank{};
};

std::optional<CardChord> cardChord(const Grip& grip, const LibraryFilter& filter,
                                   const std::optional<NamedChord>& searched)
{
    if (searched)
    {
        return CardChord{.rootPitchClass = searched->chord.root().pitchClass(),
                         .intervals = searched->chord.rootRelativeMask()};
    }
    if (!grip.chord)
    {
        return std::nullopt;
    }
    return CardChord{.rootPitchClass = filter.rootPitchClass.value_or(grip.chord->root().pitchClass()),
                     .intervals = grip.chord->rootRelativeMask()};
}

std::optional<std::int32_t> shiftBetween(const Shape& first, const Shape& second)
{
    for (std::int32_t string = 0; string < first.stringCount(); ++string)
    {
        if (first.sounds(string) && second.sounds(string))
        {
            return first.fretOn(string) - second.fretOn(string);
        }
    }
    return std::nullopt;
}

bool oneStringApart(const Shape& first, const Shape& second, const std::int32_t shift)
{
    std::int32_t differentStrings = 0;
    for (std::int32_t string = 0; string < first.stringCount(); ++string)
    {
        if (first.sounds(string) != second.sounds(string))
        {
            ++differentStrings;
        }
        else if (first.sounds(string) && first.fretOn(string) != second.fretOn(string) + shift)
        {
            return false;
        }
    }
    return differentStrings == 1;
}

bool isVariationOf(const ListedCard& card, const ListedCard& listed)
{
    if (!card.chord || !listed.chord || card.chord->intervals != listed.chord->intervals ||
        movesFreely(card.card) != movesFreely(listed.card))
    {
        return false;
    }
    const auto shift = shiftBetween(listed.card.shape, card.card.shape);
    if (!shift || (*shift != 0 && !movesFreely(card.card)))
    {
        return false;
    }
    const auto rootMove = listed.chord->rootPitchClass - card.chord->rootPitchClass - *shift;
    return theory::pitchClassOf(rootMove) == 0 && oneStringApart(listed.card.shape, card.card.shape, *shift);
}

using VariationGroup = std::tuple<std::uint16_t, bool, std::int32_t>;

std::optional<VariationGroup> variationGroup(const ListedCard& listed)
{
    if (!listed.chord)
    {
        return std::nullopt;
    }
    const bool freely = movesFreely(listed.card);
    return VariationGroup{listed.chord->intervals.mask(), freely, freely ? 0 : listed.chord->rootPitchClass};
}

std::optional<LibraryCard> filteredCard(const Grip& grip, const LibraryFilter& filter,
                                        const std::optional<NamedChord>& searched, const KnownShapes& known,
                                        const LibraryContext& context)
{
    if (const auto nameText = searched ? std::string_view{} : text::trimmed(filter.search);
        !shows(grip, filter.show) || !text::containsIgnoringCase(grip.name, nameText))
    {
        return std::nullopt;
    }
    auto card = searched ? cardForChord(grip, *searched, filter.position, context)
                         : cardForRootAndGroups(grip, filter, context);
    if (!card || !sitsAt(*card, filter.position))
    {
        return std::nullopt;
    }
    card->known = known.contains(ShapeKey::of(card->shape, context.profile.tuning));
    if (!keepsKnown(card->known, filter.known))
    {
        return std::nullopt;
    }
    return card;
}

ListedCard listedCard(const Grip& grip, LibraryCard card, const LibraryFilter& filter,
                      const std::optional<NamedChord>& searched, const LibraryContext& context)
{
    auto played = cardChord(grip, filter, searched);
    if (played)
    {
        card.rootStrings = card.shape.stringsPlaying(played->rootPitchClass, context.profile);
    }
    const auto rank = card.placed ? movableRank(grip, context) : ListRank{};
    return {.card = std::move(card), .chord = std::move(played), .rank = rank};
}

using VariationGroups = std::map<VariationGroup, std::vector<std::size_t>>;

bool recordNewVariation(const ListedCard& entry, const std::span<const ListedCard> earlierCards,
                        VariationGroups& groups)
{
    const auto group = variationGroup(entry);
    if (!group)
    {
        return true;
    }
    auto& members = groups[*group];
    if (std::ranges::any_of(members,
                            [&](const std::size_t earlier) { return isVariationOf(entry, earlierCards[earlier]); }))
    {
        return false;
    }
    members.push_back(earlierCards.size());
    return true;
}

void sortPlacedInListOrder(std::vector<ListedCard>& cards, const LibraryContext& context)
{
    const auto isPlaced = [](const ListedCard& listed) { return listed.card.placed; };
    const auto placed = std::ranges::find_if(cards, isPlaced);
    const auto placedEnd = std::ranges::find_if_not(placed, cards.end(), isPlaced);
    std::vector<std::pair<std::pair<ListRank, double>, ListedCard>> ranked;
    for (auto listed = placed; listed != placedEnd; ++listed)
    {
        const auto difficulty = gripDifficulty(listed->card.shape, listed->card.fingering, context.profile);
        ranked.emplace_back(std::pair{listed->rank, difficulty}, std::move(*listed));
    }
    std::ranges::stable_sort(ranked, {}, [](const auto& entry) { return entry.first; });
    std::ranges::move(ranked | std::views::values, placed);
}

} // namespace

bool movesFreely(const LibraryCard& card)
{
    return card.section == CardSection::Movable && !card.placed;
}

std::optional<char> cagedFamily(const Shape& grip, const std::int32_t rootString)
{
    const auto lowest = grip.lowestFret();
    if (!lowest || rootString < 0 || rootString >= grip.stringCount() || !grip.sounds(rootString))
    {
        return std::nullopt;
    }
    const auto rootAboveGrip = grip.fretOn(rootString) - *lowest;
    const auto position = std::ranges::find_if(kCagedPositions,
                                               [&](const CagedPosition& candidate)
                                               {
                                                   return candidate.rootString == rootString &&
                                                          rootAboveGrip >= candidate.lowestAboveGrip &&
                                                          rootAboveGrip <= candidate.highestAboveGrip;
                                               });
    if (position == kCagedPositions.end())
    {
        return std::nullopt;
    }
    return position->family;
}

std::vector<Grip> libraryGrips(const LibraryContext& context, const CommonShapeList& common)
{
    std::set<ShapeKey> listed;
    std::vector<Grip> grips;
    appendCommonGrips(grips, listed, common, context);

    std::vector<Grip> open;
    std::vector<Grip> movable;
    for (const auto& entry : context.library->shapes())
    {
        const auto key = ShapeKey::of(entry.shape, context.profile.tuning);
        if (!fitsLibrary(entry, key, context.profile) || !listed.insert(key).second)
        {
            continue;
        }
        const auto section = librarySection(key, entry.shape);
        if (!section)
        {
            continue;
        }
        auto grip = unnamedGrip(entry.shape, key, *section, context);
        nameFromNotes(grip, context);
        (key.movable() ? movable : open).push_back(std::move(grip));
    }
    appendInListOrder(grips, std::move(open), [&](const Grip& grip) { return openRank(grip, context); });
    appendInListOrder(grips, std::move(movable), [&](const Grip& grip) { return movableRank(grip, context); });
    return grips;
}

KnownCounts countKnown(const KnownShapes& known, const Tuning& tuning)
{
    KnownCounts counts;
    for (const auto& key : known)
    {
        if (!key.fits(tuning))
        {
            continue;
        }
        if (key.movable())
        {
            ++counts.movable;
        }
        else
        {
            ++counts.open;
        }
    }
    return counts;
}

std::optional<theory::Chord> searchedChord(const std::string_view search, const theory::DisplayOptions& options)
{
    const auto readable = [&](const theory::Note note)
    { return theory::withoutDoubleAccidental(note, {}, options.spelling); };
    return chordInSearch(search).transform(
        [&](const theory::Chord& chord)
        { return theory::Chord(readable(chord.root()), chord.formula(), chord.bass().transform(readable)); });
}

bool playsChord(const Shape& shape, const theory::Chord& chord, const LibraryContext& context)
{
    return playsNotes(shape, theory::chordTones(chord, context.catalogue), context.profile);
}

std::vector<Grip> generatedGrips(const theory::Chord& chord, const LibraryContext& context)
{
    auto named = theory::describeChord(chord, *context.catalogue, context.options);
    const ShapeSources sources{
        .catalogue = context.catalogue, .library = context.library, .known = nullptr, .weights = {}};
    std::vector<Grip> grips;
    for (auto& ranked : generateShapes(chord, context.profile, sources))
    {
        grips.push_back({.shape = std::move(ranked.shape),
                         .fingering = std::move(ranked.fingering),
                         .section = CardSection::Generated,
                         .difficulty = ranked.difficulty,
                         .chord = named.chord,
                         .quality = named.quality,
                         .name = named.text});
    }
    std::ranges::sort(grips, {}, easiestFirst);
    return grips;
}

std::vector<LibraryCard> libraryCards(const std::span<const Grip> listed, const std::span<const Grip> generated,
                                      const LibraryFilter& filter, const KnownShapes& known,
                                      const LibraryContext& context)
{
    const auto searched = namedSearch(filter.search, context);
    std::set<Shape> shown;
    VariationGroups groups;
    std::vector<ListedCard> listedCards;
    for (const auto& grip : std::array{listed, generated} | std::views::join)
    {
        auto card = filteredCard(grip, filter, searched, known, context);
        if (!card || !shown.insert(card->shape).second)
        {
            continue;
        }
        if (auto entry = listedCard(grip, *std::move(card), filter, searched, context);
            recordNewVariation(entry, listedCards, groups))
        {
            listedCards.push_back(std::move(entry));
        }
    }
    sortPlacedInListOrder(listedCards, context);
    std::vector<LibraryCard> cards;
    std::ranges::move(listedCards | std::views::transform(&ListedCard::card), std::back_inserter(cards));
    return cards;
}

} // namespace guitarcomposer::guitar
