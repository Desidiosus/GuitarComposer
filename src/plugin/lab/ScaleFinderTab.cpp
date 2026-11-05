// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/ScaleFinderTab.h"

#include "engine/theory/ChordParser.h"
#include "engine/theory/Constants.h"
#include "engine/theory/ScaleFinder.h"
#include "plugin/EmbeddedData.h"
#include "plugin/PluginProcessor.h"

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr int kAnyChoiceId = 1;
constexpr int kFirstValueId = kAnyChoiceId + 1;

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

} // namespace

ScaleFinderTab::ScaleFinderTab(LabContext& labContext)
    : LabTab(labContext), scaleList_(labContext), families_(embeddedCatalogue().scaleFamilies()),
      moodTags_(embeddedCatalogue().moodTags())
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

    for (auto* component : std::initializer_list<Component*>{
             &notesLabel_, &notesInput_, &chordsLabel_, &chordsInput_, &requireChords_, &rootBox_,
             &familyBox_, &moodBox_, &searchInput_, &scaleList_})
    {
        addAndMakeVisible(component);
    }
    refresh();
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
    if (auto request = currentRequest();
        request != lastRequest_ || context_.processor.displayOptions() != lastOptions_)
    {
        update(std::move(request), ScaleList::Selection::Keep);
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
    update(std::move(request), ScaleList::Selection::Top);
}

void ScaleFinderTab::update(Request request, const ScaleList::Selection selection)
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

    return {.error = {},
            .rows = ScaleList::rowsFor(theory::findScales(query, catalogue), options,
                                       !notes->empty() || !chords->empty())};
}

void ScaleFinderTab::show(Analysis analysis, const ScaleList::Selection selection)
{
    const auto count = analysis.rows.size();
    scaleList_.show(std::move(analysis.rows), selection,
                    analysis.error.empty() ? countText(count, "scale") : juce::String(analysis.error));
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
    scaleList_.setBounds(area);
}

} // namespace guitarcomposer::plugin
