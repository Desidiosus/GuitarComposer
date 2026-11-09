// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/theory/chords/SymbolSuffix.h"

#include "engine/theory/Constants.h"
#include "engine/theory/chords/Naming.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace guitarcomposer::theory
{
namespace
{

std::string intervalSuffix(const Interval interval, const Accidentals accidentals)
{
    switch (interval.number())
    {
    case 3:
        return interval.alteration() < 0 ? "mno5" : "no5";
    case 5:
        return interval.alteration() == kNatural ? "5" : interval.token(accidentals) + "no3";
    case 7:
        if (interval.alteration() == kNatural)
        {
            return "maj7no3no5";
        }
        return interval.alteration() <= kDoubleFlat ? "dim7no3no5" : "7no3no5";
    default:
        return "add" + interval.token(accidentals) + "no3no5";
    }
}

const ChordQuality* qualityWithFormula(const Chord& chord, const Catalogue& catalogue)
{
    for (const auto* quality : catalogue.qualitiesWithMask(chord.rootRelativeMask()))
    {
        if (quality->formula == chord.formula())
        {
            return quality;
        }
    }
    return nullptr;
}

bool lacksToneNumber(const Chord& chord, const std::int32_t number)
{
    return !std::ranges::contains(chord.formula(), number, &Interval::number);
}

std::optional<std::vector<Interval>> omittedTones(const ChordQuality& quality, const Chord& chord)
{
    if (!std::ranges::includes(quality.formula, chord.formula()))
    {
        return std::nullopt;
    }
    std::vector<Interval> missing;
    std::ranges::set_difference(quality.formula, chord.formula(), std::back_inserter(missing));
    const auto omissible = [&](const Interval interval)
    {
        return std::ranges::contains(kOmissibleNumbers, interval.number()) && lacksToneNumber(chord, interval.number());
    };
    if (missing.empty() || !std::ranges::all_of(missing, omissible))
    {
        return std::nullopt;
    }
    return missing;
}

std::string omissionText(const std::vector<Interval>& omitted)
{
    std::string text;
    for (const std::int32_t number : kOmissibleNumbers)
    {
        if (std::ranges::contains(omitted, number, &Interval::number))
        {
            text += "no" + std::to_string(number);
        }
    }
    return text;
}

struct Omission
{
    const ChordQuality* quality;
    std::vector<Interval> omitted;

    [[nodiscard]] auto rank() const { return std::tuple_cat(std::tuple{omitted.size()}, quality->simplicityRank()); }
};

std::optional<Omission> simplestOmission(const Chord& chord, const Catalogue& catalogue)
{
    std::optional<Omission> best;
    for (const auto& quality : catalogue.qualities())
    {
        if (auto omitted = omittedTones(quality, chord))
        {
            if (Omission candidate{.quality = &quality, .omitted = *std::move(omitted)};
                !best || candidate.rank() < best->rank())
            {
                best = std::move(candidate);
            }
        }
    }
    return best;
}

std::optional<std::string> omissionSuffix(const Chord& chord, const Catalogue& catalogue, const DisplayOptions& options)
{
    return simplestOmission(chord, catalogue)
        .transform([&](const Omission& best)
                   { return renderSymbol(*best.quality, options) + omissionText(best.omitted); });
}

class FormulaSuffixWriter
{
  public:
    FormulaSuffixWriter(const Chord& chord, const DisplayOptions& options)
        : rest_(chord.formula().begin() + 1, chord.formula().end()), options_(options)
    {
    }

    std::string write()
    {
        if (take(kDiminishedSeventh))
        {
            writeDiminishedSeventh();
        }
        else
        {
            writeSeventh();
            writeThird();
            writeFifth();
        }
        writeAdditions();
        return suffix_ + omissions_;
    }

  private:
    bool take(const Interval interval) { return std::erase(rest_, interval) > 0; }

    void writeDiminishedSeventh()
    {
        suffix_ += "dim7";
        if (!take(kMinorThird))
        {
            omissions_ += "no3";
        }
        if (!take(kDiminishedFifth))
        {
            omissions_ += "no5";
        }
        if (take(kAugmentedFifth))
        {
            suffix_ += kAugmentedFifth.token(options_.accidentals);
        }
    }

    void writeSeventh()
    {
        if (take(kMinorSeventh))
        {
            suffix_ += '7';
        }
        else if (take(kMajorSeventh))
        {
            suffix_ += majorSeventhMark(options_.symbolStyle);
            suffix_ += '7';
        }
    }

    void writeThird()
    {
        if (take(kMajorThird) || take(kMinorThird))
        {
            return;
        }
        if (take(kPerfectFourth))
        {
            suffix_ += "sus4";
        }
        else if (take(kMajorSecond))
        {
            suffix_ += "sus2";
        }
        else
        {
            omissions_ += "no3";
        }
    }

    void writeFifth()
    {
        if (take(kPerfectFifth))
        {
            return;
        }
        bool altered = false;
        for (const Interval fifth : {kDiminishedFifth, kAugmentedFifth})
        {
            if (take(fifth))
            {
                suffix_ += fifth.token(options_.accidentals);
                altered = true;
            }
        }
        if (!altered)
        {
            omissions_ += "no5";
        }
    }

    void writeAdditions()
    {
        for (const auto& interval : rest_)
        {
            suffix_ += "add" + interval.token(options_.accidentals);
        }
    }

    std::vector<Interval> rest_;
    const DisplayOptions& options_;
    std::string suffix_;
    std::string omissions_;
};

} // namespace

bool isMinor(const std::vector<Interval>& formula)
{
    return std::ranges::contains(formula, kMinorThird) && !std::ranges::contains(formula, kMajorThird);
}

std::string_view majorSeventhMark(const SymbolStyle style)
{
    return style == SymbolStyle::Jazz ? "Δ" : "maj";
}

std::string chordSuffix(const Chord& chord, const Catalogue& catalogue, const DisplayOptions& options)
{
    if (const auto* quality = qualityWithFormula(chord, catalogue))
    {
        return renderSymbol(*quality, options);
    }
    if (chord.rootRelativeMask().size() == 2)
    {
        return intervalSuffix(chord.formula().back(), options.accidentals);
    }
    if (auto suffix = omissionSuffix(chord, catalogue, options))
    {
        return *std::move(suffix);
    }
    if (const auto* sameNotes = catalogue.bestQualityWithMask(chord.rootRelativeMask());
        sameNotes != nullptr && isMinor(sameNotes->formula) == isMinor(chord.formula()))
    {
        return renderSymbol(*sameNotes, options);
    }
    return FormulaSuffixWriter(chord, options).write();
}

} // namespace guitarcomposer::theory
