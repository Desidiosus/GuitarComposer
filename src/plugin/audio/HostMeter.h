// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/time/Meter.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

struct RawSignature
{
    std::int32_t numerator = 0;
    std::int32_t denominator = 0;

    bool operator==(const RawSignature&) const = default;
};

RawSignature rawOf(const theory::TimeSignature& signature);
theory::TimeSignature signatureOf(RawSignature signature);
theory::Meter meterOf(RawSignature signature);

} // namespace guitarcomposer::plugin
