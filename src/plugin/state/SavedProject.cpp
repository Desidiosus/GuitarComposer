// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/SavedProject.h"

#include "engine/math/FloatCompare.h"
#include "plugin/audio/TransportText.h"
#include "plugin/chords/SectionSelection.h"
#include "plugin/state/SessionState.h"
#include "plugin/state/StateValues.h"

#include <cstdint>
#include <ranges>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr Names<ScaleChordType, 9> kScaleChordTypeIds{{
    {ScaleChordType::Triads, "triads"},
    {ScaleChordType::Sevenths, "sevenths"},
    {ScaleChordType::Ninths, "ninths"},
    {ScaleChordType::Elevenths, "elevenths"},
    {ScaleChordType::Thirteenths, "thirteenths"},
    {ScaleChordType::Sus2, "sus2"},
    {ScaleChordType::Sus4, "sus4"},
    {ScaleChordType::FirstInversion, "first-inversion"},
    {ScaleChordType::SecondInversion, "second-inversion"},
}};

void writeTransport(juce::ValueTree& tree, const PlaybackSettings& settings)
{
    if (!settings.followHost)
    {
        tree.setProperty(ids::kFollowHost, false, nullptr);
    }
    if (!math::almostEqual(settings.internalBpm, kDefaultInternalBpm))
    {
        tree.setProperty(ids::kInternalTempo, juce::String(tempoText(settings.internalBpm)), nullptr);
    }
    if (settings.internalSignature != theory::TimeSignature{})
    {
        tree.setProperty(ids::kInternalTimeSignature, juce::String(signatureText(settings.internalSignature)), nullptr);
    }
}

void restoreTransport(const juce::ValueTree& saved, PlaybackSettings& settings)
{
    if (const auto& followHost = saved.getProperty(ids::kFollowHost); isBoolean(followHost))
    {
        settings.followHost = followHost;
    }
    if (const auto bpm = parseTempo(saved.getProperty(ids::kInternalTempo).toString().toStdString()))
    {
        settings.internalBpm = *bpm;
    }
    if (const auto signature =
            parseTimeSignature(saved.getProperty(ids::kInternalTimeSignature).toString().toStdString()))
    {
        settings.internalSignature = *signature;
    }
}

std::vector<session::SectionId> restoreScaleRankingSections(const juce::var& saved, const session::Session& session)
{
    std::vector<session::SectionId> ranking;
    for (const auto& token : spaceSeparated(saved.toString()))
    {
        if (const auto id = sectionIdFrom(token))
        {
            ranking.push_back(*id);
        }
    }
    return existingSections(ranking, session);
}

ProjectSettings restoreSettings(const juce::ValueTree& saved, const guitar::TuningCatalogue& tunings,
                                const session::Session& session)
{
    ProjectSettings settings;
    settings.instrument = restoreInstrument(saved.getChildWithName(ids::kInstrument), tunings);
    if (const auto& previewSound = saved.getProperty(ids::kPreviewSound); isBoolean(previewSound))
    {
        settings.playbackSettings.previewSound = previewSound;
    }
    settings.scaleChordType =
        findChoice(saved.getProperty(ids::kScaleChordType), kScaleChordTypeIds).value_or(kDefaultScaleChordType);
    settings.scaleRankingSections = restoreScaleRankingSections(saved.getProperty(ids::kScaleRankingSections), session);
    if (const auto& loopSection = saved.getProperty(ids::kLoopSection); isBoolean(loopSection))
    {
        settings.playbackSettings.loopSection = loopSection;
    }
    restoreTransport(saved, settings.playbackSettings);
    return settings;
}

} // namespace

SavedProject newProject()
{
    SavedProject project;
    project.session = session::newSession();
    return project;
}

std::unique_ptr<juce::XmlElement> projectXml(const SavedProject& project)
{
    juce::ValueTree tree(ids::kState,
                         {{.name = ids::kFormatVersion, .value = kCurrentFormatVersion},
                          {.name = ids::kPreviewSound, .value = project.settings.playbackSettings.previewSound}},
                         {instrumentTree(project.settings.instrument), sessionTree(project.session)});
    if (!project.recording.notes.empty())
    {
        tree.getChildWithName(ids::session::kSession).appendChild(recordingTree(project.recording), nullptr);
    }
    if (project.currentSectionId != session::SectionId{})
    {
        tree.setProperty(ids::kCurrentSection, sectionIdText(project.currentSectionId), nullptr);
    }
    if (project.settings.scaleChordType != kDefaultScaleChordType)
    {
        writeChoice(tree, ids::kScaleChordType, kScaleChordTypeIds, project.settings.scaleChordType);
    }
    if (!project.settings.scaleRankingSections.empty())
    {
        tree.setProperty(ids::kScaleRankingSections,
                         spaceJoined(project.settings.scaleRankingSections | std::views::transform(sectionIdText)),
                         nullptr);
    }
    if (project.settings.playbackSettings.loopSection)
    {
        tree.setProperty(ids::kLoopSection, true, nullptr);
    }
    writeTransport(tree, project.settings.playbackSettings);
    return tree.createXml();
}

std::optional<SavedProject> restoreProject(const juce::XmlElement& xml, const guitar::TuningCatalogue& tunings,
                                           const theory::Catalogue& catalogue)
{
    if (!xml.hasTagName(ids::kState.toString()))
    {
        return std::nullopt;
    }

    if (const std::int32_t version = xml.getIntAttribute(ids::kFormatVersion.toString(), 0);
        version < 1 || version > kCurrentFormatVersion)
    {
        return std::nullopt;
    }

    const auto saved = juce::ValueTree::fromXml(xml);
    SavedProject project;
    const auto savedSession = saved.getChildWithName(ids::session::kSession);
    project.session = restoreSession(savedSession, catalogue);
    project.recording = restoreRecording(savedSession.getChildWithName(ids::session::kRecording));
    if (const auto current = sectionIdFrom(saved.getProperty(ids::kCurrentSection)))
    {
        project.currentSectionId = *current;
    }
    project.settings = restoreSettings(saved, tunings, project.session);
    return project;
}

} // namespace guitarcomposer::plugin
