// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

/// The picked moods, then an Edit button that opens the full word list
class MoodPicker final : public juce::Component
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

    void paint(juce::Graphics& g) override;
    void resized() override;

  private:
    class MoodList;

    class EditButton final : public juce::Button
    {
      public:
        EditButton();
        [[nodiscard]] std::int32_t preferredWidth() const;

      protected:
        void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override;

      private:
        [[nodiscard]] float iconSize() const;
    };

    void openList();
    [[nodiscard]] std::int32_t chipsWidth() const;

    Callbacks callbacks_;
    std::vector<std::string> moods_;
    EditButton edit_;
    SafePointer<MoodList> list_;
};

} // namespace guitarcomposer::plugin
