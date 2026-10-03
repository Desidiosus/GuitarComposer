// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace guitarcomposer::plugin
{

inline constexpr double kFullVelocityLevel = 0.12;

class PreviewSynth
{
  public:
    PreviewSynth();

    void prepare(double sampleRate);
    void render(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi);
    void allNotesOff();

  private:
    juce::Synthesiser synth_;
};

} // namespace guitarcomposer::plugin
