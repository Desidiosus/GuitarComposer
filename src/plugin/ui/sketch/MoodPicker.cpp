// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/MoodPicker.h"

#include "BinaryData.h"
#include "engine/sketch/Moods.h"
#include "plugin/Utf8Text.h"
#include "plugin/ui/FieldLook.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/Chip.h"
#include "plugin/ui/components/FieldPopup.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kHeading = "Mood";
const juce::String kLimitNote{std::format("up to {}", sketch::kMaxMoods)};
constexpr std::int32_t kListWidth = 400;

constexpr auto kEmptyText = "Add moods";

const juce::Path& pencilIcon()
{
    static const auto kIcon = iconPath(BinaryData::edit_svg, BinaryData::edit_svgSize);
    return kIcon;
}

} // namespace

class MoodPicker::MoodList final : public Component
{
  public:
    MoodList(MoodPicker& owner, const std::vector<std::string>& moods) : owner_(&owner)
    {
        for (const auto word : sketch::kMoodWords)
        {
            auto& chip = *chips_.emplace_back(std::make_unique<ToggleChip>(textOf(word)));
            chip.onClick = [this, text = std::string(word)]
            {
                if (owner_ != nullptr && owner_->callbacks_.toggled)
                {
                    owner_->callbacks_.toggled(text);
                }
            };
            addAndMakeVisible(chip);
        }
        showMoods(moods);
        const auto rows = chipRowBounds(owner, chips_, Metrics::kGap, rowWidth(owner));
        setSize(widthForFont(owner, kListWidth),
                headingHeight(owner) + Metrics::kGap + rows.back().getBottom() + 2 * Metrics::kGap);
    }

    ~MoodList() override
    {
        if (owner_ == nullptr)
        {
            return;
        }
        owner_->list_ = nullptr;
        owner_->repaint();
        if (owner_->callbacks_.closed)
        {
            owner_->callbacks_.closed();
        }
    }

    void showMoods(const std::vector<std::string>& moods) const
    {
        const bool full = moods.size() >= sketch::kMaxMoods;
        for (const auto& chip : chips_)
        {
            const bool held = std::ranges::contains(moods, chip->getButtonText().toStdString());
            chip->setToggleState(held, juce::dontSendNotification);
            chip->setEnabled(held || !full);
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto& palette = paletteOf(*this);
        auto heading = getLocalBounds().reduced(Metrics::kGap).removeFromTop(headingHeight(*this));
        const auto font = smallBoldFont(*this);
        g.setFont(font);
        g.setColour(palette.parchment);
        const auto headingText = juce::String(kHeading).toUpperCase();
        g.drawText(headingText, heading.removeFromLeft(textWidth(font, headingText)), juce::Justification::centredLeft);
        heading.removeFromLeft(Metrics::kGap);
        g.setFont(smallFont(*this));
        g.drawText(kLimitNote, heading, juce::Justification::centredLeft);
    }

    void resized() override
    {
        const auto origin =
            getLocalBounds().reduced(Metrics::kGap).getTopLeft().translated(0, headingHeight(*this) + Metrics::kGap);
        auto rows = chipRowBounds(*this, chips_, Metrics::kGap, rowWidth(*this));
        for (auto& row : rows)
        {
            row.translate(origin.x, origin.y);
        }
        placeChips(chips_, rows);
    }

  private:
    [[nodiscard]] static std::int32_t rowWidth(const Component& scaled)
    {
        return widthForFont(scaled, kListWidth) - 2 * Metrics::kGap;
    }

    [[nodiscard]] static std::int32_t headingHeight(const Component& scaled)
    {
        return widthForFont(scaled, Metrics::kSmallHeadingHeight);
    }

    SafePointer<MoodPicker> owner_;
    std::vector<std::unique_ptr<ToggleChip>> chips_;
};

MoodPicker::MoodPicker(Callbacks callbacks) : Button(kHeading), callbacks_(std::move(callbacks))
{
    setMouseClickGrabsKeyboardFocus(false);
    onClick = [this] { openList(); };
}

MoodPicker::~MoodPicker()
{
    close();
}

void MoodPicker::close() const
{
    if (list_ != nullptr)
    {
        if (auto* popup = list_->findParentComponentOfClass<FieldPopup>())
        {
            popup->close();
        }
    }
}

void MoodPicker::setMoods(std::vector<std::string> moods)
{
    if (moods == moods_)
    {
        return;
    }
    moods_ = std::move(moods);
    if (list_ != nullptr)
    {
        list_->showMoods(moods_);
    }
    repaint();
}

std::vector<juce::String> MoodPicker::shownWords() const
{
    if (moods_.empty())
    {
        return {kEmptyText};
    }
    return {moods_.begin(), moods_.end()};
}

float MoodPicker::pencilSide() const
{
    return Metrics::kMoodPencilSize * Metrics::kIconCanvasScale * fontScaleOf(*this);
}

std::int32_t MoodPicker::preferredWidth() const
{
    const auto font = textFont(*this);
    const auto wordGap = widthForFont(*this, Metrics::kMoodWordGap);
    std::int32_t width = widthForFont(*this, Metrics::kMoodFieldLeftPadding) + juce::roundToInt(pencilSide()) +
                         widthForFont(*this, Metrics::kMoodFieldRightPadding);
    for (const auto& word : shownWords())
    {
        width += textWidth(font, word) + wordGap;
    }
    return width;
}

void MoodPicker::paintButton(juce::Graphics& g, const bool isMouseOver, const bool isButtonDown)
{
    const auto& palette = paletteOf(*this);
    const auto bounds = getLocalBounds().toFloat();
    fieldLookOf(*this).paintField(g, bounds, *this);

    auto area = FieldLook::wellArea(bounds)
                    .withTrimmedLeft(static_cast<float>(widthForFont(*this, Metrics::kMoodFieldLeftPadding)))
                    .withTrimmedRight(static_cast<float>(widthForFont(*this, Metrics::kMoodFieldRightPadding)));
    const bool pencilLit = isMouseOver || isButtonDown || list_ != nullptr;
    g.setColour(pencilLit ? palette.bone : palette.parchment);
    fillIcon(g, pencilIcon(), area.removeFromRight(pencilSide()));

    const auto font = textFont(*this);
    const auto wordGap = static_cast<float>(widthForFont(*this, Metrics::kMoodWordGap));
    area.removeFromRight(wordGap);
    g.setFont(font);
    g.setColour(moods_.empty() ? palette.parchment : palette.bone);
    for (const auto& word : shownWords())
    {
        g.drawText(word, area.removeFromLeft(static_cast<float>(textWidth(font, word))),
                   juce::Justification::centredLeft, true);
        area.removeFromLeft(wordGap);
    }
}

void MoodPicker::openList()
{
    if (list_ != nullptr)
    {
        return;
    }
    if (callbacks_.opened)
    {
        callbacks_.opened();
    }
    auto list = std::make_unique<MoodList>(*this, moods_);
    list_ = list.get();
    FieldPopup::open(std::move(list), *this, PopupEdge::Right);
    repaint();
}

} // namespace guitarcomposer::plugin
