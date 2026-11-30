// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/UserSettings.h"

#include <array>
#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

struct FretboardColours
{
    juce::Colour scaleText;
    juce::Colour rootText;
    juce::Colour chordFill;
    juce::Colour onChordFill;
    juce::Colour playedFill;
    juce::Colour onPlayedFill;
};

struct Palette
{
    juce::Colour background;
    juce::Colour panel;
    juce::Colour raised;
    juce::Colour rowStripe;
    juce::Colour outline;
    juce::Colour popupOutline;
    juce::Colour text;
    juce::Colour dimText;
    juce::Colour accent;
    juce::Colour focus;
    juce::Colour selection;
    juce::Colour onSelection;
    juce::Colour control;
    juce::Colour controlHover;
    juce::Colour dim;
    juce::Colour scaleNote;
    juce::Colour scaleRoot;
    juce::Colour onScaleRoot;
    juce::Colour outsideNote;
    juce::Colour fretWire;
    juce::Colour nut;
    juce::Colour capoBar;
    juce::Colour blockedFret;
    juce::Colour inlay;
    juce::Colour hoverCell;
    juce::Colour onHoverCell;
    juce::Colour known;
    juce::Colour inScaleChord;
    juce::Colour onInScaleChord;
    juce::Colour oneNoteOutsideChord;
    juce::Colour outsideScaleChord;
    juce::Colour onChordCard;
    juce::Colour selectedOutline;
    juce::Colour pastSectionShade;
    juce::Colour error;
    juce::Colour sectionPanel;
    juce::Colour closedTab;
    juce::Colour selectedTab;
    juce::Colour tabLine;
    juce::Colour noRoleLine;
    std::array<FretboardColours, kFretboardColourCount> fretboard;
};

const FretboardColours& fretboardColours(const Palette& palette, FretboardColour colour);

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
    static constexpr std::int32_t kTextInset = 12;
    static constexpr float kCornerRadius = 6.0f;
    static constexpr float kOutlineWidth = 1.0f;
    static constexpr std::int32_t kTabPadding = 13;
    static constexpr float kTabUnderlineHeight = 2.0f;
    static constexpr std::int32_t kSmallHeadingHeight = 17;
    static constexpr std::int32_t kControlHeight = 26;
    static constexpr std::int32_t kTwoLineControlHeight = 44;
    static constexpr std::int32_t kTwoLineInset = 3;
    static constexpr std::int32_t kExamplesGap = 4;
    static constexpr std::int32_t kSmallButtonSize = 24;
    static constexpr std::int32_t kScrollBarThickness = 8;
    static constexpr std::int32_t kAutoScrollMilliseconds = 40;
    static constexpr std::int32_t kWideMenuWidth = 150;
    static constexpr std::int32_t kFretSliderWidth = 216;
    static constexpr std::int32_t kRangeThumbRadius = 7;
    static constexpr float kRangeTrackHeight = 4.0f;
    static constexpr std::int32_t kFretFieldWidth = 36;
    static constexpr std::int32_t kSegmentPadding = 14;
    static constexpr std::int32_t kChipPadding = 10;
    static constexpr std::int32_t kChipGap = 8;
    static constexpr std::int32_t kSwitchWidth = 34;
    static constexpr std::int32_t kSwitchHeight = 18;
    static constexpr std::int32_t kStepperValueWidth = 36;
    static constexpr std::int32_t kLabelColumnWidth = 200;
    static constexpr std::int32_t kRowPadding = 5;
    static constexpr std::int32_t kHeadingHeight = 24;
    static constexpr std::int32_t kDialogWidth = 640;
    static constexpr std::int32_t kDialogHeaderHeight = 40;
    static constexpr std::int32_t kDialogTabBarHeight = 32;
    static constexpr std::int32_t kDialogPadding = 16;
    static constexpr std::int32_t kFretRowHeight = 26;
    static constexpr std::int32_t kNutColumnWidth = 34;
    static constexpr std::int32_t kNoteCellWidth = 26;
    static constexpr std::int32_t kNoteCellInset = 3;
    static constexpr std::int32_t kFretMinPadding = 4;
    static constexpr float kNoteFontSize = 11.0f;
    static constexpr float kFretWireWidth = 2.0f;
    static constexpr float kNutWidth = 5.0f;
    static constexpr std::int32_t kCapoBarWidth = 12;
    static constexpr std::int32_t kInlayRowHeight = 12;
    static constexpr std::int32_t kFretNumberHeight = 15;
    static constexpr float kInlayDotSize = 6.0f;
    static constexpr float kInlayDotGap = 4.0f;
    static constexpr float kBlockedNoteAlpha = 0.35f;
    static constexpr float kCellFillRadius = 3.0f;
    static constexpr float kDisabledAlpha = 0.4f;
    // 8 bars of 4/4 fit in the panel at every font size's minimum window width.
    static constexpr std::int32_t kChordRowBeatWidth = 36;
    static constexpr std::int32_t kChordRowRulerHeight = 22;
    static constexpr std::int32_t kChordBlockHeight = 72;
    static constexpr float kChordNameFontSize = 15.0f;
    static constexpr float kNumeralFontSize = 12.0f;
    static constexpr float kRaisedNumeralScale = 0.85f;
    static constexpr float kRaisedNumeralGapScale = 0.175f;
    static constexpr float kOnFillNumeralAlpha = 0.75f;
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

enum class FontWeight : std::uint8_t
{
    Regular,
    Medium,
    Bold
};

struct Typefaces;

class ThemedLookAndFeel final : public juce::LookAndFeel_V4
{
  public:
    ThemedLookAndFeel();

    void setLook(const WindowSettings& window);
    [[nodiscard]] float fontScale() const { return fontScale_; }
    [[nodiscard]] const Palette& palette() const { return *current_; }

    std::int32_t getSliderThumbRadius(juce::Slider& slider) override;
    void drawLinearSlider(juce::Graphics& g, std::int32_t x, std::int32_t y, std::int32_t width, std::int32_t height,
                          float sliderPos, float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;
    juce::Label* createSliderTextBox(juce::Slider& slider) override;
    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuSectionHeader(juce::Graphics& g, const juce::Rectangle<std::int32_t>& area,
                                    const juce::String& name) override;
    juce::Font getTextButtonFont(juce::TextButton& button, std::int32_t buttonHeight) override;
    std::int32_t getTabButtonBestWidth(juce::TabBarButton& button, std::int32_t tabDepth) override;
    void drawTabButton(juce::TabBarButton& button, juce::Graphics& g, bool isMouseOver, bool isMouseDown) override;
    void drawTabbedButtonBarBackground(juce::TabbedButtonBar&, juce::Graphics&) override {}
    void drawTabAreaBehindFrontButton(juce::TabbedButtonBar&, juce::Graphics&, std::int32_t, std::int32_t) override {}
    void drawCallOutBoxBackground(juce::CallOutBox& box, juce::Graphics& g, const juce::Path& path,
                                  juce::Image& cachedImage) override;

  private:
    void setTheme(ColourTheme theme);
    [[nodiscard]] juce::Font controlFont(FontWeight weight = FontWeight::Regular) const;

    juce::SharedResourcePointer<Typefaces> loadedTypefaces_;

    const Palette* current_ = nullptr;
    float fontScale_ = 1.0f;
};

const Palette& paletteOf(const juce::Component& component);

juce::Font textFont(const juce::Component& component);
juce::Font smallFont(const juce::Component& component);
juce::Font fontOf(float emPixels, FontWeight weight);
juce::Font scaledFont(const juce::Component& component, float emPixels, FontWeight weight = FontWeight::Regular);
juce::Font boldFont(const juce::Component& component);
juce::Font titleFont(const juce::Component& component);
juce::Font chordNameFont(const juce::Component& component, FontWeight weight = FontWeight::Bold);
juce::Font numeralFont(const juce::Component& component);
juce::Font smallBoldFont(const juce::Component& component);
std::int32_t textWidth(const juce::Font& font, const juce::String& text);
juce::Path iconPath(const char* svgData, std::int32_t size);
/// Fits the icon's whole SVG canvas, margin included, to the largest square centred in \p area.
void fillIcon(const juce::Graphics& g, const juce::Path& icon, juce::Rectangle<float> area);
void drawCloseIcon(const juce::Graphics& g, juce::Rectangle<float> area);
juce::Path topRoundedEdge(juce::Rectangle<float> area);
void strokeDashed(const juce::Graphics& g, const juce::Path& path, float lineWidth);
void drawTabLabel(juce::Graphics& g, const juce::TabBarButton& button, juce::Rectangle<float> area, bool isMouseOver);
juce::Component& popupHostOf(const juce::Component& component);
juce::PopupMenu themedMenu(const juce::Component& owner);
bool isDragAndDropActiveIn(juce::Component& component);
void leaveFocusAlone(juce::Component& component);
void centreTextVertically(juce::TextEditor& editor, juce::Justification justification);

juce::DropShadow popupShadow();
void paintPopupBody(juce::Graphics& g, const Palette& palette, const juce::Path& body);
void fillPanel(juce::Graphics& g, const juce::Component& component, juce::Rectangle<float> area);
void drawTitle(juce::Graphics& g, const juce::Component& component, const juce::String& title,
               juce::Rectangle<std::int32_t> area);
void fillControl(juce::Graphics& g, const juce::Component& component, juce::Rectangle<float> area, bool isMouseOver);

std::int32_t widthForFont(const juce::Component& component, std::int32_t width);

} // namespace guitarcomposer::plugin
