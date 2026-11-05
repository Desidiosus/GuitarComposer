// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/LabInstrumentBar.h"

#include "plugin/lab/LabTab.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::int32_t kCustomItemId = 1000;

juce::String headingFor(const guitar::TuningCategory category)
{
    return juce::String(std::string(guitar::categoryName(category))).toUpperCase();
}

bool editorMatches(const juce::TextEditor& editor, const guitar::Tuning& tuning)
{
    const auto parsed = guitar::parseTuning(editor.getText().toStdString());
    return parsed && parsed->strings == tuning.strings;
}

} // namespace

LabInstrumentBar::LabInstrumentBar(const guitar::TuningCatalogue& tunings, Callbacks callbacks)
    : callbacks_(std::move(callbacks)), choices_(tunings.tunings())
{
    std::optional<guitar::TuningCategory> heading;
    for (std::size_t index = 0; index < choices_.size(); ++index)
    {
        const auto& choice = choices_[index];
        if (choice.category != heading)
        {
            tuning_.addSectionHeading(headingFor(choice.category));
            heading = choice.category;
        }
        tuning_.addItem(juce::String(choice.name + "  (" + guitar::formatTuning(choice) + ")"),
                        static_cast<std::int32_t>(index) + 1);
    }
    tuning_.addSeparator();
    tuning_.addItem("Custom...", kCustomItemId);
    tuning_.setTooltip("Tuning");
    tuning_.onChange = [this] { tuningChosen(); };

    customTuning_.setTextToShowWhenEmpty(juce::String(guitar::formatTuning(guitar::standardTuning())),
                                         juce::Colours::grey);
    customTuning_.setFont(monospaceFont());
    customTuning_.onTextChange = [this] { customTuningEdited(); };
    customTuning_.onReturnKey = [this] { commitCustomTuning(); };
    customTuning_.onFocusLost = [this] { commitCustomTuning(); };

    capo_.setTooltip("Capo");
    capo_.onChange = [this] { callbacks_.capoChanged(capo_.getSelectedId() - 1); };

    fillLimitChoices();
    for (auto* box : {&maxSpan_, &maxFingers_})
    {
        box->onChange = [this] { limitsEdited(); };
    }

    for (auto* component : std::initializer_list<Component*>{&tuning_, &customTuning_, &capo_, &maxSpan_, &maxFingers_})
    {
        addAndMakeVisible(component);
    }
    setProfile({});
}

void LabInstrumentBar::setProfile(const guitar::Profile& profile)
{
    const bool keepCustomEdit = editingCustomTuning_ && profile.tuning == currentTuning_;
    currentTuning_ = profile.tuning;
    if (!keepCustomEdit)
    {
        showTuning(profile.tuning);
    }
    fillCapoChoices(profile.highestFret - 1);
    capo_.setSelectedId(profile.capo + 1, juce::dontSendNotification);
    showLimits(profile);
    resized();
}

void LabInstrumentBar::fillLimitChoices()
{
    for (std::int32_t span = guitar::kMinSpan; span <= guitar::kMaxSpan; ++span)
    {
        maxSpan_.addItem("Span " + juce::String(span), span);
    }
    for (std::int32_t fingers = 1; fingers <= guitar::kHandFingers; ++fingers)
    {
        maxFingers_.addItem(juce::String(fingers) + (fingers == 1 ? " finger" : " fingers"), fingers);
    }
}

void LabInstrumentBar::showLimits(const guitar::Profile& profile)
{
    maxSpan_.setSelectedId(profile.maxSpan, juce::dontSendNotification);
    maxFingers_.setSelectedId(profile.maxFingers, juce::dontSendNotification);
}

void LabInstrumentBar::limitsEdited() const
{
    callbacks_.searchLimitsChanged(maxSpan_.getSelectedId(), maxFingers_.getSelectedId());
}

void LabInstrumentBar::showTuning(const guitar::Tuning& shown)
{
    editingCustomTuning_ = false;
    const bool custom = shown.category == guitar::TuningCategory::Custom;
    const auto found = std::ranges::find(choices_, shown.id, &guitar::Tuning::id);
    tuning_.setSelectedId(custom || found == choices_.end() ? kCustomItemId
                                                            : static_cast<std::int32_t>(found - choices_.begin()) + 1,
                          juce::dontSendNotification);
    customTuning_.setVisible(custom);
    if (custom && !editorMatches(customTuning_, shown))
    {
        customTuning_.setText(guitar::formatTuning(shown), juce::dontSendNotification);
        showCustomTuningError({});
    }
}

void LabInstrumentBar::fillCapoChoices(const std::int32_t highestCapo)
{
    if (capo_.getNumItems() == highestCapo + 1)
    {
        return;
    }
    capo_.clear(juce::dontSendNotification);
    for (std::int32_t fret = 0; fret <= highestCapo; ++fret)
    {
        capo_.addItem(juce::String(capoName(fret)), fret + 1);
    }
}

void LabInstrumentBar::tuningChosen()
{
    const std::int32_t id = tuning_.getSelectedId();
    if (id == kCustomItemId)
    {
        editingCustomTuning_ = true;
        customTuning_.setVisible(true);
        customTuning_.setText(guitar::formatTuning(currentTuning_), juce::dontSendNotification);
        showCustomTuningError({});
        resized();
        customTuning_.grabKeyboardFocus();
        return;
    }
    if (id < 1 || id > static_cast<std::int32_t>(choices_.size()))
    {
        return;
    }
    editingCustomTuning_ = false;
    customTuning_.setVisible(false);
    resized();
    currentTuning_ = choices_[static_cast<std::size_t>(id - 1)];
    callbacks_.tuningChanged(currentTuning_);
}

void LabInstrumentBar::customTuningEdited()
{
    editingCustomTuning_ = true;
    showCustomTuningValidity();
}

void LabInstrumentBar::lookAndFeelChanged()
{
    showCustomTuningValidity();
}

void LabInstrumentBar::showCustomTuningValidity()
{
    const auto parsed = guitar::parseTuning(customTuning_.getText().toStdString());
    showCustomTuningError(parsed ? juce::String() : juce::String(parseErrorText(parsed.error())));
}

void LabInstrumentBar::commitCustomTuning()
{
    if (!editingCustomTuning_)
    {
        return;
    }
    const auto parsed = guitar::parseTuning(customTuning_.getText().toStdString());
    if (!parsed)
    {
        return;
    }
    editingCustomTuning_ = false;
    currentTuning_ = *parsed;
    callbacks_.tuningChanged(currentTuning_);
}

void LabInstrumentBar::showCustomTuningError(const juce::String& message)
{
    customTuning_.applyColourToAllText(message.isEmpty() ? findColour(juce::Label::textColourId)
                                                         : juce::Colours::orangered);
    customTuning_.setTooltip(message);
}

void LabInstrumentBar::resized()
{
    const auto place = [](juce::Rectangle<std::int32_t>& row, Component& component, const std::int32_t width)
    {
        component.setBounds(row.removeFromLeft(width));
        row.removeFromLeft(6);
    };

    auto instrument = getLocalBounds();
    place(instrument, tuning_, 300);
    if (customTuning_.isVisible())
    {
        place(instrument, customTuning_, 220);
    }
    place(instrument, capo_, 110);
    place(instrument, maxSpan_, 100);
    place(instrument, maxFingers_, 100);
}

} // namespace guitarcomposer::plugin
