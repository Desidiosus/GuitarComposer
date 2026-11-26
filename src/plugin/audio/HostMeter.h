// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

struct RawSignature
{
    std::int32_t numerator = 0;
    std::int32_t denominator = 0;

    bool operator==(const RawSignature&) const = default;
};

RawSignature rawOf(const analysis::TimeSignature& signature);
analysis::TimeSignature signatureOf(RawSignature signature);
analysis::Meter meterOf(RawSignature signature);

} // namespace guitarcomposer::plugin
