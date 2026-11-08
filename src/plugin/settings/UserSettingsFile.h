// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/settings/UserSettings.h"

#include <cstdint>
#include <functional>
#include <juce_core/juce_core.h>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

class UserSettingsFile
{
  public:
    using Change = std::function<void(UserSettings&)>;

    explicit UserSettingsFile(juce::File file);
    ~UserSettingsFile();
    UserSettingsFile(const UserSettingsFile&) = delete;
    UserSettingsFile& operator=(const UserSettingsFile&) = delete;

    template <typename Reader> auto read(const Reader& reader) const
    {
        const juce::ScopedLock scoped(lock_);
        return reader(std::as_const(settings_));
    }

    bool update(const Change& change);
    bool reload();
    [[nodiscard]] bool hasUnsavedChanges() const;

    [[nodiscard]] juce::File backupLocation() const;
    static juce::File defaultLocation();

  private:
    bool readLatest();
    bool readLatestAndWriteUnsaved(std::int32_t lockTimeoutMs);
    void writeUnsaved();
    void forgetChangesIfNoneUnsaved();
    [[nodiscard]] bool holdsUnreadableText() const;

    juce::File file_;
    juce::InterProcessLock fileLock_;
    mutable juce::CriticalSection lock_;
    UserSettings settings_;
    UserSettings saved_;
    std::vector<Change> unsaved_;
    juce::String lastText_;
    juce::String lastGoodText_;
};

} // namespace guitarcomposer::plugin
