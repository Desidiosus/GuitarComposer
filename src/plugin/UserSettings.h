// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/Profile.h"
#include "engine/guitar/ShapeLibrary.h"
#include "engine/theory/DisplayOptions.h"
#include "plugin/StateValues.h"

#include <optional>
#include <string>
#include <string_view>

namespace guitarcomposer::plugin
{

struct HandSettings
{
    int highestFret = guitar::Profile{}.highestFret;
    int maxSpan = guitar::Profile{}.maxSpan;
    int maxFingers = guitar::Profile{}.maxFingers;
    guitar::ShapePreferences preferences;

    bool operator==(const HandSettings&) const = default;
};

struct UserSettings
{
    theory::DisplayOptions display;
    bool leftHanded = false;
    HandSettings hand;
    guitar::KnownShapes knownShapes;

    bool operator==(const UserSettings&) const = default;
};

inline constexpr int kUserSettingsVersion = 1;

inline constexpr Names<theory::SymbolStyle, 4> kSymbolStyles{{{theory::SymbolStyle::Pop, "pop"},
                                                              {theory::SymbolStyle::Jazz, "jazz"},
                                                              {theory::SymbolStyle::Long, "long"},
                                                              {theory::SymbolStyle::Harte, "harte"}}};
inline constexpr Names<theory::Accidentals, 2> kAccidentalStyles{
    {{theory::Accidentals::Ascii, "ascii"}, {theory::Accidentals::Unicode, "unicode"}}};
inline constexpr Names<theory::SpellingPolicy, 3> kSpellingPolicies{
    {{theory::SpellingPolicy::ScaleAware, "scale"},
     {theory::SpellingPolicy::Sharps, "sharps"},
     {theory::SpellingPolicy::Flats, "flats"}}};
inline constexpr Names<theory::OctaveConvention, 2> kOctaveConventions{
    {{theory::OctaveConvention::MiddleC4, "c4"}, {theory::OctaveConvention::MiddleC3, "c3"}}};
inline constexpr Names<theory::NumeralReference, 2> kNumeralReferences{
    {{theory::NumeralReference::MajorOfTonic, "major"}, {theory::NumeralReference::CurrentScale, "scale"}}};
inline constexpr Names<theory::InversionStyle, 2> kInversionStyles{
    {{theory::InversionStyle::FiguredBass, "figured"}, {theory::InversionStyle::SlashDegree, "slash"}}};
inline constexpr Names<guitar::ShapeStyle, 3> kShapeStyles{{{guitar::ShapeStyle::Either, "either"},
                                                            {guitar::ShapeStyle::Open, "open"},
                                                            {guitar::ShapeStyle::Barre, "barre"}}};
inline constexpr Names<guitar::Difficulty, 4> kDifficultyNames{{{guitar::Difficulty::Easy, "easy"},
                                                                {guitar::Difficulty::Medium, "medium"},
                                                                {guitar::Difficulty::Hard, "hard"},
                                                                {guitar::Difficulty::VeryHard, "very-hard"}}};

std::string toJson(const UserSettings& settings, std::string_view previousText = {});

std::optional<UserSettings> userSettingsFromJson(std::string_view text);

HandSettings handOf(const guitar::Profile& profile);
guitar::Profile withHand(guitar::Profile profile, const HandSettings& hand);

} // namespace guitarcomposer::plugin
