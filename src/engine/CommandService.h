#pragma once

#include "engine/AudioSession.h"

#include <juce_core/juce_core.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace kantus {

class AudioSession;
class CommandService;

/** Folder that agent-requested files (screenshots, render evidence) are written under:
    the user application data folder, Kantus\agent-output (the same base as the freeze folder). */
juce::File getAgentOutputRoot();

/** Resolves a file path an agent asked to write. A relative path lands under the agent
    output root. "." and ".." are folded before the check. Returns false, and leaves
    resolved untouched, when the result is outside the agent output root and the temp folder. */
bool resolveAgentOutputPath(const juce::String& pathText, juce::File& resolved);

/**
    Result envelope for one engine command (report 15 section 4.4).

    status is one of applied_verified, applied, rejected, needs_confirmation or
    runtime. stateClass is document, session or runtime. Every result carries the
    revision it was executed against and the undo and redo depth, so an agent can
    checkpoint and roll back deterministically.
*/
struct CommandResult {
    juce::String requestId;
    juce::String status;     // applied_verified, applied, rejected, needs_confirmation, runtime
    juce::String stateClass; // document, session, runtime
    std::uint64_t revision = 0;
    int undoDepth = 0;
    int redoDepth = 0;
    juce::Array<juce::var> applied;
    juce::Array<juce::var> warnings;
    juce::var readback;
    juce::String errorCode;
    juce::String errorMessage;

    /** JSON form of the envelope, used by the CLI and the remote API. */
    juce::var toVar() const;
};

/** One registered engine command with its metadata and handler. */
struct CommandSpec {
    juce::String id;
    juce::String label;
    juce::String safetyClass; // read, reversible, destructive, expensive, runtime
    juce::String stateClass;  // document, session, runtime
    juce::var argumentSchema;
    std::function<CommandResult(CommandService&, const juce::var&)> handler;
    bool handlesDryRun = false; // the handler builds a real preview itself
    bool undoable = true;       // false when the command writes outside the Edit undo history
};

/** Control surface for work running inside a tracked background job. */
struct BackgroundJobContext {
    /** True once render.cancel or shutdown has asked the job to stop. Valid while work runs. */
    const std::atomic<bool>* cancelFlag = nullptr;
    /** Polls cancelFlag, the job thread's exit flag and JUCE's thread exit flag. */
    std::function<bool()> cancelled;
    /** Reports progress in 0..1 through render.status. */
    std::function<void(float)> setProgress;
    /** Runs a change on the message thread as part of the Auris request the job was started in. */
    std::function<void(const std::function<void()>&)> runForRequest;
};

/** Runs fn on the message thread and waits for it to finish. Returns false when the job was
    cancelled before fn started. Safe to call from a background job worker. */
bool runOnMessageThreadForJob(const std::function<void()>& fn, const BackgroundJobContext& context);

/**
    Headless engine command service for agents, the CLI and the remote API.

    Contract:
    - every mutating document command is one undo transaction with a readable label;
    - a request id makes retries safe (the last 512 results are kept; a reused id for another op is rejected);
    - expectedRevision rejects stale writes with rejected.stale_revision;
    - destructive commands require confirmed == true, else needs_confirmation;
    - dryRun returns the would-be applied list and warnings and changes nothing;
    - every result carries revision, undoDepth, redoDepth and stateClass.

    No UI, no message boxes, no dialogs. Commands run on the calling thread;
    render.export runs ExportController on a background worker and reports through
    render.status.
*/
class CommandService final : private AudioSession::Listener {
public:
    explicit CommandService(AudioSession& session);
    ~CommandService();

    CommandService(const CommandService&) = delete;
    CommandService& operator=(const CommandService&) = delete;

    /** Every command this build knows, in catalog order. */
    static const std::vector<CommandSpec>& specs();
    /** One of them, or nullptr. */
    static const CommandSpec* findSpec(const juce::String& id);

    /**
        Executes one command.

        requestId makes a retry return the stored result and apply nothing twice.
        expectedRevision rejects the call when it does not match the current
        revision (read commands ignore it). dryRun reports without writing.
        confirmed is required for destructive commands.
    */
    CommandResult execute(const juce::String& id,
                          const juce::var& args,
                          const juce::String& requestId = {},
                          std::optional<std::uint64_t> expectedRevision = std::nullopt,
                          bool dryRun = false,
                          bool confirmed = false);

    /** Full session state, including revision, undoDepth and redoDepth. */
    juce::var getState() const;

    /** JSON Schema per command, generated from the same registry the handlers use. */
    juce::var getSchema() const;

    /** Compact command catalog: id, label, safetyClass and stateClass. */
    juce::var listCommands() const;

    /** True when the last execute() call ran off the message thread. */
    bool lastCallWasOffMessageThread() const;

    /** True while batch.apply runs one of its inner ops. */
    bool isInBatch() const;

    /** Drops the per-Edit idempotency and agent-step caches (called when the Edit is replaced). */
    void resetPerEditState();

    /** The dryRun and confirmed flags of the execute() call in progress. */
    bool isDryRunCall() const;
    bool wasConfirmedCall() const;

    /** The expectedRevision the execute() call in progress was made with, if any. */
    std::optional<std::uint64_t> getCallExpectedRevision() const;

    /** The document revision the service will stamp on the next envelope. */
    std::uint64_t getRevision() const;

    /** Test hook: how many idempotent results are stored and how many bytes they hold. */
    std::size_t idempotentCacheEntriesForTest() const;
    std::size_t idempotentCacheBytesForTest() const;

    /** Test hooks: how many background/render jobs are still recorded and how many keep a joinable thread. */
    std::size_t backgroundJobCountForTest() const;
    std::size_t unjoinedBackgroundThreadsForTest() const;

    /** Undo ledger for history.undo (L7). recordAgentCommand remembers the newest undo step when a
        command changed the history (historyBefore is undo::makeHistoryPositionSignature from before
        it ran). isNewestUndoStepAgents tells whether the newest step is one of those. Undo and redo
        keep a step's name, so neither needs to update the ledger. */
    void recordAgentCommand(const juce::String& historyBefore);
    bool isNewestUndoStepAgents() const;

    /** Runs an analysis/work function on a tracked background job (`E1-05`, `A-06`), returning
        a `{ jobId, state: "running" }` readback whose final result is reported via `render.status`. */
    CommandResult startBackgroundJob(const juce::String& opName,
                                     const juce::String& pathLabel,
                                     bool claimRender,
                                     std::function<CommandResult()> work,
                                     std::shared_ptr<te::Edit> ownedEdit = {});

    /** Same job table, with progress and cancellation control for the worker. */
    CommandResult startBackgroundJob(const juce::String& opName,
                                     const juce::String& pathLabel,
                                     bool claimRender,
                                     std::function<CommandResult(const BackgroundJobContext&)> work,
                                     std::shared_ptr<te::Edit> ownedEdit = {});

    /** Makes an isolated copy of the open Edit for a background analysis job. The returned
        pointer deletes its copy on the message thread. */
    std::shared_ptr<te::Edit> createRenderEditCopy(juce::String* error = nullptr);

    /** Lists the running and finished jobs in the shared job table without retiring them. */
    CommandResult listJobsCommand(const juce::var& args);

    /** The session this service drives. Handlers use it; callers normally do not. */
    AudioSession& getSession() const noexcept { return session; }

private:
    static std::vector<CommandSpec> buildSpecs();
    void onEditReplaced(te::Edit&) override;

    CommandResult startRenderCommand(const juce::var& args);
    CommandResult getRenderStatusCommand(const juce::var& args);
    CommandResult cancelRenderCommand(const juce::var& args);
    bool hasRunningRender() const;

    std::uint64_t currentRevision() const;

    struct Impl;
    std::unique_ptr<Impl> impl;
    AudioSession& session;
};

} // namespace kantus
