// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/InstrumentBar.h"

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

template <typename Enum, std::size_t Size>
void fillChoices(juce::ComboBox& box, const Names<Enum, Size>& labels)
{
    for (std::size_t index = 0; index < Size; ++index)
    {
        box.addItem(labels[index].second, static_cast<int>(index) + 1);
    }
}

template <typename Enum, std::size_t Size>
void showChoice(juce::ComboBox& box, const Names<Enum, Size>& labels, const Enum value)
{
    const auto found =
        std::ranges::find_if(labels, [value](const auto& label) { return label.first == value; });
    box.setSelectedId(static_cast<int>(found - labels.begin()) + 1, juce::dontSendNotification);
}

template <typename Enum, std::size_t Size>
Enum chosen(const juce::ComboBox& box, const Names<Enum, Size>& labels, const Enum fallback)
{
    const int id = box.getSelectedId();
    return id >= 1 && std::cmp_less_equal(id, Size) ? labels[static_cast<std::size_t>(id - 1)].first
                                                    : fallback;
}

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
    showLimits(profile);
    resized();
}

void InstrumentBar::fillLimitChoices()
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

void InstrumentBar::showLimits(const guitar::Profile& profile)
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

void InstrumentBar::limitsEdited()
{
    // ReSharper disable once CppUseStructuredBinding
    auto& preferences = current_.preferences;
    current_.highestFret = highestFret_.getSelectedId();
    current_.maxSpan = maxSpan_.getSelectedId();
    current_.maxFingers = maxFingers_.getSelectedId();
    preferences.style = chosen(style_, kStyleLabels, preferences.style);
    preferences.difficulties = difficulty_.difficulties();
    preferences.partialShapes = partial_.getToggleState();
    preferences.region.reset();
    if (region_.getToggleState())
    {
        preferences.region = guitar::FretRegion{.low = regionLow_.getSelectedId() - 1,
                                                .high = regionHigh_.getSelectedId() - 1};
    }
    publish();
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

// ReSharper disable once CppParameterNamesMismatch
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
    for (int fret = 0; fret <= highestCapo; ++fret)
    {
        capo_.addItem(juce::String(capoName(fret)), fret + 1);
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

int InstrumentBar::preferredHeight()
{
    return 2 * kRowHeight + kRowGap;
}

void InstrumentBar::resized()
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
