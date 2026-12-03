// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ChordLibrary.h"
#include "engine/guitar/CommonShapes.h"
#include "plugin/EngineWorker.h"
#include "plugin/PluginProcessor.h"
#include "plugin/ui/library/CardGridView.h"
#include "plugin/ui/library/LibraryFilters.h"

#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

class ChordLibraryView final : public juce::Component, juce::ChangeListener
{
  public:
    explicit ChordLibraryView(GuitarComposerProcessor& processor);
    ~ChordLibraryView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void parentHierarchyChanged() override { lookAndFeelChanged(); }
    void visibilityChanged() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

  private:
    void refresh();
    void rebuildGrips();
    [[nodiscard]] bool commonShapesPending() const;
    void requestCommonShapes();
    void requestGeneratedGrips();
    void filterChanged(const guitar::LibraryFilter& filter);
    void updateCards();
    void layOutGrid();
    void play(const guitar::LibraryCard& card) const;
    void toggleKnown(const guitar::LibraryCard& card) const;
    void layOutIntro(juce::Rectangle<std::int32_t>& area);

    GuitarComposerProcessor& processor_;
    LibraryFilters filters_;
    juce::Viewport viewport_;
    CardGridView grid_;
    juce::TextLayout intro_;
    juce::Rectangle<std::int32_t> introArea_;

    guitar::LibraryContext context_;
    guitar::LibraryFilter filter_;
    guitar::KnownShapes known_;
    bool leftHanded_ = false;
    std::optional<guitar::Tuning> commonShapesPendingFor_;
    std::vector<guitar::Grip> listed_;
    std::vector<guitar::Grip> generated_;
    std::optional<theory::Chord> searched_;
    bool generating_ = false;

    LatestRequest commonRequest_;
    LatestRequest generatedRequest_;
    // Separate workers so a search doesn't wait for a long common shape list.
    EngineWorker commonWorker_;
    EngineWorker searchWorker_;
};

} // namespace guitarcomposer::plugin
