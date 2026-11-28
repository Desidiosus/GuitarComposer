// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/MoodPicker.h"

#include "BinaryData.h"
#include "engine/sketch/Moods.h"
#include "plugin/Utf8Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/Chip.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kHeading = "Mood";
const juce::String kLimitNote{std::format("up to {}", sketch::kMaxMoods)};
constexpr std::int32_t kListWidth = 400;

constexpr auto kEditText = "Edit";
constexpr float kEditIconScale = 1.15f;
constexpr std::int32_t kChipInset = 2;
constexpr float kChipTint = 0.3f;

const juce::Path& editIcon()
{
    static const auto kIcon = iconPath(BinaryData::edit_svg, BinaryData::edit_svgSize);
    return kIcon;
}

class MoodChip final : public juce::Button
{
  public:
    explicit MoodChip(const juce::String& word) : Button(word) {}

  protected:
    void paintButton(juce::Graphics& g, const bool isMouseOver, bool) override
    {
        const bool dimmed = !isEnabled();
        if (dimmed)
        {
            g.beginTransparencyLayer(Metrics::kDisabledAlpha);
        }
        paintToggleChip(g, *this, isMouseOver);
        if (dimmed)
        {
            g.endTransparencyLayer();
        }
    }
};

} // namespace

class MoodPicker::MoodList final : public Component
{
  public:
    MoodList(MoodPicker& owner, const std::vector<std::string>& moods) : owner_(&owner)
    {
        for (const auto word : sketch::kMoodWords)
        {
            auto& chip = *chips_.emplace_back(std::make_unique<MoodChip>(textOf(word)));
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
        const auto font = smallFont(*this).boldened();
        g.setFont(font);
        g.setColour(palette.dimText);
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
        return juce::roundToInt(smallFont(scaled).getHeight()) + Metrics::kGap;
    }

    SafePointer<MoodPicker> owner_;
    std::vector<std::unique_ptr<MoodChip>> chips_;
};

MoodPicker::EditButton::EditButton() : Button(kEditText) {}

float MoodPicker::EditButton::iconSize() const
{
    return textFont(*this).getHeight() * kEditIconScale;
}

std::int32_t MoodPicker::EditButton::preferredWidth() const
{
    return 2 * Metrics::kGap + juce::roundToInt(iconSize()) + Metrics::kGap / 2 + textWidth(textFont(*this), kEditText);
}

void MoodPicker::EditButton::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    auto area = getLocalBounds().toFloat();
    fillControl(g, *this, area, isMouseOver);
    area.reduce(static_cast<float>(Metrics::kGap), 0.0f);
    const auto icon = iconSize();
    g.setColour(paletteOf(*this).text);
    fillIcon(g, editIcon(), area.removeFromLeft(icon).withSizeKeepingCentre(icon, icon));
    area.removeFromLeft(static_cast<float>(Metrics::kGap) / 2);
    g.setFont(textFont(*this));
    g.drawText(kEditText, area, juce::Justification::centredLeft, false);
}

MoodPicker::MoodPicker(Callbacks callbacks) : callbacks_(std::move(callbacks))
{
    edit_.onClick = [this] { openList(); };
    addAndMakeVisible(edit_);
}

MoodPicker::~MoodPicker()
{
    close();
}

void MoodPicker::close() const
{
    if (list_ != nullptr)
    {
        if (auto* box = list_->findParentComponentOfClass<juce::CallOutBox>())
        {
            box->dismiss();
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
    resized();
    repaint();
}

std::int32_t MoodPicker::chipsWidth() const
{
    std::int32_t width = 0;
    for (const auto& mood : moods_)
    {
        width += chipWidth(*this, juce::String(mood)) + Metrics::kGap;
    }
    return width;
}

std::int32_t MoodPicker::preferredWidth() const
{
    return chipsWidth() + edit_.preferredWidth();
}

void MoodPicker::resized()
{
    edit_.setBounds(getLocalBounds().withTrimmedLeft(chipsWidth()).removeFromLeft(edit_.preferredWidth()));
}

void MoodPicker::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    auto area = getLocalBounds().reduced(0, kChipInset);
    g.setFont(textFont(*this));
    for (const auto& mood : moods_)
    {
        const juce::String word(mood);
        const auto chip = area.removeFromLeft(chipWidth(*this, word)).toFloat().reduced(0.5f);
        area.removeFromLeft(Metrics::kGap);
        const auto radius = chip.getHeight() / 2;
        g.setColour(palette.selection.interpolatedWith(palette.sectionPanel, 1.0f - kChipTint));
        g.fillRoundedRectangle(chip, radius);
        g.setColour(palette.selection);
        g.drawRoundedRectangle(chip, radius, 1.0f);
        g.setColour(palette.text);
        g.drawText(word, chip, juce::Justification::centred, true);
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
    auto& host = popupHostOf(*this);
    juce::CallOutBox::launchAsynchronously(std::move(list), host.getLocalArea(&edit_, edit_.getLocalBounds()), &host);
}

} // namespace guitarcomposer::plugin
