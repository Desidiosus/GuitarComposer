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

/// Delivers a result on the message thread, and only while its component exists and its request is the newest.
class EngineWorker
{
  public:
    EngineWorker() = default;
    ~EngineWorker() { pool_.removeAllJobs(true, 5000); }

    EngineWorker(const EngineWorker&) = delete;
    EngineWorker& operator=(const EngineWorker&) = delete;

    template <typename Result>
    void submitLatest(LatestRequest& request, juce::Component& owner, std::function<Result()> job,
                      std::function<void(Result)> onResult)
    {
        submitStoppable<Result>(
            request, owner, [job = std::move(job)](const std::function<bool()>&) { return job(); },
            std::move(onResult));
    }

    template <typename Result>
    void submitStoppable(LatestRequest& request, juce::Component& owner,
                         std::function<Result(const std::function<bool()>& stillWanted)> job,
                         std::function<void(Result)> onResult)
    {
        pool_.addJob(
            [isCurrent = request.next(), safe = juce::Component::SafePointer(&owner), job = std::move(job),
             onResult = std::move(onResult)]() mutable
            {
                if (!isCurrent())
                {
                    return;
                }
                auto result = std::make_shared<Result>(job(isCurrent));
                juce::MessageManager::callAsync(
                    [result, isCurrent, safe = std::move(safe), onResult = std::move(onResult)]
                    {
                        if (safe != nullptr && isCurrent())
                        {
                            onResult(std::move(*result));
                        }
                    });
            });
    }

  private:
    juce::ThreadPool pool_{juce::ThreadPoolOptions{}.withThreadName("GuitarComposer engine").withNumberOfThreads(1)};
};

} // namespace guitarcomposer::plugin
