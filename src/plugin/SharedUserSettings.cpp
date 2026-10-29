// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/SharedUserSettings.h"

namespace guitarcomposer::plugin
{

namespace
{

constexpr int kReloadIntervalMs = 1000;

} // namespace

SharedUserSettings::SharedUserSettings() : file_(UserSettingsFile::defaultLocation())
{
    startTimer(kReloadIntervalMs);
}

SharedUserSettings::~SharedUserSettings()
{
    stopTimer();
}

void SharedUserSettings::update(const UserSettingsFile::Change& change)
{
    if (file_.update(change))
    {
        triggerAsyncUpdate();
    }
}

void SharedUserSettings::addListener(Listener& listener)
{
    listeners_.add(listener);
}

void SharedUserSettings::removeListener(Listener& listener)
{
    listeners_.remove(listener);
}

void SharedUserSettings::handleAsyncUpdate()
{
    listeners_.call([](Listener& listener) { listener.userSettingsChanged(); });
}

void SharedUserSettings::timerCallback()
{
    if (file_.reload())
    {
        triggerAsyncUpdate();
    }
}

} // namespace guitarcomposer::plugin
