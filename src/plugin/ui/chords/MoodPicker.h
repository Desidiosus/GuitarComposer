// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/Hint.h"

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class FieldPopup;

class MoodPicker final : public juce::Button
{
  public:
    struct Callbacks
    {
        std::function<void()> onOpen;
        std::function<void(std::string)> onToggle;
        std::function<void()> onClose;
    };

    explicit MoodPicker(Callbacks callbacks);
    ~MoodPicker() override;

    void setMoods(std::vector<std::string> moods);
    void close() const;
    /// Gives the open popup the same hint, which plugin::setHint() on the field doesn't.
    void setFieldHint(const Hint& hint);
    [[nodiscard]] std::int32_t preferredWidth() const;

  protected:
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

  private:
    class MoodList;

    void openList();
    [[nodiscard]] FieldPopup* popup() const;
    [[nodiscard]] std::vector<juce::String> displayedWords() const;
    [[nodiscard]] float pencilSide() const;

    Callbacks callbacks_;
    std::vector<std::string> moods_;
    SafePointer<MoodList> list_;
};

} // namespace guitarcomposer::plugin
