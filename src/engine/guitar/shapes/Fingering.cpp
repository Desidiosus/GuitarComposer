// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/guitar/shapes/Fingering.h"

#include "engine/guitar/instrument/Profile.h"

#include <algorithm>
#include <array>
#include <bit>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace guitarcomposer::guitar
{
namespace
{

template <typename Item> class PerString
{
  public:
    void pushBack(const Item& item) { items_[count_++] = item; }
    void insert(Item* position, const Item& item)
    {
        const auto index = position - begin();
        pushBack(item);
        std::rotate(begin() + index, end() - 1, end());
    }
    void erase(const std::size_t index)
    {
        std::move(begin() + index + 1, end(), begin() + index);
        --count_;
    }

    [[nodiscard]] std::size_t size() const { return count_; }
    [[nodiscard]] bool empty() const { return count_ == 0; }
    Item& operator[](const std::size_t index) { return items_[index]; }
    const Item& operator[](const std::size_t index) const { return items_[index]; }
    Item* begin() { return items_.data(); }
    Item* end() { return items_.data() + count_; }
    [[nodiscard]] const Item* begin() const { return items_.data(); }
    [[nodiscard]] const Item* end() const { return items_.data() + count_; }

  private:
    std::array<Item, kMaxStrings> items_{};
    std::size_t count_ = 0;
};

struct FrettedString
{
    std::int32_t fret = 0;
    std::int32_t string = 0;

    auto operator<=>(const FrettedString&) const = default;
};

PerString<FrettedString> frettedLowestFretFirst(const Shape& shape)
{
    PerString<FrettedString> fretted;
    for (std::int32_t string = 0; string < shape.stringCount(); ++string)
    {
        if (const std::int32_t fret = shape.fretOn(string); fret > 0)
        {
            const FrettedString pressed{.fret = fret, .string = string};
            fretted.insert(std::ranges::upper_bound(fretted, pressed), pressed);
        }
    }
    return fretted;
}

bool canBarreAcross(const Shape& shape, const std::int32_t fret, const std::int32_t firstString,
                    const std::int32_t lastString)
{
    for (std::int32_t string = firstString + 1; string < lastString; ++string)
    {
        if (const std::int32_t between = shape.fretOn(string); between != kMutedString && between < fret)
        {
            return false;
        }
    }
    return true;
}

std::optional<Barre> indexBarre(const Shape& shape, const std::int32_t lowest)
{
    std::int32_t first = -1;
    std::int32_t last = -1;
    for (std::int32_t string = 0; string < shape.stringCount(); ++string)
    {
        if (shape.fretOn(string) == lowest)
        {
            first = first < 0 ? string : first;
            last = string;
        }
    }
    if (first == last || !canBarreAcross(shape, lowest, first, last))
    {
        return std::nullopt;
    }
    return Barre{.firstString = first, .lastString = last, .finger = 1};
}

bool coversTopString(const Shape& shape, const Barre& barre)
{
    for (std::int32_t string = barre.lastString + 1; string < shape.stringCount(); ++string)
    {
        if (shape.sounds(string))
        {
            return false;
        }
    }
    return true;
}

struct FingerPress
{
    std::int32_t fret = 0;
    std::int32_t firstString = 0;
    std::int32_t lastString = 0;
    std::uint8_t stringMask = 0;
};

bool mergeIntoBarres(const Shape& shape, PerString<FingerPress>& presses, const std::int32_t fingersLeft)
{
    while (std::cmp_greater(presses.size(), fingersLeft))
    {
        bool merged = false;
        for (auto index = presses.size() - 1; index > 0 && !merged; --index)
        {
            auto& press = presses[index - 1];
            if (const auto& [fret, firstString, lastString, stringMask] = presses[index];
                press.fret == fret && canBarreAcross(shape, press.fret, press.lastString, firstString))
            {
                press.lastString = lastString;
                press.stringMask |= stringMask;
                presses.erase(index);
                merged = true;
            }
        }
        if (!merged)
        {
            return false;
        }
    }
    return true;
}

Fingering unfingered(const Shape& shape)
{
    return Fingering{.fingers = std::vector(static_cast<std::size_t>(shape.stringCount()), 0), .barres = {}};
}

void layIndexBarre(const Barre& barre, const PerString<FrettedString>& fretted, const std::int32_t lowest,
                   Fingering& fingering)
{
    fingering.barres.push_back(barre);
    for (const auto& [fret, string] : fretted)
    {
        if (fret == lowest)
        {
            fingering.fingers[static_cast<std::size_t>(string)] = barre.finger;
        }
    }
}

PerString<FingerPress> pressesAbove(const PerString<FrettedString>& fretted, const std::int32_t coveredFret)
{
    PerString<FingerPress> presses;
    for (const auto& [fret, string] : fretted)
    {
        if (fret > coveredFret)
        {
            presses.pushBack(FingerPress{.fret = fret,
                                         .firstString = string,
                                         .lastString = string,
                                         .stringMask = static_cast<std::uint8_t>(1u << string)});
        }
    }
    return presses;
}

bool fitFingerLimit(const Shape& shape, PerString<FingerPress>& presses, const std::int32_t fingersLeft,
                    const bool allowBarres)
{
    return allowBarres ? mergeIntoBarres(shape, presses, fingersLeft)
                       : std::cmp_less_equal(presses.size(), fingersLeft);
}

void pressWith(const FingerPress& press, const std::int32_t finger, Fingering& fingering)
{
    const auto& [fret, firstString, lastString, stringMask] = press;
    for (std::int32_t string = firstString; string <= lastString; ++string)
    {
        if ((stringMask >> string) & 1u)
        {
            fingering.fingers[static_cast<std::size_t>(string)] = finger;
        }
    }
    if (std::popcount(stringMask) > 1)
    {
        fingering.barres.push_back(Barre{.firstString = firstString, .lastString = lastString, .finger = finger});
    }
}

void assignFingers(const PerString<FingerPress>& presses, const std::int32_t fingerLimit, const std::int32_t lowest,
                   std::int32_t lastFinger, Fingering& fingering)
{
    for (std::size_t index = 0; index < presses.size(); ++index)
    {
        const std::int32_t maxFinger = fingerLimit - static_cast<std::int32_t>(presses.size() - index - 1);
        const std::int32_t finger = std::max(lastFinger + 1, std::min(1 + presses[index].fret - lowest, maxFinger));
        pressWith(presses[index], finger, fingering);
        lastFinger = finger;
    }
}

struct FingeringAttempt
{
    bool useIndexBarre = false;
    bool allowBarres = false;
};

std::optional<Fingering> tryFingering(const Shape& shape, const PerString<FrettedString>& fretted,
                                      const std::optional<Barre>& barre, const std::int32_t fingerLimit,
                                      const FingeringAttempt attempt)
{
    const auto [useIndexBarre, allowBarres] = attempt;
    auto fingering = unfingered(shape);
    if (fretted.empty())
    {
        return fingering;
    }

    const std::int32_t lowest = fretted[0].fret;
    if (useIndexBarre)
    {
        if (!barre)
        {
            return std::nullopt;
        }
        layIndexBarre(*barre, fretted, lowest, fingering);
    }

    const std::int32_t barreFingers = useIndexBarre ? 1 : 0;
    auto presses = pressesAbove(fretted, useIndexBarre ? lowest : 0);
    if (!fitFingerLimit(shape, presses, fingerLimit - barreFingers, allowBarres))
    {
        return std::nullopt;
    }
    assignFingers(presses, fingerLimit, lowest, barreFingers, fingering);
    return fingering;
}

constexpr std::array kSeparateFingersFirst{FingeringAttempt{.useIndexBarre = false, .allowBarres = false},
                                           FingeringAttempt{.useIndexBarre = true, .allowBarres = false},
                                           FingeringAttempt{.useIndexBarre = false, .allowBarres = true},
                                           FingeringAttempt{.useIndexBarre = true, .allowBarres = true}};
constexpr std::array kBarreFirst{FingeringAttempt{.useIndexBarre = true, .allowBarres = false},
                                 FingeringAttempt{.useIndexBarre = false, .allowBarres = false},
                                 FingeringAttempt{.useIndexBarre = false, .allowBarres = true},
                                 FingeringAttempt{.useIndexBarre = true, .allowBarres = true}};

} // namespace

std::int32_t Fingering::fingerCount() const
{
    std::uint32_t used = 0;
    for (const std::int32_t finger : fingers)
    {
        if (finger > 0)
        {
            used |= 1u << finger;
        }
    }
    return std::popcount(used);
}

bool Fingering::hasIndexBarre() const
{
    return std::ranges::any_of(barres, [](const Barre& barre) { return barre.finger == 1; });
}

std::optional<Fingering> fingerShape(const Shape& shape, const std::int32_t maxFingers)
{
    if (shape.stringCount() > kMaxStrings)
    {
        return std::nullopt;
    }
    const std::int32_t fingerLimit = std::clamp(maxFingers, 1, kHandFingers);
    const auto accept = [maxFingers](const std::optional<Fingering>& fingering)
    { return fingering && fingering->fingerCount() <= maxFingers; };

    const auto fretted = frettedLowestFretFirst(shape);
    const auto barre = fretted.empty() ? std::nullopt : indexBarre(shape, fretted[0].fret);
    for (const auto& attempts = barre && coversTopString(shape, *barre) ? kBarreFirst : kSeparateFingersFirst;
         const auto attempt : attempts)
    {
        if (auto fingering = tryFingering(shape, fretted, barre, fingerLimit, attempt); accept(fingering))
        {
            return fingering;
        }
    }
    return std::nullopt;
}

std::optional<Fingering> storedOrFingered(const Shape& shape, const Fingering* stored, const std::int32_t maxFingers)
{
    if (stored != nullptr && stored->fingerCount() <= maxFingers)
    {
        return *stored;
    }
    return fingerShape(shape, maxFingers);
}

} // namespace guitarcomposer::guitar
