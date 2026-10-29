// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/SharedUserSettings.h"

#include <utility>

namespace guitarcomposer::plugin
{

SharedUserSettings::SharedUserSettings() : file_(UserSettingsFile::defaultLocation()) {}

UserSettings SharedUserSettings::current() const
{
    return file_.current();
}

void SharedUserSettings::read(const std::function<void(const UserSettings&)>& reader) const
{
    file_.read(reader);
}

void SharedUserSettings::update(UserSettingsFile::Change change)
{
    file_.update(std::move(change));
    sendChangeMessage();
}

} // namespace guitarcomposer::plugin
