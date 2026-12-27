// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/RawSignature.h"

namespace guitarcomposer::plugin
{

RawSignature rawOf(const theory::TimeSignature& signature)
{
    return {.numerator = signature.numerator, .denominator = signature.denominator};
}

theory::TimeSignature signatureOf(const RawSignature signature)
{
    const theory::TimeSignature candidate{
        .startBeats = 0.0, .numerator = signature.numerator, .denominator = signature.denominator};
    return theory::isValid(candidate) ? candidate : theory::TimeSignature{};
}

} // namespace guitarcomposer::plugin
