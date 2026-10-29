// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/UserSettingsFile.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr int kNoWait = 0;
constexpr int kFileLockTimeoutOnCloseMs = 500;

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

UserSettingsFile::~UserSettingsFile()
{
    if (hasUnsavedChanges())
    {
        readLatestAndWriteUnsaved(kFileLockTimeoutOnCloseMs);
    }
}

UserSettings UserSettingsFile::current() const
{
    return read([](const UserSettings& stored) { return stored; });
}

bool UserSettingsFile::update(const Change& change)
{
    const juce::ScopedLock scoped(lock_);
    auto edited = settings_;
    change(edited);
    if (edited == settings_)
    {
        return false;
    }
    settings_ = std::move(edited);
    readLatestAndWriteUnsaved(kNoWait);
    return true;
}

bool UserSettingsFile::reload()
{
    const juce::ScopedLock scoped(lock_);
    return hasUnsavedChanges() ? readLatestAndWriteUnsaved(kNoWait) : readLatest();
}

bool UserSettingsFile::readLatest()
{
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
    auto merged = *read;
    applyChanges(merged, saved_, settings_);
    saved_ = *std::move(read);
    const bool changed = merged != settings_;
    settings_ = std::move(merged);
    return changed;
}

bool UserSettingsFile::readLatestAndWriteUnsaved(const int lockTimeoutMs)
{
    if (!fileLock_.enter(lockTimeoutMs))
    {
        return readLatest();
    }
    const bool changed = readLatest();
    writeUnsaved();
    fileLock_.exit();
    return changed;
}

void UserSettingsFile::writeUnsaved()
{
    if (!hasUnsavedChanges())
    {
        return;
    }
    if (holdsUnreadableText() && !writeReplacing(backupLocation(), lastText_))
    {
        return;
    }
    const juce::String text(toJson(settings_, lastGoodText_.toStdString()));
    if (!writeReplacing(file_, text))
    {
        return;
    }
    lastText_ = text;
    lastGoodText_ = text;
    saved_ = settings_;
}

bool UserSettingsFile::hasUnsavedChanges() const
{
    return settings_ != saved_;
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
