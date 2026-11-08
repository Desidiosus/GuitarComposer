// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/theory/DisplayOptions.h"
#include "engine/theory/scales/Scale.h"
#include "engine/theory/scales/ScaleFinder.h"
#include "plugin/lab/LabTab.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace guitarcomposer::plugin
{

class ScaleList final : public juce::Component
{
  public:
    struct Row
    {
        juce::String text;
        theory::ScaleMatch match;
    };

    enum class Selection : std::uint8_t
    {
        Keep,
        Top
    };

    explicit ScaleList(LabContext& labContext);
    ~ScaleList() override;

    static std::vector<Row> rowsFor(const std::vector<theory::ScaleMatch>& matches,
                                    const theory::DisplayOptions& options, bool markDetectedKey);

    void show(std::vector<Row> newRows, Selection selection, const juce::String& summaryText);
    void resized() override;

  private:
    class Model;

    void showDetails();
    void audition(std::size_t row) const;
    void useSelectedScale() const;
    [[nodiscard]] std::optional<std::size_t> selectedRow() const;
    [[nodiscard]] std::optional<theory::Scale> selectedScale() const;
    [[nodiscard]] std::optional<std::size_t> rowOf(const theory::Scale& scale) const;

    LabContext& context_;
    juce::Label summary_;
    juce::TextButton useButton_{"Use this scale"};
    juce::ListBox list_;
    std::unique_ptr<Model> model_;
    juce::TextEditor details_;
    std::vector<Row> rows_;
};

} // namespace guitarcomposer::plugin
