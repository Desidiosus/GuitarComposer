// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/ScaleTab.h"

#include "engine/theory/Diatonic.h"
#include "engine/theory/Naming.h"
#include "engine/theory/Roman.h"
#include "plugin/PluginProcessor.h"
#include "plugin/lab/Voicing.h"

#include <ranges>

namespace guitarcomposer::plugin
{
namespace
{

const juce::StringArray kStackNames{"Triads",      "Sevenths", "Ninths", "Elevenths",
                                    "Thirteenths", "Sus2",     "Sus4"};

constexpr std::size_t kQualitiesShown = 60;
constexpr auto kNoneYet = "(none yet)";

std::string padded(const std::string& text, const int width)
{
    return juce::String(text).paddedRight(' ', width).toStdString();
}

std::string scaleSummary(const theory::Scale& key, const theory::DisplayOptions& options)
{
    const auto& type = key.type();
    const auto notes =
        joined(key.notes() | std::views::transform([&](const theory::Note& note)
                                                   { return theory::formatNote(note, options.accidentals); }),
               " ");
    const auto tags = joined(type.tags, ", ");

    std::string text = theory::formatNote(key.tonic(), options.accidentals) + " " + type.name + "\n\n";
    text += "Notes:        " + notes + "\n";
    text += "Brightness:   " + juce::String(type.brightness, 2).toStdString() + "\n";
    text += "Tags:         " + (tags.empty() ? std::string(kNoneYet) : tags) + "\n";
    text += "Description:  " + (type.description.empty() ? std::string(kNoneYet) : type.description) + "\n";
    text += "Heptatonic:   " + std::string(key.isHeptatonic() ? "yes" : "no") + "\n\n";
    return text;
}

std::string stackedChordLine(const int degree, const std::string& name, const theory::Chord& chord,
                             const theory::Scale& key, const theory::Catalogue& catalogue,
                             const theory::DisplayOptions& options)
{
    const auto numeral = theory::romanNumeral(chord, key, catalogue, options);
    return "  " + std::to_string(degree) + "  " + padded(name, 14) + padded(numeral.text, 10) +
           std::string(theory::functionNameText(numeral.function)) +
           (numeral.fellBack ? "  (relative to the major scale)" : "") + "\n";
}

std::string fittingQualities(const theory::Scale& key, const int degreeNumber,
                             const theory::Catalogue& catalogue, const theory::DisplayOptions& options)
{
    const auto fitting = theory::qualitiesFitting(key, degreeNumber, catalogue);
    const auto root = key.notes()[static_cast<std::size_t>(degreeNumber - 1)];
    const auto named = [&](const theory::ChordQuality* quality)
    { return theory::describeChord(theory::Chord(root, quality->formula), catalogue, options).text; };
    const auto names =
        joined(fitting | std::views::take(kQualitiesShown) | std::views::transform(named), ", ");

    return "Chord types on degree " + std::to_string(degreeNumber) + " (" + std::to_string(fitting.size()) +
           "):\n" + "  " + names + (fitting.size() > kQualitiesShown ? ", ..." : "") + "\n";
}

} // namespace

ScaleTab::ScaleTab(LabContext& labContext)
    : LabTab(labContext), keyPicker_(GuitarComposerProcessor::catalogue()),
      actions_(labContext, [this] { return currentClip(); })
{
    stack_.addItem("Scale notes", kScaleNotesStack);
    for (int index = 0; index < kStackNames.size(); ++index)
    {
        stack_.addItem(kStackNames[index], index + 1);
    }

    keyPicker_.onChange = [this]
    {
        showDegrees(degree_.getSelectedId());
        selectionChanged();
    };
    stack_.onChange = [this] { selectionChanged(); };
    degree_.onChange = [this] { selectionChanged(); };

    makeReadout(details_);

    for (auto* component :
         std::initializer_list<Component*>{&keyPicker_, &stack_, &degree_, &actions_, &details_})
    {
        addAndMakeVisible(component);
    }
    refresh();
}

void ScaleTab::refresh()
{
    keyPicker_.select(labProperty(ids::kScaleTonic), labProperty(ids::kScaleId).toString().toStdString());
    stack_.setSelectedId(labProperty(ids::kScaleStack), juce::dontSendNotification);
    showDegrees(labProperty(ids::kScaleDegree));
    update();
}

void ScaleTab::showDegrees(const int wanted)
{
    degree_.clear(juce::dontSendNotification);
    const auto key = keyPicker_.key();
    if (!key)
    {
        return;
    }
    for (int number = 1; number <= static_cast<int>(key->size()); ++number)
    {
        degree_.addItem("Chord types on degree " + juce::String(number), number);
    }
    degree_.setSelectedId(scaleDegreeWithin(key->size(), wanted), juce::dontSendNotification);
}

void ScaleTab::selectionChanged()
{
    storeLab({{ids::kScaleTonic, keyPicker_.tonicPitchClass()},
              {ids::kScaleId, juce::String(keyPicker_.scaleId())},
              {ids::kScaleStack, stack_.getSelectedId()},
              {ids::kScaleDegree, degree_.getSelectedId()}});
    update();
}

void ScaleTab::update()
{
    const auto key = keyPicker_.key();
    const auto& loaded = GuitarComposerProcessor::catalogue();
    if (!key || !loaded)
    {
        cancelAnalysis();
        chordsToPlay_.clear();
        details_.setText("The scale catalogue failed to load.", false);
        return;
    }

    const int stackId = stack_.getSelectedId();
    const auto stackIndex = stackId == kScaleNotesStack ? std::nullopt : std::optional(stackId - 1);
    runAnalysis<Analysis>([key = *key, stackIndex, degreeNumber = degree_.getSelectedId(),
                           &catalogue = *loaded, options = context_.processor.displayOptions(),
                           setup = context_.processor.guitarSetup()]
                          { return analyse(key, stackIndex, degreeNumber, catalogue, options, setup); },
                          [this](Analysis analysis)
                          {
                              chordsToPlay_ = std::move(analysis.chords);
                              beatsPerChord_ = analysis.beatsPerChord;
                              clipName_ = analysis.clipName;
                              details_.setText(juce::String(analysis.text), false);
                          });
}

ScaleTab::Analysis ScaleTab::analyse(const theory::Scale& key, std::optional<int> stackIndex,
                                     const int degreeNumber, const theory::Catalogue& catalogue,
                                     const theory::DisplayOptions& options, const GuitarSetup& setup)
{
    Analysis analysis;
    std::string text = scaleSummary(key, options);

    if (stackIndex)
    {
        text += kStackNames[*stackIndex].toStdString() + ":\n";
        std::vector<theory::Chord> chords;
        std::vector<std::string> names;
        for (const auto& [degree, chord] :
             theory::diatonicChords(key, static_cast<theory::Stack>(*stackIndex)))
        {
            names.push_back(theory::describeChord(chord, catalogue, options).text);
            text += stackedChordLine(degree, names.back(), chord, key, catalogue, options);
            chords.push_back(chord);
        }
        auto [notes, unplaced] = voiceChords(chords, catalogue, setup);
        analysis.chords = std::move(notes);
        text += noPositionLine("", names, unplaced) + '\n';
    }
    else
    {
        analysis.chords = scaleRun(key);
        analysis.beatsPerChord = 0.5;
    }

    text += fittingQualities(key, degreeNumber, catalogue, options);
    analysis.clipName = juce::String(theory::formatNote(key.tonic()) + " " + key.type().name + " " +
                                     (stackIndex ? kStackNames[*stackIndex].toStdString() : "scale"));
    analysis.text = text;
    return analysis;
}

std::optional<MidiClip> ScaleTab::currentClip() const
{
    if (chordsToPlay_.empty())
    {
        return std::nullopt;
    }
    return MidiClip{.name = clipName_, .chords = chordsToPlay_, .beatsPerChord = beatsPerChord_};
}

void ScaleTab::resized()
{
    auto area = getLocalBounds().reduced(10);
    auto row = area.removeFromTop(28);
    keyPicker_.setBounds(row.removeFromLeft(380));
    row.removeFromLeft(8);
    stack_.setBounds(row.removeFromLeft(140));
    row.removeFromLeft(8);
    degree_.setBounds(row.removeFromLeft(200));
    area.removeFromTop(8);
    actions_.setBounds(area.removeFromTop(32));
    area.removeFromTop(8);
    details_.setBounds(area);
}

} // namespace guitarcomposer::plugin
