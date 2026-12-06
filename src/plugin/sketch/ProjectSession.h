// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/History.h"
#include "engine/sketch/Sketch.h"

#include <functional>
#include <memory>
#include <optional>
#include <string_view>

namespace guitarcomposer::plugin
{

/// The open section always names a section in the sketch.
class ProjectSession
{
  public:
    explicit ProjectSession(sketch::Sketch sketch = sketch::newSketch());

    [[nodiscard]] const sketch::Sketch& sketch() const { return history_.sketch(); }
    [[nodiscard]] std::shared_ptr<const sketch::Sketch> shared() const { return history_.shared(); }
    [[nodiscard]] sketch::SectionId openSection() const { return open_; }
    [[nodiscard]] const sketch::Section& sectionOpen() const;
    /// Returns whether the open section changed.
    bool open(sketch::SectionId id);

    bool edit(std::string_view stepName, const std::function<void(sketch::Sketch&)>& change);
    void beginGesture(const std::string_view stepName) { history_.beginGesture(stepName); }
    bool endGesture() { return history_.endGesture(); }
    [[nodiscard]] bool inGesture() const { return history_.inGesture(); }
    bool undo();
    bool redo();
    [[nodiscard]] sketch::StepNames stepNames() const { return history_.stepNames(); }
    void reset(sketch::Sketch sketch, sketch::SectionId open);

  private:
    bool openAfterTravel(const std::optional<sketch::Travelled>& travelled);

    sketch::History history_;
    sketch::SectionId open_{};
};

} // namespace guitarcomposer::plugin
