#include "engine/RenderThreading.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

namespace kantus {
namespace {

std::atomic<bool> lastWorkerAcquireOnMessageThread { false };

std::mutex orphanMutex;
std::vector<std::unique_ptr<te::Edit::ScopedRenderStatus>> orphans;

bool canTouchEditWithoutHop()
{
    return juce::MessageManager::getInstanceWithoutCreating() == nullptr
           || juce::MessageManager::existsAndIsCurrentThread();
}

/** Tracktion rebuilds a curve's iterator on a 10 ms timer after the curve changes (clip
    curve modifiers in particular), so a render that starts before that timer fires would
    play the old curve. updateStream runs any pending rebuild now. Message thread only. */
void flushPendingAutomationStreams(te::Edit& edit)
{
    if (!juce::MessageManager::existsAndIsCurrentThread())
        return;

    for (auto* parameter : edit.getAllAutomatableParams(true))
        if (parameter != nullptr)
            parameter->updateStream();
}

} // namespace

MessageThreadRenderStatus::MessageThreadRenderStatus(te::Edit& editToRender)
    : edit(editToRender)
{
    if (canTouchEditWithoutHop()) {
        flushPendingAutomationStreams(edit);
        status = std::make_unique<te::Edit::ScopedRenderStatus>(edit, true);
        return;
    }

    // Worker thread: Tracktion frees the playback context here, which must run on the message
    // thread. A worker that is asked to exit while it waits gets false and holds nothing.
    // The lambda only runs if the wait succeeded, so it never outlives this constructor.
    const bool acquired = te::callBlockingCatching([this] {
        lastWorkerAcquireOnMessageThread.store(juce::MessageManager::existsAndIsCurrentThread());
        flushPendingAutomationStreams(edit);
        status = std::make_unique<te::Edit::ScopedRenderStatus>(edit, true);
    });

    if (!acquired) {
        lastWorkerAcquireOnMessageThread.store(false);
        status.reset();
    }
}

MessageThreadRenderStatus::~MessageThreadRenderStatus()
{
    if (status == nullptr)
        return;

    if (canTouchEditWithoutHop()) {
        status.reset();
        return;
    }

    // Releasing may reallocate the playback context, so it hops to the message thread too. If the
    // hop is refused because this worker is being cancelled, the status is parked in the orphan
    // list until the message thread releases it.
    auto* raw = status.release();
    const bool released = te::callBlockingCatching([raw] {
        std::unique_ptr<te::Edit::ScopedRenderStatus> owned(raw);
    });

    if (!released) {
        {
            std::scoped_lock lock(orphanMutex);
            orphans.emplace_back(raw);
        }

        juce::MessageManager::callAsync([] { MessageThreadRenderStatus::releaseOrphans(); });
    }
}

bool MessageThreadRenderStatus::isHeld() const noexcept
{
    return status != nullptr;
}

void MessageThreadRenderStatus::releaseOrphans()
{
    jassert(juce::MessageManager::getInstance()->isThisTheMessageThread());

    std::vector<std::unique_ptr<te::Edit::ScopedRenderStatus>> toRelease;
    {
        std::scoped_lock lock(orphanMutex);
        toRelease.swap(orphans);
    }

    // Destroyed outside the lock, on the message thread.
    toRelease.clear();
}

int MessageThreadRenderStatus::getOrphanCountForTest()
{
    std::scoped_lock lock(orphanMutex);
    return static_cast<int>(orphans.size());
}

bool MessageThreadRenderStatus::lastAcquireRanOnMessageThreadForTest()
{
    return lastWorkerAcquireOnMessageThread.load();
}

} // namespace kantus
