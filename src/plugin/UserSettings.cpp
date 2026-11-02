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

constexpr Names<theory::SymbolStyle, 3> kSymbolStyles{{{theory::SymbolStyle::Pop, "pop"},
                                                       {theory::SymbolStyle::Jazz, "jazz"},
                                                       {theory::SymbolStyle::Harte, "harte"}}};
constexpr Names<theory::SpellingPolicy, 3> kSpellingPolicies{{{theory::SpellingPolicy::ScaleAware, "scale"},
                                                              {theory::SpellingPolicy::Sharps, "sharps"},
                                                              {theory::SpellingPolicy::Flats, "flats"}}};
constexpr Names<theory::NumeralReference, 2> kNumeralReferences{
    {{theory::NumeralReference::MajorOfTonic, "major"}, {theory::NumeralReference::CurrentScale, "scale"}}};
constexpr Names<guitar::ShapeStyle, 3> kShapeStyles{{{guitar::ShapeStyle::Either, "either"},
                                                     {guitar::ShapeStyle::Open, "open"},
                                                     {guitar::ShapeStyle::Barre, "barre"}}};
constexpr Names<guitar::Difficulty, 4> kDifficultyNames{{{guitar::Difficulty::Easy, "easy"},
                                                         {guitar::Difficulty::Medium, "medium"},
                                                         {guitar::Difficulty::Hard, "hard"},
                                                         {guitar::Difficulty::VeryHard, "very-hard"}}};
constexpr Names<ColourTheme, 2> kColourThemes{{{ColourTheme::Dark, "dark"}, {ColourTheme::Light, "light"}}};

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
    return guitar::FretRegion{.low = *low, .high = high}.clamped();
}

ChordNameSettings chordNamesFrom(const Json& object)
{
    ChordNameSettings names;
    names.symbolStyle = choice(object, "symbolStyle", kSymbolStyles).value_or(names.symbolStyle);
    names.spelling = choice(object, "spelling", kSpellingPolicies).value_or(names.spelling);
    names.numeralReference =
        choice(object, "numeralReference", kNumeralReferences).value_or(names.numeralReference);
    names.secondaryNumerals = boolean(object, "secondaryNumerals").value_or(names.secondaryNumerals);
    return names;
}

std::optional<WindowSize> windowSizeFrom(const Json& object)
{
    const auto* value = member(object, "size");
    if (value == nullptr)
    {
        return std::nullopt;
    }
    const auto width = integerIn(*value, "width", 1, kMaxWindowDimension);
    const auto height = integerIn(*value, "height", 1, kMaxWindowDimension);
    if (!width || !height)
    {
        return std::nullopt;
    }
    return WindowSize{.width = *width, .height = *height};
}

std::optional<int> scalePercentFrom(const Json& object)
{
    const auto percent = integerIn(object, "scalePercent", kScalePercents.front(), kScalePercents.back());
    return percent && std::ranges::contains(kScalePercents, *percent) ? percent : std::nullopt;
}

WindowSettings windowFrom(const Json& object)
{
    WindowSettings window;
    window.size = windowSizeFrom(object).value_or(window.size);
    window.scalePercent = scalePercentFrom(object).value_or(window.scalePercent);
    window.theme = choice(object, "theme", kColourThemes).value_or(window.theme);
    window.statusBar = boolean(object, "statusBar").value_or(window.statusBar);
    return window;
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

OrderedJson chordNamesJson(const ChordNameSettings& names)
{
    return {{"symbolStyle", nameOf(kSymbolStyles, names.symbolStyle)},
            {"spelling", nameOf(kSpellingPolicies, names.spelling)},
            {"numeralReference", nameOf(kNumeralReferences, names.numeralReference)},
            {"secondaryNumerals", names.secondaryNumerals}};
}

OrderedJson windowJson(const WindowSettings& window)
{
    return {{"size", {{"width", window.size.width}, {"height", window.size.height}}},
            {"scalePercent", window.scalePercent},
            {"theme", nameOf(kColourThemes, window.theme)},
            {"statusBar", window.statusBar}};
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
    const OrderedJson current{{"chordNames", chordNamesJson(settings.chordNames)},
                              {"leftHanded", settings.leftHanded},
                              {"hand", handJson(settings.hand)},
                              {"window", windowJson(settings.window)},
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
    if (const auto* names = member(document, "chordNames"))
    {
        settings.chordNames = chordNamesFrom(*names);
    }
    settings.leftHanded = boolean(document, "leftHanded").value_or(settings.leftHanded);
    if (const auto* hand = member(document, "hand"))
    {
        settings.hand = handFrom(*hand);
    }
    if (const auto* window = member(document, "window"))
    {
        settings.window = windowFrom(*window);
    }
    settings.knownShapes = knownShapesFrom(document);
    return settings;
}

theory::DisplayOptions displayOptionsOf(const ChordNameSettings& names)
{
    return {.symbolStyle = names.symbolStyle,
            .accidentals = theory::Accidentals::Unicode,
            .showSlashBass = true,
            .spelling = names.spelling,
            .octaves = theory::OctaveConvention::MiddleC4,
            .numeralReference = names.numeralReference,
            .inversionStyle = theory::InversionStyle::SlashDegree,
            .secondaryNumerals = names.secondaryNumerals};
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

void applyChanges(ChordNameSettings& settings, const ChordNameSettings& before,
                  const ChordNameSettings& after)
{
    auto& [symbolStyle, spelling, numeralReference, secondaryNumerals] = settings;
    copyIfChanged(symbolStyle, before.symbolStyle, after.symbolStyle);
    copyIfChanged(spelling, before.spelling, after.spelling);
    copyIfChanged(numeralReference, before.numeralReference, after.numeralReference);
    copyIfChanged(secondaryNumerals, before.secondaryNumerals, after.secondaryNumerals);
}

} // namespace guitarcomposer::plugin
