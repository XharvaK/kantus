#include "tests/StudioBasicsSelfTests.h"

#include "engine/AudioDeviceSettings.h"
#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/RecordController.h"
#include "engine/UserSettingsStore.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ChannelStripComponent.h"

#include <array>
#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

class EditFixture {
public:
    explicit EditFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine))
    {
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }

private:
    std::unique_ptr<te::Edit> edit;
};

using TrackInput = ProjectController::TrackInput;

// ProjectController::kTakeCompClipProp is private; the tag is stored under this name.
const juce::Identifier kCompClipProp { "kantusTakeCompClip" };

bool sameInput(TrackInput a, TrackInput b)
{
    return a.channel == b.channel && a.stereo == b.stereo;
}

ProjectController::TakeInfo midiTake(const juce::String& name, int pitch)
{
    te::MidiList list;
    list.addNote(pitch, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
    return { name, {}, list.state.createCopy(), 1, 0.0, 4.0 };
}

/** A MIDI track holding one take folder of `count` takes (pitches 60, 62, 64 ...). */
juce::String makeFolder(ProjectController& pc, te::AudioTrack& track, int count)
{
    juce::String folderId;
    for (int i = 0; i < count; ++i)
        folderId = pc.addTakeToRegionFolder(track, folderId, midiTake("Take " + juce::String(i + 1), 60 + 2 * i),
                                            ProjectController::TakeFolderKind::midi);
    return folderId;
}

int compClipCount(te::AudioTrack& track)
{
    int count = 0;
    for (auto* clip : track.getClips())
        if (clip != nullptr && clip->state.getProperty(kCompClipProp, false))
            ++count;
    return count;
}

void testInputLabels(const CheckFn& check)
{
    check("StudioBasics_InputLabels",
          ProjectController::describeTrackInput({}) == "No Input"
              && ProjectController::describeTrackInput({ 0, false }) == "Input 1"
              && ProjectController::describeTrackInput({ 1, false }) == "Input 2"
              && ProjectController::describeTrackInput({ 0, true }) == "Input 1-2"
              && ProjectController::describeTrackInput({ 2, true }) == "Input 3-4");
}

void testInputIntent(AudioSession& session, const CheckFn& check)
{
    EditFixture fixture(session.getEngine());
    auto& edit = fixture.get();
    ProjectController pc(session.getEngine(), edit);
    auto* audio = pc.addAudioTrack("Input Audio");
    auto* midi = pc.addMidiTrack("Input MIDI");

    bool ok = audio != nullptr && midi != nullptr;
    if (ok) {
        const bool monoSet = pc.setTrackInput(*audio, { 1, false });
        const bool monoRead = sameInput(pc.getTrackInput(*audio), { 1, false });

        // A stereo pair starts on an even channel: Input 2 asked as stereo lands on Input 1-2.
        const bool stereoSet = pc.setTrackInput(*audio, { 1, true });
        const bool stereoRead = sameInput(pc.getTrackInput(*audio), { 0, true });

        const bool noneSet = pc.setTrackInput(*audio, {});
        const bool noneRead = pc.getTrackInput(*audio).isNone() && ! pc.isTrackInputBound(*audio);

        check("StudioBasics_InputMonoRoundTrip", monoSet && monoRead);
        check("StudioBasics_InputStereoRoundsToPair", stereoSet && stereoRead);
        check("StudioBasics_InputNone", noneSet && noneRead);

        // MIDI tracks keep the MIDI input path; an audio input is refused.
        check("StudioBasics_InputRefusedOnMidiTrack", ! pc.setTrackInput(*midi, { 0, false }));

        // The old entry point: an empty device clears; a device name Tracktion does not know
        // (New Tracks used to pass the interface name) still lands on the asked channel.
        pc.setTrackInputRouting(*audio, {}, 0, false);
        const bool routingNone = pc.getTrackInput(*audio).isNone();
        pc.setTrackInputRouting(*audio, "MOTU M Series", 1, false);
        const bool routingChannel = sameInput(pc.getTrackInput(*audio), { 1, false });
        check("StudioBasics_LegacyRoutingEmptyClears", routingNone);
        check("StudioBasics_LegacyRoutingInterfaceName", routingChannel);

        // One undo step per change: undo returns to the previous input.
        edit.getUndoManager().clearUndoHistory();
        pc.setTrackInput(*audio, { 0, false });
        edit.getUndoManager().beginNewTransaction();
        edit.undo();
        check("StudioBasics_InputChangeUndoes", sameInput(pc.getTrackInput(*audio), { 1, false }));
    }
    check("StudioBasics_InputFixture", ok);
}

void testDeleteUnusedTakes(AudioSession& session, const CheckFn& check)
{
    EditFixture fixture(session.getEngine());
    auto& edit = fixture.get();
    ProjectController pc(session.getEngine(), edit);
    auto* track = pc.addMidiTrack("Unused Takes");

    bool ok = track != nullptr;
    if (ok) {
        const auto folderId = makeFolder(pc, *track, 3);
        // Comp: take 1 for beats 0-2, take 3 for beats 2-4; take 2 is unused.
        pc.applyQuickSwipeComp(*track, folderId, 0, 0.0, 2.0);
        pc.applyQuickSwipeComp(*track, folderId, 2, 2.0, 4.0);

        edit.getUndoManager().beginNewTransaction();
        const int removed = pc.deleteUnusedTakes(*track, folderId);
        const auto info = pc.getTakeFolder(*track, folderId);

        bool remapped = false;
        if (info.has_value() && info->takes.size() == 2) {
            bool sawFirst = false, sawThird = false, outOfRange = false;
            for (const auto& seg : info->compSegments) {
                if (seg.takeIndex < 0 || seg.takeIndex >= 2)
                    outOfRange = true;
                else if (seg.takeIndex == 0 && seg.startBeat < 1.0)
                    sawFirst = true;
                else if (seg.takeIndex == 1 && seg.startBeat >= 1.9)
                    sawThird = true;
            }
            remapped = sawFirst && sawThird && ! outOfRange
                       && info->takes[0].name == "Take 1" && info->takes[1].name == "Take 3";
        }
        check("StudioBasics_DeleteUnusedTakesRemoves", removed == 1);
        check("StudioBasics_DeleteUnusedTakesRemapsComp", remapped);

        edit.getUndoManager().beginNewTransaction();
        edit.undo();
        const auto restored = pc.getTakeFolder(*track, folderId);
        check("StudioBasics_DeleteUnusedTakesUndoes", restored.has_value() && restored->takes.size() == 3);
    }
    check("StudioBasics_UnusedFixture", ok);
}

void testDeleteTake(AudioSession& session, const CheckFn& check)
{
    EditFixture fixture(session.getEngine());
    auto& edit = fixture.get();
    ProjectController pc(session.getEngine(), edit);
    auto* track = pc.addMidiTrack("Delete Take");

    bool ok = track != nullptr;
    if (ok) {
        const auto folderId = makeFolder(pc, *track, 2);
        edit.getUndoManager().beginNewTransaction();
        const bool deleted = pc.deleteTake(*track, folderId, 1);
        const auto info = pc.getTakeFolder(*track, folderId);
        const bool oneLeft = info.has_value() && info->takes.size() == 1 && info->takes[0].name == "Take 1"
                             && info->activeTakeIndex == 0;
        check("StudioBasics_DeleteTakeKeepsOthers", deleted && oneLeft);

        // Deleting the last take removes the folder and the clip it played through.
        edit.getUndoManager().beginNewTransaction();
        const bool lastDeleted = pc.deleteTake(*track, folderId, 0);
        check("StudioBasics_DeleteLastTakeRemovesFolder",
              lastDeleted && pc.getTakeFolders(*track).empty() && compClipCount(*track) == 0);

        check("StudioBasics_DeleteTakeOutOfRange", ! pc.deleteTake(*track, folderId, 0));
    }
    check("StudioBasics_DeleteTakeFixture", ok);
}

void testDeleteTakeFolder(AudioSession& session, const CheckFn& check)
{
    EditFixture fixture(session.getEngine());
    auto& edit = fixture.get();
    ProjectController pc(session.getEngine(), edit);
    auto* track = pc.addMidiTrack("Delete Folder");

    bool ok = track != nullptr;
    if (ok) {
        const auto folderId = makeFolder(pc, *track, 2);
        const int clipsBefore = compClipCount(*track);

        edit.getUndoManager().beginNewTransaction();
        const bool deleted = pc.deleteTakeFolder(*track, folderId);
        check("StudioBasics_DeleteFolderRemovesFolderAndComp",
              clipsBefore > 0 && deleted && pc.getTakeFolders(*track).empty() && compClipCount(*track) == 0);

        edit.getUndoManager().beginNewTransaction();
        edit.undo();
        const auto restored = pc.getTakeFolder(*track, folderId);
        check("StudioBasics_DeleteFolderUndoes",
              restored.has_value() && restored->takes.size() == 2 && compClipCount(*track) == clipsBefore);
    }
    check("StudioBasics_DeleteFolderFixture", ok);
}

void testMonitoringIsTheIButton(AudioSession& session, const CheckFn& check)
{
    EditFixture fixture(session.getEngine());
    auto& edit = fixture.get();
    ProjectController pc(session.getEngine(), edit);
    auto* audio = pc.addAudioTrack("Monitor Audio");

    check("StudioBasics_AutoInputMonitoringOffByDefault", ! RecordController::isAutoInputMonitoringEnabled(edit));

    bool ok = audio != nullptr;
    if (ok) {
        pc.setTrackArmed(*audio, true);
        const bool armDoesNotLightI = ! pc.isTrackMonitoring(*audio);
        pc.setTrackMonitoring(*audio, true);
        const bool iTurnsOn = pc.isTrackMonitoring(*audio);
        pc.setTrackMonitoring(*audio, false);
        const bool iTurnsOffWhileArmed = ! pc.isTrackMonitoring(*audio);
        pc.setTrackMonitoring(*audio, true);
        pc.setTrackArmed(*audio, false);
        const bool disarmKeepsI = pc.isTrackMonitoring(*audio);

        check("StudioBasics_ArmDoesNotLightI", armDoesNotLightI);
        check("StudioBasics_IOnWhileArmed", iTurnsOn);
        check("StudioBasics_IOffWhileArmed", iTurnsOffWhileArmed);
        check("StudioBasics_DisarmKeepsI", disarmKeepsI);
    }
    check("StudioBasics_MonitorFixture", ok);
}

void testAudioDevicePresets(const CheckFn& check)
{
    const auto motu = AudioDeviceSettings::vendorAsioPresetFromNames("ASIO", { "ASIO4ALL v2", "MOTU M Series" });
    check("StudioBasics_AsioPresetPicksMotu",
          motu.deviceType == "ASIO" && motu.inputDevice == "MOTU M Series" && motu.outputDevice == "MOTU M Series"
              && motu.sampleRate == 48000.0 && motu.bufferSize == 128);

    check("StudioBasics_AsioPresetSkipsWrappers",
          ! AudioDeviceSettings::vendorAsioPresetFromNames("ASIO", { "ASIO4ALL v2", "FlexASIO", "Voicemeeter AUX Virtual ASIO" }).isValid());

    const auto other = AudioDeviceSettings::vendorAsioPresetFromNames("ASIO", { "FL Studio ASIO", "Focusrite USB ASIO" });
    check("StudioBasics_AsioPresetTakesHardwareDriver", other.inputDevice == "Focusrite USB ASIO");

    // The inventory merges every driver type's names; the MOTU preset must not pair the ASIO
    // type with Windows device names (that setup failed and left Kantus on the fallback).
    AudioDeviceInventory inventory;
    inventory.deviceTypes = { "Windows Audio", "Windows Audio (Exclusive Mode)", "DirectSound", "ASIO" };
    inventory.outputNames = { "Out 1-2 (MOTU M Series)", "Philips FTV (NVIDIA High Definition Audio)", "MOTU M Series" };
    inventory.inputNames = { "In 1-2 (MOTU M Series)", "Microphone (C922 Pro Stream Webcam)", "MOTU M Series" };
    const auto quick = AudioDeviceSettings::motuQuickPreset(inventory);
    check("StudioBasics_MotuQuickPresetIsWindowsAudio",
          quick.deviceType == "Windows Audio" && quick.outputDevice == "Out 1-2 (MOTU M Series)"
              && quick.inputDevice == "In 1-2 (MOTU M Series)");
}

void testSettingsFileMigration(const CheckFn& check)
{
    const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                         .getChildFile("KantusSettingsMigrate_" + juce::String(juce::Time::currentTimeMillis()));
    dir.createDirectory();
    const auto legacy = dir.getChildFile("settings.xml");
    const auto target = dir.getChildFile("kantus-settings.xml");

    // Tracktion's file (the same name on Windows) is never copied.
    legacy.replaceWithText("<?xml version=\"1.0\"?>\n<PROPERTIES><VALUE name=\"a\" val=\"1\"/></PROPERTIES>\n");
    const bool skipsTracktion = ! UserSettingsStore::migrateLegacyFile(legacy, target) && ! target.existsAsFile();

    legacy.replaceWithText("<?xml version=\"1.0\"?>\n<KANTUS_SETTINGS version=\"1\"><AUDIO deviceType=\"ASIO\"/></KANTUS_SETTINGS>\n");
    const bool copiesKantus = UserSettingsStore::migrateLegacyFile(legacy, target)
                              && UserSettingsStore::readChildCopy(target, "AUDIO") != nullptr;

    legacy.replaceWithText("<?xml version=\"1.0\"?>\n<KANTUS_SETTINGS version=\"1\"><OTHER/></KANTUS_SETTINGS>\n");
    const bool keepsExisting = ! UserSettingsStore::migrateLegacyFile(legacy, target)
                               && UserSettingsStore::readChildCopy(target, "AUDIO") != nullptr;

    check("StudioBasics_SettingsMigrationSkipsTracktionFile", skipsTracktion);
    check("StudioBasics_SettingsMigrationCopiesKantusFile", copiesKantus);
    check("StudioBasics_SettingsMigrationKeepsNewFile", keepsExisting);
    check("StudioBasics_SettingsFileIsNotTracktions",
          ! UserSettingsStore::getDefaultFile().getFileName().equalsIgnoreCase("Settings.xml"));
    dir.deleteRecursively();
}

void testTakeLevelHint(const CheckFn& check)
{
    auto fromDb = [](float db) { return juce::Decibels::decibelsToGain(db); };
    check("StudioBasics_TakeLevelUnknownIsSilent", RecordController::describeTakeLevel(-1.0f).isEmpty());
    check("StudioBasics_TakeWithNothingInIt", RecordController::describeTakeLevel(0.0f).startsWith("Nothing was heard"));
    check("StudioBasics_TakeLevelGoodIsSilent", RecordController::describeTakeLevel(fromDb(-12.0f)).isEmpty());
    check("StudioBasics_TakeLevelQuiet", RecordController::describeTakeLevel(fromDb(-30.0f)).contains("quiet"));
    check("StudioBasics_TakeLevelClipped", RecordController::describeTakeLevel(1.0f).contains("clipped"));
    check("StudioBasics_TakeLevelJustUnderClip", RecordController::describeTakeLevel(fromDb(-0.5f)).isEmpty());
}

void testS15InputFormatAndMeter(const CheckFn& check)
{
    AudioSession hosted(false);
    juce::String hostedErr;
    const bool started = hosted.startHostedAudio(48000.0, 256, &hostedErr);
    auto& edit = hosted.getEdit();
    auto& pc = hosted.getProjectController();

    te::AudioTrack* track0 = nullptr;
    for (auto* t : te::getAudioTracks(edit)) {
        if (t != nullptr && ! ProjectController::isMidiTrack(*t) && ! ProjectController::isAuxBusTrack(*t)) {
            track0 = t;
            break;
        }
    }

    bool defaultMonoOk = false;
    bool offSilentOk = false;
    bool buttonLayoutOk = false;
    bool clickToggleOk = false;
    bool longPressChoicesOk = false;
    bool sineMeterOk = false;
    bool decayOk = false;
    bool clipLatchedOk = false;
    bool clipPersistsOk = false;
    bool clipClearsOk = false;
    bool iOnlyChannelOk = false;
    bool stereoChannelOk = false;

    if (started && track0 != nullptr) {
        const auto initInput = pc.getTrackInput(*track0);
        defaultMonoOk = (initInput.channel == 0) && !initInput.stereo
                        && !pc.isTrackArmed(*track0) && !pc.isTrackMonitoring(*track0)
                        && !RecordController::isAutoInputMonitoringEnabled(edit);

        std::array<float, AudioSession::kMaxInputMeterChannels> hwPeaks {};
        std::array<bool, AudioSession::kMaxInputMeterChannels> hwClips {};
        hosted.consumeHardwareInputPeaks(hwPeaks, hwClips);

        auto feedBlock = [&](float ampL, float ampR, bool impulseL = false) {
            juce::AudioBuffer<float> buf(2, 256);
            juce::MidiBuffer midi;
            for (int i = 0; i < 256; ++i) {
                const float ph = static_cast<float>(std::sin(2.0 * juce::MathConstants<double>::pi * 1000.0 * i / 48000.0));
                buf.setSample(0, i, impulseL && i == 64 ? 1.0f : ampL * ph);
                buf.setSample(1, i, ampR * ph);
            }
            hosted.processHostedBlock(buf, midi);
        };

        // Both R and I off: meter must stay inactive.
        feedBlock(0.25f, 0.0f);
        hosted.consumeHardwareInputPeaks(hwPeaks, hwClips);
        const auto rOff = hosted.readTrackInputLevel(*track0, hwPeaks, hwClips);
        offSilentOk = !rOff.active && rOff.peakL == 0.0f && !rOff.clipped;

        // UI Mono/Stereo button placement, toggle click, and long-press choices (Mono/Stereo/Left/Right).
        NormaLookAndFeel laf;
        ChannelStripComponent strip(edit, hosted.getPluginHostManager(), pc, laf, false);
        strip.setTrack(track0);
        strip.setBounds(0, 0, 128, 560);
        strip.resized();

        const auto fmtRect = strip.getInputFormatBoundsForTest();
        const auto slotRect = strip.getInputSlotBoundsForTest();
        buttonLayoutOk = !fmtRect.isEmpty() && !slotRect.isEmpty() && !fmtRect.intersects(slotRect);

        strip.toggleInputMonoStereoForTest();
        const auto afterFirst = pc.getTrackInput(*track0);
        strip.toggleInputMonoStereoForTest();
        const auto afterSecond = pc.getTrackInput(*track0);
        clickToggleOk = (afterFirst.channel == 0 && afterFirst.stereo)
                        && (afterSecond.channel == 0 && !afterSecond.stereo);

        strip.applyInputFormatChoiceForTest(2); // Stereo
        const bool chStereo = pc.getTrackInput(*track0).channel == 0 && pc.getTrackInput(*track0).stereo;
        strip.applyInputFormatChoiceForTest(4); // Right (ch 1)
        pc.reapplyTrackInputs();
        const bool chRight = pc.getTrackInput(*track0).channel == 1 && !pc.getTrackInput(*track0).stereo;
        strip.applyInputFormatChoiceForTest(3); // Left (ch 0)
        const bool chLeft = pc.getTrackInput(*track0).channel == 0 && !pc.getTrackInput(*track0).stereo;
        strip.applyInputFormatChoiceForTest(1); // Mono
        const bool chMono = pc.getTrackInput(*track0).channel == 0 && !pc.getTrackInput(*track0).stereo;
        longPressChoicesOk = chStereo && chRight && chLeft && chMono;

        // Arm R (I remains OFF), feed mono 1kHz sine -> decay -> 0 dBFS impulse -> reset clip.
        pc.setTrackArmed(*track0, true);
        const bool armedWithoutMonitoring = pc.isTrackArmed(*track0) && !pc.isTrackMonitoring(*track0);

        for (int b = 0; b < 4; ++b) {
            feedBlock(0.25f, 0.0f);
            hosted.consumeHardwareInputPeaks(hwPeaks, hwClips);
            const auto r = hosted.readTrackInputLevel(*track0, hwPeaks, hwClips);
            strip.setInputMeterLevels(r.peakL, r.peakR, r.clipped, r.active, r.stereo);
        }
        const float activePeak = strip.getMeterPeakLForTest();
        sineMeterOk = armedWithoutMonitoring && strip.isInputMeterActiveForTest()
                      && !strip.isInputMeterStereoForTest()
                      && activePeak > 0.3f && !strip.isClipLatchedForTest();

        for (int tick = 0; tick < 30; ++tick) {
            feedBlock(0.0f, 0.0f);
            hosted.consumeHardwareInputPeaks(hwPeaks, hwClips);
            const auto r = hosted.readTrackInputLevel(*track0, hwPeaks, hwClips);
            strip.setInputMeterLevels(r.peakL, r.peakR, r.clipped, r.active, r.stereo);
        }
        decayOk = strip.getMeterPeakLForTest() < activePeak * 0.25f;

        feedBlock(0.0f, 0.0f, true); // 0 dBFS single-sample impulse on ch 0
        hosted.consumeHardwareInputPeaks(hwPeaks, hwClips);
        const auto rClip = hosted.readTrackInputLevel(*track0, hwPeaks, hwClips);
        strip.setInputMeterLevels(rClip.peakL, rClip.peakR, rClip.clipped, rClip.active, rClip.stereo);
        clipLatchedOk = rClip.clipped && strip.isClipLatchedForTest();

        for (int tick = 0; tick < 30; ++tick) {
            feedBlock(0.0f, 0.0f);
            hosted.consumeHardwareInputPeaks(hwPeaks, hwClips);
            const auto r = hosted.readTrackInputLevel(*track0, hwPeaks, hwClips);
            strip.setInputMeterLevels(r.peakL, r.peakR, r.clipped, r.active, r.stereo);
        }
        clipPersistsOk = strip.isClipLatchedForTest();
        strip.resetMeterClip();
        clipClearsOk = !strip.isClipLatchedForTest();

        // R off, I on: verify ch 1 does not bleed into mono Left (ch 0), and Right/Stereo track inputs work.
        pc.setTrackArmed(*track0, false);
        pc.setTrackMonitoring(*track0, true);
        feedBlock(0.0f, 0.35f);
        hosted.consumeHardwareInputPeaks(hwPeaks, hwClips);
        const auto rLeft = hosted.readTrackInputLevel(*track0, hwPeaks, hwClips);

        strip.applyInputFormatChoiceForTest(4); // Right (ch 1)
        feedBlock(0.0f, 0.35f);
        hosted.consumeHardwareInputPeaks(hwPeaks, hwClips);
        const auto rRight = hosted.readTrackInputLevel(*track0, hwPeaks, hwClips);
        iOnlyChannelOk = rLeft.active && rLeft.peakL < 0.001f
                         && rRight.active && !rRight.stereo && rRight.peakL > 0.30f;

        strip.applyInputFormatChoiceForTest(2); // Stereo (ch 0 & 1)
        feedBlock(0.35f, 0.15f);
        hosted.consumeHardwareInputPeaks(hwPeaks, hwClips);
        const auto rStereo = hosted.readTrackInputLevel(*track0, hwPeaks, hwClips);
        stereoChannelOk = rStereo.active && rStereo.stereo
                          && rStereo.peakL > 0.30f
                          && rStereo.peakR > 0.12f && rStereo.peakR < 0.20f;
    }

    hosted.stopHostedAudio();

    check("S1.5_DefaultMonoInput", started && defaultMonoOk && offSilentOk);
    check("S1.5_MonoStereoButtonAndLongPress", buttonLayoutOk && clickToggleOk && longPressChoicesOk);
    check("S1.5_InputMeterSineDecayAndClipLatch",
          sineMeterOk && decayOk && clipLatchedOk && clipPersistsOk && clipClearsOk);
    check("S1.5_InputMeterWorksWithIOnlyAndIsolatesChannels", iOnlyChannelOk && stereoChannelOk);
}

} // namespace

void runStudioBasicsSelfTests(AudioSession& session, const CheckFn& check)
{
    testInputLabels(check);
    testInputIntent(session, check);
    testDeleteUnusedTakes(session, check);
    testDeleteTake(session, check);
    testDeleteTakeFolder(session, check);
    testTakeLevelHint(check);
    testMonitoringIsTheIButton(session, check);
    testAudioDevicePresets(check);
    testSettingsFileMigration(check);
    testS15InputFormatAndMeter(check);
}

} // namespace kantus::tests
