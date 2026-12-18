#include "tests/AurisSelfTests.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPresets.h"
#include "engine/MarkerController.h"
#include "engine/McpToolCatalog.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ChannelStripComponent.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>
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

juce::StringArray stringArrayProperty(const juce::var& object, const char* name)
{
    juce::StringArray values;

    if (auto* array = property(object, name).getArray())
        for (const auto& entry : *array)
            values.add(entry.toString());

    return values;
}

struct ScopedTestDir
{
    explicit ScopedTestDir(const juce::String& label)
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("KantusAuris_" + label + "_"
                                + juce::String(juce::Time::currentTimeMillis())
                                + "_" + juce::String(juce::Random::getSystemRandom().nextInt(10000))))
    {
        dir.createDirectory();
    }

    ~ScopedTestDir() { dir.deleteRecursively(); }

    ScopedTestDir(const ScopedTestDir&) = delete;
    ScopedTestDir& operator=(const ScopedTestDir&) = delete;

    juce::File dir;
};

bool writeTestWav(const juce::File& file)
{
    file.deleteFile();
    auto output = file.createOutputStream();

    if (output == nullptr || ! output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(48000.0)
                             .withNumChannels(1)
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);

    if (writer == nullptr)
        return false;

    juce::AudioBuffer<float> buffer(1, 4800);
    buffer.clear();

    for (int i = 0; i < buffer.getNumSamples(); ++i)
        buffer.setSample(0, i, 0.1f * static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * 220.0 * static_cast<double>(i) / 48000.0)));

    return writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
}

AudioToMidiResult makeHumResult()
{
    AudioToMidiResult result;
    result.ok = true;
    result.audioDurationSeconds = 0.1;
    result.beatGrid.ok = true;
    result.beatGrid.bpm = 120.0;
    result.beatGrid.numerator = 4;
    result.beatGrid.denominator = 4;
    return result;
}

const komites::KomitesController::SectionStyle* findSectionStyle(
    const komites::KomitesController::PlayerState& state, int markerId)
{
    for (const auto& section : state.sections)
        if (section.markerId == markerId)
            return &section;

    return nullptr;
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

    // B2-1
    {
        AudioSession local(false);
        CommandService service(local);
        auto& edit = local.getEdit();
        auto* controller = local.getKomitesController();
        edit.getUndoManager().clearUndoHistory();

        const auto result = service.execute("live.band", makeObject());
        auto* players = property(result.readback, "players").getArray();
        bool ok = result.status == "applied" && controller != nullptr
                  && players != nullptr && players->size() == 2
                  && property(result.readback, "summary").toString()
                         == "Created Acoustic Kit and Electric Bass.";

        if (ok) {
            const auto p0 = players->getReference(0);
            const auto p1 = players->getReference(1);
            const auto id0 = property(p0, "trackId").toString();
            const auto id1 = property(p1, "trackId").toString();
            auto* t0 = findAudioTrackById(edit, id0);
            auto* t1 = findAudioTrackById(edit, id1);
            const auto s0 = t0 != nullptr ? controller->getState(*t0) : std::nullopt;
            const auto s1 = t1 != nullptr ? controller->getState(*t1) : std::nullopt;

            ok = property(p0, "name").toString() == "Acoustic Kit"
                 && property(p1, "name").toString() == "Electric Bass"
                 && static_cast<bool>(property(p0, "created")) && static_cast<bool>(property(p1, "created"))
                 && static_cast<bool>(property(p0, "live")) && static_cast<bool>(property(p1, "live"))
                 && s0.has_value() && s0->role == "drums"
                 && s1.has_value() && s1->role == "bass"
                 && t0 != nullptr && local.getProjectController().isTrackMonitoring(*t0)
                 && t1 != nullptr && local.getProjectController().isTrackMonitoring(*t1)
                 && edit.getUndoManager().getUndoDescriptions().size() == 1
                 && stringArrayProperty(result.readback, "liveTrackIds").size() == 2;

            edit.getUndoManager().undo();
            ok = ok && controller->getPlayerTracks().isEmpty();
        }

        check("B2-1 live.band with no args makes drums and bass, both live, in one undo step", ok);
    }

    // B2-2
    {
        ScopedTestDir dir("b2-2");
        AudioSession local(false);
        CommandService service(local);
        auto& edit = local.getEdit();
        auto* controller = local.getKomitesController();
        const auto wav = dir.dir.getChildFile("take.wav");

        const auto first = service.execute("live.band", makeObject());
        const auto playersBefore = controller != nullptr
                                       ? controller->getPlayerTracks()
                                       : juce::Array<te::AudioTrack*>();
        bool clipOk = false;

        if (playersBefore.size() == 2 && writeTestWav(wav))
            clipOk = local.getProjectController().importAudioFile(*playersBefore.getFirst(), wav, 0.0) != nullptr;

        auto args = makeObject();
        setProp(args, "feel", "dusty soul");
        const auto second = service.execute("live.band", args);
        auto* replyPlayers = property(second.readback, "players").getArray();
        bool ok = first.status == "applied" && second.status == "applied" && clipOk
                  && controller != nullptr && controller->getPlayerTracks().size() == 2
                  && replyPlayers != nullptr && replyPlayers->size() == 2
                  && playersBefore.size() == 2
                  && playersBefore.getFirst()->getClips().size() == 1;

        if (ok) {
            for (int i = 0; i < 2; ++i) {
                const auto entry = replyPlayers->getReference(i);
                const auto trackId = property(entry, "trackId").toString();
                auto* track = findAudioTrackById(edit, trackId);
                const auto state = track != nullptr ? controller->getState(*track) : std::nullopt;
                const auto* preset = state.has_value()
                                         ? komites::KomitesPresets::find(state->presetId)
                                         : nullptr;
                const juce::String expected = juce::String(preset != nullptr ? preset->prompt : "")
                                              + ", dusty soul";
                ok = ok && ! static_cast<bool>(property(entry, "created"))
                     && state.has_value() && preset != nullptr
                     && state->styleText == expected;
            }
        }

        check("B2-2 live.band twice updates instead of doubling", ok);
    }

    // B2-3
    {
        AudioSession local(false);
        CommandService service(local);
        auto* controller = local.getKomitesController();

        const auto first = service.execute("live.band", makeObject());
        auto args = makeObject();
        setProp(args, "mode", "add");
        const auto second = service.execute("live.band", args);
        auto* replyPlayers = property(second.readback, "players").getArray();
        const auto staged = stringArrayProperty(second.readback, "stagedTrackIds");
        const auto summary = property(second.readback, "summary").toString();
        bool ok = first.status == "applied" && second.status == "applied"
                  && controller != nullptr && controller->getPlayerTracks().size() == 4
                  && replyPlayers != nullptr && replyPlayers->size() == 2
                  && staged.size() == 2
                  && summary.contains("wait: two players can play at once. Arm one to swap it in.")
                  && ! summary.contains("waits: two players");

        if (ok) {
            const auto p0 = replyPlayers->getReference(0);
            const auto p1 = replyPlayers->getReference(1);
            auto* t0 = findAudioTrackById(local.getEdit(), property(p0, "trackId").toString());
            auto* t1 = findAudioTrackById(local.getEdit(), property(p1, "trackId").toString());
            ok = static_cast<bool>(property(p0, "created")) && static_cast<bool>(property(p1, "created"))
                 && ! static_cast<bool>(property(p0, "live")) && ! static_cast<bool>(property(p1, "live"))
                 && t0 != nullptr && t1 != nullptr
                 && ! local.getProjectController().isTrackArmed(*t0)
                 && ! local.getProjectController().isTrackMonitoring(*t0)
                 && ! local.getProjectController().isTrackArmed(*t1)
                 && ! local.getProjectController().isTrackMonitoring(*t1)
                 && staged.contains(t0->itemID.toString())
                 && staged.contains(t1->itemID.toString());
        }

        check("B2-3 live.band in add mode adds a second band", ok);
    }

    // B2-4
    {
        AudioSession local(false);
        CommandService service(local);
        auto* controller = local.getKomitesController();
        auto args = makeObject();
        juce::Array<juce::var> requested;

        for (const char* instrument : { "drums+bass", "keys", "guitar" }) {
            auto entry = makeObject();
            setProp(entry, "instrument", instrument);
            requested.add(entry);
        }

        setProp(args, "players", juce::var(requested));
        const auto result = service.execute("live.band", args);
        auto* players = property(result.readback, "players").getArray();
        const auto summary = property(result.readback, "summary").toString();
        const auto staged = stringArrayProperty(result.readback, "stagedTrackIds");
        bool ok = result.status == "applied" && controller != nullptr
                  && players != nullptr && players->size() == 3;

        if (ok) {
            const auto p0 = players->getReference(0);
            const auto p1 = players->getReference(1);
            const auto p2 = players->getReference(2);
            auto* t0 = findAudioTrackById(local.getEdit(), property(p0, "trackId").toString());
            auto* t1 = findAudioTrackById(local.getEdit(), property(p1, "trackId").toString());
            auto* t2 = findAudioTrackById(local.getEdit(), property(p2, "trackId").toString());
            const auto s0 = t0 != nullptr ? controller->getState(*t0) : std::nullopt;
            const auto s1 = t1 != nullptr ? controller->getState(*t1) : std::nullopt;
            const auto s2 = t2 != nullptr ? controller->getState(*t2) : std::nullopt;

            ok = property(p0, "name").toString() == "Drums and Bass"
                 && property(p1, "name").toString() == "Rhodes"
                 && property(p2, "name").toString() == "Clean Guitar"
                 && s0.has_value() && s0->role == "bass+drums"
                 && s1.has_value() && s1->role == "other"
                 && s2.has_value() && s2->role == "other"
                 && static_cast<bool>(property(p0, "live")) && static_cast<bool>(property(p1, "live"))
                 && ! static_cast<bool>(property(p2, "live"))
                 && t2 != nullptr && staged.size() == 1 && staged.contains(t2->itemID.toString())
                 && summary.contains("Clean Guitar waits: two players can play at once. Arm one to swap it in.");
        }

        check("B2-4 a third player waits, and drums+bass is one player", ok);
    }

    // B2-5
    {
        AudioSession local(false);
        CommandService service(local);
        auto& edit = local.getEdit();
        auto makeArgs = [&] () {
            auto args = makeObject();
            setProp(args, "tempo", 96);
            juce::Array<juce::var> sections;

            for (const auto& pair : { std::make_pair("Intro", 4), std::make_pair("Verse", 8) }) {
                auto section = makeObject();
                setProp(section, "name", pair.first);
                setProp(section, "bars", pair.second);
                sections.add(section);
            }

            setProp(args, "sections", juce::var(sections));
            setProp(args, "chords", "Am | F | C | G");
            return args;
        };

        const auto result = service.execute("live.band", makeArgs());
        const auto sections = ArrangementController::getSections(edit);
        auto chords = ChordController::getChords(edit);
        std::sort(chords.begin(), chords.end(), [](const ChordController::ChordInfo& a,
                                                    const ChordController::ChordInfo& b) {
            return a.startBeat < b.startBeat;
        });

        bool ok = result.status == "applied"
                  && nearly(TempoMapController(edit).getBpmAtBeat(0.0), 96.0)
                  && static_cast<int>(property(result.readback, "sectionsCreated")) == 2
                  && static_cast<int>(property(result.readback, "chordsWritten")) == 4
                  && sections.size() == 2
                  && sections[0].name == "Intro" && nearly(sections[0].startBeat, 0.0)
                  && nearly(sections[0].endBeat, 16.0)
                  && sections[1].name == "Verse" && nearly(sections[1].startBeat, 16.0)
                  && nearly(sections[1].endBeat, 48.0)
                  && chords.size() == 4;

        if (ok) {
            const char* names[] = { "Am", "F", "C", "G" };

            for (int i = 0; i < 4; ++i)
                ok = ok && chords[(std::size_t) i].name == names[i]
                     && nearly(chords[(std::size_t) i].startBeat, i * 4.0)
                     && nearly(chords[(std::size_t) i].lengthBeats, 4.0);
        }

        const auto second = service.execute("live.band", makeArgs());
        ok = ok && second.status == "applied"
             && static_cast<int>(property(second.readback, "sectionsCreated")) == 0
             && ArrangementController::getSections(edit).size() == 2;

        const auto undoBefore = edit.getUndoManager().getUndoDescriptions().size();
        const auto chordsBefore = ChordController::getChords(edit).size();
        auto badArgs = makeArgs();
        juce::Array<juce::var> badSections;
        {
            auto section = makeObject();
            setProp(section, "name", "Bridge");
            setProp(section, "bars", 2);
            juce::Array<juce::var> players;
            auto player = makeObject();
            setProp(player, "instrument", "drums");
            players.add(player);
            badSections.add(section);
        }
        setProp(badArgs, "sections", juce::var(badSections));
        const auto bad = service.execute("live.band", badArgs);
        ok = ok && bad.status == "rejected"
             && property(bad.readback, "error").toString() == "no_such_section"
             && property(bad.readback, "message").toString()
                    == "No arrangement section matches 'Bridge'."
             && ArrangementController::getSections(edit).size() == 2
             && ChordController::getChords(edit).size() == chordsBefore
             && nearly(TempoMapController(edit).getBpmAtBeat(0.0), 96.0)
             && edit.getUndoManager().getUndoDescriptions().size() == undoBefore;

        check("B2-5 live.band writes tempo, sections and chords", ok);
    }

    // B2-6
    {
        AudioSession local(false);
        CommandService service(local);
        auto& edit = local.getEdit();
        edit.getUndoManager().clearUndoHistory();
        const int tracksBefore = te::getAudioTracks(edit).size();
        const auto undoBefore = edit.getUndoManager().getUndoDescriptions().size();
        bool ok = true;

        auto expectRejected = [&] (const juce::var& args, const juce::String& code,
                                   const juce::String& message) {
            const auto result = service.execute("live.band", args);
            ok = ok && result.status == "rejected"
                 && ! static_cast<bool>(property(result.readback, "ok"))
                 && property(result.readback, "error").toString() == code
                 && property(result.readback, "message").toString() == message
                 && te::getAudioTracks(edit).size() == tracksBefore
                 && edit.getUndoManager().getUndoDescriptions().size() == undoBefore;
        };

        {
            auto args = makeObject();
            juce::Array<juce::var> players;
            auto player = makeObject();
            setProp(player, "preset", "no_such_preset");
            players.add(player);
            setProp(args, "players", juce::var(players));
            expectRejected(args, "bad_value", "Unknown preset 'no_such_preset'.");
        }

        {
            auto args = makeObject();
            juce::Array<juce::var> players;

            for (const char* instrument : { "drums+bass", "drums" }) {
                auto player = makeObject();
                setProp(player, "instrument", instrument);
                players.add(player);
            }

            setProp(args, "players", juce::var(players));
            expectRejected(args, "bad_value",
                           "Each instrument can be asked for once; drums+bass already plays drums and bass.");
        }

        {
            auto args = makeObject();
            setProp(args, "chords", "Hmaj");
            expectRejected(args, "bad_value", "Unknown chord 'Hmaj'.");
        }

        {
            auto args = makeObject();
            juce::Array<juce::var> listens;
            listens.add("bogus");
            setProp(args, "listensTo", juce::var(listens));
            expectRejected(args, "unknown_track", "No track matches 'bogus'.");
        }

        check("B2-6 live.band refuses bad input before changing anything", ok);
    }

    // B2-7
    {
        AudioSession local(false);
        CommandService service(local);
        auto* controller = local.getKomitesController();
        const auto first = service.execute("live.band", makeObject());
        auto args = makeObject();
        juce::Array<juce::var> players;
        auto entry = makeObject();
        setProp(entry, "preset", "bass_slap");
        players.add(entry);
        setProp(args, "players", juce::var(players));
        const auto result = service.execute("live.band", args);
        auto* replyPlayers = property(result.readback, "players").getArray();
        const auto* cpuPreset = komites::KomitesPresets::find("bass_slap");
        bool ok = first.status == "applied" && result.status == "applied"
                  && controller != nullptr && controller->getPlayerTracks().size() == 2
                  && replyPlayers != nullptr && replyPlayers->size() == 1
                  && cpuPreset != nullptr;

        if (ok) {
            const auto reply = replyPlayers->getReference(0);
            auto* track = findAudioTrackById(local.getEdit(), property(reply, "trackId").toString());
            const auto state = track != nullptr ? controller->getState(*track) : std::nullopt;
            ok = ! static_cast<bool>(property(reply, "created"))
                 && property(reply, "presetId").toString() == "bass_slap"
                 && state.has_value() && state->presetId == "bass_slap"
                 && state->styleText == juce::String(cpuPreset->prompt);
        }

        check("B2-7 live.band with a preset switches the matched player", ok);
    }

    // B2-8
    {
        AudioSession local(false);
        CommandService service(local);
        auto& edit = local.getEdit();
        auto* controller = local.getKomitesController();

        const auto band = service.execute("live.band", makeObject());
        auto* bandPlayers = property(band.readback, "players").getArray();
        const auto drumsId = bandPlayers != nullptr && bandPlayers->size() >= 1
                                 ? property(bandPlayers->getReference(0), "trackId").toString()
                                 : juce::String();
        const auto bassId = bandPlayers != nullptr && bandPlayers->size() >= 2
                                ? property(bandPlayers->getReference(1), "trackId").toString()
                                : juce::String();
        const auto verseMarker = MarkerController::add(edit, "Verse", 0.0, 16.0);
        const auto chorusMarker = MarkerController::add(edit, "Chorus", 16.0, 16.0);
        const auto plainTrackId = createTrack(service, "audio", "B2-8 Plain");
        edit.getUndoManager().clearUndoHistory();

        auto makeArrangeArgs = [&] () {
            auto args = makeObject();
            juce::Array<juce::var> sections;
            {
                auto section = makeObject();
                setProp(section, "section", "Verse");
                juce::Array<juce::var> players;
                auto player = makeObject();
                setProp(player, "trackId", drumsId);
                setProp(player, "tacet", true);
                players.add(player);
                setProp(section, "players", juce::var(players));
                sections.add(section);
            }
            {
                auto section = makeObject();
                setProp(section, "section", "Chorus");
                juce::Array<juce::var> players;

                for (const auto& id : { drumsId, bassId }) {
                    auto player = makeObject();
                    setProp(player, "trackId", id);
                    setProp(player, "style", "big chorus");
                    players.add(player);
                }

                setProp(section, "players", juce::var(players));
                sections.add(section);
            }
            setProp(args, "sections", juce::var(sections));
            return args;
        };

        const auto result = service.execute("live.arrange", makeArrangeArgs());
        auto* replySections = property(result.readback, "sections").getArray();
        bool ok = band.status == "applied" && result.status == "applied"
                  && controller != nullptr && verseMarker.ok && chorusMarker.ok
                  && static_cast<int>(property(result.readback, "changed")) == 2
                  && replySections != nullptr && replySections->size() == 2;

        auto* drumsTrack = findAudioTrackById(edit, drumsId);
        auto* bassTrack = findAudioTrackById(edit, bassId);

        if (ok && drumsTrack != nullptr && bassTrack != nullptr) {
            const auto drumsState = controller->getState(*drumsTrack);
            const auto bassState = controller->getState(*bassTrack);
            const auto* drumsVerse = drumsState.has_value()
                                         ? findSectionStyle(*drumsState, verseMarker.markerId)
                                         : nullptr;
            const auto* drumsChorus = drumsState.has_value()
                                          ? findSectionStyle(*drumsState, chorusMarker.markerId)
                                          : nullptr;
            const auto* bassChorus = bassState.has_value()
                                         ? findSectionStyle(*bassState, chorusMarker.markerId)
                                         : nullptr;
            auto* replyVerse = replySections->getReference(0).getDynamicObject();
            auto* replyChorus = replySections->getReference(1).getDynamicObject();
            auto* versePlayers = replyVerse != nullptr
                                     ? replyVerse->getProperty("players").getArray()
                                     : nullptr;
            auto* chorusPlayers = replyChorus != nullptr
                                      ? replyChorus->getProperty("players").getArray()
                                      : nullptr;
            ok = ok && drumsVerse != nullptr && drumsVerse->tacet
                 && drumsChorus != nullptr && drumsChorus->styleText == "big chorus"
                 && bassChorus != nullptr && bassChorus->styleText == "big chorus"
                 && replyVerse != nullptr
                 && replyVerse->getProperty("section").toString() == "Verse"
                 && static_cast<int>(replyVerse->getProperty("markerId")) == verseMarker.markerId
                 && versePlayers != nullptr && versePlayers->size() == 1
                 && static_cast<bool>(property(versePlayers->getReference(0), "tacet"))
                 && property(versePlayers->getReference(0), "style").toString().isEmpty()
                 && replyChorus != nullptr
                 && replyChorus->getProperty("section").toString() == "Chorus"
                 && chorusPlayers != nullptr && chorusPlayers->size() == 2
                 && property(chorusPlayers->getReference(0), "style").toString() == "big chorus"
                 && property(chorusPlayers->getReference(1), "style").toString() == "big chorus";
        }

        const auto undoAfterFirst = edit.getUndoManager().getUndoDescriptions().size();
        const auto repeat = service.execute("live.arrange", makeArrangeArgs());
        ok = ok && repeat.status == "applied"
             && static_cast<int>(property(repeat.readback, "changed")) == 0
             && edit.getUndoManager().getUndoDescriptions().size() == undoAfterFirst;

        {
            auto badArgs = makeArrangeArgs();
            juce::Array<juce::var> sections;
            auto section = makeObject();
            setProp(section, "section", "Bridge");
            juce::Array<juce::var> players;
            auto player = makeObject();
            setProp(player, "trackId", drumsId);
            players.add(player);
            setProp(section, "players", juce::var(players));
            sections.add(section);
            setProp(badArgs, "sections", juce::var(sections));
            const auto bad = service.execute("live.arrange", badArgs);
            ok = ok && bad.status == "rejected"
                 && property(bad.readback, "error").toString() == "no_such_section"
                 && property(bad.readback, "message").toString()
                        == "No arrangement section matches 'Bridge'."
                 && edit.getUndoManager().getUndoDescriptions().size() == undoAfterFirst;
        }

        {
            auto badArgs = makeArrangeArgs();
            juce::Array<juce::var> sections;
            auto section = makeObject();
            setProp(section, "section", "Verse");
            juce::Array<juce::var> players;
            auto player = makeObject();
            setProp(player, "trackId", plainTrackId);
            players.add(player);
            setProp(section, "players", juce::var(players));
            sections.add(section);
            setProp(badArgs, "sections", juce::var(sections));
            const auto bad = service.execute("live.arrange", badArgs);
            ok = ok && bad.status == "rejected"
                 && property(bad.readback, "error").toString() == "not_a_player"
                 && property(bad.readback, "message").toString()
                        == "No Komites player matches trackId '" + plainTrackId + "'."
                 && edit.getUndoManager().getUndoDescriptions().size() == undoAfterFirst;
        }

        if (ok && drumsTrack != nullptr && bassTrack != nullptr) {
            edit.getUndoManager().undo();
            const auto drumsState = controller->getState(*drumsTrack);
            const auto bassState = controller->getState(*bassTrack);
            ok = drumsState.has_value() && drumsState->sections.isEmpty()
                 && bassState.has_value() && bassState->sections.isEmpty();
        } else {
            ok = false;
        }

        check("B2-8 live.arrange sets several players and sections in one undo step", ok);
    }

    // B2-9
    {
        ScopedTestDir dir("b2-9");
        AudioSession local(false);
        CommandService service(local);
        auto& edit = local.getEdit();
        auto* controller = local.getKomitesController();
        auto& project = local.getProjectController();
        auto* humTrack = project.addAudioTrack("Hum");
        const auto wav = dir.dir.getChildFile("hum.wav");
        auto* humClip = humTrack != nullptr && writeTestWav(wav)
                            ? dynamic_cast<te::WaveAudioClip*>(
                                  project.importAudioFile(*humTrack, wav, 0.0))
                            : nullptr;

        AudioToMidiApplyOptions options;
        options.writeMidi = false;
        options.writePitchBends = false;
        options.applyTempo = false;
        options.applyChords = false;
        options.buildBackingBand = true;
        options.bandInstruments = { "drums", "bass", "keys" };
        options.asyncInstrumentLoad = false;
        options.undoLabel = "Hum to Band";

        const auto receipt = humClip != nullptr
                                 ? AudioToMidiWorkflow::applyToEdit(local, humClip,
                                                                    makeHumResult(), options)
                                 : AudioToMidiApplyReceipt();
        undo::sealOpenTransaction(edit);
        te::AudioTrack* drumsTrack = nullptr;
        te::AudioTrack* bassTrack = nullptr;
        te::AudioTrack* keysTrack = nullptr;
        const auto players = controller != nullptr
                                 ? controller->getPlayerTracks()
                                 : juce::Array<te::AudioTrack*>();

        for (auto* player : players) {
            if (player == nullptr)
                continue;

            const auto name = player->getName();

            if (name == "Acoustic Kit")
                drumsTrack = player;
            else if (name == "Electric Bass")
                bassTrack = player;
            else if (name == "Rhodes")
                keysTrack = player;
        }

        const auto humId = humTrack != nullptr ? humTrack->itemID.toString() : juce::String();
        bool listensOk = drumsTrack != nullptr && bassTrack != nullptr && keysTrack != nullptr;

        for (auto* player : { drumsTrack, bassTrack, keysTrack }) {
            if (player == nullptr)
                continue;

            const auto state = controller->getState(*player);
            listensOk = listensOk && state.has_value() && state->listensTo.contains(humId);
        }

        const bool liveOk = drumsTrack != nullptr && bassTrack != nullptr
                            && project.isTrackMonitoring(*drumsTrack)
                            && project.isTrackMonitoring(*bassTrack);
        const bool keysStagedOk = keysTrack != nullptr
                                  && ! project.isTrackArmed(*keysTrack)
                                  && ! project.isTrackMonitoring(*keysTrack)
                                  && receipt.stagedTrackIds.contains(keysTrack->itemID.toString());
        bool ok = humClip != nullptr && receipt.ok && controller != nullptr
                  && receipt.bandTrackIds.size() == 3 && players.size() == 3
                  && liveOk && keysStagedOk && listensOk
                  && receipt.summary.contains("wait: two players can play at once.");

        check("B2-9 Hum to Band still builds its band through the builder", ok);
    }

    // B2-10
    {
        const auto* tool = mcp::findTool("kantus.live");
        check("B2-10 the MCP catalog lists live.band and live.arrange",
              tool != nullptr && tool->ops.contains("live.band")
                  && tool->ops.contains("live.arrange"));
    }
}

} // namespace kantus::tests
