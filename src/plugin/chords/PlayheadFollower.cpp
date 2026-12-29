// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/PlayheadFollower.h"

namespace guitarcomposer::plugin
{

float PlayheadFollower::update(const ChordRowLayout& layout, const double playheadBeats, const RowSpan& view)
{
    const bool playheadInView = view.contains(xAt(layout, playheadBeats));
    const bool userScrolled = expectedViewLeft_ && expectedViewLeft_ != view.left;
    following_ = playheadInView || (following_ && !userScrolled);
    if (playheadInView || !following_)
    {
        expectedViewLeft_ = view.left;
        return view.left;
    }
    // The view stops at the end of the row, so its new left edge isn't known yet.
    expectedViewLeft_.reset();
    return scrolledToPlayhead(layout, playheadBeats, view.width);
}

void PlayheadFollower::pause()
{
    expectedViewLeft_.reset();
}

} // namespace guitarcomposer::plugin
