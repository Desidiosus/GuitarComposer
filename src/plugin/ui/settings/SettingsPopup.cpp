// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/settings/SettingsPopup.h"

#include "plugin/ui/Theme.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kCrossInset = 7.0f;
constexpr float kCrossThickness = 1.6f;
constexpr std::int32_t kInactiveTabDrop = 3;

class RaisedTabButton final : public juce::TabBarButton
{
  public:
    using TabBarButton::TabBarButton;

    std::int32_t getBestTabLength(const std::int32_t depth) override
    {
        return TabBarButton::getBestTabLength(depth) + 2 * Metrics::kChipPadding;
    }

    void paintButton(juce::Graphics& g, const bool isMouseOver, bool) override
    {
        const auto& palette = paletteOf(*this);
        const bool front = isFrontTab();
        paintFace(g, palette, front);
        g.setColour(front || isMouseOver ? palette.text : palette.dimText);
        g.setFont(textFont(*this));
        g.drawText(getButtonText(), getLocalBounds().withTrimmedTop(kInactiveTabDrop), juce::Justification::centred);
    }

  private:
    void paintFace(juce::Graphics& g, const Palette& palette, const bool front) const
    {
        auto area = getLocalBounds().toFloat().reduced(1.0f, 0.0f);
        if (!front)
        {
            area.removeFromTop(kInactiveTabDrop);
        }
        constexpr float kRadius = Metrics::kCornerRadius;

        juce::Path edge;
        edge.startNewSubPath(area.getBottomLeft());
        edge.lineTo(area.getX(), area.getY() + kRadius);
        edge.quadraticTo(area.getTopLeft(), {area.getX() + kRadius, area.getY()});
        edge.lineTo(area.getRight() - kRadius, area.getY());
        edge.quadraticTo(area.getTopRight(), {area.getRight(), area.getY() + kRadius});
        edge.lineTo(area.getBottomRight());
        auto face = edge;
        face.closeSubPath();

        g.setColour(front ? palette.raised : palette.background);
        g.fillPath(face);
        g.setColour(palette.outline);
        g.strokePath(edge, juce::PathStrokeType(1.0f));
        if (front)
        {
            g.setColour(palette.accent);
            g.fillRect(area.withHeight(Metrics::kTabUnderlineHeight).reduced(kRadius / 2, 0.0f));
        }
    }
};

} // namespace

void SettingsPopup::CloseButton::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds().toFloat();
    g.setColour(isMouseOver ? palette.controlHover : palette.control);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius - 2);
    const auto cross = area.reduced(kCrossInset);
    g.setColour(palette.text);
    g.drawLine({cross.getTopLeft(), cross.getBottomRight()}, kCrossThickness);
    g.drawLine({cross.getTopRight(), cross.getBottomLeft()}, kCrossThickness);
}

juce::TabBarButton* SettingsPopup::PageTabs::createTabButton(const juce::String& name, std::int32_t)
{
    return new RaisedTabButton(name, getTabbedButtonBar());
}

void SettingsPopup::PageTabs::currentTabChanged(std::int32_t, const juce::String&)
{
    if (auto* parent = getParentComponent())
    {
        parent->repaint();
    }
}

void SettingsPopup::Dialog::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds().toFloat();
    g.setColour(palette.panel);
    g.fillRoundedRectangle(area, Metrics::kCornerRadius + 2);
    g.setColour(palette.outline);
    g.drawRoundedRectangle(area.reduced(0.5f), Metrics::kCornerRadius + 2, 1.0f);

    const auto box =
        getLocalArea(&tabs_, tabs_.getLocalBounds().withTrimmedTop(tabs_.getTabBarDepth())).toFloat().reduced(0.5f);
    juce::Path page;
    page.addRoundedRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(), Metrics::kCornerRadius,
                             Metrics::kCornerRadius, false, false, true, true);
    g.setColour(palette.raised);
    g.fillPath(page);
    g.setColour(palette.outline);
    g.strokePath(page, juce::PathStrokeType(1.0f));
    if (const auto* front = tabs_.getTabbedButtonBar().getTabButton(tabs_.getCurrentTabIndex()))
    {
        const auto tab = getLocalArea(front, front->getLocalBounds()).toFloat().reduced(1.5f, 0.0f);
        g.setColour(palette.raised);
        g.fillRect(tab.getX(), box.getY() - 0.5f, tab.getWidth(), 1.5f);
    }
}

SettingsPopup::SettingsPopup(SharedUserSettings& settings, WindowControls window)
    : settings_(settings), general_(settings, std::move(window)), chordNames_(settings), guitar_(settings)
{
    settings_.addListener(*this);
    setWantsKeyboardFocus(true);
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);
    tabs_.setOutline(0);
    tabs_.setTabBarDepth(Metrics::kDialogTabBarHeight);
    tabs_.setIndent(Metrics::kDialogPadding);
    tabs_.addTab("General", juce::Colours::transparentBlack, &general_, false);
    tabs_.addTab("Chord names", juce::Colours::transparentBlack, &chordNames_, false);
    tabs_.addTab("Guitar", juce::Colours::transparentBlack, &guitar_, false);
    closeButton_.onClick = [this] { close(); };
    title_.setBorderSize({});
    title_.setJustificationType(juce::Justification::centredLeft);
    dialog_.addAndMakeVisible(title_);
    dialog_.addAndMakeVisible(tabs_);
    dialog_.addAndMakeVisible(closeButton_);
    addAndMakeVisible(dialog_);
}

SettingsPopup::~SettingsPopup()
{
    settings_.removeListener(*this);
}

void SettingsPopup::userSettingsChanged()
{
    if (isVisible())
    {
        refresh();
    }
}

void SettingsPopup::open()
{
    refresh();
    setVisible(true);
    toFront(true);
    grabKeyboardFocus();
}

void SettingsPopup::windowResized()
{
    if (isVisible())
    {
        general_.refreshCurrentSize();
    }
}

void SettingsPopup::close()
{
    setVisible(false);
}

void SettingsPopup::refresh()
{
    general_.refresh();
    chordNames_.refresh();
    guitar_.refresh();
    resized();
}

void SettingsPopup::paint(juce::Graphics& g)
{
    g.fillAll(paletteOf(*this).dim);
}

juce::Rectangle<std::int32_t> SettingsPopup::dialogBounds() const
{
    const std::int32_t pageHeight =
        std::max({general_.preferredHeight(), chordNames_.preferredHeight(), guitar_.preferredHeight()});
    const std::int32_t height =
        Metrics::kDialogHeaderHeight + Metrics::kDialogTabBarHeight + pageHeight + 4 * Metrics::kDialogPadding;
    return juce::Rectangle(widthForFont(*this, Metrics::kDialogWidth), height).withCentre(getLocalBounds().getCentre());
}

void SettingsPopup::lookAndFeelChanged()
{
    title_.setFont(fontOfHeight(*this, Metrics::kTitleFontHeight).boldened());
    resized();
}

void SettingsPopup::resized()
{
    dialog_.setBounds(dialogBounds());
    auto area = dialog_.getLocalBounds();
    auto header = area.removeFromTop(Metrics::kDialogHeaderHeight);
    closeButton_.setBounds(header.removeFromRight(Metrics::kDialogHeaderHeight)
                               .withSizeKeepingCentre(Metrics::kSmallButtonSize, Metrics::kSmallButtonSize));
    title_.setBounds(header.withTrimmedLeft(Metrics::kDialogPadding));
    tabs_.setBounds(area.reduced(Metrics::kDialogPadding, 0).withTrimmedBottom(Metrics::kDialogPadding));
}

void SettingsPopup::mouseDown(const juce::MouseEvent& event)
{
    if (!dialog_.getBounds().contains(event.getPosition()))
    {
        close();
    }
}

bool SettingsPopup::keyPressed(const juce::KeyPress& key)
{
    if (key != juce::KeyPress::escapeKey)
    {
        return false;
    }
    close();
    return true;
}

} // namespace guitarcomposer::plugin
