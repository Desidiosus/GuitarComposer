// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Sketch.h"

#include <cstddef>
#include <optional>

namespace guitarcomposer::plugin
{

/// The tab left of where a section was removed, or the new first tab
sketch::SectionId leftOfRemoved(const sketch::Sketch& sketch, std::size_t removedIndex);
/// Opens the section one undo or redo changed, or the tab left of where it was when the step removed it.
sketch::SectionId openAfterHistory(const sketch::Sketch& sketch, sketch::SectionId open,
                                   const std::optional<sketch::ChangedSection>& changed);
/// Keeps \p open while it exists, otherwise opens the first section.
sketch::SectionId stillOpen(const sketch::Sketch& sketch, sketch::SectionId open);

} // namespace guitarcomposer::plugin
