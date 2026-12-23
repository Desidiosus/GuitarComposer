// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/components/SearchField.h"

#include "plugin/ui/Theme.h"

#include <cstdint>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kEditorBorder = 1;
constexpr IconButtonStyle kClearButtonStyle{.buttonSize = Metrics::kControlHeight - 2 * kEditorBorder};

} // namespace

SearchField::SearchField(juce::String placeholder, const Hint& hint, std::function<void(const juce::String&)> onChange)
    : placeholder_(std::move(placeholder)), onChange_(std::move(onChange)),
      clear_("Clear search", closeIcon(), kClearButtonStyle)
{
    editor_.setJustification(juce::Justification::centredLeft);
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
    editor_.setBorder({kEditorBorder, kEditorBorder, kEditorBorder, area.getHeight()});
    clear_.setBounds(area.removeFromRight(area.getHeight()).reduced(kEditorBorder));
}

void SearchField::lookAndFeelChanged()
{
    editor_.applyFontToAllText(textFont(*this));
    editor_.setIndents(scaledToFont(*this, Metrics::kFieldInset), 0);
    editor_.setTextToShowWhenEmpty(placeholder_, paletteOf(*this).secondaryText);
}

void SearchField::parentHierarchyChanged()
{
    lookAndFeelChanged();
}

void SearchField::textChanged()
{
    clear_.setVisible(editor_.getText().isNotEmpty());
    onChange_(editor_.getText());
}

void SearchField::clear()
{
    editor_.clear();
    textChanged();
}

} // namespace guitarcomposer::plugin
