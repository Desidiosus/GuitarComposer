// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/InstrumentBar.h"

#include "plugin/lab/LabTab.h"

#include <algorithm>
#include <string>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr int kCustomItemId = 1000;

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

InstrumentBar::InstrumentBar(const guitar::TuningCatalogue* tunings,
                             std::function<void(const guitar::Profile&)> onChange,
                             std::function<void(bool)> onLeftHandedChange)
    : changed_(std::move(onChange)), leftHandedChanged_(std::move(onLeftHandedChange))
{
    if (tunings != nullptr)
    {
        choices_ = tunings->tunings();
    }
    else
    {
        choices_.push_back(guitar::standardTuning());
    }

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
                        static_cast<int>(index) + 1);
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
    capo_.onChange = [this]
    {
        current_.capo = capo_.getSelectedId() - 1;
        publish();
    };

    leftHanded_.onClick = [this] { leftHandedChanged_(leftHanded_.getToggleState()); };

    for (auto* component : std::initializer_list<Component*>{&tuning_, &customTuning_, &capo_, &leftHanded_})
    {
        addAndMakeVisible(component);
    }
    setProfile({});
}

void InstrumentBar::setProfile(const guitar::Profile& profile)
{
    const bool keepCustomEdit = editingCustomTuning_ && profile.tuning == current_.tuning;
    current_ = profile;
    if (!keepCustomEdit)
    {
        showTuning(profile.tuning);
    }
    fillCapoChoices(profile.highestFret - 1);
    capo_.setSelectedId(profile.capo + 1, juce::dontSendNotification);
    resized();
}

void InstrumentBar::showTuning(const guitar::Tuning& shown)
{
    editingCustomTuning_ = false;
    const bool custom = shown.category == guitar::TuningCategory::Custom;
    const auto found = std::ranges::find(choices_, shown.id, &guitar::Tuning::id);
    tuning_.setSelectedId(custom || found == choices_.end() ? kCustomItemId
                                                            : static_cast<int>(found - choices_.begin()) + 1,
                          juce::dontSendNotification);
    customTuning_.setVisible(custom);
    if (custom && !editorMatches(customTuning_, shown))
    {
        customTuning_.setText(guitar::formatTuning(shown), juce::dontSendNotification);
        showCustomTuningError({});
    }
}

void InstrumentBar::setLeftHanded(const bool isLeftHanded)
{
    leftHanded_.setToggleState(isLeftHanded, juce::dontSendNotification);
}

void InstrumentBar::fillCapoChoices(const int highestCapo)
{
    if (capo_.getNumItems() == highestCapo + 1)
    {
        return;
    }
    capo_.clear(juce::dontSendNotification);
    capo_.addItem("No capo", 1);
    for (int fret = 1; fret <= highestCapo; ++fret)
    {
        capo_.addItem("Capo " + juce::String(fret), fret + 1);
    }
}

void InstrumentBar::tuningChosen()
{
    const int id = tuning_.getSelectedId();
    if (id == kCustomItemId)
    {
        editingCustomTuning_ = true;
        customTuning_.setVisible(true);
        customTuning_.setText(guitar::formatTuning(current_.tuning), juce::dontSendNotification);
        showCustomTuningError({});
        resized();
        customTuning_.grabKeyboardFocus();
        return;
    }
    if (id < 1 || id > static_cast<int>(choices_.size()))
    {
        return;
    }
    editingCustomTuning_ = false;
    customTuning_.setVisible(false);
    resized();
    current_.tuning = choices_[static_cast<std::size_t>(id - 1)];
    publish();
}

void InstrumentBar::customTuningEdited()
{
    editingCustomTuning_ = true;
    const auto parsed = guitar::parseTuning(customTuning_.getText().toStdString());
    showCustomTuningError(parsed ? juce::String() : juce::String(parseErrorText(parsed.error())));
}

void InstrumentBar::commitCustomTuning()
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
    current_.tuning = *parsed;
    publish();
}

void InstrumentBar::showCustomTuningError(const juce::String& message)
{
    customTuning_.applyColourToAllText(message.isEmpty() ? findColour(juce::Label::textColourId)
                                                         : juce::Colours::orangered);
    customTuning_.setTooltip(message);
}

void InstrumentBar::publish() const
{
    if (changed_)
    {
        changed_(current_);
    }
}

void InstrumentBar::resized()
{
    auto area = getLocalBounds();
    tuning_.setBounds(area.removeFromLeft(300));
    area.removeFromLeft(6);
    if (customTuning_.isVisible())
    {
        customTuning_.setBounds(area.removeFromLeft(220));
        area.removeFromLeft(6);
    }
    capo_.setBounds(area.removeFromLeft(110));
    area.removeFromLeft(6);
    leftHanded_.setBounds(area.removeFromLeft(120));
}

} // namespace guitarcomposer::plugin
