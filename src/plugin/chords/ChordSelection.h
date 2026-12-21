// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/progression/ChordSlot.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <span>
#include <vector>

namespace guitarcomposer::plugin
{

enum class SelectMode : std::uint8_t
{
    Only,
    Toggle,
    Extend
};

class ChordSelection
{
  public:
    void select(std::size_t index, SelectMode mode);
    void selectOnly(std::size_t index);
    void toggle(std::size_t index);
    void extendTo(std::size_t index);
    void selectRange(std::size_t first, std::size_t count);
    void selectAll(std::size_t count);
    void add(std::span<const std::size_t> indices);
    void clear();
    void clampTo(std::size_t count);

    [[nodiscard]] bool contains(std::size_t index) const;
    [[nodiscard]] bool isInMultiSelection(std::size_t index) const;
    [[nodiscard]] bool empty() const;
    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] std::vector<std::size_t> indices() const;
    [[nodiscard]] std::optional<std::size_t> single() const;
    [[nodiscard]] std::optional<std::size_t> focus() const;

    bool operator==(const ChordSelection&) const = default;

  private:
    std::set<std::size_t> indices_;
    std::optional<std::size_t> anchor_;
    std::optional<std::size_t> focus_;
};

std::optional<std::size_t> nearestSlotWithChord(std::span<const progression::ChordSlot> slots, std::size_t slot,
                                                bool towardsEnd);

} // namespace guitarcomposer::plugin
