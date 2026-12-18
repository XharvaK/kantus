#include "tests/AurisSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/McpToolCatalog.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ChannelStripComponent.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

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

bool nearly(double a, double b, double tolerance = 1e-4)
{
    return std::abs(a - b) <= tolerance;
}

juce::String createTrack(CommandService& service, const char* kind, const char* name)
{
    auto args = makeObject();
    setProp(args, "name", name);
    setProp(args, "kind", kind);
    const auto result = service.execute("track.create", args);
    return property(result.readback, "trackId").toString();
}

juce::String createMidiClip(CommandService& service,
                            const juce::String& trackId,
                            const char* name)
{
    auto args = makeObject();
    setProp(args, "trackId", trackId);
    setProp(args, "name", name);
    auto start = makeObject();
    setProp(start, "bar", 1);
    setProp(args, "start", start);
    setProp(args, "lengthBars", 1);
    const auto result = service.execute("clip.createMidi", args);
    return property(result.readback, "clipId").toString();
}

te::AudioTrack* findAudioTrackById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID == wanted)
            return track;

    return nullptr;
}

te::MidiClip* findMidiClipById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr)
            for (auto* clip : track->getClips())
                if (clip != nullptr && clip->itemID == wanted)
                    return dynamic_cast<te::MidiClip*>(clip);

    return nullptr;
}

void setTempo(te::Edit& edit, double bpm)
{
    if (auto* tempo = edit.tempoSequence.getTempo(0))
        tempo->setBpm(bpm);
}

void addNote(te::MidiClip& clip, int pitch, double startBeat, double lengthBeats, int velocity)
{
    clip.getSequence().addNote(pitch,
                               te::BeatPosition::fromBeats(startBeat),
                               te::BeatDuration::fromBeats(lengthBeats),
                               velocity,
                               0,
                               nullptr);
}

struct NoteInfo {
    int pitch = 0;
    double start = 0.0;
    double length = 0.0;
    int velocity = 0;
};

std::vector<NoteInfo> readNotes(te::MidiClip& clip)
{
    std::vector<NoteInfo> notes;

    for (auto* note : clip.getSequence().getNotes()) {
        if (note == nullptr)
            continue;

        notes.push_back({ note->getNoteNumber(),
                          note->getStartBeat().inBeats(),
                          note->getLengthBeats().inBeats(),
                          note->getVelocity() });
    }

    std::sort(notes.begin(), notes.end(), [](const NoteInfo& a, const NoteInfo& b) {
        if (a.pitch != b.pitch)
            return a.pitch < b.pitch;
        if (std::abs(a.start - b.start) > 1e-6)
            return a.start < b.start;
        return a.velocity < b.velocity;
    });

    return notes;
}

juce::var findJobInList(const juce::var& listReadback, const juce::String& jobId)
{
    auto* jobs = property(listReadback, "jobs").getArray();

    if (jobs == nullptr)
        return {};

    for (const auto& entry : *jobs)
        if (property(entry, "jobId").toString() == jobId)
            return entry;

    return {};
}

juce::var findTrackInSummary(const CommandResult& summaryResult, const juce::String& trackId)
{
    auto* tracks = property(summaryResult.readback, "tracks").getArray();

    if (tracks == nullptr)
        return {};

    for (const auto& entry : *tracks)
        if (property(entry, "id").toString() == trackId)
            return entry;

    return {};
}

bool opsEqual(const juce::StringArray& ops, std::initializer_list<const char*> expected)
{
    if (ops.size() != static_cast<int>(expected.size()))
        return false;

    for (const auto* op : expected)
        if (! ops.contains(op))
            return false;

    return true;
}

} // namespace

void runAurisSelfTests(AudioSession& session, const CheckFn& check)
{
    // B1-1
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto countBefore = service.backgroundJobCountForTest();

        bool listedRunning = false;
        bool sameStatus = false;
        bool cancelApplied = false;
        bool cancelledSeen = false;
        bool goneAfterRead = false;
        bool countRestored = false;

        const auto started = service.startBackgroundJob(
            "test.loop", "B1-1 loop", false,
            [](const BackgroundJobContext& context) -> CommandResult {
                while (! context.cancelled())
                    juce::Thread::sleep(5);

                return CommandResult{};
            });
        const auto jobId = property(started.readback, "jobId").toString();

        if (jobId.isNotEmpty()) {
            const auto listResult = service.execute("job.list", juce::var());
            const auto entry = findJobInList(listResult.readback, jobId);
            listedRunning = listResult.status == "runtime"
                            && property(entry, "op").toString() == "test.loop"
                            && property(entry, "state").toString() == "running";

            auto statusArgs = makeObject();
            setProp(statusArgs, "jobId", jobId);
            const auto jobStatus = service.execute("job.status", statusArgs);
            const auto renderStatus = service.execute("render.status", statusArgs);

            sameStatus = jobStatus.status == "runtime"
                         && renderStatus.status == "runtime"
                         && property(jobStatus.readback, "jobId").toString() == jobId
                         && property(jobStatus.readback, "jobId").toString()
                                == property(renderStatus.readback, "jobId").toString()
                         && property(jobStatus.readback, "op").toString() == "test.loop"
                         && property(jobStatus.readback, "op").toString()
                                == property(renderStatus.readback, "op").toString()
                         && property(jobStatus.readback, "state").toString()
                                == property(renderStatus.readback, "state").toString()
                         && property(jobStatus.readback, "path").toString()
                                == property(renderStatus.readback, "path").toString();

            auto cancelArgs = makeObject();
            setProp(cancelArgs, "jobId", jobId);
            const auto cancel = service.execute("job.cancel", cancelArgs);
            cancelApplied = cancel.status == "applied";

            const double deadline = juce::Time::getMillisecondCounterHiRes() + 10000.0;

            while (juce::Time::getMillisecondCounterHiRes() < deadline) {
                const auto status = service.execute("job.status", statusArgs);

                if (status.status == "runtime") {
                    const auto state = property(status.readback, "state").toString();

                    if (state == "cancelled") {
                        cancelledSeen = true;
                        break;
                    }
                }

                juce::Thread::sleep(5);
            }

            const auto after = service.execute("job.status", statusArgs);
            goneAfterRead = after.status == "rejected"
                            && after.errorCode == "rejected.not_found";
        }

        countRestored = service.backgroundJobCountForTest() == countBefore;

        const bool ok = listedRunning && sameStatus && cancelApplied && cancelledSeen
                        && goneAfterRead && countRestored;
        check("B1-1 job.list shows a running job with its op; job.cancel ends it as cancelled",
              ok);
    }

    // B1-2
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto countBefore = service.backgroundJobCountForTest();

        const auto started = service.startBackgroundJob(
            "test.quick", "B1-2 quick", false, []() -> CommandResult {
                CommandResult result;
                result.status = "applied";
                return result;
            });
        const auto jobId = property(started.readback, "jobId").toString();

        bool listedSucceeded = false;
        juce::int64 elapsedMs = -1;
        const double deadline = juce::Time::getMillisecondCounterHiRes() + 10000.0;

        while (jobId.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() < deadline) {
            const auto listResult = service.execute("job.list", juce::var());
            const auto entry = findJobInList(listResult.readback, jobId);

            if (property(entry, "state").toString() == "succeeded") {
                listedSucceeded = true;
                elapsedMs = static_cast<juce::int64>(property(entry, "elapsedMs"));
                break;
            }

            juce::Thread::sleep(5);
        }

        auto statusArgs = makeObject();
        setProp(statusArgs, "jobId", jobId);
        const auto status = service.execute("job.status", statusArgs);
        const auto statusOk = status.status == "runtime"
                              && property(status.readback, "state").toString() == "succeeded";

        const auto listAfter = service.execute("job.list", juce::var());
        const auto afterEntry = findJobInList(listAfter.readback, jobId);
        const bool removedFromList = afterEntry.isVoid();
        const bool countRestored = service.backgroundJobCountForTest() == countBefore;

        const bool ok = jobId.isNotEmpty() && listedSucceeded && elapsedMs >= 0
                        && statusOk && removedFromList && countRestored;
        check("B1-2 job.list keeps a finished job until its status is read", ok);
    }

    // B1-3
    {
        const auto* jobTool = mcp::findTool("kantus.job");
        const auto* trackTool = mcp::findTool("kantus.track");
        const auto* midiTool = mcp::findTool("kantus.midi");
        const auto* renderTool = mcp::findTool("kantus.render");

        const bool ok = jobTool != nullptr
                        && opsEqual(jobTool->ops, { "job.status", "job.cancel", "job.list" })
                        && trackTool != nullptr && trackTool->ops.contains("track.setColor")
                        && midiTool != nullptr && midiTool->ops.contains("midi.clean")
                        && renderTool != nullptr && renderTool->ops.contains("render.status")
                        && renderTool->ops.contains("render.cancel");
        check("B1-3 the MCP catalog lists kantus.job, track.setColor and midi.clean", ok);
    }

    // B1-4
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        auto& edit = testSession.getEdit();
        auto& controller = testSession.getProjectController();

        const auto trackId = createTrack(service, "audio", "B1-4 Track");
        auto* track = findAudioTrackById(edit, trackId);
        bool ok = track != nullptr;

        auto setColour = [&service](const juce::String& id, const juce::String& color) {
            auto args = makeObject();
            setProp(args, "trackId", id);
            setProp(args, "color", color);
            return service.execute("track.setColor", args);
        };

        if (ok) {
            const auto undoBefore = edit.getUndoManager().getUndoDescriptions().size();
            const auto set = setColour(trackId, "#3366aa");
            ok = ok && set.status == "applied_verified"
                 && property(set.readback, "trackId").toString() == trackId
                 && property(set.readback, "color").toString() == "#3366AA"
                 && controller.getTrackColour(*track, 0) == 0xff3366aau
                 && edit.getUndoManager().getUndoDescriptions().size() == undoBefore + 1;

            const auto summary = service.execute("state.summary", juce::var());
            const auto trackEntry = findTrackInSummary(summary, trackId);
            ok = ok && property(trackEntry, "color").toString() == "#3366AA";

            edit.getUndoManager().undo();
            ok = ok && controller.getTrackColour(*track, 0) == 0;
            const auto summaryUndone = service.execute("state.summary", juce::var());
            const auto undoneEntry = findTrackInSummary(summaryUndone, trackId);
            ok = ok && property(undoneEntry, "color").toString() == "none";

            const auto setAgain = setColour(trackId, "#3366aa");
            const auto cleared = setColour(trackId, "None");
            ok = ok && setAgain.status == "applied_verified"
                 && cleared.status == "applied_verified"
                 && property(cleared.readback, "color").toString() == "none"
                 && controller.getTrackColour(*track, 0) == 0;

            const auto summaryCleared = service.execute("state.summary", juce::var());
            const auto clearedEntry = findTrackInSummary(summaryCleared, trackId);
            ok = ok && property(clearedEntry, "color").toString() == "none";

            const auto badShort = setColour(trackId, "#12345");
            const auto badName = setColour(trackId, "red");
            ok = ok && badShort.status == "rejected"
                 && badShort.errorCode == "rejected.bad_args"
                 && badName.status == "rejected"
                 && badName.errorCode == "rejected.bad_args";

            const auto unknown = setColour("999999", "#3366aa");
            ok = ok && unknown.status == "rejected"
                 && unknown.errorCode == "rejected.not_found";
        }

        check("B1-4 track.setColor sets, reads back and undoes a colour", ok);
    }

    // B1-5
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);
        NormaLookAndFeel laf;

        bool ok = false;

        if (auto* audioTrack = pc.addAudioTrack("B1-5 Audio")) {
            if (auto* midiTrack = pc.addMidiTrack("B1-5 MIDI")) {
                pc.setTrackColour(*audioTrack, 0xff3366aau);

                ChannelStripComponent audioStrip(e, host, pc, laf, false);
                audioStrip.setTrack(audioTrack);
                const bool audioColour = audioStrip.getStripeColourForTest() == 0xff3366aau;

                ChannelStripComponent midiStrip(e, host, pc, laf, false);
                midiStrip.setTrack(midiTrack);
                const bool midiColour = midiStrip.getStripeColourForTest() == laf.daw().track_midi;

                pc.setTrackColour(*audioTrack, 0xff112233u);
                const bool updatedColour = audioStrip.getStripeColourForTest() == 0xff112233u;

                bool folderColour = true;

                if (auto* folder = [&]() -> te::FolderTrack* {
                        juce::Array<te::Track*> members;
                        members.add(audioTrack);
                        return pc.createTrackStack(members, true, "B1-5 Stack");
                    }()) {
                    pc.setTrackColour(*folder, 0xff445566u);
                    ChannelStripComponent folderStrip(e, host, pc, laf, false);
                    folderStrip.setFolderTrack(folder);
                    folderColour = folderStrip.getStripeColourForTest() == 0xff445566u;
                }

                ok = audioColour && midiColour && updatedColour && folderColour;
            }
        }

        check("B1-5 a mixer strip shows the track colour", ok);
    }

    // B1-6
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        auto& edit = testSession.getEdit();
        setTempo(edit, 120.0);

        const auto trackId = createTrack(service, "midi", "B1-6 Track");
        const auto clipId = createMidiClip(service, trackId, "B1-6 Clip");
        auto* clip = findMidiClipById(edit, clipId);
        bool ok = clip != nullptr;

        if (ok) {
            addNote(*clip, 60, 0.0, 0.02, 100);
            addNote(*clip, 62, 1.0, 0.5, 100);
            edit.getUndoManager().clearUndoHistory();
            const auto undoBefore = edit.getUndoManager().getUndoDescriptions().size();

            auto args = makeObject();
            setProp(args, "clipId", clipId);
            setProp(args, "removeShorterThanMs", 30.0);
            const auto result = service.execute("midi.clean", args);

            const auto notesAfter = readNotes(*clip);
            const auto undoAfter = edit.getUndoManager().getUndoDescriptions().size();
            ok = result.status == "applied_verified"
                 && static_cast<int>(property(result.readback, "removedShort")) == 1
                 && static_cast<int>(property(result.readback, "noteCount")) == 1
                 && notesAfter.size() == 1 && notesAfter[0].pitch == 62
                 && undoAfter == undoBefore + 1;

            edit.getUndoManager().undo();
            const auto notesUndone = readNotes(*clip);
            ok = ok && notesUndone.size() == 2
                 && notesUndone[0].pitch == 60 && notesUndone[1].pitch == 62;
        }

        check("B1-6 midi.clean removes short notes in one undo step", ok);
    }

    // B1-7
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        auto& edit = testSession.getEdit();
        setTempo(edit, 120.0);

        const auto trackId = createTrack(service, "midi", "B1-7 Track");
        bool ok = trackId.isNotEmpty();

        if (ok) {
            auto* clipBasic = findMidiClipById(edit, createMidiClip(service, trackId, "B1-7 Basic"));
            ok = clipBasic != nullptr;

            if (ok) {
                addNote(*clipBasic, 60, 0.1, 0.25, 100);
                addNote(*clipBasic, 62, 0.55, 0.25, 100);
                addNote(*clipBasic, 64, 1.02, 0.25, 100);

                auto args = makeObject();
                setProp(args, "clipId", clipBasic->itemID.toString());
                setProp(args, "gridBeats", 0.5);
                const auto result = service.execute("midi.clean", args);
                const auto notes = readNotes(*clipBasic);

                ok = result.status == "applied_verified"
                     && static_cast<int>(property(result.readback, "quantized")) == 3
                     && notes.size() == 3
                     && nearly(notes[0].start, 0.0)
                     && nearly(notes[1].start, 0.5)
                     && nearly(notes[2].start, 1.0)
                     && nearly(notes[0].length, 0.25)
                     && nearly(notes[1].length, 0.25)
                     && nearly(notes[2].length, 0.25);
            }

            auto* clipStrength = findMidiClipById(edit, createMidiClip(service, trackId, "B1-7 Strength"));
            ok = ok && clipStrength != nullptr;

            if (ok) {
                addNote(*clipStrength, 60, 0.1, 0.25, 100);
                auto args = makeObject();
                setProp(args, "clipId", clipStrength->itemID.toString());
                setProp(args, "gridBeats", 0.5);
                setProp(args, "quantizeStrength", 0.5);
                const auto result = service.execute("midi.clean", args);
                const auto notes = readNotes(*clipStrength);

                ok = result.status == "applied_verified"
                     && static_cast<int>(property(result.readback, "quantized")) == 1
                     && notes.size() == 1
                     && nearly(notes[0].start, 0.05);
            }

            auto* clipSwing = findMidiClipById(edit, createMidiClip(service, trackId, "B1-7 Swing"));
            ok = ok && clipSwing != nullptr;

            if (ok) {
                addNote(*clipSwing, 60, 0.5, 0.25, 100);
                addNote(*clipSwing, 62, 1.0, 0.25, 100);
                auto args = makeObject();
                setProp(args, "clipId", clipSwing->itemID.toString());
                setProp(args, "gridBeats", 0.5);
                setProp(args, "swing", 0.5);
                const auto result = service.execute("midi.clean", args);
                const auto notes = readNotes(*clipSwing);

                ok = result.status == "applied_verified"
                     && static_cast<int>(property(result.readback, "quantized")) == 1
                     && notes.size() == 2
                     && nearly(notes[0].start, 0.625)
                     && nearly(notes[1].start, 1.0);
            }
        }

        check("B1-7 midi.clean quantizes with strength and swing", ok);
    }

    // B1-8
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        auto& edit = testSession.getEdit();
        setTempo(edit, 120.0);

        const auto trackId = createTrack(service, "midi", "B1-8 Track");
        bool ok = trackId.isNotEmpty();

        if (ok) {
            auto* clipTrim = findMidiClipById(edit, createMidiClip(service, trackId, "B1-8 Trim"));
            ok = clipTrim != nullptr;

            if (ok) {
                addNote(*clipTrim, 60, 0.0, 2.0, 80);
                addNote(*clipTrim, 60, 1.0, 1.0, 100);
                addNote(*clipTrim, 64, 0.0, 2.0, 90);

                auto args = makeObject();
                setProp(args, "clipId", clipTrim->itemID.toString());
                setProp(args, "resolveOverlaps", "trim");
                const auto result = service.execute("midi.clean", args);
                const auto notes = readNotes(*clipTrim);

                ok = result.status == "applied_verified"
                     && static_cast<int>(property(result.readback, "trimmed")) == 1
                     && static_cast<int>(property(result.readback, "overlapsRemoved")) == 0
                     && notes.size() == 3
                     && notes[0].pitch == 60 && nearly(notes[0].start, 0.0) && nearly(notes[0].length, 1.0)
                     && notes[1].pitch == 60 && nearly(notes[1].start, 1.0) && nearly(notes[1].length, 1.0)
                     && notes[2].pitch == 64 && nearly(notes[2].start, 0.0) && nearly(notes[2].length, 2.0);
            }

            auto* clipMerge = findMidiClipById(edit, createMidiClip(service, trackId, "B1-8 Merge"));
            ok = ok && clipMerge != nullptr;

            if (ok) {
                addNote(*clipMerge, 60, 0.0, 2.0, 80);
                addNote(*clipMerge, 60, 1.0, 1.0, 110);
                addNote(*clipMerge, 64, 0.0, 2.0, 90);

                auto args = makeObject();
                setProp(args, "clipId", clipMerge->itemID.toString());
                setProp(args, "resolveOverlaps", "merge");
                const auto result = service.execute("midi.clean", args);
                const auto notes = readNotes(*clipMerge);

                ok = result.status == "applied_verified"
                     && static_cast<int>(property(result.readback, "merged")) == 1
                     && notes.size() == 2
                     && notes[0].pitch == 60 && nearly(notes[0].start, 0.0)
                     && nearly(notes[0].length, 2.0) && notes[0].velocity == 110
                     && notes[1].pitch == 64 && nearly(notes[1].start, 0.0)
                     && nearly(notes[1].length, 2.0) && notes[1].velocity == 90;
            }

            auto* clipSameStart = findMidiClipById(edit, createMidiClip(service, trackId, "B1-8 SameStart"));
            ok = ok && clipSameStart != nullptr;

            if (ok) {
                addNote(*clipSameStart, 60, 0.0, 1.0, 80);
                addNote(*clipSameStart, 60, 0.0, 1.0, 110);

                auto args = makeObject();
                setProp(args, "clipId", clipSameStart->itemID.toString());
                setProp(args, "resolveOverlaps", "trim");
                const auto result = service.execute("midi.clean", args);
                const auto notes = readNotes(*clipSameStart);

                ok = result.status == "applied_verified"
                     && static_cast<int>(property(result.readback, "overlapsRemoved")) == 1
                     && notes.size() == 1
                     && notes[0].pitch == 60 && notes[0].velocity == 110;
            }
        }

        check("B1-8 midi.clean trims or merges same-pitch overlaps only", ok);
    }

    // B1-9
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        auto& edit = testSession.getEdit();
        setTempo(edit, 120.0);

        const auto trackId = createTrack(service, "midi", "B1-9 Track");
        const auto clipId = createMidiClip(service, trackId, "B1-9 Clip");
        auto* clip = findMidiClipById(edit, clipId);
        bool ok = clip != nullptr;

        if (ok) {
            addNote(*clip, 60, 0.0, 0.5, 10);
            addNote(*clip, 64, 1.0, 0.5, 64);
            addNote(*clip, 67, 2.0, 0.5, 127);

            auto clampArgs = makeObject();
            setProp(clampArgs, "clipId", clipId);
            setProp(clampArgs, "velocityMin", 40);
            setProp(clampArgs, "velocityMax", 100);
            const auto clamped = service.execute("midi.clean", clampArgs);
            auto notes = readNotes(*clip);

            ok = clamped.status == "applied_verified"
                 && static_cast<int>(property(clamped.readback, "velocitiesChanged")) == 2
                 && notes.size() == 3
                 && notes[0].velocity == 40 && notes[1].velocity == 64 && notes[2].velocity == 100;

            auto smoothArgs = makeObject();
            setProp(smoothArgs, "clipId", clipId);
            setProp(smoothArgs, "velocitySmooth", 1.0);
            const auto smoothed = service.execute("midi.clean", smoothArgs);
            notes = readNotes(*clip);

            ok = ok && smoothed.status == "applied_verified"
                 && static_cast<int>(property(smoothed.readback, "velocitiesChanged")) == 3
                 && notes.size() == 3
                 && notes[0].velocity == 68 && notes[1].velocity == 68 && notes[2].velocity == 68;
        }

        check("B1-9 midi.clean clamps and smooths velocities", ok);
    }

    // B1-10
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        auto& edit = testSession.getEdit();
        setTempo(edit, 120.0);

        const auto trackId = createTrack(service, "midi", "B1-10 Track");
        const auto clipId = createMidiClip(service, trackId, "B1-10 Clip");
        auto* clip = findMidiClipById(edit, clipId);
        bool ok = clip != nullptr;

        if (ok) {
            const int pitchWheel = te::MidiControllerEvent::pitchWheelType;
            auto& sequence = clip->getSequence();
            sequence.addControllerEvent(te::BeatPosition::fromBeats(0.0), pitchWheel, 8192, nullptr);
            sequence.addControllerEvent(te::BeatPosition::fromBeats(1.0), pitchWheel, 8200, nullptr);
            sequence.addControllerEvent(te::BeatPosition::fromBeats(2.0), pitchWheel, 8300, nullptr);
            sequence.addControllerEvent(te::BeatPosition::fromBeats(3.0), pitchWheel, 9000, nullptr);
            sequence.addControllerEvent(te::BeatPosition::fromBeats(4.0), pitchWheel, 8192, nullptr);
            sequence.addControllerEvent(te::BeatPosition::fromBeats(0.5), 1, 64, nullptr);

            auto args = makeObject();
            setProp(args, "clipId", clipId);
            setProp(args, "pitchBendThresholdCents", 10.0);
            const auto result = service.execute("midi.clean", args);

            std::vector<int> keptPitchValues;
            bool ccOneKept = false;
            int ccOneCount = 0;

            for (auto* controllerEvent : clip->getSequence().getControllerEvents()) {
                if (controllerEvent == nullptr)
                    continue;

                if (controllerEvent->getType() == pitchWheel)
                    keptPitchValues.push_back(controllerEvent->getControllerValue());
                else if (controllerEvent->getType() == 1) {
                    ++ccOneCount;
                    ccOneKept = controllerEvent->getControllerValue() == 64;
                }
            }

            ok = result.status == "applied_verified"
                 && static_cast<int>(property(result.readback, "pitchBendsRemoved")) == 3
                 && keptPitchValues.size() == 2
                 && keptPitchValues[0] == 9000 && keptPitchValues[1] == 8192
                 && ccOneCount == 1 && ccOneKept;
        }

        check("B1-10 midi.clean drops pitch-bend jitter but keeps real bends and returns to centre",
              ok);
    }

    // B1-11
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        auto& edit = testSession.getEdit();
        setTempo(edit, 120.0);

        const auto trackId = createTrack(service, "midi", "B1-11 Track");
        const auto clipId = createMidiClip(service, trackId, "B1-11 Clip");
        auto* clip = findMidiClipById(edit, clipId);
        bool ok = clip != nullptr;

        if (ok) {
            addNote(*clip, 60, 0.0, 0.5, 100);
            edit.getUndoManager().clearUndoHistory();
            const auto undoBefore = edit.getUndoManager().getUndoDescriptions().size();

            auto noOpArgs = makeObject();
            setProp(noOpArgs, "clipId", clipId);
            setProp(noOpArgs, "removeShorterThanMs", 5.0);
            const auto noOp = service.execute("midi.clean", noOpArgs);
            ok = noOp.status == "rejected"
                 && noOp.errorCode == "rejected.no_op"
                 && edit.getUndoManager().getUndoDescriptions().size() == undoBefore
                 && clip->getSequence().getNumNotes() == 1;

            auto emptyArgs = makeObject();
            setProp(emptyArgs, "clipId", clipId);
            const auto empty = service.execute("midi.clean", emptyArgs);
            ok = ok && empty.status == "rejected"
                 && empty.errorCode == "rejected.bad_args"
                 && empty.errorMessage == "Give at least one cleaning option.";

            auto strengthOnlyArgs = makeObject();
            setProp(strengthOnlyArgs, "clipId", clipId);
            setProp(strengthOnlyArgs, "quantizeStrength", 0.5);
            const auto strengthOnly = service.execute("midi.clean", strengthOnlyArgs);
            ok = ok && strengthOnly.status == "rejected"
                 && strengthOnly.errorCode == "rejected.bad_args"
                 && strengthOnly.errorMessage == "gridBeats is required to quantize."
                 && property(strengthOnly.readback, "path").toString() == "gridBeats";

            auto badRangeArgs = makeObject();
            setProp(badRangeArgs, "clipId", clipId);
            setProp(badRangeArgs, "velocityMin", 100);
            setProp(badRangeArgs, "velocityMax", 10);
            const auto badRange = service.execute("midi.clean", badRangeArgs);
            ok = ok && badRange.status == "rejected"
                 && badRange.errorCode == "rejected.bad_args"
                 && badRange.errorMessage == "velocityMin must not be above velocityMax.";

            auto unknownArgs = makeObject();
            setProp(unknownArgs, "clipId", "999999");
            setProp(unknownArgs, "removeShorterThanMs", 5.0);
            const auto unknown = service.execute("midi.clean", unknownArgs);
            ok = ok && unknown.status == "rejected"
                 && unknown.errorCode == "rejected.not_found";
        }

        check("B1-11 midi.clean refuses nothing to do and bad options", ok);
    }
}

} // namespace kantus::tests
