// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/TransformTab.h"

#include "engine/theory/Transposition.h"
#include "engine/theory/chords/ChordParser.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/harmony/Roman.h"
#include "plugin/EmbeddedData.h"
#include "plugin/PluginProcessor.h"
#include "plugin/lab/Voicing.h"

#include <cstdint>
#include <expected>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::int32_t kSemitoneIdOffset = kMaxTransposeSemitones + 1;

constexpr Names<TransformOperation, 4> kOperationLabels{{{TransformOperation::Transpose, "Transpose"},
                                                         {TransformOperation::ChangeKey, "Change key"},
                                                         {TransformOperation::RelabelKey, "Relabel key"},
                                                         {TransformOperation::MapToScale, "Map to scale"}}};

std::string signedSemitones(const std::int32_t semitones)
{
    return (semitones > 0 ? "+" : "") + std::to_string(semitones);
}

std::string mappingErrorText(const theory::MappingError error, const theory::Scale& key, const theory::Scale& targetKey,
                             const theory::Accidentals accidentals)
{
    const auto keys = theory::formatKey(key, accidentals) + " to " + theory::formatKey(targetKey, accidentals);
    switch (error)
    {
    case theory::MappingError::ScaleSizesDiffer:
        return "Can't map " + keys + ". The scales have different numbers of notes.";
    case theory::MappingError::ChordTonesMerge:
        break;
    }
    return "Can't map " + keys + ". Two notes of a chord would become the same note.";
}

} // namespace

TransformTab::TransformTab(LabContext& labContext)
    : LabTab(labContext), keyPicker_(embeddedCatalogue()), targetPicker_(embeddedCatalogue()),
      actions_(labContext, [this] { return currentClip(); })
{
    chordsLabel_.setText("Chords", juce::dontSendNotification);
    chordsInput_.setFont(monospaceFont());
    chordsInput_.onTextChange = [this] { inputsChanged(); };

    fillChoices(operationBox_, kOperationLabels);
    for (std::int32_t value = -kMaxTransposeSemitones; value <= kMaxTransposeSemitones; ++value)
    {
        semitonesBox_.addItem(signedSemitones(value) + " st", value + kSemitoneIdOffset);
    }
    operationBox_.setTooltip("Change key moves the chords as they are. Map to scale turns them into the "
                             "new scale's chords.");
    toLabel_.setText("to", juce::dontSendNotification);
    toLabel_.setJustificationType(juce::Justification::centred);
    semitonesBox_.setTooltip("How many semitones to move the chords");
    for (auto* box : {&operationBox_, &semitonesBox_})
    {
        box->onChange = [this] { inputsChanged(); };
    }
    for (auto* picker : {&keyPicker_, &targetPicker_})
    {
        picker->onChange = [this] { inputsChanged(); };
    }

    makeReadout(output_);

    for (auto* component :
         std::initializer_list<Component*>{&keyPicker_, &chordsLabel_, &chordsInput_, &operationBox_, &semitonesBox_,
                                           &toLabel_, &targetPicker_, &actions_, &output_})
    {
        addAndMakeVisible(component);
    }
    refresh();
}

void TransformTab::refresh()
{
    for (auto* picker : {&keyPicker_, &targetPicker_})
    {
        picker->showAccidentals(context_.processor.displayOptions().accidentals);
    }
    keyPicker_.select(labProperty(ids::kTransformTonic), labProperty(ids::kTransformScale).toString().toStdString());
    targetPicker_.select(labProperty(ids::kTransformTargetTonic),
                         labProperty(ids::kTransformTargetScale).toString().toStdString());
    chordsInput_.setText(labProperty(ids::kTransformChords).toString(), juce::dontSendNotification);
    showChoice(operationBox_, kOperationLabels,
               findChoice(labProperty(ids::kTransformOperation), kTransformOperations)
                   .value_or(TransformOperation::Transpose));
    semitonesBox_.setSelectedId(static_cast<std::int32_t>(labProperty(ids::kTransformSemitones)) + kSemitoneIdOffset,
                                juce::dontSendNotification);
    showRelevantControls();
    update();
}

TransformOperation TransformTab::operation() const
{
    return chosen(operationBox_, kOperationLabels, TransformOperation::Transpose);
}

std::int32_t TransformTab::semitones() const
{
    return semitonesBox_.getSelectedId() - kSemitoneIdOffset;
}

void TransformTab::inputsChanged()
{
    storeLab({{ids::kTransformTonic, keyPicker_.tonicPitchClass()},
              {ids::kTransformScale, juce::String(keyPicker_.scaleId())},
              {ids::kTransformChords, chordsInput_.getText()},
              {ids::kTransformOperation, choiceName(kTransformOperations, operation())},
              {ids::kTransformSemitones, semitones()},
              {ids::kTransformTargetTonic, targetPicker_.tonicPitchClass()},
              {ids::kTransformTargetScale, juce::String(targetPicker_.scaleId())}});
    showRelevantControls();
    update();
}

void TransformTab::showRelevantControls()
{
    const bool transposing = operation() == TransformOperation::Transpose;
    semitonesBox_.setEnabled(transposing);
    targetPicker_.setEnabled(!transposing);
}

void TransformTab::update()
{
    const Request request{.key = keyPicker_.key(),
                          .targetKey = targetPicker_.key(),
                          .chordsText = chordsInput_.getText().toStdString(),
                          .operation = operation(),
                          .semitones = semitones()};
    runAnalysis<Analysis>([request, &catalogue = embeddedCatalogue(), options = context_.processor.displayOptions(),
                           setup = labGuitarSetup(context_.processor)]
                          { return analyse(request, catalogue, options, setup); },
                          [this](Analysis analysis)
                          {
                              chordsToPlay_ = std::move(analysis.chords);
                              output_.setText(juce::String(analysis.text), false);
                          });
}

TransformTab::Analysis TransformTab::analyse(const Request& request, const theory::Catalogue& catalogue,
                                             const theory::DisplayOptions& options, const guitar::VoicingSetup& setup)
{
    const auto chords = theory::parseChordSequence(request.chordsText);
    if (!chords)
    {
        return {.text = sequenceErrorText(chords.error()), .chords = {}};
    }

    const auto result = transformed(*chords, request, options.accidentals);
    if (!result)
    {
        return {.text = result.error(), .chords = {}};
    }

    std::vector<std::string> names;
    std::string text = "Key: " + theory::formatKey(result->key, options.accidentals) + "\n\n";
    for (const auto& chord : result->chords)
    {
        names.push_back(theory::describeChord(chord, catalogue, options).text);
        text += "  " + padded(names.back(), 12) + theory::romanNumeral(chord, result->key, catalogue, options).text() +
                "\n";
    }
    auto [notes, unplaced] = guitar::voiceChords(result->chords, catalogue, setup);
    return {.text = text + noPositionLine("  ", names, unplaced), .chords = std::move(notes)};
}

std::expected<theory::Progression, std::string> TransformTab::transformed(const std::vector<theory::Chord>& chords,
                                                                          const Request& request,
                                                                          const theory::Accidentals accidentals)
{
    switch (request.operation)
    {
    case TransformOperation::Transpose:
        return theory::transpose(chords, request.key, request.semitones);
    case TransformOperation::ChangeKey:
        return theory::changeKey(chords, request.key, request.targetKey, theory::KeyChange::Transpose);
    case TransformOperation::RelabelKey:
        return theory::changeKey(chords, request.key, request.targetKey, theory::KeyChange::Relabel);
    case TransformOperation::MapToScale:
        break;
    }
    return theory::mapChordsToScale(chords, request.key, request.targetKey)
        .transform_error([&](const theory::MappingError error)
                         { return mappingErrorText(error, request.key, request.targetKey, accidentals); });
}

std::optional<MidiClip> TransformTab::currentClip() const
{
    if (chordsToPlay_.empty())
    {
        return std::nullopt;
    }
    return MidiClip{.name = "transformed", .chords = chordsToPlay_, .beatsPerChord = 2.0};
}

void TransformTab::resized()
{
    auto area = getLocalBounds().reduced(10);
    keyPicker_.setBounds(area.removeFromTop(28).removeFromLeft(380));
    area.removeFromTop(8);
    chordsLabel_.setBounds(area.removeFromTop(20));
    chordsInput_.setBounds(area.removeFromTop(28));
    area.removeFromTop(8);
    auto row = area.removeFromTop(28);
    operationBox_.setBounds(row.removeFromLeft(160));
    row.removeFromLeft(8);
    semitonesBox_.setBounds(row.removeFromLeft(90));
    toLabel_.setBounds(row.removeFromLeft(24));
    targetPicker_.setBounds(row.removeFromLeft(380));
    area.removeFromTop(8);
    actions_.setBounds(area.removeFromTop(32));
    area.removeFromTop(8);
    output_.setBounds(area);
}

} // namespace guitarcomposer::plugin
