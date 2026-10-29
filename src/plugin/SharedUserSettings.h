// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/UserSettingsFile.h"

#include <juce_events/juce_events.h>

namespace guitarcomposer::plugin
{

// One per process, shared by every plugin instance through juce::SharedResourcePointer. It also picks up
// changes that instances in other processes write to the file.
class SharedUserSettings final : juce::AsyncUpdater, juce::Timer
{
  public:
    class Listener
    {
      public:
        virtual ~Listener() = default;
        virtual void userSettingsChanged() = 0;
    };

    SharedUserSettings();
    ~SharedUserSettings() override;

    template <typename Reader> auto read(const Reader& reader) const { return file_.read(reader); }
    void update(const UserSettingsFile::Change& change);

    void addListener(Listener& listener);
    void removeListener(Listener& listener);

    void handleAsyncUpdate() override;
    void timerCallback() override;

  private:
    UserSettingsFile file_;
    juce::ListenerList<Listener, juce::Array<Listener*, juce::CriticalSection>> listeners_;
};

} // namespace guitarcomposer::plugin
