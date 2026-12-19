#include "engine/UndoScope.h"

#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

namespace undo {

namespace {
thread_local int batchDepth = 0;
}

BatchScope::BatchScope()
{
    ++batchDepth;
}

BatchScope::~BatchScope()
{
    --batchDepth;
}

bool isBatchActive() noexcept
{
    return batchDepth > 0;
}

void beginTransaction(te::Edit& edit, const juce::String& label)
{
    if (! isBatchActive())
        edit.getUndoManager().beginNewTransaction(label);
}

void beginBatchTransaction(te::Edit& edit, const juce::String& label)
{
    edit.getUndoManager().beginNewTransaction(label);
}

namespace {

// The order Tracktion's ClipOwner::ClipList::sortClips gives a clip owner's children, which it
// applies on an async update through the Edit's undo manager. That sorter is private to
// Tracktion, so this mirrors it: automation tracks, clips by start, plugins, output devices,
// LFOs. The GAP-6 check in night-session fails if the two drift apart.
struct TracktionClipOrder {
    static int priority(const juce::Identifier& type)
    {
        if (type == te::IDs::AUTOMATIONTRACK) return 0;
        if (te::Clip::isClipState(type))      return 1;
        if (type == te::IDs::PLUGIN)          return 2;
        if (type == te::IDs::OUTPUTDEVICES)   return 3;
        if (type == te::IDs::LFOS)            return 4;
        return -1;
    }

    int compareElements(const juce::ValueTree& first, const juce::ValueTree& second) const noexcept
    {
        const auto difference = priority(first.getType()) - priority(second.getType());
        if (difference != 0)
            return difference;

        if (te::Clip::isClipState(first) && te::Clip::isClipState(second)) {
            const double a = first[te::IDs::start];
            const double b = second[te::IDs::start];
            return a < b ? -1 : (b < a ? 1 : 0);
        }

        return 0;
    }
};

} // namespace

void clearHistory(te::Edit& edit)
{
    // Do now, without undo, the two sorts Tracktion would otherwise run later with undo.
    te::TrackList::sortTracksByType(edit.state, nullptr);
    TracktionClipOrder clipOrder;
    for (auto* track : te::getClipTracks(edit))
        track->state.sort(clipOrder, nullptr, true);

    auto& undoManager = edit.getUndoManager();
    undoManager.clearUndoHistory();
    undoManager.beginNewTransaction();
}

void sealOpenTransaction(te::Edit& edit)
{
    auto& undoManager = edit.getUndoManager();

    if (! isBatchActive() && undoManager.getNumActionsInCurrentTransaction() > 0) {
        // Tracktion sorts a track's children on an async update after a clip is added. Left for
        // later it would open a step of its own, and the first Undo would seem to do nothing.
        TracktionClipOrder clipOrder;
        for (auto* track : te::getClipTracks(edit))
            track->state.sort(clipOrder, &undoManager, true);

        // Close the open transaction, so the next action starts a new undo step. Nothing
        // waits for the wall clock here: the history position signature reads the open
        // transaction state, which clears with this call and returns after an undo, so a
        // new action is a different position even when it lands in the same millisecond
        // with the same label at the history cap. A monotonic seal serial cannot replace
        // the clock tick, because it cannot return to its earlier value after an undo,
        // which the saved position needs.
        undoManager.beginNewTransaction(undoManager.getCurrentTransactionName());
    }
}

bool hasOpenTransaction(const juce::UndoManager& undoManager) noexcept
{
    return undoManager.getNumActionsInCurrentTransaction() > 0;
}

juce::String makeHistoryPositionSignature(const juce::UndoManager& undoManager)
{
    if (! undoManager.canUndo())
        return {};

    // The time stamp is taken when the transaction's first action ran, so it tells apart
    // two transactions that share a label, while redo keeps the same stamp. The depth is
    // deliberately absent: at the history cap, trimming the oldest step changes the depth
    // without moving the position. getUndoDescriptions returns the newest transaction
    // first, so the newest labels stay stable while the cap trims the old end
    // (plan 22 item 2H-B04).
    const auto descriptions = undoManager.getUndoDescriptions();
    const int tailLength = juce::jmin(4, descriptions.size());
    juce::String tail;

    for (int i = 0; i < tailLength; ++i)
        tail << descriptions[i] << "\n";

    return undoManager.getUndoDescription() + "|"
           + juce::String(undoManager.getTimeOfUndoTransaction().toMilliseconds())
           + "|" + tail;
}

} // namespace undo
} // namespace kantus
