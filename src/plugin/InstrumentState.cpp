// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/InstrumentState.h"

#include "plugin/StateValues.h"

#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr Names<guitar::ShapeStyle, 3> kShapeStyles{{{guitar::ShapeStyle::Either, "either"},
                                                     {guitar::ShapeStyle::Open, "open"},
                                                     {guitar::ShapeStyle::Barre, "barre"}}};
constexpr Names<guitar::Difficulty, 4> kDifficultyNames{{{guitar::Difficulty::Easy, "easy"},
                                                         {guitar::Difficulty::Medium, "medium"},
                                                         {guitar::Difficulty::Hard, "hard"},
                                                         {guitar::Difficulty::VeryHard, "very-hard"}}};

const guitar::Profile kDefaultProfile{};

std::optional<guitar::Tuning> storedTuning(const juce::ValueTree& instrument,
                                           const guitar::TuningCatalogue* tunings)
{
    const auto id = instrument.getProperty(ids::kTuningId).toString().toStdString();
    if (id == guitar::kCustomTuningId)
    {
        auto custom =
            guitar::parseTuning(instrument.getProperty(ids::kCustomTuning).toString().toStdString());
        return custom ? std::optional(*std::move(custom)) : std::nullopt;
    }
    if (tunings != nullptr)
    {
        if (const auto* tuning = tunings->find(id))
        {
            return *tuning;
        }
    }
    if (auto standard = guitar::standardTuning(); id == standard.id)
    {
        return standard;
    }
    return std::nullopt;
}

bool isKnownTuning(const juce::ValueTree& instrument, const guitar::TuningCatalogue* tunings)
{
    if (const auto id = instrument.getProperty(ids::kTuningId).toString();
        tunings == nullptr && id != guitar::kCustomTuningId)
    {
        return id.isNotEmpty();
    }
    return storedTuning(instrument, tunings).has_value();
}

std::optional<guitar::DifficultySet> difficultiesFrom(const juce::var& value)
{
    guitar::DifficultySet difficulties;
    for (const auto& name : spaceSeparated(value.toString()))
    {
        const auto level = findChoice(name, kDifficultyNames);
        if (!level)
        {
            return std::nullopt;
        }
        difficulties = difficulties.with(*level);
    }
    return difficulties.empty() ? std::nullopt : std::optional(difficulties);
}

juce::String difficultiesText(const guitar::DifficultySet difficulties)
{
    juce::StringArray names;
    for (const auto& [level, name] : kDifficultyNames)
    {
        if (difficulties.contains(level))
        {
            names.add(name);
        }
    }
    return names.joinIntoString(" ");
}

} // namespace

juce::ValueTree makeDefaultInstrument()
{
    juce::ValueTree instrument(ids::kInstrument);
    storeProfile(instrument, kDefaultProfile);
    instrument.setProperty(ids::kLeftHanded, false, nullptr);
    return instrument;
}

void validateInstrument(juce::ValueTree& instrument, const guitar::TuningCatalogue* tunings)
{
    const auto defaults = makeDefaultInstrument();
    addMissingProperties(instrument, defaults);

    const auto keepIf = [&](const juce::Identifier& id, const bool valid)
    {
        if (!valid)
        {
            instrument.setProperty(id, defaults.getProperty(id), nullptr);
        }
    };
    const bool knownTuning = isKnownTuning(instrument, tunings);
    keepIf(ids::kTuningId, knownTuning);
    keepIf(ids::kCustomTuning, knownTuning);
    keepIf(ids::kHighestFret, isIntegerIn(instrument.getProperty(ids::kHighestFret), 1, guitar::kFretLimit));
    const int highestFret = instrument.getProperty(ids::kHighestFret);
    keepIf(ids::kCapo, isIntegerIn(instrument.getProperty(ids::kCapo), 0, highestFret - 1));
    keepIf(ids::kMaxSpan,
           isIntegerIn(instrument.getProperty(ids::kMaxSpan), guitar::kMinSpan, guitar::kMaxSpan));
    keepIf(ids::kMaxFingers, isIntegerIn(instrument.getProperty(ids::kMaxFingers), 1, guitar::kHandFingers));
    for (const auto& id : {ids::kLeftHanded, ids::kRegionEnabled, ids::kPartialShapes})
    {
        keepIf(id, isBoolean(instrument.getProperty(id)));
    }
    keepIf(ids::kShapeStyle, isChoice(instrument.getProperty(ids::kShapeStyle), kShapeStyles));
    keepIf(ids::kDifficulties, difficultiesFrom(instrument.getProperty(ids::kDifficulties)).has_value());
    keepIf(ids::kRegionLow, isIntegerIn(instrument.getProperty(ids::kRegionLow), 0, guitar::kFretLimit));
    const int regionLow = instrument.getProperty(ids::kRegionLow);
    keepIf(ids::kRegionHigh,
           isIntegerIn(instrument.getProperty(ids::kRegionHigh), regionLow, guitar::kFretLimit));
    if (static_cast<int>(instrument.getProperty(ids::kRegionHigh)) < regionLow)
    {
        instrument.setProperty(ids::kRegionHigh, regionLow, nullptr);
    }
}

void validateKnownShapes(juce::ValueTree& knownShapes)
{
    for (int index = knownShapes.getNumChildren() - 1; index >= 0; --index)
    {
        if (!guitar::ShapeKey::parse(
                knownShapes.getChild(index).getProperty(ids::kShapeKey).toString().toStdString()))
        {
            knownShapes.removeChild(index, nullptr);
        }
    }
}

guitar::Profile profileFrom(const juce::ValueTree& instrument, const guitar::TuningCatalogue* tunings)
{
    guitar::Profile profile;
    profile.tuning = storedTuning(instrument, tunings).value_or(guitar::standardTuning());
    profile.capo = instrument.getProperty(ids::kCapo, kDefaultProfile.capo);
    profile.highestFret = instrument.getProperty(ids::kHighestFret, kDefaultProfile.highestFret);
    profile.maxSpan = instrument.getProperty(ids::kMaxSpan, kDefaultProfile.maxSpan);
    profile.maxFingers = instrument.getProperty(ids::kMaxFingers, kDefaultProfile.maxFingers);

    auto& [style, region, difficulties, partialShapes] = profile.preferences;
    style = readChoice(instrument, ids::kShapeStyle, kShapeStyles, style);
    difficulties = difficultiesFrom(instrument.getProperty(ids::kDifficulties)).value_or(difficulties);
    partialShapes = instrument.getProperty(ids::kPartialShapes, partialShapes);
    if (static_cast<bool>(instrument.getProperty(ids::kRegionEnabled, false)))
    {
        constexpr guitar::FretRegion kDefaultRegion;
        region = guitar::FretRegion{.low = instrument.getProperty(ids::kRegionLow, kDefaultRegion.low),
                                    .high = instrument.getProperty(ids::kRegionHigh, kDefaultRegion.high)};
    }
    return profile.clamped();
}

void storeProfile(juce::ValueTree& instrument, const guitar::Profile& profile)
{
    const bool custom = profile.tuning.category == guitar::TuningCategory::Custom;
    instrument.setProperty(ids::kTuningId, juce::String(custom ? guitar::kCustomTuningId : profile.tuning.id),
                           nullptr);
    instrument.setProperty(ids::kCustomTuning,
                           custom ? juce::String(guitar::formatTuning(profile.tuning)) : "", nullptr);
    instrument.setProperty(ids::kCapo, profile.capo, nullptr);
    instrument.setProperty(ids::kHighestFret, profile.highestFret, nullptr);
    instrument.setProperty(ids::kMaxSpan, profile.maxSpan, nullptr);
    instrument.setProperty(ids::kMaxFingers, profile.maxFingers, nullptr);

    const auto& [style, region, difficulties, partialShapes] = profile.preferences;
    writeChoice(instrument, ids::kShapeStyle, kShapeStyles, style);
    instrument.setProperty(ids::kDifficulties, difficultiesText(difficulties), nullptr);
    instrument.setProperty(ids::kPartialShapes, partialShapes, nullptr);
    const auto [low, high] = region.value_or(guitar::FretRegion{});
    instrument.setProperty(ids::kRegionEnabled, region.has_value(), nullptr);
    instrument.setProperty(ids::kRegionLow, low, nullptr);
    instrument.setProperty(ids::kRegionHigh, high, nullptr);
}

guitar::KnownShapes knownShapesFrom(const juce::ValueTree& knownShapes)
{
    guitar::KnownShapes known;
    for (const auto& child : knownShapes)
    {
        if (auto key = guitar::ShapeKey::parse(child.getProperty(ids::kShapeKey).toString().toStdString()))
        {
            known.insert(*std::move(key));
        }
    }
    return known;
}

void setShapeKnown(juce::ValueTree& knownShapes, const guitar::ShapeKey& key, const bool known)
{
    const juce::String text(key.toString());
    for (int index = knownShapes.getNumChildren() - 1; index >= 0; --index)
    {
        if (knownShapes.getChild(index).getProperty(ids::kShapeKey).toString() == text)
        {
            knownShapes.removeChild(index, nullptr);
        }
    }
    if (known)
    {
        knownShapes.appendChild(juce::ValueTree(ids::kKnownShape, {{.name = ids::kShapeKey, .value = text}}),
                                nullptr);
    }
}

} // namespace guitarcomposer::plugin
