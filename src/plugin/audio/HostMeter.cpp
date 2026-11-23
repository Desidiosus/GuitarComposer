// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/HostMeter.h"

namespace guitarcomposer::plugin
{

analysis::Meter meterOf(const HostSignature signature)
{
    const analysis::Meter meter{
        .changes = {{.startBeats = 0.0, .numerator = signature.numerator, .denominator = signature.denominator}}};
    return analysis::isValid(meter) ? meter : analysis::Meter{};
}

} // namespace guitarcomposer::plugin
