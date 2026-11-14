// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Section.h"
#include "plugin/ui/components/SwatchMenu.h"
#include "plugin/ui/components/ValueChoice.h"

#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

using RoleButton = ValueChoice<std::optional<sketch::SectionRole>, SwatchMenu>;

std::vector<RoleButton::Entry> roleEntries();

} // namespace guitarcomposer::plugin
