// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/DetectTab.h"

#include "engine/analysis/ChordGrouping.h"
#include "engine/analysis/Meter.h"
#include "engine/guitar/Voicing.h"
#include "plugin/EmbeddedData.h"
#include "plugin/PluginProcessor.h"
#include "plugin/lab/Voicing.h"

#include <cmath>
#include <format>
#include <ranges>
#include <utility>

namespace guitarcomposer::plugin
{
namespace
{

constexpr auto kMidiExtensions = "mid;midi";
constexpr auto kMidiPatterns = "*.mid;*.midi";
constexpr auto kEmptyText = "Open a MIDI file or drop one here.";
constexpr int kAllTracksId = 1;
constexpr int kFirstTrackId = kAllTracksId + 1;
constexpr int kHundredths = 100;
constexpr int kPositionWidth = 11;
constexpr int kLengthWidth = 9;
// Rounding would print a beat just short of the next one as that beat's start, such as 1.5.00 in 4/4.
constexpr double kHundredthsNudge = 1e-6;

std::string positionText(const analysis::BarPosition position)
{
    const auto hundredths =
        static_cast<long long>(std::floor(position.beatInBar * kHundredths + kHundredthsNudge));
    return std::format("{}.{}.{:02}", position.bar, hundredths / kHundredths, hundredths % kHundredths);
}

std::string beatsText(const double beats)
{
    auto text = std::format("{:.2f}", beats);
    text.erase(text.find_last_not_of('0') + 1);
    if (text.back() == '.')
    {
        text.pop_back();
    }
    return text;
}

std::string chordLines(const std::vector<analysis::DetectedChord>& chords, const analysis::Meter& meter,
                       const std::vector<std::size_t>& unplaced)
{
    std::string text = padded("Start", kPositionWidth) + padded("Beats", kLengthWidth) + "Chord\n";
    std::vector<std::string> names;
    for (const auto& [start, length, name] : chords)
    {
        names.push_back(name.text);
        text += padded(positionText(analysis::barPosition(meter, start)), kPositionWidth) +
                padded(beatsText(length), kLengthWidth) + name.text + "\n";
    }
    return text + "\n" + noPositionLine("", names, unplaced);
}

juce::String trackLabel(const MidiTrack& track)
{
    return track.name + " (" + countText(track.events.size(), "note") + ")";
}

} // namespace

DetectTab::DetectTab(LabContext& labContext)
    : LabTab(labContext), actions_(labContext, [this] { return currentClip(); }), scaleList_(labContext)
{
    openButton_.onClick = [this] { chooseFile(); };
    trackBox_.setTextWhenNothingSelected("No file");
    trackBox_.onChange = [this] { detect(currentRequest(), ScaleList::Selection::Top); };
    makeReadout(chordsOutput_);

    for (auto* component : std::initializer_list<Component*>{&openButton_, &fileLabel_, &trackBox_, &actions_,
                                                             &chordsOutput_, &scaleList_})
    {
        addAndMakeVisible(component);
    }
    clearResults(kEmptyText);
}

void DetectTab::refresh()
{
    if (contents_ == nullptr)
    {
        return;
    }
    if (auto request = currentRequest(); request != lastRequest_)
    {
        detect(std::move(request), ScaleList::Selection::Keep);
    }
}

bool DetectTab::isInterestedInFileDrag(const juce::StringArray&)
{
    return true;
}

void DetectTab::filesDropped(const juce::StringArray& files, int, int)
{
    if (const juce::File file(files[0]); files.size() == 1 && file.hasFileExtension(kMidiExtensions))
    {
        load(file);
    }
    else
    {
        showProblem("Only MIDI files are supported.");
    }
}

void DetectTab::chooseFile()
{
    chooser_ = std::make_unique<juce::FileChooser>(
        "Open MIDI file", juce::File::getSpecialLocation(juce::File::userHomeDirectory), kMidiPatterns);
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this](const juce::FileChooser& fileChooser)
                          {
                              if (const auto file = fileChooser.getResult(); file != juce::File())
                              {
                                  load(file);
                              }
                          });
}

void DetectTab::load(const juce::File& file)
{
    runAnalysis<Loaded>(
        loads_, [file]
        { return Loaded{.fileName = file.getFileNameWithoutExtension(), .result = readMidiFile(file)}; },
        [this](Loaded loaded) { showLoaded(std::move(loaded)); });
}

void DetectTab::showLoaded(Loaded loaded)
{
    if (!loaded.result.has_value())
    {
        showProblem(loaded.result.error());
        return;
    }
    contents_ = std::make_shared<const MidiFileContents>(std::move(*loaded.result));
    fileName_ = loaded.fileName;
    fileLabel_.setText(fileName_, juce::dontSendNotification);

    trackBox_.clear(juce::dontSendNotification);
    for (std::size_t index = 0; index < contents_->tracks.size(); ++index)
    {
        trackBox_.addItem(trackLabel(contents_->tracks[index]), kFirstTrackId + static_cast<int>(index));
    }
    if (contents_->tracks.size() > 1)
    {
        trackBox_.addItem("All tracks", kAllTracksId);
    }
    trackBox_.setSelectedId(kFirstTrackId + static_cast<int>(busiestTrack(*contents_)),
                            juce::dontSendNotification);
    trackBox_.setEnabled(true);
    detect(currentRequest(), ScaleList::Selection::Top);
}

std::optional<std::size_t> DetectTab::chosenTrack() const
{
    const int id = trackBox_.getSelectedId();
    return id >= kFirstTrackId ? std::optional(static_cast<std::size_t>(id - kFirstTrackId)) : std::nullopt;
}

DetectTab::Request DetectTab::currentRequest() const
{
    return {.contents = contents_,
            .track = chosenTrack(),
            .options = context_.processor.displayOptions(),
            .setup = labGuitarSetup(context_.processor)};
}

void DetectTab::detect(Request request, const ScaleList::Selection selection)
{
    lastRequest_ = std::move(request);
    runAnalysis<Analysis>(
        detections_,
        [request = *lastRequest_, &catalogue = embeddedCatalogue()] { return analyse(request, catalogue); },
        [this, selection](Analysis analysis) { show(std::move(analysis), selection); });
}

DetectTab::Analysis DetectTab::analyse(const Request& request, const theory::Catalogue& catalogue)
{
    const auto& contents = *request.contents;
    const auto events = request.track ? contents.tracks[*request.track].events : allTrackEvents(contents);
    auto [chords, scales] = analysis::detectChords(events, catalogue, request.options);

    auto [notes, unplaced] = guitar::voiceChords(
        chords | std::views::transform(&analysis::DetectedChord::name) |
            std::views::transform(&theory::ChordName::chord) | std::ranges::to<std::vector>(),
        catalogue, request.setup);
    return {.chordsText = chordLines(chords, contents.meter, unplaced),
            .rows = ScaleList::rowsFor(scales, request.options, true),
            .clip = {.name = {},
                     .chords = std::move(notes),
                     .spans = chords |
                              std::views::transform(
                                  [](const analysis::DetectedChord& chord)
                                  {
                                      return ClipSpan{.startBeats = chord.startBeats,
                                                      .lengthBeats = chord.lengthBeats};
                                  }) |
                              std::ranges::to<std::vector>()}};
}

void DetectTab::show(Analysis analysis, const ScaleList::Selection selection)
{
    clip_ = std::move(analysis.clip);
    clip_.name = fileName_ + " chords";
    chordsOutput_.setText(juce::String(analysis.chordsText), false);
    scaleList_.show(std::move(analysis.rows), selection, countText(clip_.chords.size(), "chord"));
}

void DetectTab::showProblem(const juce::String& message)
{
    if (contents_ == nullptr)
    {
        clearResults(message);
    }
    else
    {
        fileLabel_.setText(message + " Still showing " + fileName_ + ".", juce::dontSendNotification);
    }
}

void DetectTab::clearResults(const juce::String& message)
{
    loads_.cancel();
    detections_.cancel();
    contents_.reset();
    lastRequest_.reset();
    clip_ = {};
    fileLabel_.setText(message, juce::dontSendNotification);
    trackBox_.clear(juce::dontSendNotification);
    trackBox_.setEnabled(false);
    chordsOutput_.clear();
    scaleList_.show({}, ScaleList::Selection::Top, {});
}

std::optional<MidiClip> DetectTab::currentClip() const
{
    if (clip_.chords.empty())
    {
        return std::nullopt;
    }
    return clip_;
}

void DetectTab::resized()
{
    auto area = getLocalBounds().reduced(10);
    auto top = area.removeFromTop(28);
    openButton_.setBounds(top.removeFromLeft(150));
    top.removeFromLeft(8);
    trackBox_.setBounds(top.removeFromRight(300));
    top.removeFromRight(8);
    fileLabel_.setBounds(top);
    area.removeFromTop(8);
    actions_.setBounds(area.removeFromTop(32));
    area.removeFromTop(8);
    chordsOutput_.setBounds(area.removeFromTop(area.getHeight() / 3));
    area.removeFromTop(8);
    scaleList_.setBounds(area);
}

} // namespace guitarcomposer::plugin
