// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/session/Moods.h"

#include <algorithm>

namespace guitarcomposer::session
{

bool isMoodWord(const std::string_view word)
{
    return std::ranges::contains(kMoodWords, word);
}

std::vector<std::string> toggledMoods(const std::vector<std::string>& moods, const std::string_view word)
{
    auto toggled = moods;
    if (const auto held = std::ranges::find(toggled, word); held != toggled.end())
    {
        toggled.erase(held);
    }
    else if (isMoodWord(word) && toggled.size() < kMaxMoods)
    {
        toggled.emplace_back(word);
    }
    return toggled;
}

std::vector<std::string> validMoods(const std::vector<std::string>& words)
{
    std::vector<std::string> moods;
    for (const auto& word : words)
    {
        if (moods.size() < kMaxMoods && isMoodWord(word) && !std::ranges::contains(moods, word))
        {
            moods.push_back(word);
        }
    }
    return moods;
}

} // namespace guitarcomposer::session
