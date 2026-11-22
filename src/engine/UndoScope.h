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
    starts a new undo step. Keeps a batch's transaction intact. */
void sealOpenTransaction(tracktion::engine::Edit& edit);

/** Identifies the current position in an undo history: depth, label and creation time of the
    transaction that Undo would revert. Two different positions with the same labels differ in
    time or depth, unlike a joined label list. */
juce::String makeHistoryPositionSignature(const juce::UndoManager& undoManager);

} // namespace kantus::undo
