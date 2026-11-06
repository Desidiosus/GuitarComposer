// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/UserSettings.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct NeckSetup
{
    std::int32_t capo = 0;
    std::int32_t highestFret = guitar::kDefaultHighestFret;
    FretSpacing spacing = FretSpacing::Gentle;
    CapoLook capoLook = CapoLook::Nut;
    bool leftHanded = false;

    bool operator==(const NeckSetup&) const = default;
};

struct FretColumn
{
    std::int32_t fret = 0;
    float left = 0.0f;
    float width = 0.0f;
    std::string label;
    std::int32_t inlayDots = 0;
    bool playable = true;
    bool isNut = false;
};

struct FretboardLayout
{
    std::vector<FretColumn> columns;
    float width = 0.0f;
    std::optional<float> capoBarX;
};

std::int32_t boardFret(const NeckSetup& neck, std::int32_t fret);

FretboardLayout layoutFretboard(const NeckSetup& neck, float availableWidth, float nutWidth, float minFretWidth);

std::optional<std::int32_t> fretAt(const FretboardLayout& layout, float xPos);

} // namespace guitarcomposer::plugin
