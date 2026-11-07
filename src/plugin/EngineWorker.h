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

// Runs engine requests off the message and audio threads and delivers results on the message
// thread, only while the receiving component still exists and the request is still the newest.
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
        auto isCurrent = request.next();
        submit<Result>([job = std::move(job), isCurrent] { return job(isCurrent); },
                       [safe = juce::Component::SafePointer(&owner), isCurrent, show = std::move(show)](Result result)
                       {
                           if (safe != nullptr && isCurrent())
                           {
                               show(std::move(result));
                           }
                       },
                       isCurrent);
    }

  private:
    template <typename Result>
    void submit(std::function<Result()> job, std::function<void(Result)> onDone, std::function<bool()> stillWanted)
    {
        pool_.addJob(
            [job = std::move(job), onDone = std::move(onDone), stillWanted = std::move(stillWanted)]() mutable
            {
                if (!stillWanted())
                {
                    return;
                }
                auto result = std::make_shared<Result>(job());
                juce::MessageManager::callAsync([result, onDone = std::move(onDone)] { onDone(std::move(*result)); });
            });
    }

    juce::ThreadPool pool_{juce::ThreadPoolOptions{}.withThreadName("GuitarComposer engine").withNumberOfThreads(1)};
};

} // namespace guitarcomposer::plugin
