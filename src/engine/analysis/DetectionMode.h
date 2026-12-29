// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace guitarcomposer::analysis
{

enum class DetectionMode : std::uint8_t
{
    /// Only notes played together make a chord.
    Simple,
    /// Arpeggios and repeated riffs also make chords.
    Complex
};

} // namespace guitarcomposer::analysis
