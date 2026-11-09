// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/ScaleList.h"

#include "engine/theory/Spelling.h"
#include "plugin/PluginProcessor.h"
#include "plugin/lab/Voicing.h"

#include <algorithm>
#include <cstdint>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::int32_t kNameWidth = 30;
constexpr std::int32_t kFractionWidth = 7;
constexpr std::int32_t kLabelWidth = 25;
constexpr std::int32_t kVeryCommon = 7;
constexpr std::int32_t kCommon = 5;
constexpr std::int32_t kLessCommon = 3;
constexpr auto kDetectedKeyMark = " most likely key";

std::string spelledIn(const theory::Scale& scale, const theory::PitchClassSet notes,
                      const theory::DisplayOptions& options)
{
    const std::int32_t tonic = scale.tonic().pitchClass();
    const auto spelled = [&](const std::int32_t interval)
    {
        return theory::formatNote(theory::spell(tonic + interval, {.key = scale}, options.spelling),
                                  options.accidentals);
    };
    const auto names = text::joined(notes.transposed(-tonic).pitchClasses() | std::views::transform(spelled), " ");
    return names.empty() ? "-" : names;
}

std::string fraction(const std::int32_t part, const std::int32_t whole)
{
    return whole == 0 ? "-" : std::to_string(part) + "/" + std::to_string(whole);
}

std::string noteMatchText(const theory::ScaleMatch& match)
{
    return fraction(match.matchedNotes.size(), match.matchedNotes.size() + match.otherNotes.size());
}

std::string chordMatchText(const theory::ScaleMatch& match)
{
    return fraction(match.fittingChords, match.evaluatedChords);
}

std::string rowText(const theory::ScaleMatch& match, const theory::DisplayOptions& options)
{
    return padded(theory::formatKey(match.scale, options.accidentals), kNameWidth) + "notes " +
           padded(noteMatchText(match), kFractionWidth) + "chords " + padded(chordMatchText(match), kFractionWidth);
}

std::string tonicChordsText(const theory::ScaleMatch& match)
{
    return std::to_string(match.tonicChords) + (match.firstChordIsTonic ? ", including the first chord" : "");
}

std::string usageText(const std::int32_t commonness)
{
    if (commonness >= kVeryCommon)
    {
        return "Very common";
    }
    if (commonness >= kCommon)
    {
        return "Common";
    }
    if (commonness >= kLessCommon)
    {
        return "Less common";
    }
    return "Rare";
}

std::string detailsText(const theory::ScaleMatch& match, const theory::DisplayOptions& options)
{
    const auto& scale = match.scale;
    const auto tags = text::joined(scale.type().tags, ", ");
    const std::vector<std::pair<std::string, std::string>> lines{
        {"Scale", scaleNoteNames(scale, options.accidentals)},
        {"Your notes in the scale", spelledIn(scale, match.matchedNotes, options)},
        {"Your notes outside it", spelledIn(scale, match.otherNotes, options)},
        {"Note match", noteMatchText(match)},
        {"Chord match", chordMatchText(match)},
        {"Tonic note", yesOrNo(match.hasTonicNote)},
        {"Tonic chords", tonicChordsText(match)},
        {"Dominant note", yesOrNo(match.hasDominantNote)},
        {"Dominant chords", std::to_string(match.dominantChords)},
        {"Usage", usageText(scale.type().commonness)},
        {"Family", readableName(scale.type().family)},
        {"Tags", tags.empty() ? "-" : tags}};

    std::string text = theory::formatKey(scale, options.accidentals) + "\n\n";
    for (const auto& [label, value] : lines)
    {
        text += padded(label + ":", kLabelWidth).append(value + "\n");
    }
    return text;
}

} // namespace

class ScaleList::Model final : public juce::ListBoxModel
{
  public:
    explicit Model(ScaleList& owner) : scaleList_(owner) {}

    std::int32_t getNumRows() override { return static_cast<std::int32_t>(scaleList_.rows_.size()); }

    void paintListBoxItem(const std::int32_t row, juce::Graphics& g, const std::int32_t width,
                          const std::int32_t height, const bool rowIsSelected) override
    {
        if (row >= 0 && row < getNumRows())
        {
            paintTextRow(g, scaleList_.rows_[static_cast<std::size_t>(row)].text, width, height, rowIsSelected);
        }
    }

    void selectedRowsChanged(std::int32_t) override { scaleList_.showDetails(); }

    void listBoxItemClicked(const std::int32_t row, const juce::MouseEvent&) override
    {
        if (row >= 0 && row < getNumRows())
        {
            scaleList_.audition(static_cast<std::size_t>(row));
        }
    }

  private:
    ScaleList& scaleList_;
};

ScaleList::ScaleList(LabContext& labContext) : context_(labContext), model_(std::make_unique<Model>(*this))
{
    useButton_.onClick = [this] { useSelectedScale(); };
    list_.setModel(model_.get());
    list_.setRowHeight(kTextRowHeight);
    makeReadout(details_);
    for (auto* component : std::initializer_list<Component*>{&summary_, &useButton_, &list_, &details_})
    {
        addAndMakeVisible(component);
    }
    showDetails();
}

ScaleList::~ScaleList()
{
    list_.setModel(nullptr);
}

std::vector<ScaleList::Row> ScaleList::rowsFor(const std::vector<theory::ScaleMatch>& matches,
                                               const theory::DisplayOptions& options, const bool markDetectedKey)
{
    std::vector<Row> rows;
    rows.reserve(matches.size());
    for (auto& match : matches)
    {
        rows.push_back({.text = juce::String(rowText(match, options)), .match = match});
    }
    if (markDetectedKey && !rows.empty())
    {
        rows.front().text += kDetectedKeyMark;
    }
    return rows;
}

void ScaleList::show(std::vector<Row> newRows, const Selection selection, const juce::String& summaryText)
{
    const auto previous = selection == Selection::Keep ? selectedScale() : std::nullopt;
    rows_ = std::move(newRows);
    list_.updateContent();
    summary_.setText(summaryText, juce::dontSendNotification);

    const auto kept = previous.and_then([this](const theory::Scale& scale) { return rowOf(scale); });
    const std::int32_t row = rows_.empty() ? -1 : static_cast<std::int32_t>(kept.value_or(0));
    list_.repaint();
    if (row == list_.getSelectedRow())
    {
        showDetails();
    }
    else if (row < 0)
    {
        list_.deselectAllRows();
    }
    else
    {
        list_.selectRow(row);
    }
}

std::optional<std::size_t> ScaleList::rowOf(const theory::Scale& scale) const
{
    const auto found = std::ranges::find_if(rows_, [&](const Row& row) { return row.match.scale == scale; });
    if (found == rows_.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - rows_.begin());
}

std::optional<theory::Scale> ScaleList::selectedScale() const
{
    return selectedRow().transform([this](const std::size_t row) { return rows_[row].match.scale; });
}

std::optional<std::size_t> ScaleList::selectedRow() const
{
    const std::int32_t row = list_.getSelectedRow();
    if (row < 0 || static_cast<std::size_t>(row) >= rows_.size())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(row);
}

void ScaleList::showDetails()
{
    const auto row = selectedRow();
    details_.setText(row ? juce::String(detailsText(rows_[*row].match, context_.processor.displayOptions()))
                         : juce::String(),
                     false);
    useButton_.setEnabled(row.has_value());
}

void ScaleList::audition(const std::size_t row) const
{
    const auto& scale = rows_[row].match.scale;
    context_.audition(
        MidiClip{.name = juce::String(theory::formatKey(scale, context_.processor.displayOptions().accidentals)),
                 .chords = scaleRun(scale),
                 .beatsPerChord = kBeatsPerScaleNote});
}

void ScaleList::useSelectedScale() const
{
    const auto scale = selectedScale();
    if (!scale)
    {
        return;
    }
    const juce::String scaleId(scale->type().id);
    storeLab(context_, {{ids::kScaleTonic, scale->tonic().pitchClass()},
                        {ids::kScaleId, scaleId},
                        {ids::kRomanTonic, scale->tonic().pitchClass()},
                        {ids::kRomanScale, scaleId}});
    context_.processor.sendSynchronousChangeMessage();
}

void ScaleList::resized()
{
    auto area = getLocalBounds();
    auto actions = area.removeFromTop(28);
    useButton_.setBounds(actions.removeFromRight(140));
    summary_.setBounds(actions);
    area.removeFromTop(8);

    details_.setBounds(area.removeFromRight(area.getWidth() / 3));
    area.removeFromRight(8);
    list_.setBounds(area);
}

} // namespace guitarcomposer::plugin
