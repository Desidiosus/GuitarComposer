// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/audio/InternalTransport.h"

#include "engine/text/Number.h"
#include "engine/text/Search.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <format>

namespace guitarcomposer::plugin
{

namespace
{

constexpr double kHundredths = 100.0;

std::string_view withoutTempoUnit(std::string_view text)
{
    if (text.size() >= kTempoUnit.size() &&
        text::equalsIgnoringCase(text.substr(text.size() - kTempoUnit.size()), kTempoUnit))
    {
        text.remove_suffix(kTempoUnit.size());
    }
    return text::trimmed(text);
}

std::string withDecimalPoint(const std::string_view text)
{
    std::string number(text);
    std::ranges::replace(number, ',', '.');
    return number;
}

} // namespace

bool isInternalTempo(const double bpm)
{
    return std::isfinite(bpm) && bpm >= kMinInternalBpm && bpm <= kMaxInternalBpm;
}

std::optional<double> parseTempo(const std::string_view text)
{
    const auto typed = text::parseNumber<double>(withDecimalPoint(withoutTempoUnit(text::trimmed(text))));
    if (!typed)
    {
        return std::nullopt;
    }
    const double bpm = std::round(*typed * kHundredths) / kHundredths;
    if (!isInternalTempo(bpm))
    {
        return std::nullopt;
    }
    return bpm;
}

std::string tempoText(const double bpm)
{
    auto shown = std::format("{:.2f}", bpm);
    shown.erase(shown.find_last_not_of('0') + 1);
    if (shown.ends_with('.'))
    {
        shown.pop_back();
    }
    return shown;
}

std::optional<analysis::TimeSignature> parseTimeSignature(const std::string_view text)
{
    const auto slash = text.find('/');
    if (slash == std::string_view::npos)
    {
        return std::nullopt;
    }
    const auto numerator = text::parseNumber<std::int32_t>(text::trimmed(text.substr(0, slash)));
    const auto denominator = text::parseNumber<std::int32_t>(text::trimmed(text.substr(slash + 1)));
    if (!numerator || !denominator)
    {
        return std::nullopt;
    }
    const analysis::TimeSignature signature{.startBeats = 0.0, .numerator = *numerator, .denominator = *denominator};
    if (!analysis::isValid(signature))
    {
        return std::nullopt;
    }
    return signature;
}

std::string signatureText(const analysis::TimeSignature& signature)
{
    return std::format("{}/{}", signature.numerator, signature.denominator);
}

HostTransport followedTransport(const HostTransport& daw, const bool followHost, const double internalBpm)
{
    if (followHost)
    {
        return daw;
    }
    return {.bpm = internalBpm};
}

} // namespace guitarcomposer::plugin
