// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/MoodPicker.h"

#include "BinaryData.h"
#include "engine/session/Moods.h"
#include "plugin/Utf8Text.h"
#include "plugin/ui/FieldLook.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/CheckRow.h"
#include "plugin/ui/components/FieldPopup.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr auto kName = "Mood";
constexpr std::int32_t kColumnCount = 2;
constexpr std::int32_t kRowsPerColumn =
    (static_cast<std::int32_t>(session::kMoodWords.size()) + kColumnCount - 1) / kColumnCount;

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
    MoodList(MoodPicker& owner, const std::vector<std::string>& moods)
        : owner_(&owner), rowHeight_(scaledToFont(owner, Metrics::kControlHeight)),
          columnWidth_(scaledToFont(owner, Metrics::kMoodColumnWidth)),
          columnGap_(scaledToFont(owner, Metrics::kCheckRowGap))
    {
        // The list takes the focus when it opens, so no row shows a focus mark until Tab.
        setWantsKeyboardFocus(true);
        for (std::size_t index = 0; index < rows_.size(); ++index)
        {
            const std::string word(session::kMoodWords[index]);
            auto& row = rows_[index];
            row.setButtonText(textOf(word));
            row.onClick = [this, word]
            {
                if (owner_ != nullptr && owner_->callbacks_.onToggle)
                {
                    owner_->callbacks_.onToggle(word);
                }
            };
            row.setMouseClickGrabsKeyboardFocus(false);
            row.setExplicitFocusOrder(static_cast<int>(index) + 1);
            addAndMakeVisible(row);
        }
        setMoods(moods);
        setSize(kColumnCount * columnWidth_ + (kColumnCount - 1) * columnGap_, kRowsPerColumn * rowHeight_);
    }

    ~MoodList() override
    {
        if (owner_ == nullptr)
        {
            return;
        }
        owner_->list_ = nullptr;
        owner_->repaint();
        if (owner_->callbacks_.onClose)
        {
            owner_->callbacks_.onClose();
        }
    }

    void setMoods(const std::vector<std::string>& moods)
    {
        const bool full = moods.size() >= session::kMaxMoods;
        for (auto&& [word, row] : std::views::zip(session::kMoodWords, rows_))
        {
            const bool picked = std::ranges::contains(moods, word);
            row.setToggleState(picked, juce::dontSendNotification);
            row.setEnabled(picked || !full);
        }
    }

    void resized() override
    {
        for (std::size_t index = 0; index < rows_.size(); ++index)
        {
            const auto position = static_cast<std::int32_t>(index);
            const auto column = position / kRowsPerColumn;
            const auto line = position % kRowsPerColumn;
            rows_[index].setBounds(column * (columnWidth_ + columnGap_), line * rowHeight_, columnWidth_, rowHeight_);
        }
    }

  private:
    SafePointer<MoodPicker> owner_;
    std::int32_t rowHeight_;
    std::int32_t columnWidth_;
    std::int32_t columnGap_;
    std::array<CheckRow, session::kMoodWords.size()> rows_;
};

MoodPicker::MoodPicker(Callbacks callbacks) : Button(kName), callbacks_(std::move(callbacks))
{
    setMouseClickGrabsKeyboardFocus(false);
    onClick = [this] { openList(); };
}

MoodPicker::~MoodPicker()
{
    close();
}

FieldPopup* MoodPicker::popup() const
{
    return list_ != nullptr ? list_->findParentComponentOfClass<FieldPopup>() : nullptr;
}

void MoodPicker::close() const
{
    if (auto* fieldPopup = popup())
    {
        fieldPopup->close();
    }
}

void MoodPicker::setFieldHint(const Hint& hint)
{
    setHint(*this, hint);
    if (auto* fieldPopup = popup())
    {
        setHint(*fieldPopup, hint);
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
        list_->setMoods(moods_);
    }
    repaint();
}

std::vector<juce::String> MoodPicker::displayedWords() const
{
    if (moods_.empty())
    {
        return {kEmptyText};
    }
    return {moods_.begin(), moods_.end()};
}

float MoodPicker::pencilSide() const
{
    return iconSideFor(*this, Metrics::kMoodPencilSize);
}

std::int32_t MoodPicker::preferredWidth() const
{
    const auto font = textFont(*this);
    const auto wordGap = scaledToFont(*this, Metrics::kMoodWordGap);
    std::int32_t width = scaledToFont(*this, Metrics::kMoodFieldLeftPadding) + juce::roundToInt(pencilSide()) +
                         scaledToFont(*this, Metrics::kMoodFieldRightPadding);
    for (const auto& word : displayedWords())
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

    auto area = FieldLook::sunkenArea(bounds)
                    .withTrimmedLeft(scaledLength(*this, Metrics::kMoodFieldLeftPadding))
                    .withTrimmedRight(scaledLength(*this, Metrics::kMoodFieldRightPadding));
    const bool pencilHighlighted = isMouseOver || isButtonDown || list_ != nullptr;
    g.setColour(pencilHighlighted ? palette.text : palette.secondaryText);
    fillIcon(g, pencilIcon(), area.removeFromRight(pencilSide()));

    const auto font = textFont(*this);
    const auto wordGap = scaledLength(*this, Metrics::kMoodWordGap);
    area.removeFromRight(wordGap);
    g.setFont(font);
    g.setColour(moods_.empty() ? palette.secondaryText : palette.text);
    for (const auto& word : displayedWords())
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
    if (callbacks_.onOpen)
    {
        callbacks_.onOpen();
    }
    auto list = std::make_unique<MoodList>(*this, moods_);
    list_ = list.get();
    auto& fieldPopup = FieldPopup::open(std::move(list), *this, PopupEdge::Right);
    if (const auto hint = hintFor(this))
    {
        setHint(fieldPopup, *hint);
    }
    repaint();
}

} // namespace guitarcomposer::plugin
