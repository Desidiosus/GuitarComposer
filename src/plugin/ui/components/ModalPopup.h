// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace guitarcomposer::plugin
{

class ModalPopup : public juce::Component
{
  public:
    virtual void close();

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void parentSizeChanged() override;

  protected:
    ModalPopup();

    void showOnTop();
    /// Covers the whole window that \p anchor is in.
    void showOverWindowOf(const Component& anchor);
    [[nodiscard]] virtual juce::Rectangle<std::int32_t> dialogArea() const = 0;
    virtual bool dialogKeyPressed(const juce::KeyPress&) { return false; }

  private:
    void moveFocusIntoDialog(bool forwards);

    bool coversWindow_ = false;
};

} // namespace guitarcomposer::plugin
