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
        undoManager.beginNewTransaction(undoManager.getCurrentTransactionName());

        // The history position signature tells transactions apart by their millisecond time.
        // Wait until the clock actually moves, so an action right after a save always gets a
        // different stamp from the saved transaction, even on a coarse system clock.
        const auto sealedAt = juce::Time::getCurrentTime();

        while (juce::Time::getCurrentTime() == sealedAt)
            juce::Thread::sleep(1);
    }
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
