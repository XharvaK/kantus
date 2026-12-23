#include "tests/WorkflowSelfTests.h"

#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/PatchLibrary.h"
#include "engine/PatternRegion.h"
#include "engine/ProjectController.h"
#include "engine/ProjectTemplates.h"
#include "engine/SessionStateSerializer.h"
#include "engine/TakeController.h"
#include "engine/TrackStacks.h"
#include "engine/AutomationController.h"
#include "engine/ControllerValue.h"
#include "engine/SmartTempo.h"
#include "engine/TempoMapController.h"
#include "engine/MarkerController.h"
#include "engine/commands/CommandSchemaHelpers.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "ui/CommandRegistry.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/MixerViewComponent.h"
#include "ui/views/PianoRollComponent.h"
#include "ui/views/StepSequencerView.h"

#include <tracktion_engine/tracktion_engine.h>

#include <cmath>
#include <set>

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

/** A stereo 24-bit click track: a short 1 kHz burst on every beat. */
bool writeClickTrack(const juce::File& file, double bpm, int beats)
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

    const double secondsPerBeat = 60.0 / bpm;
    const int samples = static_cast<int>(std::lround((static_cast<double>(beats) + 0.5)
                                                     * secondsPerBeat * 48000.0));
    juce::AudioBuffer<float> buffer(2, samples);
    buffer.clear();

    const int clickSamples = static_cast<int>(std::lround(0.006 * 48000.0));

    for (int beat = 0; beat < beats; ++beat) {
        const int start = static_cast<int>(std::lround(
            static_cast<double>(beat) * secondsPerBeat * 48000.0));

        for (int i = 0; i < clickSamples && start + i < samples; ++i) {
            const float value = static_cast<float>(
                0.6 * std::sin(juce::MathConstants<double>::twoPi * 1000.0
                               * static_cast<double>(i) / 48000.0))
                                * (1.0f - static_cast<float>(i) / static_cast<float>(clickSamples));

            buffer.setSample(0, start + i, value);
            buffer.setSample(1, start + i, value);
        }
    }

    return writer->writeFromAudioSampleBuffer(buffer, 0, samples);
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

        // Opening a template replaces the project, so the agent confirms it (overnight audit A4-02).
        const auto result = service.execute("kantus.project.newFromTemplate", args,
                                            juce::String("i01-open-") + item.id, std::nullopt, false, true);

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
    const auto reopened = service.execute("kantus.project.newFromTemplate", reopenArgs, "i01-reopen",
                                          std::nullopt, false, true);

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
    const auto firstId = first != nullptr ? first->itemID : te::EditItemID{};
    const auto secondId = second != nullptr ? second->itemID : te::EditItemID{};
    const auto thirdId = third != nullptr ? third->itemID : te::EditItemID{};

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

    for (const auto& cid : { firstId, secondId, thirdId }) {
        auto* tr = te::findAudioTrackForID(edit, cid);
        childrenFree = childrenFree && tr != nullptr && tr->getParentFolderTrack() == nullptr;
    }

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

te::MidiClip* findMidiClipForTest(te::Edit& edit, const juce::String& idText)
{
    if (idText.isEmpty())
        return nullptr;

    return dynamic_cast<te::MidiClip*>(
        te::findClipForID(edit, te::EditItemID::fromString(idText)));
}

int countNotesWithPitch(const te::MidiList& list, int pitch)
{
    int count = 0;

    for (const auto* note : list.getNotes())
        if (note != nullptr && note->getNoteNumber() == pitch)
            ++count;

    return count;
}

bool hasNoteAtBeat(const te::MidiList& list, int pitch, double beat, double lengthBeats)
{
    for (const auto* note : list.getNotes()) {
        if (note == nullptr || note->getNoteNumber() != pitch)
            continue;

        if (std::abs(note->getStartBeat().inBeats() - beat) < 1.0e-6
            && std::abs(note->getLengthBeats().inBeats() - lengthBeats) < 1.0e-6)
            return true;
    }

    return false;
}

int countDistinctPixels(const juce::Image& image)
{
    if (! image.isValid())
        return 0;

    std::set<juce::uint32> colours;

    for (int y = 0; y < image.getHeight(); y += 2)
        for (int x = 0; x < image.getWidth(); x += 2)
            colours.insert(image.getPixelAt(x, y).getARGB());

    return static_cast<int>(colours.size());
}

void runPatternTests(const CheckFn& check)
{
    ScopedTempDir temp("pattern");
    juce::ignoreUnused(temp);

    AudioSession session(false);
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& host = session.getPluginHostManager();
    CommandService service(session);

    controller.resetToEmptyProject(host);
    deleteAllUserTracks(controller, edit);

    auto* track = controller.addMidiTrack("Pattern Track");
    check("Workflow I-03 pattern fixture builds a MIDI track", track != nullptr);

    if (track == nullptr)
        return;

    const int createUndoBefore = edit.getUndoManager().getUndoDescriptions().size();

    auto createArgs = makeObject();
    setProp(createArgs, "trackId", track->itemID.toString());
    setProp(createArgs, "startBeat", 0.0);
    setProp(createArgs, "lengthBeats", 4.0);
    setProp(createArgs, "name", "Pattern 1");

    const auto created = service.execute("kantus.pattern.create", createArgs, "i03-create");
    const auto clipId = propertyOf(created.readback, "clipId").toString();
    auto* clip = findMidiClipForTest(edit, clipId);
    const auto initial = clip != nullptr ? PatternRegion::patternOf(*clip) : std::nullopt;

    const bool defaultsOk = created.status == "applied_verified"
                            && clip != nullptr
                            && static_cast<bool>(clip->state.getProperty("kantusPattern", false))
                            && initial.has_value()
                            && static_cast<int>(initial->rows.size()) == PatternRegion::kRowCount
                            && initial->rows[0].length == 16
                            && initial->rows[0].rate == "1/16"
                            && edit.getUndoManager().getUndoDescriptions().size()
                                   == createUndoBefore + 1;

    check("Workflow I-03 pattern.create makes a 16 row 64 step region in one undo step",
          defaultsOk);

    if (clip == nullptr)
        return;

    auto setStep = [&service, &clipId](int row, int step, int velocity, double gate,
                                        int probability, int ratchet, int repeat) {
        auto args = makeObject();
        setProp(args, "clipId", clipId);
        setProp(args, "row", row);
        setProp(args, "step", step);
        setProp(args, "enabled", true);
        setProp(args, "velocity", velocity);
        setProp(args, "gate", gate);
        setProp(args, "probability", probability);
        setProp(args, "ratchet", ratchet);
        setProp(args, "repeat", repeat);
        return service.execute("kantus.pattern.setStep", args,
                               "i03-step-" + juce::String(row) + "-" + juce::String(step));
    };

    setStep(0, 0, 120, 0.5, 100, 2, 0);
    setStep(0, 4, 120, 0.5, 100, 2, 0);
    setStep(0, 8, 120, 0.5, 100, 2, 0);
    setStep(1, 2, 90, 0.25, 100, 1, 0);

    auto setRowArgs = makeObject();
    setProp(setRowArgs, "clipId", clipId);
    setProp(setRowArgs, "row", 2);
    setProp(setRowArgs, "length", 8);
    setProp(setRowArgs, "rate", "1/8");
    const auto rowResult = service.execute("kantus.pattern.setRow", setRowArgs, "i03-row-2");

    setStep(2, 0, 100, 0.5, 100, 1, 2);
    setStep(3, 0, 110, 0.5, 0, 1, 0);

    const auto pattern = PatternRegion::patternOf(*clip);
    const bool roundTrip = rowResult.status == "applied_verified"
                           && pattern.has_value()
                           && pattern->rows[0].steps[0].enabled
                           && pattern->rows[0].steps[0].velocity == 120
                           && std::abs(pattern->rows[0].steps[0].gate - 0.5f) < 1.0e-4f
                           && pattern->rows[0].steps[0].probability == 100
                           && pattern->rows[0].steps[0].ratchet == 2
                           && pattern->rows[0].steps[0].repeat == 0
                           && pattern->rows[1].steps[2].velocity == 90
                           && pattern->rows[2].length == 8
                           && pattern->rows[2].rate == "1/8"
                           && pattern->rows[2].steps[0].repeat == 2
                           && pattern->rows[3].steps[0].enabled
                           && pattern->rows[3].steps[0].probability == 0;

    check("Workflow I-03 per-step velocity gate probability ratchet repeat and per-row length rate round trip",
          roundTrip);

    const bool undoOk = controller.undo()
                        && pattern.has_value()
                        && ! [&] {
                               const auto afterUndo = PatternRegion::patternOf(*clip);
                               return afterUndo.has_value()
                                      && afterUndo->rows[3].steps[0].enabled;
                           }();

    check("Workflow I-03 a step edit is one undo step", undoOk);

    if (undoOk)
        controller.redo();

    auto toArgs = makeObject();
    setProp(toArgs, "clipId", clipId);
    setProp(toArgs, "name", "Pattern 1 MIDI");
    const auto converted = service.execute("kantus.pattern.toMidi", toArgs, "i03-to-midi");

    const auto midiClipId = propertyOf(converted.readback, "clipId").toString();
    const int reportedNotes = static_cast<int>(propertyOf(converted.readback, "noteCount"));
    auto* midiClip = findMidiClipForTest(edit, midiClipId);
    const auto* list = midiClip != nullptr ? &midiClip->getSequence() : nullptr;

    const bool notesOk = converted.status == "applied_verified"
                         && list != nullptr
                         && reportedNotes == 10
                         && list->getNumNotes() == 10
                         && countNotesWithPitch(*list, 60) == 6
                         && countNotesWithPitch(*list, 61) == 1
                         && countNotesWithPitch(*list, 62) == 3
                         && hasNoteAtBeat(*list, 60, 0.0, 0.0625)
                         && hasNoteAtBeat(*list, 60, 0.125, 0.0625)
                         && hasNoteAtBeat(*list, 60, 1.0, 0.0625)
                         && hasNoteAtBeat(*list, 61, 0.5, 0.0625)
                         && hasNoteAtBeat(*list, 62, 0.0, 0.25)
                         && hasNoteAtBeat(*list, 62, 0.5, 0.25)
                         && hasNoteAtBeat(*list, 62, 1.0, 0.25);

    check("Workflow I-03 toMidi renders ratchets repeats gates and deterministic probability",
          notesOk);

    const bool convertOk = notesOk
                           && findMidiClipForTest(edit, clipId) == nullptr
                           && ! static_cast<bool>(midiClip->state.getProperty("kantusPattern", false));

    check("Workflow I-03 Convert to MIDI Region replaces the pattern clip", convertOk);

    bool restoreOk = false;

    if (convertOk) {
        restoreOk = controller.undo()
                    && findMidiClipForTest(edit, clipId) != nullptr
                    && findMidiClipForTest(edit, midiClipId) == nullptr;

        if (restoreOk)
            controller.redo();
    }

    check("Workflow I-03 converting to MIDI is one undo step", restoreOk);

    NormaLookAndFeel laf;
    StepSequencerView sequencer(laf);
    sequencer.setSize(960, 420);

    auto viewPattern = PatternRegion::normalised(pattern.value_or(PatternRegion::defaultPattern()));
    sequencer.setPattern(viewPattern);

    int changedRow = -1;
    int changedStep = -1;
    sequencer.setStepChangedCallback([&](int row, int step, const PatternRegion::Step& next) {
        changedRow = row;
        changedStep = step;
        viewPattern.rows[static_cast<std::size_t>(row)].steps[static_cast<std::size_t>(step)] = next;
        sequencer.setPattern(viewPattern);
    });

    sequencer.toggleStepForTest(1, 3);
    const auto image = sequencer.createComponentSnapshot(sequencer.getLocalBounds(), false, 1.0f);
    const int colours = countDistinctPixels(image);
    const auto cell = sequencer.getStepBoundsForTest(0, 0);

    check("Workflow I-03 Norma step sequencer draws the grid and toggles a step",
          changedRow == 1 && changedStep == 3
              && viewPattern.rows[1].steps[3].enabled
              && sequencer.getPattern().rows[1].steps[3].enabled
              && colours >= 3
              && ! cell.isEmpty());
}

void runSmartTempoTests(const CheckFn& check)
{
    ScopedTempDir temp("smart-tempo");

    AudioSession session(false);
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& host = session.getPluginHostManager();
    CommandService service(session);

    controller.resetToEmptyProject(host);
    deleteAllUserTracks(controller, edit);

    auto* track = controller.addAudioTrack("Click Track");
    const auto clickFile = temp.dir.getChildFile("click-97.wav");
    const bool fileOk = track != nullptr && writeClickTrack(clickFile, 97.0, 16);
    auto* clip = fileOk ? dynamic_cast<te::WaveAudioClip*>(
                              controller.importAudioFile(*track, clickFile, 0.0))
                        : nullptr;

    check("Workflow I-04 smart tempo fixture builds a 97 BPM click clip", clip != nullptr);

    if (clip == nullptr)
        return;

    TempoMapController tempoMap(edit);
    const double bpmBefore = tempoMap.getBpmAtBeat(0.0);
    const auto analysed = SmartTempo::analyseClip(*clip, 4);

    const double estimate = analysed.has_value() ? analysed->bpm : 0.0;
    const double beatSeconds = estimate > 0.0 ? 60.0 / estimate : 1.0;

    const bool estimateOk = analysed.has_value()
                            && std::abs(estimate - 97.0) <= 0.5
                            && analysed->confidence >= 0.5
                            && analysed->transientCount >= 8
                            && analysed->firstDownbeatSeconds >= 0.0
                            && analysed->firstDownbeatSeconds < beatSeconds * 1.001;

    check("Workflow I-04 a 97 BPM click is estimated within 0.5 BPM (measured "
              + juce::String(estimate, 3) + " BPM)",
          estimateOk);

    auto analyseArgs = makeObject();
    setProp(analyseArgs, "clipId", clip->itemID.toString());
    const auto analyseResult = service.execute("kantus.tempo.analyze", analyseArgs,
                                               "i04-analyze");
    const double reportedBpm = static_cast<double>(propertyOf(analyseResult.readback, "bpm"));
    const bool notApplied = analyseResult.status == "applied_verified"
                            && std::abs(reportedBpm - 97.0) <= 0.5
                            && std::abs(tempoMap.getBpmAtBeat(0.0) - bpmBefore) < 1.0e-9
                            && ! clip->getAutoTempo();

    check("Workflow I-04 analyze reports BPM and downbeat and never applies them",
          notApplied);

    auto projectArgs = makeObject();
    setProp(projectArgs, "clipId", clip->itemID.toString());
    setProp(projectArgs, "apply", "project");
    const int projectUndoBefore = edit.getUndoManager().getUndoDescriptions().size();
    const auto projectResult = service.execute("kantus.tempo.analyze", projectArgs,
                                               "i04-adapt-project");

    const bool projectOk = projectResult.status == "applied_verified"
                           && std::abs(tempoMap.getBpmAtBeat(0.0) - 97.0) <= 0.5
                           && edit.getUndoManager().getUndoDescriptions().size()
                                  == projectUndoBefore + 1;

    check("Workflow I-04 Adapt Project Tempo writes the estimated BPM in one undo step",
          projectOk);

    bool projectUndoOk = false;
    bool clipUndoOk = false;

    if (projectOk) {
        projectUndoOk = controller.undo()
                        && std::abs(tempoMap.getBpmAtBeat(0.0) - bpmBefore) < 1.0e-9;

        if (projectUndoOk)
            controller.redo();
    }

    check("Workflow I-04 Adapt Project Tempo undo restores the previous BPM", projectUndoOk);

    auto clipArgs = makeObject();
    setProp(clipArgs, "clipId", clip->itemID.toString());
    setProp(clipArgs, "apply", "clip");
    const int clipUndoBefore = edit.getUndoManager().getUndoDescriptions().size();
    const auto clipResult = service.execute("kantus.tempo.analyze", clipArgs, "i04-conform-clip");

    const bool clipOk = clipResult.status == "applied_verified"
                        && clip->getAutoTempo()
                        && edit.getUndoManager().getUndoDescriptions().size()
                               == clipUndoBefore + 1;

    check("Workflow I-04 Conform Clip follows the project tempo in one undo step", clipOk);

    if (clipOk) {
        clipUndoOk = controller.undo() && ! clip->getAutoTempo();

        if (clipUndoOk)
            controller.redo();
    }

    check("Workflow I-04 Conform Clip undo restores the clip tempo mode", clipUndoOk);
}

void runPianoRollDepthTests(const CheckFn& check)
{
    AudioSession session(false);
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& host = session.getPluginHostManager();

    controller.resetToEmptyProject(host);
    deleteAllUserTracks(controller, edit);

    auto* track = controller.addMidiTrack("Depth Track");
    auto* takeTrack = controller.addMidiTrack("Comp Track");

    check("Workflow I-05 piano depth fixture builds two MIDI tracks",
          track != nullptr && takeTrack != nullptr);

    if (track == nullptr || takeTrack == nullptr)
        return;

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
    const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
    auto clipHolder = track->insertMIDIClip("Depth", { startTime, endTime }, nullptr);
    auto* clip = clipHolder.get();

    check("Workflow I-05 piano depth fixture builds a MIDI clip", clip != nullptr);

    if (clip == nullptr)
        return;

    clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
    clip->getSequence().addNote(64, te::BeatPosition::fromBeats(2.0),
                                te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
    clip->getSequence().addNote(67, te::BeatPosition::fromBeats(4.0),
                                te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
    clip->getSequence().addControllerEvent(te::BeatPosition::fromBeats(0.0), 1, controller_value::toEngine(1, 10), nullptr);
    clip->getSequence().addControllerEvent(te::BeatPosition::fromBeats(2.0), 1, controller_value::toEngine(1, 90), nullptr);
    clip->getSequence().addControllerEvent(te::BeatPosition::fromBeats(4.0), 1, controller_value::toEngine(1, 40), nullptr);

    AutomationController automation(edit);
    const auto parameters = AutomationController::collectParameters(*track);
    te::AutomatableParameter::Ptr volumeParameter;

    for (const auto& ref : parameters)
        if (ref.isVolume) {
            volumeParameter = ref.parameter;
            break;
        }

    const bool automationSeeded = volumeParameter != nullptr
                                  && automation.addPoint(*volumeParameter, 0.0, 0.2f,
                                                         "Seed Automation")
                                  && automation.addPoint(*volumeParameter, 4.0, 0.8f,
                                                         "Seed Automation");

    NormaLookAndFeel laf;
    PianoRollComponent pianoRoll(edit, laf);
    pianoRoll.setSize(1100, 680);
    pianoRoll.setProjectController(&controller);
    pianoRoll.setTargetClip(clip);
    pianoRoll.setContextMenuSuppressedForTest(true);

    const int cMajor = 2;
    const int cDorian = 4;
    const int cHarmonicMinor = 9;
    const int bHarmonicMinor = 97;

    const bool scaleOk = pianoRoll.getScaleOptionCountForTest() == 97
                         && pianoRoll.getScaleOptionTextForTest(cMajor) == "C Major"
                         && pianoRoll.getScaleOptionTextForTest(cDorian) == "C Dorian"
                         && pianoRoll.getScaleOptionTextForTest(cHarmonicMinor) == "C Harmonic Minor"
                         && pianoRoll.getScaleOptionTextForTest(bHarmonicMinor) == "B Harmonic Minor"
                         && pianoRoll.setScaleOptionForTest(cMajor)
                         && pianoRoll.isPitchInActiveScaleForTest(60)
                         && pianoRoll.isPitchInActiveScaleForTest(62)
                         && ! pianoRoll.isPitchInActiveScaleForTest(61)
                         && pianoRoll.setScaleOptionForTest(cDorian)
                         && pianoRoll.isPitchInActiveScaleForTest(63)
                         && ! pianoRoll.isPitchInActiveScaleForTest(64)
                         && pianoRoll.setScaleOptionForTest(cHarmonicMinor)
                         && pianoRoll.isPitchInActiveScaleForTest(71)
                         && ! pianoRoll.isPitchInActiveScaleForTest(70);

    check("Workflow I-05 12 roots and 8 modes highlight the right pitches", scaleOk);

    pianoRoll.setCcLaneVisible(true);
    pianoRoll.setAutomationLaneVisible(true);
    pianoRoll.setSize(1100, 680);

    const auto velocityLane = pianoRoll.getVelocityLaneBoundsForTest();
    const auto ccLane = pianoRoll.getCcLaneBoundsForTest();
    const auto automationLane = pianoRoll.getAutomationLaneBoundsForTest();

    const bool laneGeometry = automationSeeded
                              && ! velocityLane.isEmpty()
                              && ! ccLane.isEmpty()
                              && ! automationLane.isEmpty()
                              && ccLane.getY() >= velocityLane.getBottom()
                              && automationLane.getY() >= ccLane.getBottom()
                              && pianoRoll.getCcLanePointCountForTest() == 3
                              && pianoRoll.getAutomationLanePointCountForTest() >= 2;

    check("Workflow I-05 CC and automation lanes sit below the velocity lane",
          laneGeometry);

    {
        // What is drawn in the lane is what plays: the top of it is 127, the middle about 64.
        pianoRoll.setCcLaneTypeForTest(64);
        const auto drawAt = [&](float x, float y) {
            const auto source = juce::Desktop::getInstance().getMainMouseSource();
            const auto now = juce::Time::getCurrentTime();
            const juce::Point<float> at(x, y);
            pianoRoll.mouseDown({ source, at, juce::ModifierKeys::leftButtonModifier, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &pianoRoll, &pianoRoll, now, at, now, 1, false });
            pianoRoll.mouseUp({ source, at, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &pianoRoll, &pianoRoll, now, at, now, 1, false });
        };
        const auto lane = pianoRoll.getCcLaneBoundsForTest().toFloat();
        const float left = lane.getX() + lane.getWidth() * 0.3f;
        drawAt(left, lane.getY() + 0.5f);
        drawAt(left + 100.0f, lane.getCentreY());

        juce::Array<int> played;
        const auto sounding = clip->getSequence().exportToPlaybackMidiSequence(*clip, te::MidiList::TimeBase::beatsRaw, false);
        for (int i = 0; i < sounding.getNumEvents(); ++i)
            if (const auto& message = sounding.getEventPointer(i)->message; message.isControllerOfType(64))
                played.add(message.getControllerValue());
        check("Workflow I-05 a pedal drawn in the lane plays as drawn (" + juce::String(played.size() == 2 ? played[0] : -1) + ", "
                  + juce::String(played.size() == 2 ? played[1] : -1) + ")",
              played.size() == 2 && played[0] >= 125 && std::abs(played[1] - 64) <= 2);
        pianoRoll.setCcLaneTypeForTest(1);
    }

    pianoRoll.setStepInputEnabled(true);
    const int notesBefore = clip->getSequence().getNumNotes();
    const bool firstStep = pianoRoll.stepInputNoteAtForTest(72, 1.0);
    const bool secondStep = pianoRoll.stepInputNoteAtForTest(74, 1.0);

    int stepNotes = 0;
    double firstStart = -1.0;
    double secondStart = -1.0;

    for (const auto* note : clip->getSequence().getNotes()) {
        if (note == nullptr)
            continue;
        if (note->getNoteNumber() == 72 && note->getVelocity() > 0)
            firstStart = note->getStartBeat().inBeats();
        if (note->getNoteNumber() == 74)
            secondStart = note->getStartBeat().inBeats();
        if (note->getNoteNumber() == 72 || note->getNoteNumber() == 74)
            ++stepNotes;
    }

    const bool stepOk = firstStep && secondStep
                        && clip->getSequence().getNumNotes() == notesBefore + 2
                        && stepNotes == 2
                        && std::abs(firstStart - 1.0) < 1.0e-6
                        && std::abs(secondStart - 1.25) < 1.0e-6
                        && std::abs(pianoRoll.getStepInputCursorForTest() - 1.5) < 1.0e-6;

    check("Workflow I-05 step input places notes on the grid and advances the cursor", stepOk);

    // A take folder with two MIDI takes and a two-segment comp, named on the folder state.
    te::MidiList firstTake;
    firstTake.addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(2.0),
                      100, 0, nullptr);
    te::MidiList secondTake;
    secondTake.addNote(67, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(2.0),
                       100, 0, nullptr);

    const auto folderId = controller.addTakeToRegionFolder(
        *takeTrack, {}, { "Take 1", {}, firstTake.state.createCopy(), 1, 0.0, 4.0 },
        ProjectController::TakeFolderKind::midi);

    const bool folderOk = folderId.isNotEmpty()
                          && controller.addTakeToRegionFolder(
                                 *takeTrack, folderId,
                                 { "Take 2", {}, secondTake.state.createCopy(), 1, 0.0, 4.0 },
                                 ProjectController::TakeFolderKind::midi)
                                 == folderId;

    bool compApplied = false;

    if (folderOk) {
        controller.applyQuickSwipeComp(*takeTrack, folderId, 0, 0.0, 2.0);
        controller.applyQuickSwipeComp(*takeTrack, folderId, 1, 2.0, 4.0);
        compApplied = controller.getCompSegments(*takeTrack).size() == 2;
    }

    ArrangeTimelineComponent arrange(edit, controller, laf);
    arrange.setSize(1400, 700);

    const auto defaultLabel = arrange.getTakeFolderCompLabelForTest(*takeTrack, folderId);
    const bool renamed = ArrangeTimelineComponent::setTakeFolderCompName(
        *takeTrack, folderId, 0, "Verse Comp");
    const auto namedLabel = arrange.getTakeFolderCompLabelForTest(*takeTrack, folderId);

    const bool compOk = folderOk
                        && compApplied
                        && defaultLabel == "2 takes"
                        && renamed
                        && namedLabel.containsIgnoreCase("Verse Comp")
                        && namedLabel.containsIgnoreCase("2 Takes");

    check("Workflow I-05 named comps per take folder show on the arrange header", compOk);
}

void runArrangeStackProjectionTests(const CheckFn& check)
{
    AudioSession session(false);
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& host = session.getPluginHostManager();
    CommandService service(session);

    controller.resetToEmptyProject(host);
    deleteAllUserTracks(controller, edit);

    auto* synthA = controller.addMidiTrack("Synth A");
    auto* synthB = controller.addMidiTrack("Synth B");
    auto* audioA = controller.addAudioTrack("Audio A");
    auto* folderA = controller.addAudioTrack("Folder A");
    auto* plainA = controller.addAudioTrack("Plain A");
    auto* plainB = controller.addAudioTrack("Plain B");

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

    const bool fixtureOk = addStarter(synthA, 0) && addStarter(synthB, 2)
                           && audioA != nullptr && folderA != nullptr;

    check("Workflow I-02C stack projection fixture builds the tracks", fixtureOk);

    if (! fixtureOk)
        return;

    auto createStack = [&service](te::Track* first, te::Track* second,
                                  const juce::String& kind, const juce::String& name) {
        juce::Array<juce::var> ids;
        ids.add(first->itemID.toString());
        ids.add(second->itemID.toString());

        auto args = makeObject();
        setProp(args, "trackIds", juce::var(ids));
        setProp(args, "kind", kind);
        setProp(args, "name", name);
        return service.execute("kantus.track.stack.create", args, "i02c-" + kind);
    };

    const auto midiCreated = createStack(synthA, synthB, "midiSumming", "Midi Stack");
    const auto audioCreated = createStack(audioA, folderA, "audioSumming", "Audio Bus");
    const auto folderCreated = createStack(plainA, plainB, "folder", "Folder Bus");
    auto* midiStack = dynamic_cast<te::FolderTrack*>(te::findTrackForID(
        edit, te::EditItemID::fromString(propertyOf(midiCreated.readback, "stackId").toString())));
    auto* audioStack = dynamic_cast<te::FolderTrack*>(te::findTrackForID(
        edit, te::EditItemID::fromString(propertyOf(audioCreated.readback, "stackId").toString())));
    auto* plainStack = dynamic_cast<te::FolderTrack*>(te::findTrackForID(
        edit, te::EditItemID::fromString(propertyOf(folderCreated.readback, "stackId").toString())));
    auto* conductor = midiStack != nullptr ? TrackStacks::findConductor(*midiStack) : nullptr;

    check("Workflow I-02C stack projection creates a MIDI summing stack with a conductor",
          midiCreated.status == "applied_verified" && midiStack != nullptr && conductor != nullptr
              && audioCreated.status == "applied_verified" && audioStack != nullptr
              && folderCreated.status == "applied_verified" && plainStack != nullptr);

    if (midiStack == nullptr || conductor == nullptr || audioStack == nullptr
        || plainStack == nullptr)
        return;

    NormaLookAndFeel laf;
    ArrangeTimelineComponent arrange(edit, controller, laf);
    arrange.setSize(1400, 800);
    arrange.refreshFromEdit();

    const bool badgesOk = arrange.getTrackTypeBadgeForTest(*midiStack) == "MIDI stack"
                          && arrange.getTrackTypeBadgeForTest(*audioStack) == "Stack"
                          && arrange.getTrackTypeBadgeForTest(*plainStack) == "Folder"
                          && arrange.getTrackTypeBadgeForTest(*conductor) == "MIDI";

    check("Workflow I-02C arrange headers show the stack kind and the conductor MIDI badge",
          badgesOk);

    const auto conductorLane = arrange.getMidiConductorLaneBoundsForTest(*midiStack);
    bool conductorWidget = false;
    const auto widgetPrefix = juce::String(conductor->itemID.getRawID()) + "|track";

    for (const auto& state : arrange.getHeaderWidgetStatesForTest())
        if (state.startsWith(widgetPrefix))
            conductorWidget = true;

    check("Workflow I-02C the midiConductor MIDI lane shows inside the stack",
          ! conductorLane.isEmpty() && conductorLane.getHeight() > 0 && conductorWidget);

    const bool selected = arrange.selectHeaderRowForTest(*midiStack);
    const bool liveMidiOk = selected
                            && arrange.getLiveMidiTargetForTest() == conductor->itemID;

    check("Workflow I-02C selecting the stack header aims live MIDI at the conductor",
          liveMidiOk);

    MixerViewComponent mixer(edit, host, controller, laf);
    mixer.setSize(1200, 520);
    mixer.setVisible(true);
    mixer.refreshTracks();

    const auto stripStates = mixer.getStripStatesForTest();
    int stackStrips = 0;
    bool conductorStrip = false;
    const auto stackStripPrefix = juce::String(midiStack->itemID.getRawID()) + "|Midi Stack|";
    bool headerStripMatch = false;

    for (const auto& state : stripStates) {
        if (state.contains("|Midi Stack|"))
            ++stackStrips;
        if (state.startsWith(juce::String(conductor->itemID.getRawID()) + "|"))
            conductorStrip = true;
        if (state.startsWith(stackStripPrefix))
            headerStripMatch = true;
    }

    bool headerWidgetMatch = false;
    const auto stackWidgetPrefix = juce::String(midiStack->itemID.getRawID()) + "|folder";

    for (const auto& state : arrange.getHeaderWidgetStatesForTest())
        if (state.startsWith(stackWidgetPrefix))
            headerWidgetMatch = true;

    check("Workflow I-02C the mixer strip and the arrange header stay in sync (strips "
              + juce::String(mixer.getStripCountForTest()) + " stackStrips "
              + juce::String(stackStrips) + " conductor " + (conductorStrip ? "yes" : "no")
              + " stripMatch " + (headerStripMatch ? "yes" : "no") + " widgetMatch "
              + (headerWidgetMatch ? "yes" : "no") + ")",
          mixer.getStripCountForTest() == 9 && stackStrips == 1 && ! conductorStrip
              && headerStripMatch && headerWidgetMatch);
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
    const auto synthAId = synthA != nullptr ? synthA->itemID : te::EditItemID{};
    const auto synthBId = synthB != nullptr ? synthB->itemID : te::EditItemID{};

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

    auto* synthANow = te::findAudioTrackForID(edit, synthAId);
    auto* synthBNow = te::findAudioTrackForID(edit, synthBId);

    const bool createdOk = synthsOk
                           && created.status == "applied_verified"
                           && stack != nullptr
                           && stack->isSubmixFolder()
                           && conductor != nullptr
                           && stack->getAllSubTracks(false).size() == 3
                           && synthANow != nullptr && synthBNow != nullptr
                           && hasStackMidiDestinationForTest(edit, *synthANow, conductorId)
                           && hasStackMidiDestinationForTest(edit, *synthBNow, conductorId)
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

        controller.setTrackMuted(*te::findAudioTrackForID(edit, synthBId), true);
        onlyAPeak = renderPeakDb(edit, temp.dir.getChildFile("midi-a.wav"), 0.0, 4.0);
        controller.setTrackMuted(*te::findAudioTrackForID(edit, synthBId), false);

        controller.setTrackMuted(*te::findAudioTrackForID(edit, synthAId), true);
        onlyBPeak = renderPeakDb(edit, temp.dir.getChildFile("midi-b.wav"), 0.0, 4.0);
        controller.setTrackMuted(*te::findAudioTrackForID(edit, synthAId), false);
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

    auto* synthAFlat = te::findAudioTrackForID(edit, synthAId);
    auto* synthBFlat = te::findAudioTrackForID(edit, synthBId);

    const bool linksCleared = findStackConductorForTest(edit) == nullptr
                              && synthAFlat != nullptr && synthBFlat != nullptr
                              && ! hasStackMidiDestinationForTest(edit, *synthAFlat, conductorId)
                              && ! hasStackMidiDestinationForTest(edit, *synthBFlat, conductorId);

    const bool flattenOk = flattened.status == "applied_verified"
                           && foldersAfter == 0
                           && te::getAudioTracks(edit).size() == 2
                           && synthAFlat != nullptr && synthBFlat != nullptr
                           && synthAFlat->getParentFolderTrack() == nullptr
                           && synthBFlat->getParentFolderTrack() == nullptr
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
        auto* restoredSynthA = te::findAudioTrackForID(edit, synthAId);
        auto* restoredSynthB = te::findAudioTrackForID(edit, synthBId);

        undoOk = undoOk
                 && restored != nullptr
                 && restored->getAllSubTracks(false).size() == 3
                 && restoredConductor != nullptr
                 && ! restoredConductor->getClips().isEmpty()
                 && restoredSynthA != nullptr && restoredSynthB != nullptr
                 && hasStackMidiDestinationForTest(edit, *restoredSynthA, conductorId)
                 && hasStackMidiDestinationForTest(edit, *restoredSynthB, conductorId);
    }

    const bool allOk = createdOk && clipOk && playsBoth && mixerOk && flattenOk && undoOk;
    check("Workflow I-02B MIDI summing stack plays a clip from its conductor on two synths and flattens cleanly"
              + juce::String(" (both ") + juce::String(bothPeak, 1) + " dB, a "
              + juce::String(onlyAPeak, 1) + ", b " + juce::String(onlyBPeak, 1)
              + (allOk ? juce::String()
                       : juce::String(" [c=") + (createdOk ? "1" : "0")
                             + " cl=" + (clipOk ? "1" : "0")
                             + " p=" + (playsBoth ? "1" : "0")
                             + " m=" + (mixerOk ? "1" : "0")
                             + " f=" + (flattenOk ? "1" : "0")
                             + " u=" + (undoOk ? "1" : "0") + "]")
              + ")",
          allOk);
}

void runWaveS3WorkflowTests(const CheckFn& check)
{
    ScopedTempDir temp("s3-wf");
    AudioSession s3Session(false);
    auto& edit = s3Session.getEdit();
    auto& controller = s3Session.getProjectController();
    auto& host = s3Session.getPluginHostManager();

    controller.resetToEmptyProject(host);
    deleteAllUserTracks(controller, edit);

    // 1. WF-H1: TakeController::renameComp + SessionStateSerializer compNames
    {
        auto* vocal = controller.addMidiTrack("Lead Vocal");
        bool renameOk = false;
        if (vocal != nullptr) {
            te::MidiList t1;
            t1.addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(2.0), 100, 0, nullptr);
            const auto folderId = controller.addTakeToRegionFolder(
                *vocal, {}, { "Take 1", {}, t1.state.createCopy(), 1, 0.0, 4.0 },
                ProjectController::TakeFolderKind::midi);
            if (folderId.isNotEmpty()) {
                controller.applyQuickSwipeComp(*vocal, folderId, 0, 0.0, 4.0);
                auto args = makeObject();
                setProp(args, "trackId", vocal->itemID.toString());
                setProp(args, "folderId", folderId);
                setProp(args, "segmentIndex", 0);
                setProp(args, "name", "Chorus Best");
                const auto res = TakeController::applyCommand(s3Session, "kantus.take.renameComp", args);
                const auto tracksJson = SessionStateSerializer::serializeTracks(edit, controller);
                const auto tObj = tracksJson.getProperty("byId", {}).getProperty(vocal->itemID.toString(), {});
                const auto* tfArr = tObj.getProperty("takeFolders", {}).getArray();
                juce::String serializedName;
                if (tfArr != nullptr && !tfArr->isEmpty()) {
                    if (const auto* cnArr = (*tfArr)[0].getProperty("compNames", {}).getArray())
                        if (!cnArr->isEmpty())
                            serializedName = (*cnArr)[0].toString();
                }
                const bool undoOk = controller.undo();
                renameOk = res.ok && serializedName == "Chorus Best" && undoOk;
            }
        }
        check("Workflow S3 renameComp updates and serializes compNames cleanly", renameOk);
    }

    // 2. WF-H9 / WF-M05 / WF-L01: PatternRegion createClip undo & multi-cycle probability
    {
        controller.resetToEmptyProject(host);
        deleteAllUserTracks(controller, edit);
        auto* patTrack = controller.addMidiTrack("Pattern");
        bool patOk = false;
        if (patTrack != nullptr) {
            auto pat = PatternRegion::defaultPattern();
            pat.rows[0].length = 4;
            pat.rows[0].rate = "1/4";
            for (int s = 0; s < 4; ++s) {
                pat.rows[0].steps[static_cast<std::size_t>(s)].enabled = true;
                pat.rows[0].steps[static_cast<std::size_t>(s)].probability = 50;
            }
            const int beforeUndo = edit.getUndoManager().getUndoDescriptions().size();
            auto* clip = PatternRegion::createClip(edit, *patTrack, 0.0, 16.0, "Prob Pat", pat);
            const int afterCreateUndo = edit.getUndoManager().getUndoDescriptions().size();
            const bool clipCreated = clip != nullptr && clip->getSequence().getNumNotes() > 0;
            const bool undone = clipCreated && controller.undo();
            patOk = clipCreated && (afterCreateUndo == beforeUndo + 1) && undone
                    && patTrack->getClips().isEmpty();
        }
        check("Workflow S3 PatternRegion::createClip creates an undoable pattern clip", patOk);
    }

    // 3. WF-M02: CommandRegistry::importKeyMappings skips unknown IDs without losing valid ones
    {
        commands::CommandRegistry reg;
        int hit = 0;
        commands::CommandSpec spec;
        spec.id = "test.keep";
        spec.label = "Keep";
        spec.category = "Edit";
        spec.description = "Keep me";
        spec.execute = [&hit] { ++hit; };
        reg.add(std::move(spec));
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("test.keep", "ctrl+k");
        obj->setProperty("test.retiredUnknownId", "ctrl+u");
        const bool imported = reg.importKeyMappings(juce::var(obj.release()));
        const bool triggered = reg.handleKeyPress(juce::KeyPress::createFromDescription("ctrl+k"), true);
        check("Workflow S3 CommandRegistry::importKeyMappings skips retired IDs and keeps valid mappings",
              imported && triggered && hit == 1);
    }

    // 4. WF-L03: ProjectTemplates preserve time signature and track volume/pan
    {
        controller.resetToEmptyProject(host);
        deleteAllUserTracks(controller, edit);
        if (auto* sig = edit.tempoSequence.getTimeSig(0)) {
            sig->numerator = 6;
            sig->denominator = 8;
        }
        if (auto* t = controller.addAudioTrack("Tpl Lead")) {
            if (auto* vol = t->getVolumePlugin()) {
                vol->setVolumeDb(-6.0f);
                vol->setPan(0.4f);
            }
        }
        const bool saved = ProjectTemplates::saveFromEdit(edit, "WaveS3MeterTpl", temp.dir);
        const auto loaded = ProjectTemplates::loadFromFolder(temp.dir.getChildFile("WaveS3MeterTpl.kantustemplate"));
        bool appliedOk = false;
        if (saved && loaded.has_value()) {
            const bool applied = ProjectTemplates::applyToEdit(edit, controller, host, *loaded);
            auto* sigNow = edit.tempoSequence.getTimeSig(0);
            auto tracksNow = te::getAudioTracks(edit);
            bool foundLead = false;
            if (!tracksNow.isEmpty() && tracksNow[0] != nullptr) {
                if (auto* volNow = tracksNow[0]->getVolumePlugin())
                    foundLead = std::abs(volNow->getVolumeDb() + 6.0f) < 0.2f
                                && std::abs(volNow->getPan() - 0.4f) < 0.05f;
            }
            appliedOk = applied && sigNow != nullptr
                        && sigNow->numerator.get() == 6 && sigNow->denominator.get() == 8
                        && foundLead;
        }
        check("Workflow S3 ProjectTemplates preserve time signature and track volume/pan", appliedOk);
    }

    // 5. WF-H7: SessionStateSerializer serializes stack folders in tracks and mixer
    {
        controller.resetToEmptyProject(host);
        deleteAllUserTracks(controller, edit);
        auto* a = controller.addAudioTrack("Sub A");
        auto* b = controller.addAudioTrack("Sub B");
        juce::Array<te::Track*> grp;
        if (a != nullptr) grp.add(a);
        if (b != nullptr) grp.add(b);
        auto* stack = TrackStacks::createStack(edit, grp, TrackStacks::Kind::audioSumming, "Sum Bus");
        bool stackSerOk = false;
        if (stack != nullptr) {
            const auto sid = stack->itemID.toString();
            const auto trJson = SessionStateSerializer::serializeTracks(edit, controller);
            const auto mxJson = SessionStateSerializer::serializeMixer(edit, controller);
            const auto trEntry = trJson.getProperty("byId", {}).getProperty(sid, {});
            const auto mxEntry = mxJson.getProperty("channels", {}).getProperty(sid, {});
            stackSerOk = trEntry.getProperty("kind", "").toString() == "stack"
                         && trEntry.getProperty("stackKind", "").toString() == "audioSumming"
                         && mxEntry.getProperty("kind", "").toString() == "stack";
        }
        check("Workflow S3 SessionStateSerializer includes user stack folders in tracks and mixer", stackSerOk);
    }

    // 6. New Project keeps nothing of the previous song's tempo map or sections.
    {
        controller.resetToEmptyProject(host);
        TempoMapController map(edit);
        const bool tempoSet = map.setTempoAtBeat(16.0, 90.0).ok;
        const bool meterSet = map.setSignatureAtBeat(32.0, 7, 8).ok;
        const bool sectionSet = MarkerController::add(edit, "Chorus", 8.0, 16.0).ok;
        const bool seeded = tempoSet && meterSet && sectionSet
                            && edit.tempoSequence.getNumTempos() > 1
                            && edit.tempoSequence.getNumTimeSigs() > 1
                            && ! MarkerController::getMarkers(edit).empty();

        controller.resetToEmptyProject(host);
        const auto* tempo = edit.tempoSequence.getTempo(0);
        const auto* sig = edit.tempoSequence.getTimeSig(0);
        check("Workflow New Project clears tempo changes, meter changes and markers",
              seeded && edit.tempoSequence.getNumTempos() == 1
                  && edit.tempoSequence.getNumTimeSigs() == 1
                  && MarkerController::getMarkers(edit).empty()
                  && tempo != nullptr && std::abs(tempo->getBpm() - 120.0) < 1.0e-6
                  && sig != nullptr && sig->numerator.get() == 4 && sig->denominator.get() == 4);
    }
}

} // namespace

void runWorkflowSelfTests(AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused(session);

    runTemplateTests(check);
    runAudioStackTests(check);
    runMidiStackTests(check);
    runPatternTests(check);
    runSmartTempoTests(check);
    runPianoRollDepthTests(check);
    runArrangeStackProjectionTests(check);
    runWaveS3WorkflowTests(check);
}

} // namespace kantus::tests
