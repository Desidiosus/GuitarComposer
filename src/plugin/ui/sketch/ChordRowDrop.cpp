// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/midi/MidiFileImport.h"
#include "plugin/sketch/RepeatHint.h"
#include "plugin/sketch/ScaleChips.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/sketch/ChordRow.h"
#include "plugin/ui/sketch/ChordRowHint.h"
#include "plugin/ui/sketch/ChordRowStyle.h"

#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::string_view kAddChordAction = "Drop it to add it";
constexpr std::string_view kAddFileAction = "Drop it to add its chords";

std::string dragAction(const std::size_t count, const bool copying)
{
    const auto verb = copying ? "copy" : "move";
    return count > 1 ? std::format("Drop them to {} them", verb) : std::format("Drop it to {} it", verb);
}

std::optional<Hint> hintWith(const juce::String& label, const std::optional<std::string>& text)
{
    return text.transform([&label](const std::string& words) { return Hint{.label = label, .text = textOf(words)}; });
}

} // namespace

ChordRow::Hover ChordRow::dropHoverAt(const float x, const IncomingDrag incomingDrag) const
{
    const auto drop =
        incomingDrag == IncomingDrag::MidiFile ? insertDropAt(layout_, x) : dropTargetAt(layout_, model_.section, x);
    if (drop.kind == DropKind::Replace)
    {
        return {.target = {.hit = RowHit::Block, .index = drop.index}, .offered = {}, .incomingDrag = incomingDrag};
    }
    const bool atEndSign = signAt(layout_, drop.index) && x < layout_.sectionEnd;
    if (drop.index >= layout_.blocks.size() && layout_.ghost && !atEndSign)
    {
        return {.target = {.hit = RowHit::Ghost, .index = drop.index}, .offered = {}, .incomingDrag = incomingDrag};
    }
    return {.target = {.hit = RowHit::Gap, .index = drop.index}, .offered = drop, .incomingDrag = incomingDrag};
}

std::optional<Hint> ChordRow::signDropHint() const
{
    return drag_.kind == DragKind::Move ? signDropHintForRowDrag() : signDropHintForIncomingDrag();
}

std::optional<Hint> ChordRow::signDropHintForRowDrag() const
{
    if (!drag_.insertUnderPointer)
    {
        return std::nullopt;
    }
    const auto count = drag_.dragged.size();
    const auto action = dragAction(count, drag_.copying);
    const auto text = repeatDropHint(model_.section, model_.slotTexts, *drag_.insertUnderPointer, action,
                                     drag_.copying ? std::span<const std::size_t>{} : drag_.dragged);
    return hintWith(chordsLabel(count), text);
}

std::optional<Hint> ChordRow::signDropHintForIncomingDrag() const
{
    const auto& offered = hover_.offered;
    if (hover_.incomingDrag == IncomingDrag::None || !offered)
    {
        return std::nullopt;
    }
    const auto action = hover_.incomingDrag == IncomingDrag::MidiFile ? kAddFileAction : kAddChordAction;
    const auto text = repeatDropHint(model_.section, model_.slotTexts, *offered, action, {});
    return hintWith(kHintLabel, text);
}

std::optional<RowDrop> ChordRow::hoveredGapDrop() const
{
    return hover_.target.hit == RowHit::Gap ? hover_.offered : std::nullopt;
}

float ChordRow::signOffsetX(const RowSign& sign) const
{
    const auto drop = hoveredGapDrop();
    if (!drop || drop->index != sign.boundary)
    {
        return 0.0f;
    }
    return drop->segmentSource == sketch::SegmentSource::PreviousSlot ? kHoveredGapOffset : -kHoveredGapOffset;
}

std::optional<std::size_t> ChordRow::replacedSlot() const
{
    if (drag_.drop && drag_.drop->kind == DropKind::Replace)
    {
        return drag_.drop->index;
    }
    if (hover_.incomingDrag != IncomingDrag::None && hover_.target.hit == RowHit::Block)
    {
        return hover_.target.index;
    }
    return std::nullopt;
}

bool ChordRow::isInterestedInDragSource(const SourceDetails& details)
{
    return details.description == kScaleChipDragDescription;
}

void ChordRow::itemDragEnter(const SourceDetails& details)
{
    setHover(dropHoverAt(static_cast<float>(details.localPosition.x), IncomingDrag::Chord));
}

void ChordRow::itemDragMove(const SourceDetails& details)
{
    setHover(dropHoverAt(static_cast<float>(details.localPosition.x), IncomingDrag::Chord));
    autoScrollAt(details.localPosition.toFloat());
}

void ChordRow::itemDragExit(const SourceDetails&)
{
    setHover({});
}

void ChordRow::itemDropped(const SourceDetails& details)
{
    const auto drop = dropTargetAt(layout_, model_.section, static_cast<float>(details.localPosition.x));
    setHover({});
    if (callbacks_.chipDropped)
    {
        callbacks_.chipDropped(drop);
    }
    // The keys should act on the dropped chord.
    grabKeyboardFocus();
}

bool ChordRow::isInterestedInFileDrag(const juce::StringArray& files)
{
    return firstMidiFile(files).has_value();
}

void ChordRow::fileDragMove(const juce::StringArray&, const std::int32_t x, const std::int32_t y)
{
    setHover(dropHoverAt(static_cast<float>(x), IncomingDrag::MidiFile));
    autoScrollAt(juce::Point(x, y).toFloat());
}

void ChordRow::fileDragExit(const juce::StringArray&)
{
    setHover({});
}

void ChordRow::filesDropped(const juce::StringArray& files, const std::int32_t x, const std::int32_t)
{
    const auto drop = insertDropAt(layout_, static_cast<float>(x));
    setHover({});
    if (const auto midi = firstMidiFile(files); midi && callbacks_.fileDropped)
    {
        callbacks_.fileDropped(*midi, drop);
    }
    grabKeyboardFocus();
}

} // namespace guitarcomposer::plugin
