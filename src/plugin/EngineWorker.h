// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <juce_events/juce_events.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace guitarcomposer::plugin
{

class LatestRequest
{
  public:
    [[nodiscard]] std::function<bool()> next()
    {
        const std::int32_t request = ++*latest_;
        return [latest = latest_, request] { return *latest == request; };
    }
    // ReSharper disable once CppMemberFunctionMayBeConst
    void cancel() { ++*latest_; }

  private:
    std::shared_ptr<std::atomic<std::int32_t>> latest_ = std::make_shared<std::atomic<std::int32_t>>(0);
};

/// Runs engine requests off the message and audio threads and delivers results on the message
/// thread, only while the receiving component still exists and the request is still the newest.
class EngineWorker
{
  public:
    EngineWorker() = default;
    ~EngineWorker() { pool_.removeAllJobs(true, 5000); }

    EngineWorker(const EngineWorker&) = delete;
    EngineWorker& operator=(const EngineWorker&) = delete;

    template <typename Result>
    void submitLatest(LatestRequest& request, juce::Component& owner, std::function<Result()> job,
                      std::function<void(Result)> show)
    {
        submitStoppable<Result>(
            request, owner, [job = std::move(job)](const std::function<bool()>&) { return job(); }, std::move(show));
    }

    template <typename Result>
    void submitStoppable(LatestRequest& request, juce::Component& owner,
                         std::function<Result(const std::function<bool()>& stillWanted)> job,
                         std::function<void(Result)> show)
    {
        pool_.addJob(
            [isCurrent = request.next(), safe = juce::Component::SafePointer(&owner), job = std::move(job),
             show = std::move(show)]() mutable
            {
                if (!isCurrent())
                {
                    return;
                }
                auto result = std::make_shared<Result>(job(isCurrent));
                juce::MessageManager::callAsync(
                    [result, isCurrent, safe = std::move(safe), show = std::move(show)]
                    {
                        if (safe != nullptr && isCurrent())
                        {
                            show(std::move(*result));
                        }
                    });
            });
    }

  private:
    juce::ThreadPool pool_{juce::ThreadPoolOptions{}.withThreadName("GuitarComposer engine").withNumberOfThreads(1)};
};

} // namespace guitarcomposer::plugin
