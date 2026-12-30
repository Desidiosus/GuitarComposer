// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "GuitarTestData.h"
#include "plugin/state/SavedProject.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>

namespace testdata
{

inline juce::XmlElement emptyProjectXml(const std::int32_t version)
{
    juce::XmlElement saved("GuitarComposerState");
    saved.setAttribute("formatVersion", version);
    return saved;
}

inline guitarcomposer::plugin::SavedProject restoredFrom(const juce::XmlElement& saved)
{
    const auto restored = guitarcomposer::plugin::restoreProject(saved, shippedTunings(), shippedCatalogue());
    REQUIRE(restored.has_value());
    return *restored;
}

} // namespace testdata
