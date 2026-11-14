// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/settings/UserSettings.h"

#include "engine/guitar/instrument/Tuning.h"
#include "plugin/state/StateValues.h"

#include <algorithm>
#include <cstdint>
#include <nlohmann/json.hpp>

namespace guitarcomposer::plugin
{

namespace
{

using Json = nlohmann::json;
using OrderedJson = nlohmann::ordered_json;

constexpr std::int32_t kJsonIndent = 2;

constexpr Names<theory::SymbolStyle, 3> kSymbolStyles{
    {{theory::SymbolStyle::Pop, "pop"}, {theory::SymbolStyle::Jazz, "jazz"}, {theory::SymbolStyle::Harte, "harte"}}};
constexpr Names<theory::SpellingPolicy, 3> kSpellingPolicies{{{theory::SpellingPolicy::ScaleAware, "scale"},
                                                              {theory::SpellingPolicy::Sharps, "sharps"},
                                                              {theory::SpellingPolicy::Flats, "flats"}}};
constexpr Names<theory::NumeralReference, 2> kNumeralReferences{
    {{theory::NumeralReference::MajorOfTonic, "major"}, {theory::NumeralReference::CurrentScale, "scale"}}};
constexpr Names<guitar::ShapeStyle, 3> kShapeStyles{
    {{guitar::ShapeStyle::Either, "either"}, {guitar::ShapeStyle::Open, "open"}, {guitar::ShapeStyle::Barre, "barre"}}};
constexpr Names<guitar::Difficulty, 4> kDifficultyNames{{{guitar::Difficulty::Easy, "easy"},
                                                         {guitar::Difficulty::Medium, "medium"},
                                                         {guitar::Difficulty::Hard, "hard"},
                                                         {guitar::Difficulty::VeryHard, "very-hard"}}};
constexpr Names<ColourTheme, 2> kColourThemes{{{ColourTheme::Dark, "dark"}, {ColourTheme::Light, "light"}}};
constexpr Names<FretSpacing, 3> kFretSpacings{
    {{FretSpacing::Realistic, "realistic"}, {FretSpacing::Gentle, "gentle"}, {FretSpacing::Even, "even"}}};
constexpr Names<CapoLook, 2> kCapoLooks{{{CapoLook::Nut, "nut"}, {CapoLook::Bar, "bar"}}};
constexpr Names<FretboardColour, kFretboardColourCount> kFretboardColours{{{FretboardColour::Gold, "gold"},
                                                                           {FretboardColour::Mint, "mint"},
                                                                           {FretboardColour::Blue, "blue"},
                                                                           {FretboardColour::Violet, "violet"},
                                                                           {FretboardColour::Rose, "rose"}}};
constexpr Names<GridStep, 3> kGridSteps{
    {{GridStep::Quarter, "1/4"}, {GridStep::Eighth, "1/8"}, {GridStep::Sixteenth, "1/16"}}};

constexpr double kQuarterBeats = 1.0;
constexpr double kEighthBeats = 0.5;
constexpr double kSixteenthBeats = 0.25;

const Json& memberOrNull(const Json& object, const char* key)
{
    static const Json kNull;
    if (!object.is_object())
    {
        return kNull;
    }
    const auto found = object.find(key);
    return found == object.end() ? kNull : *found;
}

std::optional<std::int32_t> integerIn(const Json& object, const char* key, const std::int32_t min,
                                      const std::int32_t max)
{
    const auto& value = memberOrNull(object, key);
    if (!value.is_number_integer())
    {
        return std::nullopt;
    }
    const auto number = value.get<std::int64_t>();
    return number >= min && number <= max ? std::optional(static_cast<std::int32_t>(number)) : std::nullopt;
}

std::optional<bool> boolean(const Json& object, const char* key)
{
    const auto& value = memberOrNull(object, key);
    return value.is_boolean() ? std::optional(value.get<bool>()) : std::nullopt;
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
    return choiceOf(memberOrNull(object, key), names);
}

std::optional<guitar::DifficultySet> difficultiesFrom(const Json& object)
{
    const auto& value = memberOrNull(object, "difficulties");
    if (!value.is_array())
    {
        return std::nullopt;
    }
    guitar::DifficultySet difficulties;
    for (const auto& name : value)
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
    const auto& value = memberOrNull(object, "region");
    const auto low = integerIn(value, "low", 0, guitar::kFretLimit);
    if (!low)
    {
        return std::nullopt;
    }
    const std::int32_t high = integerIn(value, "high", 0, guitar::kFretLimit).value_or(guitar::FretRegion{}.high);
    return guitar::FretRegion{.low = *low, .high = high}.clamped();
}

ChordNameSettings chordNamesFrom(const Json& object)
{
    ChordNameSettings names;
    names.symbolStyle = choice(object, "symbolStyle", kSymbolStyles).value_or(names.symbolStyle);
    names.spelling = choice(object, "spelling", kSpellingPolicies).value_or(names.spelling);
    names.numeralReference = choice(object, "numeralReference", kNumeralReferences).value_or(names.numeralReference);
    names.secondaryNumerals = boolean(object, "secondaryNumerals").value_or(names.secondaryNumerals);
    return names;
}

std::optional<WindowSize> windowSizeFrom(const Json& object)
{
    const auto& value = memberOrNull(object, "size");
    const auto width = integerIn(value, "width", 1, kMaxWindowDimension);
    const auto height = integerIn(value, "height", 1, kMaxWindowDimension);
    if (!width || !height)
    {
        return std::nullopt;
    }
    return WindowSize{.width = *width, .height = *height};
}

std::optional<std::int32_t> fontPercentFrom(const Json& object)
{
    const auto percent = integerIn(object, "fontPercent", kFontPercents.front(), kFontPercents.back());
    return percent && std::ranges::contains(kFontPercents, *percent) ? percent : std::nullopt;
}

WindowSettings windowFrom(const Json& object)
{
    WindowSettings window;
    window.size = windowSizeFrom(object).value_or(window.size);
    window.fontPercent = fontPercentFrom(object).value_or(window.fontPercent);
    window.theme = choice(object, "theme", kColourThemes).value_or(window.theme);
    window.statusBar = boolean(object, "statusBar").value_or(window.statusBar);
    return window;
}

FretboardSettings fretboardFrom(const Json& object)
{
    FretboardSettings fretboard;
    fretboard.spacing = choice(object, "spacing", kFretSpacings).value_or(fretboard.spacing);
    fretboard.capo = choice(object, "capo", kCapoLooks).value_or(fretboard.capo);
    fretboard.frets = integerIn(object, "frets", kMinNeckFrets, guitar::kFretLimit).value_or(fretboard.frets);
    fretboard.colour = choice(object, "colour", kFretboardColours).value_or(fretboard.colour);
    return fretboard;
}

ChordRowSettings chordRowFrom(const Json& object)
{
    ChordRowSettings chordRow;
    chordRow.grid = choice(object, "grid", kGridSteps).value_or(chordRow.grid);
    return chordRow;
}

HandSettings handFrom(const Json& object)
{
    HandSettings hand;
    hand.highestFret = integerIn(object, "highestFret", 1, guitar::kFretLimit).value_or(hand.highestFret);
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
    const auto& value = memberOrNull(object, "knownShapes");
    if (!value.is_array())
    {
        return known;
    }
    for (const auto& text : value)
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
            {"fontPercent", window.fontPercent},
            {"theme", nameOf(kColourThemes, window.theme)},
            {"statusBar", window.statusBar}};
}

OrderedJson fretboardJson(const FretboardSettings& fretboard)
{
    return {{"spacing", nameOf(kFretSpacings, fretboard.spacing)},
            {"capo", nameOf(kCapoLooks, fretboard.capo)},
            {"frets", fretboard.frets},
            {"colour", nameOf(kFretboardColours, fretboard.colour)}};
}

OrderedJson chordRowJson(const ChordRowSettings& chordRow)
{
    return {{"grid", nameOf(kGridSteps, chordRow.grid)}};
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
                              {"fretboard", fretboardJson(settings.fretboard)},
                              {"chordRow", chordRowJson(settings.chordRow)},
                              {"hand", handJson(settings.hand)},
                              {"window", windowJson(settings.window)},
                              {"knownShapes", known}};

    auto document = OrderedJson::parse(previousText, nullptr, false);
    if (document.is_discarded() || !document.is_object())
    {
        document = OrderedJson{{"version", kUserSettingsVersion}};
    }
    const auto& previousVersion = document["version"];
    const std::int32_t version = previousVersion.is_number_integer()
                                     ? std::max(previousVersion.get<std::int32_t>(), kUserSettingsVersion)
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
    settings.chordNames = chordNamesFrom(memberOrNull(document, "chordNames"));
    settings.leftHanded = boolean(document, "leftHanded").value_or(settings.leftHanded);
    settings.fretboard = fretboardFrom(memberOrNull(document, "fretboard"));
    settings.chordRow = chordRowFrom(memberOrNull(document, "chordRow"));
    settings.hand = handFrom(memberOrNull(document, "hand"));
    settings.window = windowFrom(memberOrNull(document, "window"));
    settings.knownShapes = knownShapesFrom(document);
    return settings;
}

double gridStepBeats(const GridStep step)
{
    switch (step)
    {
    case GridStep::Quarter:
        return kQuarterBeats;
    case GridStep::Eighth:
        return kEighthBeats;
    case GridStep::Sixteenth:
        return kSixteenthBeats;
    }
    return kEighthBeats;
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

guitar::Profile withHand(guitar::Profile profile, const HandSettings& hand)
{
    profile.highestFret = hand.highestFret;
    profile.preferences = hand.preferences;
    return profile.clamped();
}

void setShapeKnown(UserSettings& settings, const guitar::ShapeKey& key, const bool known)
{
    if (known)
    {
        settings.knownShapes.insert(key);
    }
    else
    {
        settings.knownShapes.erase(key);
    }
}

} // namespace guitarcomposer::plugin
