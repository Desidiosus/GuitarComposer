// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/settings/SharedUserSettings.h"

#include <cstdint>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kReloadIntervalMs = 1000;

} // namespace

SharedUserSettings::SharedUserSettings() : file_(UserSettingsFile::defaultLocation()) {}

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
    if (file_.hasUnsavedChanges())
    {
        startReloading();
    }
}

void SharedUserSettings::setShapeKnown(const guitar::ShapeId& id, const bool known)
{
    update(
        [id, known](UserSettings& settings)
        {
            if (known)
            {
                settings.knownShapes.insert(id);
            }
            else
            {
                settings.knownShapes.erase(id);
            }
        });
}

void SharedUserSettings::addListener(Listener& listener)
{
    listeners_.add(listener);
}

void SharedUserSettings::removeListener(Listener& listener)
{
    listeners_.remove(listener);
}

void SharedUserSettings::editorOpened()
{
    if (openEditors_++ == 0)
    {
        timerCallback();
        startReloading();
    }
}

void SharedUserSettings::editorClosed()
{
    --openEditors_;
    stopReloadingIfIdle();
}

void SharedUserSettings::startReloading()
{
    if (!isTimerRunning())
    {
        startTimer(kReloadIntervalMs);
    }
}

void SharedUserSettings::stopReloadingIfIdle()
{
    if (openEditors_ == 0 && !file_.hasUnsavedChanges())
    {
        stopTimer();
    }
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
    stopReloadingIfIdle();
}

} // namespace guitarcomposer::plugin
