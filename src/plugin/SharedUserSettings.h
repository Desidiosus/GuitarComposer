// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/UserSettings.h"
#include "plugin/UserSettingsFile.h"

#include <functional>
#include <juce_events/juce_events.h>

namespace guitarcomposer::plugin
{

// One per process, shared by every plugin instance through juce::SharedResourcePointer.
class SharedUserSettings final : public juce::ChangeBroadcaster
{
  public:
    SharedUserSettings();

    [[nodiscard]] UserSettings current() const;
    void read(const std::function<void(const UserSettings&)>& reader) const;
    void update(UserSettingsFile::Change change);

  private:
    UserSettingsFile file_;
};

} // namespace guitarcomposer::plugin
