// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

class MoodPicker final : public juce::Button
{
  public:
    struct Callbacks
    {
        std::function<void()> opened;
        std::function<void(std::string)> toggled;
        std::function<void()> closed;
    };

    explicit MoodPicker(Callbacks callbacks);
    ~MoodPicker() override;

    void setMoods(std::vector<std::string> moods);
    void close() const;
    [[nodiscard]] std::int32_t preferredWidth() const;

  protected:
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

  private:
    class MoodList;

    void openList();
    [[nodiscard]] std::vector<juce::String> shownWords() const;
    [[nodiscard]] float pencilSide() const;

    Callbacks callbacks_;
    std::vector<std::string> moods_;
    SafePointer<MoodList> list_;
};

} // namespace guitarcomposer::plugin
