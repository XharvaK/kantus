#pragma once

#include <juce_core/juce_core.h>

namespace juce {
class UndoManager;
}

namespace tracktion {
inline namespace engine {
class Edit;
}
}

namespace kantus::undo {

/**
    Suppresses nested undo transaction boundaries while a batch runs.

    Controllers normally begin a named transaction before they mutate, which is
    right for a single command. Inside batch.apply the whole batch must land in
    one transaction, so beginTransaction() is a no-op while a BatchScope is
    active on the calling thread.
*/
class BatchScope final {
public:
    BatchScope();
    ~BatchScope();

    BatchScope(const BatchScope&) = delete;
    BatchScope& operator=(const BatchScope&) = delete;
};

/** True while a BatchScope is alive on this thread. */
bool isBatchActive() noexcept;

/** Starts a named transaction unless a batch already owns the transaction. */
void beginTransaction(tracktion::engine::Edit& edit, const juce::String& label);

/** Always starts a new transaction. Only batch.apply uses it, to open the transaction that the
    whole batch shares. */
void beginBatchTransaction(tracktion::engine::Edit& edit, const juce::String& label);

/** Ends the open transaction when it holds actions and no batch is running, so the next change
    starts a new undo step. Keeps a batch's transaction intact. Does not wait for the clock. */
void sealOpenTransaction(tracktion::engine::Edit& edit);

/** Empties the undo history after a document is built, loaded or migrated, so it opens with
    no undo steps. Sorts the tracks by type first without undo: Tracktion runs that sort on an
    async update after tracks are added, through the Edit's undo manager, and it would
    otherwise land as a stray first step. Also drops the last transaction's name, which JUCE
    keeps across a clear and would give to the next unnamed change. */
void clearHistory(tracktion::engine::Edit& edit);

/** True while actions have been performed in a transaction that undo would revert at once.
    False right after a seal and after undo or redo, which both close the open transaction. */
bool hasOpenTransaction(const juce::UndoManager& undoManager) noexcept;

/** Identifies the current position in an undo history by the label and creation time of the
    transaction that Undo would revert, plus the recent history labels. Two different positions
    with the same labels differ in time, unlike a joined label list; the recent labels keep
    positions apart inside one millisecond; and the history cap moving a step does not change it.
    An empty history gives an empty signature. */
juce::String makeHistoryPositionSignature(const juce::UndoManager& undoManager);

} // namespace kantus::undo
