// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace guitarcomposer::plugin
{

struct Metrics
{
    static constexpr float kFontSize = 13.0f;
    static constexpr float kSmallFontSize = 11.0f;
    static constexpr float kStatusFontSize = 12.0f;
    static constexpr float kTitleFontSize = 15.0f;
    static constexpr std::int32_t kTopBarHeight = 38;
    static constexpr std::int32_t kStatusBarHeight = 24;
    static constexpr std::int32_t kGutter = 10;
    static constexpr std::int32_t kGap = 6;
    static constexpr std::int32_t kSectionGap = 12;
    static constexpr std::int32_t kTextInset = 12;
    static constexpr float kCornerRadius = 6.0f;
    static constexpr float kControlRadius = 4.0f;
    static constexpr float kOutlineWidth = 1.0f;
    static constexpr std::int32_t kTabPadding = 13;
    static constexpr float kTabUnderlineHeight = 2.0f;
    static constexpr std::int32_t kSmallHeadingHeight = 17;
    static constexpr std::int32_t kControlHeight = 26;
    static constexpr std::int32_t kTwoLineControlHeight = 44;
    static constexpr float kTightLineHeight = 1.1f;
    static constexpr std::int32_t kExamplesGap = 4;
    static constexpr std::int32_t kSmallButtonSize = 24;
    static constexpr float kIconSize = 17.0f;
    static constexpr float kLargeIconSize = 19.8f;
    // Icon sizes are type sizes. An icon's SVG canvas, margin included, is 1.15 times as wide.
    static constexpr float kIconCanvasScale = 1.15f;
    static constexpr std::int32_t kWordButtonPadding = 10;
    static constexpr std::int32_t kWordButtonIconPadding = 7;
    static constexpr std::int32_t kWordButtonIconGap = 3;
    static constexpr float kWordButtonIconSize = 13.0f;
    static constexpr std::int32_t kFieldInset = 6;
    static constexpr std::int32_t kDropdownArrowWidth = 25;
    static constexpr float kProblemOutlineWidth = 2.0f;
    static constexpr std::int32_t kScrollBarThickness = 8;
    static constexpr std::int32_t kScrollThumbThickness = 6;
    static constexpr std::int32_t kAutoScrollMilliseconds = 40;
    static constexpr std::int32_t kWideMenuWidth = 150;
    static constexpr std::int32_t kMenuInset = 5;
    static constexpr std::int32_t kMenuMinWidth = 150;
    static constexpr std::int32_t kMenuRowHeight = 26;
    static constexpr float kMenuRowCornerRadius = 4.0f;
    static constexpr std::int32_t kMenuTickColumnWidth = 24;
    static constexpr std::int32_t kMenuTextInset = 10;
    static constexpr std::int32_t kMenuTextEndGap = 28;
    static constexpr std::int32_t kMenuIconSize = 17;
    static constexpr std::int32_t kMenuSubmenuArrowInset = 6;
    static constexpr std::int32_t kMenuSeparatorGap = 4;
    static constexpr std::int32_t kMenuSeparatorThickness = 1;
    static constexpr std::int32_t kMenuSwatchSize = 13;
    static constexpr float kSwatchCornerRadius = 2.0f;
    static constexpr std::int32_t kFretSliderWidth = 216;
    static constexpr std::int32_t kRangeThumbRadius = 7;
    static constexpr float kRangeTrackHeight = 4.0f;
    static constexpr std::int32_t kFretFieldWidth = 36;
    static constexpr std::int32_t kSegmentPadding = 12;
    static constexpr std::int32_t kSegmentInset = 2;
    static constexpr std::int32_t kChipPadding = 10;
    static constexpr std::int32_t kCheckRowInset = 6;
    static constexpr std::int32_t kCheckBoxSize = 16;
    static constexpr float kCheckBoxRadius = 3.0f;
    static constexpr std::int32_t kCheckLabelGap = 6;
    static constexpr std::int32_t kCheckRowGap = 4;
    static constexpr std::int32_t kSwitchWidth = 34;
    static constexpr std::int32_t kSwitchHeight = 18;
    static constexpr float kSwitchKnobSize = 14.0f;
    static constexpr std::int32_t kFocusRingGap = 2;
    static constexpr std::int32_t kStepperValueWidth = 36;
    static constexpr std::int32_t kLabelColumnWidth = 200;
    static constexpr std::int32_t kRowPadding = 5;
    static constexpr std::int32_t kHeadingHeight = 24;
    static constexpr std::int32_t kDialogWidth = 640;
    static constexpr std::int32_t kDialogHeaderHeight = 40;
    static constexpr std::int32_t kDialogTabBarHeight = 32;
    static constexpr std::int32_t kDialogPadding = 16;
    static constexpr std::int32_t kFieldPopupGap = 4;
    static constexpr std::int32_t kPopupInset = 5;
    static constexpr std::int32_t kFretRowHeight = 26;
    static constexpr std::int32_t kNutColumnWidth = 34;
    static constexpr std::int32_t kNoteCellWidth = 26;
    static constexpr std::int32_t kNoteCellInset = 3;
    static constexpr float kNoteFillGap = 2.0f;
    static constexpr std::int32_t kRootUnderlineWidth = 10;
    static constexpr std::int32_t kRootUnderlineGap = 2;
    static constexpr std::int32_t kFretMinPadding = 4;
    static constexpr float kNoteFontSize = 11.0f;
    static constexpr float kFretWireWidth = 2.0f;
    static constexpr float kNutWidth = 5.0f;
    static constexpr float kCapoBarWidth = 8.0f;
    static constexpr float kCapoBarGap = 2.0f;
    static constexpr std::int32_t kInlayRowHeight = 12;
    static constexpr std::int32_t kFretNumberHeight = 15;
    static constexpr float kInlayDotSize = 6.0f;
    static constexpr float kInlayDotGap = 4.0f;
    static constexpr float kBlockedNoteAlpha = 0.35f;
    static constexpr float kCellFillRadius = 3.0f;
    static constexpr float kDiagramFingerSize = 15.0f;
    static constexpr float kDiagramRootSize = 14.0f;
    static constexpr float kDiagramRootLineWidth = 1.5f;
    static constexpr float kDiagramNutWidth = 4.0f;
    static constexpr float kDisabledAlpha = 0.4f;
    // 8 bars of 4/4 fit in the panel at every font size's minimum window width.
    static constexpr std::int32_t kChordRowBeatWidth = 36;
    static constexpr std::int32_t kChordRowRulerHeight = 22;
    static constexpr std::int32_t kChordBlockHeight = 72;
    static constexpr float kChordLaneRadius = 3.0f;
    static constexpr std::int32_t kChordBlockPadding = 8;
    static constexpr std::int32_t kChordBlockHalfBarPadding = 6;
    static constexpr std::int32_t kChordBlockBeatPadding = 4;
    static constexpr std::int32_t kChordBlockTurnedPadding = 6;
    static constexpr std::int32_t kChordBlockNarrowWidth = 24;
    static constexpr std::int32_t kChordBlockNameMinWidth = 11;
    static constexpr std::int32_t kChordBlockNameHeight = 16;
    static constexpr std::int32_t kChordBlockNumeralGap = 6;
    static constexpr std::int32_t kChordBlockNumeralHeight = 14;
    static constexpr float kChordNameFontSize = 15.0f;
    static constexpr float kNumeralFontSize = 12.0f;
    static constexpr float kRaisedNumeralScale = 0.85f;
    static constexpr float kRaisedNumeralGapScale = 0.175f;
    static constexpr std::int32_t kScaleChipHeight = 44;
    static constexpr std::int32_t kScaleChipGap = 4;
    static constexpr std::int32_t kScaleChipSidePadding = 8;
    static constexpr std::int32_t kScaleChipTopPadding = 3;
    static constexpr std::int32_t kScaleChipNameHeight = 19;
    static constexpr std::int32_t kScaleChipNumeralGap = 3;
    static constexpr std::int32_t kScaleChipNumeralHeight = 14;
    static constexpr std::int32_t kAddButtonOfferReach = 12;
    static constexpr std::int32_t kAddButtonSize = 16;
    static constexpr std::int32_t kEdgeReach = 6;
    static constexpr std::int32_t kMinTypingWidth = 96;
    static constexpr std::int32_t kSectionTabHeight = 28;
    static constexpr std::int32_t kSectionTabGap = 2;
    static constexpr std::int32_t kSectionTabMinWidth = 64;
    static constexpr std::int32_t kSectionTabMaxWidth = 160;
    static constexpr std::int32_t kSectionTabLineHeight = 3;
};

} // namespace guitarcomposer::plugin
