// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/UserSettings.h"

#include "engine/guitar/Tuning.h"
#include "plugin/StateValues.h"

#include <algorithm>
#include <nlohmann/json.hpp>

namespace guitarcomposer::plugin
{

namespace
{

using Json = nlohmann::json;
using OrderedJson = nlohmann::ordered_json;

constexpr int kJsonIndent = 2;

constexpr Names<theory::SymbolStyle, 4> kSymbolStyles{{{theory::SymbolStyle::Pop, "pop"},
                                                       {theory::SymbolStyle::Jazz, "jazz"},
                                                       {theory::SymbolStyle::Long, "long"},
                                                       {theory::SymbolStyle::Harte, "harte"}}};
constexpr Names<theory::Accidentals, 2> kAccidentalStyles{
    {{theory::Accidentals::Ascii, "ascii"}, {theory::Accidentals::Unicode, "unicode"}}};
constexpr Names<theory::SpellingPolicy, 3> kSpellingPolicies{{{theory::SpellingPolicy::ScaleAware, "scale"},
                                                              {theory::SpellingPolicy::Sharps, "sharps"},
                                                              {theory::SpellingPolicy::Flats, "flats"}}};
constexpr Names<theory::OctaveConvention, 2> kOctaveConventions{
    {{theory::OctaveConvention::MiddleC4, "c4"}, {theory::OctaveConvention::MiddleC3, "c3"}}};
constexpr Names<theory::NumeralReference, 2> kNumeralReferences{
    {{theory::NumeralReference::MajorOfTonic, "major"}, {theory::NumeralReference::CurrentScale, "scale"}}};
constexpr Names<theory::InversionStyle, 2> kInversionStyles{
    {{theory::InversionStyle::FiguredBass, "figured"}, {theory::InversionStyle::SlashDegree, "slash"}}};
constexpr Names<guitar::ShapeStyle, 3> kShapeStyles{{{guitar::ShapeStyle::Either, "either"},
                                                     {guitar::ShapeStyle::Open, "open"},
                                                     {guitar::ShapeStyle::Barre, "barre"}}};
constexpr Names<guitar::Difficulty, 4> kDifficultyNames{{{guitar::Difficulty::Easy, "easy"},
                                                         {guitar::Difficulty::Medium, "medium"},
                                                         {guitar::Difficulty::Hard, "hard"},
                                                         {guitar::Difficulty::VeryHard, "very-hard"}}};

const Json* member(const Json& object, const char* key)
{
    if (!object.is_object())
    {
        return nullptr;
    }
    const auto found = object.find(key);
    return found == object.end() ? nullptr : &*found;
}

std::optional<int> integerIn(const Json& object, const char* key, const int min, const int max)
{
    const auto* value = member(object, key);
    if (value == nullptr || !value->is_number_integer())
    {
        return std::nullopt;
    }
    const auto number = value->get<long long>();
    return number >= min && number <= max ? std::optional(static_cast<int>(number)) : std::nullopt;
}

std::optional<bool> boolean(const Json& object, const char* key)
{
    const auto* value = member(object, key);
    return value != nullptr && value->is_boolean() ? std::optional(value->get<bool>()) : std::nullopt;
}

template <typename Enum, std::size_t Size>
std::optional<Enum> choiceOf(const Json& value, const Names<Enum, Size>& names)
{
    if (!value.is_string())
    {
        return std::nullopt;
    }
    return findChoice(std::string_view(value.get_ref<const std::string&>()), names);
}

template <typename Enum, std::size_t Size>
std::optional<Enum> choice(const Json& object, const char* key, const Names<Enum, Size>& names)
{
    const auto* value = member(object, key);
    return value == nullptr ? std::nullopt : choiceOf(*value, names);
}

std::optional<guitar::DifficultySet> difficultiesFrom(const Json& object)
{
    const auto* value = member(object, "difficulties");
    if (value == nullptr || !value->is_array())
    {
        return std::nullopt;
    }
    guitar::DifficultySet difficulties;
    for (const auto& name : *value)
    {
        const auto level = choiceOf(name, kDifficultyNames);
        if (!level)
        {
            return std::nullopt;
        }
        difficulties = difficulties.with(*level);
    }
    return difficulties.empty() ? std::nullopt : std::optional(difficulties);
}

std::optional<guitar::FretRegion> regionFrom(const Json& object)
{
    const auto* value = member(object, "region");
    if (value == nullptr)
    {
        return std::nullopt;
    }
    const auto low = integerIn(*value, "low", 0, guitar::kFretLimit);
    if (!low)
    {
        return std::nullopt;
    }
    const int high = integerIn(*value, "high", 0, guitar::kFretLimit).value_or(guitar::FretRegion{}.high);
    return guitar::FretRegion{.low = *low, .high = std::max(high, *low)};
}

theory::DisplayOptions displayFrom(const Json& object)
{
    theory::DisplayOptions display;
    display.symbolStyle = choice(object, "symbolStyle", kSymbolStyles).value_or(display.symbolStyle);
    display.accidentals = choice(object, "accidentals", kAccidentalStyles).value_or(display.accidentals);
    display.showSlashBass = boolean(object, "showSlashBass").value_or(display.showSlashBass);
    display.spelling = choice(object, "spelling", kSpellingPolicies).value_or(display.spelling);
    display.octaves = choice(object, "octaves", kOctaveConventions).value_or(display.octaves);
    display.numeralReference =
        choice(object, "numeralReference", kNumeralReferences).value_or(display.numeralReference);
    display.inversionStyle =
        choice(object, "inversionStyle", kInversionStyles).value_or(display.inversionStyle);
    display.secondaryNumerals = boolean(object, "secondaryNumerals").value_or(display.secondaryNumerals);
    return display;
}

HandSettings handFrom(const Json& object)
{
    HandSettings hand;
    hand.highestFret = integerIn(object, "highestFret", 1, guitar::kFretLimit).value_or(hand.highestFret);
    hand.maxSpan = integerIn(object, "maxSpan", guitar::kMinSpan, guitar::kMaxSpan).value_or(hand.maxSpan);
    hand.maxFingers = integerIn(object, "maxFingers", 1, guitar::kHandFingers).value_or(hand.maxFingers);
    auto& [style, region, difficulties, partialShapes] = hand.preferences;
    style = choice(object, "shapeStyle", kShapeStyles).value_or(style);
    difficulties = difficultiesFrom(object).value_or(difficulties);
    partialShapes = boolean(object, "partialShapes").value_or(partialShapes);
    region = regionFrom(object);
    return hand;
}

guitar::KnownShapes knownShapesFrom(const Json& object)
{
    guitar::KnownShapes known;
    const auto* value = member(object, "knownShapes");
    if (value == nullptr || !value->is_array())
    {
        return known;
    }
    for (const auto& text : *value)
    {
        if (text.is_string())
        {
            if (auto key = guitar::ShapeKey::parse(text.get<std::string>()))
            {
                known.insert(*std::move(key));
            }
        }
    }
    return known;
}

template <typename Value> void copyIfChanged(Value& target, const Value& before, const Value& after)
{
    if (after != before)
    {
        target = after;
    }
}

void applyKnownShapeChanges(guitar::KnownShapes& known, const guitar::KnownShapes& before,
                            const guitar::KnownShapes& after)
{
    for (const auto& key : after)
    {
        if (!before.contains(key))
        {
            known.insert(key);
        }
    }
    for (const auto& key : before)
    {
        if (!after.contains(key))
        {
            known.erase(key);
        }
    }
}

OrderedJson displayJson(const theory::DisplayOptions& display)
{
    return {{"symbolStyle", nameOf(kSymbolStyles, display.symbolStyle)},
            {"accidentals", nameOf(kAccidentalStyles, display.accidentals)},
            {"showSlashBass", display.showSlashBass},
            {"spelling", nameOf(kSpellingPolicies, display.spelling)},
            {"octaves", nameOf(kOctaveConventions, display.octaves)},
            {"numeralReference", nameOf(kNumeralReferences, display.numeralReference)},
            {"inversionStyle", nameOf(kInversionStyles, display.inversionStyle)},
            {"secondaryNumerals", display.secondaryNumerals}};
}

OrderedJson handJson(const HandSettings& hand)
{
    const auto& [style, region, difficulties, partialShapes] = hand.preferences;
    auto names = OrderedJson::array();
    for (const auto& [level, name] : kDifficultyNames)
    {
        if (difficulties.contains(level))
        {
            names.push_back(name);
        }
    }
    OrderedJson regionJson = nullptr;
    if (region)
    {
        regionJson = {{"low", region->low}, {"high", region->high}};
    }
    return {{"highestFret", hand.highestFret},
            {"maxSpan", hand.maxSpan},
            {"maxFingers", hand.maxFingers},
            {"shapeStyle", nameOf(kShapeStyles, style)},
            {"difficulties", names},
            {"partialShapes", partialShapes},
            {"region", regionJson}};
}

} // namespace

std::string toJson(const UserSettings& settings, const std::string_view previousText)
{
    auto known = OrderedJson::array();
    for (const auto& key : settings.knownShapes)
    {
        known.push_back(key.toString());
    }
    const OrderedJson current{{"display", displayJson(settings.display)},
                              {"leftHanded", settings.leftHanded},
                              {"hand", handJson(settings.hand)},
                              {"knownShapes", known}};

    auto document = OrderedJson::parse(previousText, nullptr, false);
    if (document.is_discarded() || !document.is_object())
    {
        document = OrderedJson{{"version", kUserSettingsVersion}};
    }
    const auto& previousVersion = document["version"];
    const int version = previousVersion.is_number_integer()
                            ? std::max(previousVersion.get<int>(), kUserSettingsVersion)
                            : kUserSettingsVersion;
    document.merge_patch(current);
    document["version"] = version;
    return document.dump(kJsonIndent);
}

std::optional<UserSettings> userSettingsFromJson(const std::string_view text)
{
    const auto document = Json::parse(text, nullptr, false);
    if (document.is_discarded() || !document.is_object())
    {
        return std::nullopt;
    }

    UserSettings settings;
    if (const auto* display = member(document, "display"))
    {
        settings.display = displayFrom(*display);
    }
    settings.leftHanded = boolean(document, "leftHanded").value_or(settings.leftHanded);
    if (const auto* hand = member(document, "hand"))
    {
        settings.hand = handFrom(*hand);
    }
    settings.knownShapes = knownShapesFrom(document);
    return settings;
}

HandSettings handOf(const guitar::Profile& profile)
{
    return {.highestFret = profile.highestFret,
            .maxSpan = profile.maxSpan,
            .maxFingers = profile.maxFingers,
            .preferences = profile.preferences};
}

guitar::Profile withHand(guitar::Profile profile, const HandSettings& hand)
{
    profile.highestFret = hand.highestFret;
    profile.maxSpan = hand.maxSpan;
    profile.maxFingers = hand.maxFingers;
    profile.preferences = hand.preferences;
    return profile.clamped();
}

void applyChanges(HandSettings& settings, const HandSettings& before, const HandSettings& after)
{
    auto& [highestFret, maxSpan, maxFingers, preferences] = settings;
    auto& [style, region, difficulties, partialShapes] = preferences;
    copyIfChanged(highestFret, before.highestFret, after.highestFret);
    copyIfChanged(maxSpan, before.maxSpan, after.maxSpan);
    copyIfChanged(maxFingers, before.maxFingers, after.maxFingers);
    copyIfChanged(style, before.preferences.style, after.preferences.style);
    copyIfChanged(region, before.preferences.region, after.preferences.region);
    copyIfChanged(difficulties, before.preferences.difficulties, after.preferences.difficulties);
    copyIfChanged(partialShapes, before.preferences.partialShapes, after.preferences.partialShapes);
}

void applyChanges(theory::DisplayOptions& settings, const theory::DisplayOptions& before,
                  const theory::DisplayOptions& after)
{
    auto& [symbolStyle, accidentals, showSlashBass, spelling, octaves, numeralReference, inversionStyle,
           secondaryNumerals] = settings;
    copyIfChanged(symbolStyle, before.symbolStyle, after.symbolStyle);
    copyIfChanged(accidentals, before.accidentals, after.accidentals);
    copyIfChanged(showSlashBass, before.showSlashBass, after.showSlashBass);
    copyIfChanged(spelling, before.spelling, after.spelling);
    copyIfChanged(octaves, before.octaves, after.octaves);
    copyIfChanged(numeralReference, before.numeralReference, after.numeralReference);
    copyIfChanged(inversionStyle, before.inversionStyle, after.inversionStyle);
    copyIfChanged(secondaryNumerals, before.secondaryNumerals, after.secondaryNumerals);
}

void applyChanges(UserSettings& settings, const UserSettings& before, const UserSettings& after)
{
    auto& [display, leftHanded, hand, knownShapes] = settings;
    applyChanges(display, before.display, after.display);
    copyIfChanged(leftHanded, before.leftHanded, after.leftHanded);
    applyChanges(hand, before.hand, after.hand);
    applyKnownShapeChanges(knownShapes, before.knownShapes, after.knownShapes);
}

} // namespace guitarcomposer::plugin
