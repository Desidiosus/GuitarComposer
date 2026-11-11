// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/sketch/Sketch.h"
#include "plugin/PluginProcessor.h"
#include "plugin/settings/UserSettings.h"
#include "plugin/ui/fretboard/FretboardView.h"
#include "plugin/ui/sketch/ChordRowView.h"

#include <cstddef>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <string>
#include <string_view>

namespace guitarcomposer::plugin
{

class SketchView final : public juce::Component, juce::ChangeListener
{
  public:
    explicit SketchView(GuitarComposerProcessor& processor);
    ~SketchView() override;

    void resized() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

  private:
    struct Shown
    {
        HandSettings hand;
        FretboardSettings fretboard;
        bool leftHanded = false;
        ChordNameSettings chordNames;
        ChordRowSettings chordRow;
        guitar::Profile profile;
        sketch::Sketch sketch;

        bool operator==(const Shown&) const = default;
    };

    [[nodiscard]] Shown readShown();
    void refresh();
    [[nodiscard]] ChordRow::Callbacks chordRowCallbacks();
    [[nodiscard]] std::optional<std::string> type(std::size_t index, const std::string& typed,
                                                  const std::string& opened);
    void editSection(std::string_view stepName, const std::function<void(sketch::Section&)>& change);
    void audition(std::size_t slot) const;

    GuitarComposerProcessor& processor_;
    FretboardView fretboard_;
    ChordRowView chordRow_;
    std::optional<Shown> shown_;
};

} // namespace guitarcomposer::plugin
