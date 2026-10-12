// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <functional>
#include <juce_events/juce_events.h>
#include <memory>

namespace guitarcomposer::plugin
{

// Runs engine requests off the message and audio threads and delivers results on the message
// thread. Callers guard the receiving component with juce::Component::SafePointer, because the
// component may be gone by the time the result arrives.
class EngineWorker
{
  public:
    EngineWorker() = default;
    ~EngineWorker() { pool_.removeAllJobs(true, 5000); }

    EngineWorker(const EngineWorker&) = delete;
    EngineWorker& operator=(const EngineWorker&) = delete;

    template <typename Result>
    void submit(std::function<Result()> job, std::function<void(Result)> onDone,
                std::function<bool()> stillWanted)
    {
        pool_.addJob(
            [job = std::move(job), onDone = std::move(onDone), stillWanted = std::move(stillWanted)]() mutable
            {
                if (!stillWanted())
                {
                    return;
                }
                auto result = std::make_shared<Result>(job());
                juce::MessageManager::callAsync([result, onDone = std::move(onDone)]
                                                { onDone(std::move(*result)); });
            });
    }

  private:
    juce::ThreadPool pool_{
        juce::ThreadPoolOptions{}.withThreadName("GuitarComposer engine").withNumberOfThreads(1)};
};

} // namespace guitarcomposer::plugin
