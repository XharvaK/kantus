#include "tests/WorkflowSelfTests.h"

#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/PatchLibrary.h"
#include "engine/ProjectController.h"
#include "engine/commands/CommandSchemaHelpers.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/MixerViewComponent.h"

#include <tracktion_engine/tracktion_engine.h>

#include <cmath>

namespace kantus::tests {

namespace {

namespace te = tracktion;

using commands::makeObject;
using commands::setProp;

/** A throwaway directory under the system temp folder, removed on scope exit. */
struct ScopedTempDir {
    explicit ScopedTempDir(const juce::String& label)
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("KantusWorkflowSelfTest_" + label + "_"
                                + juce::String(juce::Time::currentTimeMillis())))
    {
        dir.createDirectory();
    }

    ~ScopedTempDir() { dir.deleteRecursively(); }

    ScopedTempDir(const ScopedTempDir&) = delete;
    ScopedTempDir& operator=(const ScopedTempDir&) = delete;

    juce::File dir;
};

juce::var propertyOf(const juce::var& value, const char* name)
{
    if (auto* object = value.getDynamicObject())
        return object->getProperty(name);

    return {};
}

int countPluginsOfType(te::Edit& edit, const juce::String& xmlTypeName)
{
    int count = 0;

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;

        for (auto* plugin : track->pluginList)
            if (plugin != nullptr && plugin->getPluginType() == xmlTypeName)
                ++count;
    }

    return count;
}

void deleteAllUserTracks(ProjectController& controller, te::Edit& edit)
{
    const auto tracks = te::getAllTracks(edit);

    for (int i = tracks.size(); --i >= 0;)
        if (tracks[i] != nullptr && ! te::TrackList::isFixedTrack(tracks[i]->state))
            controller.deleteTrack(*tracks[i]);
}

/** A stereo 24-bit tone at 220 Hz, long enough for every stack render range. */
bool writeStackTone(const juce::File& file, double seconds, double frequency, double gain)
{
    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);

    if (! fileStream->openedOk())
        return false;

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(48000.0)
                                .withNumChannels(2)
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    const int samples = static_cast<int>(std::lround(seconds * 48000.0));
    juce::AudioBuffer<float> buffer(2, samples);

    for (int channel = 0; channel < 2; ++channel)
        for (int i = 0; i < samples; ++i)
            buffer.setSample(channel, i,
                             static_cast<float>(gain
                                                * std::sin(juce::MathConstants<double>::twoPi
                                                           * frequency * i / 48000.0)));

    return writer->writeFromAudioSampleBuffer(buffer, 0, samples);
}

/** Offline full-mix render peak in dBFS; -200 when the render produced no file. */
double renderPeakDb(te::Edit& edit, const juce::File& out, double startBeat, double endBeat)
{
    const te::TimeRange range(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat)),
                              edit.tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat)));

    if (! analysis::renderRangeToWav(edit, te::getAllTracks(edit), true, range, out))
        return -200.0;

    const auto measured = analysis::measureFile(out);
    return measured.ok ? measured.metrics.samplePeakDb : -200.0;
}

te::AudioTrack* findStackConductorForTest(te::Edit& edit)
{
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr
            && track->state.getProperty("kantusStackRole").toString() == "midiConductor")
            return track;

    return nullptr;
}

bool hasStackMidiDestinationForTest(te::Edit& edit,
                                    const te::AudioTrack& destination,
                                    te::EditItemID sourceId)
{
    const auto devices = edit.state.getChildWithName(te::IDs::INPUTDEVICES);

    for (auto device : devices) {
        if (! device.hasType(te::IDs::INPUTDEVICE))
            continue;

        if (te::EditItemID::fromVar(device[te::IDs::sourceTrack]) != sourceId)
            continue;

        for (auto target : device)
            if (target.hasType(te::IDs::INPUTDEVICEDESTINATION)
                && te::EditItemID::fromVar(target[te::IDs::targetID]) == destination.itemID)
                return static_cast<bool>(target.getProperty("kantusAlwaysMonitor", false));
    }

    return false;
}

struct TemplateCase {
    const char* id;
    const char* folderName;
    int trackCount;
    const char* pluginA;
    int countA;
    const char* pluginB;
    int countB;
};

// The acceptance shape of every built-in template: its track count and the plugins that
// must be present once the template opens.
const TemplateCase kTemplateCases[] = {
    { "songwriter", "Songwriter.kantustemplate", 4, "kantusChannelEq", 4, "kantusUtilityTuner", 1 },
    { "beat", "Beat.kantustemplate", 4, "kantusStarterInstrument", 3, "kantusTapeDelay", 1 },
    { "band", "Band.kantustemplate", 6, "kantusStarterInstrument", 2, "kantusStudioDrive", 1 },
    { "podcast-podmic", "Podcast PodMic.kantustemplate", 3, "kantusChannelDynamics", 2,
      "kantusUtilityTuner", 1 },
    { "mix", "Mix.kantustemplate", 8, "kantusChannelEq", 8, "kantusStudioReverb", 1 },
};

void runTemplateTests(const CheckFn& check)
{
    const auto root = PatchLibrary::resourcesRoot().getChildFile("templates");
    AudioSession templateSession(false);
    CommandService service(templateSession);

    bool resourcesOk = true;
    bool openedOk = true;
    juce::StringArray details;

    for (const auto& item : kTemplateCases) {
        const auto folder = root.getChildFile(item.folderName);
        const auto manifest = folder.getChildFile("template.json");

        juce::var parsed;
        const bool parsedOk = manifest.existsAsFile()
                              && juce::JSON::parse(manifest.loadFileAsString(), parsed).wasOk();

        int declaredTracks = 0;

        if (parsedOk)
            if (auto* tracks = parsed.getProperty("tracks", {}).getArray())
                declaredTracks = tracks->size();

        resourcesOk = resourcesOk && parsedOk && declaredTracks == item.trackCount;

        auto args = makeObject();
        setProp(args, "template", item.id);

        const auto result = service.execute("kantus.project.newFromTemplate", args,
                                            juce::String("i01-open-") + item.id);

        auto& edit = templateSession.getEdit();
        const int trackCount = te::getAudioTracks(edit).size();
        const int countA = countPluginsOfType(edit, item.pluginA);
        const int countB = countPluginsOfType(edit, item.pluginB);
        const bool opened = result.status == "applied_verified"
                            && trackCount == item.trackCount
                            && countA >= item.countA
                            && countB >= item.countB;

        openedOk = openedOk && opened;

        if (! opened)
            details.add(juce::String(item.id) + " tracks=" + juce::String(trackCount)
                        + " " + item.pluginA + "=" + juce::String(countA)
                        + " " + item.pluginB + "=" + juce::String(countB)
                        + " status=" + result.status);
    }

    check("Workflow I-01 every built-in template opens with its tracks and plugins"
              + (details.isEmpty() ? juce::String() : " (" + details.joinIntoString("; ") + ")"),
          resourcesOk && openedOk);

    // Save the open project as a template folder, then open that folder by path.
    ScopedTempDir temp("template-round-trip");

    auto saveArgs = makeObject();
    setProp(saveArgs, "name", "I01 Round Trip");
    setProp(saveArgs, "path", temp.dir.getFullPathName());
    const auto saved = service.execute("kantus.project.saveAsTemplate", saveArgs, "i01-save");

    const auto savedFolder = temp.dir.getChildFile("I01 Round Trip.kantustemplate");
    const auto savedManifest = savedFolder.getChildFile("template.json");

    juce::var savedJson;
    const bool savedOk = saved.status == "applied_verified"
                         && savedManifest.existsAsFile()
                         && juce::JSON::parse(savedManifest.loadFileAsString(), savedJson).wasOk();

    int savedTracks = 0;

    if (savedOk)
        if (auto* tracks = savedJson.getProperty("tracks", {}).getArray())
            savedTracks = tracks->size();

    auto reopenArgs = makeObject();
    setProp(reopenArgs, "path", savedFolder.getFullPathName());
    const auto reopened = service.execute("kantus.project.newFromTemplate", reopenArgs, "i01-reopen");

    auto& edit = templateSession.getEdit();
    const bool roundTripOk = savedOk
                             && savedTracks == 8
                             && reopened.status == "applied_verified"
                             && te::getAudioTracks(edit).size() == 8
                             && countPluginsOfType(edit, "kantusChannelEq") >= 8;

    check("Workflow I-01 newFromTemplate and saveAsTemplate round trip", roundTripOk);
}

void runAudioStackTests(const CheckFn& check)
{
    ScopedTempDir temp("audio-stack");

    AudioSession stackSession(false);
    auto& edit = stackSession.getEdit();
    auto& controller = stackSession.getProjectController();
    auto& host = stackSession.getPluginHostManager();
    CommandService service(stackSession);

    controller.resetToEmptyProject(host);
    deleteAllUserTracks(controller, edit);

    auto* first = controller.addAudioTrack("Stack A");
    auto* second = controller.addAudioTrack("Stack B");
    auto* third = controller.addAudioTrack("Stack C");

    const auto tone = temp.dir.getChildFile("stack-tone.wav");
    const bool toneOk = first != nullptr && writeStackTone(tone, 3.0, 220.0, 0.3)
                        && controller.importAudioFile(*first, tone, 0.0) != nullptr;

    juce::Array<juce::var> trackIds;

    for (auto* track : { first, second, third })
        if (track != nullptr)
            trackIds.add(track->itemID.toString());

    auto createArgs = makeObject();
    setProp(createArgs, "trackIds", juce::var(trackIds));
    setProp(createArgs, "kind", "audioSumming");
    setProp(createArgs, "name", "Audio Bus");

    const int createUndoBefore = edit.getUndoManager().getUndoDescriptions().size();
    const auto created = service.execute("kantus.track.stack.create", createArgs, "i02a-create");
    const auto stackId = propertyOf(created.readback, "stackId").toString();
    auto* stack = dynamic_cast<te::FolderTrack*>(
        te::findTrackForID(edit, te::EditItemID::fromString(stackId)));

    const bool createdOk = toneOk
                           && created.status == "applied_verified"
                           && stack != nullptr
                           && stack->isSubmixFolder()
                           && stack->getAllSubTracks(false).size() == 3
                           && stack->getVolumePlugin() != nullptr
                           && edit.getUndoManager().getUndoDescriptions().size()
                                  == createUndoBefore + 1;

    double loudPeak = -200.0;
    double silentPeak = -200.0;
    double restoredPeak = -200.0;

    if (createdOk) {
        loudPeak = renderPeakDb(edit, temp.dir.getChildFile("stack-loud.wav"), 0.0, 4.0);

        stack->getVolumePlugin()->setSliderPos(0.0f);
        silentPeak = renderPeakDb(edit, temp.dir.getChildFile("stack-silent.wav"), 0.0, 4.0);

        stack->getVolumePlugin()->setSliderPos(te::decibelsToVolumeFaderPosition(0.0f));
        restoredPeak = renderPeakDb(edit, temp.dir.getChildFile("stack-restored.wav"), 0.0, 4.0);
    }

    const bool routingOk = createdOk && loudPeak > -20.0 && silentPeak < -60.0
                           && restoredPeak > -20.0;

    bool mixerOk = false;

    if (createdOk) {
        NormaLookAndFeel laf;
        MixerViewComponent mixer(edit, host, controller, laf);
        mixer.setSize(1200, 500);
        mixer.setVisible(true);
        mixer.refreshTracks();

        const auto states = mixer.getStripStatesForTest();
        int stackStrips = 0;

        for (const auto& state : states)
            if (state.contains("|Audio Bus|"))
                ++stackStrips;

        mixerOk = mixer.getStripCountForTest() == 4 && stackStrips == 1;
    }

    const int flattenUndoBefore = edit.getUndoManager().getUndoDescriptions().size();
    auto flattenArgs = makeObject();
    setProp(flattenArgs, "stackId", stackId);
    const auto flattened = service.execute("kantus.track.stack.flatten", flattenArgs, "i02a-flatten");

    int foldersAfter = 0;

    for (auto* track : te::getAllTracks(edit))
        if (dynamic_cast<te::FolderTrack*>(track) != nullptr)
            ++foldersAfter;

    bool childrenFree = true;

    for (auto* track : { first, second, third })
        childrenFree = childrenFree && track != nullptr && track->getParentFolderTrack() == nullptr;

    const bool flattenOk = flattened.status == "applied_verified"
                           && foldersAfter == 0
                           && te::getAudioTracks(edit).size() == 3
                           && childrenFree
                           && edit.getUndoManager().getUndoDescriptions().size()
                                  == flattenUndoBefore + 1;

    const double flatPeak = flattenOk
                                ? renderPeakDb(edit, temp.dir.getChildFile("stack-flat.wav"), 0.0, 4.0)
                                : -200.0;

    bool undoOk = false;

    if (flattenOk) {
        undoOk = controller.undo();
        te::FolderTrack* restored = nullptr;

        for (auto* track : te::getAllTracks(edit))
            if (auto* folder = dynamic_cast<te::FolderTrack*>(track))
                if (folder->getName() == "Audio Bus")
                    restored = folder;

        undoOk = undoOk && restored != nullptr && restored->getAllSubTracks(false).size() == 3;
    }

    check("Workflow I-02A audio summing stack routes through one stack strip and flattens in one undo step",
          createdOk && routingOk && mixerOk && flattenOk && flatPeak > -20.0 && undoOk);
}

void runMidiStackTests(const CheckFn& check)
{
    ScopedTempDir temp("midi-stack");

    AudioSession stackSession(false);
    auto& edit = stackSession.getEdit();
    auto& controller = stackSession.getProjectController();
    auto& host = stackSession.getPluginHostManager();
    CommandService service(stackSession);

    controller.resetToEmptyProject(host);
    deleteAllUserTracks(controller, edit);

    auto* synthA = controller.addMidiTrack("Synth A");
    auto* synthB = controller.addMidiTrack("Synth B");

    auto addStarter = [&edit](te::AudioTrack* track, int preset) {
        if (track == nullptr)
            return false;

        auto plugin = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});

        if (plugin == nullptr)
            return false;

        if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get()))
            starter->setPreset(preset);
        else
            return false;

        track->pluginList.insertPlugin(plugin, 0, nullptr);
        return track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() != nullptr;
    };

    const bool synthsOk = addStarter(synthA, 0) && addStarter(synthB, 2);

    juce::Array<juce::var> trackIds;

    for (auto* track : { synthA, synthB })
        if (track != nullptr)
            trackIds.add(track->itemID.toString());

    auto createArgs = makeObject();
    setProp(createArgs, "trackIds", juce::var(trackIds));
    setProp(createArgs, "kind", "midiSumming");
    setProp(createArgs, "name", "Midi Stack");

    const int createUndoBefore = edit.getUndoManager().getUndoDescriptions().size();
    const auto created = service.execute("kantus.track.stack.create", createArgs, "i02b-create");
    const auto stackId = propertyOf(created.readback, "stackId").toString();
    auto* stack = dynamic_cast<te::FolderTrack*>(
        te::findTrackForID(edit, te::EditItemID::fromString(stackId)));
    auto* conductor = findStackConductorForTest(edit);
    const auto conductorId = conductor != nullptr ? conductor->itemID : te::EditItemID{};

    const bool createdOk = synthsOk
                           && created.status == "applied_verified"
                           && stack != nullptr
                           && stack->isSubmixFolder()
                           && conductor != nullptr
                           && stack->getAllSubTracks(false).size() == 3
                           && synthA != nullptr && synthB != nullptr
                           && hasStackMidiDestinationForTest(edit, *synthA, conductorId)
                           && hasStackMidiDestinationForTest(edit, *synthB, conductorId)
                           && edit.getUndoManager().getUndoDescriptions().size()
                                  == createUndoBefore + 1;

    bool clipOk = false;

    if (createdOk) {
        const auto clipStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
        const auto clipEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));

        if (auto clip = conductor->insertMIDIClip("Stack Notes", { clipStart, clipEnd }, nullptr)) {
            clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                        te::BeatDuration::fromBeats(2.0), 110, 1, nullptr);
            clipOk = true;
        }
    }

    double bothPeak = -200.0;
    double onlyAPeak = -200.0;
    double onlyBPeak = -200.0;

    if (createdOk && clipOk) {
        bothPeak = renderPeakDb(edit, temp.dir.getChildFile("midi-both.wav"), 0.0, 4.0);

        controller.setTrackMuted(*synthB, true);
        onlyAPeak = renderPeakDb(edit, temp.dir.getChildFile("midi-a.wav"), 0.0, 4.0);
        controller.setTrackMuted(*synthB, false);

        controller.setTrackMuted(*synthA, true);
        onlyBPeak = renderPeakDb(edit, temp.dir.getChildFile("midi-b.wav"), 0.0, 4.0);
        controller.setTrackMuted(*synthA, false);
    }

    const bool playsBoth = bothPeak > -20.0 && onlyAPeak > -35.0 && onlyBPeak > -35.0;

    bool mixerOk = false;

    if (createdOk) {
        NormaLookAndFeel laf;
        MixerViewComponent mixer(edit, host, controller, laf);
        mixer.setSize(1200, 500);
        mixer.setVisible(true);
        mixer.refreshTracks();

        const auto states = mixer.getStripStatesForTest();
        int stackStrips = 0;
        int conductorStrips = 0;

        for (const auto& state : states) {
            if (state.contains("|Midi Stack|"))
                ++stackStrips;
            if (state.contains("Conductor"))
                ++conductorStrips;
        }

        mixerOk = mixer.getStripCountForTest() == 3 && stackStrips == 1 && conductorStrips == 0;
    }

    const int flattenUndoBefore = edit.getUndoManager().getUndoDescriptions().size();
    auto flattenArgs = makeObject();
    setProp(flattenArgs, "stackId", stackId);
    const auto flattened = service.execute("kantus.track.stack.flatten", flattenArgs, "i02b-flatten");

    int foldersAfter = 0;

    for (auto* track : te::getAllTracks(edit))
        if (dynamic_cast<te::FolderTrack*>(track) != nullptr)
            ++foldersAfter;

    const bool linksCleared = findStackConductorForTest(edit) == nullptr
                              && ! hasStackMidiDestinationForTest(edit, *synthA, conductorId)
                              && ! hasStackMidiDestinationForTest(edit, *synthB, conductorId);

    const bool flattenOk = flattened.status == "applied_verified"
                           && foldersAfter == 0
                           && te::getAudioTracks(edit).size() == 2
                           && synthA->getParentFolderTrack() == nullptr
                           && synthB->getParentFolderTrack() == nullptr
                           && linksCleared
                           && edit.getUndoManager().getUndoDescriptions().size()
                                  == flattenUndoBefore + 1;

    bool undoOk = false;

    if (flattenOk) {
        undoOk = controller.undo();

        auto* restored = dynamic_cast<te::FolderTrack*>(
            te::findTrackForID(edit, te::EditItemID::fromString(stackId)));
        auto* restoredConductor = dynamic_cast<te::AudioTrack*>(
            te::findTrackForID(edit, conductorId));

        undoOk = undoOk
                 && restored != nullptr
                 && restored->getAllSubTracks(false).size() == 3
                 && restoredConductor != nullptr
                 && ! restoredConductor->getClips().isEmpty()
                 && hasStackMidiDestinationForTest(edit, *synthA, conductorId)
                 && hasStackMidiDestinationForTest(edit, *synthB, conductorId);
    }

    check("Workflow I-02B MIDI summing stack plays a clip from its conductor on two synths and flattens cleanly",
          createdOk && clipOk && playsBoth && mixerOk && flattenOk && undoOk);
}

} // namespace

void runWorkflowSelfTests(AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused(session);

    runTemplateTests(check);
    runAudioStackTests(check);
    runMidiStackTests(check);
}

} // namespace kantus::tests
