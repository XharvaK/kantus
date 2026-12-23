#pragma once

#include <juce_core/juce_core.h>

#include <functional>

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

/**
    While one lives, every undo step made on this thread carries this title instead of its own
    label. That is how the steps of one Auris request are known to belong together: Undo then
    takes them back as one. Titles are unique in a song's history (AurisRequests makes them).
*/
class RequestScope final {
public:
    explicit RequestScope(const juce::String& title);
    ~RequestScope();

    RequestScope(const RequestScope&) = delete;
    RequestScope& operator=(const RequestScope&) = delete;

private:
    juce::String previous;
};

/** The title of the request running on this thread, or empty. */
juce::String requestTitle();
/** The title a request gets: "Auris: make the chorus bigger". */
juce::String makeRequestTitle(const juce::String& words);
/** True for a step made by a request. */
bool isRequestTitle(const juce::String& stepName);
/** The title for steps that come one by one and belong together, such as the parts Magenta plays one
    after the other: "Magenta: Play 5 Parts", with a number where the history has that one already. */
juce::String makeRunTitle(const juce::UndoManager& undoManager, const juce::String& what);
/** True for a step that one Undo takes back with its neighbours of the same title. */
bool isRunTitle(const juce::String& stepName);

/** Names the step in progress, as setCurrentTransactionName does, but leaves a request's title. */
void nameTransaction(tracktion::engine::Edit& edit, const juce::String& label);

/** How many steps one Undo takes back: the whole run of steps with one title, else 1 (0: nothing). */
int stepsInOneUndo(const juce::UndoManager& undoManager);
int stepsInOneRedo(const juce::UndoManager& undoManager);
/** How many steps lie between now and the point before the request's first step, the owner's own
    later steps included. 0 when none of its steps can be undone. */
int stepsToUndoRequest(const juce::UndoManager& undoManager, const juce::String& title);
/** The same towards Redo, up to and including the request's last step. */
int stepsToRedoRequest(const juce::UndoManager& undoManager, const juce::String& title);

/** For a change that starts no transaction, such as a knob on a keyboard: whoever waits for the next
    change of the song hears about it first. Message thread. */
void aboutToChange();

/** Starts a named transaction unless a batch already owns the transaction. */
void beginTransaction(tracktion::engine::Edit& edit, const juce::String& label);

/** Always starts a new transaction. Only batch.apply uses it, to open the transaction that the
    whole batch shares. */
void beginBatchTransaction(tracktion::engine::Edit& edit, const juce::String& label);

/** Starts a new transaction without a name, for whatever changes next. Used after a request, so
    the owner's next change is not taken for one of the request's. */
void beginUnnamedTransaction(tracktion::engine::Edit& edit);

/** Runs right before the next change starts, on the message thread, until it is replaced. "Hear it
    before" uses it: a change that lands while the old version plays would otherwise cut off the
    way back. An empty function removes it. */
void setBeforeChange(std::function<void()> callback);

/** Ends the open transaction when it holds actions and no batch is running, so the next change
    starts a new undo step. Keeps a batch's transaction intact. Does not wait for the clock. */
void sealOpenTransaction(tracktion::engine::Edit& edit);

/** Runs every undo and redo. The engine's undo changes the stored value of a setting and leaves the
    running effect where it was, so the sound and the knob would not move back. This gives every
    fader, effect, send and Smart Control the values the song holds now. A setting whose curve is
    gone returns to where it was set by hand: while it followed the curve, the curve's values were
    stored over it. Returns what the step returned. */
bool step(tracktion::engine::Edit& edit, const std::function<bool()>& undoOrRedo);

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
