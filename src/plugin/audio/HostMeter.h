// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/analysis/Meter.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

struct HostSignature
{
    std::int32_t numerator = 0;
    std::int32_t denominator = 0;

    bool operator==(const HostSignature&) const = default;
};

analysis::TimeSignature signatureOf(HostSignature signature);
analysis::Meter meterOf(HostSignature signature);

} // namespace guitarcomposer::plugin
