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
#include "engine/theory/pitch/Note.h"

#include <algorithm>
#include <array>
#include <cassert>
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
#include <type_traits>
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
    std::int32_t minRootOffset;
    std::int32_t maxRootOffset;
};

constexpr std::int32_t kSixthString = 0;
constexpr std::int32_t kFifthString = 1;
constexpr std::int32_t kFourthString = 2;
constexpr std::int32_t kMinRootOffset = 2;
constexpr std::int32_t kMaxRootOffset = 3;
constexpr std::array kCagedPositions{
    CagedPosition{.family = 'E', .rootString = kSixthString, .minRootOffset = 0, .maxRootOffset = 0},
    CagedPosition{
        .family = 'G', .rootString = kSixthString, .minRootOffset = kMinRootOffset, .maxRootOffset = kMaxRootOffset},
    CagedPosition{.family = 'A', .rootString = kFifthString, .minRootOffset = 0, .maxRootOffset = 0},
    CagedPosition{
        .family = 'C', .rootString = kFifthString, .minRootOffset = kMinRootOffset, .maxRootOffset = kMaxRootOffset},
    CagedPosition{.family = 'D', .rootString = kFourthString, .minRootOffset = 0, .maxRootOffset = 0},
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

double shapeDifficulty(const Shape& shape, const Fingering& fingering)
{
    return shapeDifficulty(shape, fingering, RankingWeights{});
}

LibraryEntry unnamedEntry(const Shape& shape, const ShapeId& id, const ShapeCategory category,
                          const LibraryContext& context)
{
    auto fingering = fingeringFor(shape, id, *context.library);
    const auto difficulty = shapeDifficulty(shape, fingering);
    return {.shape = shape,
            .fingering = std::move(fingering),
            .category = category,
            .difficulty = difficulty,
            .chord = std::nullopt,
            .quality = nullptr,
            .name = {},
            .nameUnderCapo = {}};
}

std::string nameUnderCapo(const theory::Chord& sounding, const LibraryContext& context)
{
    if (context.profile.capo == 0)
    {
        return {};
    }
    const auto underCapo = sounding.transposed(theory::intervalForSemitones(-context.profile.capo));
    return chordNameText(theory::spelledChord(underCapo, {}), context);
}

LibraryEntry commonEntry(const CommonShape& common, const Tuning& listTuning, const LibraryContext& context)
{
    auto entry =
        unnamedEntry(common.shape, ShapeId::of(common.shape, context.profile.tuning), ShapeCategory::Common, context);
    auto named =
        theory::describeChord(commonShapeChord(common, listTuning, context.profile.tuning, context.profile.capo),
                              *context.catalogue, context.options);
    entry.nameUnderCapo = nameUnderCapo(named.chord, context);
    entry.chord = std::move(named.chord);
    entry.quality = named.quality;
    entry.name = std::move(named.text);
    return entry;
}

std::string qualityName(const theory::ChordQuality& quality, const theory::DisplayOptions& options)
{
    auto symbol = theory::renderSymbol(quality, options);
    return symbol.empty() ? kMajorWord : symbol;
}

std::optional<std::int32_t> rootString(const Shape& shape, const std::int32_t rootPitchClass,
                                       const LibraryContext& context)
{
    const auto strings = shape.stringsPlaying(rootPitchClass, context.profile);
    return strings.empty() ? std::nullopt : std::optional{strings.front()};
}

std::optional<char> familyOf(const Shape& shape, const std::int32_t rootString, const LibraryContext& context)
{
    static const auto kStandardIntervals = standardTuning().intervals();
    if (!ShapeId::of(shape, context.profile.tuning).matchesTuning(kStandardIntervals))
    {
        return std::nullopt;
    }
    return cagedFamily(shape, rootString);
}

std::optional<std::string> movableName(const LibraryEntry& entry, const LibraryContext& context)
{
    if (!entry.chord || entry.quality == nullptr)
    {
        return std::nullopt;
    }
    const auto lowestRootString = rootString(entry.shape, entry.chord->root().pitchClass(), context);
    if (!lowestRootString)
    {
        return std::nullopt;
    }
    const auto quality = qualityName(*entry.quality, context.options);
    if (const auto family = familyOf(entry.shape, *lowestRootString, context))
    {
        return std::string(1, *family) + "-shape " + quality;
    }
    return quality;
}

void nameFromNotes(LibraryEntry& entry, const LibraryContext& context)
{
    const auto named = theory::nameNotes(theory::NoteInput::fromMidi(entry.shape.midiNotes(context.profile)),
                                         *context.catalogue, theory::SpellingContext{}, context.options);
    if (!named)
    {
        entry.name = formatShape(entry.shape);
        return;
    }
    entry.chord = named->chord;
    entry.quality = named->quality;
    if (entry.category == ShapeCategory::Movable)
    {
        entry.name = movableName(entry, context).value_or(named->text);
        return;
    }
    entry.name = named->text;
    entry.nameUnderCapo = nameUnderCapo(named->chord, context);
}

bool hasTooFewStringsToMove(const ShapeId& id, const Shape& shape)
{
    return id.movable() && shape.soundingCount() < kMinMovableStrings;
}

bool frettedEnoughToBeOpen(const Shape& shape)
{
    return std::ranges::count_if(shape.frets, [](const std::int32_t fret) { return fret > 0; }) >= kMinOpenFrettedNotes;
}

bool belongsInLibrary(const LibraryShape& libraryShape, const ShapeId& id, const Profile& profile)
{
    return id.matchesTuning(libraryShape.tuning) && libraryShape.shape.fitsOnNeck(profile) &&
           !hasTooFewStringsToMove(id, libraryShape.shape);
}

std::optional<ShapeCategory> categoryOf(const ShapeId& id, const Shape& shape)
{
    if (id.movable())
    {
        return ShapeCategory::Movable;
    }
    if (!frettedEnoughToBeOpen(shape))
    {
        return std::nullopt;
    }
    return ShapeCategory::Open;
}

void appendCommonEntries(std::vector<LibraryEntry>& entries, std::set<ShapeId>& listed, const CommonShapeList& common,
                         const LibraryContext& context)
{
    for (const auto& shape : common.shapes)
    {
        if (shape.shape.fitsOnNeck(context.profile) &&
            listed.insert(ShapeId::of(shape.shape, context.profile.tuning)).second)
        {
            entries.push_back(commonEntry(shape, common.tuning, context));
        }
    }
}

auto easiestFirst(const LibraryEntry& entry)
{
    return std::tie(entry.difficulty, entry.shape);
}

bool isPlainTriad(const LibraryEntry& entry, const LibraryContext& context)
{
    if (entry.quality == nullptr || !entry.chord ||
        (entry.quality->id != kMajorTriadId && entry.quality->id != kMinorTriadId))
    {
        return false;
    }
    return entry.shape.bassPitchClass(context.profile) == entry.chord->root().pitchClass();
}

using ListRank = std::array<std::int32_t, 4>;
constexpr std::int32_t kPlainTriadTier = 0;
constexpr std::int32_t kVariationTier = 1;

std::int32_t complexityOf(const LibraryEntry& entry)
{
    return entry.quality != nullptr ? entry.quality->complexity : std::numeric_limits<std::int32_t>::max();
}

ListRank openRank(const LibraryEntry& entry, const LibraryContext& context)
{
    if (isPlainTriad(entry, context) && entry.shape.highestFret().value_or(0) <= kPlainTriadHighestFret)
    {
        return {kPlainTriadTier, 0, 0, 0};
    }
    return {kVariationTier, complexityOf(entry), 0, 0};
}

std::int32_t familyRank(const LibraryEntry& entry, const LibraryContext& context)
{
    const auto family =
        entry.chord ? cagedFamilyForRoot(entry.shape, entry.chord->root().pitchClass(), context) : std::nullopt;
    const auto position = std::ranges::find(kFamilyOrder, family.value_or('\0'));
    return static_cast<std::int32_t>(std::distance(kFamilyOrder.begin(), position));
}

ListRank movableRank(const LibraryEntry& entry, const LibraryContext& context)
{
    const auto family = familyRank(entry, context);
    if (isPlainTriad(entry, context))
    {
        return {kPlainTriadTier, family, entry.quality->minor ? 1 : 0, -entry.shape.soundingCount()};
    }
    return {kVariationTier, complexityOf(entry), family, 0};
}

template <std::ranges::random_access_range Items, typename KeyOf> void sortByCachedKey(Items&& items, KeyOf keyOf)
{
    using Item = std::ranges::range_value_t<Items>;
    using Key = std::invoke_result_t<KeyOf&, const Item&>;
    std::vector<std::pair<Key, Item>> keyed;
    for (auto& item : items)
    {
        auto key = keyOf(item);
        keyed.emplace_back(std::move(key), std::move(item));
    }
    std::ranges::stable_sort(keyed, {}, &std::pair<Key, Item>::first);
    std::ranges::move(keyed | std::views::values, std::ranges::begin(items));
}

using ListOrder = std::tuple<ShapeCategory, ListRank, double>;

ListOrder listOrder(const LibraryEntry& entry, const double difficulty, const LibraryContext& context)
{
    if (entry.category == ShapeCategory::Common || entry.category == ShapeCategory::Generated)
    {
        // Common and generated shapes already come in their own order.
        return {entry.category, ListRank{}, 0.0};
    }
    const auto rank = entry.category == ShapeCategory::Open ? openRank(entry, context) : movableRank(entry, context);
    return {entry.category, rank, difficulty};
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

bool nameContains(const std::string_view name, const std::string_view search)
{
    return text::containsIgnoringCase(theory::withAsciiAccidentals(name), theory::withAsciiAccidentals(search));
}

bool passesShowFilter(const LibraryEntry& entry, const ShowFilter show)
{
    switch (show)
    {
    case ShowFilter::All:
        return true;
    case ShowFilter::Common:
        return entry.category == ShapeCategory::Common;
    case ShowFilter::Open:
        return entry.shape.usesOpenStrings();
    case ShowFilter::Movable:
        return !entry.shape.usesOpenStrings();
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

bool isAtNeckPosition(const LibraryCard& card, const NeckPosition position)
{
    if (position == NeckPosition::Any || card.category == ShapeCategory::Movable)
    {
        return true;
    }
    if (card.shape.usesOpenStrings())
    {
        return position == NeckPosition::Open;
    }
    return inFretRange(card.shape.lowestFret().value_or(0), position);
}

bool passesKnownFilter(const bool known, const KnownFilter filter)
{
    switch (filter)
    {
    case KnownFilter::All:
        return true;
    case KnownFilter::Known:
        return known;
    case KnownFilter::NotKnown:
        return !known;
    }
    return true;
}

struct MoveRange
{
    std::int32_t lowest = 0;
    std::int32_t highest = 0;
};

std::optional<MoveRange> moveRangeOnNeck(const Shape& shape, const LibraryContext& context)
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

bool matchesChord(const theory::PitchClassSet sounding, const std::int32_t bassPitchClass,
                  const theory::ChordTones& chord)
{
    const auto bassMatches = !chord.bass || bassPitchClass == *chord.bass;
    return sounding.contains(chord.root) && sounding.isSubsetOf(chord.allowed) && chord.required.isSubsetOf(sounding) &&
           bassMatches;
}

bool playsNotes(const Shape& shape, const theory::ChordTones& chord, const Profile& profile)
{
    const auto sounding = soundingInput(shape, profile);
    return sounding && matchesChord(sounding->pitchClasses, sounding->bassPitchClass, chord);
}

template <typename Accepts>
std::optional<std::int32_t> firstMove(const Shape& shape, const NeckPosition position, const LibraryContext& context,
                                      Accepts accepts)
{
    const auto moves = moveRangeOnNeck(shape, context);
    if (!moves)
    {
        return std::nullopt;
    }
    for (auto distance = moves->lowest; distance <= moves->highest; ++distance)
    {
        if (inRangeAfterMove(shape, distance, position) && accepts(distance))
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
                         return matchesChord(sounding->pitchClasses.transposed(distance),
                                             theory::pitchClassOf(sounding->bassPitchClass + distance), chord);
                     });
}

std::optional<std::int32_t> moveToRoot(const LibraryEntry& entry, const std::int32_t rootPitchClass,
                                       const NeckPosition position, const LibraryContext& context)
{
    return firstMove(entry.shape, position, context, [&](const std::int32_t distance)
                     { return isBuiltOnRootAfterMove(entry, distance, rootPitchClass); });
}

LibraryCard cardAsListed(const LibraryEntry& entry)
{
    return {.shape = entry.shape,
            .fingering = entry.fingering,
            .category = entry.category,
            .name = entry.name,
            .nameUnderCapo = entry.nameUnderCapo,
            .rootStrings = {},
            .moved = false,
            .known = false};
}

LibraryCard movedCard(const LibraryEntry& entry, const std::int32_t distance)
{
    auto card = cardAsListed(entry);
    card.shape = entry.shape.movedBy(distance);
    card.moved = true;
    return card;
}

void nameCard(LibraryCard& card, const theory::Chord& chord, const LibraryContext& context)
{
    card.name = chordNameText(chord, context);
    card.nameUnderCapo = nameUnderCapo(chord, context);
}

struct ChordWithTones
{
    theory::Chord chord;
    theory::ChordTones chordTones;
};

std::optional<ChordWithTones> searchedChordWithTones(const std::string_view search, const LibraryContext& context)
{
    return searchedChord(search).transform(
        [&](theory::Chord searched)
        {
            auto tones = theory::chordTones(searched, context.catalogue);
            return ChordWithTones{.chord = std::move(searched), .chordTones = std::move(tones)};
        });
}

theory::Chord withBassOfShape(const theory::Chord& chord, const Shape& shape, const LibraryContext& context)
{
    const auto bassPitchClass = shape.bassPitchClass(context.profile);
    if (!bassPitchClass || *bassPitchClass == chord.bassPitchClass())
    {
        return chord;
    }
    return theory::withBassPitchClass(chord, *bassPitchClass);
}

std::optional<LibraryCard> cardForChord(const LibraryEntry& entry, const ChordWithTones& searched,
                                        const NeckPosition position, const LibraryContext& context)
{
    return moveForEntry(entry, searched.chordTones, position, context)
        .transform(
            [&](const std::int32_t distance)
            {
                auto card = entry.category == ShapeCategory::Movable ? movedCard(entry, distance) : cardAsListed(entry);
                nameCard(card, withBassOfShape(searched.chord, card.shape, context), context);
                return card;
            });
}

bool inChordGroups(const LibraryEntry& entry, const theory::ChordGroupSet groups)
{
    return groups.empty() || (entry.quality != nullptr && groups.containsAny(theory::chordGroupsOf(*entry.quality)));
}

std::optional<LibraryCard> cardForRootAndGroups(const LibraryEntry& entry, const LibraryFilter& filter,
                                                const LibraryContext& context)
{
    if (!inChordGroups(entry, filter.chordGroups))
    {
        return std::nullopt;
    }
    if (!filter.rootPitchClass)
    {
        return cardAsListed(entry);
    }
    if (!entry.chord)
    {
        return std::nullopt;
    }
    if (entry.category == ShapeCategory::Movable)
    {
        return moveToRoot(entry, *filter.rootPitchClass, filter.position, context)
            .transform(
                [&](const std::int32_t distance)
                {
                    auto card = movedCard(entry, distance);
                    const auto moved = entry.chord->transposed(theory::intervalForSemitones(distance));
                    nameCard(card, theory::spelledChord(moved, {}), context);
                    return card;
                });
    }
    if (entry.chord->root().pitchClass() != *filter.rootPitchClass)
    {
        return std::nullopt;
    }
    return cardAsListed(entry);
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
    ListOrder order;
};

std::optional<CardChord> cardChord(const LibraryEntry& entry, const LibraryFilter& filter,
                                   const std::optional<ChordWithTones>& searched)
{
    if (searched)
    {
        return CardChord{.rootPitchClass = searched->chord.root().pitchClass(),
                         .intervals = searched->chord.rootRelativeMask()};
    }
    if (!entry.chord)
    {
        return std::nullopt;
    }
    return CardChord{.rootPitchClass = filter.rootPitchClass.value_or(entry.chord->root().pitchClass()),
                     .intervals = entry.chord->rootRelativeMask()};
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

bool isNearCopyOf(const ListedCard& candidate, const ListedCard& listed)
{
    assert(candidate.chord && listed.chord);
    const auto shift = shiftBetween(listed.card.shape, candidate.card.shape);
    if (!shift || (*shift != 0 && !canMoveToAnyRoot(candidate.card)))
    {
        return false;
    }
    const auto rootMove = listed.chord->rootPitchClass - candidate.chord->rootPitchClass - *shift;
    const bool isGenerated = candidate.card.category == ShapeCategory::Generated;
    const bool sameFingerCount = candidate.card.fingering.fingerCount() == listed.card.fingering.fingerCount();
    return theory::pitchClassOf(rootMove) == 0 && oneStringApart(listed.card.shape, candidate.card.shape, *shift) &&
           (isGenerated || sameFingerCount);
}

using NearCopyGroup = std::tuple<std::uint16_t, bool, std::int32_t>;

std::optional<NearCopyGroup> nearCopyGroup(const ListedCard& candidate)
{
    if (!candidate.chord)
    {
        return std::nullopt;
    }
    const bool movesToAnyRoot = canMoveToAnyRoot(candidate.card);
    return NearCopyGroup{candidate.chord->intervals.mask(), movesToAnyRoot,
                         movesToAnyRoot ? 0 : candidate.chord->rootPitchClass};
}

std::optional<LibraryCard> filteredCard(const LibraryEntry& entry, const LibraryFilter& filter,
                                        const std::optional<ChordWithTones>& searched, const KnownShapes& known,
                                        const LibraryContext& context)
{
    if (const auto nameText = searched ? std::string_view{} : text::trimmed(filter.search);
        !passesShowFilter(entry, filter.show) || !nameContains(entry.name, nameText))
    {
        return std::nullopt;
    }
    auto card = searched ? cardForChord(entry, *searched, filter.position, context)
                         : cardForRootAndGroups(entry, filter, context);
    if (!card || !isAtNeckPosition(*card, filter.position))
    {
        return std::nullopt;
    }
    card->known = known.contains(ShapeId::of(card->shape, context.profile.tuning));
    if (!passesKnownFilter(card->known, filter.known))
    {
        return std::nullopt;
    }
    return card;
}

ListedCard listedCard(const LibraryEntry& entry, LibraryCard card, const LibraryFilter& filter,
                      const std::optional<ChordWithTones>& searched, const LibraryContext& context)
{
    auto chord = cardChord(entry, filter, searched);
    if (chord)
    {
        card.rootStrings = card.shape.stringsPlaying(chord->rootPitchClass, context.profile);
    }
    const auto order = listOrder(entry, shapeDifficulty(card.shape, card.fingering), context);
    return {.card = std::move(card), .chord = std::move(chord), .order = order};
}

using NearCopyGroups = std::map<NearCopyGroup, std::vector<std::size_t>>;

bool recordUnlessNearCopy(const ListedCard& candidate, const std::span<const ListedCard> earlierCards,
                          NearCopyGroups& groups)
{
    const auto group = nearCopyGroup(candidate);
    if (!group)
    {
        return true;
    }
    auto& members = groups[*group];
    if (std::ranges::any_of(members,
                            [&](const std::size_t earlier) { return isNearCopyOf(candidate, earlierCards[earlier]); }))
    {
        return false;
    }
    members.push_back(earlierCards.size());
    return true;
}

std::vector<LibraryEntry> knownEntriesMissingFrom(const std::span<const LibraryEntry> listed, const KnownShapes& known,
                                                  const LibraryContext& context)
{
    const auto& tuning = context.profile.tuning;
    auto missing = known;
    for (const auto& entry : listed)
    {
        const auto id = ShapeId::of(entry.shape, tuning);
        // Common chords can't move to other roots, so a known movable shape needs its own entry.
        if (entry.category != ShapeCategory::Common || !id.movable())
        {
            missing.erase(id);
        }
    }
    std::vector<LibraryEntry> entries;
    for (const auto& id : missing)
    {
        const auto shape = id.movable() ? id.pattern().movedBy(kFirstFret) : id.pattern();
        if (id.matchesTuning(tuning) && shape.fitsOnNeck(context.profile))
        {
            auto entry = unnamedEntry(shape, id, id.movable() ? ShapeCategory::Movable : ShapeCategory::Open, context);
            nameFromNotes(entry, context);
            entries.push_back(std::move(entry));
        }
    }
    return entries;
}

bool isListedAsCommon(const Shape& shape, const std::span<const ListedCard> cards, const Tuning& tuning)
{
    const auto id = ShapeId::of(shape, tuning);
    return std::ranges::any_of(
        cards, [&](const ListedCard& listed)
        { return listed.card.category == ShapeCategory::Common && ShapeId::of(listed.card.shape, tuning) == id; });
}

} // namespace

std::string chordNameText(const theory::Chord& chord, const LibraryContext& context)
{
    return theory::describeChord(chord, *context.catalogue, context.options).text;
}

bool canMoveToAnyRoot(const LibraryCard& card)
{
    return card.category == ShapeCategory::Movable && !card.moved;
}

std::optional<char> cagedFamily(const Shape& shape, const std::int32_t rootString)
{
    const auto lowest = shape.lowestFret();
    if (!lowest || rootString < 0 || rootString >= shape.stringCount() || !shape.sounds(rootString))
    {
        return std::nullopt;
    }
    const auto rootOffset = shape.fretOn(rootString) - *lowest;
    const auto position = std::ranges::find_if(kCagedPositions,
                                               [&](const CagedPosition& candidate)
                                               {
                                                   return candidate.rootString == rootString &&
                                                          rootOffset >= candidate.minRootOffset &&
                                                          rootOffset <= candidate.maxRootOffset;
                                               });
    if (position == kCagedPositions.end())
    {
        return std::nullopt;
    }
    return position->family;
}

std::optional<char> cagedFamilyForRoot(const Shape& shape, const std::int32_t rootPitchClass,
                                       const LibraryContext& context)
{
    const auto lowestRootString = rootString(shape, rootPitchClass, context);
    return lowestRootString ? familyOf(shape, *lowestRootString, context) : std::nullopt;
}

Fingering fingeringFor(const Shape& shape, const ShapeId& id, const ShapeLibrary& library)
{
    return storedOrFingered(shape, library.fingeringFor(id), kHandFingers).value_or(Fingering{});
}

std::vector<LibraryEntry> libraryEntries(const LibraryContext& context, const CommonShapeList& common)
{
    std::set<ShapeId> listed;
    std::vector<LibraryEntry> entries;
    appendCommonEntries(entries, listed, common, context);
    const auto commonCount = entries.size();

    for (const auto& libraryShape : context.library->shapes())
    {
        const auto id = ShapeId::of(libraryShape.shape, context.profile.tuning);
        if (!belongsInLibrary(libraryShape, id, context.profile) || !listed.insert(id).second)
        {
            continue;
        }
        const auto category = categoryOf(id, libraryShape.shape);
        if (!category)
        {
            continue;
        }
        auto entry = unnamedEntry(libraryShape.shape, id, *category, context);
        nameFromNotes(entry, context);
        entries.push_back(std::move(entry));
    }
    sortByCachedKey(entries | std::views::drop(commonCount), [&](const LibraryEntry& entry)
                    { return std::pair{listOrder(entry, entry.difficulty, context), entry.shape}; });
    return entries;
}

KnownCounts countKnown(const KnownShapes& known, const Tuning& tuning)
{
    KnownCounts counts;
    for (const auto& id : known)
    {
        if (!id.matchesTuning(tuning))
        {
            continue;
        }
        if (id.movable())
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

std::optional<theory::Chord> searchedChord(const std::string_view search)
{
    const auto readable = [](const theory::Note note) { return theory::withoutDoubleAccidental(note, {}); };
    return chordInSearch(search).transform(
        [&](const theory::Chord& chord)
        { return theory::Chord(readable(chord.root()), chord.formula(), chord.bass().transform(readable)); });
}

bool playsChord(const Shape& shape, const theory::Chord& chord, const LibraryContext& context)
{
    return playsNotes(shape, theory::chordTones(chord, context.catalogue), context.profile);
}

std::optional<std::int32_t> moveForEntry(const LibraryEntry& entry, const theory::ChordTones& tones,
                                         const NeckPosition position, const LibraryContext& context)
{
    if (entry.category != ShapeCategory::Movable)
    {
        return playsNotes(entry.shape, tones, context.profile) ? std::optional(0) : std::nullopt;
    }
    return moveForChord(entry.shape, tones, position, context);
}

bool isBuiltOnRootAfterMove(const LibraryEntry& entry, const std::int32_t distance, const std::int32_t rootPitchClass)
{
    return entry.chord && theory::pitchClassOf(entry.chord->root().pitchClass() + distance) == rootPitchClass;
}

std::vector<LibraryEntry> generatedEntries(const theory::Chord& chord, const LibraryContext& context)
{
    auto named = theory::describeChord(chord, *context.catalogue, context.options);
    const ShapeSources sources{
        .catalogue = context.catalogue, .library = context.library, .known = nullptr, .weights = {}};
    std::vector<LibraryEntry> entries;
    for (auto& ranked : generateShapes(chord, context.profile, sources))
    {
        entries.push_back({.shape = std::move(ranked.shape),
                           .fingering = std::move(ranked.fingering),
                           .category = ShapeCategory::Generated,
                           .difficulty = ranked.difficulty,
                           .chord = named.chord,
                           .quality = named.quality,
                           .name = named.text,
                           .nameUnderCapo = {}});
    }
    std::ranges::sort(entries, {}, easiestFirst);
    return entries;
}

std::vector<LibraryCard> libraryCards(const std::span<const LibraryEntry> listed,
                                      const std::span<const LibraryEntry> generated, const LibraryFilter& filter,
                                      const KnownShapes& known, const LibraryContext& context)
{
    const auto searched = searchedChordWithTones(filter.search, context);
    std::set<Shape> seenShapes;
    NearCopyGroups groups;
    std::vector<ListedCard> listedCards;
    for (const auto& entry : std::array{listed, generated} | std::views::join)
    {
        auto card = filteredCard(entry, filter, searched, known, context);
        if (!card || !seenShapes.insert(card->shape).second)
        {
            continue;
        }
        auto candidate = listedCard(entry, *std::move(card), filter, searched, context);
        const bool isNearCopy = !recordUnlessNearCopy(candidate, listedCards, groups);
        if (!isNearCopy || candidate.card.known)
        {
            listedCards.push_back(std::move(candidate));
        }
    }
    // These are added after the near-copy check, so they don't hide other shapes.
    // A search can already have some of them as generated shapes.
    for (const auto& entry : knownEntriesMissingFrom(listed, known, context))
    {
        if (auto card = filteredCard(entry, filter, searched, known, context);
            card && !isListedAsCommon(card->shape, listedCards, context.profile.tuning))
        {
            std::erase_if(listedCards, [&](const ListedCard& other) { return other.card.shape == card->shape; });
            listedCards.push_back(listedCard(entry, *std::move(card), filter, searched, context));
        }
    }
    std::ranges::stable_sort(listedCards, {}, &ListedCard::order);
    std::vector<LibraryCard> cards;
    std::ranges::move(listedCards | std::views::transform(&ListedCard::card), std::back_inserter(cards));
    return cards;
}

} // namespace guitarcomposer::guitar
