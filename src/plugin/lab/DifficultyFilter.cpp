// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/DifficultyFilter.h"

#include "plugin/StateValues.h"

#include <array>
#include <memory>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr Names<guitar::Difficulty, 4> kDifficultyLabels{{{guitar::Difficulty::Easy, "Easy"},
                                                          {guitar::Difficulty::Medium, "Medium"},
                                                          {guitar::Difficulty::Hard, "Hard"},
                                                          {guitar::Difficulty::VeryHard, "Very hard"}}};
constexpr int kCheckboxHeight = 24;
constexpr int kChoicesWidth = 120;

juce::String summaryOf(const guitar::DifficultySet difficulties)
{
    if (difficulties == guitar::DifficultySet::all())
    {
        return "All difficulties";
    }
    juce::StringArray labels;
    for (const auto& [level, label] : kDifficultyLabels)
    {
        if (difficulties.contains(level))
        {
            labels.add(label);
        }
    }
    return labels.joinIntoString(", ");
}

class DifficultyChoices final : public juce::Component
{
  public:
    DifficultyChoices(const guitar::DifficultySet chosen, std::function<void(guitar::DifficultySet)> onChoose)
        : choose_(std::move(onChoose))
    {
        for (std::size_t index = 0; index < checkboxes_.size(); ++index)
        {
            auto& checkbox = checkboxes_[index];
            const auto& [level, label] = kDifficultyLabels[index];
            checkbox.setButtonText(label);
            checkbox.setToggleState(chosen.contains(level), juce::dontSendNotification);
            checkbox.onClick = [this, &checkbox] { toggled(checkbox); };
            addAndMakeVisible(checkbox);
        }
        setSize(kChoicesWidth, kCheckboxHeight * static_cast<int>(checkboxes_.size()));
    }

    void resized() override
    {
        auto area = getLocalBounds();
        for (auto& checkbox : checkboxes_)
        {
            checkbox.setBounds(area.removeFromTop(kCheckboxHeight));
        }
    }

  private:
    void toggled(juce::ToggleButton& checkbox) const
    {
        const auto difficulties = checked();
        if (difficulties.empty())
        {
            checkbox.setToggleState(true, juce::dontSendNotification);
            return;
        }
        choose_(difficulties);
    }

    [[nodiscard]] guitar::DifficultySet checked() const
    {
        guitar::DifficultySet difficulties;
        for (std::size_t index = 0; index < checkboxes_.size(); ++index)
        {
            if (checkboxes_[index].getToggleState())
            {
                difficulties = difficulties.with(kDifficultyLabels[index].first);
            }
        }
        return difficulties;
    }

    std::function<void(guitar::DifficultySet)> choose_;
    std::array<juce::ToggleButton, kDifficultyLabels.size()> checkboxes_;
};

} // namespace

const char* difficultyLabel(const guitar::Difficulty level)
{
    for (const auto& [candidate, label] : kDifficultyLabels)
    {
        if (candidate == level)
        {
            return label;
        }
    }
    return "";
}

DifficultyFilter::DifficultyFilter()
{
    Button::setTooltip("Difficulty");
    setButtonText(summaryOf(chosen_));
    onClick = [this] { showChoices(); };
}

void DifficultyFilter::setDifficulties(const guitar::DifficultySet difficulties)
{
    chosen_ = difficulties;
    setButtonText(summaryOf(chosen_));
}

void DifficultyFilter::showChoices()
{
    auto choices = std::make_unique<DifficultyChoices>(
        chosen_,
        [filter = SafePointer(this)](const guitar::DifficultySet difficulties)
        {
            if (filter != nullptr)
            {
                filter->choose(difficulties);
            }
        });
    auto* parent = getTopLevelComponent();
    juce::CallOutBox::launchAsynchronously(std::move(choices), parent->getLocalArea(this, getLocalBounds()),
                                           parent);
}

void DifficultyFilter::choose(const guitar::DifficultySet difficulties)
{
    setDifficulties(difficulties);
    if (onChange)
    {
        onChange();
    }
}

} // namespace guitarcomposer::plugin
