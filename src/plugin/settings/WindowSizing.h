// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace guitarcomposer::plugin
{

struct WindowSize
{
    std::int32_t width = 0;
    std::int32_t height = 0;

    bool operator==(const WindowSize&) const = default;
};

inline constexpr WindowSize kMinimumWindowSize{.width = 1280, .height = 800};
inline constexpr std::array<WindowSize, 6> kWindowSizePresets{{{.width = 1280, .height = 800},
                                                               {.width = 1440, .height = 900},
                                                               {.width = 1600, .height = 1000},
                                                               {.width = 1920, .height = 1080},
                                                               {.width = 2560, .height = 1440},
                                                               {.width = 3840, .height = 2160}}};
inline constexpr std::int32_t kMaxWindowDimension = 16384;
inline constexpr std::uint32_t kResizeSettleMs = 500;

std::vector<WindowSize> offeredWindowSizes(WindowSize screen);

std::optional<WindowSize> nearestWindowSize(WindowSize size, const std::vector<WindowSize>& offered);

WindowSize fittedWindowSize(WindowSize wanted, WindowSize screen);

std::string windowSizeLabel(WindowSize size);

/// Gives a window size to remember only once resizing has stopped, and never a size the window took
/// because a setting changed, which whoever changed the setting decides about. Resizes shortly
/// after a settings change count as part of it, while the window is still settling at its new size. A window
/// that has just been shown calls expectSettling() so that the host's adjustments count the same way.
/// A window closing early asks for pending(), the size that had not settled yet.
class WindowSizeTracker
{
  public:
    explicit WindowSizeTracker(const WindowSize opened) : lastSeen_(opened) {}

    void resized(WindowSize size, std::uint32_t nowMs);
    void resizedBySettings(WindowSize size, std::uint32_t nowMs);
    void expectSettling(std::uint32_t nowMs);
    std::optional<WindowSize> settled(std::uint32_t nowMs);
    [[nodiscard]] std::optional<WindowSize> pending() const;

  private:
    bool sizeChanged(WindowSize size);

    WindowSize lastSeen_;
    std::optional<std::uint32_t> changedAtMs_;
    std::optional<std::uint32_t> settlingFromMs_;
};

} // namespace guitarcomposer::plugin
