// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/ShapesTab.h"

#include "engine/guitar/CapoSuggestion.h"
#include "engine/guitar/shapes/ShapeGenerator.h"
#include "engine/theory/chords/ChordParser.h"
#include "engine/theory/chords/Naming.h"
#include "engine/theory/pitch/Interval.h"
#include "plugin/EmbeddedData.h"
#include "plugin/PluginProcessor.h"
#include "plugin/guitar/DifficultyLabels.h"
#include "plugin/ui/components/ChordDiagram.h"

#include <algorithm>
#include <cstdint>
#include <ranges>
#include <utility>
#include <variant>

namespace guitarcomposer::plugin
{
namespace
{

constexpr std::int32_t kCellWidth = 116;
constexpr std::int32_t kCellHeight = 178;
constexpr std::int32_t kCaptionHeight = 54;
constexpr std::int32_t kCaptionLineHeight = kCaptionHeight / 3;
constexpr float kCaptionFontHeight = 15.0f;
constexpr auto kColumnSeparator = " \xc2\xb7 ";

std::string difficultyName(const guitar::Difficulty level)
{
    return choiceName(kDifficultyLabels, level).toLowerCase().toStdString();
}

const char* familiarityName(const guitar::Familiarity familiarity)
{
    switch (familiarity)
    {
    case guitar::Familiarity::Familiar:
        return "familiar";
    case guitar::Familiarity::Known:
        return "known";
    case guitar::Familiarity::None:
        break;
    }
    return "";
}

std::string fixed(const double value, const std::int32_t decimals)
{
    return juce::String(value, decimals).toStdString();
}

std::string omittedTones(const guitar::RankedShape& ranked)
{
    return text::joined(ranked.traits.omitted |
                            std::views::transform([](const theory::Interval& interval) { return interval.token(); }),
                        ", ");
}

std::vector<std::string> barreLines(const guitar::RankedShape& ranked)
{
    std::vector<std::string> lines;
    for (const auto& [firstString, lastString, finger] : ranked.fingering.barres)
    {
        lines.push_back("finger " + std::to_string(finger) + " across strings " + std::to_string(firstString + 1) +
                        "-" + std::to_string(lastString + 1) + " at fret " +
                        std::to_string(ranked.shape.frets[static_cast<std::size_t>(firstString)]));
    }
    return lines;
}

} // namespace

class ShapesTab::ShapeGrid final : public Component
{
  public:
    explicit ShapeGrid(ShapesTab& owner) : tab_(owner) {}

    void layOut(const std::int32_t width)
    {
        const std::int32_t rows =
            (static_cast<std::int32_t>(tab_.shapes_.size()) + columns(width) - 1) / columns(width);
        setSize(width, std::max(1, rows) * kCellHeight);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto clip = g.getClipBounds();
        const auto first = rowStart(clip.getY() / kCellHeight);
        const auto last = std::min(tab_.shapes_.size(), rowStart(clip.getBottom() / kCellHeight + 1));
        const bool leftHanded = tab_.context_.processor.userSettings().read([](const UserSettings& settings)
                                                                            { return settings.leftHanded; });
        for (auto index = first; index < last; ++index)
        {
            paintCell(g, index, cellBounds(index), leftHanded);
        }
    }

    [[nodiscard]] juce::Rectangle<std::int32_t> cellBounds(const std::size_t index) const
    {
        const std::int32_t column = static_cast<std::int32_t>(index) % columns(getWidth());
        const std::int32_t row = static_cast<std::int32_t>(index) / columns(getWidth());
        return {column * kCellWidth, row * kCellHeight, kCellWidth, kCellHeight};
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        const std::int32_t column = event.x / kCellWidth;
        if (column >= columns(getWidth()))
        {
            return;
        }
        if (const auto index = rowStart(event.y / kCellHeight) + static_cast<std::size_t>(column);
            index < tab_.shapes_.size())
        {
            tab_.select(index);
        }
    }

  private:
    static std::int32_t columns(const std::int32_t width) { return std::max(1, width / kCellWidth); }

    [[nodiscard]] std::size_t rowStart(const std::int32_t row) const
    {
        return static_cast<std::size_t>(row) * static_cast<std::size_t>(columns(getWidth()));
    }

    void paintCell(juce::Graphics& g, const std::size_t index, const juce::Rectangle<std::int32_t> bounds,
                   const bool leftHanded) const
    {
        if (tab_.selected_ == index)
        {
            g.setColour(juce::Colours::orange);
            g.drawRoundedRectangle(bounds.toFloat().reduced(1.0f), 4.0f, 2.0f);
        }

        const auto& ranked = tab_.shapes_[index];
        const auto ink = findColour(juce::Label::textColourId);
        auto area = bounds.reduced(4);
        auto caption = area.removeFromBottom(kCaptionHeight);
        drawChordDiagram(g, *this, area.toFloat(), ranked.shape, ranked.fingering,
                         {.lines = ink,
                          .nut = ink,
                          .foreground = ink,
                          .root = ink,
                          .background = findColour(juce::ResizableWindow::backgroundColourId),
                          .mirrored = leftHanded,
                          .positionVisible = true,
                          .rootStrings = {}});

        g.setColour(ink);
        g.setFont(juce::FontOptions(kCaptionFontHeight));
        for (const auto& line : captionLines(ranked, index))
        {
            g.drawText(line, caption.removeFromTop(kCaptionLineHeight), juce::Justification::centred);
        }
    }

    static std::vector<juce::String> captionLines(const guitar::RankedShape& ranked, const std::size_t index)
    {
        std::vector lines{"P" + juce::String(index + 1) + "  " + difficultyName(ranked.level)};
        if (ranked.traits.familiarity != guitar::Familiarity::None)
        {
            lines.emplace_back(familiarityName(ranked.traits.familiarity));
        }
        if (!ranked.traits.omitted.empty())
        {
            lines.push_back("no " + juce::String(omittedTones(ranked)));
        }
        return lines;
    }

    ShapesTab& tab_;
};

class ShapesTab::CapoRows final : public juce::ListBoxModel
{
  public:
    explicit CapoRows(ShapesTab& owner) : tab_(owner) {}

    std::int32_t getNumRows() override { return static_cast<std::int32_t>(tab_.capoRows_.size()); }

    void paintListBoxItem(const std::int32_t row, juce::Graphics& g, const std::int32_t width,
                          const std::int32_t height, const bool rowIsSelected) override
    {
        if (row >= 0 && row < getNumRows())
        {
            paintTextRow(g, juce::String(tab_.capoRows_[static_cast<std::size_t>(row)].text), width, height,
                         rowIsSelected);
        }
    }

    void listBoxItemClicked(const std::int32_t row, const juce::MouseEvent&) override
    {
        if (row < 0 || row >= getNumRows())
        {
            return;
        }
        if (const auto capo = tab_.capoRows_[static_cast<std::size_t>(row)].capo)
        {
            tab_.applyCapo(*capo);
        }
    }

  private:
    ShapesTab& tab_;
};

ShapesTab::ShapesTab(LabContext& labContext)
    : LabTab(labContext), actions_(labContext, [this] { return currentClip(); }),
      grid_(std::make_unique<ShapeGrid>(*this)), capoModel_(std::make_unique<CapoRows>(*this))
{
    hint_.setText("Type a chord. Set the tuning, capo and shape limits in the instrument bar.",
                  juce::dontSendNotification);
    input_.setFont(monospaceFont());
    input_.onTextChange = [this]
    {
        storeLab({{ids::kShapesChord, input_.getText()}});
        requestAnalysis();
    };

    viewport_.setViewedComponent(grid_.get(), false);
    viewport_.setScrollBarsShown(true, false);
    makeReadout(details_);
    knownButton_.onClick = [this] { toggleKnown(); };

    capoLabel_.setText("Find a capo for a progression:", juce::dontSendNotification);
    progression_.setFont(monospaceFont());
    progression_.onTextChange = [this]
    {
        storeLab({{ids::kCapoProgression, progression_.getText()}});
        requestCapoRows(embeddedCatalogue(), labGuitarSetup(context_.processor), context_.processor.displayOptions());
    };
    capoList_.setModel(capoModel_.get());
    capoList_.setRowHeight(kTextRowHeight);

    for (auto* component :
         std::initializer_list<Component*>{&hint_, &input_, &chordName_, &actions_, &viewport_, &details_,
                                           &knownButton_, &capoLabel_, &progression_, &capoList_})
    {
        addAndMakeVisible(component);
    }
    refresh();
}

ShapesTab::~ShapesTab()
{
    capoList_.setModel(nullptr);
}

void ShapesTab::refresh()
{
    input_.setText(labProperty(ids::kShapesChord).toString(), juce::dontSendNotification);
    progression_.setText(labProperty(ids::kCapoProgression).toString(), juce::dontSendNotification);
    requestAnalysis();
}

void ShapesTab::applyCapo(const std::int32_t capo) const
{
    context_.processor.store().changeSettings([capo](ProjectSettings& settings)
                                              { settings.instrument = settings.instrument.withCapo(capo); });
}

void ShapesTab::requestAnalysis()
{
    const auto guitarSetup = labGuitarSetup(context_.processor);
    const auto options = context_.processor.displayOptions();
    runAnalysis<Analysis>([chordText = input_.getText().toStdString(), &catalogue = embeddedCatalogue(), options,
                           guitarSetup] { return analyse(chordText, catalogue, options, guitarSetup); },
                          [this, guitarSetup](Analysis analysis)
                          {
                              setup_ = guitarSetup;
                              show(std::move(analysis));
                          });
    requestCapoRows(embeddedCatalogue(), guitarSetup, options);
}

void ShapesTab::requestCapoRows(const theory::Catalogue& catalogue, const guitar::VoicingSetup& guitarSetup,
                                const theory::DisplayOptions& options)
{
    CapoInput capoInput{.progression = progression_.getText().toStdString(), .setup = guitarSetup, .options = options};
    capoInput.setup.profile.capo = 0;
    if (capoInput == requestedCapoInput_)
    {
        return;
    }
    runAnalysis<std::vector<CapoRow>>(
        capoRequests_, [input = capoInput, &catalogue]
        { return capoRowsFor(input.progression, catalogue, input.options, input.setup); },
        [this](std::vector<CapoRow> rows) { showCapoRows(std::move(rows)); });
    requestedCapoInput_ = std::move(capoInput);
}

ShapesTab::Analysis ShapesTab::analyse(const std::string& chordText, const theory::Catalogue& catalogue,
                                       const theory::DisplayOptions& options, const guitar::VoicingSetup& setup)
{
    Analysis analysis;
    const auto parsed = theory::parseChord(chordText);
    if (!parsed)
    {
        analysis.error = parseErrorText(parsed.error());
        return analysis;
    }
    const auto* chord = std::get_if<theory::Chord>(&*parsed);
    if (chord == nullptr)
    {
        analysis.name = "No chord";
        return analysis;
    }
    analysis.isChord = true;
    analysis.name = theory::describeChord(*chord, catalogue, options).text;
    analysis.shapes =
        guitar::generateShapes(*chord, setup.profile, setup.sources(catalogue, guitar::kDefaultShapeLimit));
    return analysis;
}

std::vector<ShapesTab::CapoRow> ShapesTab::capoRowsFor(const std::string& progressionText,
                                                       const theory::Catalogue& catalogue,
                                                       const theory::DisplayOptions& options,
                                                       const guitar::VoicingSetup& setup)
{
    const auto chords = theory::parseChordSequence(progressionText);
    if (!chords)
    {
        return {{.capo = std::nullopt, .text = sequenceErrorText(chords.error())}};
    }
    if (chords->empty())
    {
        return {};
    }

    std::vector<CapoRow> rows;
    for (const auto& option : guitar::suggestCapo(*chords, setup.profile, setup.sources(catalogue, 1)))
    {
        std::vector<std::string> played;
        for (std::size_t index = 0; index < chords->size(); ++index)
        {
            played.push_back(option.shapes[index] ? theory::describeChord(option.chords[index], catalogue, options).text
                                                  : "(none)");
        }
        rows.push_back({.capo = option.capo,
                        .text = capoName(option.capo) + kColumnSeparator + fixed(option.totalCost, 1) +
                                kColumnSeparator + text::joined(played, " ") +
                                (option.playable() ? "" : "  (some chords have no shape)")});
    }
    return rows;
}

void ShapesTab::show(Analysis analysis)
{
    std::optional<guitar::Shape> previouslySelected;
    if (selected_)
    {
        previouslySelected = shapes_[*selected_].shape;
    }

    shapes_ = std::move(analysis.shapes);
    name_ = analysis.name;
    chordName_.setText(analysis.error.empty() ? juce::String(name_) : juce::String(analysis.error),
                       juce::dontSendNotification);

    selected_.reset();
    layOutGrid();
    if (shapes_.empty())
    {
        details_.setText(analysis.isChord ? "No shape found for this chord." : "", false);
        knownButton_.setEnabled(false);
        return;
    }
    const auto keep = previouslySelected ? std::ranges::find(shapes_, *previouslySelected, &guitar::RankedShape::shape)
                                         : shapes_.end();
    select(keep == shapes_.end() ? 0 : static_cast<std::size_t>(keep - shapes_.begin()));
    scrollToSelected();
}

void ShapesTab::scrollToSelected()
{
    const auto cell = grid_->cellBounds(*selected_);
    if (const auto view = viewport_.getViewArea(); cell.getY() < view.getY())
    {
        viewport_.setViewPosition(0, cell.getY());
    }
    else if (cell.getBottom() > view.getBottom())
    {
        viewport_.setViewPosition(0, cell.getBottom() - view.getHeight());
    }
}

void ShapesTab::showCapoRows(std::vector<CapoRow> rows)
{
    capoRows_ = std::move(rows);
    capoList_.updateContent();
    capoList_.repaint();
}

void ShapesTab::select(const std::size_t index)
{
    if (index >= shapes_.size())
    {
        return;
    }
    selected_ = index;
    grid_->repaint();
    showDetails();
}

void ShapesTab::showDetails()
{
    const auto& ranked = shapes_[*selected_];
    const auto& profile = setup_.profile;

    std::string text = "P" + std::to_string(*selected_ + 1) + "  " + guitar::formatShape(ranked.shape);
    if (ranked.traits.familiarity != guitar::Familiarity::None)
    {
        text += "  (" + std::string(familiarityName(ranked.traits.familiarity)) + ")";
    }
    text += "\nFingers:    " + joinedNumbers(ranked.fingering.fingers);
    for (const auto& line : barreLines(ranked))
    {
        text += "\nBarre:      " + line;
    }
    text += "\nMIDI:       " + joinedNumbers(ranked.shape.midiNotes(profile));
    if (!ranked.traits.omitted.empty())
    {
        text += "\nOmitted:    " + omittedTones(ranked);
    }
    text += "\n\nDifficulty  " + fixed(ranked.difficulty, 2) + " (" + difficultyName(ranked.level) + ")";
    text += "\nScore       " + fixed(ranked.score, 2) + "\n";
    // ReSharper disable once CppUseStructuredBinding
    for (const auto& term : ranked.breakdown)
    {
        text += "  " + padded(std::string(term.name), 22) + (term.cost > 0.0 ? "+" : "") + fixed(term.cost, 2) + "\n";
    }
    details_.setText(juce::String(text), false);

    knownButton_.setEnabled(true);
    knownButton_.setButtonText(ranked.traits.familiarity == guitar::Familiarity::Known ? "Unmark known" : "Mark known");
}

void ShapesTab::toggleKnown() const
{
    if (!selected_)
    {
        return;
    }
    const auto& ranked = shapes_[*selected_];
    context_.processor.userSettings().update([id = guitar::ShapeId::of(ranked.shape, setup_.profile.tuning),
                                              known = ranked.traits.familiarity != guitar::Familiarity::Known](
                                                 UserSettings& settings) { setShapeKnown(settings, id, known); });
}

std::optional<MidiClip> ShapesTab::currentClip() const
{
    if (!selected_)
    {
        return std::nullopt;
    }
    const auto& profile = setup_.profile;
    return MidiClip{.name = juce::String(name_ + " " + guitar::formatShape(shapes_[*selected_].shape)),
                    .chords = {shapes_[*selected_].shape.midiNotes(profile)},
                    .beatsPerChord = 4.0};
}

void ShapesTab::layOutGrid() const
{
    grid_->layOut(std::max(kCellWidth, viewport_.getMaximumVisibleWidth()));
}

void ShapesTab::resized()
{
    auto area = getLocalBounds().reduced(10);
    hint_.setBounds(area.removeFromTop(22));
    auto inputRow = area.removeFromTop(28);
    input_.setBounds(inputRow.removeFromLeft(240));
    inputRow.removeFromLeft(8);
    chordName_.setBounds(inputRow);

    area.removeFromTop(6);
    actions_.setBounds(area.removeFromTop(32));
    area.removeFromTop(6);

    auto capoArea = area.removeFromBottom(150);
    capoLabel_.setBounds(capoArea.removeFromTop(22));
    progression_.setBounds(capoArea.removeFromTop(26));
    capoArea.removeFromTop(4);
    capoList_.setBounds(capoArea);
    area.removeFromBottom(6);

    auto side = area.removeFromRight(320);
    knownButton_.setBounds(side.removeFromTop(28));
    side.removeFromTop(4);
    details_.setBounds(side);
    area.removeFromRight(6);
    viewport_.setBounds(area);
    layOutGrid();
}

} // namespace guitarcomposer::plugin
