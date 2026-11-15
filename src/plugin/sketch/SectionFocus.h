// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Sketch.h"

#include <cstddef>
#include <optional>

namespace guitarcomposer::plugin
{

sketch::SectionId leftOfRemoved(const sketch::Sketch& sketch, std::size_t removedIndex);
sketch::SectionId openAfterHistory(const sketch::Sketch& sketch, sketch::SectionId open,
                                   const std::optional<sketch::ChangedSection>& changed);
/// Falls back to the first section.
sketch::SectionId stillOpen(const sketch::Sketch& sketch, sketch::SectionId open);

} // namespace guitarcomposer::plugin
