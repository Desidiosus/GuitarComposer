// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/PendingSectionEdit.h"

#include "plugin/state/ProjectStore.h"

namespace guitarcomposer::plugin
{

PendingSectionEdit::PendingSectionEdit(ProjectStore& store, const std::string_view stepName,
                                       const session::PendingEditKind kind)
    : store_(store), kind_(kind)
{
    store_.startPendingEdit(stepName, kind);
}

PendingSectionEdit::~PendingSectionEdit()
{
    end();
}

bool PendingSectionEdit::isPending() const
{
    return store_.read([this](const ProjectState& project) { return project.history.hasPendingEdit(kind_); });
}

void PendingSectionEdit::change(const std::function<void(session::Section&)>& change)
{
    store_.changePendingEdit(kind_, change);
}

void PendingSectionEdit::keep()
{
    store_.keepEditInsteadOfCancelling();
}

void PendingSectionEdit::end()
{
    store_.endPendingEdit(kind_);
}

} // namespace guitarcomposer::plugin
