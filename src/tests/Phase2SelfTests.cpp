#include "tests/Phase2SelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/ProjectController.h"

#include <juce_core/juce_core.h>

#include <cmath>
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
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var property(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

bool hasProperty(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->hasProperty(name);

    return false;
}

int undoDepthOf(AudioSession& session)
{
    return session.getEdit().getUndoManager().getUndoDescriptions().size();
}

int redoDepthOf(AudioSession& session)
{
    return session.getEdit().getUndoManager().getRedoDescriptions().size();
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

te::AudioTrack* findTrackByName(te::Edit& edit, const juce::String& name)
{
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->getName() == name)
            return track;

    return nullptr;
}

int countMarkers(te::Edit& edit)
{
    int count = 0;

    if (auto* markerTrack = edit.getMarkerTrack())
        count = markerTrack->getClips().size();

    return count;
}

juce::var makeOp(const char* op, const juce::var& args)
{
    auto entry = makeObject();
    setProp(entry, "op", op);
    setProp(entry, "args", args);
    return entry;
}

juce::var makeOps(std::initializer_list<juce::var> ops)
{
    juce::Array<juce::var> array;

    for (const auto& op : ops)
        array.add(op);

    return juce::var(array);
}

juce::var makeBatch(const char* label, const juce::var& ops)
{
    auto args = makeObject();
    setProp(args, "label", label);
    setProp(args, "ops", ops);
    return args;
}

juce::var makeClipArgs(const juce::String& trackId, const char* name, int lengthBars)
{
    auto args = makeObject();
    setProp(args, "trackId", trackId);
    setProp(args, "name", name);

    auto start = makeObject();
    setProp(start, "bar", 1);
    setProp(args, "start", start);
    setProp(args, "lengthBars", lengthBars);
    return args;
}

juce::var makeNoteArgs(const juce::String& clipId, int pitch, double startBeat)
{
    auto note = makeObject();
    setProp(note, "pitch", pitch);
    setProp(note, "startBeat", startBeat);
    setProp(note, "lengthBeats", 1.0);
    setProp(note, "velocity", 100);

    juce::Array<juce::var> notes;
    notes.add(note);

    auto args = makeObject();
    setProp(args, "clipId", clipId);
    setProp(args, "notes", juce::var(notes));
    return args;
}

juce::String uniqueName(const juce::String& base)
{
    return base + " " + juce::String(juce::Time::currentTimeMillis() % 100000);
}

} // namespace

void runPhase2SelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    CommandService service(session);

    // 2A. A batch of independent mutations is exactly one undo step, and a
    // failing step rolls the already applied steps back with no stray entries.
    {
        const auto trackName = uniqueName("Batch Track");
        auto createArgs = makeObject();
        setProp(createArgs, "name", trackName);
        setProp(createArgs, "kind", "midi");
        const auto createResult = service.execute("track.create", createArgs);
        const auto trackId = property(createResult.readback, "trackId").toString();

        const auto clipArgs = makeClipArgs(trackId, "Batch Clip", 1);
        const auto clipResult = service.execute("clip.createMidi", clipArgs);
        const auto clipId = property(clipResult.readback, "clipId").toString();

        const int undoBefore = undoDepthOf(session);
        const int markersBefore = countMarkers(edit);

        auto markerArgs = makeObject();
        setProp(markerArgs, "name", "Batch Marker");
        setProp(markerArgs, "beat", 2.0);

        const auto batch = makeBatch("Batch Two Steps",
                                     makeOps({ makeOp("midi.addNotes", makeNoteArgs(clipId, 60, 0.0)),
                                               makeOp("marker.add", markerArgs) }));
        const auto batchResult = service.execute("batch.apply", batch);

        const bool oneUndo = batchResult.status == "applied_verified"
                             && undoDepthOf(session) == undoBefore + 1
                             && countMarkers(edit) == markersBefore + 1;

        const auto undoResult = service.execute("history.undo", juce::var());
        const bool reverted = undoResult.status == "applied"
                              && undoDepthOf(session) == undoBefore
                              && countMarkers(edit) == markersBefore;

        check("Phase2_2A_BatchApplyAtomicOneUndo_OneStep", oneUndo && reverted);

        int noteCount = -1;

        if (auto* track = findTrackById(edit, trackId))
            if (auto* clip = dynamic_cast<te::MidiClip*>(track->getClips().getFirst()))
                noteCount = clip->getSequence().getNumNotes();

        check("Phase2_2A_BatchApplyAtomicOneUndo_NotesReverted", noteCount == 0);

        // A runtime failure after the first step must roll the first step back.
        const auto renameTo = uniqueName("Batch Renamed");
        auto renameArgs = makeObject();
        setProp(renameArgs, "trackId", trackId);
        setProp(renameArgs, "name", renameTo);

        const int undoBeforeFailure = undoDepthOf(session);
        const auto revisionBeforeFailure = service.execute("state.summary", juce::var()).revision;

        const auto failingBatch = makeBatch(
            "Batch Fails",
            makeOps({ makeOp("track.rename", renameArgs),
                      makeOp("midi.addNotes", makeNoteArgs("00000000-0000-0000-0000-000000000000", 62, 0.0)) }));
        const auto failingResult = service.execute("batch.apply", failingBatch);

        auto* trackAfterFailure = findTrackById(edit, trackId);
        const bool rolledBack = failingResult.status == "rejected"
                                && trackAfterFailure != nullptr
                                && trackAfterFailure->getName() == trackName
                                && undoDepthOf(session) == undoBeforeFailure
                                && service.execute("state.summary", juce::var()).revision == revisionBeforeFailure;

        check("Phase2_2A_BatchApplyAtomicOneUndo_Rollback", rolledBack);
    }

    // 2A. Dry run previews and the destructive confirmation gate.
    {
        const int tracksBefore = te::getAudioTracks(edit).size();
        const int undoBefore = undoDepthOf(session);
        const auto revisionBefore = service.execute("state.summary", juce::var()).revision;

        auto createArgs = makeObject();
        setProp(createArgs, "name", uniqueName("Dry Run Track"));
        setProp(createArgs, "kind", "audio");

        const auto dryBatch = makeBatch("Dry Run", makeOps({ makeOp("track.create", createArgs) }));
        const auto dryResult = service.execute("batch.apply", dryBatch, {}, std::nullopt, true, false);

        const bool dryOk = dryResult.status == "applied"
                           && dryResult.applied.size() == 1
                           && te::getAudioTracks(edit).size() == tracksBefore
                           && undoDepthOf(session) == undoBefore
                           && service.execute("state.summary", juce::var()).revision == revisionBefore;

        check("Phase2_2A_BatchDryRunAndConfirmGate_DryRun", dryOk);

        auto trackArgs = makeObject();
        setProp(trackArgs, "name", uniqueName("Delete Me"));
        setProp(trackArgs, "kind", "audio");
        const auto createResult = service.execute("track.create", trackArgs);
        const auto trackId = property(createResult.readback, "trackId").toString();

        auto deleteArgs = makeObject();
        setProp(deleteArgs, "trackId", trackId);
        const auto deleteBatch = makeBatch("Delete Track", makeOps({ makeOp("track.delete", deleteArgs) }));

        const auto gated = service.execute("batch.apply", deleteBatch, {}, std::nullopt, false, false);
        const bool gatedOk = gated.status == "needs_confirmation"
                             && findTrackById(edit, trackId) != nullptr;

        const auto confirmed = service.execute("batch.apply", deleteBatch, {}, std::nullopt, false, true);
        const bool confirmedOk = confirmed.status == "applied_verified"
                                 && findTrackById(edit, trackId) == nullptr;

        check("Phase2_2A_BatchDryRunAndConfirmGate_Confirm", gatedOk && confirmedOk);
    }

    // 2A. history.undo and history.redo take a step count and move the revision.
    {
        auto createTrack = [&](const juce::String& name) {
            auto args = makeObject();
            setProp(args, "name", name);
            setProp(args, "kind", "audio");
            return property(service.execute("track.create", args).readback, "trackId").toString();
        };

        const auto first = createTrack(uniqueName("History A"));
        const auto second = createTrack(uniqueName("History B"));

        const int undoBefore = undoDepthOf(session);
        const auto revisionBefore = service.execute("state.summary", juce::var()).revision;

        auto undoArgs = makeObject();
        setProp(undoArgs, "steps", 2);
        const auto undoResult = service.execute("history.undo", undoArgs);
        const bool undoOk = undoResult.status == "applied"
                            && findTrackById(edit, first) == nullptr
                            && findTrackById(edit, second) == nullptr
                            && undoDepthOf(session) == undoBefore - 2
                            && redoDepthOf(session) >= 2
                            && undoResult.revision > revisionBefore;

        auto redoArgs = makeObject();
        setProp(redoArgs, "steps", 2);
        const auto redoResult = service.execute("history.redo", redoArgs);
        const bool redoOk = redoResult.status == "applied"
                            && findTrackById(edit, first) != nullptr
                            && findTrackById(edit, second) != nullptr
                            && undoDepthOf(session) == undoBefore;

        check("Phase2_2A_HistoryUndoRedo", undoOk && redoOk);
    }

    // 2A. state.summary is concise and still identifies tracks, clips and markers.
    {
        const auto fullState = service.execute("state.get", juce::var());
        const auto summaryState = service.execute("state.summary", juce::var());

        const auto fullText = juce::JSON::toString(fullState.readback, false);
        const auto summaryText = juce::JSON::toString(summaryState.readback, false);

        auto* summary = summaryState.readback.getDynamicObject();
        auto* tracks = summary != nullptr ? summary->getProperty("tracks").getArray() : nullptr;
        auto* markers = summary != nullptr ? summary->getProperty("markers").getArray() : nullptr;

        const bool ok = summaryState.status == "applied"
                        && summary != nullptr
                        && hasProperty(summaryState.readback, "revision")
                        && hasProperty(summaryState.readback, "undoDepth")
                        && hasProperty(summaryState.readback, "redoDepth")
                        && hasProperty(summaryState.readback, "tempo")
                        && hasProperty(summaryState.readback, "cycle")
                        && tracks != nullptr
                        && markers != nullptr
                        && tracks->size() == te::getAudioTracks(edit).size()
                        && summaryText.length() * 2 < fullText.length();

        check("Phase2_2A_StateSummaryCompact", ok);
    }

    // 2A. Every timed op accepts bar.beat.tick, beat and seconds through one resolver.
    {
        session.setBpm(120.0);

        auto barArgs = makeObject();
        setProp(barArgs, "bar", 2);
        setProp(barArgs, "beat", 1);
        setProp(barArgs, "tick", 0);
        const auto barResult = service.execute("transport.setPosition", barArgs);

        auto beatArgs = makeObject();
        setProp(beatArgs, "beat", 4.0);
        const auto beatResult = service.execute("transport.setPosition", beatArgs);

        auto secondsArgs = makeObject();
        setProp(secondsArgs, "seconds", 2.0);
        const auto secondsResult = service.execute("transport.setPosition", secondsArgs);

        auto badArgs = makeObject();
        setProp(badArgs, "bar", 0);
        const auto badResult = service.execute("transport.setPosition", badArgs);

        const auto positionBeat = [&](const CommandResult& result) {
            return static_cast<double>(property(result.readback, "positionBeat"));
        };

        const bool ok = barResult.status == "runtime"
                        && beatResult.status == "runtime"
                        && secondsResult.status == "runtime"
                        && std::abs(positionBeat(barResult) - 4.0) < 0.001
                        && std::abs(positionBeat(beatResult) - 4.0) < 0.001
                        && std::abs(positionBeat(secondsResult) - 4.0) < 0.001
                        && badResult.status == "rejected";

        check("Phase2_2A_PositionUnionParsing", ok);
    }

    // 2A. session.checkout returns editable XML and session.commit applies it
    // as one undoable step while malformed XML is rejected.
    {
        const auto checkout = service.execute("session.checkout", juce::var());
        const auto xml = property(checkout.readback, "xml").toString();

        juce::XmlDocument document(xml);
        std::unique_ptr<juce::XmlElement> parsed(document.getDocumentElement());

        auto* trackToRename = te::getAudioTracks(edit).getLast();
        const auto originalName = trackToRename != nullptr ? trackToRename->getName() : juce::String();
        const auto newName = uniqueName("Checkout Renamed");

        juce::String modifiedXml = xml;

        if (originalName.isNotEmpty() && newName.isNotEmpty())
            modifiedXml = xml.replaceFirstOccurrenceOf(originalName, newName);

        auto commitArgs = makeObject();
        setProp(commitArgs, "xml", modifiedXml);
        const auto commit = service.execute("session.commit", commitArgs);

        auto* renamed = findTrackById(edit, trackToRename != nullptr ? trackToRename->itemID.toString() : juce::String());
        const bool commitOk = checkout.status == "applied"
                              && parsed != nullptr
                              && parsed->hasTagName("EDIT")
                              && commit.status == "applied_verified"
                              && renamed != nullptr
                              && renamed->getName() == newName;

        const auto undoResult = service.execute("history.undo", juce::var());
        auto* restored = findTrackById(edit, trackToRename != nullptr ? trackToRename->itemID.toString() : juce::String());
        const bool undoOk = undoResult.status == "applied"
                            && restored != nullptr
                            && restored->getName() == originalName;

        const int undoBeforeBad = undoDepthOf(session);
        auto badCommitArgs = makeObject();
        setProp(badCommitArgs, "xml", "<EDIT><BROKEN>");
        const auto badCommit = service.execute("session.commit", badCommitArgs);
        const bool badOk = badCommit.status == "rejected"
                           && undoDepthOf(session) == undoBeforeBad;

        check("Phase2_2A_SessionCheckoutAndCommit", commitOk && undoOk && badOk);
    }

    // 2A. Coerced values surface structured warnings instead of silently clamping.
    {
        auto trackArgs = makeObject();
        setProp(trackArgs, "name", uniqueName("Warning Track"));
        setProp(trackArgs, "kind", "audio");
        const auto createResult = service.execute("track.create", trackArgs);
        const auto trackId = property(createResult.readback, "trackId").toString();

        auto mixerArgs = makeObject();
        setProp(mixerArgs, "trackId", trackId);
        setProp(mixerArgs, "volumeDb", -80.0);
        setProp(mixerArgs, "pan", 3.0);
        const auto mixerResult = service.execute("mixer.set", mixerArgs);

        bool warningShapeOk = ! mixerResult.warnings.isEmpty();

        for (const auto& warning : mixerResult.warnings)
        {
            warningShapeOk = warningShapeOk
                             && hasProperty(warning, "code")
                             && hasProperty(warning, "message")
                             && hasProperty(warning, "path")
                             && hasProperty(warning, "severity");
        }

        const bool valuesClamped = static_cast<double>(property(mixerResult.readback, "volumeDb")) >= -60.1
                                   && std::abs(static_cast<double>(property(mixerResult.readback, "pan"))) <= 1.001;

        check("Phase2_2A_WarningsChannelPopulated", mixerResult.status == "applied_verified"
                                                       && warningShapeOk
                                                       && valuesClamped);
    }
}

} // namespace kantus::tests
