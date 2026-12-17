#include "tests/NightCommandsSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/ComposeEngine.h"
#include "engine/ProjectController.h"
#include "engine/ProjectTemplates.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include <cmath>
#include <limits>
#include <memory>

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

int undoDepthOf(AudioSession& session)
{
    return session.getEdit().getUndoManager().getUndoDescriptions().size();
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

bool writeClickWav(const juce::File& file, double seconds)
{
    constexpr double sampleRate = 48000.0;
    const int numSamples = static_cast<int>(sampleRate * seconds);
    juce::AudioBuffer<float> buffer(1, numSamples);
    buffer.clear();

    const int clickSpacing = static_cast<int>(sampleRate * 0.5);
    const int clickLength = static_cast<int>(sampleRate * 0.02);

    for (int click = 0; click * clickSpacing < numSamples; ++click) {
        const int start = click * clickSpacing;

        for (int i = 0; i < clickLength && start + i < numSamples; ++i) {
            const double t = static_cast<double>(i) / sampleRate;
            buffer.setSample(0, start + i,
                             0.8f * static_cast<float>(std::sin(juce::MathConstants<double>::twoPi
                                                                * 880.0 * t)));
        }
    }

    file.deleteFile();
    auto output = file.createOutputStream();

    if (output == nullptr || ! output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(sampleRate)
                             .withNumChannels(1)
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);

    if (writer == nullptr)
        return false;

    const bool wrote = writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
    writer.reset();
    return wrote;
}

bool waitForJob(CommandService& service,
                const juce::String& jobId,
                juce::var& readbackOut,
                int timeoutMs = 20000)
{
    auto* messageManager = juce::MessageManager::getInstance();
    const double deadline = juce::Time::getMillisecondCounterHiRes() + timeoutMs;

    while (juce::Time::getMillisecondCounterHiRes() < deadline) {
        auto statusArgs = makeObject();
        setProp(statusArgs, "jobId", jobId);
        const auto status = service.execute("render.status", statusArgs);

        if (status.status == "runtime") {
            const auto state = property(status.readback, "state").toString();

            if (state != "running") {
                readbackOut = status.readback;
                if (messageManager != nullptr)
                    messageManager->runDispatchLoopUntil(1);
                return true;
            }
        }

        if (messageManager != nullptr)
            messageManager->runDispatchLoopUntil(15);
        else
            juce::Thread::sleep(5);
    }

    return false;
}

int trackCount(te::Edit& edit)
{
    return te::getAllTracks(edit).size();
}

int audioTrackCount(te::Edit& edit)
{
    return te::getAudioTracks(edit).size();
}

} // namespace

void runNightCommandsSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check)
{
    const auto tempRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("KantusNightCommands_"
                                            + juce::String(juce::Time::currentTimeMillis()));
    tempRoot.createDirectory();

    // A4-01. saveAsTemplate only writes inside the agent output roots and rejects
    // traversal or drive-colon template names.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        createTrack(service, "audio", "A4-01 Track");

        const auto outsideFolder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                                       .getChildFile("NightA401Denied");
        auto outsideArgs = makeObject();
        setProp(outsideArgs, "name", "NightA401Denied");
        setProp(outsideArgs, "path", outsideFolder.getFullPathName());
        const auto outside = service.execute("kantus.project.saveAsTemplate", outsideArgs);

        auto badNameArgs = makeObject();
        setProp(badNameArgs, "name", "..\\..\\evil");
        setProp(badNameArgs, "path", tempRoot.getChildFile("a401-names").getFullPathName());
        const auto badName = service.execute("kantus.project.saveAsTemplate", badNameArgs);

        auto driveNameArgs = makeObject();
        setProp(driveNameArgs, "name", "C:\\Temp\\evil");
        setProp(driveNameArgs, "path", tempRoot.getChildFile("a401-names").getFullPathName());
        const auto driveName = service.execute("kantus.project.saveAsTemplate", driveNameArgs);

        auto okArgs = makeObject();
        setProp(okArgs, "name", "A4-01 Ok Template");
        setProp(okArgs, "path", tempRoot.getChildFile("a401-ok").getFullPathName());
        const auto ok = service.execute("kantus.project.saveAsTemplate", okArgs);
        const auto namedFolder = tempRoot.getChildFile("a401-ok")
                                    .getChildFile("A4-01 Ok Template.kantustemplate");
        const bool okCheck = outside.status == "rejected"
                              && outside.errorCode == "rejected.bad_args"
                              && property(outside.readback, "path").toString() == "path"
                              && badName.status == "rejected"
                              && badName.errorCode == "rejected.bad_args"
                              && driveName.status == "rejected"
                              && driveName.errorCode == "rejected.bad_args"
                              && ! outsideFolder.exists()
                              && ok.status == "applied_verified"
                              && namedFolder.getChildFile("template.json").existsAsFile();

        check("A4-01 saveAsTemplate rejects paths outside the allowed roots and traversal names",
              okCheck);
    }

    // A4-02. newFromTemplate writes outside the undo history and is rejected in a batch.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        createTrack(service, "audio", "A4-02 Keep");
        const int tracksBefore = trackCount(testSession.getEdit());

        auto args = makeObject();
        setProp(args, "template", "songwriter");

        auto op = makeObject();
        setProp(op, "op", "kantus.project.newFromTemplate");
        setProp(op, "args", args);
        juce::Array<juce::var> ops;
        ops.add(op);
        auto batchArgs = makeObject();
        setProp(batchArgs, "ops", juce::var(ops));
        const auto inBatch = service.execute("batch.apply", batchArgs);

        bool metadataOk = false;

        for (const auto& spec : CommandService::specs())
            if (spec.id == "kantus.project.newFromTemplate")
                metadataOk = ! spec.undoable && spec.safetyClass == "destructive";

        const bool batchUntouched = trackCount(testSession.getEdit()) == tracksBefore;

        // Lead's decision: opening a template replaces the project, so it needs confirm.
        const auto unconfirmed = service.execute("kantus.project.newFromTemplate", args);
        check("A4-02 newFromTemplate without confirm is rejected and leaves the project untouched",
              unconfirmed.status == "needs_confirmation" && trackCount(testSession.getEdit()) == tracksBefore);

        check("A4-02 newFromTemplate cannot run inside batch.apply and leaves the project untouched",
              metadataOk
                  && inBatch.status == "rejected"
                  && inBatch.errorCode == "rejected.batch_op_not_undoable"
                  && batchUntouched);
    }

    // A4-03. Analysis ranges have a finite cap and huge endBeat is rejected quickly.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        auto args = makeObject();
        setProp(args, "startBeat", 0.0);
        setProp(args, "endBeat", 1.0e12);
        const auto started = juce::Time::getMillisecondCounterHiRes();
        const auto huge = service.execute("analysis.measureEdit", args);
        const auto elapsed = juce::Time::getMillisecondCounterHiRes() - started;

        auto longArgs = makeObject();
        setProp(longArgs, "startBeat", 0.0);
        setProp(longArgs, "endBeat", 2000.0);
        const auto tooLong = service.execute("analysis.measureEdit", longArgs);

        auto evidenceArgs = makeObject();
        setProp(evidenceArgs, "startBeat", 0.0);
        setProp(evidenceArgs, "endBeat", 2000.0);
        setProp(evidenceArgs, "outputFolder", tempRoot.getChildFile("a403-evidence").getFullPathName());
        const auto evidence = service.execute("analysis.renderEvidence", evidenceArgs);

        const bool ok = huge.status == "rejected"
                        && huge.errorCode == "rejected.bad_args"
                        && elapsed < 1000.0
                        && tooLong.status == "rejected"
                        && tooLong.errorCode == "rejected.bad_args"
                        && tooLong.errorMessage.contains("endBeat")
                        && evidence.status == "rejected"
                        && evidence.errorCode == "rejected.bad_args";

        check("A4-03 analysis.measureEdit and renderEvidence reject huge or overlong ranges quickly",
              ok);
    }

    // A4-04. Async tempo analysis captures the clip's source on the message thread and
    // re-resolves the clip by id before applying, so a deleted clip fails cleanly.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto wavFile = tempRoot.getChildFile("a404-clicks.wav");
        const bool wavOk = writeClickWav(wavFile, 6.0);
        const auto trackId = createTrack(service, "audio", "A4-04 Audio");
        auto clipArgs = makeObject();
        setProp(clipArgs, "trackId", trackId);
        setProp(clipArgs, "file", wavFile.getFullPathName());
        setProp(clipArgs, "startBeat", 0.0);
        const auto clipResult = service.execute("clip.createAudio", clipArgs);
        const auto clipId = property(clipResult.readback, "clipId").toString();

        auto analyzeArgs = makeObject();
        setProp(analyzeArgs, "clipId", clipId);
        setProp(analyzeArgs, "async", true);
        const auto started = service.execute("kantus.tempo.analyze", analyzeArgs);
        const auto jobId = property(started.readback, "jobId").toString();

        auto deleteArgs = makeObject();
        setProp(deleteArgs, "clipId", clipId);
        const auto removed = jobId.isNotEmpty()
                                 ? service.execute("clip.delete", deleteArgs, {}, std::nullopt, false, true)
                                 : CommandResult {};

        juce::var finalReadback;
        const bool finished = jobId.isNotEmpty()
                              && waitForJob(service, jobId, finalReadback, 30000);
        const auto state = property(finalReadback, "state").toString();
        const auto error = property(finalReadback, "error").toString();

        check("A4-04 async tempo analyze of a deleted clip fails cleanly without crashing",
              wavOk && clipId.isNotEmpty() && started.status == "applied"
                  && removed.status == "applied_verified" && finished
                  && state == "failed"
                  && error.containsIgnoreCase("The clip was deleted."));
    }

    // A4-05. Async measureEdit renders a copied Edit so editing the live project on the
    // message thread while it runs is safe.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto trackId = createTrack(service, "midi", "A4-05 Track");
        const auto clipId = createMidiClip(service, trackId, "A4-05 Clip");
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
        service.execute("midi.addNotes", noteArgs);

        auto args = makeObject();
        setProp(args, "async", true);
        setProp(args, "includeTracks", true);
        const auto started = service.execute("analysis.measureEdit", args);
        const auto jobId = property(started.readback, "jobId").toString();

        auto* messageManager = juce::MessageManager::getInstance();
        juce::var finalReadback;
        bool finished = false;

        for (int i = 0; i < 800 && jobId.isNotEmpty(); ++i) {
            if (i % 4 == 0) {
                const auto tempTrack = createTrack(service, "audio", "A4-05 Temp");

                if (tempTrack.isNotEmpty()) {
                    auto del = makeObject();
                    setProp(del, "trackId", tempTrack);
                    service.execute("track.delete", del, {}, std::nullopt, false, true);
                }
            }

            auto statusArgs = makeObject();
            setProp(statusArgs, "jobId", jobId);
            const auto status = service.execute("render.status", statusArgs);

            if (status.status == "runtime") {
                const auto state = property(status.readback, "state").toString();

                if (state != "running") {
                    finalReadback = status.readback;
                    finished = true;
                    break;
                }
            }

            if (messageManager != nullptr)
                messageManager->runDispatchLoopUntil(10);
        }

        if (messageManager != nullptr)
            messageManager->runDispatchLoopUntil(5);

        const auto state = property(finalReadback, "state").toString();
        const auto result = property(finalReadback, "result");
        const bool ok = jobId.isNotEmpty() && finished && state == "succeeded"
                        && result.isObject();

        check("A4-05 async measureEdit completes while the live edit gains and loses tracks", ok);
    }

    // A4-06. Compose progression caps beatsPerChord, progression length and generated notes.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto trackId = createTrack(service, "midi", "A4-06 Track");

        auto args = makeObject();
        setProp(args, "trackId", trackId);
        setProp(args, "startBeat", 0.0);
        setProp(args, "key", "C");
        juce::Array<juce::var> progression;
        progression.add("I");
        progression.add("V");
        setProp(args, "progression", juce::var(progression));
        setProp(args, "perform", "arp");
        setProp(args, "beatsPerChord", 1.0e9);

        const auto started = juce::Time::getMillisecondCounterHiRes();
        const auto huge = service.execute("compose.progression", args);
        const auto elapsed = juce::Time::getMillisecondCounterHiRes() - started;

        auto longArgs = makeObject();
        setProp(longArgs, "trackId", trackId);
        setProp(longArgs, "startBeat", 0.0);
        setProp(longArgs, "key", "C");
        juce::Array<juce::var> many;
        for (int i = 0; i < 65; ++i)
            many.add("I");
        setProp(longArgs, "progression", juce::var(many));
        setProp(longArgs, "perform", "block");
        const auto tooMany = service.execute("compose.progression", longArgs);

        auto capArgs = makeObject();
        setProp(capArgs, "key", "C");
        juce::Array<juce::var> capChords;
        for (int i = 0; i < 64; ++i)
            capChords.add("I");
        setProp(capArgs, "progression", juce::var(capChords));
        setProp(capArgs, "perform", "arp");
        setProp(capArgs, "beatsPerChord", 64.0);
        const auto capped = ComposeEngine::generate("progression", capArgs);

        const bool ok = huge.status == "rejected"
                        && huge.errorCode == "rejected.bad_args"
                        && elapsed < 1000.0
                        && tooMany.status == "rejected"
                        && tooMany.errorCode == "rejected.bad_args"
                        && capped.notes.empty()
                        && capped.error.isNotEmpty();

        check("A4-06 compose.progression rejects huge beatsPerChord and overlong progressions quickly",
              ok);
    }

    // A4-07. A batch with more than 500 ops is rejected before any op runs.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const int tracksBefore = trackCount(testSession.getEdit());
        const int undoBefore = undoDepthOf(testSession);

        juce::Array<juce::var> ops;

        for (int i = 0; i < 501; ++i) {
            auto op = makeObject();
            setProp(op, "op", "track.create");
            auto args = makeObject();
            setProp(args, "name", "A4-07 Track");
            setProp(args, "kind", "audio");
            setProp(op, "args", args);
            ops.add(op);
        }

        auto batchArgs = makeObject();
        setProp(batchArgs, "ops", juce::var(ops));
        const auto result = service.execute("batch.apply", batchArgs);

        const bool ok = result.status == "rejected"
                        && result.errorCode == "rejected.bad_args"
                        && result.errorMessage.contains("at most 500")
                        && trackCount(testSession.getEdit()) == tracksBefore
                        && undoDepthOf(testSession) == undoBefore;

        check("A4-07 batch.apply rejects 501 ops before creating any track", ok);
    }

    // A4-09. An array passed as args is not accepted as an object.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        juce::Array<juce::var> empty;
        const auto result = service.execute("history.redo", juce::var(empty));
        const auto redone = testSession.getEdit().getUndoManager().getRedoDescriptions().size();
        juce::ignoreUnused(redone);

        const bool ok = result.status == "rejected"
                        && result.errorCode == "rejected.bad_args"
                        && result.errorMessage.contains("JSON object");

        check("A4-09 a JSON array passed as args is rejected as bad_args", ok);
    }

    // A4-10. A plugin inserted on a submix stack can be bypassed, listed and removed.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto trackId = createTrack(service, "audio", "A4-10 Child");

        auto stackArgs = makeObject();
        juce::Array<juce::var> ids;
        ids.add(trackId);
        setProp(stackArgs, "trackIds", juce::var(ids));
        setProp(stackArgs, "kind", "audioSumming");
        setProp(stackArgs, "name", "A4-10 Stack");
        const auto stack = service.execute("kantus.track.stack.create", stackArgs);
        const auto stackId = property(stack.readback, "stackId").toString();

        auto insertArgs = makeObject();
        setProp(insertArgs, "trackId", stackId);
        setProp(insertArgs, "type", "builtin");
        setProp(insertArgs, "xmlTypeName", "kantusChannelEq");
        const auto inserted = service.execute("plugin.insert", insertArgs);
        const auto pluginId = property(inserted.readback, "pluginId").toString();

        auto bypassArgs = makeObject();
        setProp(bypassArgs, "pluginId", pluginId);
        setProp(bypassArgs, "enabled", false);
        const auto bypass = service.execute("plugin.bypass", bypassArgs);

        auto listArgs = makeObject();
        setProp(listArgs, "pluginId", pluginId);
        const auto listed = service.execute("plugin.listParams", listArgs);

        auto removeArgs = makeObject();
        setProp(removeArgs, "pluginId", pluginId);
        const auto removed = service.execute("plugin.remove", removeArgs, {}, std::nullopt,
                                             false, true);

        const bool ok = stackId.isNotEmpty() && inserted.status == "applied_verified"
                        && pluginId.isNotEmpty()
                        && bypass.status == "applied_verified"
                        && static_cast<bool>(property(bypass.readback, "bypassed"))
                        && listed.status == "applied"
                        && property(listed.readback, "pluginId").toString() == pluginId
                        && removed.status == "applied_verified"
                        && static_cast<bool>(property(removed.readback, "removed"));

        check("A4-10 a plugin on a submix stack can be bypassed, listed and removed"
                  + (ok ? juce::String()
                        : " (stack=" + stack.status + "/" + stack.errorCode
                              + " insert=" + inserted.status + "/" + inserted.errorCode
                              + " bypass=" + bypass.status + "/" + bypass.errorCode
                              + " list=" + listed.status + "/" + listed.errorCode
                              + " remove=" + removed.status + "/" + removed.errorCode + ")"),
              ok);
    }

    // A4-11. chord.detect accepts actor and audio.extractTempoAndChords accepts syncInstrumentLoad.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto trackId = createTrack(service, "midi", "A4-11 Track");
        const auto clipId = createMidiClip(service, trackId, "A4-11 Clip");

        juce::Array<juce::var> notes;

        for (const int pitch : { 60, 64, 67 }) {
            auto note = makeObject();
            setProp(note, "pitch", pitch);
            setProp(note, "startBeat", 0.0);
            setProp(note, "lengthBeats", 2.0);
            setProp(note, "velocity", 100);
            notes.add(note);
        }

        auto noteArgs = makeObject();
        setProp(noteArgs, "clipId", clipId);
        setProp(noteArgs, "notes", juce::var(notes));
        service.execute("midi.addNotes", noteArgs);

        auto chordArgs = makeObject();
        setProp(chordArgs, "clipId", clipId);
        setProp(chordArgs, "source", "midi");
        setProp(chordArgs, "actor", "auris");
        setProp(chordArgs, "write", false);
        const auto chord = service.execute("kantus.chord.detect", chordArgs);

        auto extractArgs = makeObject();
        setProp(extractArgs, "clipId", "00000000-0000-0000-0000-000000000000");
        setProp(extractArgs, "syncInstrumentLoad", true);
        setProp(extractArgs, "dryRun", true);
        const auto extract = service.execute("audio.extractTempoAndChords", extractArgs);

        const bool ok = chord.status == "applied"
                        && chord.errorCode.isEmpty()
                        && extract.status == "rejected"
                        && extract.errorCode == "rejected.not_found";

        check("A4-11 chord.detect accepts actor and extractTempoAndChords accepts syncInstrumentLoad",
              ok);
    }

    // A4-15. Finished background jobs are joined and removed after their status is read.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        bool allSucceeded = true;

        for (int i = 0; i < 4; ++i) {
            const auto started = service.startBackgroundJob(
                "night.shortJob", "label", false, []() -> CommandResult {
                    CommandResult result;
                    result.status = "applied";
                    auto readback = makeObject();
                    setProp(readback, "ok", true);
                    result.readback = readback;
                    return result;
                });
            const auto jobId = property(started.readback, "jobId").toString();

            if (jobId.isEmpty()) {
                allSucceeded = false;
                continue;
            }

            juce::var finalReadback;
            const bool finished = waitForJob(service, jobId, finalReadback, 10000);

            auto statusArgs = makeObject();
            setProp(statusArgs, "jobId", jobId);
            const auto again = service.execute("render.status", statusArgs);

            if (! finished
                || property(finalReadback, "state").toString() != "succeeded"
                || again.status != "rejected")
                allSucceeded = false;
        }

        const bool ok = allSucceeded
                        && service.backgroundJobCountForTest() == 0
                        && service.unjoinedBackgroundThreadsForTest() == 0;

        check("A4-15 finished background jobs are joined and removed after their status is read",
              ok);
    }

    // A4-16. Non-finite numbers are rejected by schema validation.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto trackId = createTrack(service, "midi", "A4-16 Track");

        auto args = makeObject();
        setProp(args, "trackId", trackId);
        setProp(args, "startBeat", std::numeric_limits<double>::infinity());
        setProp(args, "lengthBeats", 1.0);
        const auto result = service.execute("clip.createMidi", args);

        auto markerArgs = makeObject();
        setProp(markerArgs, "name", "A4-16 Marker");
        setProp(markerArgs, "position", [] {
            auto position = makeObject();
            setProp(position, "beat", 0.0);
            return position;
        }());
        const auto marker = service.execute("marker.add", markerArgs);
        const int markerId = static_cast<int>(property(marker.readback, "markerId"));

        auto resizeArgs = makeObject();
        setProp(resizeArgs, "markerId", markerId);
        setProp(resizeArgs, "lengthBeats", std::numeric_limits<double>::infinity());
        const auto resize = service.execute("marker.resize", resizeArgs);

        const bool ok = result.status == "rejected"
                        && result.errorCode == "rejected.bad_args"
                        && result.errorMessage.contains("finite number")
                        && resize.status == "rejected"
                        && resize.errorCode == "rejected.bad_args"
                        && resize.errorMessage.contains("finite number");

        check("A4-16 non-finite numbers are rejected as bad_args", ok);
    }

    // A4-17. File-taking commands reject non-audio files, non-JSON compareTo and
    // folders without template.json.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const juce::String exePath = "C:\\Windows\\System32\\cmd.exe";

        auto midiArgs = makeObject();
        setProp(midiArgs, "filePath", exePath);
        const auto midi = service.execute("audio.toMidi", midiArgs);

        auto measureArgs = makeObject();
        setProp(measureArgs, "file", exePath);
        const auto measure = service.execute("analysis.measure", measureArgs);

        auto evidenceArgs = makeObject();
        setProp(evidenceArgs, "startBeat", 0.0);
        setProp(evidenceArgs, "endBeat", 1.0);
        setProp(evidenceArgs, "compareTo", exePath);
        setProp(evidenceArgs, "outputFolder", tempRoot.getChildFile("a417-evidence").getFullPathName());
        const auto evidence = service.execute("analysis.renderEvidence", evidenceArgs);

        const auto emptyFolder = tempRoot.getChildFile("a417-not-template");
        emptyFolder.createDirectory();
        auto templateArgs = makeObject();
        setProp(templateArgs, "path", emptyFolder.getFullPathName());
        const auto templ = service.execute("kantus.project.newFromTemplate", templateArgs,
                                           {}, std::nullopt, false, true);

        const bool ok = midi.status == "rejected"
                        && midi.errorCode == "rejected.bad_args"
                        && property(midi.readback, "path").toString() == "filePath"
                        && measure.status == "rejected"
                        && measure.errorCode == "rejected.bad_args"
                        && evidence.status == "rejected"
                        && evidence.errorCode == "rejected.bad_args"
                        && templ.status == "rejected"
                        && templ.errorCode == "rejected.bad_args";

        check("A4-17 file-taking commands reject non-audio, non-JSON and non-template paths with bad_args",
              ok);
    }

    // A4-18. render.export caps the range and render.cancel ends a long export as cancelled,
    // deleting its partial file.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto trackId = createTrack(service, "midi", "A4-18 Track");
        createMidiClip(service, trackId, "A4-18 Clip");

        auto hugeArgs = makeObject();
        setProp(hugeArgs, "range", "selection");
        setProp(hugeArgs, "format", "wav");
        setProp(hugeArgs, "bitDepth", 16);
        setProp(hugeArgs, "path", tempRoot.getChildFile("a418-huge.wav").getFullPathName());
        setProp(hugeArgs, "startSeconds", 0.0);
        setProp(hugeArgs, "endSeconds", 1.0e12);
        const auto huge = service.execute("render.export", hugeArgs);

        const auto outputFile = tempRoot.getChildFile("a418-cancel.wav");
        auto renderArgs = makeObject();
        setProp(renderArgs, "range", "selection");
        setProp(renderArgs, "format", "wav");
        setProp(renderArgs, "bitDepth", 24);
        setProp(renderArgs, "sampleRate", 192000.0);
        setProp(renderArgs, "path", outputFile.getFullPathName());
        setProp(renderArgs, "startSeconds", 0.0);
        setProp(renderArgs, "endSeconds", 60.0);
        const auto started = service.execute("render.export", renderArgs);
        const auto jobId = property(started.readback, "jobId").toString();

        auto cancelArgs = makeObject();
        setProp(cancelArgs, "jobId", jobId);
        const auto cancelled = jobId.isNotEmpty()
                                   ? service.execute("render.cancel", cancelArgs)
                                   : CommandResult {};

        juce::var finalReadback;
        const bool finished = jobId.isNotEmpty()
                              && waitForJob(service, jobId, finalReadback, 30000);
        const auto state = property(finalReadback, "state").toString();

        const bool ok = huge.status == "rejected"
                        && huge.errorCode == "rejected.bad_args"
                        && started.status == "applied"
                        && cancelled.status == "applied"
                        && finished
                        && state == "cancelled"
                        && ! outputFile.existsAsFile();

        check("A4-18 render.export rejects a huge range and render.cancel cancels and removes the partial file",
              ok);
    }

    // A4-19. A read-only chord.detect leaves the document revision unchanged.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto trackId = createTrack(service, "midi", "A4-19 Track");
        const auto clipId = createMidiClip(service, trackId, "A4-19 Clip");
        auto note = makeObject();
        setProp(note, "pitch", 60);
        setProp(note, "startBeat", 0.0);
        setProp(note, "lengthBeats", 2.0);
        setProp(note, "velocity", 100);
        juce::Array<juce::var> notes;
        notes.add(note);
        auto noteArgs = makeObject();
        setProp(noteArgs, "clipId", clipId);
        setProp(noteArgs, "notes", juce::var(notes));
        service.execute("midi.addNotes", noteArgs);

        const auto revisionBefore = service.getRevision();
        auto args = makeObject();
        setProp(args, "clipId", clipId);
        const auto result = service.execute("kantus.chord.detect", args);

        const bool ok = result.status == "applied"
                        && result.revision == revisionBefore
                        && service.getRevision() == revisionBefore;

        check("A4-19 chord.detect with write false leaves the document revision unchanged", ok);
    }

    // A4-20. clip.createMidi start and marker.add position accept beat 0 and fractional beats.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        const auto trackId = createTrack(service, "midi", "A4-20 Track");
        bool ok = true;

        for (const double beat : { 0.0, 1.5 }) {
            auto clipArgs = makeObject();
            setProp(clipArgs, "trackId", trackId);
            auto start = makeObject();
            setProp(start, "beat", beat);
            setProp(clipArgs, "start", start);
            setProp(clipArgs, "lengthBars", 1);
            const auto clip = service.execute("clip.createMidi", clipArgs);

            auto markerArgs = makeObject();
            setProp(markerArgs, "name", "A4-20 Marker");
            auto position = makeObject();
            setProp(position, "beat", beat);
            setProp(markerArgs, "position", position);
            const auto marker = service.execute("marker.add", markerArgs);

            ok = ok && clip.status == "applied_verified"
                 && marker.status == "applied_verified";
        }

        check("A4-20 clip.createMidi start and marker.add position accept beat 0 and fractional beats",
              ok);
    }

    // A3-05. render.export refuses while the transport is recording.
    {
        AudioSession testSession(false);
        CommandService service(testSession);
        createTrack(service, "midi", "A3-05 Track");
        auto& transport = testSession.getEdit().getTransport();
        transport.stop(false, false);
        transport.record(false, true);
        const bool wasRecording = transport.isRecording();

        auto args = makeObject();
        setProp(args, "range", "selection");
        setProp(args, "format", "wav");
        setProp(args, "bitDepth", 16);
        setProp(args, "path", tempRoot.getChildFile("a305-blocked.wav").getFullPathName());
        setProp(args, "startSeconds", 0.0);
        setProp(args, "endSeconds", 1.0);
        const auto result = service.execute("render.export", args);

        transport.stop(false, false);
        transport.freePlaybackContext();

        const bool ok = wasRecording
                        && result.status == "rejected"
                        && result.errorCode == "rejected.busy"
                        && result.errorMessage == "Stop recording before you export.";

        check("A3-05 render.export refuses while the transport is recording", ok);
    }

    juce::ignoreUnused(session);
    tempRoot.deleteRecursively();
    // Lead follow-ups (MCP end-to-end run, 2026-12-17).
    {
        AudioSession testSession(false);
        CommandService service(testSession);

        auto bpmOnly = makeObject();
        setProp(bpmOnly, "bpm", 96.0);
        const auto set = service.execute("tempo.set", bpmOnly);
        const double firstBpm = testSession.getEdit().tempoSequence.getTempo(0) != nullptr
                                    ? testSession.getEdit().tempoSequence.getTempo(0)->getBpm()
                                    : 0.0;
        check("Lead tempo.set with only a bpm sets the song's first tempo",
              set.status.startsWith("applied") && std::abs(firstBpm - 96.0) < 1.0e-6);

        auto noPosition = makeObject();
        setProp(noPosition, "bpm", 100.0);
        setProp(noPosition, "curve", 0.0);
        auto removeArgs = makeObject();
        const auto removed = service.execute("tempo.remove", removeArgs);
        check("Lead a failed argument form names the alternatives",
              removed.status == "rejected" && removed.errorMessage.contains("give one of:"));

        bool listed = false;
        for (const auto& spec : CommandService::specs())
            listed = listed || spec.id == "render.cancel";
        check("Lead render.cancel is a published command", listed);
    }
}

} // namespace kantus::tests
