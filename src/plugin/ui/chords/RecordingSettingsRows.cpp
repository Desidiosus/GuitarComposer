// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/chords/RecordingSettingsRows.h"

#include "plugin/ui/Metrics.h"

#include <algorithm>
#include <cstdint>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kLabelColumnWidth = 150;

} // namespace

RecordingSettingsRows::RecordingSettingsRows(SharedUserSettings& userSettings)
    : detectionModeRow_("Detection mode", detectionMode_,
                        "Simple makes chords only from notes played together. Complex also finds chords in arpeggios, "
                        "melodies and riffs.",
                        kLabelColumnWidth),
      playAsGuitarChordsRow_(
          "Play as guitar chords", playAsGuitarChords_,
          "Fills three-note chords out to full guitar chords. Turn it off to hear them the way you played them.",
          kLabelColumnWidth)
{
    const auto connect = [&userSettings](auto& control, const auto fieldOf)
    {
        control.setValue(userSettings.read(fieldOf));
        control.onChange = userSettings.setterFor(fieldOf);
    };
    connect(detectionMode_, [](auto& settings) -> auto& { return settings.recording.detectionMode; });
    connect(playAsGuitarChords_, [](auto& settings) -> auto& { return settings.recording.playAsGuitarChords; });
    addAndMakeVisible(detectionModeRow_);
    addAndMakeVisible(playAsGuitarChordsRow_);
}

void RecordingSettingsRows::resized()
{
    auto area = getLocalBounds().reduced(Metrics::kPopupContentPadding);
    detectionModeRow_.setBounds(area.removeFromTop(detectionModeRow_.preferredHeight()));
    playAsGuitarChordsRow_.setBounds(area);
}

void RecordingSettingsRows::parentHierarchyChanged()
{
    const auto width = std::max(detectionModeRow_.preferredWidth(), playAsGuitarChordsRow_.preferredWidth());
    const auto height = detectionModeRow_.preferredHeight() + playAsGuitarChordsRow_.preferredHeight();
    setSize(width + 2 * Metrics::kPopupContentPadding, height + 2 * Metrics::kPopupContentPadding);
}

} // namespace guitarcomposer::plugin
