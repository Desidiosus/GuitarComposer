// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/sketch/Sketch.h"

#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace guitarcomposer::sketch
{

inline constexpr std::size_t kMaxUndoSteps = 100;

struct StepNames
{
    std::optional<std::string> undo;
    std::optional<std::string> redo;

    bool operator==(const StepNames&) const = default;
};

struct StepChange
{
    /// Empty when the step changed no section, such as a key change
    std::optional<ChangedSection> section;
};

class History
{
  public:
    explicit History(Sketch sketch = newSketch());

    [[nodiscard]] const Sketch& sketch() const;
    /// Each edit makes a new sketch, so an unchanged pointer means an unchanged sketch.
    [[nodiscard]] std::shared_ptr<const Sketch> shared() const;
    bool edit(std::string_view stepName, const std::function<void(Sketch&)>& change);
    void beginTransaction(std::string_view stepName);
    bool endTransaction();
    [[nodiscard]] bool inTransaction() const;
    std::optional<StepChange> undo();
    std::optional<StepChange> redo();
    [[nodiscard]] StepNames stepNames() const;
    void reset(Sketch sketch);

  private:
    struct Step
    {
        std::string name;
        std::shared_ptr<const Sketch> sketch;
    };

    void push(Step step);
    std::optional<StepChange> moveStep(std::deque<Step>& from, std::deque<Step>& to);

    std::shared_ptr<const Sketch> sketch_;
    std::deque<Step> undo_;
    std::deque<Step> redo_;
    std::optional<Step> transaction_;
    bool transactionCancelled_ = false;
};

} // namespace guitarcomposer::sketch
