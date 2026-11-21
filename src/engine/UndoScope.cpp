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

    if (! isBatchActive() && undoManager.getNumActionsInCurrentTransaction() > 0)
        undoManager.beginNewTransaction(undoManager.getCurrentTransactionName());
}

juce::String makeHistoryPositionSignature(const juce::UndoManager& undoManager)
{
    if (! undoManager.canUndo())
        return "0||0";

    // The time stamp is taken when the transaction's first action ran, so it tells apart
    // two transactions that share a label and depth, while redo keeps the same stamp.
    return juce::String(undoManager.getUndoDescriptions().size()) + "|"
           + undoManager.getUndoDescription() + "|"
           + juce::String(undoManager.getTimeOfUndoTransaction().toMilliseconds());
}

} // namespace undo
} // namespace kantus
