// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Catalogue.h"
#include "engine/theory/scales/Scale.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <string>

namespace guitarcomposer::plugin
{

class KeyPicker final : public juce::Component
{
  public:
    explicit KeyPicker(const theory::Catalogue& scaleCatalogue);

    [[nodiscard]] theory::Scale key() const;
    [[nodiscard]] std::int32_t tonicPitchClass() const;
    [[nodiscard]] std::string scaleId() const;
    void select(std::int32_t pitchClass, const std::string& scaleId);
    void showAccidentals(theory::Accidentals accidentals);

    void resized() override;

    std::function<void()> onChange;

  private:
    [[nodiscard]] const theory::ScaleType& selectedType() const;

    const theory::Catalogue& catalogue_;
    juce::ComboBox tonic_;
    juce::ComboBox scale_;
};

} // namespace guitarcomposer::plugin
