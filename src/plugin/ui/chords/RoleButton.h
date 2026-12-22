// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/session/Section.h"
#include "plugin/ui/components/SwatchMenu.h"
#include "plugin/ui/components/ValueChoice.h"

#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

using RoleButton = ValueChoice<std::optional<session::SectionRole>, SwatchMenu>;

std::vector<RoleButton::Entry> roleEntries();

} // namespace guitarcomposer::plugin
