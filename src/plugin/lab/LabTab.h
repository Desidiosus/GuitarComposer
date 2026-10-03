// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/MidiClip.h"
#include "plugin/PluginState.h"

#include <functional>
#include <initializer_list>
#include <juce_gui_basics/juce_gui_basics.h>
#include <utility>

namespace guitarcomposer::plugin
{

class GuitarComposerProcessor;

inline constexpr auto kChordCatalogueLoadFailed = "The chord catalogue failed to load.";

struct LabContext
{
    GuitarComposerProcessor& processor;
    std::function<void(const MidiClip&)> audition;
};

class LabTab : public juce::Component
{
  public:
    explicit LabTab(LabContext& labContext) : context_(labContext) {}

    // Called after preferences change or the host restores state.
    virtual void refresh() {}

  protected:
    juce::ValueTree labState() const;
    void storeLab(std::initializer_list<std::pair<juce::Identifier, juce::var>> changes) const;
    [[nodiscard]] juce::var labProperty(const juce::Identifier& id) const;

    LabContext& context_;
};

} // namespace guitarcomposer::plugin
