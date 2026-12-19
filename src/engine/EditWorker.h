#pragma once

#include "engine/RenderThreading.h"

#include <juce_core/juce_core.h>

#include <functional>
#include <utility>

namespace kantus {

/** One background job that reads the current Edit. Destroying it (message thread) asks the job to
    stop and waits until it has, so the Edit can be replaced right after. The job must check
    juce::Thread::currentThreadShouldExit() wherever it can take long; renderRangeToWav does. */
class EditWorker final : private juce::Thread
{
public:
    EditWorker (const juce::String& name, std::function<void()> jobToRun)
        : juce::Thread (name), job (std::move (jobToRun))
    {
        startThread();
    }

    ~EditWorker() override
    {
        stopThread (-1);
        MessageThreadRenderStatus::releaseOrphans();
    }

private:
    void run() override { job(); }

    std::function<void()> job;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EditWorker)
};

} // namespace kantus
