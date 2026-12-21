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

/// The current section always names a section in the sketch.
class ProjectSession
{
  public:
    explicit ProjectSession(sketch::Sketch sketch = sketch::newSketch());

    [[nodiscard]] const sketch::Sketch& sketch() const { return history_.sketch(); }
    [[nodiscard]] std::shared_ptr<const sketch::Sketch> shared() const { return history_.shared(); }
    [[nodiscard]] sketch::SectionId currentSectionId() const { return current_; }
    [[nodiscard]] const sketch::Section& currentSection() const;
    /// Returns whether the current section changed.
    bool open(sketch::SectionId id);

    bool edit(std::string_view stepName, const std::function<void(sketch::Sketch&)>& change);
    void beginTransaction(const std::string_view stepName) { history_.beginTransaction(stepName); }
    bool endTransaction() { return history_.endTransaction(); }
    [[nodiscard]] bool inTransaction() const { return history_.inTransaction(); }
    bool undo();
    bool redo();
    [[nodiscard]] sketch::StepNames stepNames() const { return history_.stepNames(); }
    void reset(sketch::Sketch sketch, sketch::SectionId current);

  private:
    bool openAfterUndoOrRedo(const std::optional<sketch::StepChange>& change);

    sketch::History history_;
    sketch::SectionId current_{};
};

} // namespace guitarcomposer::plugin
