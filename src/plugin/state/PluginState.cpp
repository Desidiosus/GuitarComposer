// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/PluginState.h"

#include "engine/math/FloatCompare.h"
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

void writeTransport(juce::ValueTree& tree, const PluginState& state)
{
    if (!state.followHost)
    {
        tree.setProperty(ids::kFollowHost, false, nullptr);
    }
    if (!math::almostEqual(state.internalBpm, kDefaultInternalBpm))
    {
        tree.setProperty(ids::kInternalTempo, juce::String(tempoText(state.internalBpm)), nullptr);
    }
    if (state.internalSignature != theory::TimeSignature{})
    {
        tree.setProperty(ids::kInternalTimeSignature, juce::String(signatureText(state.internalSignature)), nullptr);
    }
}

void restoreTransport(const juce::ValueTree& saved, PluginState& state)
{
    if (const auto& followHost = saved.getProperty(ids::kFollowHost); isBoolean(followHost))
    {
        state.followHost = followHost;
    }
    if (const auto bpm = parseTempo(saved.getProperty(ids::kInternalTempo).toString().toStdString()))
    {
        state.internalBpm = *bpm;
    }
    if (const auto signature =
            parseTimeSignature(saved.getProperty(ids::kInternalTimeSignature).toString().toStdString()))
    {
        state.internalSignature = *signature;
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

} // namespace

PluginState newProjectState()
{
    PluginState state;
    state.session = session::newSession();
    return state;
}

std::unique_ptr<juce::XmlElement> stateXml(const PluginState& state)
{
    juce::ValueTree tree(ids::kState,
                         {{.name = ids::kFormatVersion, .value = kCurrentStateVersion},
                          {.name = ids::kPreviewSound, .value = state.previewSound}},
                         {instrumentTree(state.instrument), sessionTree(state.session)});
    if (state.currentSectionId != session::SectionId{})
    {
        tree.setProperty(ids::kCurrentSection, sectionIdText(state.currentSectionId), nullptr);
    }
    if (state.scaleChordType != kDefaultScaleChordType)
    {
        writeChoice(tree, ids::kScaleChordType, kScaleChordTypeIds, state.scaleChordType);
    }
    if (!state.scaleRankingSections.empty())
    {
        tree.setProperty(ids::kScaleRankingSections,
                         spaceJoined(state.scaleRankingSections | std::views::transform(sectionIdText)), nullptr);
    }
    if (state.loopSection)
    {
        tree.setProperty(ids::kLoopSection, true, nullptr);
    }
    writeTransport(tree, state);
    return tree.createXml();
}

std::optional<PluginState> restoreState(const juce::XmlElement& xml, const guitar::TuningCatalogue& tunings,
                                        const theory::Catalogue& catalogue)
{
    if (!xml.hasTagName(ids::kState.toString()))
    {
        return std::nullopt;
    }

    if (const std::int32_t version = xml.getIntAttribute(ids::kFormatVersion.toString(), 0);
        version < 1 || version > kCurrentStateVersion)
    {
        return std::nullopt;
    }

    const auto saved = juce::ValueTree::fromXml(xml);
    PluginState state;
    state.instrument = restoreInstrument(saved.getChildWithName(ids::kInstrument), tunings);
    state.session = restoreSession(saved.getChildWithName(ids::session::kSession), catalogue);
    if (const auto& previewSound = saved.getProperty(ids::kPreviewSound); isBoolean(previewSound))
    {
        state.previewSound = previewSound;
    }
    if (const auto current = sectionIdFrom(saved.getProperty(ids::kCurrentSection)))
    {
        state.currentSectionId = *current;
    }
    state.scaleChordType =
        findChoice(saved.getProperty(ids::kScaleChordType), kScaleChordTypeIds).value_or(kDefaultScaleChordType);
    state.scaleRankingSections =
        restoreScaleRankingSections(saved.getProperty(ids::kScaleRankingSections), state.session);
    if (const auto& loopSection = saved.getProperty(ids::kLoopSection); isBoolean(loopSection))
    {
        state.loopSection = loopSection;
    }
    restoreTransport(saved, state);
    return state;
}

} // namespace guitarcomposer::plugin
