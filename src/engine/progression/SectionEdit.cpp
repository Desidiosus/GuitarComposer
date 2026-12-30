// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/progression/SectionEdit.h"

#include "engine/math/FloatCompare.h"
#include "engine/progression/Repeat.h"
#include "engine/progression/Slots.h"
#include "engine/progression/SlotsDetail.h"

#include <algorithm>
#include <utility>

namespace guitarcomposer::progression
{

namespace
{

bool isRestOrPlayable(const std::optional<Chord>& chord)
{
    return !chord || hasPlayableNotes(*chord);
}

bool tryEdit(session::Section& section, const InsertBar& edit, const theory::Meter& songMeter)
{
    const double lengthBeats = std::min(barLengthInBeatsAt(section, edit.index, songMeter), kMaxSlotBeats);
    if (!isRestOrPlayable(edit.chord) || !isValidSlotLength(lengthBeats))
    {
        return false;
    }
    return detail::insertSlotUnchecked(section, edit.index, {.chord = edit.chord, .lengthBeats = lengthBeats},
                                       edit.segmentSource);
}

bool tryEdit(session::Section& section, const ReplaceChord& edit, const theory::Meter&)
{
    if (edit.index >= section.slots.size() || !isRestOrPlayable(edit.chord))
    {
        return false;
    }
    section.slots[edit.index].chord = edit.chord;
    return true;
}

bool tryEdit(session::Section& section, const DeleteSlots& edit, const theory::Meter&)
{
    detail::removeSlots(section, edit.indices);
    return true;
}

bool isLastSlotAfterRepeat(const session::Section& section, const std::size_t index)
{
    const bool last = index + 1 == section.slots.size();
    return last && (!section.repeat || index >= section.repeat->end());
}

bool tryEdit(session::Section& section, const CutSlots& edit, const theory::Meter&)
{
    auto cut = detail::indicesInRange(section, edit.indices);
    while (!cut.empty() && isLastSlotAfterRepeat(section, cut.back()))
    {
        section.slots.pop_back();
        cut.pop_back();
    }
    for (const auto index : cut)
    {
        section.slots[index].chord.reset();
    }
    return true;
}

bool tryEdit(session::Section& section, const MultiplySlotLengths& edit, const theory::Meter&)
{
    for (const auto index : detail::indicesInRange(section, edit.indices))
    {
        double& lengthBeats = section.slots[index].lengthBeats;
        lengthBeats *= edit.factor;
        if (!isValidSlotLength(lengthBeats) ||
            (lengthBeats < edit.minSlotBeats && !math::almostEqual(lengthBeats, edit.minSlotBeats)))
        {
            return false;
        }
    }
    return true;
}

bool tryEdit(session::Section& section, const SetPassCount& edit, const theory::Meter&)
{
    if (!section.repeat)
    {
        return false;
    }
    section.repeat->passCount = edit.passCount;
    return isValidRepeat(*section.repeat, section.slots.size());
}

} // namespace

EditResult applyEdit(const session::Section& section, const SectionEdit& edit, const theory::Meter& songMeter)
{
    auto edited = section;
    const bool allowed =
        std::visit([&](const auto& sectionEdit) { return tryEdit(edited, sectionEdit, songMeter); }, edit);
    if (!allowed || !detail::canLengthenBy(section, edited.lengthBeats() - section.lengthBeats(), songMeter))
    {
        return {.outcome = EditOutcome::Rejected, .section = section};
    }
    if (edited == section)
    {
        return {.outcome = EditOutcome::Unchanged, .section = section};
    }
    return {.outcome = EditOutcome::Changed, .section = std::move(edited)};
}

EditOutcome applyEditInPlace(session::Section& section, const SectionEdit& edit, const theory::Meter& songMeter)
{
    auto [outcome, edited] = applyEdit(section, edit, songMeter);
    section = std::move(edited);
    return outcome;
}

bool canInsertBar(const session::Section& section, const std::size_t index, const theory::Meter& songMeter)
{
    return applyEdit(section, InsertBar{.index = index}, songMeter).outcome == EditOutcome::Changed;
}

} // namespace guitarcomposer::progression
