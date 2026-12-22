// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace guitarcomposer::plugin
{

enum class NameSize : std::uint8_t
{
    Large,
    Medium,
    Small
};

inline constexpr std::array kNameSizes{NameSize::Large, NameSize::Medium, NameSize::Small};

struct BlockPaddings
{
    float bar = 0.0f;
    float halfBar = 0.0f;
    float beat = 0.0f;
};

float blockSidePadding(float blockWidth, float beatWidth, const BlockPaddings& paddings);

struct BlockSizes
{
    float blockWidth = 0.0f;
    float sidePadding = 0.0f;
    float rotatedLength = 0.0f;
    /// A rotated name on a block narrower than this takes the small size.
    float narrowWidth = 0.0f;
    /// A block narrower than this has no name.
    float nameMinWidth = 0.0f;
};

struct BlockTextWidths
{
    /// Indexed by plugin::NameSize.
    std::array<float, kNameSizes.size()> name{};
    /// 0 for a block without a numeral.
    float numeral = 0.0f;
};

struct NameFit
{
    NameSize size = NameSize::Large;
    bool rotated = false;
    bool truncated = false;
    bool numeral = false;

    bool operator==(const NameFit&) const = default;
};

std::optional<NameFit> fitName(const BlockSizes& sizes, const BlockTextWidths& widths);

float blockCornerRadius(float blockWidth, float maxRadius);
bool hasRingOutside(float blockWidth, float narrowWidth);

} // namespace guitarcomposer::plugin
