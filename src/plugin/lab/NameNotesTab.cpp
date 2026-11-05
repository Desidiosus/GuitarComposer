// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/NameNotesTab.h"

#include "engine/theory/Naming.h"
#include "plugin/EmbeddedData.h"
#include "plugin/PluginProcessor.h"
#include "plugin/StateValues.h"

#include <cstdint>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::int32_t kLowestKey = theory::kMiddleC - 2 * theory::kSemitonesPerOctave;
constexpr std::int32_t kHighestKey = theory::kMiddleC + 3 * theory::kSemitonesPerOctave;
constexpr std::int32_t kMiddleCOctave = 4;
constexpr std::int32_t kHeldNoteChecksPerSecond = 10;

std::string ruleText(const theory::ChordName& name)
{
    switch (name.rule)
    {
    case theory::NameRule::Dictionary:
        return "matches \"" + name.quality->id + "\" in the dictionary" +
               (name.exactMatch ? "" : ", minus some optional notes");
    case theory::NameRule::SingleNote:
        return "single note";
    case theory::NameRule::Dyad:
        return "two notes, named as an interval";
    case theory::NameRule::Octave:
        return "the same note in different octaves";
    case theory::NameRule::TriadPlusExtras:
        return "not in the dictionary, so named as a triad with extra notes";
    case theory::NameRule::Unknown:
        break;
    }
    return "not in the dictionary and has no triad to name it by";
}

} // namespace

class NameNotesTab::ToggleKeyboard final : public juce::MidiKeyboardComponent
{
  public:
    ToggleKeyboard(juce::MidiKeyboardState& keyboardState, NameNotesTab& owner)
        : MidiKeyboardComponent(keyboardState, horizontalKeyboard), tab_(owner)
    {
        setAvailableRange(kLowestKey, kHighestKey);
    }

    bool mouseDownOnKey(const std::int32_t note, const juce::MouseEvent&) override
    {
        tab_.toggle(note);
        return false;
    }

    bool mouseDraggedToKey(std::int32_t, const juce::MouseEvent&) override { return false; }

    void drawWhiteNote(const std::int32_t note, juce::Graphics& g, const juce::Rectangle<float> area, const bool isDown,
                       const bool isOver, const juce::Colour lineColour, const juce::Colour textColour) override
    {
        MidiKeyboardComponent::drawWhiteNote(note, g, area, isDown || tab_.isLit(note), isOver, lineColour, textColour);
    }

    void drawBlackNote(const std::int32_t note, juce::Graphics& g, const juce::Rectangle<float> area, const bool isDown,
                       const bool isOver, const juce::Colour noteFillColour) override
    {
        MidiKeyboardComponent::drawBlackNote(note, g, area, isDown || tab_.isLit(note), isOver, noteFillColour);
    }

  private:
    NameNotesTab& tab_;
};

NameNotesTab::NameNotesTab(LabContext& labContext)
    : LabTab(labContext), keyboard_(std::make_unique<ToggleKeyboard>(keyboardState_, *this)),
      actions_(labContext, [this] { return currentClip(); })
{
    hint_.setText("Click keys to add or remove notes, or play them on a MIDI keyboard.", juce::dontSendNotification);
    clearButton_.onClick = [this]
    {
        selected_.clear();
        storeSelection();
        update();
    };
    makeReadout(result_);

    for (auto* component :
         std::initializer_list<Component*>{&hint_, keyboard_.get(), &clearButton_, &actions_, &result_})
    {
        addAndMakeVisible(component);
    }

    keyboard_->setOctaveForMiddleC(kMiddleCOctave);
    refresh();
}

void NameNotesTab::visibilityChanged()
{
    LabTab::visibilityChanged();
    if (isShowing())
    {
        startTimerHz(kHeldNoteChecksPerSecond);
    }
    else
    {
        stopTimer();
    }
}

NameNotesTab::~NameNotesTab()
{
    stopTimer();
}

void NameNotesTab::refresh()
{
    selected_.clear();
    for (const auto& token : spaceSeparated(labProperty(ids::kNameNotesSelection).toString()))
    {
        selected_.insert(token.getIntValue());
    }

    update();
}

void NameNotesTab::timerCallback()
{
    const auto held = context_.processor.heldInputNotes();
    if (held == heldInput_)
    {
        return;
    }
    heldInput_ = held;
    update();
}

void NameNotesTab::toggle(const std::int32_t note)
{
    if (!selected_.erase(note))
    {
        selected_.insert(note);
    }
    storeSelection();
    update();
}

bool NameNotesTab::isLit(const std::int32_t note) const
{
    return selected_.contains(note) || heldInput_[static_cast<std::size_t>(note)];
}

std::vector<std::int32_t> NameNotesTab::currentNotes() const
{
    std::vector<std::int32_t> notes;
    for (std::int32_t note = 0; note < theory::kMidiNoteCount; ++note)
    {
        if (isLit(note))
        {
            notes.push_back(note);
        }
    }
    return notes;
}

void NameNotesTab::storeSelection() const
{
    juce::StringArray tokens;
    for (const std::int32_t note : selected_)
    {
        tokens.add(juce::String(note));
    }
    storeLab({{ids::kNameNotesSelection, tokens.joinIntoString(" ")}});
}

void NameNotesTab::update()
{
    keyboard_->repaint();
    const auto notes = currentNotes();
    if (notes.empty())
    {
        cancelAnalysis();
        name_.clear();
        result_.setText("", false);
        return;
    }

    runAnalysis<Naming>([notes, &catalogue = embeddedCatalogue(), options = context_.processor.displayOptions()]
                        { return nameOf(notes, catalogue, options); },
                        [this](Naming naming)
                        {
                            name_ = std::move(naming.name);
                            result_.setText(juce::String(naming.text), false);
                        });
}

NameNotesTab::Naming NameNotesTab::nameOf(const std::vector<std::int32_t>& notes, const theory::Catalogue& catalogue,
                                          const theory::DisplayOptions& options)
{
    const auto named = theory::nameNotes(theory::NoteInput::fromMidi(notes), catalogue, {}, options);

    const auto pitchText = [&](const std::int32_t note)
    {
        const auto spelled = theory::spell(note % theory::kSemitonesPerOctave, {}, options.spelling);
        return theory::formatPitch(theory::Pitch::fromMidi(note, spelled), options.accidentals, options.octaves);
    };
    const auto pitches = joined(notes | std::views::transform(pitchText), " ");

    return {.name = named->text, .text = named->text + "\n\nRule:   " + ruleText(*named) + "\nNotes:  " + pitches};
}

std::optional<MidiClip> NameNotesTab::currentClip() const
{
    const auto notes = currentNotes();
    if (notes.empty())
    {
        return std::nullopt;
    }
    return MidiClip{.name = juce::String(name_), .chords = {notes}, .beatsPerChord = 4.0};
}

void NameNotesTab::resized()
{
    auto area = getLocalBounds().reduced(10);
    hint_.setBounds(area.removeFromTop(24));
    keyboard_->setBounds(area.removeFromTop(90));
    area.removeFromTop(8);
    auto row = area.removeFromTop(32);
    clearButton_.setBounds(row.removeFromLeft(80));
    row.removeFromLeft(8);
    actions_.setBounds(row);
    area.removeFromTop(8);
    result_.setBounds(area);
}

} // namespace guitarcomposer::plugin
