#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <memory>

namespace kantus {

namespace te = tracktion;

/** Holds a te::Edit::ScopedRenderStatus that is acquired and released on the message thread.
    Tracktion frees the live playback context while a render runs, which must happen on the
    message thread, so worker threads hop there for both steps. It also waits for sounds that
    are still loading: a track without its samples would come out as another instrument. */
class MessageThreadRenderStatus final {
public:
    explicit MessageThreadRenderStatus(te::Edit& editToRender);
    ~MessageThreadRenderStatus();

    MessageThreadRenderStatus(const MessageThreadRenderStatus&) = delete;
    MessageThreadRenderStatus& operator=(const MessageThreadRenderStatus&) = delete;

    /** False when the message thread could not be reached because the worker was asked to exit. */
    bool isHeld() const noexcept;

    /** Releases statuses that cancelled workers could not hand back. Call on the message thread
        right after joining a render worker, before its Edit can be destroyed. Safe to repeat.
        Render tasks parked with orphanRenderTask() are destroyed here first, so the status is
        only released after the render graph and its plugins are gone. */
    static void releaseOrphans();
    static int getOrphanCountForTest();

    /** Parks a render task for destruction on the message thread. A worker whose thread is
        being asked to exit cannot hand its node player back, so the task is destroyed by
        releaseOrphans() after the worker has been joined instead of on that worker. */
    static void orphanRenderTask(std::unique_ptr<te::Renderer::RenderTask> task);
    static int getOrphanedRenderTaskCountForTest();

    /** Whether any track's samples are still being read. Message thread. */
    static bool isAnySoundLoading(te::Edit& edit);

    /** True when the most recent acquisition by any worker ran on the message thread. */
    static bool lastAcquireRanOnMessageThreadForTest();

    /** True when the last parked render task was destroyed on the message thread. */
    static bool didLastRenderTaskDestructionRunOnMessageThreadForTest();
    static int getDestroyedRenderTaskCountForTest();
    static void resetRenderTaskStatsForTest();

private:
    te::Edit& edit;
    std::unique_ptr<te::Edit::ScopedRenderStatus> status;
};

} // namespace kantus
