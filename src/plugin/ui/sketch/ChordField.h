// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/ui/components/ErrorPopup.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <string>

namespace guitarcomposer::plugin
{

class ChordField final : public juce::TextEditor
{
  public:
    using ProblemCheck = std::function<std::optional<std::string>(std::size_t index, const std::string& typed,
                                                                  const std::string& opened)>;

    struct Callbacks
    {
        ProblemCheck typed;
        ProblemCheck checked;
        std::function<void(std::size_t index)> tabbed;
        std::function<void()> finished;
    };

    explicit ChordField(Callbacks callbacks);

    void open(std::size_t index, const std::string& opened, juce::Rectangle<std::int32_t> bounds);
    void place(juce::Rectangle<std::int32_t> bounds);
    void commitQuietly();
    void close();
    void closeUnlessCommitting();
    [[nodiscard]] std::optional<std::size_t> index() const;

    bool keyPressed(const juce::KeyPress& key) override;
    void inputAttemptWhenModal() override;

  private:
    enum class Commit : std::uint8_t
    {
        Stay,
        Next,
        Quietly
    };

    void commit(Commit how);
    void commitAfterThisClick();
    void checkWhileTyping();
    void checkAfterPause();
    void showProblem(const std::string& message);
    void clearProblem();
    void style(bool problem);

    Callbacks callbacks_;
    ErrorPopup popup_;
    juce::TimedCallback pause_;
    std::optional<std::size_t> index_;
    std::string opened_;
    bool committing_ = false;
};

} // namespace guitarcomposer::plugin
