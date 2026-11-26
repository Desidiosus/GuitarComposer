// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/Constants.h"

#include <bitset>
#include <cstddef>
#include <cstdint>

namespace guitarcomposer::plugin
{

using NoteSet = std::bitset<theory::kMidiNoteCount>;

template <typename Visit> void forEachNote(const NoteSet& notes, Visit&& visit)
{
    for (std::size_t note = 0; note < notes.size(); ++note)
    {
        if (notes.test(note))
        {
            visit(static_cast<std::int32_t>(note));
        }
    }
}

} // namespace guitarcomposer::plugin
