// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/RoleButton.h"

#include "BinaryData.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/sketch/RoleColours.h"

#include <cstdint>
#include <memory>

namespace guitarcomposer::plugin
{

namespace
{

using sketch::SectionRole;

constexpr auto kNoRole = "None";
constexpr std::int32_t kNoRoleId = 1;
constexpr std::int32_t kFirstRoleId = 2;
constexpr std::int32_t kSwatchSize = 13;
constexpr std::int32_t kButtonSwatchSize = 9;
constexpr std::int32_t kTickColumnWidth = 22;
constexpr std::int32_t kTickSize = 16;
constexpr std::int32_t kItemHeight = 26;
constexpr std::int32_t kItemWidth = 150;
constexpr std::int32_t kChevronSize = 8;
constexpr float kSwatchCornerRadius = 2.0f;

const juce::Path& tickIcon()
{
    static const auto kIcon = iconPath(BinaryData::check_svg, BinaryData::check_svgSize);
    return kIcon;
}

const juce::Path& chevronIcon()
{
    static const auto kIcon = iconPath(BinaryData::expand_more_svg, BinaryData::expand_more_svgSize);
    return kIcon;
}

void fillSwatch(const juce::Graphics& g, const juce::Rectangle<float> area, const float size)
{
    g.fillRoundedRectangle(area.withSizeKeepingCentre(size, size), kSwatchCornerRadius);
}

juce::String roleName(const SectionRole role)
{
    switch (role)
    {
    case SectionRole::Intro:
        return "Intro";
    case SectionRole::Verse:
        return "Verse";
    case SectionRole::PreChorus:
        return "Pre-chorus";
    case SectionRole::Chorus:
        return "Chorus";
    case SectionRole::Bridge:
        return "Bridge";
    case SectionRole::Break:
        return "Break";
    case SectionRole::Solo:
        return "Solo";
    case SectionRole::Interlude:
        return "Interlude";
    case SectionRole::Outro:
        return "Outro";
    }
    return {};
}

juce::String roleText(const std::optional<SectionRole> role)
{
    return role ? roleName(*role) : juce::String(kNoRole);
}

class RoleItem final : public juce::PopupMenu::CustomComponent
{
  public:
    RoleItem(const std::optional<SectionRole> role, const bool ticked) : role_(role), ticked_(ticked) {}

    void getIdealSize(std::int32_t& idealWidth, std::int32_t& idealHeight) override
    {
        idealWidth = widthForFont(*this, kItemWidth);
        idealHeight = widthForFont(*this, kItemHeight);
    }

    void paint(juce::Graphics& g) override
    {
        const auto& palette = paletteOf(*this);
        auto area = getLocalBounds();
        if (isItemHighlighted())
        {
            g.setColour(palette.controlHover);
            g.fillRect(area);
        }
        g.setColour(palette.text);
        g.setFont(textFont(*this));
        const auto tick = area.removeFromLeft(widthForFont(*this, kTickColumnWidth)).toFloat();
        if (ticked_)
        {
            const auto tickSize = static_cast<float>(widthForFont(*this, kTickSize));
            fillIcon(g, tickIcon(), tick.withSizeKeepingCentre(tickSize, tickSize));
        }
        area.removeFromLeft(Metrics::kGap);
        const auto swatchSize = static_cast<float>(widthForFont(*this, kSwatchSize));
        const auto swatch = area.removeFromLeft(juce::roundToInt(swatchSize)).toFloat();
        if (role_)
        {
            g.setColour(roleColour(palette, role_));
            fillSwatch(g, swatch, swatchSize);
        }
        area.removeFromLeft(Metrics::kGap);
        g.setColour(palette.text);
        g.drawText(roleText(role_), area, juce::Justification::centredLeft);
    }

  private:
    std::optional<SectionRole> role_;
    bool ticked_;
};

} // namespace

RoleButton::RoleButton() : Button("Role") {}

void RoleButton::setRole(const std::optional<SectionRole> role)
{
    if (role != role_)
    {
        role_ = role;
        repaint();
    }
}

void RoleButton::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    const auto& palette = paletteOf(*this);
    auto area = getLocalBounds().toFloat();
    fillControl(g, *this, area, isMouseOver);
    area.reduce(static_cast<float>(Metrics::kGap), 0.0f);
    g.setColour(palette.text);
    const auto chevronSize = static_cast<float>(widthForFont(*this, kChevronSize));
    fillIcon(g, chevronIcon(), area.removeFromRight(chevronSize * 2).withSizeKeepingCentre(chevronSize, chevronSize));
    if (role_)
    {
        const auto swatchSize = static_cast<float>(widthForFont(*this, kButtonSwatchSize));
        g.setColour(roleColour(palette, role_));
        fillSwatch(g, area.removeFromLeft(swatchSize), swatchSize);
        area.removeFromLeft(static_cast<float>(Metrics::kGap));
    }
    g.setColour(role_ ? palette.text : palette.dimText);
    g.setFont(textFont(*this));
    g.drawText(roleText(role_), area, juce::Justification::centredLeft, true);
}

void RoleButton::clicked()
{
    juce::PopupMenu menu;
    menu.addCustomItem(kNoRoleId, std::make_unique<RoleItem>(std::nullopt, !role_), nullptr, kNoRole);
    menu.addSeparator();
    for (std::size_t index = 0; index < sketch::kSectionRoles.size(); ++index)
    {
        const auto role = sketch::kSectionRoles[index];
        menu.addCustomItem(kFirstRoleId + static_cast<std::int32_t>(index),
                           std::make_unique<RoleItem>(role, role_ == role), nullptr, roleName(role));
    }
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safe = SafePointer(this)](const std::int32_t chosen)
                       {
                           if (safe == nullptr || chosen < kNoRoleId || !safe->onChoose)
                           {
                               return;
                           }
                           if (chosen == kNoRoleId)
                           {
                               safe->onChoose(std::nullopt);
                               return;
                           }
                           safe->onChoose(sketch::kSectionRoles.at(static_cast<std::size_t>(chosen - kFirstRoleId)));
                       });
}

} // namespace guitarcomposer::plugin
