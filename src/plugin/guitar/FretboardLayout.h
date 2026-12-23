// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/Shape.h"
#include "plugin/ScrollRange.h"
#include "plugin/settings/UserSettings.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct NeckSetup
{
    std::int32_t capo = 0;
    std::int32_t highestFret = kDefaultNeckFrets;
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
    bool isCapoFret = false;
};

struct FretboardLayout
{
    std::vector<FretColumn> columns;
    float width = 0.0f;
};

std::int32_t fretFromNut(const NeckSetup& neck, std::int32_t fret);

FretboardLayout layoutFretboard(const NeckSetup& neck, float availableWidth, float nutWidth, float minFretWidth);

std::optional<std::int32_t> fretAt(const FretboardLayout& layout, float xPos);

/// The wire lies on the side of \p column away from the nut.
XRange wireRange(XRange column, float wireWidth, bool leftHanded);

/// A note's fill touches its own wire and keeps \p gap from the wire before it.
XRange fillRange(XRange column, float wireWidth, float gap, bool leftHanded);

XRange capoBarRange(XRange column, float wireWidth, float barWidth, float gap, bool leftHanded);

/// In the capo's fret the fill keeps \p gap from the bar and from the wire before it.
XRange fillRangeBesideCapo(XRange column, XRange capoBar, float gap, bool leftHanded);

std::optional<XRange> shapeRange(const FretboardLayout& layout, const guitar::Shape& shape, std::int32_t capo);

} // namespace guitarcomposer::plugin
