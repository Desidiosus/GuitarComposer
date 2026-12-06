// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/state/PluginState.h"

#include "engine/math/FloatCompare.h"
#include "plugin/sketch/SectionSelection.h"
#include "plugin/state/SketchState.h"
#include "plugin/state/StateValues.h"

#include <cstdint>
#include <ranges>
#include <vector>

namespace guitarcomposer::plugin
{

namespace
{

constexpr Names<ScaleColour, 9> kScaleColourIds{{
    {ScaleColour::Triads, "triads"},
    {ScaleColour::Sevenths, "sevenths"},
    {ScaleColour::Ninths, "ninths"},
    {ScaleColour::Elevenths, "elevenths"},
    {ScaleColour::Thirteenths, "thirteenths"},
    {ScaleColour::Sus2, "sus2"},
    {ScaleColour::Sus4, "sus4"},
    {ScaleColour::FirstInversion, "first-inversion"},
    {ScaleColour::SecondInversion, "second-inversion"},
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
    if (state.internalSignature != analysis::TimeSignature{})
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

std::vector<sketch::SectionId> restoreScaleRanking(const juce::var& saved, const sketch::Sketch& sketch)
{
    std::vector<sketch::SectionId> ranking;
    for (const auto& token : spaceSeparated(saved.toString()))
    {
        if (const auto id = sectionIdFrom(token))
        {
            ranking.push_back(*id);
        }
    }
    return existingSections(ranking, sketch);
}

} // namespace

PluginState newProjectState()
{
    PluginState state;
    state.sketch = sketch::newSketch();
    return state;
}

std::unique_ptr<juce::XmlElement> stateXml(const PluginState& state)
{
    juce::ValueTree tree(ids::kState,
                         {{.name = ids::kFormatVersion, .value = kCurrentStateVersion},
                          {.name = ids::kPreviewSound, .value = state.previewSound}},
                         {instrumentTree(state.instrument), sketchTree(state.sketch)});
    if (state.openSection != sketch::SectionId{})
    {
        tree.setProperty(ids::kOpenSection, sectionIdText(state.openSection), nullptr);
    }
    if (state.scaleColour != kDefaultScaleColour)
    {
        writeChoice(tree, ids::kScaleColour, kScaleColourIds, state.scaleColour);
    }
    if (!state.scaleRanking.empty())
    {
        tree.setProperty(ids::kScaleRanking, spaceJoined(state.scaleRanking | std::views::transform(sectionIdText)),
                         nullptr);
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
    state.sketch = restoreSketch(saved.getChildWithName(ids::sketch::kSketch), catalogue);
    if (const auto& previewSound = saved.getProperty(ids::kPreviewSound); isBoolean(previewSound))
    {
        state.previewSound = previewSound;
    }
    if (const auto open = sectionIdFrom(saved.getProperty(ids::kOpenSection)))
    {
        state.openSection = *open;
    }
    state.scaleColour = findChoice(saved.getProperty(ids::kScaleColour), kScaleColourIds).value_or(kDefaultScaleColour);
    state.scaleRanking = restoreScaleRanking(saved.getProperty(ids::kScaleRanking), state.sketch);
    if (const auto& loopSection = saved.getProperty(ids::kLoopSection); isBoolean(loopSection))
    {
        state.loopSection = loopSection;
    }
    restoreTransport(saved, state);
    return state;
}

} // namespace guitarcomposer::plugin
