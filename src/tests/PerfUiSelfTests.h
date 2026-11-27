#pragma once

#include "tests/M2SelfTests.h"

#include <cstdint>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

// Performance UI counters. Owned by stream E (Phase 1).
void runPerfUiSelfTests(AudioSession& session, const CheckFn& check);

} // namespace kantus::tests

namespace kantus::perf_ui {

// Test-only paint and refresh counters (plan 22 item E-01).
//
// The counters are plain integers because every writer and every reader lives on the
// message thread. Each writer is guarded by `enabled`, which is false in normal use, so
// the shipped app pays one predictable load per instrumented call and nothing else.
// A self-test calls `enable()`, reads the fields, then `reset()`s them. The project has
// no separate test binary (the suites live in the shipping exe behind --self-test), so
// the counters are compiled in but inert; a compile-time test build would need a
// CMakeLists change, which stream E does not own.
struct Counters {
    bool enabled = false;

    void enable() noexcept { enabled = true; }
    void disable() noexcept { enabled = false; }
};

/** Arrange view: playback ticks, repaint requests, header rebuilds and drag writes. */
struct ArrangeCounters : Counters {
    int timerTicks = 0;
    int paintCalls = 0;
    int fullRepaints = 0;
    int partialRepaints = 0;
    std::int64_t repaintAreaPx = 0;
    std::int64_t componentAreaPx = 0;
    /** Header widgets created by one rebuild (plan 22 item E-08). */
    int headerWidgetsCreated = 0;
    /** Header widget rebuild passes. */
    int headerRebuilds = 0;
    /** buildTakeFolderInfo calls (plan 22 item E-05). */
    int takeFolderInfoBuilds = 0;
    /** existsAsFile calls from the clip thumbnail path (plan 22 item E-06). */
    int thumbnailExistsChecks = 0;
    /** Clip model writes during one drag (plan 22 item E-09). */
    int dragModelWrites = 0;
    /** Undo transactions opened for a drag (plan 22 item E-09). */
    int dragUndoSteps = 0;

    void reset() noexcept
    {
        timerTicks = 0;
        paintCalls = 0;
        fullRepaints = 0;
        partialRepaints = 0;
        repaintAreaPx = 0;
        componentAreaPx = 0;
        headerWidgetsCreated = 0;
        headerRebuilds = 0;
        takeFolderInfoBuilds = 0;
        thumbnailExistsChecks = 0;
        dragModelWrites = 0;
        dragUndoSteps = 0;
    }

    /** The share of the component that the repaint requests covered on average, 0 to 1. */
    double repaintAreaRatio() const noexcept
    {
        return componentAreaPx > 0
                   ? static_cast<double>(repaintAreaPx) / static_cast<double>(componentAreaPx)
                   : 0.0;
    }
};

/** Piano roll: the same repaint measurement as the arrange view (plan 22 item E-03). */
struct PianoRollCounters : Counters {
    int timerTicks = 0;
    int paintCalls = 0;
    int fullRepaints = 0;
    int partialRepaints = 0;
    std::int64_t repaintAreaPx = 0;
    std::int64_t componentAreaPx = 0;

    void reset() noexcept
    {
        timerTicks = 0;
        paintCalls = 0;
        fullRepaints = 0;
        partialRepaints = 0;
        repaintAreaPx = 0;
        componentAreaPx = 0;
    }

    double repaintAreaRatio() const noexcept
    {
        return componentAreaPx > 0
                   ? static_cast<double>(repaintAreaPx) / static_cast<double>(componentAreaPx)
                   : 0.0;
    }
};

/** Channel strip: which repaint a meter tick asked for and EQ path rebuilds (item E-04). */
struct ChannelStripCounters : Counters {
    int paintCalls = 0;
    int meterTicks = 0;
    int stripRepaintsForMeter = 0;
    int meterChildRepaints = 0;
    int meterChildPaints = 0;
    int eqPathBuilds = 0;

    void reset() noexcept
    {
        paintCalls = 0;
        meterTicks = 0;
        stripRepaintsForMeter = 0;
        meterChildRepaints = 0;
        meterChildPaints = 0;
        eqPathBuilds = 0;
    }
};

/** Mixer: work done while hidden and strips recreated by a refresh (items E-07, E-08). */
struct MixerCounters : Counters {
    int refreshTracksCalls = 0;
    int stripCreates = 0;
    int stripRemovals = 0;
    int meterTicks = 0;
    int meterStripUpdates = 0;
    int meterTrackListLookups = 0;
    int meterTicksWhileHidden = 0;

    void reset() noexcept
    {
        refreshTracksCalls = 0;
        stripCreates = 0;
        stripRemovals = 0;
        meterTicks = 0;
        meterStripUpdates = 0;
        meterTrackListLookups = 0;
        meterTicksWhileHidden = 0;
    }
};

/** Text fitting and audio clip thumbnails (plan 22 item E-06). */
struct TextFitCounters : Counters {
    int widthMeasurements = 0;
    int fits = 0;
    int cacheHits = 0;
    int cacheMisses = 0;

    void reset() noexcept
    {
        widthMeasurements = 0;
        fits = 0;
        cacheHits = 0;
        cacheMisses = 0;
    }
};

/** Right pane list editors: rows rebuilt per timer pass (plan 22 item E-10). */
struct RightPaneCounters : Counters {
    int timerPasses = 0;
    int rowsRebuilt = 0;
    int rowsUpdatedInPlace = 0;

    void reset() noexcept
    {
        timerPasses = 0;
        rowsRebuilt = 0;
        rowsUpdatedInPlace = 0;
    }
};

/** ProjectController take folder info builds (plan 22 item E-05). */
struct TrackInfoCounters : Counters {
    int takeFolderInfoBuilds = 0;
    int takeFolderCacheHits = 0;
    int takeFolderCacheMisses = 0;

    void reset() noexcept
    {
        takeFolderInfoBuilds = 0;
        takeFolderCacheHits = 0;
        takeFolderCacheMisses = 0;
    }
};

/** Built-in plugin editors: paints and timer repaint requests (plan 23 item 2F-06). */
struct BuiltInEditorCounters : Counters {
    int paintCalls = 0;
    int repaintRequests = 0;
    int timerTicks = 0;

    void reset() noexcept
    {
        paintCalls = 0;
        repaintRequests = 0;
        timerTicks = 0;
    }
};

inline ArrangeCounters& arrangeCounters()
{
    static ArrangeCounters counters;
    return counters;
}

inline PianoRollCounters& pianoRollCounters()
{
    static PianoRollCounters counters;
    return counters;
}

inline ChannelStripCounters& channelStripCounters()
{
    static ChannelStripCounters counters;
    return counters;
}

inline MixerCounters& mixerCounters()
{
    static MixerCounters counters;
    return counters;
}

inline TextFitCounters& textFitCounters()
{
    static TextFitCounters counters;
    return counters;
}

inline RightPaneCounters& rightPaneCounters()
{
    static RightPaneCounters counters;
    return counters;
}

inline TrackInfoCounters& trackInfoCounters()
{
    static TrackInfoCounters counters;
    return counters;
}

inline BuiltInEditorCounters& builtInEditorCounters()
{
    static BuiltInEditorCounters counters;
    return counters;
}

} // namespace kantus::perf_ui
