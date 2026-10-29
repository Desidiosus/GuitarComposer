// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/UserSettings.h"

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

    [[nodiscard]] UserSettings current() const;

    template <typename Reader> auto read(const Reader& reader) const
    {
        const juce::ScopedLock scoped(lock_);
        return reader(std::as_const(settings_));
    }

    void update(Change change);
    bool reload();

    [[nodiscard]] juce::File backupLocation() const;
    static juce::File defaultLocation();

  private:
    bool readLatest();
    bool readLatestAndWriteUnsaved();
    void writeUnsaved();
    [[nodiscard]] bool holdsUnreadableText() const;

    juce::File file_;
    juce::InterProcessLock fileLock_;
    mutable juce::CriticalSection lock_;
    UserSettings settings_;
    juce::Time lastModified_;
    juce::int64 lastSize_ = -1;
    juce::String lastText_;
    juce::String lastGoodText_;
    std::vector<Change> unsavedChanges_;
};

} // namespace guitarcomposer::plugin
