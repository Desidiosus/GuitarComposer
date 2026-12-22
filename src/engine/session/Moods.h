// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace guitarcomposer::session
{

inline constexpr std::size_t kMaxMoods = 3;
inline constexpr std::array<std::string_view, 14> kMoodWords{
    "longing", "hopeful",   "melancholic", "bittersweet", "nostalgic", "dreamy", "warm",
    "calm",    "uplifting", "triumphant",  "tense",       "restless",  "dark",   "mysterious"};

[[nodiscard]] bool isMoodWord(std::string_view word);
/// Adds \p word only when it is a mood word and fewer than session::kMaxMoods are held.
[[nodiscard]] std::vector<std::string> toggledMoods(const std::vector<std::string>& moods, std::string_view word);
/// The first session::kMaxMoods distinct mood words of \p words, in order.
[[nodiscard]] std::vector<std::string> validMoods(const std::vector<std::string>& words);

} // namespace guitarcomposer::session
