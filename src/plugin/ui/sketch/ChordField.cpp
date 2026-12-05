// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/ui/sketch/ChordField.h"

#include "plugin/Utf8Text.h"
#include "plugin/sketch/ChordText.h"
#include "plugin/ui/FieldLook.h"
#include "plugin/ui/Theme.h"

#include <utility>

namespace guitarcomposer::plugin
{

namespace
{

constexpr std::int32_t kPauseMilliseconds = 700;

} // namespace

ChordField::ChordField(Callbacks callbacks) : callbacks_(std::move(callbacks)), pause_([this] { checkAfterPause(); })
{
    setMultiLine(false);
    setSelectAllWhenFocused(true);
    onReturnKey = [this] { commit(Commit::Stay); };
    onEscapeKey = [this]
    {
        close();
        callbacks_.finished();
    };
    onFocusLost = [this] { commit(Commit::Quietly); };
    onTextChange = [this] { checkWhileTyping(); };
}

void ChordField::open(const std::size_t index, const std::string& opened, const Placement& placement)
{
    index_ = index;
    opened_ = opened;
    pause_.stopTimer();
    clearProblem();
    setText(textOf(opened_), juce::dontSendNotification);
    place(placement);
    setVisible(true);
    enterModalState();
    selectAll();
}

void ChordField::place(const Placement& placement)
{
    setBounds(placement.bounds);
    const auto font = chordNameFont(*this);
    applyFontToAllText(font);
    lineUpTextWith(placement.nameArea, font);
}

void ChordField::lineUpTextWith(const juce::Rectangle<float> nameArea, const juce::Font& font)
{
    // A block centres its name's whole line on the name area, and the line is taller than the area.
    const auto lineTop = nameArea.getCentreY() - font.getHeight() / 2;
    const auto border = getBorder();
    setIndents(juce::roundToInt(nameArea.getX()) - border.getLeft(), juce::roundToInt(lineTop) - border.getTop());
}

void ChordField::commitQuietly()
{
    commit(Commit::Quietly);
}

void ChordField::inputAttemptWhenModal()
{
    commitAfterThisClick();
}

void ChordField::commitAfterThisClick()
{
    juce::MessageManager::callAsync(
        [field = juce::Component::SafePointer(this)]
        {
            if (field != nullptr)
            {
                field->commitQuietly();
            }
        });
}

void ChordField::close()
{
    exitModalState();
    index_.reset();
    pause_.stopTimer();
    popup_.dismiss();
    setVisible(false);
}

void ChordField::closeUnlessCommitting()
{
    if (!committing_)
    {
        close();
    }
}

std::optional<std::size_t> ChordField::index() const
{
    return index_;
}

bool ChordField::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::tabKey)
    {
        commit(Commit::Next);
        return true;
    }
    return TextEditor::keyPressed(key);
}

void ChordField::commit(const Commit how)
{
    if (!index_)
    {
        return;
    }
    pause_.stopTimer();
    const std::size_t index = *index_;
    if (how == Commit::Quietly && getText().trim().isEmpty())
    {
        close();
        return;
    }
    const auto problem = [&]
    {
        const juce::ScopedValueSetter ownEdit(committing_, true);
        return callbacks_.typed(index, getText().toStdString(), opened_);
    }();
    if (problem)
    {
        if (how == Commit::Quietly)
        {
            close();
        }
        else
        {
            showProblem(*problem);
        }
        return;
    }
    if (how == Commit::Next)
    {
        callbacks_.tabbed(index);
        return;
    }
    close();
    if (how == Commit::Stay)
    {
        callbacks_.finished();
    }
}

void ChordField::checkWhileTyping()
{
    pause_.stopTimer();
    if (const auto problem = typingStartProblem(getText().toStdString()))
    {
        showProblem(*problem);
        return;
    }
    clearProblem();
    pause_.startTimer(kPauseMilliseconds);
}

void ChordField::checkAfterPause()
{
    pause_.stopTimer();
    if (!index_)
    {
        return;
    }
    if (const auto problem = callbacks_.checked(*index_, getText().toStdString(), opened_))
    {
        showProblem(*problem);
    }
}

void ChordField::showProblem(const std::string& message)
{
    showFieldProblem(*this, true);
    popup_.show(*this, textOf(message));
}

void ChordField::clearProblem()
{
    popup_.dismiss();
    showFieldProblem(*this, false);
}

} // namespace guitarcomposer::plugin
