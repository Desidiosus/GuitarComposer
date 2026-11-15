// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/instrument/Profile.h"
#include "engine/sketch/Sketch.h"
#include "plugin/PluginProcessor.h"
#include "plugin/settings/UserSettings.h"
#include "plugin/sketch/ChordText.h"
#include "plugin/ui/components/ConfirmPopup.h"
#include "plugin/ui/fretboard/FretboardView.h"
#include "plugin/ui/sketch/ScaleBar.h"
#include "plugin/ui/sketch/SectionEditor.h"

#include <cstddef>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace guitarcomposer::plugin
{

class SketchView final : public juce::Component, juce::ChangeListener
{
  public:
    explicit SketchView(GuitarComposerProcessor& processor);
    ~SketchView() override;

    void undo();
    void redo();

    void resized() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

  private:
    struct Shown
    {
        HandSettings hand;
        FretboardSettings fretboard;
        bool leftHanded = false;
        ChordNameSettings chordNames;
        ChordRowSettings chordRow;
        guitar::Profile profile;
        sketch::Sketch sketch;
        std::optional<theory::Scale> scale;
        sketch::SectionId open{};

        bool operator==(const Shown&) const = default;
    };

    struct Selection
    {
        sketch::SectionId open{};
        std::optional<std::size_t> slot;

        bool operator==(const Selection&) const = default;
    };

    using CheckedEntry = std::variant<TypingProblem, TypedUnchanged, TypedRest, sketch::SketchChord>;

    void dismissConfirmWithoutSection(const sketch::Sketch& sketch);
    [[nodiscard]] Shown readShown() const;
    void refresh();
    [[nodiscard]] ChordRow::Callbacks chordRowCallbacks();
    [[nodiscard]] SectionTabs::Callbacks tabCallbacks();
    [[nodiscard]] LabelCallbacks labelCallbacks();
    [[nodiscard]] const sketch::Section& sectionOpenIn(const sketch::Sketch& sketch) const;
    void openSection(sketch::SectionId id);
    void editSectionWithId(std::string_view stepName, sketch::SectionId id,
                           const std::function<void(sketch::Sketch&, std::size_t)>& change) const;
    void addAndOpen(std::string_view stepName, const std::function<std::optional<std::size_t>(sketch::Sketch&)>& add);
    void addSection();
    void renameSection(sketch::SectionId id, const std::string& name);
    void duplicateSection(sketch::SectionId id);
    [[nodiscard]] const sketch::Section* shownSectionWithId(sketch::SectionId id) const;
    void confirmFor(sketch::SectionId id, Confirmation confirmation, std::function<void()> act);
    void askToClear(sketch::SectionId id);
    void askToDelete(sketch::SectionId id);
    void deleteSection(sketch::SectionId id);
    void travelHistory(const std::function<std::optional<sketch::ChangedSection>()>& travel);
    [[nodiscard]] CheckedEntry checkEntry(const sketch::Sketch& sketch, std::size_t index, const std::string& typed,
                                          const std::string& opened) const;
    [[nodiscard]] static std::optional<std::string> problemIn(const CheckedEntry& entry);
    [[nodiscard]] std::optional<std::string> problemWith(std::size_t index, const std::string& typed,
                                                         const std::string& opened) const;
    [[nodiscard]] std::optional<std::string> type(std::size_t index, const std::string& typed,
                                                  const std::string& opened);
    void editSection(std::string_view stepName, const std::function<void(sketch::Section&)>& change);
    void audition(std::size_t slot) const;
    void select(std::optional<std::size_t> slot);
    void editNotesAt(const FretClick& click);
    [[nodiscard]] static guitar::Profile boardOf(const Shown& shown);
    [[nodiscard]] std::optional<SelectedChord> selectedChord(const Shown& shown) const;
    [[nodiscard]] FretboardModel fretboardModel(const Shown& shown) const;
    void showSelectedChord();
    [[nodiscard]] static ScaleBar::Model scaleBarModel(const Shown& shown);
    [[nodiscard]] std::optional<theory::Scale> songScaleOf(const sketch::Sketch& sketch) const;

    GuitarComposerProcessor& processor_;
    FretboardView fretboard_;
    ScaleBar scaleBar_;
    SectionEditor editor_;
    ConfirmPopup confirm_;
    std::optional<Shown> shown_;
    std::optional<sketch::SectionId> confirming_;
    std::optional<std::size_t> selected_;
    std::optional<Selection> scrolledSelection_;
};

} // namespace guitarcomposer::plugin
