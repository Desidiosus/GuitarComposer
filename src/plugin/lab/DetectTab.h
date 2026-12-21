// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "plugin/lab/LabTab.h"
#include "plugin/lab/ResultActions.h"
#include "plugin/lab/ScaleList.h"
#include "plugin/midi/MidiClip.h"
#include "plugin/midi/MidiFileImport.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class DetectTab final : public LabTab, public juce::FileDragAndDropTarget
{
  public:
    explicit DetectTab(LabContext& labContext);

    void resized() override;
    void refresh() override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, std::int32_t x, std::int32_t y) override;

  private:
    struct Loaded
    {
        juce::String fileName;
        MidiFileResult result;
    };

    struct Request
    {
        std::shared_ptr<const MidiFileContents> contents;
        std::optional<std::size_t> track;
        theory::DisplayOptions options;
        guitar::VoicingSetup setup;

        bool operator==(const Request&) const = default;
    };

    struct Analysis
    {
        std::string chordsText;
        std::vector<ScaleList::Row> rows;
        MidiClip clip;
    };

    static Analysis analyse(const Request& request, const theory::Catalogue& catalogue);
    void chooseFile();
    void load(const juce::File& file);
    void showLoaded(Loaded loaded);
    void detect(Request request, ScaleList::Selection selection);
    void show(Analysis analysis, ScaleList::Selection selection);
    void showProblem(const juce::String& message);
    void clearResults(const juce::String& message);
    [[nodiscard]] std::optional<std::size_t> chosenTrack() const;
    [[nodiscard]] Request currentRequest() const;
    [[nodiscard]] std::optional<MidiClip> currentClip() const;

    juce::TextButton openButton_{"Open MIDI file..."};
    juce::Label fileLabel_;
    juce::ComboBox trackBox_;
    ResultActions actions_;
    juce::TextEditor chordsOutput_;
    ScaleList scaleList_;
    std::unique_ptr<juce::FileChooser> chooser_;
    LatestRequest loads_;
    LatestRequest detections_;
    juce::String fileName_;
    std::shared_ptr<const MidiFileContents> contents_;
    std::optional<Request> lastRequest_;
    MidiClip clip_;
};

} // namespace guitarcomposer::plugin
