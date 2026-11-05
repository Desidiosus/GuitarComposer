// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"
#include "plugin/lab/LabTab.h"
#include "plugin/lab/ResultActions.h"

#include <array>
#include <cstdint>
#include <juce_audio_utils/juce_audio_utils.h>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class NameNotesTab final : public LabTab, juce::Timer
{
  public:
    explicit NameNotesTab(LabContext& labContext);
    ~NameNotesTab() override;

    void resized() override;
    void refresh() override;
    void visibilityChanged() override;

    void timerCallback() override;

  private:
    class ToggleKeyboard;

    struct Naming
    {
        std::string name;
        std::string text;
    };

    static Naming nameOf(const std::vector<std::int32_t>& notes, const theory::Catalogue& catalogue,
                         const theory::DisplayOptions& options);

    void toggle(std::int32_t note);
    bool isLit(std::int32_t note) const;
    std::vector<std::int32_t> currentNotes() const;
    void storeSelection() const;
    void update();
    std::optional<MidiClip> currentClip() const;

    juce::MidiKeyboardState keyboardState_;
    std::unique_ptr<ToggleKeyboard> keyboard_;
    std::set<std::int32_t> selected_;
    std::array<bool, theory::kMidiNoteCount> heldInput_{};
    juce::Label hint_;
    juce::TextButton clearButton_{"Clear"};
    ResultActions actions_;
    juce::TextEditor result_;
    std::string name_;
};

} // namespace guitarcomposer::plugin
