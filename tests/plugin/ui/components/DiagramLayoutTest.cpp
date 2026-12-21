// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/DiagramLayout.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace guitarcomposer;
using namespace guitarcomposer::plugin;

namespace
{
constexpr std::int32_t kSixStrings = 6;
constexpr std::int32_t kSevenRows = 7;
constexpr float kDiagramLeft = 20.0f;
constexpr float kCardDiagramWidth = 150.0f;
constexpr float kShortHeight = 125.0f;
constexpr float kUnlimitedHeight = 10000.0f;
constexpr float kLargeFont = 1.5f;
constexpr float kOnePixel = 1.0f;
constexpr float kTolerance = 1e-5f;
} // namespace

TEST_CASE("diagrams of shapes near the nut start at the first fret", "[diagram]")
{
    const auto [baseFret, rows] = diagramLayout(guitar::Shape{{guitar::kMutedString, 3, 2, 0, 1, 0}});
    CHECK(baseFret == 1);
    CHECK(rows == 5);
    CHECK(diagramLayout(guitar::Shape{{guitar::kMutedString, guitar::kMutedString, 1, 3, 5, 5}}).baseFret == 1);
    CHECK(diagramLayout(guitar::Shape{{0, 0, 0, 0}}).baseFret == 1);
}

TEST_CASE("shapes up the neck start at their lowest fret", "[diagram]")
{
    const auto [baseFret, rows] = diagramLayout(guitar::Shape{{8, 10, 10, 9, 8, 8}});
    CHECK(baseFret == 8);
    CHECK(rows == 5);
    CHECK(diagramLayout(guitar::Shape{{guitar::kMutedString, 4, 6, 6, 6, guitar::kMutedString}}).baseFret == 4);
}

TEST_CASE("wide shapes get more rows", "[diagram]")
{
    const auto [baseFret, rows] = diagramLayout(guitar::Shape{{0, 7, 6, 4, 9, 0}});
    CHECK(baseFret == 4);
    CHECK(rows == 6);
}

TEST_CASE("a movable layout starts at the lowest fret", "[diagram]")
{
    const guitar::Shape shape{{guitar::kMutedString, 2, 4, 4, 4, 2}};
    CHECK(diagramLayout(shape, false).baseFret == 2);
    CHECK(diagramLayout(shape).baseFret == 1);
}

TEST_CASE("notes at the barre fret lie under the barre", "[diagram]")
{
    const guitar::Shape shape{{5, 7, 7, 6, 5, 5}};
    const guitar::Fingering fingering{.fingers = {1, 3, 4, 2, 1, 1}, .barres = {{.firstString = 0, .lastString = 5}}};
    CHECK(liesUnderBarre(shape, fingering, 0));
    CHECK(liesUnderBarre(shape, fingering, 4));
    CHECK_FALSE(liesUnderBarre(shape, fingering, 1));
    CHECK_FALSE(liesUnderBarre(shape, fingering, 3));
}

TEST_CASE("notes beside a partial barre are not under it", "[diagram]")
{
    const guitar::Shape shape{{5, 7, 7, 6, 5, 5}};
    const guitar::Fingering fingering{.fingers = {1, 3, 4, 2, 1, 1}, .barres = {{.firstString = 4, .lastString = 5}}};
    CHECK_FALSE(liesUnderBarre(shape, fingering, 0));
    CHECK(liesUnderBarre(shape, fingering, 4));
}

TEST_CASE("a short diagram keeps its fret to string ratio", "[diagram]")
{
    const auto [stringGap, fretHeight] =
        fitDiagram(kCardDiagramWidth, kShortHeight, kSixStrings, kMinimumDiagramRows, 1.0f);
    CHECK_THAT(fretHeight / stringGap, Catch::Matchers::WithinRel(Metrics::kDiagramFretToStringRatio, kTolerance));
}

TEST_CASE("a diagram at its own height uses the full width", "[diagram]")
{
    for (const float fontScale : {1.0f, kLargeFont})
    {
        for (const std::int32_t rows : {kMinimumDiagramRows, kSevenRows})
        {
            const float height = diagramHeight(kCardDiagramWidth, kSixStrings, rows, fontScale);
            const auto fitted = fitDiagram(kCardDiagramWidth, height, kSixStrings, rows, fontScale);
            const auto unlimited = fitDiagram(kCardDiagramWidth, kUnlimitedHeight, kSixStrings, rows, fontScale);
            CHECK_THAT(fitted.stringGap, Catch::Matchers::WithinRel(unlimited.stringGap, kTolerance));
            CHECK_THAT(fitted.fretHeight / fitted.stringGap,
                       Catch::Matchers::WithinRel(Metrics::kDiagramFretToStringRatio, kTolerance));
        }
    }
}

TEST_CASE("a diagram shorter than its own height gets narrower", "[diagram]")
{
    for (const float fontScale : {1.0f, kLargeFont})
    {
        for (const std::int32_t rows : {kMinimumDiagramRows, kSevenRows})
        {
            const float height = diagramHeight(kCardDiagramWidth, kSixStrings, rows, fontScale);
            const auto shorter = fitDiagram(kCardDiagramWidth, height - kOnePixel, kSixStrings, rows, fontScale);
            const auto unlimited = fitDiagram(kCardDiagramWidth, kUnlimitedHeight, kSixStrings, rows, fontScale);
            CHECK(shorter.stringGap < unlimited.stringGap);
        }
    }
}

TEST_CASE("the fret numbers move the grid's centre to the right", "[diagram]")
{
    const auto frame =
        frameDiagram(kDiagramLeft, 0.0f, kCardDiagramWidth, kShortHeight, kSixStrings, kMinimumDiagramRows, kLargeFont);
    const float diagramCentre = kDiagramLeft + kCardDiagramWidth / 2.0f;
    const float extraLeftMargin = Metrics::kDiagramFretNumberWidth * kLargeFont / 2.0f;
    CHECK_THAT(frame.gridCentreX(), Catch::Matchers::WithinRel(diagramCentre + extraLeftMargin / 2.0f, kTolerance));
}
