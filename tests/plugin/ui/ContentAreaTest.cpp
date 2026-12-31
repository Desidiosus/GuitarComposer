// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/ContentArea.h"

#include "SessionTestData.h"
#include "plugin/chords/ChordRowLayout.h"
#include "plugin/settings/UserSettings.h"
#include "plugin/settings/WindowSizing.h"
#include "plugin/ui/FontScale.h"
#include "plugin/ui/Metrics.h"

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>

using namespace guitarcomposer::plugin;
using namespace testdata;

namespace
{

constexpr std::size_t kEightBars = 8;
constexpr double kGridStepBeats = 1.0;

float chordRowVisibleWidth(const WindowSize window)
{
    const auto panelArea = viewContentArea({window.width, window.height});
    return static_cast<float>(sectionPanelContentArea(panelArea).getWidth());
}

float beatWidthAt(const std::int32_t fontPercent)
{
    return static_cast<float>(scaledPixels(Metrics::kChordRowBeatWidth, fontScaleAt(fontPercent)));
}

} // namespace

TEST_CASE("Eight bars of 4/4 fit the minimum window width at every font size")
{
    for (const auto fontPercent : kFontPercents)
    {
        CAPTURE(fontPercent);
        const auto visibleWidth = chordRowVisibleWidth(minimumWindowSize(fontPercent));

        const auto layout = layoutChordRow(oneBarChords(kEightBars), kCommonTime, kGridStepBeats,
                                           {.beatWidth = beatWidthAt(fontPercent)}, visibleWidth);

        CHECK(layout.sectionEnd <= visibleWidth);
    }
}
