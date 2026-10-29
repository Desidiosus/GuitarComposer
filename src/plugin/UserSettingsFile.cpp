// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/UserSettingsFile.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr int kFileLockTimeoutMs = 500;

juce::String textOf(const juce::File& file)
{
    return file.existsAsFile() ? file.loadFileAsString() : juce::String();
}

bool writeReplacing(const juce::File& file, const juce::String& text)
{
    return file.getParentDirectory().createDirectory() && file.replaceWithText(text, false, false, "\n");
}

juce::String fileLockName(const juce::File& file)
{
    return "GuitarComposer-" + juce::String::toHexString(file.getFullPathName().hashCode64());
}

} // namespace

UserSettingsFile::UserSettingsFile(juce::File file)
    : file_(std::move(file)), fileLock_(fileLockName(file_))
{
    readLatest();
}

UserSettings UserSettingsFile::current() const
{
    return read([](const UserSettings& stored) { return stored; });
}

void UserSettingsFile::update(Change change)
{
    const juce::ScopedLock scoped(lock_);
    change(settings_);
    unsavedChanges_.push_back(std::move(change));
    readLatestAndWriteUnsaved();
}

bool UserSettingsFile::reload()
{
    const juce::ScopedLock scoped(lock_);
    return unsavedChanges_.empty() ? readLatest() : readLatestAndWriteUnsaved();
}

bool UserSettingsFile::readLatest()
{
    const auto modified = file_.getLastModificationTime();
    const auto size = file_.getSize();
    if (modified == lastModified_ && size == lastSize_)
    {
        return false;
    }
    lastModified_ = modified;
    lastSize_ = size;

    auto text = textOf(file_);
    if (text == lastText_)
    {
        return false;
    }
    lastText_ = std::move(text);
    auto read = userSettingsFromJson(lastText_.toStdString());
    if (!read)
    {
        return false;
    }
    lastGoodText_ = lastText_;
    for (const auto& change : unsavedChanges_)
    {
        change(*read);
    }
    const bool changed = *read != settings_;
    settings_ = *std::move(read);
    return changed;
}

bool UserSettingsFile::readLatestAndWriteUnsaved()
{
    const bool locked = fileLock_.enter(kFileLockTimeoutMs);
    const bool changed = readLatest();
    writeUnsaved();
    if (locked)
    {
        fileLock_.exit();
    }
    return changed;
}

void UserSettingsFile::writeUnsaved()
{
    if (holdsUnreadableText() && !writeReplacing(backupLocation(), lastText_))
    {
        return;
    }
    const juce::String text(toJson(settings_, lastGoodText_.toStdString()));
    if (!writeReplacing(file_, text))
    {
        return;
    }
    lastModified_ = file_.getLastModificationTime();
    lastSize_ = file_.getSize();
    lastText_ = text;
    lastGoodText_ = text;
    unsavedChanges_.clear();
}

bool UserSettingsFile::holdsUnreadableText() const
{
    return lastText_.isNotEmpty() && lastText_ != lastGoodText_;
}

juce::File UserSettingsFile::backupLocation() const
{
    return file_.getSiblingFile(file_.getFileName() + ".bak");
}

juce::File UserSettingsFile::defaultLocation()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("GuitarComposer")
        .getChildFile("settings.json");
}

} // namespace guitarcomposer::plugin
