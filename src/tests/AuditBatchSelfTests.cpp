#include "tests/AuditBatchSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/CommentStore.h"
#include "engine/CommandService.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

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
void resetTempoMap(TempoMapController& map)
{
    for (int index = map.getNumTempoPoints() - 1; index >= 1; --index)
        map.removeTempoPoint(index);

    map.setTempoAtIndex(0, kStartBpm);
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
        resetTempoMap(map);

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
        resetTempoMap(map);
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
}

} // namespace kantus::tests
