// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/chords/ChordPlacement.h"
#include "plugin/chords/RepeatHint.h"
#include "plugin/midi/MidiFileImport.h"
#include "plugin/ui/Hint.h"
#include "plugin/ui/chords/ChordRow.h"
#include "plugin/ui/chords/ChordRowHint.h"
#include "plugin/ui/chords/ChordRowStyle.h"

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
constexpr std::string_view kAddRestAction = "Click to add a bar of rest";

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
    const auto drop = incomingDrag == IncomingDrag::MidiFile ? insertDropAt(layout_, x)
                                                             : replaceOrInsertDropAt(layout_, model_.section, x);
    if (drop.kind == DropKind::Replace)
    {
        return {
            .hit = {.kind = RowHitKind::Block, .index = drop.index}, .insertDrop = {}, .incomingDrag = incomingDrag};
    }
    const bool atEndSign = signAt(layout_, drop.index) && x < layout_.sectionEnd;
    if (drop.index >= layout_.blocks.size() && layout_.addBlockButton && !atEndSign)
    {
        return {.hit = {.kind = RowHitKind::AddBlockButton, .index = drop.index},
                .insertDrop = {},
                .incomingDrag = incomingDrag};
    }
    return {.hit = {.kind = RowHitKind::Gap, .index = drop.index}, .insertDrop = drop, .incomingDrag = incomingDrag};
}

std::optional<Hint> ChordRow::signDropHint() const
{
    return drag_.kind == DragKind::Move ? signDropHintForRowDrag() : signHintForHover();
}

std::optional<Hint> ChordRow::signDropHintForRowDrag() const
{
    if (!drag_.drop)
    {
        return std::nullopt;
    }
    const auto count = drag_.dragged.size();
    const auto action = dragAction(count, drag_.copying);
    const auto text = repeatDropHint(model_.section, model_.slotTexts, *drag_.drop, action,
                                     drag_.copying ? std::span<const std::size_t>{} : drag_.dragged);
    return hintWith(chordsLabel(count), text);
}

std::string_view ChordRow::hoverAction() const
{
    switch (hover_.incomingDrag)
    {
    case IncomingDrag::Chord:
        return kAddChordAction;
    case IncomingDrag::MidiFile:
        return kAddFileAction;
    case IncomingDrag::None:
        break;
    }
    return kAddRestAction;
}

std::optional<Hint> ChordRow::signHintForHover() const
{
    const auto drop = hoveredGapDrop();
    if (!drop)
    {
        return std::nullopt;
    }
    return hintWith(kHintLabel, repeatDropHint(model_.section, model_.slotTexts, *drop, hoverAction(), {}));
}

std::optional<RowDrop> ChordRow::hoveredGapDrop() const
{
    return hover_.hit.kind == RowHitKind::Gap ? hover_.insertDrop : std::nullopt;
}

std::optional<RowDrop> ChordRow::rejectedInsertDrop() const
{
    if (drag_.rejected)
    {
        return drag_.drop;
    }
    return incoming_.preview ? std::nullopt : incoming_.drop;
}

std::optional<RowDrop> ChordRow::openedGapDrop() const
{
    return hoveredGapDrop().or_else([this] { return rejectedInsertDrop(); });
}

std::optional<RowDrop> ChordRow::insertButtonDrop() const
{
    return hover_.insertDrop.or_else([this] { return rejectedInsertDrop(); });
}

float ChordRow::signOffsetX(const RowSign& sign) const
{
    const auto drop = openedGapDrop();
    if (!drop || drop->index != sign.index)
    {
        return 0.0f;
    }
    const auto line = insertLine(*drop);
    return drop->segmentSource == progression::SegmentSource::PreviousSlot ? line.rightShift : -line.leftShift;
}

std::optional<SignKind> ChordRow::hintedSign() const
{
    if (drag_.sign)
    {
        return drag_.sign->from.kind;
    }
    if (hover_.hit.kind != RowHitKind::Sign)
    {
        return std::nullopt;
    }
    return signAt(layout_, hover_.hit.index).transform([](const RowSign& sign) { return sign.kind; });
}

std::optional<Hint> ChordRow::signHint() const
{
    const auto kind = hintedSign();
    if (!kind)
    {
        return std::nullopt;
    }
    const auto label = *kind == SignKind::RepeatStart ? kRepeatStartLabel : kRepeatEndLabel;
    if (const auto* signDrag = currentSignDrag(); signDrag && *kind == SignKind::RepeatEnd)
    {
        if (const auto text = heldEndSignHint(model_.section, model_.songMeter, signDrag->target.index))
        {
            return Hint{.label = label, .text = textOf(*text)};
        }
    }
    const auto& repeat = model_.section.repeat;
    const bool clickOpensCount = *kind == SignKind::RepeatEnd && !drag_.sign && repeat;
    const auto passCount = clickOpensCount ? std::optional(repeat->passCount) : std::nullopt;
    auto text = repeatSignHint(playing_, passCount);
    if (const auto barErrorText = barErrorHint(model_.section, model_.songMeter, *kind); barErrorText && !drag_.sign)
    {
        text = *barErrorText + " " + text;
    }
    return Hint{.label = label, .text = textOf(text)};
}

std::optional<std::size_t> ChordRow::replacedSlot() const
{
    if (drag_.drop && drag_.drop->kind == DropKind::Replace)
    {
        return drag_.drop->index;
    }
    if (hover_.incomingDrag != IncomingDrag::None && hover_.hit.kind == RowHitKind::Block)
    {
        return hover_.hit.index;
    }
    return std::nullopt;
}

bool ChordRow::isInterestedInDragSource(const SourceDetails& details)
{
    return !draggedChordsIn(details.description).empty();
}

void ChordRow::itemDragEnter(const SourceDetails& details)
{
    setIncomingChords(draggedChordsIn(details.description));
    setIncomingDragX(static_cast<float>(details.localPosition.x));
}

void ChordRow::itemDragMove(const SourceDetails& details)
{
    setIncomingDragX(static_cast<float>(details.localPosition.x));
    autoScrollAt(details.localPosition.toFloat());
}

RowDrop ChordRow::incomingDropAt(const float x) const
{
    return incoming_.chords.size() > 1 ? insertDropAt(layout_, x) : replaceOrInsertDropAt(layout_, model_.section, x);
}

void ChordRow::setIncomingDragX(const float x)
{
    if (incoming_.chords.size() > 1)
    {
        setHover({.hit = {}, .insertDrop = {}, .incomingDrag = IncomingDrag::Chord});
        setIncomingDrop(incomingDropAt(x));
        return;
    }
    setHover(dropHoverAt(x, IncomingDrag::Chord));
}

void ChordRow::endIncomingDrag()
{
    setIncomingChords({});
    setHover({});
}

void ChordRow::itemDragExit(const SourceDetails&)
{
    endIncomingDrag();
}

void ChordRow::itemDropped(const SourceDetails& details)
{
    const auto drop = incomingDropAt(static_cast<float>(details.localPosition.x));
    endIncomingDrag();
    if (const auto dropped = callbacks_.onChordsDrop(drop, draggedChordsIn(details.description)); dropped && !playing_)
    {
        scrollBlockIntoView(dropped->first);
    }
    // The next key press is meant for the chord row.
    grabKeyboardFocus();
}

void ChordRow::setIncomingChords(const std::span<const DraggedChord> chords)
{
    incoming_ = {.chords = {chords.begin(), chords.end()}, .texts = {}, .drop = {}, .preview = {}};
    for (const auto& chord : chords)
    {
        incoming_.texts.push_back(shapedText(chord.text, false));
    }
    updateSize();
    repaint();
}

void ChordRow::setIncomingDrop(const RowDrop drop)
{
    if (drop != incoming_.drop)
    {
        incoming_.drop = drop;
        updateIncomingPreview();
        updateSize();
        layOutRepeatCount();
        repaint();
    }
}

void ChordRow::updateIncomingPreview()
{
    incoming_.preview.reset();
    if (incoming_.drop)
    {
        auto section = model_.section;
        if (const auto dropped = dropChords(section, *incoming_.drop, chordsOf(incoming_.chords), model_.songMeter))
        {
            incoming_.preview = DropPreview{.layout = layoutOf(section), .changes = {.insertedSlots = *dropped}};
        }
    }
}

bool ChordRow::isInterestedInFileDrag(const juce::StringArray& files)
{
    return firstMidiFile(files).has_value();
}

void ChordRow::fileDragEnter(const juce::StringArray&, const std::int32_t, const std::int32_t)
{
    repeatCount_.closePopup();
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
    if (const auto midi = firstMidiFile(files); midi && callbacks_.onFileDrop)
    {
        callbacks_.onFileDrop(*midi, drop);
    }
    grabKeyboardFocus();
}

} // namespace guitarcomposer::plugin
