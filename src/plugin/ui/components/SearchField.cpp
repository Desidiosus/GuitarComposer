// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/SearchField.h"

#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr float kClearCrossInset = 0.15f;

} // namespace

SearchField::ClearButton::ClearButton() : Button("Clear search") {}

void SearchField::ClearButton::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds().toFloat();
    g.setColour(isMouseOver ? palette.bone : palette.parchment);
    drawCloseIcon(g, area.reduced(area.getWidth() * kClearCrossInset));
}

SearchField::SearchField(juce::String placeholder, const Hint& hint, std::function<void(const juce::String&)> changed)
    : placeholder_(std::move(placeholder)), changed_(std::move(changed))
{
    editor_.setJustification(juce::Justification::centredLeft);
    editor_.setIndents(Metrics::kGap, 0);
    editor_.onTextChange = [this] { textChanged(); };
    editor_.onEscapeKey = [this] { clear(); };
    setHint(editor_, hint);
    addAndMakeVisible(editor_);

    clear_.onClick = [this] { clear(); };
    setHint(clear_, {.label = "Clear search", .text = "Empty the search box."});
    addChildComponent(clear_);
}

void SearchField::resized()
{
    auto area = getLocalBounds();
    editor_.setBounds(area);
    editor_.setBorder({1, 1, 1, area.getHeight()});
    clear_.setBounds(area.removeFromRight(area.getHeight()));
}

void SearchField::lookAndFeelChanged()
{
    editor_.applyFontToAllText(textFont(*this));
    editor_.setTextToShowWhenEmpty(placeholder_, paletteOf(*this).parchment);
}

void SearchField::parentHierarchyChanged()
{
    lookAndFeelChanged();
}

void SearchField::textChanged()
{
    clear_.setVisible(editor_.getText().isNotEmpty());
    changed_(editor_.getText());
}

void SearchField::clear()
{
    editor_.clear();
    textChanged();
}

} // namespace guitarcomposer::plugin
