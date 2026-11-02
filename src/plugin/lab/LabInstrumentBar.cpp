// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/LabInstrumentBar.h"

#include "plugin/StateValues.h"
#include "plugin/lab/LabTab.h"

#include <algorithm>
#include <string>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr int kCustomItemId = 1000;
constexpr int kRowGap = 4;

constexpr Names<guitar::ShapeStyle, 3> kStyleLabels{{{guitar::ShapeStyle::Either, "Open or barre"},
                                                     {guitar::ShapeStyle::Open, "Prefer open"},
                                                     {guitar::ShapeStyle::Barre, "Prefer barre"}}};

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

LabInstrumentBar::LabInstrumentBar(const guitar::TuningCatalogue& tunings, Callbacks changeCallbacks)
    : callbacks_(std::move(changeCallbacks)), choices_(tunings.tunings())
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
    capo_.onChange = [this] { callbacks_.capoChanged(capo_.getSelectedId() - 1); };

    leftHanded_.onClick = [this] { callbacks_.leftHandedChanged(leftHanded_.getToggleState()); };

    fillLimitChoices();
    for (auto* box : {&highestFret_, &maxSpan_, &maxFingers_, &style_, &regionLow_, &regionHigh_})
    {
        box->onChange = [this] { limitsEdited(); };
    }
    for (auto* toggle : {&partial_, &region_})
    {
        toggle->onClick = [this] { limitsEdited(); };
    }
    difficulty_.onChange = [this] { limitsEdited(); };

    for (auto* component : std::initializer_list<Component*>{
             &tuning_, &customTuning_, &capo_, &highestFret_, &leftHanded_, &maxSpan_, &maxFingers_, &style_,
             &difficulty_, &partial_, &region_, &regionLow_, &regionHigh_})
    {
        addAndMakeVisible(component);
    }
    setProfile({});
}

void LabInstrumentBar::setProfile(const guitar::Profile& profile)
{
    const bool keepCustomEdit = editingCustomTuning_ && profile.tuning == current_.tuning;
    current_ = profile;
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
    for (int fret = 1; fret <= guitar::kFretLimit; ++fret)
    {
        highestFret_.addItem("Up to fret " + juce::String(fret), fret);
    }
    for (int span = guitar::kMinSpan; span <= guitar::kMaxSpan; ++span)
    {
        maxSpan_.addItem("Span " + juce::String(span), span);
    }
    for (int fingers = 1; fingers <= guitar::kHandFingers; ++fingers)
    {
        maxFingers_.addItem(juce::String(fingers) + (fingers == 1 ? " finger" : " fingers"), fingers);
    }
    fillChoices(style_, kStyleLabels);
    for (int fret = 0; fret <= guitar::kFretLimit; ++fret)
    {
        regionLow_.addItem("From " + juce::String(fret), fret + 1);
        regionHigh_.addItem("to " + juce::String(fret), fret + 1);
    }
}

void LabInstrumentBar::showLimits(const guitar::Profile& profile)
{
    const auto& [shapeStyle, fretRegion, difficulties, partialShapes] = profile.preferences;
    highestFret_.setSelectedId(profile.highestFret, juce::dontSendNotification);
    maxSpan_.setSelectedId(profile.maxSpan, juce::dontSendNotification);
    maxFingers_.setSelectedId(profile.maxFingers, juce::dontSendNotification);
    showChoice(style_, kStyleLabels, shapeStyle);
    difficulty_.setDifficulties(difficulties);
    partial_.setToggleState(partialShapes, juce::dontSendNotification);
    region_.setToggleState(fretRegion.has_value(), juce::dontSendNotification);
    const auto [low, high] = fretRegion.value_or(guitar::FretRegion{});
    regionLow_.setSelectedId(low + 1, juce::dontSendNotification);
    regionHigh_.setSelectedId(high + 1, juce::dontSendNotification);
    regionLow_.setEnabled(fretRegion.has_value());
    regionHigh_.setEnabled(fretRegion.has_value());
}

void LabInstrumentBar::limitsEdited()
{
    auto edited = current_;
    // ReSharper disable once CppUseStructuredBinding
    auto& preferences = edited.preferences;
    edited.highestFret = highestFret_.getSelectedId();
    edited.maxSpan = maxSpan_.getSelectedId();
    edited.maxFingers = maxFingers_.getSelectedId();
    preferences.style = chosen(style_, kStyleLabels, preferences.style);
    preferences.difficulties = difficulty_.difficulties();
    preferences.partialShapes = partial_.getToggleState();
    preferences.region.reset();
    if (region_.getToggleState())
    {
        preferences.region = guitar::FretRegion{.low = regionLow_.getSelectedId() - 1,
                                                .high = regionHigh_.getSelectedId() - 1};
    }

    const auto before = handOf(current_);
    current_ = edited.clamped();
    showLimits(current_);
    callbacks_.handChanged(before, handOf(current_));
}

void LabInstrumentBar::showTuning(const guitar::Tuning& shown)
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

// ReSharper disable once CppParameterNamesMismatch
void LabInstrumentBar::setLeftHanded(const bool isLeftHanded)
{
    leftHanded_.setToggleState(isLeftHanded, juce::dontSendNotification);
}

void LabInstrumentBar::fillCapoChoices(const int highestCapo)
{
    if (capo_.getNumItems() == highestCapo + 1)
    {
        return;
    }
    capo_.clear(juce::dontSendNotification);
    for (int fret = 0; fret <= highestCapo; ++fret)
    {
        capo_.addItem(juce::String(capoName(fret)), fret + 1);
    }
}

void LabInstrumentBar::tuningChosen()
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
    callbacks_.tuningChanged(choices_[static_cast<std::size_t>(id - 1)]);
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
    callbacks_.tuningChanged(*parsed);
}

void LabInstrumentBar::showCustomTuningError(const juce::String& message)
{
    customTuning_.applyColourToAllText(message.isEmpty() ? findColour(juce::Label::textColourId)
                                                         : juce::Colours::orangered);
    customTuning_.setTooltip(message);
}

int LabInstrumentBar::preferredHeight()
{
    return 2 * kRowHeight + kRowGap;
}

void LabInstrumentBar::resized()
{
    const auto place = [](juce::Rectangle<int>& row, Component& component, const int width)
    {
        component.setBounds(row.removeFromLeft(width));
        row.removeFromLeft(6);
    };

    auto area = getLocalBounds();
    auto instrument = area.removeFromTop(kRowHeight);
    place(instrument, tuning_, 300);
    if (customTuning_.isVisible())
    {
        place(instrument, customTuning_, 220);
    }
    place(instrument, capo_, 110);
    place(instrument, highestFret_, 130);
    place(instrument, leftHanded_, 120);

    area.removeFromTop(kRowGap);
    auto shapes = area.removeFromTop(kRowHeight);
    place(shapes, maxSpan_, 100);
    place(shapes, maxFingers_, 100);
    place(shapes, style_, 130);
    place(shapes, difficulty_, 150);
    place(shapes, partial_, 120);
    place(shapes, region_, 100);
    place(shapes, regionLow_, 85);
    place(shapes, regionHigh_, 75);
}

} // namespace guitarcomposer::plugin
