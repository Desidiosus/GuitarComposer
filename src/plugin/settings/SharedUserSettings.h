// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/UserSettingsFile.h"

#include <cstdint>
#include <juce_events/juce_events.h>

namespace guitarcomposer::plugin
{

/// One per process, shared by every plugin instance through juce::SharedResourcePointer. While an editor is
/// open it also picks up changes that instances in other processes write to the file. Changes that could not
/// be saved yet are retried even with no editor open.
class SharedUserSettings final : juce::AsyncUpdater, juce::Timer
{
  public:
    class Listener
    {
      public:
        virtual ~Listener() = default;
        virtual void userSettingsChanged() = 0;
    };

    /// Held by an open editor, so that changes from other processes are picked up while anyone can see them.
    class OpenEditor
    {
      public:
        explicit OpenEditor(SharedUserSettings& settings) : settings_(settings) { settings_.editorOpened(); }
        ~OpenEditor() { settings_.editorClosed(); }
        OpenEditor(const OpenEditor&) = delete;
        OpenEditor& operator=(const OpenEditor&) = delete;

      private:
        SharedUserSettings& settings_;
    };

    SharedUserSettings();
    ~SharedUserSettings() override;

    template <typename Reader> auto read(const Reader& reader) const { return file_.read(reader); }
    [[nodiscard]] WindowSettings windowSettings() const
    {
        return read([](const UserSettings& settings) { return settings.window; });
    }
    void update(const UserSettingsFile::Change& change);

    template <typename FieldOf> auto setterFor(FieldOf fieldOf)
    {
        return [this, fieldOf](const auto value)
        { update([fieldOf, value](UserSettings& settings) { fieldOf(settings) = value; }); };
    }

    void addListener(Listener& listener);
    void removeListener(Listener& listener);

    void handleAsyncUpdate() override;
    void timerCallback() override;

  private:
    void editorOpened();
    void editorClosed();
    void startReloading();
    void stopReloadingIfIdle();

    UserSettingsFile file_;
    std::int32_t openEditors_ = 0;
    juce::ListenerList<Listener, juce::Array<Listener*, juce::CriticalSection>> listeners_;
};

} // namespace guitarcomposer::plugin
