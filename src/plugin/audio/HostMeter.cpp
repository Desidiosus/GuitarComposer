// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/HostMeter.h"

namespace guitarcomposer::plugin
{

RawSignature rawOf(const analysis::TimeSignature& signature)
{
    return {.numerator = signature.numerator, .denominator = signature.denominator};
}

analysis::TimeSignature signatureOf(const RawSignature signature)
{
    const analysis::TimeSignature candidate{
        .startBeats = 0.0, .numerator = signature.numerator, .denominator = signature.denominator};
    return analysis::isValid(candidate) ? candidate : analysis::TimeSignature{};
}

analysis::Meter meterOf(const RawSignature signature)
{
    return {.changes = {signatureOf(signature)}};
}

} // namespace guitarcomposer::plugin
