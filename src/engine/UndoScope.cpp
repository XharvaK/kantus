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

void sealOpenTransaction(te::Edit& edit)
{
    auto& undoManager = edit.getUndoManager();

    if (! isBatchActive() && undoManager.getNumActionsInCurrentTransaction() > 0) {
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
    // without moving the position. The recent labels cover two transactions made inside
    // the same millisecond, and the cap trims from the old end, so a suffix stays stable.
    const auto descriptions = undoManager.getUndoDescriptions();
    const int tailLength = juce::jmin(4, descriptions.size());
    juce::String tail;

    for (int i = descriptions.size() - tailLength; i < descriptions.size(); ++i)
        tail << descriptions[i] << "\n";

    return undoManager.getUndoDescription() + "|"
           + juce::String(undoManager.getTimeOfUndoTransaction().toMilliseconds())
           + "|" + tail;
}

} // namespace undo
} // namespace kantus
