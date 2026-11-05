// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/lab/LabTab.h"
#include "plugin/lab/ResultActions.h"

#include <cstdint>
#include <vector>

namespace guitarcomposer::plugin
{

class NotesTab final : public LabTab
{
  public:
    explicit NotesTab(LabContext& labContext);

    void resized() override;
    void refresh() override;

  private:
    void update();
    std::optional<MidiClip> currentClip() const;

    juce::Label hint_;
    juce::TextEditor input_;
    juce::Label result_;
    ResultActions actions_;
    std::vector<std::int32_t> midiNotes_;
};

} // namespace guitarcomposer::plugin
