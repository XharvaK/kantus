#include "tests/AuditLowSelfTests.h"

#include "dsp/QuickSamplerPlugin.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "engine/TempoMapController.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <cmath>
#include <memory>
#include <optional>

namespace kantus::tests {

namespace {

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

// Writes a short mono 440 Hz tone as a 16-bit WAV file.
bool writeToneWav(const juce::File& file, double seconds)
{
    constexpr double sampleRate = 44100.0;

    file.deleteFile();
    auto output = file.createOutputStream();
    if (output == nullptr || !output->openedOk())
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

    const int numSamples = static_cast<int>(seconds * sampleRate);
    juce::AudioBuffer<float> buffer(1, numSamples);

    for (int i = 0; i < numSamples; ++i)
    {
        const double phase = 2.0 * juce::MathConstants<double>::pi * 440.0 * static_cast<double>(i) / sampleRate;
        buffer.setSample(0, i, static_cast<float>(0.5 * std::sin(phase)));
    }

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

te::AudioTrack* firstAudioTrack(te::Edit& edit)
{
    auto tracks = te::getAudioTracks(edit);
    return tracks.isEmpty() ? nullptr : tracks.getFirst();
}

QuickSamplerPlugin* findSampler(te::Track& track)
{
    for (auto* plugin : track.pluginList) {
        if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin))
            return sampler;
    }

    return nullptr;
}

// Adds a MIDI track through the agent command path and returns its id, empty on failure.
juce::String createTrack(CommandService& service, const juce::String& name)
{
    auto args = makeObject();
    setProp(args, "name", name);
    setProp(args, "kind", "midi");
    const auto result = service.execute("track.create", args);
    return property(result.readback, "trackId").toString();
}

juce::String trackName(te::Edit& edit, const juce::String& trackId)
{
    if (auto* track = te::findTrackForID(edit, te::EditItemID::fromString(trackId)))
        return track->getName();

    return {};
}

te::Track* findTrack(te::Edit& edit, const juce::String& trackId)
{
    return te::findTrackForID(edit, te::EditItemID::fromString(trackId));
}

void deleteTrack(CommandService& service, const juce::String& trackId)
{
    if (trackId.isEmpty())
        return;

    auto args = makeObject();
    setProp(args, "trackId", trackId);
    service.execute("track.delete", args, {}, std::nullopt, false, true);
}

// A Quick Sampler sample is copied into the bundle, stored as a relative path and loads again
// from that path after the project is reopened.
void testQuickSamplerBundling(AudioSession& session, const juce::File& tempDir, const CheckFn& check)
{
    const juce::File sourceWav = tempDir.getChildFile("AuditSampler.wav");
    const bool wavOk = writeToneWav(sourceWav, 0.25);

    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    ProjectController pc(session.getEngine(), *edit);

    QuickSamplerPlugin* sampler = nullptr;
    if (auto* track = firstAudioTrack(*edit)) {
        auto plugin = track->pluginList.insertPlugin(QuickSamplerPlugin::create(), -1);
        if (plugin != nullptr)
            sampler = dynamic_cast<QuickSamplerPlugin*>(plugin.get());
    }

    const bool loadedOk = sampler != nullptr && wavOk && sampler->loadSampleFile(sourceWav);
    const juce::File bundleDir = tempDir.getChildFile("Bundle");
    const bool saved = loadedOk && pc.saveProjectBundle(bundleDir);

    const juce::File audioDir = bundleDir.getChildFile("Audio");
    const juce::String stored = sampler != nullptr ? sampler->getSamplePath() : juce::String();
    const juce::File bundled = bundleDir.getChildFile(stored);
    const bool bundledFile = saved && stored.isNotEmpty() && bundled.existsAsFile() && bundled.isAChildOf(audioDir);

    check("Audit L1 Quick Sampler sample is bundled with the project", bundledFile);
    check("Audit L1 Quick Sampler stored path is relative after the bundle save",
          stored.isNotEmpty() && ! juce::File::isAbsolutePath(stored));

    // The relative path resolves against the project file, and the sample loads from it.
    const juce::File projectFile = bundleDir.getChildFile("project.tracktionedit");
    auto probe = te::Edit::createSingleTrackEdit(session.getEngine());
    probe->editFileRetriever = [projectFile] { return projectFile; };

    check("Audit L1 relative sample path resolves against the project",
          QuickSamplerPlugin::resolveSamplePath(*probe, stored) == bundled && bundledFile);
    check("Audit L1 absolute sample path resolves unchanged",
          QuickSamplerPlugin::resolveSamplePath(*probe, sourceWav.getFullPathName()) == sourceWav);

    std::unique_ptr<te::Edit> loaded;
    if (saved)
        loaded = pc.loadProjectBundle(bundleDir);

    QuickSamplerPlugin* reloaded = nullptr;
    if (loaded != nullptr) {
        if (auto* track = firstAudioTrack(*loaded))
            reloaded = findSampler(*track);
    }

    // A persisted sample decodes off the message thread (D-12): let it land before reading.
    if (reloaded != nullptr)
        reloaded->waitForPendingLoadForTest();

    check("Audit L1 bundled Quick Sampler sample loads from the relative path",
          reloaded != nullptr && reloaded->hasSample() && ! reloaded->isSampleMissing());
}

// The saved project records the format version on its root Edit element.
void testFormatVersion(AudioSession& session, const juce::File& tempDir, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    ProjectController pc(session.getEngine(), *edit);

    const juce::File bundleDir = tempDir.getChildFile("VersionBundle");
    const bool saved = pc.saveProjectBundle(bundleDir);

    std::unique_ptr<juce::XmlElement> xml;
    if (saved)
        xml = juce::XmlDocument::parse(bundleDir.getChildFile("project.tracktionedit"));

    check("Audit L6 saved project carries the format version",
          xml != nullptr && xml->getIntAttribute("kantusFormatVersion", -1) == 1);
}

// Stop while already stopped keeps the playhead for agents, and returnToStart still rewinds.
void testStopPolicy(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& transport = edit.getTransport();
    CommandService service(session);

    // stop(false) leaves a stopped transport where it is, so the test starts from a stopped state.
    session.stop(false);
    const auto beat8 = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));

    transport.setPosition(beat8);
    const auto before = transport.getPosition();
    const auto stopped = service.execute("transport.stop", makeObject());

    check("Audit L2 agent stop leaves the playhead when already stopped",
          stopped.errorCode.isEmpty()
              && ! transport.isPlaying()
              && juce::approximatelyEqual(transport.getPosition().inSeconds(), before.inSeconds()));

    transport.setPosition(beat8);
    auto rewindArgs = makeObject();
    setProp(rewindArgs, "returnToStart", true);
    const auto rewound = service.execute("transport.stop", rewindArgs);

    check("Audit L2 returnToStart rewinds",
          rewound.errorCode.isEmpty() && juce::approximatelyEqual(transport.getPosition().inSeconds(), 0.0));
}

// history.undo only steps back over the agent's own steps. A human step stops it, and force
// keeps the old behaviour.
void testAgentUndo(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    CommandService service(session);

    // The agent's own step is undone.
    const auto ownTrack = createTrack(service, "Audit L7 Own A");
    {
        auto args = makeObject();
        setProp(args, "trackId", ownTrack);
        setProp(args, "name", "Audit L7 Own B");
        service.execute("track.rename", args);
    }

    const auto undoOwn = service.execute("history.undo", makeObject());
    check("Audit L7 agent undo reverts its own step",
          undoOwn.errorCode.isEmpty() && trackName(edit, ownTrack) == "Audit L7 Own A");

    // A human step on top of the agent's step is refused, then force undoes it.
    const auto guardTrack = createTrack(service, "Audit L7 Guard A");
    {
        auto args = makeObject();
        setProp(args, "trackId", guardTrack);
        setProp(args, "name", "Audit L7 Guard Agent");
        service.execute("track.rename", args);
    }

    // Steps are named by label and start time in ms, and both renames are labelled "Rename Track",
    // so the human step starts a few ms later, as any real human action would.
    juce::Thread::sleep(5);

    if (auto* track = findTrack(edit, guardTrack))
        session.getProjectController().renameTrack(*track, "Audit L7 Guard Human");

    const auto refused = service.execute("history.undo", makeObject());
    check("Audit L7 agent undo refuses a human step",
          refused.status == "rejected"
              && refused.errorCode == "rejected.unsafe"
              && trackName(edit, guardTrack) == "Audit L7 Guard Human");

    auto forceArgs = makeObject();
    setProp(forceArgs, "force", true);
    const auto forced = service.execute("history.undo", forceArgs);
    check("Audit L7 agent undo refuses a human step: force true undoes it",
          forced.errorCode.isEmpty() && trackName(edit, guardTrack) == "Audit L7 Guard Agent");

    deleteTrack(service, ownTrack);
    deleteTrack(service, guardTrack);
}

// At the undo history limit the depth stops growing, so the agent's older steps must still be
// recognised once newer steps push the oldest ones out.
void testAgentUndoAtHistoryLimit(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    CommandService service(session);
    const auto trackId = createTrack(service, "Audit L7 Limit 0");

    SessionSafety::applyUndoHistoryLimit(edit, 3);

    for (int i = 1; i <= 4; ++i) {
        auto args = makeObject();
        setProp(args, "trackId", trackId);
        setProp(args, "name", "Audit L7 Limit " + juce::String(i));
        service.execute("track.rename", args);
    }

    auto undoArgs = makeObject();
    setProp(undoArgs, "steps", 2);
    const auto undone = service.execute("history.undo", undoArgs);

    check("Audit L7 agent undo steps back over its own steps at the history limit",
          undone.errorCode.isEmpty()
              && static_cast<int>(property(undone.readback, "undone")) == 2
              && trackName(edit, trackId) == "Audit L7 Limit 2");

    SessionSafety::applyUndoHistoryLimit(edit);
    deleteTrack(service, trackId);
}

// history.undo and batch rollback go through the ProjectController so the automatable volume and
// pan parameters are re-projected from the restored track state.
void testHistoryUndoParameterSync(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    CommandService service(session);

    const auto trackId = createTrack(service, "Audit32 4.5 Sync");
    auto* track = dynamic_cast<te::AudioTrack*>(findTrack(edit, trackId));
    auto* vol = track != nullptr ? track->getVolumePlugin() : nullptr;

    check("Audit32 4.5 the sync track has a volume plugin", track != nullptr && vol != nullptr);
    if (track == nullptr || vol == nullptr)
        return;

    auto setArgs = makeObject();
    setProp(setArgs, "trackId", trackId);
    setProp(setArgs, "volumeDb", -12.0);
    const float defaultValue = vol->volParam->getCurrentValue();
    const auto setResult = service.execute("mixer.set", setArgs);
    const float setValue = vol->volParam->getCurrentValue();

    const auto undone = service.execute("history.undo", makeObject());
    const float stateAfterUndo = vol->volume.get();
    const float paramAfterUndo = vol->volParam->getCurrentValue();

    check("Audit32 4.5 history.undo re-projects the volume parameter from the restored state"
              + (undone.errorCode.isEmpty() && std::abs(stateAfterUndo - defaultValue) < 0.001f
                         && std::abs(paramAfterUndo - stateAfterUndo) < 0.001f
                         && std::abs(setValue - stateAfterUndo) > 0.001f
                     ? juce::String()
                     : juce::String(" status=") + setResult.status
                           + " undoCode=" + undone.errorCode
                           + " default=" + juce::String(defaultValue, 4)
                           + " set=" + juce::String(setValue, 4)
                           + " state=" + juce::String(stateAfterUndo, 4)
                           + " param=" + juce::String(paramAfterUndo, 4)),
          setResult.status != "rejected" && undone.errorCode.isEmpty()
              && std::abs(stateAfterUndo - defaultValue) < 0.001f
              && std::abs(paramAfterUndo - stateAfterUndo) < 0.001f
              && std::abs(setValue - stateAfterUndo) > 0.001f);

    // The master is a channel with a fader and nothing else.
    {
        auto master = edit.getMasterVolumePlugin();
        const float before = master->getVolumeDb();
        auto args = makeObject();
        setProp(args, "trackId", "master");
        setProp(args, "volumeDb", -7.5);
        const auto moved = service.execute("mixer.set", args);
        const float after = master->getVolumeDb();
        const auto back = service.execute("history.undo", makeObject());
        const float again = master->getVolumeDb();
        setProp(args, "pan", 0.5);
        const auto refused = service.execute("mixer.set", args);
        check("Audit32 4.5 mixer.set moves the master's fader, one Undo brings it back, and it has no pan",
              moved.status == "applied_verified" && std::abs(after + 7.5f) < 0.05f && back.errorCode.isEmpty()
                  && std::abs(again - before) < 0.01f && refused.status == "rejected" && std::abs(master->getVolumeDb() - before) < 0.01f);
    }

    // A failed batch rollback must leave the same projection behind.
    auto batch = makeObject();
    juce::Array<juce::var> ops;

    auto setStep = makeObject();
    setProp(setStep, "op", "mixer.set");
    auto setStepArgs = makeObject();
    setProp(setStepArgs, "trackId", trackId);
    setProp(setStepArgs, "volumeDb", -30.0);
    setProp(setStep, "args", setStepArgs);
    ops.add(setStep);

    auto badStep = makeObject();
    setProp(badStep, "op", "track.rename");
    auto badStepArgs = makeObject();
    setProp(badStepArgs, "trackId", trackId);
    setProp(badStep, "args", badStepArgs);
    ops.add(badStep);

    setProp(batch, "ops", ops);
    const auto batchResult = service.execute("batch.apply", batch);
    const float stateAfterBatch = vol->volume.get();
    const float paramAfterBatch = vol->volParam->getCurrentValue();

    check("Audit32 4.5 batch rollback re-projects the volume parameter"
              + (batchResult.status == "rejected"
                         && std::abs(stateAfterBatch - defaultValue) < 0.001f
                         && std::abs(paramAfterBatch - stateAfterBatch) < 0.001f
                     ? juce::String()
                     : juce::String(" status=") + batchResult.status
                           + " default=" + juce::String(defaultValue, 4)
                           + " state=" + juce::String(stateAfterBatch, 4)
                           + " param=" + juce::String(paramAfterBatch, 4)),
          batchResult.status == "rejected"
              && std::abs(stateAfterBatch - defaultValue) < 0.001f
              && std::abs(paramAfterBatch - stateAfterBatch) < 0.001f);

    deleteTrack(service, trackId);
}

// tempo.set with only bpm used to pass the default step curve, flattening a ramp.
void testTempoSetKeepsCurve(AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused(session);
    AudioSession tempoSession(false);
    auto& edit = tempoSession.getEdit();
    TempoMapController map(edit);

    const auto rampStart = map.setTempoAtIndex(0, 100.0, 0.0f);
    const auto rampEnd = map.setTempoAtBeat(8.0, 200.0);
    const double midBefore = map.getBpmAtBeat(4.0);

    CommandService service(tempoSession);
    auto args = makeObject();
    setProp(args, "index", 0);
    setProp(args, "bpm", 120.0);
    const auto result = service.execute("tempo.set", args);

    const double bpmAtZero = map.getBpmAtBeat(0.0);
    const double midAfter = map.getBpmAtBeat(4.0);

    // An explicit curve still wins and flattens the ramp.
    auto explicitArgs = makeObject();
    setProp(explicitArgs, "index", 0);
    setProp(explicitArgs, "bpm", 120.0);
    setProp(explicitArgs, "curve", static_cast<double>(TempoMapController::kStepCurve));
    const auto explicitResult = service.execute("tempo.set", explicitArgs);
    const double midExplicit = map.getBpmAtBeat(4.0);

    check("Audit32 4.7 tempo.set with only bpm keeps the ramp, and an explicit curve still wins"
              + (result.status == "applied_verified" && explicitResult.status == "applied_verified"
                         && rampStart.ok && rampEnd.ok
                         && std::abs(bpmAtZero - 120.0) < 0.5
                         && midBefore > 110.0 && midBefore < 190.0
                         && midAfter > 130.0 && midAfter < 200.0
                         && std::abs(midExplicit - 120.0) < 0.5
                     ? juce::String()
                     : juce::String(" bpm0=") + juce::String(bpmAtZero, 2)
                           + " midBefore=" + juce::String(midBefore, 2)
                           + " midAfter=" + juce::String(midAfter, 2)
                           + " midExplicit=" + juce::String(midExplicit, 2)),
          result.status == "applied_verified" && explicitResult.status == "applied_verified"
              && rampStart.ok && rampEnd.ok
              && std::abs(bpmAtZero - 120.0) < 0.5
              && midBefore > 110.0 && midBefore < 190.0
              && midAfter > 130.0 && midAfter < 200.0
              && std::abs(midExplicit - 120.0) < 0.5);
}

// Save As to a second folder: assets an earlier save stored relative to the first bundle are
// copied into the new bundle, even after the original files are gone.
void testSaveAsKeepsAssets(AudioSession& session, const juce::File& tempDir, const CheckFn& check)
{
    const juce::File clipWav = tempDir.getChildFile("AuditSaveAsClip.wav");
    const juce::File sampleWav = tempDir.getChildFile("AuditSaveAsSample.wav");
    const bool wavOk = writeToneWav(clipWav, 0.25) && writeToneWav(sampleWav, 0.25);

    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    ProjectController pc(session.getEngine(), *edit);

    te::Clip* clip = nullptr;
    QuickSamplerPlugin* sampler = nullptr;

    if (auto* track = firstAudioTrack(*edit); track != nullptr && wavOk) {
        clip = pc.importAudioFile(*track, clipWav, 0.0);

        if (auto plugin = track->pluginList.insertPlugin(QuickSamplerPlugin::create(), -1))
            sampler = dynamic_cast<QuickSamplerPlugin*>(plugin.get());
    }

    const bool ready = clip != nullptr && sampler != nullptr && sampler->loadSampleFile(sampleWav);
    const juce::File firstBundle = tempDir.getChildFile("SaveAsFirst");
    const juce::File secondBundle = tempDir.getChildFile("SaveAsSecond");
    const bool firstSaved = ready && pc.saveProjectBundle(firstBundle);

    // The originals are gone, so the second bundle can only be filled from the first one.
    clipWav.deleteFile();
    sampleWav.deleteFile();

    const bool secondSaved = firstSaved && pc.saveProjectBundle(secondBundle);

    bool clipOk = false;
    if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip); wave != nullptr && secondSaved) {
        const juce::File source = wave->getOriginalFile();
        clipOk = source.existsAsFile() && source.isAChildOf(secondBundle);
    }

    bool sampleOk = false;
    if (sampler != nullptr && secondSaved) {
        const juce::String stored = sampler->getSamplePath();
        const juce::File resolved = QuickSamplerPlugin::resolveSamplePath(*edit, stored);
        sampleOk = ! juce::File::isAbsolutePath(stored) && resolved.existsAsFile() && resolved.isAChildOf(secondBundle);
    }

    check("Audit L1 Save As copies clip audio stored relative to the first bundle", clipOk);
    check("Audit L1 Save As copies the Quick Sampler sample stored relative to the first bundle", sampleOk);
}

} // namespace

void runAuditLowSelfTests(AudioSession& session, const CheckFn& check)
{
    const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusAuditLow_" + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    testQuickSamplerBundling(session, tempDir, check);
    testFormatVersion(session, tempDir, check);
    testStopPolicy(session, check);
    testAgentUndo(session, check);
    testAgentUndoAtHistoryLimit(session, check);
    testHistoryUndoParameterSync(session, check);
    testTempoSetKeepsCurve(session, check);
    testSaveAsKeepsAssets(session, tempDir, check);

    tempDir.deleteRecursively();
}

} // namespace kantus::tests
