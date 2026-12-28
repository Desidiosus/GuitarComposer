// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PendingSectionEdit.h"

#include "plugin/PluginProcessor.h"

namespace guitarcomposer::plugin
{

PendingSectionEdit::PendingSectionEdit(GuitarComposerProcessor& processor, const std::string_view stepName,
                                       const session::PendingEditKind kind)
    : processor_(processor), kind_(kind)
{
    processor_.changeProject(
        [&](Project& project)
        {
            project.startPendingEdit(stepName, kind);
            return false;
        });
}

PendingSectionEdit::~PendingSectionEdit()
{
    processor_.changeProject([this](Project& project) { return project.endPendingEdit(kind_); });
}

bool PendingSectionEdit::isPending() const
{
    const juce::ScopedLock lock(processor_.stateLock_);
    return processor_.project_.hasPendingEdit(kind_);
}

void PendingSectionEdit::change(const std::function<void(session::Section&)>& change)
{
    processor_.changeProject([this, &change](Project& project) { return project.changePendingEdit(kind_, change); });
}

void PendingSectionEdit::keep()
{
    processor_.changeProject([](Project& project) { return project.keepEditInsteadOfCancelling(); });
}

} // namespace guitarcomposer::plugin
