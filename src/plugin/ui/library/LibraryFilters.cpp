// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/library/LibraryFilters.h"

#include "engine/theory/Constants.h"
#include "plugin/guitar/FretboardNotes.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/Text.h"
#include "plugin/ui/Theme.h"
#include "plugin/ui/components/Chip.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

template <typename Value> struct Choice
{
    Value value;
    const char* name;
};

constexpr std::array<Choice<guitar::ShowFilter>, 4> kShowChoices{
    {{.value = guitar::ShowFilter::All, .name = "All"},
     {.value = guitar::ShowFilter::Common, .name = "Common"},
     {.value = guitar::ShowFilter::Open, .name = "Open"},
     {.value = guitar::ShowFilter::Movable, .name = "Movable"}}};

constexpr std::array<Choice<guitar::NeckPosition>, 5> kPositionChoices{
    {{.value = guitar::NeckPosition::Any, .name = "Any"},
     {.value = guitar::NeckPosition::Open, .name = "Open"},
     {.value = guitar::NeckPosition::FirstFrets,
      .name = "Frets 1\xe2\x80\x93"
              "5"},
     {.value = guitar::NeckPosition::MiddleFrets,
      .name = "5\xe2\x80\x93"
              "9"},
     {.value = guitar::NeckPosition::HighFrets, .name = "9+"}}};

constexpr std::array<Choice<guitar::KnownFilter>, 3> kKnownChoices{
    {{.value = guitar::KnownFilter::All, .name = "All"},
     {.value = guitar::KnownFilter::Known, .name = "Known only"},
     {.value = guitar::KnownFilter::NotYet, .name = "Not yet"}}};

const Hint kRootHint{.label = "Root", .text = "Show chords on this note. Movable shapes move to it."};
const Hint kSearchedRootHint{.label = "Root",
                             .text = "Your search picks the root. Clear the search to choose one here."};
const Hint kChordTypeHint{.label = "Chord type",
                          .text = "Pick the kinds of chords to show, like sevenths or suspended."};
const Hint kSearchedChordTypeHint{.label = "Chord type",
                                  .text = "Your search picks the chord type. Clear the search to choose here."};

constexpr std::int32_t kChipRadioGroup = 1;
constexpr std::int32_t kAllItemId = 1;
constexpr std::int32_t kFirstItemId = 2;
constexpr std::int32_t kCountLines = 3;
constexpr float kClearCrossInset = 0.3f;

template <typename Value, std::size_t Size>
std::vector<juce::String> namesOf(const std::array<Choice<Value>, Size>& choices)
{
    return choices |
           std::views::transform([](const Choice<Value>& choice) { return juce::String::fromUTF8(choice.name); }) |
           std::ranges::to<std::vector>();
}

} // namespace

LibraryFilters::Chips::Chip::Chip(const juce::String& name) : Button(name)
{
    setRadioGroupId(kChipRadioGroup);
    setClickingTogglesState(true);
}

void LibraryFilters::Chips::Chip::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    const auto& palette = paletteOf(*this);
    const bool on = getToggleState();
    paintChip(g, *this,
              {.fill = on ? palette.selection : (isMouseOver ? palette.controlHover : palette.raised),
               .outline = on ? palette.selection : palette.outline,
               .text = on ? palette.onSelection : palette.text});
}

LibraryFilters::Chips::Chips(const std::vector<juce::String>& names)
{
    for (std::size_t index = 0; index < names.size(); ++index)
    {
        auto& chip = *chips_.emplace_back(std::make_unique<Chip>(names[index]));
        chip.onClick = [this, index] { chipClicked(index); };
        addAndMakeVisible(chip);
    }
    chips_.front()->setToggleState(true, juce::dontSendNotification);
}

void LibraryFilters::Chips::chipClicked(const std::size_t index)
{
    if (index == chosen_)
    {
        return;
    }
    chosen_ = index;
    if (onChange)
    {
        onChange(index);
    }
}

std::vector<juce::Rectangle<std::int32_t>> LibraryFilters::Chips::chipBounds(const std::int32_t rowWidth) const
{
    std::vector<juce::Rectangle<std::int32_t>> bounds;
    std::int32_t x = 0;
    std::int32_t y = 0;
    for (const auto& chip : chips_)
    {
        const auto width = chipWidth(*this, chip->getButtonText());
        if (x > 0 && x + width > rowWidth)
        {
            x = 0;
            y += Metrics::kControlHeight + Metrics::kGap;
        }
        bounds.emplace_back(x, y, width, Metrics::kControlHeight);
        x += width + Metrics::kGap;
    }
    return bounds;
}

std::int32_t LibraryFilters::Chips::heightFor(const std::int32_t width) const
{
    return chipBounds(width).back().getBottom();
}

void LibraryFilters::Chips::resized()
{
    const auto bounds = chipBounds(getWidth());
    for (std::size_t index = 0; index < chips_.size(); ++index)
    {
        chips_[index]->setBounds(bounds[index]);
    }
}

LibraryFilters::ClearButton::ClearButton() : Button("Clear search") {}

void LibraryFilters::ClearButton::paintButton(juce::Graphics& g, const bool isMouseOver, bool)
{
    const auto& palette = paletteOf(*this);
    const auto area = getLocalBounds().toFloat();
    g.setColour(isMouseOver ? palette.text : palette.dimText);
    drawCloseIcon(g, area.reduced(area.getWidth() * kClearCrossInset));
}

LibraryFilters::LibraryFilters(std::function<void(const guitar::LibraryFilter&)> changed)
    : changed_(std::move(changed)), show_(namesOf(kShowChoices)), position_(namesOf(kPositionChoices)),
      known_(namesOf(kKnownChoices))
{
    search_.onTextChange = [this] { searchChanged(); };
    search_.onEscapeKey = [this] { clearSearch(); };
    setHint(search_,
            {.label = "Search", .text = "Find shapes by chord, like Bm9 or C6, or by shape name, like E-shape."});
    addAndMakeVisible(search_);

    clear_.onClick = [this] { clearSearch(); };
    setHint(clear_, {.label = "Clear search", .text = "Empty the search box."});
    addChildComponent(clear_);

    const auto choosing =
        [this]<typename Value, std::size_t Size>(const std::array<Choice<Value>, Size>& choices, Value& field)
    {
        return [this, &choices, &field](const std::size_t index)
        {
            field = choices[index].value;
            notify();
        };
    };

    show_.onChange = choosing(kShowChoices, filter_.show);
    setHint(show_, {.label = "Show",
                    .text = "Pick common chords, shapes with open strings or shapes you can move along the neck."});
    addAndMakeVisible(show_);

    root_.onChange = [this] { rootChanged(); };
    addAndMakeVisible(root_);

    chordType_.onGroupsChanged = [this](const theory::ChordGroupSet groups)
    {
        filter_.chordGroups = groups;
        notify();
    };
    addAndMakeVisible(chordType_);

    position_.onChange = choosing(kPositionChoices, filter_.position);
    setHint(position_, {.label = "Neck position", .text = "Show shapes near the nut or further up the neck."});
    addAndMakeVisible(position_);

    known_.onChange = choosing(kKnownChoices, filter_.known);
    setHint(known_, {.label = "Known", .text = "Show the shapes you know or the ones you haven't marked yet."});
    addAndMakeVisible(known_);

    setDisplayOptions({});
}

void LibraryFilters::setDisplayOptions(const theory::DisplayOptions& options)
{
    options_ = options;
    const auto selected = root_.getSelectedId();
    root_.clear(juce::dontSendNotification);
    root_.addItem("All", kAllItemId);
    for (std::int32_t pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        root_.addItem(noteLabel(pitchClass, std::nullopt, options), kFirstItemId + pitchClass);
    }
    root_.setSelectedId(selected == 0 ? kAllItemId : selected, juce::dontSendNotification);
    followSearchedChord();
}

void LibraryFilters::setCounts(const guitar::KnownCounts counts)
{
    if (counts != counts_)
    {
        counts_ = counts;
        repaint(countArea_);
    }
}

juce::String LibraryFilters::knownText() const
{
    if (counts_.open == 0 && counts_.movable == 0)
    {
        return "You haven't marked any shapes yet.";
    }
    return "You know " + countText(counts_.open, "open chord") + " and " + countText(counts_.movable, "movable shape") +
           ".";
}

void LibraryFilters::searchChanged()
{
    clear_.setVisible(search_.getText().isNotEmpty());
    filter_.search = search_.getText().toStdString();
    followSearchedChord();
    notify();
}

void LibraryFilters::followSearchedChord()
{
    const bool searchPicksChord = guitar::searchedChord(filter_.search, options_).has_value();
    root_.setEnabled(!searchPicksChord);
    setHint(root_, searchPicksChord ? kSearchedRootHint : kRootHint);
    chordType_.setEnabled(!searchPicksChord);
    setHint(chordType_, searchPicksChord ? kSearchedChordTypeHint : kChordTypeHint);
}

void LibraryFilters::clearSearch()
{
    search_.clear();
    searchChanged();
}

void LibraryFilters::rootChanged()
{
    const auto id = root_.getSelectedId();
    filter_.rootPitchClass = id >= kFirstItemId ? std::optional(id - kFirstItemId) : std::nullopt;
    notify();
}

void LibraryFilters::notify() const
{
    changed_(filter_);
}

std::int32_t LibraryFilters::headingHeight() const
{
    return juce::roundToInt(smallFont(*this).getHeight()) + Metrics::kGap;
}

void LibraryFilters::lookAndFeelChanged()
{
    search_.applyFontToAllText(textFont(*this));
    search_.setTextToShowWhenEmpty("Search chords and shapes", paletteOf(*this).dimText);
    resized();
}

void LibraryFilters::parentHierarchyChanged()
{
    lookAndFeelChanged();
}

void LibraryFilters::resized()
{
    auto area = getLocalBounds();
    auto searchRow = area.removeFromTop(Metrics::kControlHeight);
    search_.setBounds(searchRow);
    search_.setBorder({1, 1, 1, Metrics::kControlHeight});
    clear_.setBounds(searchRow.removeFromRight(Metrics::kControlHeight));

    const auto width = area.getWidth();
    headings_.clear();
    const auto placeUnderHeading = [&](const juce::String& heading, juce::Component& control, const std::int32_t height)
    {
        area.removeFromTop(Metrics::kGutter);
        headings_.emplace_back(heading, area.removeFromTop(headingHeight()));
        control.setBounds(area.removeFromTop(height));
    };
    placeUnderHeading("Show", show_, show_.heightFor(width));
    placeUnderHeading("Root", root_, Metrics::kControlHeight);
    placeUnderHeading("Chord type", chordType_, Metrics::kControlHeight);
    placeUnderHeading("Neck position", position_, position_.heightFor(width));
    placeUnderHeading("Known", known_, known_.heightFor(width));
    area.removeFromTop(Metrics::kGutter);
    countArea_ = area;
}

void LibraryFilters::paint(juce::Graphics& g)
{
    const auto& palette = paletteOf(*this);
    g.setColour(palette.dimText);
    g.setFont(smallFont(*this));
    for (const auto& [heading, area] : headings_)
    {
        g.drawText(heading, area, juce::Justification::centredLeft);
    }
    g.setFont(textFont(*this));
    g.drawFittedText(knownText(), countArea_, juce::Justification::topLeft, kCountLines, 1.0f);
}

} // namespace guitarcomposer::plugin
