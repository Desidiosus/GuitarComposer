// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/DisplayOptions.h"
#include "plugin/EngineWorker.h"
#include "plugin/MidiClip.h"
#include "plugin/PluginState.h"

#include <functional>
#include <initializer_list>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <utility>

namespace guitarcomposer::plugin
{

class GuitarComposerProcessor;

inline constexpr auto kChordCatalogueLoadFailed = "The chord catalogue failed to load.";

struct LabContext
{
    GuitarComposerProcessor& processor;
    std::function<void(const MidiClip&)> audition;
    const theory::Catalogue* catalogue;
    EngineWorker& worker;
    std::function<theory::DisplayOptions()> options;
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

inline juce::Font monospaceFont()
{
    return {juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 15.0f, juce::Font::plain)};
}

inline std::optional<int> selectedIndex(const juce::ComboBox& box)
{
    const int index = box.getSelectedItemIndex();
    return index < 0 ? std::nullopt : std::optional(index);
}

inline void makeReadout(juce::TextEditor& editor)
{
    editor.setMultiLine(true);
    editor.setReadOnly(true);
    editor.setFont(monospaceFont());
}

template <std::ranges::input_range Parts> std::string joined(Parts&& parts, const std::string_view separator)
{
    std::string result;
    bool first = true;
    for (const auto& part : parts)
    {
        if (!first)
        {
            result += separator;
        }
        result += part;
        first = false;
    }
    return result;
}

} // namespace guitarcomposer::plugin
