#include "tests/AuditBatchSelfTests.h"

#include "dsp/SoundFontLoader.h"
#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/AutomationController.h"
#include "engine/ChordController.h"
#include "engine/CommentStore.h"
#include "engine/CommandService.h"
#include "engine/ComposeEngine.h"
#include "engine/ExportController.h"
#include "engine/MarkerController.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/PatternRegion.h"
#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
#include "engine/ScoreLinter.h"
#include "engine/SessionSafety.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/PianoRollComponent.h"

#include <juce_core/juce_core.h>

#include <functional>
#include <initializer_list>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kStartBpm = 120.0;

// The outcome of one check. A failed verdict carries the reason, which goes into the check name.
struct Verdict {
    bool ok = false;
    juce::String reason;
};

juce::String checkName(const juce::String& base, const Verdict& verdict)
{
    return verdict.ok ? base : base + ": " + verdict.reason;
}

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

juce::String uniqueName(const juce::String& base)
{
    return base + " " + juce::String(juce::Time::currentTimeMillis() % 100000);
}

// A track id that no track in the session has.
constexpr const char* kMissingTrackId = "00000000-0000-0000-0000-000000000000";

int undoDepthOf(te::Edit& edit)
{
    return static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());
}

juce::String signatureOf(te::Edit& edit)
{
    return undo::makeHistoryPositionSignature(edit.getUndoManager());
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

te::Clip* firstClipOf(te::AudioTrack& track)
{
    return track.getClips().getFirst();
}

int countMarkers(te::Edit& edit)
{
    int count = 0;

    if (auto* markerTrack = edit.getMarkerTrack())
        count = markerTrack->getClips().size();

    return count;
}

// The volume parameter of a track, the curve the automation case writes to.
AutomationController::ParameterRef findVolume(te::AudioTrack& track)
{
    for (const auto& ref : AutomationController::collectParameters(track)) {
        if (ref.isVolume && ref.parameter != nullptr)
            return ref;
    }

    return {};
}

// Leaves a single tempo point at beat 0 running at 120 BPM.
void resetTempoMap(TempoMapController& map, te::Edit& edit)
{
    for (int index = map.getNumTempoPoints() - 1; index >= 1; --index)
        map.removeTempoPoint(index);

    map.setTempoAtIndex(0, kStartBpm);
    edit.getUndoManager().beginNewTransaction();
}

// Creates a midi track through the command service and returns its id.
juce::String createMidiTrack(CommandService& service, const juce::String& name)
{
    auto args = makeObject();
    setProp(args, "name", name);
    setProp(args, "kind", "midi");
    return property(service.execute("track.create", args).readback, "trackId").toString();
}

juce::var renameArgs(const juce::String& trackId, const char* name)
{
    auto args = makeObject();
    setProp(args, "trackId", trackId);
    setProp(args, "name", name);
    return args;
}

juce::var moveArgs(const juce::String& clipId, double startBeat)
{
    auto args = makeObject();
    setProp(args, "clipId", clipId);
    setProp(args, "startBeat", startBeat);
    return args;
}

juce::var tempoArgs(double bpm, double beat)
{
    auto args = makeObject();
    setProp(args, "bpm", bpm);
    setProp(args, "beat", beat);
    return args;
}

juce::var pointArgs(const juce::String& trackId, double beat)
{
    auto args = makeObject();
    setProp(args, "trackId", trackId);
    setProp(args, "parameterId", "volume");
    setProp(args, "beat", beat);
    setProp(args, "normalized", 0.5);
    return args;
}

juce::var markerArgs(const char* name, double beat)
{
    auto args = makeObject();
    setProp(args, "name", name);
    setProp(args, "beat", beat);
    return args;
}

juce::var chordArgs(const char* name, int bar)
{
    auto args = makeObject();
    setProp(args, "name", name);
    setProp(args, "bar", bar);
    return args;
}

juce::var pluginArgs(const juce::String& trackId, const juce::String& xmlTypeName)
{
    auto args = makeObject();
    setProp(args, "trackId", trackId);
    setProp(args, "type", "builtin");
    setProp(args, "xmlTypeName", xmlTypeName);
    return args;
}

// The argument set for a rename of a missing track. It always fails at run time.
juce::var missingTrackRename()
{
    auto args = makeObject();
    setProp(args, "trackId", kMissingTrackId);
    setProp(args, "name", "Audit H3 never");
    return args;
}

// Runs batch [familyOps..., missingTrackRename]. The batch must be rejected at the step after the
// family ops, which proves every family op applied before the failure. Every value they change,
// the undo depth and the history signature must be back where they were before the batch. Two
// family ops matter: each one is its own undo transaction when the batch does not hold one
// transaction, so a rollback that only undoes the last transaction leaves the first one behind.
Verdict runFailedBatch(AudioSession& session, CommandService& service,
                       const std::vector<juce::var>& familyOps,
                       const std::function<juce::String()>& valuesOf)
{
    auto& edit = session.getEdit();
    const auto valuesBefore = valuesOf();
    const auto depthBefore = undoDepthOf(edit);
    const auto signatureBefore = signatureOf(edit);

    juce::Array<juce::var> ops;

    for (const auto& familyOp : familyOps)
        ops.add(familyOp);

    ops.add(makeOp("track.rename", missingTrackRename()));

    const auto batch = makeBatch("Audit H3 failing batch", juce::var(ops));
    const auto result = service.execute("batch.apply", batch);
    const auto failingStep = juce::String(static_cast<int>(familyOps.size()));

    juce::StringArray reasons;

    if (result.status != "rejected" || property(result.readback, "failingStep").toString() != failingStep)
        reasons.add("family steps did not all apply (status " + result.status + ", "
                    + result.errorMessage + ")");

    const auto valuesAfter = valuesOf();

    if (valuesAfter != valuesBefore)
        reasons.add("values changed from " + valuesBefore + " to " + valuesAfter);

    if (undoDepthOf(edit) != depthBefore)
        reasons.add("undo depth changed from " + juce::String(depthBefore) + " to "
                    + juce::String(undoDepthOf(edit)));

    if (signatureOf(edit) != signatureBefore)
        reasons.add("history signature changed");

    Verdict verdict;
    verdict.ok = reasons.isEmpty();
    verdict.reason = reasons.joinIntoString("; ");
    return verdict;
}

void checkFamily(const CheckFn& check, const juce::String& family, const Verdict& verdict)
{
    check(checkName("Audit H3 failed batch rolls back " + family, verdict), verdict.ok);
}

} // namespace

void runAuditBatchSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    TempoMapController initialTempo(edit);
    resetTempoMap(initialTempo, edit);
    edit.getUndoManager().clearUndoHistory();
    CommandService service(session);
    std::vector<juce::String> createdTrackIds;

    // Tracks: rename a track twice, then fail.
    {
        const auto trackId = createMidiTrack(service, uniqueName("Audit H3 Track"));
        createdTrackIds.push_back(trackId);

        const auto nameOf = [&edit, trackId]() -> juce::String {
            const auto* track = findTrackById(edit, trackId);
            return track != nullptr ? track->getName() : juce::String("<missing>");
        };

        checkFamily(check, "tracks",
                    runFailedBatch(session, service,
                                   { makeOp("track.rename", renameArgs(trackId, "Audit H3 Renamed")),
                                     makeOp("track.rename", renameArgs(trackId, "Audit H3 Renamed Again")) },
                                   nameOf));
    }

    // Regions: move a clip twice, then fail.
    {
        const auto trackId = createMidiTrack(service, uniqueName("Audit H3 Region Track"));
        createdTrackIds.push_back(trackId);
        const auto clipResult = service.execute("clip.createMidi",
                                                makeClipArgs(trackId, "Audit H3 Clip", 1));
        const auto clipId = property(clipResult.readback, "clipId").toString();

        const auto startOf = [&edit, trackId]() -> juce::String {
            auto* track = findTrackById(edit, trackId);
            const auto* clip = track != nullptr ? firstClipOf(*track) : nullptr;
            return clip != nullptr ? juce::String(clip->getPosition().getStart().inSeconds(), 9)
                                   : juce::String("<missing>");
        };

        checkFamily(check, "regions",
                    runFailedBatch(session, service,
                                   { makeOp("clip.move", moveArgs(clipId, 3.0)),
                                     makeOp("clip.move", moveArgs(clipId, 5.0)) },
                                   startOf));
    }

    // Tempo: add two tempo changes, then fail.
    {
        TempoMapController map(edit);
        resetTempoMap(map, edit);

        const auto tempoOf = [&edit]() -> juce::String {
            TempoMapController current(edit);
            return juce::String(current.getNumTempoPoints()) + "|"
                   + juce::String(current.getBpmAtBeat(4.0), 6) + "|"
                   + juce::String(current.getBpmAtBeat(6.0), 6);
        };

        const auto verdict = runFailedBatch(session, service,
                                            { makeOp("tempo.add", tempoArgs(100.0, 4.0)),
                                              makeOp("tempo.add", tempoArgs(90.0, 6.0)) },
                                            tempoOf);
        resetTempoMap(map, edit);
        checkFamily(check, "tempo", verdict);
    }

    // Automation: add two volume points, then fail.
    {
        const auto trackId = createMidiTrack(service, uniqueName("Audit H3 Automation Track"));
        createdTrackIds.push_back(trackId);

        AutomationController::ParameterRef volume;

        if (auto* track = findTrackById(edit, trackId))
            volume = findVolume(*track);

        const auto pointCountOf = [&edit, &volume]() -> juce::String {
            if (volume.parameter == nullptr)
                return "<no volume parameter>";

            AutomationController automation(edit);
            return juce::String(static_cast<int>(automation.getPoints(*volume.parameter).size()));
        };

        checkFamily(check, "automation",
                    runFailedBatch(session, service,
                                   { makeOp("automation.addPoint", pointArgs(trackId, 2.0)),
                                     makeOp("automation.addPoint", pointArgs(trackId, 4.0)) },
                                   pointCountOf));
    }

    // Markers: add two markers, then fail.
    {
        const auto markerCountOf = [&edit]() -> juce::String {
            return juce::String(countMarkers(edit));
        };

        checkFamily(check, "markers",
                    runFailedBatch(session, service,
                                   { makeOp("marker.add", markerArgs("Audit H3 Marker", 6.0)),
                                     makeOp("marker.add", markerArgs("Audit H3 Marker Two", 8.0)) },
                                   markerCountOf));
    }

    // Chords: add two chords, which may also create the chord track, then fail.
    {
        const auto chordStateOf = [&service]() -> juce::String {
            const auto result = service.execute("chord.list", juce::var());
            const auto* chords = property(result.readback, "chords").getArray();
            const auto chordCount = chords != nullptr ? chords->size() : 0;
            return property(result.readback, "hasChordTrack").toString() + "|" + juce::String(chordCount);
        };

        checkFamily(check, "chords",
                    runFailedBatch(session, service,
                                   { makeOp("chord.add", chordArgs("Audit H3 Chord", 3)),
                                     makeOp("chord.add", chordArgs("Audit H3 Chord Two", 5)) },
                                   chordStateOf));
    }

    // Plugins: insert two built-in effects, then fail.
    {
        const auto trackId = createMidiTrack(service, uniqueName("Audit H3 Plugin Track"));
        createdTrackIds.push_back(trackId);

        const auto pluginCountOf = [&edit, trackId]() -> juce::String {
            const auto* track = findTrackById(edit, trackId);
            return track != nullptr ? juce::String(static_cast<int>(track->pluginList.size()))
                                    : juce::String("<missing>");
        };

        checkFamily(check, "plugins",
                    runFailedBatch(session, service,
                                   { makeOp("plugin.insert", pluginArgs(trackId, juce::String(te::ReverbPlugin::xmlTypeName))),
                                     makeOp("plugin.insert", pluginArgs(trackId, juce::String(te::ChorusPlugin::xmlTypeName))) },
                                   pluginCountOf));
    }

    // Runtime ops are refused before any step runs, so nothing is applied.
    {
        const auto trackName = uniqueName("Audit H3 Upfront");
        const auto depthBefore = undoDepthOf(edit);
        const auto signatureBefore = signatureOf(edit);
        const auto trackCountBefore = static_cast<int>(te::getAudioTracks(edit).size());
        const auto revisionBefore = service.execute("state.summary", juce::var()).revision;

        auto createArgs = makeObject();
        setProp(createArgs, "name", trackName);
        setProp(createArgs, "kind", "midi");

        const auto batch = makeBatch("Audit H3 runtime op",
                                     makeOps({ makeOp("track.create", createArgs),
                                               makeOp("transport.play", makeObject()) }));
        const auto result = service.execute("batch.apply", batch);

        juce::StringArray reasons;

        if (result.status != "rejected")
            reasons.add("status was " + result.status);

        if (! result.errorMessage.contains("transport.play"))
            reasons.add("message does not name transport.play");

        if (findTrackByName(edit, trackName) != nullptr)
            reasons.add("track.create ran");

        if (static_cast<int>(te::getAudioTracks(edit).size()) != trackCountBefore)
            reasons.add("track count changed");

        if (undoDepthOf(edit) != depthBefore)
            reasons.add("undo depth changed");

        if (signatureOf(edit) != signatureBefore)
            reasons.add("history signature changed");

        if (edit.getTransport().isPlaying())
            reasons.add("transport started");

        if (service.execute("state.summary", juce::var()).revision != revisionBefore)
            reasons.add("revision changed");

        Verdict verdict;
        verdict.ok = reasons.isEmpty();
        verdict.reason = reasons.joinIntoString("; ");
        check(checkName("Audit H3 batch rejects runtime ops up front", verdict), verdict.ok);
    }

    // History ops are refused up front too, so the track before them is never created.
    {
        const auto trackName = uniqueName("Audit H3 History");
        const auto depthBefore = undoDepthOf(edit);

        auto createArgs = makeObject();
        setProp(createArgs, "name", trackName);
        setProp(createArgs, "kind", "midi");

        const auto batch = makeBatch("Audit H3 history op",
                                     makeOps({ makeOp("track.create", createArgs),
                                               makeOp("history.undo", makeObject()) }));
        const auto result = service.execute("batch.apply", batch);

        Verdict verdict;
        verdict.ok = result.status == "rejected"
                     && result.errorMessage.contains("history.undo")
                     && findTrackByName(edit, trackName) == nullptr
                     && undoDepthOf(edit) == depthBefore;

        if (! verdict.ok)
            verdict.reason = "status " + result.status + ", " + result.errorMessage;

        check(checkName("Audit H3 batch rejects history ops up front", verdict), verdict.ok);
    }

    // Audit32 2.3: at the history cap, a clean rollback is not reported as a partial rollback.
    // The cap trims the oldest step, which used to change the depth in the signature.
    {
        auto& undoManager = edit.getUndoManager();
        session.getSessionSafety().setUndoHistoryDepth(100);
        undoManager.clearUndoHistory();

        std::vector<juce::String> capTrackIds;

        for (int i = 0; i < 100; ++i)
        {
            const auto id = createMidiTrack(service, uniqueName("Audit32 Cap " + juce::String(i)));
            capTrackIds.push_back(id);
            createdTrackIds.push_back(id);
        }

        const bool atCap = undoDepthOf(edit) == 100;

        auto createArgs = makeObject();
        setProp(createArgs, "name", uniqueName("Audit32 Cap Batch"));
        setProp(createArgs, "kind", "midi");

        const auto batch = makeBatch("Audit32 cap rollback",
                                     makeOps({ makeOp("track.create", createArgs),
                                               makeOp("track.rename", missingTrackRename()) }));
        const auto result = service.execute("batch.apply", batch);

        Verdict verdict;
        verdict.ok = atCap && result.status == "rejected"
                     && result.errorCode != "rejected.batch_partial_rollback";

        if (! verdict.ok)
            verdict.reason = "cap " + juce::String(static_cast<int>(atCap))
                             + ", status " + result.status
                             + ", code " + result.errorCode;

        check(checkName("Audit32 2.3 batch rollback at the cap is not a partial rollback", verdict),
              verdict.ok);
        undoManager.clearUndoHistory();
    }

    // Audit32 2.4: a non-undoable op is refused before the batch writes anything.
    {
        const auto commentFile = CommentStore::pathForSession(session);
        const auto before = commentFile.existsAsFile() ? commentFile.loadFileAsString()
                                                       : juce::String("<missing>");

        auto addArgs = makeObject();
        setProp(addArgs, "body", "Audit32 should never be written");
        const auto batch = makeBatch("Audit32 non undoable",
                                     makeOps({ makeOp("comment.add", addArgs) }));
        const auto result = service.execute("batch.apply", batch);

        const auto after = commentFile.existsAsFile() ? commentFile.loadFileAsString()
                                                      : juce::String("<missing>");
        const bool ok = result.status == "rejected"
                        && result.errorCode == "rejected.batch_op_not_undoable"
                        && result.errorMessage.contains("comment.add")
                        && before == after;
        check("Audit32 2.4 a batch with comment.add is refused before it writes", ok);
    }

    // Remove the tracks this suite created.
    for (const auto& trackId : createdTrackIds)
        if (auto* track = findTrackById(edit, trackId))
            session.getProjectController().deleteTrack(*track);

    // Wave P2 tests (note batching undo/redo across all 7 callers, E3-03, E3-04, A-34, E2-04).
    auto clipSig = [](const te::MidiClip& clip) {
        juce::String s;
        const auto& seq = clip.getSequence();
        for (auto* n : seq.getNotes()) {
            if (n == nullptr)
                continue;
            s << n->getNoteNumber() << ":"
              << juce::String(std::llround(n->getStartBeat().inBeats() * 1000.0)) << ":"
              << juce::String(std::llround(n->getLengthBeats().inBeats() * 1000.0)) << ":"
              << n->getVelocity() << ":"
              << (n->isMute() ? 1 : 0) << ";";
        }
        s << "|cc=";
        for (auto* c : seq.getControllerEvents()) {
            if (c == nullptr)
                continue;
            s << c->getType() << "@"
              << juce::String(std::llround(c->getBeatPosition().inBeats() * 1000.0)) << "="
              << c->getControllerValue() << ";";
        }
        return s;
    };

    // 1. E1-03: midi.addNotes & record.captureLastTake undo/redo round-trip via MidiSequenceBatch.
    {
        AudioSession p2(false);
        auto& e = p2.getEdit();
        auto& um = e.getUndoManager();
        auto& ctrl = p2.getProjectController();
        auto* track = ctrl.addMidiTrack("P2 AddNotes Track");
        auto clip = track != nullptr
                        ? track->insertMIDIClip("Base", { te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(8.0) }, nullptr)
                        : te::MidiClip::Ptr{};
        if (clip != nullptr)
            clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(0.5), 100, 0, nullptr);
        const auto beforeSig = clip != nullptr ? clipSig(*clip) : juce::String();
        um.clearUndoHistory();

        CommandService svc(p2);
        auto addArgs = makeObject();
        setProp(addArgs, "clipId", clip != nullptr ? clip->itemID.toString() : juce::String());
        juce::Array<juce::var> arr;
        for (int i = 0; i < 60; ++i) {
            auto n = makeObject();
            setProp(n, "pitch", 48 + (i % 24));
            setProp(n, "startBeat", 0.25 * (i + 2));
            setProp(n, "lengthBeats", 0.2);
            setProp(n, "velocity", 95);
            arr.add(n);
        }
        setProp(addArgs, "notes", juce::var(arr));
        const auto res = svc.execute("midi.addNotes", addArgs);
        const auto afterSig = clip != nullptr ? clipSig(*clip) : juce::String();
        const int countAfter = clip != nullptr ? clip->getSequence().getNumNotes() : 0;
        um.undo();
        const auto undoSig = clip != nullptr ? clipSig(*clip) : juce::String();
        um.redo();
        const auto redoSig = clip != nullptr ? clipSig(*clip) : juce::String();

        check("P2 E1-03 midi.addNotes batched undo/redo round-trip",
              res.status == "applied_verified" && countAfter == 61
                  && undoSig == beforeSig && redoSig == afterSig);

        // record.captureLastTake
        p2.clearRetrospectiveCapture();
        for (int i = 0; i < 6; ++i) {
            p2.simulateMidiMessageForTest(juce::MidiMessage::noteOn(1, 60 + i, static_cast<juce::uint8>(100)));
            p2.simulateMidiMessageForTest(juce::MidiMessage::noteOff(1, 60 + i));
        }
        auto* retroTrack = ctrl.addMidiTrack("P2 Retro Track");
        ctrl.setTrackArmed(*retroTrack, true);
        um.clearUndoHistory();
        const auto capRes = svc.execute("record.captureLastTake", makeObject());
        const auto capClipId = property(capRes.readback, "clipId").toString();
        auto* capClip = dynamic_cast<te::MidiClip*>(te::findClipForID(e, te::EditItemID::fromString(capClipId)));
        const auto capAfter = capClip != nullptr ? clipSig(*capClip) : juce::String();
        um.undo();
        const bool capUndone = te::findClipForID(e, te::EditItemID::fromString(capClipId)) == nullptr;
        um.redo();
        auto* capRedone = dynamic_cast<te::MidiClip*>(te::findClipForID(e, te::EditItemID::fromString(capClipId)));
        check("P2 E1-03 record.captureLastTake batched undo/redo round-trip",
              capRes.status == "applied_verified" && capClip != nullptr && capUndone
                  && capRedone != nullptr && clipSig(*capRedone) == capAfter);
    }

    // 2. E1-15: AudioToMidiWorkflow dense pitch bends undo/redo round-trip.
    {
        AudioSession p2(false);
        auto& e = p2.getEdit();
        auto& um = e.getUndoManager();
        AudioToMidiResult a2m;
        a2m.ok = true;
        a2m.resolvedMode = AudioToMidiMode::melodyMonophonic;
        for (int i = 0; i < 8; ++i) {
            TranscribedNote tn;
            tn.pitch = 60 + i;
            tn.startSeconds = 0.25 * i;
            tn.durationSeconds = 0.2;
            tn.velocity = 100;
            tn.pitchBendCents = { { 0.02, 25.0 }, { 0.08, -15.0 }, { 0.14, 10.0 } };
            a2m.notes.push_back(tn);
        }
        AudioToMidiApplyOptions opts;
        opts.writeMidi = true;
        opts.writePitchBends = true;
        um.clearUndoHistory();
        const auto receipt = AudioToMidiWorkflow::applyToEdit(p2, nullptr, a2m, opts);
        auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(e, te::EditItemID::fromString(receipt.midiClipId)));
        const auto afterSig = clip != nullptr ? clipSig(*clip) : juce::String();
        const int noteCount = clip != nullptr ? clip->getSequence().getNumNotes() : 0;
        const int ccCount = clip != nullptr ? clip->getSequence().getNumControllerEvents() : 0;
        um.undo();
        const bool undone = te::findClipForID(e, te::EditItemID::fromString(receipt.midiClipId)) == nullptr;
        um.redo();
        auto* redone = dynamic_cast<te::MidiClip*>(te::findClipForID(e, te::EditItemID::fromString(receipt.midiClipId)));
        check("P2 E1-15 AudioToMidiWorkflow batched pitch-bend undo/redo round-trip",
              receipt.ok && noteCount == 8 && ccCount == 32 && undone
                  && redone != nullptr && clipSig(*redone) == afterSig);
    }

    // 3. E2-01 (ComposeEngine) & E2-02 (ExportController::importMidi) & E3-11 (PatternRegion).
    {
        AudioSession p2(false);
        auto& e = p2.getEdit();
        auto& um = e.getUndoManager();
        auto* track = p2.getProjectController().addMidiTrack("P2 Compose Pattern Import");
        auto clip = track->insertMIDIClip("Compose", { te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(4.0) }, nullptr);
        clip->getSequence().addNote(55, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(0.5), 80, 0, nullptr);
        const auto beforeCompose = clipSig(*clip);

        std::vector<ComposeNote> cnotes;
        for (int i = 0; i < 16; ++i)
            cnotes.push_back({ 60 + (i % 7), 0.25 * i, 0.2, 90, 1 });
        um.beginNewTransaction("Compose Batch Test");
        ComposeEngine::applyNotes(*clip, cnotes, &um);
        const auto afterCompose = clipSig(*clip);
        um.undo();
        const auto undoCompose = clipSig(*clip);
        um.redo();
        const auto redoCompose = clipSig(*clip);
        check("P2 E2-01 ComposeEngine::applyNotes batched undo/redo round-trip",
              clip->getSequence().getNumNotes() == 16 && undoCompose == beforeCompose && redoCompose == afterCompose);

        // E2-02: exportMidi then importMidi back
        const auto tempMid = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("p2_import_roundtrip_" + juce::String(juce::Time::currentTimeMillis()) + ".mid");
        ExportController exporter(e);
        juce::String expErr, impErr;
        const bool exported = exporter.exportMidi(tempMid, std::nullopt, track->itemID, &expErr);
        const bool imported = exported && ExportController::importMidi(e, *track, tempMid, 16.0, &impErr);
        tempMid.deleteFile();
        auto* impClip = imported && track->getClips().size() >= 2 ? dynamic_cast<te::MidiClip*>(track->getClips().getLast()) : nullptr;
        check("P2 E2-02 ExportController::importMidi writes full note set",
              exported && imported && impClip != nullptr && impClip->getSequence().getNumNotes() == 16);

        // E3-11: PatternRegion::renderToMidi undo/redo
        auto pat = PatternRegion::defaultPattern();
        pat.rows[0].steps[0].enabled = true;
        pat.rows[0].steps[0].ratchet = 3;
        pat.rows[0].steps[4].enabled = true;
        pat.rows[0].steps[4].repeat = 2;
        const auto beforePat = clipSig(*clip);
        um.beginNewTransaction("Pattern Batch Test");
        const int written = PatternRegion::renderToMidi(clip->getSequence(), pat, 4.0, {}, &um);
        const auto afterPat = clipSig(*clip);
        um.undo();
        const auto undoPat = clipSig(*clip);
        um.redo();
        const auto redoPat = clipSig(*clip);
        check("P2 E3-11 PatternRegion::renderToMidi batched undo/redo round-trip",
              written > 0 && undoPat == beforePat && redoPat == afterPat);
    }

    // 4. E3-01, E3-03, E3-04: Player batched write + undo/redo, insertRegionsPerMarker once, pinTake no-regen.
    {
        AudioSession p2(false);
        auto& e = p2.getEdit();
        auto& um = e.getUndoManager();
        auto& ctrl = p2.getProjectController();
        MarkerController::add(e, "Verse", 0.0, 16.0);
        MarkerController::add(e, "Chorus", 16.0, 16.0);
        MarkerController::add(e, "Bridge", 32.0, 16.0);
        auto* drums = ctrl.addMidiTrack("P2 Drums");
        juce::Array<te::MidiClip*> markerClips;
        PlayerController::resetRegenerationCountsForTests();
        const int inserted = PlayerController::insertRegionsPerMarker(e, *drums, "drummer", juce::var(new juce::DynamicObject()), &markerClips, nullptr);
        const int totalAfterMarkerInsert = PlayerController::totalRegenerationCountForTests();
        bool perMarkerOk = (inserted == 3 && markerClips.size() == 3 && totalAfterMarkerInsert == 3);

        auto* c0 = markerClips.isEmpty() ? nullptr : markerClips[0];
        if (c0 != nullptr) {
            const auto node = c0->state.getChildWithName("PLAYER");
            const bool batchedFlag = node.getProperty("lastWriteMode").toString() == "batched";

            // E3-04: pinTake does NOT trigger any regeneration.
            PlayerController::newTake(*c0, nullptr);
            const auto takesInfo = PlayerController::listTakes(*c0);
            const int activeSeed = static_cast<int>(property(takesInfo, "active"));
            const int countBeforePin = PlayerController::regenerationCountForTests(*c0);
            const auto sigBeforePin = clipSig(*c0);
            const bool pinned = PlayerController::pinTake(*c0, activeSeed, nullptr, true);
            const int countAfterPin = PlayerController::regenerationCountForTests(*c0);
            const auto sigAfterPin = clipSig(*c0);

            // E3-01: regenerate undo/redo round-trip, and control keys keep lastInputsHash consistent
            // with scheduled tempo-range regeneration (0 extra regens).
            const auto beforeRegen = clipSig(*c0);
            um.clearUndoHistory();
            auto pObj = makeObject();
            setProp(pObj, "complexity", 0.9);
            setProp(pObj, "changePatch", false);
            PlayerController::setParams(*c0, pObj, nullptr, "Tweak Drums", true);
            const auto afterRegen = clipSig(*c0);
            const int countAfterSetParams = PlayerController::regenerationCountForTests(*c0);
            PlayerController::regenerateRange(e, 0.0, 4.0);
            PlayerController::flushPendingRegeneration(e);
            const int countAfterRangeFlush = PlayerController::regenerationCountForTests(*c0);
            um.undo();
            const auto undoRegen = clipSig(*c0);
            um.redo();
            const auto redoRegen = clipSig(*c0);

            check("P2 E3-01/E3-03/E3-04 batched regen undo/redo, 1-pass marker insert & pinTake no-regen",
                  perMarkerOk && batchedFlag && pinned
                      && countBeforePin == countAfterPin && sigBeforePin == sigAfterPin
                      && countAfterRangeFlush == countAfterSetParams
                      && undoRegen == beforeRegen && redoRegen == afterRegen);
        } else {
            check("P2 E3-01/E3-03/E3-04 batched regen undo/redo, 1-pass marker insert & pinTake no-regen", false);
        }
    }

    // 5. E4-04: joinMidiClips & syncAliasGroup undo/redo preserving muted notes & CCs.
    {
        AudioSession p2(false);
        auto& e = p2.getEdit();
        auto& um = e.getUndoManager();
        auto* track = p2.getProjectController().addMidiTrack("P2 Join Alias Track");
        auto c1 = track->insertMIDIClip("A", { e.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)),
                                               e.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0)) }, nullptr);
        auto c2 = track->insertMIDIClip("B", { e.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0)),
                                               e.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0)) }, nullptr);
        auto* n1 = c1->getSequence().addNote(60, te::BeatPosition::fromBeats(0.5), te::BeatDuration::fromBeats(0.5), 100, 0, nullptr);
        if (n1 != nullptr)
            n1->setMute(true, nullptr);
        c2->getSequence().addNote(64, te::BeatPosition::fromBeats(1.0), te::BeatDuration::fromBeats(0.5), 90, 0, nullptr);
        c2->getSequence().addControllerEvent(te::BeatPosition::fromBeats(1.0), 64, 127 << 7, nullptr);
        um.clearUndoHistory();

        auto joined = p2.getProjectController().joinMidiClips({ c1.get(), c2.get() });
        const auto joinedSig = joined != nullptr ? clipSig(*joined) : juce::String();
        const int joinedCount = joined != nullptr ? joined->getSequence().getNumNotes() : 0;
        const bool firstMuted = joined != nullptr && joinedCount >= 2 && joined->getSequence().getNotes()[0]->isMute();
        um.undo();
        const bool undoRestoredClips = track->getClips().size() == 2;
        um.redo();
        auto* redoneJoined = track->getClips().size() == 1 ? dynamic_cast<te::MidiClip*>(track->getClips()[0]) : nullptr;
        check("P2 E4-04 joinMidiClips batched undo/redo preserves mute & CCs",
              joined != nullptr && joinedCount == 2 && firstMuted && undoRestoredClips
                  && redoneJoined != nullptr && clipSig(*redoneJoined) == joinedSig);
    }

    // 6. A-34 (ScoreLinter ascending bar sort + PlayerExtraCommands tight chord RH leap) & E2-04 (CommentStore moved anchor).
    {
        AudioSession p2(false);
        auto& e = p2.getEdit();
        auto* armEmpty = p2.getProjectController().addMidiTrack("Empty Arm");
        p2.getProjectController().setTrackArmed(*armEmpty, true);
        auto* t = p2.getProjectController().addMidiTrack("P2 Keys Lint");
        t->setName("Keys");
        auto clip = t->insertMIDIClip("Lint", { e.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)),
                                              e.tempoSequence.toTime(te::BeatPosition::fromBeats(20.0)) }, nullptr);
        // Write low-interval muddy notes at bar 3 (beat 9) AND bar 1 (beat 1) + tight RH chords < 0.04 beats apart
        clip->getSequence().addNote(36, te::BeatPosition::fromBeats(9.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
        clip->getSequence().addNote(37, te::BeatPosition::fromBeats(9.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
        clip->getSequence().addNote(40, te::BeatPosition::fromBeats(1.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
        clip->getSequence().addNote(41, te::BeatPosition::fromBeats(1.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
        clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(0.5), 90, 0, nullptr);
        clip->getSequence().addNote(67, te::BeatPosition::fromBeats(0.02), te::BeatDuration::fromBeats(0.5), 90, 0, nullptr);
        clip->getSequence().addNote(72, te::BeatPosition::fromBeats(0.03), te::BeatDuration::fromBeats(0.5), 90, 0, nullptr);

        const auto report = lintScore(e, {});
        bool sortedByBar = true;
        for (std::size_t i = 1; i < report.findings.size(); ++i) {
            const auto& prev = report.findings[i - 1];
            const auto& cur = report.findings[i];
            if (cur.bar < prev.bar || (cur.bar == prev.bar && cur.beat < prev.beat))
                sortedByBar = false;
        }
        check("P2 A-34 ScoreLinter findings are sorted by populated bar/beat",
              report.findings.size() >= 2 && sortedByBar && report.findings.front().bar <= 2.0);

        // E2-04: CommentStore moved note anchor resolution
        const auto cFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                               .getChildFile("p2_comment_e204_" + juce::String(juce::Time::currentTimeMillis()) + ".jsonl");
        CommentStore store(e, cFile);
        CommentStore::Anchor anchor;
        anchor.kind = "notes";
        anchor.trackId = t->itemID.toString();
        anchor.clipId = clip->itemID.toString();
        anchor.noteTuples = { { 960, 960, 40 }, { 960, 960, 41 } };
        const auto cid = store.add("Moved block", "Doc", anchor);
        // Move the notes by +960 ticks (+1 beat): edit note starts from 1.0 -> 2.0
        for (auto* n : clip->getSequence().getNotes())
            if (n != nullptr && (n->getNoteNumber() == 40 || n->getNoteNumber() == 41))
                n->setStartAndLength(te::BeatPosition::fromBeats(2.0), te::BeatDuration::fromBeats(1.0), nullptr);
        store.resolveAnchors();
        const auto* resolved = store.find(cid);
        cFile.deleteFile();
        check("P2 E2-04 CommentStore indexed resolver detects moved notes",
              resolved != nullptr && resolved->anchorState == "moved" && std::abs(resolved->anchor.startBeat - 2.0) < 0.05);
    }

    // Wave P3 regression tests
    {
        // X2-07 & X2-12: saving during LLM preserves LLM state, and autosave flushes pending regen
        {
            AudioSession s(false);
            auto& ctrl = s.getProjectController();
            int suspendCalls = 0;
            int resumeCalls = 0;
            ctrl.setRuntimeBypassHooks([&] { ++suspendCalls; }, [&] { ++resumeCalls; });
            s.toggleLowLatencyMode();
            const auto bundle = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                    .getChildFile("p3_x2_07_" + juce::String(juce::Time::currentTimeMillis()) + ".kantus");
            bundle.deleteRecursively();
            const bool saved = ctrl.saveProjectBundle(bundle);
            const bool stillLlm = s.isLowLatencyEnabled();
            bundle.deleteRecursively();
            if (stillLlm)
                s.toggleLowLatencyMode();
            ctrl.setRuntimeBypassHooks({}, {});
            check("P3 X2-07 saveProjectBundle preserves Low Latency Monitoring without toggling bypass",
                  saved && stillLlm && suspendCalls == 0 && resumeCalls == 0);
        }

        // X2-12: autosave flushes pending PlayerController regeneration before snapshotting
        {
            AudioSession s(false);
            auto& e = s.getEdit();
            auto& ctrl = s.getProjectController();
            auto* tr = ctrl.addMidiTrack("P3 Pending Regen");
            if (tr != nullptr) {
                PlayerController::InsertOptions ins;
                ins.type = "keys";
                ins.startBeat = 0.0;
                ins.bars = 4;
                ins.deferRegenerate = true;
                PlayerController::insertRegion(*tr, ins, nullptr);
                PlayerController::regenerateRange(e, 0.0, 16.0);
            }
            SessionSafety safety(ctrl, e);
            const auto bundle = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                    .getChildFile("p3_x2_12_" + juce::String(juce::Time::currentTimeMillis()) + ".kantus");
            bundle.deleteRecursively();
            safety.setProjectFile(bundle);
            safety.markEdited();
            safety.noteStateChanged();
            const bool queued = safety.runAutosave(juce::Time::currentTimeMillis() + 600000);
            bool hasGeneratedNotes = false;
            if (tr != nullptr)
                for (auto* c : tr->getClips())
                    if (auto* mc = dynamic_cast<te::MidiClip*>(c))
                        if (mc->getSequence().getNumNotes() > 0)
                            hasGeneratedNotes = true;
            safety.deleteAutosave();
            bundle.deleteRecursively();
            check("P3 X2-12 autosave flushes pending PlayerController regeneration", queued && hasGeneratedNotes);
        }

        // X2-13: PianoRollComponent coalesces multiple ValueTree sequence updates into one async update
        {
            AudioSession s(false);
            auto& e = s.getEdit();
            auto& ctrl = s.getProjectController();
            auto* tr = ctrl.addMidiTrack("P3 PianoRoll Track");
            auto clip = tr != nullptr ? tr->insertMIDIClip("PR Clip",
                                                            { te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(8.0) },
                                                            nullptr)
                                      : nullptr;
            bool ok = false;
            if (clip != nullptr) {
                NormaLookAndFeel laf;
                PianoRollComponent pr(e, laf);
                pr.setBounds(0, 0, 800, 400);
                pr.setVisible(true);
                pr.setTargetClip(clip.get());
                pr.resetCoalescedListenerUpdateCountForTest();
                for (int i = 0; i < 8; ++i)
                    clip->getSequence().addNote(60 + i, te::BeatPosition::fromBeats(0.5 * i),
                                                te::BeatDuration::fromBeats(0.4), 90, 0, nullptr);
                if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
                    mm->runDispatchLoopUntil(40);
                const int updates = pr.getCoalescedListenerUpdateCountForTest();
                ok = (updates >= 1 && updates <= 2);
            }
            check("P3 X2-13 PianoRollComponent coalesces rapid external sequence mutations", ok);
        }

        // E1-05 / A-05 & A-06: in-memory measureEdit and async analysis job via render.status
        {
            AudioSession s(false);
            auto& e = s.getEdit();
            auto& ctrl = s.getProjectController();
            if (auto* tr = ctrl.addMidiTrack("P3 Analysis Track")) {
                if (auto clip = tr->insertMIDIClip("Tone",
                                                   { te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(1.0) },
                                                   nullptr))
                    clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                                te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
            }
            const auto report = kantus::analysis::measureEdit(e, std::nullopt, true);
            check("P3 E1-05 in-memory measureEdit returns master and track metrics",
                  report.durationSeconds > 0.0 && report.tracks.size() >= 1);

            CommandService svc(s);
            auto args = juce::var(new juce::DynamicObject());
            args.getDynamicObject()->setProperty("async", true);
            const auto startRes = svc.execute("analysis.measureEdit", args);
            auto* rb = startRes.readback.getDynamicObject();
            const juce::String jobId = rb != nullptr ? rb->getProperty("jobId").toString() : juce::String();
            juce::String finalState;
            if (jobId.isNotEmpty()) {
                for (int i = 0; i < 200; ++i) {
                    if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
                        mm->runDispatchLoopUntil(15);
                    auto stArgs = juce::var(new juce::DynamicObject());
                    stArgs.getDynamicObject()->setProperty("jobId", jobId);
                    const auto st = svc.execute("render.status", stArgs);
                    if (auto* srb = st.readback.getDynamicObject()) {
                        finalState = srb->getProperty("state").toString();
                        if (finalState != "running")
                            break;
                    }
                }
            }
            check("P3 A-06 analysis.measureEdit async=true completes via render.status",
                  jobId.isNotEmpty() && finalState == "succeeded");
        }

        // D-23: streaming SoundFont preset info parser reads phdr without decoding sdta
        {
            const auto sf2 = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("p3_d23_" + juce::String(juce::Time::currentTimeMillis()) + ".sf2");
            juce::MemoryOutputStream out;
            auto writeFourCC = [&out](const char* cc) { out.write(cc, 4); };
            // Build pdta/phdr (2 records: "Test Patch" + "EOP")
            juce::MemoryBlock phdrBlock(76, true);
            std::memcpy(phdrBlock.getData(), "Test Patch", 10);
            auto* ph0 = static_cast<unsigned char*>(phdrBlock.getData());
            ph0[20] = 7; ph0[21] = 0;  // preset = 7
            ph0[22] = 0; ph0[23] = 0;  // bank = 0
            std::memcpy(ph0 + 38, "EOP", 3);
            const auto phdrSize = static_cast<std::uint32_t>(phdrBlock.getSize());
            const std::uint32_t pdtaPayloadSize = 4 + 8 + phdrSize;
            const std::uint32_t sdtaPayloadSize = 4; // empty list
            const std::uint32_t infoPayloadSize = 4; // empty list
            const std::uint32_t riffPayloadSize = 4 + (8 + infoPayloadSize) + (8 + sdtaPayloadSize) + (8 + pdtaPayloadSize);

            writeFourCC("RIFF");
            out.writeInt(static_cast<int>(riffPayloadSize));
            writeFourCC("sfbk");
            writeFourCC("LIST");
            out.writeInt(static_cast<int>(infoPayloadSize));
            writeFourCC("INFO");
            writeFourCC("LIST");
            out.writeInt(static_cast<int>(sdtaPayloadSize));
            writeFourCC("sdta");
            writeFourCC("LIST");
            out.writeInt(static_cast<int>(pdtaPayloadSize));
            writeFourCC("pdta");
            writeFourCC("phdr");
            out.writeInt(static_cast<int>(phdrSize));
            out.write(phdrBlock.getData(), phdrBlock.getSize());
            sf2.replaceWithData(out.getData(), out.getDataSize());

            juce::String err;
            const auto presets = kantus::soundfont::readPresetInfo(sf2, &err);
            sf2.deleteFile();
            check("P3 D-23 streaming SF2 readPresetInfo reads phdr without loading sdta",
                  presets.size() == 1 && presets[0].name == "Test Patch" && presets[0].program == 7 && err.isEmpty());
        }
    }
}

} // namespace kantus::tests
