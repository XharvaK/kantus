#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <memory>

namespace kantus {

namespace te = tracktion;

/** Tracks to render, by their ids. A render waits for sounds that load, and stems come one after the
    other: the song may change meanwhile, and a track can be gone by the time it is needed. */
class RenderTracks final {
public:
    RenderTracks() = default;
    RenderTracks(const juce::Array<te::Track*>& tracks);
    RenderTracks(std::initializer_list<te::Track*> tracks) : RenderTracks(juce::Array<te::Track*>(tracks)) {}
    RenderTracks(const juce::Array<te::EditItemID>& trackIds) : ids(trackIds) {}
    static RenderTracks wholeSong();

    bool isEmpty() const noexcept { return ! everything && ids.isEmpty(); }
    /** Those that are in the song now. Message thread. */
    juce::Array<te::Track*> find(te::Edit& edit) const;
    /** The same with the tracks that feed them, and which ones those are: sidechain sources, key buses
        and the like. They are in the graph but not heard. */
    juce::Array<te::Track*> findWithSources(te::Edit& edit, juce::Array<te::EditItemID>& sources) const;

private:
    bool everything = false;
    juce::Array<te::EditItemID> ids;
};

/** Builds the render of these tracks on the message thread, where nobody takes one away meanwhile, and
    fills in `params.tracksToDo`. Null when none of them is in the song any more, or when this thread
    is asked to exit. */
std::unique_ptr<te::Renderer::RenderTask> makeRenderTask(const juce::String& name, const RenderTracks& tracks,
                                                         te::Renderer::Parameters params, bool playLeadIns = false);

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
