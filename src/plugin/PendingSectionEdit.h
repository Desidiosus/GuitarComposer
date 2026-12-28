// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/History.h"
#include "engine/session/Session.h"

#include <functional>
#include <string_view>

namespace guitarcomposer::plugin
{

class GuitarComposerProcessor;

/// Kept or cancelled when destroyed, as its session::PendingEditKind says. It can end earlier, and then does nothing.
class PendingSectionEdit
{
  public:
    PendingSectionEdit(GuitarComposerProcessor& processor, std::string_view stepName, session::PendingEditKind kind);
    ~PendingSectionEdit();
    PendingSectionEdit(const PendingSectionEdit&) = delete;
    PendingSectionEdit& operator=(const PendingSectionEdit&) = delete;

    [[nodiscard]] bool isPending() const;
    void change(const std::function<void(session::Section&)>& change);
    /// Only for a session::PendingEditKind::CancelledAtEnd edit.
    void keep();

  private:
    GuitarComposerProcessor& processor_;
    session::PendingEditKind kind_;
};

} // namespace guitarcomposer::plugin
