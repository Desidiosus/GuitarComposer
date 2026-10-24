// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/ScaleFinderTab.h"

#include "engine/theory/ChordParser.h"
#include "engine/theory/Constants.h"
#include "engine/theory/ScaleFinder.h"
#include "engine/theory/Spelling.h"
#include "plugin/PluginProcessor.h"
#include "plugin/lab/Voicing.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <ranges>
#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr int kAnyChoiceId = 1;
constexpr int kFirstValueId = kAnyChoiceId + 1;
constexpr int kNameWidth = 30;
constexpr int kFractionWidth = 7;
constexpr int kLabelWidth = 25;
constexpr int kVeryCommon = 7;
constexpr int kCommon = 5;
constexpr int kLessCommon = 3;
constexpr auto kDetectedKeyMark = " most likely key";

std::string readableName(const std::string& id)
{
    std::string name = id;
    std::ranges::replace(name, '-', ' ');
    if (!name.empty())
    {
        name.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(name.front())));
    }
    return name;
}

void fillAnyOrValues(juce::ComboBox& box, const juce::String& anyText, const std::vector<std::string>& values)
{
    box.addItem(anyText, kAnyChoiceId);
    int id = kFirstValueId;
    for (const auto& value : values)
    {
        box.addItem(juce::String(readableName(value)), id++);
    }
    box.setEnabled(!values.empty());
}

int rootId(const int root)
{
    return root == kAnyScaleRoot ? kAnyChoiceId : root + kFirstValueId;
}

std::optional<int> rootFrom(const int id)
{
    return id >= kFirstValueId ? std::optional(id - kFirstValueId) : std::nullopt;
}

void fillRoots(juce::ComboBox& box, const theory::Accidentals accidentals)
{
    box.clear(juce::dontSendNotification);
    box.addItem("Any root", kAnyChoiceId);
    for (int pitchClass = 0; pitchClass < theory::kSemitonesPerOctave; ++pitchClass)
    {
        box.addItem(tonicName(pitchClass, accidentals), rootId(pitchClass));
    }
}

std::string chosenValue(const juce::ComboBox& box, const std::vector<std::string>& values)
{
    const int index = box.getSelectedId() - kFirstValueId;
    return index >= 0 && std::cmp_less(index, values.size()) ? values[static_cast<std::size_t>(index)]
                                                             : std::string();
}

void selectValue(juce::ComboBox& box, const std::vector<std::string>& values, const std::string& value)
{
    const auto found = std::ranges::find(values, value);
    box.setSelectedId(found == values.end() ? kAnyChoiceId
                                            : kFirstValueId + static_cast<int>(found - values.begin()),
                      juce::dontSendNotification);
}

std::string wordAt(const std::string_view text, const std::size_t position)
{
    const auto before = text.rfind(' ', position);
    const auto start = before == std::string_view::npos ? 0 : before + 1;
    const auto end = std::min(text.find(' ', position), text.size());
    return std::string(text.substr(start, end - start));
}

std::string spelledIn(const theory::Scale& scale, const theory::PitchClassSet notes,
                      const theory::DisplayOptions& options)
{
    const int tonic = scale.tonic().pitchClass();
    const auto spelled = [&](const int interval)
    {
        return theory::formatNote(theory::spell(tonic + interval, {.key = scale}, options.spelling),
                                  options.accidentals);
    };
    const auto names = joined(notes.transposed(-tonic).pitchClasses() | std::views::transform(spelled), " ");
    return names.empty() ? "-" : names;
}

std::string fraction(const int part, const int whole)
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
           padded(noteMatchText(match), kFractionWidth) + "chords " +
           padded(chordMatchText(match), kFractionWidth);
}

std::string tonicChordsText(const theory::ScaleMatch& match)
{
    return std::to_string(match.tonicChords) + (match.firstChordIsTonic ? ", including the first chord" : "");
}

std::string usageText(const int commonness)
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
    const auto tags = joined(scale.type().tags, ", ");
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

class ScaleFinderTab::Rows final : public juce::ListBoxModel
{
  public:
    explicit Rows(ScaleFinderTab& owner) : tab_(owner) {}

    int getNumRows() override { return static_cast<int>(tab_.rows_.size()); }

    void paintListBoxItem(const int row, juce::Graphics& g, const int width, const int height,
                          const bool rowIsSelected) override
    {
        if (row >= 0 && row < getNumRows())
        {
            paintTextRow(g, tab_.rows_[static_cast<std::size_t>(row)].text, width, height, rowIsSelected);
        }
    }

    void selectedRowsChanged(int) override { tab_.showDetails(); }

    void listBoxItemClicked(const int row, const juce::MouseEvent&) override
    {
        if (row >= 0 && row < getNumRows())
        {
            tab_.audition(static_cast<std::size_t>(row));
        }
    }

  private:
    ScaleFinderTab& tab_;
};

ScaleFinderTab::ScaleFinderTab(LabContext& labContext)
    : LabTab(labContext), model_(std::make_unique<Rows>(*this)),
      families_(embeddedCatalogue().scaleFamilies()), moodTags_(embeddedCatalogue().moodTags())
{
    notesLabel_.setText("Notes the scale must contain", juce::dontSendNotification);
    chordsLabel_.setText("Chords", juce::dontSendNotification);
    for (auto* editor : {&notesInput_, &chordsInput_, &searchInput_})
    {
        editor->setFont(monospaceFont());
        editor->onTextChange = [this] { inputsChanged(); };
    }
    searchInput_.setTextToShowWhenEmpty("Search scale names", juce::Colours::grey);
    requireChords_.onClick = [this] { inputsChanged(); };

    fillAnyOrValues(familyBox_, "Any family", families_);
    fillAnyOrValues(moodBox_, "Any mood", moodTags_);
    for (auto* box : {&rootBox_, &familyBox_, &moodBox_})
    {
        box->onChange = [this] { inputsChanged(); };
    }

    useButton_.onClick = [this] { useSelectedScale(); };
    list_.setModel(model_.get());
    list_.setRowHeight(kTextRowHeight);
    makeReadout(details_);

    for (auto* component : std::initializer_list<Component*>{
             &notesLabel_, &notesInput_, &chordsLabel_, &chordsInput_, &requireChords_, &rootBox_,
             &familyBox_, &moodBox_, &searchInput_, &summary_, &useButton_, &list_, &details_})
    {
        addAndMakeVisible(component);
    }
    refresh();
}

ScaleFinderTab::~ScaleFinderTab()
{
    list_.setModel(nullptr);
}

void ScaleFinderTab::refresh()
{
    notesInput_.setText(labProperty(ids::kScaleFinderNotes).toString(), juce::dontSendNotification);
    chordsInput_.setText(labProperty(ids::kScaleFinderChords).toString(), juce::dontSendNotification);
    requireChords_.setToggleState(labProperty(ids::kScaleFinderRequireChords), juce::dontSendNotification);
    fillRoots(rootBox_, context_.processor.displayOptions().accidentals);
    rootBox_.setSelectedId(rootId(labProperty(ids::kScaleFinderRoot)), juce::dontSendNotification);
    selectValue(familyBox_, families_, labProperty(ids::kScaleFinderFamily).toString().toStdString());
    selectValue(moodBox_, moodTags_, labProperty(ids::kScaleFinderMoodTag).toString().toStdString());
    searchInput_.setText(labProperty(ids::kScaleFinderSearch).toString(), juce::dontSendNotification);
    auto request = currentRequest();
    if (request != lastRequest_ || context_.processor.displayOptions() != lastOptions_)
    {
        update(std::move(request), Selection::Keep);
    }
}

ScaleFinderTab::Request ScaleFinderTab::currentRequest() const
{
    return {.notesText = notesInput_.getText().toStdString(),
            .chordsText = chordsInput_.getText().toStdString(),
            .requireChords = requireChords_.getToggleState(),
            .filters = {.root = rootFrom(rootBox_.getSelectedId()),
                        .family = chosenValue(familyBox_, families_),
                        .moodTag = chosenValue(moodBox_, moodTags_),
                        .nameSearch = searchInput_.getText().toStdString()}};
}

void ScaleFinderTab::inputsChanged()
{
    auto request = currentRequest();
    const auto& filters = request.filters;
    storeLab({{ids::kScaleFinderNotes, juce::String(request.notesText)},
              {ids::kScaleFinderChords, juce::String(request.chordsText)},
              {ids::kScaleFinderRequireChords, request.requireChords},
              {ids::kScaleFinderRoot, filters.root.value_or(kAnyScaleRoot)},
              {ids::kScaleFinderFamily, juce::String(filters.family)},
              {ids::kScaleFinderMoodTag, juce::String(filters.moodTag)},
              {ids::kScaleFinderSearch, juce::String(filters.nameSearch)}});
    update(std::move(request), Selection::Top);
}

void ScaleFinderTab::update(Request request, const Selection selection)
{
    lastRequest_ = request;
    lastOptions_ = context_.processor.displayOptions();
    runAnalysis<Analysis>([request = std::move(request), &catalogue = embeddedCatalogue(),
                           options = context_.processor.displayOptions()]
                          { return analyse(request, catalogue, options); },
                          [this, selection](Analysis analysis) { show(std::move(analysis), selection); });
}

ScaleFinderTab::Analysis ScaleFinderTab::analyse(const Request& request, const theory::Catalogue& catalogue,
                                                 const theory::DisplayOptions& options)
{
    const auto notes = theory::parseNoteSet(request.notesText);
    if (!notes)
    {
        return {.error = wordErrorText(wordAt(request.notesText, notes.error().position), notes.error()),
                .rows = {}};
    }
    const auto chords = theory::parseChordSequence(request.chordsText);
    if (!chords)
    {
        return {.error = sequenceErrorText(chords.error()), .rows = {}};
    }

    theory::ScaleQuery query{.material = {.notes = *notes, .chords = *chords}, .filters = request.filters};
    query.filters.requiredNotes = *notes;
    if (request.requireChords)
    {
        query.filters.requiredChords = *chords;
    }

    auto matches = theory::findScales(query, catalogue);
    Analysis analysis;
    analysis.rows.reserve(matches.size());
    for (auto& match : matches)
    {
        analysis.rows.push_back({.text = juce::String(rowText(match, options)), .match = std::move(match)});
    }
    if (!analysis.rows.empty() && (!notes->empty() || !chords->empty()))
    {
        analysis.rows.front().text += kDetectedKeyMark;
    }
    return analysis;
}

void ScaleFinderTab::show(Analysis analysis, const Selection selection)
{
    const auto previous = selection == Selection::Keep ? selectedScale() : std::nullopt;
    rows_ = std::move(analysis.rows);
    list_.updateContent();

    summary_.setText(analysis.error.empty()
                         ? juce::String(rows_.size()) + (rows_.size() == 1 ? " scale" : " scales")
                         : juce::String(analysis.error),
                     juce::dontSendNotification);
    const auto kept = previous.and_then([this](const theory::Scale& scale) { return rowOf(scale); });
    const int row = rows_.empty() ? -1 : static_cast<int>(kept.value_or(0));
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

std::optional<std::size_t> ScaleFinderTab::rowOf(const theory::Scale& scale) const
{
    const auto found = std::ranges::find_if(rows_, [&](const Row& row) { return row.match.scale == scale; });
    if (found == rows_.end())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - rows_.begin());
}

std::optional<theory::Scale> ScaleFinderTab::selectedScale() const
{
    return selectedRow().transform([this](const std::size_t row) { return rows_[row].match.scale; });
}

std::optional<std::size_t> ScaleFinderTab::selectedRow() const
{
    const int row = list_.getSelectedRow();
    if (row < 0 || static_cast<std::size_t>(row) >= rows_.size())
    {
        return std::nullopt;
    }
    return static_cast<std::size_t>(row);
}

void ScaleFinderTab::showDetails()
{
    const auto row = selectedRow();
    details_.setText(row ? juce::String(detailsText(rows_[*row].match, context_.processor.displayOptions()))
                         : juce::String(),
                     false);
    useButton_.setEnabled(row.has_value());
}

void ScaleFinderTab::audition(const std::size_t row) const
{
    const auto& scale = rows_[row].match.scale;
    context_.audition(MidiClip{
        .name = juce::String(theory::formatKey(scale, context_.processor.displayOptions().accidentals)),
        .chords = scaleRun(scale),
        .beatsPerChord = kBeatsPerScaleNote});
}

void ScaleFinderTab::useSelectedScale() const
{
    const auto row = selectedRow();
    if (!row)
    {
        return;
    }
    const auto& scale = rows_[*row].match.scale;
    const juce::String scaleId(scale.type().id);
    storeLab({{ids::kScaleTonic, scale.tonic().pitchClass()},
              {ids::kScaleId, scaleId},
              {ids::kRomanTonic, scale.tonic().pitchClass()},
              {ids::kRomanScale, scaleId}});
    context_.processor.sendSynchronousChangeMessage();
}

void ScaleFinderTab::resized()
{
    auto area = getLocalBounds().reduced(10);
    notesLabel_.setBounds(area.removeFromTop(20));
    notesInput_.setBounds(area.removeFromTop(28));
    area.removeFromTop(4);
    chordsLabel_.setBounds(area.removeFromTop(20));
    auto chordsRow = area.removeFromTop(28);
    requireChords_.setBounds(chordsRow.removeFromRight(260));
    chordsRow.removeFromRight(8);
    chordsInput_.setBounds(chordsRow);
    area.removeFromTop(8);

    auto filters = area.removeFromTop(28);
    rootBox_.setBounds(filters.removeFromLeft(110));
    filters.removeFromLeft(8);
    familyBox_.setBounds(filters.removeFromLeft(180));
    filters.removeFromLeft(8);
    moodBox_.setBounds(filters.removeFromLeft(140));
    filters.removeFromLeft(8);
    searchInput_.setBounds(filters.removeFromLeft(220));
    area.removeFromTop(8);

    auto actions = area.removeFromTop(28);
    useButton_.setBounds(actions.removeFromRight(140));
    summary_.setBounds(actions);
    area.removeFromTop(8);

    details_.setBounds(area.removeFromRight(area.getWidth() / 3));
    area.removeFromRight(8);
    list_.setBounds(area);
}

} // namespace guitarcomposer::plugin
