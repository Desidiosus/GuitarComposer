// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/lab/ShapesTab.h"

#include "engine/guitar/CapoSuggestion.h"
#include "engine/guitar/ShapeGenerator.h"
#include "engine/theory/ChordParser.h"
#include "engine/theory/Interval.h"
#include "engine/theory/Naming.h"
#include "plugin/PluginProcessor.h"
#include "plugin/lab/ChordDiagram.h"

#include <algorithm>
#include <ranges>
#include <utility>
#include <variant>

namespace guitarcomposer::plugin
{
namespace
{

constexpr int kCellWidth = 116;
constexpr int kCellHeight = 178;
constexpr int kCaptionHeight = 54;
constexpr int kCaptionLineHeight = kCaptionHeight / 3;
constexpr float kCaptionFontHeight = 15.0f;
constexpr auto kColumnSeparator = " \xc2\xb7 ";

const char* difficultyName(const guitar::Difficulty level)
{
    switch (level)
    {
    case guitar::Difficulty::Easy:
        return "easy";
    case guitar::Difficulty::Medium:
        return "medium";
    case guitar::Difficulty::Hard:
        return "hard";
    case guitar::Difficulty::VeryHard:
        break;
    }
    return "very hard";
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

std::string fixed(const double value, const int decimals)
{
    return juce::String(value, decimals).toStdString();
}

std::string omittedTones(const guitar::RankedShape& ranked)
{
    return joined(ranked.facts.omitted | std::views::transform([](const theory::Interval& interval)
                                                               { return interval.token(); }),
                  ", ");
}

std::optional<theory::Chord> parsedChord(const std::string& text)
{
    const auto parsed = theory::parseChord(text);
    if (!parsed || !std::holds_alternative<theory::Chord>(*parsed))
    {
        return std::nullopt;
    }
    return std::get<theory::Chord>(*parsed);
}

std::vector<std::string> barreLines(const guitar::RankedShape& ranked)
{
    std::vector<std::string> lines;
    for (const auto& [firstString, lastString, finger] : ranked.fingering.barres)
    {
        lines.push_back("finger " + std::to_string(finger) + " across strings " +
                        std::to_string(firstString + 1) + "-" + std::to_string(lastString + 1) + " at fret " +
                        std::to_string(ranked.shape.frets[static_cast<std::size_t>(firstString)]));
    }
    return lines;
}

} // namespace

class ShapesTab::ShapeGrid final : public Component
{
  public:
    explicit ShapeGrid(ShapesTab& owner) : tab_(owner) {}

    void layOut(const int width)
    {
        const int rows = (static_cast<int>(tab_.shapes_.size()) + columns(width) - 1) / columns(width);
        setSize(width, std::max(1, rows) * kCellHeight);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto clip = g.getClipBounds();
        const auto first = rowStart(clip.getY() / kCellHeight);
        const auto last = std::min(tab_.shapes_.size(), rowStart(clip.getBottom() / kCellHeight + 1));
        const bool leftHanded = tab_.context_.processor.leftHanded();
        for (auto index = first; index < last; ++index)
        {
            paintCell(g, index, cellBounds(index), leftHanded);
        }
    }

    [[nodiscard]] juce::Rectangle<int> cellBounds(const std::size_t index) const
    {
        const int column = static_cast<int>(index) % columns(getWidth());
        const int row = static_cast<int>(index) / columns(getWidth());
        return {column * kCellWidth, row * kCellHeight, kCellWidth, kCellHeight};
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        const int column = event.x / kCellWidth;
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
    static int columns(const int width) { return std::max(1, width / kCellWidth); }

    [[nodiscard]] std::size_t rowStart(const int row) const
    {
        return static_cast<std::size_t>(row) * static_cast<std::size_t>(columns(getWidth()));
    }

    void paintCell(juce::Graphics& g, const std::size_t index, const juce::Rectangle<int> bounds,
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
        drawChordDiagram(g, area.toFloat(), ranked.shape, ranked.fingering, leftHanded, ink,
                         findColour(juce::ResizableWindow::backgroundColourId));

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
        if (ranked.facts.familiarity != guitar::Familiarity::None)
        {
            lines.emplace_back(familiarityName(ranked.facts.familiarity));
        }
        if (!ranked.facts.omitted.empty())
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

    int getNumRows() override { return static_cast<int>(tab_.capoRows_.size()); }

    void paintListBoxItem(const int row, juce::Graphics& g, const int width, const int height,
                          const bool rowIsSelected) override
    {
        if (row < 0 || row >= getNumRows())
        {
            return;
        }
        if (rowIsSelected)
        {
            g.fillAll(juce::Colours::darkslateblue);
        }
        g.setColour(juce::Colours::white);
        g.setFont(monospaceFont());
        g.drawText(juce::String(tab_.capoRows_[static_cast<std::size_t>(row)].text), 6, 0, width - 12, height,
                   juce::Justification::centredLeft);
    }

    void listBoxItemClicked(const int row, const juce::MouseEvent&) override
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
    hint_.setText("Chord symbol; the tuning and capo are in the instrument bar", juce::dontSendNotification);
    input_.setFont(monospaceFont());
    input_.onTextChange = [this]
    {
        storeLab({{ids::kShapesChord, input_.getText()}});
        requestAnalysis();
    };

    for (int fret = 1; fret <= guitar::kFretLimit; ++fret)
    {
        highestFret_.addItem("Up to fret " + juce::String(fret), fret);
    }
    for (int span = guitar::kMinSpan; span <= guitar::kMaxSpan; ++span)
    {
        maxSpan_.addItem("Span " + juce::String(span), span);
    }
    for (int fingers = 1; fingers <= guitar::kHandFingers; ++fingers)
    {
        maxFingers_.addItem(juce::String(fingers) + (fingers == 1 ? " finger" : " fingers"), fingers);
    }
    style_.addItemList({"Open or barre", "Prefer open", "Prefer barre"}, 1);
    difficulty_.addItemList({"Easy", "Medium", "Hard", "Any difficulty"}, 1);
    for (int fret = 0; fret <= guitar::kFretLimit; ++fret)
    {
        regionLow_.addItem("From " + juce::String(fret), fret + 1);
        regionHigh_.addItem("to " + juce::String(fret), fret + 1);
    }
    for (auto* box :
         {&highestFret_, &maxSpan_, &maxFingers_, &style_, &difficulty_, &regionLow_, &regionHigh_})
    {
        box->onChange = [this] { profileEdited(); };
    }
    for (auto* toggle : {&partial_, &region_})
    {
        toggle->onClick = [this] { profileEdited(); };
    }

    viewport_.setViewedComponent(grid_.get(), false);
    viewport_.setScrollBarsShown(true, false);
    makeReadout(details_);
    knownButton_.onClick = [this] { toggleKnown(); };

    capoLabel_.setText("Find a capo for a progression:", juce::dontSendNotification);
    progression_.setFont(monospaceFont());
    progression_.onTextChange = [this]
    {
        storeLab({{ids::kCapoProgression, progression_.getText()}});
        if (const auto& loaded = GuitarComposerProcessor::catalogue())
        {
            requestCapoRows(*loaded, context_.processor.guitarSetup(), context_.processor.displayOptions());
        }
    };
    capoList_.setModel(capoModel_.get());
    capoList_.setRowHeight(22);

    for (auto* component : std::initializer_list<Component*>{
             &hint_, &input_, &chordName_, &highestFret_, &maxSpan_, &maxFingers_, &style_, &difficulty_,
             &partial_, &region_, &regionLow_, &regionHigh_, &actions_, &viewport_, &details_, &knownButton_,
             &capoLabel_, &progression_, &capoList_})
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
    showProfile(context_.processor.profile());
    requestAnalysis();
}

void ShapesTab::showProfile(const guitar::Profile& profile)
{
    // ReSharper disable once CppUseStructuredBinding
    const auto& preferences = profile.preferences;
    highestFret_.setSelectedId(profile.highestFret, juce::dontSendNotification);
    maxSpan_.setSelectedId(profile.maxSpan, juce::dontSendNotification);
    maxFingers_.setSelectedId(profile.maxFingers, juce::dontSendNotification);
    style_.setSelectedId(static_cast<int>(preferences.style) + 1, juce::dontSendNotification);
    difficulty_.setSelectedId(static_cast<int>(preferences.maxDifficulty) + 1, juce::dontSendNotification);
    partial_.setToggleState(preferences.partialShapes, juce::dontSendNotification);
    region_.setToggleState(preferences.region.has_value(), juce::dontSendNotification);
    const auto [low, high] = preferences.region.value_or(guitar::FretRegion{});
    regionLow_.setSelectedId(low + 1, juce::dontSendNotification);
    regionHigh_.setSelectedId(high + 1, juce::dontSendNotification);
    regionLow_.setEnabled(preferences.region.has_value());
    regionHigh_.setEnabled(preferences.region.has_value());
}

void ShapesTab::profileEdited() const
{
    auto profile = context_.processor.profile();
    profile.highestFret = highestFret_.getSelectedId();
    profile.maxSpan = maxSpan_.getSelectedId();
    profile.maxFingers = maxFingers_.getSelectedId();
    profile.preferences.style = static_cast<guitar::ShapeStyle>(selectedIndex(style_).value_or(0));
    profile.preferences.maxDifficulty = static_cast<guitar::Difficulty>(
        selectedIndex(difficulty_).value_or(static_cast<int>(guitar::Difficulty::VeryHard)));
    profile.preferences.partialShapes = partial_.getToggleState();
    profile.preferences.region.reset();
    if (region_.getToggleState())
    {
        profile.preferences.region = guitar::FretRegion{.low = regionLow_.getSelectedId() - 1,
                                                        .high = regionHigh_.getSelectedId() - 1};
    }
    context_.processor.setProfile(profile);
}

void ShapesTab::applyCapo(const int capo) const
{
    auto profile = context_.processor.profile();
    profile.capo = capo;
    context_.processor.setProfile(profile);
}

void ShapesTab::requestAnalysis()
{
    const auto& loaded = GuitarComposerProcessor::catalogue();
    if (!loaded)
    {
        details_.setText(kChordCatalogueLoadFailed, false);
        return;
    }
    const auto guitarSetup = context_.processor.guitarSetup();
    const auto options = context_.processor.displayOptions();
    runAnalysis<Analysis>([chordText = input_.getText().toStdString(), &catalogue = *loaded, options,
                           guitarSetup] { return analyse(chordText, catalogue, options, guitarSetup); },
                          [this, guitarSetup](Analysis analysis)
                          {
                              setup_ = guitarSetup;
                              show(std::move(analysis));
                          });
    requestCapoRows(*loaded, guitarSetup, options);
}

void ShapesTab::requestCapoRows(const theory::Catalogue& catalogue, const GuitarSetup& guitarSetup,
                                const theory::DisplayOptions& options)
{
    auto sweptSetup = guitarSetup;
    sweptSetup.profile.capo = 0;
    CapoInput capoInput{.progression = progression_.getText().toStdString(),
                        .profile = sweptSetup.profile,
                        .known = sweptSetup.known,
                        .options = options};
    if (capoInput == requestedCapoInput_)
    {
        return;
    }
    runAnalysis<std::vector<CapoRow>>(
        capoRequests_, [progressionText = capoInput.progression, &catalogue, options, sweptSetup]
        { return capoRowsFor(progressionText, catalogue, options, sweptSetup); },
        [this](std::vector<CapoRow> rows) { showCapoRows(std::move(rows)); });
    requestedCapoInput_ = std::move(capoInput);
}

ShapesTab::Analysis ShapesTab::analyse(const std::string& chordText, const theory::Catalogue& catalogue,
                                       const theory::DisplayOptions& options, const GuitarSetup& setup)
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
                                                       const GuitarSetup& setup)
{
    std::vector<theory::Chord> chords;
    juce::StringArray symbols;
    symbols.addTokens(juce::String(progressionText), " ", "");
    symbols.removeEmptyStrings();
    for (const auto& symbol : symbols)
    {
        if (const auto chord = parsedChord(symbol.toStdString()))
        {
            chords.push_back(*chord);
        }
        else
        {
            return {{.capo = std::nullopt, .text = "Can't read \"" + symbol.toStdString() + "\""}};
        }
    }

    if (chords.empty())
    {
        return {};
    }

    std::vector<CapoRow> rows;
    for (const auto& option : guitar::suggestCapo(chords, setup.profile, setup.sources(catalogue, 1)))
    {
        std::vector<std::string> played;
        for (std::size_t index = 0; index < chords.size(); ++index)
        {
            played.push_back(option.shapes[index]
                                 ? theory::describeChord(guitar::chordUnderCapo(chords[index], option.capo),
                                                         catalogue, options)
                                       .text
                                 : "(none)");
        }
        rows.push_back({.capo = option.capo,
                        .text = capoName(option.capo) + kColumnSeparator + fixed(option.total, 1) +
                                kColumnSeparator + joined(played, " ") +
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
    const auto keep = previouslySelected
                          ? std::ranges::find(shapes_, *previouslySelected, &guitar::RankedShape::shape)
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
    if (ranked.facts.familiarity != guitar::Familiarity::None)
    {
        text += "  (" + std::string(familiarityName(ranked.facts.familiarity)) + ")";
    }
    text += "\nFingers:    " + joinedNumbers(ranked.fingering.fingers);
    for (const auto& line : barreLines(ranked))
    {
        text += "\nBarre:      " + line;
    }
    text += "\nMIDI:       " + joinedNumbers(ranked.shape.midiNotes(profile.tuning, profile.capo));
    if (!ranked.facts.omitted.empty())
    {
        text += "\nOmitted:    " + omittedTones(ranked);
    }
    text += "\n\nDifficulty  " + fixed(ranked.difficulty, 2) + " (" + difficultyName(ranked.level) + ")";
    text += "\nScore       " + fixed(ranked.score, 2) + "\n";
    // ReSharper disable once CppUseStructuredBinding
    for (const auto& term : ranked.breakdown)
    {
        text += "  " + padded(std::string(term.name), 22) + (term.cost > 0.0 ? "+" : "") +
                fixed(term.cost, 2) + "\n";
    }
    details_.setText(juce::String(text), false);

    knownButton_.setEnabled(true);
    knownButton_.setButtonText(ranked.facts.familiarity == guitar::Familiarity::Known ? "Unmark known"
                                                                                      : "Mark known");
}

void ShapesTab::toggleKnown() const
{
    if (!selected_)
    {
        return;
    }
    const auto& ranked = shapes_[*selected_];
    context_.processor.setShapeKnown(guitar::ShapeKey::of(ranked.shape, setup_.profile.tuning),
                                     ranked.facts.familiarity != guitar::Familiarity::Known);
}

std::optional<MidiClip> ShapesTab::currentClip() const
{
    if (!selected_)
    {
        return std::nullopt;
    }
    const auto& profile = setup_.profile;
    return MidiClip{.name = juce::String(name_ + " " + guitar::formatShape(shapes_[*selected_].shape)),
                    .chords = {shapes_[*selected_].shape.midiNotes(profile.tuning, profile.capo)},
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
    auto limits = area.removeFromTop(26);
    for (auto* box : {&highestFret_, &maxSpan_, &maxFingers_, &style_, &difficulty_})
    {
        box->setBounds(limits.removeFromLeft(box == &maxSpan_ || box == &maxFingers_ ? 100 : 150));
        limits.removeFromLeft(6);
    }
    area.removeFromTop(4);
    auto toggles = area.removeFromTop(26);
    partial_.setBounds(toggles.removeFromLeft(130));
    region_.setBounds(toggles.removeFromLeft(110));
    regionLow_.setBounds(toggles.removeFromLeft(100));
    toggles.removeFromLeft(4);
    regionHigh_.setBounds(toggles.removeFromLeft(90));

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
