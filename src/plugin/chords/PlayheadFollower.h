// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "plugin/chords/ChordRowLayout.h"

#include <optional>

namespace guitarcomposer::plugin
{

class PlayheadFollower
{
  public:
    /// Returns the left edge to scroll the view to.
    float update(const ChordRowLayout& layout, double playheadBeats, const RowSpan& view);
    /// Until the next update, scrolling doesn't count as scrolling away.
    void pause();

  private:
    bool following_ = true;
    std::optional<float> expectedViewLeft_;
};

} // namespace guitarcomposer::plugin
