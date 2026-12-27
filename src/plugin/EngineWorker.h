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
            request, owner, [plainJob = std::move(job)](const std::function<bool()>&) { return plainJob(); },
            std::move(onResult));
    }

    template <typename Result>
    void submitStoppable(LatestRequest& request, juce::Component& owner,
                         std::function<Result(const std::function<bool()>& stillWanted)> job,
                         std::function<void(Result)> onResult)
    {
        pool_.addJob(
            [isCurrent = request.next(), safeOwner = juce::Component::SafePointer(&owner),
             stoppableJob = std::move(job), deliver = std::move(onResult)]() mutable
            {
                if (!isCurrent())
                {
                    return;
                }
                auto result = std::make_shared<Result>(stoppableJob(isCurrent));
                juce::MessageManager::callAsync(
                    [result, isCurrent, safe = std::move(safeOwner), deliverResult = std::move(deliver)]
                    {
                        if (safe != nullptr && isCurrent())
                        {
                            deliverResult(std::move(*result));
                        }
                    });
            });
    }

  private:
    juce::ThreadPool pool_{juce::ThreadPoolOptions{}.withThreadName("GuitarComposer engine").withNumberOfThreads(1)};
};

} // namespace guitarcomposer::plugin
