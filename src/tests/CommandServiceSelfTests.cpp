#include "tests/CommandServiceSelfTests.h"

#include "tests/M2SelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/ProjectController.h"

#include <juce_core/juce_core.h>

#include <cmath>
#include <cstdint>
#include <optional>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* obj = target.getDynamicObject())
        obj->setProperty(name, value);
}

juce::var property(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty(name);

    return {};
}

int undoDepthOf(const AudioSession& session)
{
    auto& edit = const_cast<te::Edit&>(session.getEdit());
    return edit.getUndoManager().getUndoDescriptions().size();
}

te::AudioTrack* findTrackById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID == wanted)
            return track;

    return nullptr;
}

juce::var findCommandEntry(const juce::var& schema, const juce::String& id)
{
    auto* root = schema.getDynamicObject();

    if (root == nullptr)
        return {};

    auto* commands = root->getProperty("commands").getArray();

    if (commands == nullptr)
        return {};

    for (const auto& entry : *commands)
        if (property(entry, "id").toString() == id)
            return entry;

    return {};
}

} // namespace

void runCommandServiceSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();

    const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("KantusCommandSelfTest_"
                                                 + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    CommandService service(session);
    juce::StringArray createdTrackIds;

    // 1. state.get carries the revision and both undo depths.
    {
        const auto result = service.execute("state.get", juce::var(), "self-state");
        auto* readback = result.readback.getDynamicObject();

        const bool ok = result.status == "applied"
                        && result.stateClass == "document"
                        && result.requestId == "self-state"
                        && readback != nullptr
                        && readback->hasProperty("revision")
                        && readback->hasProperty("undoDepth")
                        && readback->hasProperty("redoDepth")
                        && static_cast<juce::int64>(readback->getProperty("revision"))
                               == static_cast<juce::int64>(result.revision)
                        && static_cast<int>(readback->getProperty("undoDepth")) == result.undoDepth;

        check("Cmd_StateHasRevisionAndDepth", ok);
    }

    // 2. track.create returns the new id and exactly one undo step.
    juce::String midiTrackId;
    {
        const int undoBefore = undoDepthOf(session);
        auto args = makeObject();
        setProp(args, "name", "Cmd Service MIDI");
        setProp(args, "kind", "midi");

        const auto result = service.execute("track.create", args, "self-create");
        midiTrackId = property(result.readback, "trackId").toString();

        const bool ok = result.status == "applied_verified"
                        && midiTrackId.isNotEmpty()
                        && findTrackById(edit, midiTrackId) != nullptr
                        && undoDepthOf(session) == undoBefore + 1;

        if (midiTrackId.isNotEmpty())
            createdTrackIds.add(midiTrackId);

        check("Cmd_TrackCreateReturnsIdAndOneUndo", ok);
    }

    // 2b. midi.addNotes takes an array argument. JUCE marks arrays as objects
    //     too, so this guards the validator against treating them as objects.
    {
        auto clipArgs = makeObject();
        setProp(clipArgs, "trackId", midiTrackId);
        setProp(clipArgs, "name", "Cmd Notes Clip");
        auto start = makeObject();
        setProp(start, "bar", 1);
        setProp(clipArgs, "start", start);
        setProp(clipArgs, "lengthBars", 1);

        const auto clipResult = service.execute("clip.createMidi", clipArgs, "self-notes-clip");
        const auto clipId = property(clipResult.readback, "clipId").toString();

        auto note = makeObject();
        setProp(note, "pitch", 60);
        setProp(note, "startBeat", 0.0);
        setProp(note, "lengthBeats", 1.0);
        setProp(note, "velocity", 100);

        juce::Array<juce::var> notes;
        notes.add(note);

        auto noteArgs = makeObject();
        setProp(noteArgs, "clipId", clipId);
        setProp(noteArgs, "notes", juce::var(notes));

        const int undoBefore = undoDepthOf(session);
        const auto noteResult = service.execute("midi.addNotes", noteArgs, "self-notes-add");

        const bool ok = clipResult.status == "applied_verified"
                        && clipId.isNotEmpty()
                        && noteResult.status == "applied_verified"
                        && static_cast<int>(property(noteResult.readback, "noteCount")) == 1
                        && static_cast<int>(property(noteResult.readback, "added")) == 1
                        && undoDepthOf(session) == undoBefore + 1;

        check("Cmd_MidiAddNotesAcceptsArray", ok);
    }

    // 2c. Region commands read, rename and loop a MIDI region, and reject the
    //     audio-only gain parameter with a named argument path.
    {
        auto clipArgs = makeObject();
        setProp(clipArgs, "trackId", midiTrackId);
        setProp(clipArgs, "name", "Cmd Region Clip");
        auto start = makeObject();
        setProp(start, "bar", 5);
        setProp(clipArgs, "start", start);
        setProp(clipArgs, "lengthBars", 2);

        const auto clipResult = service.execute("clip.createMidi", clipArgs, "self-region-clip");
        const auto clipId = property(clipResult.readback, "clipId").toString();

        auto readArgs = makeObject();
        setProp(readArgs, "clipId", clipId);
        const auto read = service.execute("region.read", readArgs, "self-region-read");

        auto renameArgs = makeObject();
        setProp(renameArgs, "clipId", clipId);
        setProp(renameArgs, "name", "Cmd Region Renamed");
        const int undoBefore = undoDepthOf(session);
        const auto renamed = service.execute("region.rename", renameArgs, "self-region-rename");

        auto loopArgs = makeObject();
        setProp(loopArgs, "clipId", clipId);
        setProp(loopArgs, "enabled", true);
        const auto looped = service.execute("region.setLoop", loopArgs, "self-region-loop");

        auto gainArgs = makeObject();
        setProp(gainArgs, "clipId", clipId);
        setProp(gainArgs, "gainDb", -6.0);
        const auto gain = service.execute("region.setGain", gainArgs, "self-region-gain");

        const bool ok = clipResult.status == "applied_verified"
                        && read.status == "applied"
                        && property(read.readback, "type").toString() == "midi"
                        && renamed.status == "applied_verified"
                        && property(renamed.readback, "name").toString() == "Cmd Region Renamed"
                        && looped.status == "applied_verified"
                        && static_cast<bool>(property(looped.readback, "loopEnabled"))
                        && gain.status == "rejected"
                        && gain.errorCode == "rejected.bad_args"
                        && undoDepthOf(session) == undoBefore + 2;

        check("Cmd_RegionReadRenameLoopAndRejectGain", ok);
    }

    // 3. A schema violation names the argument path.
    {
        auto args = makeObject();
        setProp(args, "trackId", midiTrackId);
        // name is required and missing.

        const auto result = service.execute("track.rename", args, "self-badargs");
        auto* readback = result.readback.getDynamicObject();

        const bool ok = result.status == "rejected"
                        && result.errorCode == "rejected.bad_args"
                        && readback != nullptr
                        && readback->getProperty("path").toString() == "name"
                        && result.errorMessage.contains("name");

        check("Cmd_BadArgsRejectedWithPath", ok);
    }

    // 4. An unknown command is a named rejection, not a crash.
    {
        const auto result = service.execute("kantus.no.such.command", juce::var(), "self-unknown");

        check("Cmd_UnknownOpRejected",
              result.status == "rejected"
                  && result.errorCode == "rejected.unknown_op"
                  && result.errorMessage.isNotEmpty());
    }

    // 5. expectedRevision guards stale writes.
    {
        const auto stateResult = service.execute("state.get", juce::var(), "self-stale-state");
        const auto currentRevision = stateResult.revision;
        const int tracksBefore = te::getAudioTracks(edit).size();

        auto args = makeObject();
        setProp(args, "name", "Cmd Stale");
        setProp(args, "kind", "audio");

        const auto result = service.execute("track.create",
                                            args,
                                            "self-stale",
                                            std::optional<std::uint64_t>(currentRevision + 1000));

        const bool ok = result.status == "rejected"
                        && result.errorCode == "rejected.stale_revision"
                        && result.readback.isObject()
                        && static_cast<juce::int64>(property(result.readback, "expectedRevision"))
                               == static_cast<juce::int64>(currentRevision + 1000)
                        && te::getAudioTracks(edit).size() == tracksBefore;

        check("Cmd_StaleRevisionConflict", ok);
    }

    // 6. A repeated request id returns the stored result and applies nothing twice.
    {
        const int undoBefore = undoDepthOf(session);
        const int tracksBefore = te::getAudioTracks(edit).size();

        auto args = makeObject();
        setProp(args, "name", "Cmd Idempotent");
        setProp(args, "kind", "midi");

        const auto first = service.execute("track.create", args, "self-idem");
        const auto second = service.execute("track.create", args, "self-idem");

        const auto firstId = property(first.readback, "trackId").toString();
        const auto secondId = property(second.readback, "trackId").toString();

        const bool ok = first.status == "applied_verified"
                        && second.status == first.status
                        && firstId.isNotEmpty()
                        && firstId == secondId
                        && undoDepthOf(session) == undoBefore + 1
                        && te::getAudioTracks(edit).size() == tracksBefore + 1;

        if (firstId.isNotEmpty())
            createdTrackIds.add(firstId);

        check("Cmd_IdempotentRequestId", ok);
    }

    // 2M-02: read commands must not fill the idempotent cache, while a mutating retry
    // still returns the stored result.
    {
        const auto entriesBefore = service.idempotentCacheEntriesForTest();
        const auto bytesBefore = service.idempotentCacheBytesForTest();

        for (int i = 0; i < 100; ++i)
            service.execute("session.checkout", makeObject(), "2m02-read-" + juce::String(i));

        const auto entriesAfterReads = service.idempotentCacheEntriesForTest();
        const auto bytesAfterReads = service.idempotentCacheBytesForTest();

        auto args = makeObject();
        setProp(args, "name", "2M-02 Mutating Retry");
        setProp(args, "kind", "midi");

        const auto first = service.execute("track.create", args, "2m02-mutating");
        const auto entriesAfterFirst = service.idempotentCacheEntriesForTest();
        const auto second = service.execute("track.create", args, "2m02-mutating");
        const auto entriesAfterRetry = service.idempotentCacheEntriesForTest();

        const auto firstId = property(first.readback, "trackId").toString();
        const auto secondId = property(second.readback, "trackId").toString();

        if (firstId.isNotEmpty())
            createdTrackIds.add(firstId);

        check("2M-02 read commands do not grow the idempotent cache",
              entriesAfterReads == entriesBefore && bytesAfterReads == bytesBefore);

        check("2M-02 a mutating retry still returns the stored result and adds nothing",
              first.status == "applied_verified" && second.status == first.status
                  && firstId == secondId && entriesAfterRetry == entriesAfterFirst);
    }

    // 7. Destructive commands need confirmation; a confirmed call deletes.
    {
        const int undoBefore = undoDepthOf(session);

        auto createArgs = makeObject();
        setProp(createArgs, "name", "Cmd Delete Me");
        setProp(createArgs, "kind", "audio");

        const auto created = service.execute("track.create", createArgs, "self-del-create");
        const auto trackId = property(created.readback, "trackId").toString();

        auto deleteArgs = makeObject();
        setProp(deleteArgs, "trackId", trackId);

        const auto unconfirmed = service.execute("track.delete", deleteArgs, "self-del-1");

        const bool needsConfirmation = unconfirmed.status == "needs_confirmation"
                                       && unconfirmed.readback.isObject()
                                       && static_cast<bool>(property(unconfirmed.readback,
                                                                     "requiresConfirmation"))
                                       && findTrackById(edit, trackId) != nullptr;

        const auto confirmed = service.execute("track.delete",
                                               deleteArgs,
                                               "self-del-2",
                                               std::nullopt,
                                               false,
                                               true);

        const bool deleted = confirmed.status == "applied_verified"
                             && findTrackById(edit, trackId) == nullptr;

        check("Cmd_DestructiveNeedsConfirmation",
              needsConfirmation && deleted && undoDepthOf(session) == undoBefore + 2);
    }

    // 8. A dry run validates and reports, but writes nothing and is not remembered.
    {
        const int undoBefore = undoDepthOf(session);
        const int tracksBefore = te::getAudioTracks(edit).size();

        auto args = makeObject();
        setProp(args, "name", "Cmd Dry Run");
        setProp(args, "kind", "midi");

        const auto dry = service.execute("track.create",
                                         args,
                                         "self-dry",
                                         std::nullopt,
                                         true,
                                         false);

        const bool nothingWritten = dry.status == "applied"
                                    && dry.applied.size() == 1
                                    && static_cast<bool>(property(dry.readback, "dryRun"))
                                    && undoDepthOf(session) == undoBefore
                                    && te::getAudioTracks(edit).size() == tracksBefore
                                    && ! property(dry.readback, "wouldApply").isVoid();

        // The same request id after a dry run must still apply: dry runs are not cached.
        const auto real = service.execute("track.create", args, "self-dry");
        const auto realId = property(real.readback, "trackId").toString();

        const bool thenApplied = real.status == "applied_verified"
                                 && undoDepthOf(session) == undoBefore + 1
                                 && te::getAudioTracks(edit).size() == tracksBefore + 1;

        if (realId.isNotEmpty())
            createdTrackIds.add(realId);

        check("Cmd_DryRunWritesNothing", nothingWritten && thenApplied);
    }

    // 9. Results declare document versus runtime state.
    {
        auto renameArgs = makeObject();
        setProp(renameArgs, "trackId", midiTrackId);
        setProp(renameArgs, "name", "Cmd Service MIDI Renamed");

        const auto document = service.execute("track.rename", renameArgs, "self-class-doc");
        const auto runtime = service.execute("transport.stop", juce::var(), "self-class-runtime");

        check("Cmd_ResultDeclaresStateClass",
              document.status == "applied_verified"
                  && document.stateClass == "document"
                  && runtime.status == "runtime"
                  && runtime.stateClass == "runtime");
    }

    // 10. Runtime transport commands add no undo step.
    {
        const int undoBefore = undoDepthOf(session);

        auto positionArgs = makeObject();
        setProp(positionArgs, "beat", 2.0);

        const auto position = service.execute("transport.setPosition", positionArgs, "self-pos");
        const auto play = service.execute("transport.play", juce::var(), "self-play");
        const auto stop = service.execute("transport.stop", juce::var(), "self-stop");

        const bool ok = position.status == "runtime"
                        && play.status == "runtime"
                        && stop.status == "runtime"
                        && std::abs(static_cast<double>(property(position.readback, "positionBeat")) - 2.0)
                               < 0.01
                        && undoDepthOf(session) == undoBefore;

        check("Cmd_RuntimeTransportHasNoUndo", ok);
    }

    // 11. One render at a time; the job reports progress and the final path.
    // Use a fresh session: the render does not depend on the accumulated suite
    // edit, and a clean graph keeps this check off the main session's timeline.
    {
        AudioSession renderSession(false);
        auto& renderController = renderSession.getProjectController();
        CommandService renderService(renderSession);

        const auto renderFolder = tempDir.getChildFile("Render");
        const auto firstPath = renderFolder.getChildFile("tiny-1.wav");
        const auto secondPath = renderFolder.getChildFile("tiny-2.wav");

        // Do not race a bounce left over from an earlier suite. Pump the message
        // loop while waiting: an async export clears its flag in a callAsync.
        const double waitDeadline = juce::Time::getMillisecondCounterHiRes() + 60000.0;
        auto* mm = juce::MessageManager::getInstance();

        while (renderController.isExportRunning()
               && juce::Time::getMillisecondCounterHiRes() < waitDeadline)
            mm->runDispatchLoopUntil(20);

        auto makeRenderArgs = [](const juce::File& destination) {
            auto args = makeObject();
            setProp(args, "range", "selection");
            setProp(args, "format", "wav");
            setProp(args, "bitDepth", 16);
            setProp(args, "path", destination.getFullPathName());
            setProp(args, "startSeconds", 0.0);
            setProp(args, "endSeconds", 0.2);
            return args;
        };

        const auto first = renderService.execute("render.export", makeRenderArgs(firstPath), "self-render-1");
        const auto second = renderService.execute("render.export", makeRenderArgs(secondPath), "self-render-2");

        const bool busyRejected = first.status == "applied"
                                  && second.status == "rejected"
                                  && second.errorCode == "rejected.busy";

        const auto jobId = property(first.readback, "jobId").toString();

        bool finished = false;
        juce::String finalState;
        juce::String finalError;
        const double deadline = juce::Time::getMillisecondCounterHiRes() + 60000.0;

        while (jobId.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() < deadline)
        {
            auto statusArgs = makeObject();
            setProp(statusArgs, "jobId", jobId);

            const auto status = renderService.execute("render.status", statusArgs);
            finalState = property(status.readback, "state").toString();
            finalError = property(status.readback, "error").toString();

            if (finalState != "running")
            {
                finished = true;
                break;
            }

            mm->runDispatchLoopUntil(20);
        }

        const bool fileWritten = firstPath.existsAsFile() && firstPath.getSize() > 44;

        const bool renderOk = busyRejected && finished && finalState == "succeeded"
                              && fileWritten;

        check("Cmd_RenderBusyRejectsSecond"
                  + (renderOk ? juce::String()
                              : juce::String(" first=") + first.status
                                    + " firstError=" + first.errorCode
                                    + " second=" + second.status
                                    + " secondError=" + second.errorCode
                                    + " job=" + jobId
                                    + " final=" + finalState
                                    + " renderError=" + finalError
                                    + " bytes="
                                    + juce::String(firstPath.existsAsFile()
                                                       ? firstPath.getSize()
                                                       : -1)
                                    + " exportRunning="
                                    + juce::String(static_cast<int>(
                                          renderController.isExportRunning()))),
              renderOk);
    }

    // 12. The published schema lists every registered command with its classes.
    {
        const auto schema = service.getSchema();
        auto* root = schema.getDynamicObject();
        auto* commands = root != nullptr ? root->getProperty("commands").getArray() : nullptr;

        bool everySpecPresent = commands != nullptr
                                && commands->size() == static_cast<int>(CommandService::specs().size());

        if (everySpecPresent)
        {
            for (const auto& spec : CommandService::specs())
            {
                const auto entry = findCommandEntry(schema, spec.id);

                if (entry.isVoid()
                    || property(entry, "safetyClass").toString() != spec.safetyClass
                    || property(entry, "stateClass").toString() != spec.stateClass
                    || ! property(entry, "argumentSchema").isObject())
                {
                    everySpecPresent = false;
                    break;
                }
            }
        }

        const auto listed = service.execute("command.list", juce::var(), "self-schema-list");
        auto* listReadback = listed.readback.getDynamicObject();
        auto* listedCommands = listReadback != nullptr
                                   ? listReadback->getProperty("commands").getArray()
                                   : nullptr;

        const bool ok = everySpecPresent
                        && listed.status == "applied"
                        && listedCommands != nullptr
                        && listedCommands->size() == static_cast<int>(CommandService::specs().size());

        check("Cmd_SchemaListsEveryCommand", ok);
    }

    // Audit32 1.2: render.export refuses a destination outside the agent output roots.
    {
        const auto outside = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                                 .getChildFile("KantusAudit32Escape.wav");
        auto args = makeObject();
        setProp(args, "range", "selection");
        setProp(args, "format", "wav");
        setProp(args, "bitDepth", 16);
        setProp(args, "path", outside.getFullPathName());
        setProp(args, "startSeconds", 0.0);
        setProp(args, "endSeconds", 0.2);

        const auto escaped = service.execute("render.export", args, "audit32-1-2");
        check("Audit32 1.2 render.export refuses paths outside the agent roots",
              escaped.status == "rejected" && ! outside.existsAsFile());
    }

    // Audit32 2.6: replacing the Edit clears the idempotency and agent-step caches.
    {
        AudioSession cacheSession(false);
        CommandService cacheService(cacheSession);

        auto firstArgs = makeObject();
        setProp(firstArgs, "name", "Audit32 cache one");
        setProp(firstArgs, "kind", "midi");
        const auto first = cacheService.execute("track.create", firstArgs, "audit32-cache");
        const bool recorded = cacheService.isNewestUndoStepAgents();

        auto replacement = te::Edit::createSingleTrackEdit(cacheSession.getEngine());
        replacement->getUndoManager().clearUndoHistory();
        cacheSession.replaceEdit(std::move(replacement));

        // The replacement Edit must not inherit the old Edit's agent-step ledger.
        const bool clearedOnSwap = ! cacheService.isNewestUndoStepAgents();

        auto secondArgs = makeObject();
        setProp(secondArgs, "name", "Audit32 cache two");
        setProp(secondArgs, "kind", "midi");
        const auto second = cacheService.execute("track.create", secondArgs, "audit32-cache");

        int made = 0;

        for (auto* track : te::getAudioTracks(cacheSession.getEdit()))
            if (track->getName() == "Audit32 cache two")
                ++made;

        check("Audit32 2.6 replaceEdit clears the idempotency and agent-step caches",
              first.status == "applied_verified" && recorded && clearedOnSwap
                  && second.status == "applied_verified" && made == 1);
    }

    // Audit32 4.4: one render claim is shared by both services and the analysis renders.
    {
        AudioSession claimSession(false);
        CommandService first(claimSession);
        CommandService second(claimSession);
        const auto claimFolder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                     .getChildFile("KantusAudit44_"
                                                   + juce::String(juce::Time::currentTimeMillis()));
        claimFolder.createDirectory();

        auto renderArgs = makeObject();
        setProp(renderArgs, "range", "selection");
        setProp(renderArgs, "format", "wav");
        setProp(renderArgs, "bitDepth", 16);
        setProp(renderArgs, "path", claimFolder.getChildFile("claim.wav").getFullPathName());
        setProp(renderArgs, "startSeconds", 0.0);
        setProp(renderArgs, "endSeconds", 0.2);

        auto evidenceArgs = makeObject();
        setProp(evidenceArgs, "startBeat", 0.0);
        setProp(evidenceArgs, "endBeat", 1.0);
        setProp(evidenceArgs, "outputFolder", claimFolder.getFullPathName());
        setProp(evidenceArgs, "prefix", "claim");

        auto measureArgs = makeObject();
        setProp(measureArgs, "startBeat", 0.0);
        setProp(measureArgs, "endBeat", 1.0);

        const bool claimed = claimSession.tryClaimRender();
        const auto firstRender = first.execute("render.export", renderArgs, "claim-first");
        const auto secondRender = second.execute("render.export", renderArgs, "claim-second");
        const auto evidence = first.execute("analysis.renderEvidence", evidenceArgs);
        const auto measure = first.execute("analysis.measureEdit", measureArgs);
        const bool busyEverywhere = firstRender.errorCode == "rejected.busy"
                                    && secondRender.errorCode == "rejected.busy"
                                    && evidence.errorCode == "rejected.busy"
                                    && measure.errorCode == "rejected.busy";

        claimSession.releaseRenderClaim();
        const auto measureAfter = first.execute("analysis.measureEdit", measureArgs);

        check("Audit32 4.4 one render claim blocks both services and analysis renders",
              claimed && busyEverywhere && measureAfter.status == "applied");

        claimFolder.deleteRecursively();
    }

    // Best-effort cleanup: leave the shared session as it was found.
    for (const auto& trackId : createdTrackIds)
    {
        if (findTrackById(edit, trackId) == nullptr)
            continue;

        auto args = makeObject();
        setProp(args, "trackId", trackId);
        service.execute("track.delete", args, {}, std::nullopt, false, true);
    }

    tempDir.deleteRecursively();
}

} // namespace kantus::tests
