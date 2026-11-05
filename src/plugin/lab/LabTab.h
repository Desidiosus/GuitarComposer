// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "engine/guitar/ShapeGenerator.h"
#include "engine/theory/Errors.h"
#include "engine/theory/Scale.h"
#include "engine/theory/Spelling.h"
#include "plugin/EngineWorker.h"
#include "plugin/MidiClip.h"
#include "plugin/StateValues.h"
#include "plugin/lab/LabSettings.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

namespace guitarcomposer::plugin
{

class GuitarComposerProcessor;

struct LabContext
{
    GuitarComposerProcessor& processor;
    std::function<void(const MidiClip&)> audition;
    EngineWorker& worker;
};

guitar::Setup labGuitarSetup(const GuitarComposerProcessor& processor);

void storeLab(const LabContext& context, std::initializer_list<std::pair<juce::Identifier, juce::var>> changes);

class LabTab : public juce::Component
{
  public:
    explicit LabTab(LabContext& labContext) : context_(labContext) {}

    void refreshWhenVisible();
    void visibilityChanged() override;

    virtual void refresh() {}

  protected:
    void storeLab(std::initializer_list<std::pair<juce::Identifier, juce::var>> changes) const;
    [[nodiscard]] juce::var labProperty(const juce::Identifier& id) const;

    class Requests
    {
      public:
        [[nodiscard]] std::function<bool()> next()
        {
            const std::int32_t request = ++*latest_;
            return [counter = latest_, request] { return *counter == request; };
        }
        // ReSharper disable once CppMemberFunctionMayBeConst
        void cancel() { ++*latest_; }

      private:
        std::shared_ptr<std::atomic<std::int32_t>> latest_ = std::make_shared<std::atomic<std::int32_t>>(0);
    };

    template <typename Result> void runAnalysis(std::function<Result()> job, std::function<void(Result)> show)
    {
        runAnalysis(requests_, std::move(job), std::move(show));
    }

    template <typename Result>
    void runAnalysis(Requests& kind, std::function<Result()> job, std::function<void(Result)> show)
    {
        auto isCurrent = kind.next();
        context_.worker.submit<Result>(
            std::move(job),
            [safe = SafePointer(this), isCurrent, show = std::move(show)](Result result)
            {
                if (safe != nullptr && isCurrent())
                {
                    show(std::move(result));
                }
            },
            isCurrent);
    }

    void cancelAnalysis() { requests_.cancel(); }

    LabContext& context_;

  private:
    Requests requests_;
    bool stale_ = false;
};

inline constexpr std::int32_t kTextRowHeight = 22;

inline juce::Font monospaceFont()
{
    return {juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 15.0f, juce::Font::plain)};
}

inline void paintTextRow(juce::Graphics& g, const juce::String& text, const std::int32_t width,
                         const std::int32_t height, const bool selected)
{
    if (selected)
    {
        g.fillAll(juce::Colours::darkslateblue);
    }
    g.setColour(juce::Colours::white);
    g.setFont(monospaceFont());
    g.drawText(text, 6, 0, width - 12, height, juce::Justification::centredLeft);
}

inline std::optional<std::int32_t> selectedIndex(const juce::ComboBox& box)
{
    const std::int32_t index = box.getSelectedItemIndex();
    return index < 0 ? std::nullopt : std::optional(index);
}

template <typename Enum, std::size_t Size> void fillChoices(juce::ComboBox& box, const Names<Enum, Size>& labels)
{
    for (std::size_t index = 0; index < Size; ++index)
    {
        box.addItem(labels[index].second, static_cast<std::int32_t>(index) + 1);
    }
}

template <typename Enum, std::size_t Size>
void showChoice(juce::ComboBox& box, const Names<Enum, Size>& labels, const Enum value)
{
    const auto found = std::ranges::find_if(labels, [value](const auto& label) { return label.first == value; });
    box.setSelectedId(static_cast<std::int32_t>(found - labels.begin()) + 1, juce::dontSendNotification);
}

template <typename Enum, std::size_t Size>
Enum chosen(const juce::ComboBox& box, const Names<Enum, Size>& labels, const Enum fallback)
{
    const std::int32_t id = box.getSelectedId();
    return id >= 1 && std::cmp_less_equal(id, Size) ? labels[static_cast<std::size_t>(id - 1)].first : fallback;
}

inline void makeReadout(juce::TextEditor& editor)
{
    editor.setMultiLine(true);
    editor.setReadOnly(true);
    editor.setFont(monospaceFont());
}

inline std::string parseErrorText(const theory::ParseError& error)
{
    return error.message + (error.token.empty() ? "" : " \"" + error.token + "\"");
}

inline std::string sequenceErrorText(const theory::ParseError& error)
{
    return "Can't read \"" + error.token + "\"";
}

inline std::string wordErrorText(const std::string& word, const theory::ParseError& error)
{
    return "Can't read \"" + word + "\": " + (error.token == word ? error.message : parseErrorText(error));
}

template <std::ranges::input_range Parts> std::string joined(Parts&& parts, const std::string_view separator)
{
    std::string result;
    bool first = true;
    for (const auto& part : parts)
    {
        if (!first)
        {
            result += separator;
        }
        result += part;
        first = false;
    }
    return result;
}

inline std::string joinedNumbers(const std::vector<std::int32_t>& numbers)
{
    return joined(numbers | std::views::transform([](const std::int32_t number) { return std::to_string(number); }),
                  " ");
}

inline std::string yesOrNo(const bool value)
{
    return value ? "yes" : "no";
}

inline std::string scaleNoteNames(const theory::Scale& scale, const theory::Accidentals accidentals)
{
    return joined(scale.notes() | std::views::transform([&](const theory::Note& note)
                                                        { return theory::formatNote(note, accidentals); }),
                  " ");
}

inline std::string tonicName(const std::int32_t pitchClass, const theory::Accidentals accidentals)
{
    const auto spelledWith = [&](const theory::SpellingPolicy policy)
    { return theory::formatNote(theory::spell(pitchClass, {}, policy), accidentals); };
    const auto usual = spelledWith(theory::SpellingPolicy::ScaleAware);
    const auto sharp = spelledWith(theory::SpellingPolicy::Sharps);
    const auto other = usual == sharp ? spelledWith(theory::SpellingPolicy::Flats) : sharp;
    return usual == other ? usual : usual + "/" + other;
}

inline std::string capoName(const std::int32_t capo)
{
    return capo == 0 ? "No capo" : "Capo " + std::to_string(capo);
}

inline std::string padded(const std::string& text, const std::int32_t width)
{
    return juce::String(text).paddedRight(' ', width).toStdString();
}

inline juce::String countText(const std::size_t count, const juce::String& noun)
{
    return juce::String(count) + " " + noun + (count == 1 ? "" : "s");
}

inline std::string readableName(const std::string& id)
{
    std::string name = id;
    std::ranges::replace(name, '-', ' ');
    if (!name.empty())
    {
        name.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(name.front())));
    }
    return name;
}

} // namespace guitarcomposer::plugin
