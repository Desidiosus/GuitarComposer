// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/UserSettings.h"

#include "engine/guitar/Tuning.h"

#include <algorithm>
#include <nlohmann/json.hpp>

namespace guitarcomposer::plugin
{

namespace
{

using Json = nlohmann::json;
using OrderedJson = nlohmann::ordered_json;

constexpr int kJsonIndent = 2;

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

OrderedJson displayJson(const theory::DisplayOptions& display)
{
    return {{"symbolStyle", choiceName(kSymbolStyles, display.symbolStyle).toStdString()},
            {"accidentals", choiceName(kAccidentalStyles, display.accidentals).toStdString()},
            {"showSlashBass", display.showSlashBass},
            {"spelling", choiceName(kSpellingPolicies, display.spelling).toStdString()},
            {"octaves", choiceName(kOctaveConventions, display.octaves).toStdString()},
            {"numeralReference", choiceName(kNumeralReferences, display.numeralReference).toStdString()},
            {"inversionStyle", choiceName(kInversionStyles, display.inversionStyle).toStdString()},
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
            {"shapeStyle", choiceName(kShapeStyles, style).toStdString()},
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

} // namespace guitarcomposer::plugin
