#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <memory>

namespace kantus {

namespace te = tracktion;

/** Holds a te::Edit::ScopedRenderStatus that is acquired and released on the message thread.
    Tracktion frees the live playback context while a render runs, which must happen on the
    message thread, so worker threads hop there for both steps. */
class MessageThreadRenderStatus final {
public:
    explicit MessageThreadRenderStatus(te::Edit& editToRender);
    ~MessageThreadRenderStatus();

    MessageThreadRenderStatus(const MessageThreadRenderStatus&) = delete;
    MessageThreadRenderStatus& operator=(const MessageThreadRenderStatus&) = delete;

    /** False when the message thread could not be reached because the worker was asked to exit. */
    bool isHeld() const noexcept;

    /** Releases statuses that cancelled workers could not hand back. Call on the message thread
        right after joining a render worker, before its Edit can be destroyed. Safe to repeat. */
    static void releaseOrphans();
    static int getOrphanCountForTest();

    /** True when the most recent acquisition by any worker ran on the message thread. */
    static bool lastAcquireRanOnMessageThreadForTest();

private:
    te::Edit& edit;
    std::unique_ptr<te::Edit::ScopedRenderStatus> status;
};

} // namespace kantus
