#include "tests/AuditFixSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/SessionSafety.h"

#include <juce_core/juce_core.h>

namespace kantus::tests {

namespace {

namespace te = tracktion;

const juce::Identifier kProbeId { "auditH5Probe" };
const juce::String kSameLabel { "Audit Same Label" };

// Transaction times have millisecond resolution, so pause before each transaction
// that must be told apart from its neighbours by time stamp.
void beginLabelledTransaction(te::Edit& edit, const juce::String& label)
{
    juce::Thread::sleep(3);
    edit.getUndoManager().beginNewTransaction(label);
}

void setProbe(te::Edit& edit, int value)
{
    edit.state.setProperty(kProbeId, value, &edit.getUndoManager());
}

// Removes the probe without recording an undo step, then leaves the session clean.
void restoreProbe(AudioSession& session)
{
    auto& edit = session.getEdit();
    edit.state.removeProperty(kProbeId, nullptr);
    session.getSessionSafety().markClean();
}

//==============================================================================
// Undo to a save point, then a new action with the same label: the document differs.
void testSameLabelAfterUndoReadsDirty(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& safety = session.getSessionSafety();

    beginLabelledTransaction(edit, kSameLabel);
    setProbe(edit, 1);
    safety.markClean();
    edit.getUndoManager().undo();

    beginLabelledTransaction(edit, kSameLabel);
    setProbe(edit, 2);

    check("Audit H5 same label after undo reads dirty", safety.isDirty());

    restoreProbe(session);
}

// Undoing the only change made after a save returns to the saved document.
void testUndoBackToSavePointReadsClean(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& safety = session.getSessionSafety();

    safety.markClean();
    beginLabelledTransaction(edit, kSameLabel);
    setProbe(edit, 1);
    edit.getUndoManager().undo();

    check("Audit H5 undo back to the save point reads clean", !safety.isDirty());

    restoreProbe(session);
}

// Redo after undoing past the save point restores the saved document.
void testRedoAfterUndoPastSavePointReadsClean(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& safety = session.getSessionSafety();

    beginLabelledTransaction(edit, kSameLabel);
    setProbe(edit, 1);
    safety.markClean();
    edit.getUndoManager().undo();
    const bool dirtyAfterUndo = safety.isDirty();
    edit.getUndoManager().redo();

    check("Audit H5 redo after undo past save point reads clean",
          dirtyAfterUndo && !safety.isDirty());

    restoreProbe(session);
}

// A change made after a save, without an intervening transaction boundary, must not
// be absorbed into the saved state.
void testActionsAfterSaveInOpenTransactionReadDirty(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& safety = session.getSessionSafety();

    beginLabelledTransaction(edit, kSameLabel);
    setProbe(edit, 1);
    safety.markClean();
    setProbe(edit, 2);

    check("Audit H5 actions after save in the open transaction read dirty", safety.isDirty());

    restoreProbe(session);
}

// At the undo history cap the oldest step is dropped; a new step with the same label
// must still change the signature.
void testSameLabelAtHistoryCapReadsDirty(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& safety = session.getSessionSafety();
    auto& undoManager = edit.getUndoManager();
    const int normalDepth = safety.getUndoHistoryDepth();

    constexpr int kCapForTest = 3;
    undoManager.setMaxNumberOfStoredUnits(1, kCapForTest);

    for (int i = 0; i < kCapForTest + 1; ++i) {
        beginLabelledTransaction(edit, kSameLabel);
        setProbe(edit, i + 1);
    }

    safety.markClean();

    beginLabelledTransaction(edit, kSameLabel);
    setProbe(edit, 99);

    check("Audit H5 same label at the history cap reads dirty", safety.isDirty());

    SessionSafety::applyUndoHistoryLimit(edit, normalDepth);
    restoreProbe(session);
}

// Every undo or redo, and every new action, must bump the session revision.
void testRevisionBumpsOnSameLabelActionAfterUndo(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& undoManager = edit.getUndoManager();

    const auto revisionBefore = session.getStateRevision();

    beginLabelledTransaction(edit, kSameLabel);
    setProbe(edit, 1);
    undoManager.dispatchPendingMessages();
    const auto revisionAfterAction = session.getStateRevision();

    undoManager.undo();
    undoManager.dispatchPendingMessages();
    const auto revisionAfterUndo = session.getStateRevision();

    beginLabelledTransaction(edit, kSameLabel);
    setProbe(edit, 2);
    undoManager.dispatchPendingMessages();
    const auto revisionAfterSameLabel = session.getStateRevision();

    check("Audit H5 revision bumps on a same-label action after undo",
          revisionAfterAction > revisionBefore
              && revisionAfterUndo > revisionAfterAction
              && revisionAfterSameLabel > revisionAfterUndo);

    restoreProbe(session);
}

} // namespace

//==============================================================================
void runAuditFixSelfTests(AudioSession& session, const CheckFn& check)
{
    testSameLabelAfterUndoReadsDirty(session, check);
    testUndoBackToSavePointReadsClean(session, check);
    testRedoAfterUndoPastSavePointReadsClean(session, check);
    testActionsAfterSaveInOpenTransactionReadDirty(session, check);
    testSameLabelAtHistoryCapReadsDirty(session, check);
    testRevisionBumpsOnSameLabelActionAfterUndo(session, check);
}

} // namespace kantus::tests
