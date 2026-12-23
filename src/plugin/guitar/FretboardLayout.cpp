// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/guitar/FretboardLayout.h"

#include "engine/theory/Constants.h"
#include "plugin/state/InstrumentState.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <ranges>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::array kSingleInlayFrets{3, 5, 7, 9, 15, 17, 19, 21};
constexpr std::array kDoubleInlayFrets{12, 24};

float taperOf(const FretSpacing spacing)
{
    switch (spacing)
    {
    case FretSpacing::Realistic:
        return 1.0f;
    case FretSpacing::Gentle:
        return 0.5f;
    case FretSpacing::Even:
        return 0.0f;
    }
    return 0.0f;
}

// The 12th fret of a real guitar is half as wide as the first.
float fretWeight(const std::int32_t fret, const float taper)
{
    return std::pow(2.0f, -taper * static_cast<float>(fret) / static_cast<float>(theory::kSemitonesPerOctave));
}

std::int32_t inlayDotsAt(const std::int32_t fret)
{
    if (std::ranges::contains(kDoubleInlayFrets, fret))
    {
        return 2;
    }
    return std::ranges::contains(kSingleInlayFrets, fret) ? 1 : 0;
}

bool capoIsNut(const NeckSetup& neck)
{
    return neck.capoLook == CapoLook::Nut;
}

bool isPlayable(const NeckSetup& neck, const std::int32_t fret)
{
    return capoIsNut(neck) || fret >= neck.capo;
}

bool isCapoFret(const NeckSetup& neck, const std::int32_t fret)
{
    return neck.capo > 0 && fret == neck.capo;
}

std::string fretLabel(const NeckSetup& neck, const std::int32_t fret)
{
    return isCapoFret(neck, fret) ? capoName(neck.capo) : std::to_string(fretFromNut(neck, fret));
}

FretColumn nutColumn(const NeckSetup& neck, const float nutWidth)
{
    const std::int32_t fret = capoIsNut(neck) ? neck.capo : 0;
    const bool capoAtNut = isCapoFret(neck, fret);
    return {.fret = fret,
            .width = nutWidth,
            .label = capoAtNut ? capoName(neck.capo) : "",
            .playable = isPlayable(neck, fret),
            .isNut = true,
            .isCapoFret = capoAtNut};
}

void mirror(FretboardLayout& layout)
{
    for (auto& column : layout.columns)
    {
        column.left = layout.width - column.left - column.width;
    }
    std::ranges::reverse(layout.columns);
}

} // namespace

std::int32_t fretFromNut(const NeckSetup& neck, const std::int32_t fret)
{
    return capoIsNut(neck) ? fret - neck.capo : fret;
}

FretboardLayout layoutFretboard(const NeckSetup& neck, const float availableWidth, const float nutWidth,
                                const float minFretWidth)
{
    const float taper = taperOf(neck.spacing);
    const std::int32_t firstFret = capoIsNut(neck) ? neck.capo + 1 : 1;
    const auto frets = std::views::iota(firstFret, neck.highestFret + 1);
    const auto weights =
        frets | std::views::transform([taper](const std::int32_t fret) { return fretWeight(fret, taper); });
    const float totalWeight = std::accumulate(weights.begin(), weights.end(), 0.0f);
    const float narrowestWeight = fretWeight(neck.highestFret, taper);
    const float fretSpace = std::max(availableWidth - nutWidth, 0.0f);
    const float scale = totalWeight > 0.0f ? std::max(fretSpace / totalWeight, minFretWidth / narrowestWeight) : 0.0f;

    FretboardLayout layout;
    layout.columns.push_back(nutColumn(neck, nutWidth));
    float left = nutWidth;
    for (const std::int32_t fret : frets)
    {
        const float width = fretWeight(fret, taper) * scale;
        layout.columns.push_back({.fret = fret,
                                  .left = left,
                                  .width = width,
                                  .label = fretLabel(neck, fret),
                                  .inlayDots = inlayDotsAt(fret),
                                  .playable = isPlayable(neck, fret),
                                  .isCapoFret = isCapoFret(neck, fret)});
        left += width;
    }
    layout.width = left;

    if (neck.leftHanded)
    {
        mirror(layout);
    }
    return layout;
}

std::optional<std::int32_t> fretAt(const FretboardLayout& layout, const float xPos)
{
    const auto hit = std::ranges::find_if(layout.columns, [xPos](const FretColumn& column)
                                          { return xPos >= column.left && xPos < column.left + column.width; });
    if (hit == layout.columns.end() || !hit->playable)
    {
        return std::nullopt;
    }
    return hit->fret;
}

XRange wireRange(const XRange column, const float wireWidth, const bool leftHanded)
{
    if (leftHanded)
    {
        return {.left = column.left, .right = column.left + wireWidth};
    }
    return {.left = column.right - wireWidth, .right = column.right};
}

XRange fillRange(const XRange column, const float wireWidth, const float gap, const bool leftHanded)
{
    if (leftHanded)
    {
        return {.left = column.left + wireWidth, .right = column.right - gap};
    }
    return {.left = column.left + gap, .right = column.right - wireWidth};
}

XRange capoBarRange(const XRange column, const float wireWidth, const float barWidth, const float gap,
                    const bool leftHanded)
{
    const auto wire = wireRange(column, wireWidth, leftHanded);
    if (leftHanded)
    {
        return {.left = wire.right + gap, .right = wire.right + gap + barWidth};
    }
    return {.left = wire.left - gap - barWidth, .right = wire.left - gap};
}

XRange fillRangeBesideCapo(const XRange column, const XRange capoBar, const float gap, const bool leftHanded)
{
    if (leftHanded)
    {
        return {.left = capoBar.right + gap, .right = column.right - gap};
    }
    return {.left = column.left + gap, .right = capoBar.left - gap};
}

std::optional<XRange> shapeRange(const FretboardLayout& layout, const guitar::Shape& shape, const std::int32_t capo)
{
    std::optional<XRange> range;
    for (std::int32_t string = 0; string < shape.stringCount(); ++string)
    {
        const auto column = std::ranges::find(layout.columns, shape.fretOn(string) + capo, &FretColumn::fret);
        if (!shape.sounds(string) || column == layout.columns.end())
        {
            continue;
        }
        const XRange columnRange{.left = column->left, .right = column->left + column->width};
        range = range ? XRange{.left = std::min(range->left, columnRange.left),
                               .right = std::max(range->right, columnRange.right)}
                      : columnRange;
    }
    return range;
}

} // namespace guitarcomposer::plugin
