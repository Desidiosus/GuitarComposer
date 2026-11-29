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

inline constexpr WindowSize kDefaultWindowSize{.width = 1280, .height = 800};
inline constexpr std::array<WindowSize, 6> kWindowSizePresets{{kDefaultWindowSize,
                                                               {.width = 1440, .height = 900},
                                                               {.width = 1600, .height = 1000},
                                                               {.width = 1920, .height = 1080},
                                                               {.width = 2560, .height = 1440},
                                                               {.width = 3840, .height = 2160}}};
inline constexpr std::int32_t kMaxWindowDimension = 16384;
inline constexpr std::uint32_t kResizeSettleMs = 500;

WindowSize minimumWindowSize(std::int32_t fontPercent);

std::vector<WindowSize> offeredWindowSizes(WindowSize minimum, WindowSize screen);

std::optional<WindowSize> nearestWindowSize(WindowSize size, const std::vector<WindowSize>& offered);

WindowSize fittedWindowSize(WindowSize wanted, WindowSize minimum, WindowSize screen);

std::string windowSizeLabel(WindowSize size);

/// Reports a size to remember once resizing stops. Resizes from a settings change don't count, and neither do
/// the host's adjustments while a window settles after expectSettling(). A window that closes early takes
/// pending().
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
