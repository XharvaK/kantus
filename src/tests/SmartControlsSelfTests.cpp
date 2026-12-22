#include "tests/SmartControlsSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/AutomationController.h"
#include "engine/CommandService.h"
#include "engine/MixSnapshotController.h"
#include "engine/PatchLibrary.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/SmartControls.h"
#include "engine/UndoScope.h"
#include "engine/UserSettingsStore.h"
#include "engine/commands/CommandSchemaHelpers.h"
#include "ui/CommandRegistry.h"
#include "ui/KeyCommandsWindow.h"
#include "engine/TrackStacks.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/RightPaneHost.h"
#include "ui/SmartControlsPanel.h"
#include "tests/RtAllocationProbe.h"

#include <cmath>

namespace kantus::tests {

namespace {

namespace te = tracktion;

bool nearValue(float actual, float expected, float tolerance = 1.0e-4f)
{
    return std::abs(actual - expected) <= tolerance;
}

/** Keeps the user patch root on a temp folder and restores the real root afterwards. */
struct PatchRootGuard {
    PatchRootGuard()
    {
        root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                   .getChildFile("KantusJ01Patches_" + juce::String(juce::Time::currentTimeMillis()));
        root.createDirectory();
        PatchLibrary::setUserPatchesRootForTests(root);
    }

    ~PatchRootGuard()
    {
        PatchLibrary::setUserPatchesRootForTests({});
        root.deleteRecursively();
    }

    juce::File root;
};

/** The EQ, the compressor, the limiter and the gain effect keep their settings in atomics. Automation,
    knobs, Auris, Undo and the saved mixes reach them through linked parameters. */
void checkLinkedSettings(AudioSession& session, te::AudioTrack& track, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& host = session.getPluginHostManager();

    auto* eq = dynamic_cast<ChannelEqPlugin*>(host.insertBuiltInOnTrack(track, ChannelEqPlugin::xmlTypeName).get());
    auto* compressor = dynamic_cast<ChannelDynamicsPlugin*>(
        host.insertBuiltInOnTrack(track, ChannelDynamicsPlugin::xmlTypeName).get());
    auto* gain = dynamic_cast<UtilityTunerPlugin*>(host.insertBuiltInOnTrack(track, UtilityTunerPlugin::xmlTypeName).get());
    if (eq == nullptr || compressor == nullptr || gain == nullptr) {
        check("Linked settings: the effects are there", false);
        return;
    }

    const auto lowGain = eq->getAutomatableParameterByID("b1_gain");
    const auto lowFrequency = eq->getAutomatableParameterByID("b1_freq");
    const auto threshold = compressor->getAutomatableParameterByID("thresholdDb");
    const auto level = gain->getAutomatableParameterByID("gainDb");
    check("Linked settings: the EQ has 18, the compressor 7 and the gain effect 2",
          eq->getNumAutomatableParameters() == 18 && compressor->getNumAutomatableParameters() == 7
              && gain->getNumAutomatableParameters() == 2 && lowGain != nullptr && lowFrequency != nullptr
              && threshold != nullptr && level != nullptr);
    if (lowGain == nullptr || lowFrequency == nullptr || threshold == nullptr || level == nullptr)
        return;

    check("Linked settings: they start at the effect's own values and read well ('" + lowFrequency->getCurrentValueAsString()
              + "', '" + threshold->getCurrentValueAsString() + "', '" + lowGain->getParameterName() + "')",
          nearValue(lowFrequency->getCurrentValue(), 100.0f) && lowFrequency->getCurrentValueAsString() == "100 Hz"
              && threshold->getCurrentValueAsString() == "-18.0 dB" && lowGain->getParameterName() == "Low Shelf Gain");

    // By a knob, with Undo and Redo.
    undo::beginTransaction(edit, "Knob 1");
    lowGain->setParameter(6.0f, juce::sendNotificationSync);
    threshold->setParameter(-30.0f, juce::sendNotificationSync);
    undo::sealOpenTransaction(edit);
    const bool moved = nearValue(eq->getBand(1).gainDb, 6.0f) && nearValue(compressor->getThresholdDb(), -30.0f)
                       && nearValue(static_cast<float>(eq->state.getProperty("b1_gain")), 6.0f);
    controller.undo();
    const bool undone = nearValue(eq->getBand(1).gainDb, 0.0f) && nearValue(lowGain->getCurrentValue(), 0.0f)
                        && nearValue(compressor->getThresholdDb(), -18.0f) && nearValue(threshold->getCurrentValue(), -18.0f);
    controller.redo();
    const bool redone = nearValue(eq->getBand(1).gainDb, 6.0f) && nearValue(threshold->getCurrentValue(), -30.0f);
    check("Linked settings: a knob moves the EQ and the compressor, and Undo and Redo carry both", moved && undone && redone);

    // By the effect's own window.
    auto band = eq->getBand(1);
    band.gainDb = -4.0f;
    band.freqHz = 180.0f;
    eq->setBand(1, band);
    gain->setGainDb(3.0f);
    check("Linked settings: the parameter follows the effect's window",
          nearValue(lowGain->getCurrentValue(), -4.0f) && nearValue(lowFrequency->getCurrentValue(), 180.0f, 0.01f)
              && nearValue(level->getCurrentValue(), 3.0f));

    // By automation: the effect hears it, its other fields stay, and the song keeps no trace of it.
    AutomationController automation(edit);
    automation.addPoint(*lowGain, 0.0, lowGain->valueRange.convertTo0to1(-12.0f));
    automation.addPoint(*lowGain, 8.0, lowGain->valueRange.convertTo0to1(12.0f));
    lowGain->updateToFollowCurve(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0)));
    const float halfway = eq->getBand(1).gainDb;
    lowGain->updateToFollowCurve(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0)));
    const float atEnd = eq->getBand(1).gainDb;
    check("Linked settings: automation moves an EQ band (" + juce::String(halfway, 1) + " dB, then " + juce::String(atEnd, 1) + " dB)",
          std::abs(halfway) < 1.0f && nearValue(atEnd, 12.0f, 0.1f) && nearValue(eq->getBand(1).freqHz, 180.0f, 0.01f));
    automation.clearAll(track);

    // A saved mix keeps the shape of a band and the switches as well.
    MixSnapshotController mixes(edit);
    band = eq->getBand(1);
    band.gainDb = 5.0f;
    band.type = ChannelEqPlugin::Peak;
    eq->setBand(1, band);
    compressor->setThresholdDb(-24.0f);
    compressor->setGateEnabled(true);
    mixes.save("Linked A", std::nullopt);
    eq->setBand(1, ChannelEqPlugin::makeDefaultBand(1));
    compressor->setThresholdDb(-6.0f);
    compressor->setGateEnabled(false);
    mixes.save("Linked B", std::nullopt);
    mixes.recall("Linked A");
    const bool recalled = nearValue(eq->getBand(1).gainDb, 5.0f) && eq->getBand(1).type == ChannelEqPlugin::Peak
                          && nearValue(compressor->getThresholdDb(), -24.0f) && compressor->getGateEnabled()
                          && nearValue(threshold->getCurrentValue(), -24.0f);
    controller.undo();
    const bool back = nearValue(eq->getBand(1).gainDb, 0.0f) && eq->getBand(1).type == ChannelEqPlugin::LowShelf
                      && nearValue(compressor->getThresholdDb(), -6.0f) && ! compressor->getGateEnabled();
    check("Linked settings: a saved mix brings the EQ and the compressor back, and Undo leaves it again", recalled && back);

    for (te::Plugin* plugin : { static_cast<te::Plugin*>(eq), static_cast<te::Plugin*>(compressor), static_cast<te::Plugin*>(gain) })
        plugin->deleteFromParent();
}

void runJ01Checks(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& undoManager = edit.getUndoManager();

    auto* track = controller.addAudioTrack("J01 Smart Controls");
    auto* volume = track != nullptr ? track->getVolumePlugin() : nullptr;

    const bool parametersReady = track != nullptr && volume != nullptr
                                 && volume->volParam != nullptr && volume->panParam != nullptr;
    check("J01 the test track has volume and pan parameters", parametersReady);

    if (! parametersReady)
        return;

    const auto volStart = volume->volume.get();
    const auto panStart = volume->panParam->valueRange.convertTo0to1(volume->pan.get());

    auto panNormalised = [volume] {
        return volume->panParam->valueRange.convertTo0to1(volume->pan.get());
    };

    SmartControlMapping volMap;
    volMap.parameterId = volume->volParam->paramID;
    volMap.pluginId = volume->itemID.toString();
    volMap.minNormalised = 0.2f;
    volMap.maxNormalised = 0.8f;
    volMap.curve = 0.5f;

    SmartControlMapping panMap;
    panMap.parameterId = volume->panParam->paramID;
    panMap.pluginId = volume->itemID.toString();
    panMap.minNormalised = 0.0f;
    panMap.maxNormalised = 0.5f;
    panMap.curve = 0.5f;

    const bool mapped = SmartControls::mapParameter(edit, *track, 1, volMap)
                        && SmartControls::mapParameter(edit, *track, 1, panMap);
    check("J01 two parameters map to macro 1", mapped
              && SmartControls::readMacro(*track, 1).mappings.size() == 2);

    const auto storedMacro = SmartControls::readMacro(*track, 1);
    check("J01 the mapped ranges are stored on the track", storedMacro.mappings.size() == 2
              && nearValue(storedMacro.mappings[0].minNormalised, 0.2f)
              && nearValue(storedMacro.mappings[0].maxNormalised, 0.8f));

    undo::sealOpenTransaction(edit);
    undoManager.clearUndoHistory();

    SmartControls::beginGesture(edit, *track, 1);
    SmartControls::setMacroValue(edit, *track, 1, 0.25f);
    SmartControls::setMacroValue(edit, *track, 1, 1.0f);
    SmartControls::endGesture(edit);

    const float volumeAfter = volume->volume.get();
    const float panAfter = panNormalised();

    check("J01 macro 1 scales volume to its configured maximum (" + juce::String(volumeAfter, 4) + ")",
          nearValue(volumeAfter, 0.8f));
    check("J01 macro 1 scales pan to its configured maximum (" + juce::String(panAfter, 4) + ")",
          nearValue(panAfter, 0.5f));

    const auto undoDescriptions = undoManager.getUndoDescriptions();
    check("J01 the whole gesture is one undo step ('" + undoDescriptions.joinIntoString(" | ") + "')",
          undoDescriptions.size() == 1);

    undoManager.undo();

    const float volumeRestored = volume->volume.get();
    const float panRestored = panNormalised();

    check("J01 one undo restores both mapped parameters (volume "
              + juce::String(volumeRestored, 4) + " from " + juce::String(volStart, 4)
              + ", pan " + juce::String(panRestored, 4) + " from " + juce::String(panStart, 4)
              + ", undo rows " + juce::String(undoDescriptions.size()) + ")",
          nearValue(volumeRestored, volStart) && nearValue(panRestored, panStart));

    // The same on an effect's own setting, by the knob and straight on the setting.
    if (auto inserted = session.getPluginHostManager().insertBuiltInOnTrack(*track, StudioDrivePlugin::xmlTypeName)) {
        auto* drive = inserted->getAutomatableParameterByID("drive").get();
        const float driveStart = drive->getCurrentValue();

        SmartControlMapping driveMap;
        driveMap.parameterId = drive->paramID;
        driveMap.pluginId = inserted->itemID.toString();
        SmartControls::mapParameter(edit, *track, 4, driveMap);
        undo::sealOpenTransaction(edit);

        SmartControls::applyMacroOnce(edit, *track, 4, 1.0f, {});
        const float driveTurned = drive->getCurrentValue();
        controller.undo();
        check("J01 one undo takes back a knob move on an effect (" + juce::String(driveStart, 1) + " -> "
                  + juce::String(driveTurned, 1) + " -> " + juce::String(drive->getCurrentValue(), 1) + ")",
              nearValue(driveTurned, 100.0f) && nearValue(drive->getCurrentValue(), driveStart));

        undo::beginTransaction(edit, "Adjust Drive");
        drive->setNormalisedParameter(0.9f, juce::sendNotificationSync);
        undo::sealOpenTransaction(edit);
        const float dragged = drive->getCurrentValue();
        controller.undo();
        const float undone = drive->getCurrentValue();
        controller.redo();
        const float redone = drive->getCurrentValue();
        controller.undo();
        check("J01 undo and redo carry a move in the effect's window (" + juce::String(dragged, 1) + " -> "
                  + juce::String(undone, 1) + " -> " + juce::String(redone, 1) + ")",
              nearValue(dragged, 90.0f) && nearValue(undone, driveStart) && nearValue(redone, 90.0f)
                  && nearValue(drive->getCurrentValue(), driveStart));
    }

    checkLinkedSettings(session, *track, check);

    // A summing stack has no native macro parameters, so its macros live in the track state.
    auto* child = controller.addAudioTrack("J01 Stack Child");
    auto* childVolume = child != nullptr ? child->getVolumePlugin() : nullptr;
    juce::Array<te::Track*> stackTracks;
    if (child != nullptr)
        stackTracks.add(child);
    auto* folder = controller.createTrackStack(stackTracks, true, "J01 Stack");

    check("J01 a summing stack stores eight macros",
          folder != nullptr && SmartControls::readMacros(*folder).size() == 8);

    if (folder != nullptr && childVolume != nullptr && childVolume->volParam != nullptr) {
        SmartControlMapping stackMap;
        stackMap.parameterId = childVolume->volParam->paramID;
        stackMap.pluginId = childVolume->itemID.toString();
        stackMap.minNormalised = 0.1f;
        stackMap.maxNormalised = 0.9f;

        const bool stackMapped = SmartControls::mapParameter(edit, *folder, 2, stackMap);
        const bool stackSet = SmartControls::applyMacroOnce(edit, *folder, 2, 1.0f,
                                                            "Smart Control 2");
        const float childVolumeAfter = childVolume->volParam->getCurrentNormalisedValue();

        check("J01 a summing stack macro moves a mapped child parameter ("
                  + juce::String(childVolumeAfter, 4) + ")",
              stackMapped && stackSet && nearValue(childVolumeAfter, 0.9f));
    }

    //==============================================================================
    // Commands: list, map and set run end to end through CommandService.
    using namespace commands;

    CommandService service(session);

    auto listArgs = makeObject();
    setProp(listArgs, "trackId", track->itemID.toString());
    const auto listed = service.execute("kantus.smart.list", listArgs);

    bool listOk = listed.status == "applied";

    if (auto* readback = listed.readback.getDynamicObject()) {
        const auto* rows = readback->getProperty("tracks").getArray();
        const auto* first = rows != nullptr && ! rows->isEmpty()
                                ? rows->getFirst().getDynamicObject()
                                : nullptr;
        const auto* macros = first != nullptr ? first->getProperty("macros").getArray() : nullptr;
        listOk = listOk && macros != nullptr
                 && static_cast<int>(macros->size()) == SmartControls::kMacroCount;
    } else {
        listOk = false;
    }

    check("J01 kantus.smart.list reports all eight macros", listOk);

    auto mapArgs = makeObject();
    setProp(mapArgs, "trackId", track->itemID.toString());
    setProp(mapArgs, "macro", 3);
    setProp(mapArgs, "parameterId", volume->panParam->paramID);
    setProp(mapArgs, "pluginId", volume->itemID.toString());
    setProp(mapArgs, "min", 0.25);
    setProp(mapArgs, "max", 0.75);
    const auto mappedResult = service.execute("kantus.smart.map", mapArgs);

    check("J01 kantus.smart.map stores the mapping ('" + mappedResult.status + "')",
          mappedResult.status == "applied_verified"
              && SmartControls::readMacro(*track, 3).mappings.size() == 1);

    auto setArgs = makeObject();
    setProp(setArgs, "trackId", track->itemID.toString());
    setProp(setArgs, "macro", 3);
    setProp(setArgs, "value", 0.0);
    const auto setResult = service.execute("kantus.smart.set", setArgs);

    check("J01 kantus.smart.set moves the mapped parameter ('" + setResult.status + "')",
          setResult.status == "applied_verified" && nearValue(panNormalised(), 0.25f));

    if (auto* readback = setResult.readback.getDynamicObject()) {
        const auto* macros = readback->getProperty("macros").getArray();
        check("J01 kantus.smart.set returns the macro readback", macros != nullptr
                  && static_cast<int>(macros->size()) == SmartControls::kMacroCount);
    }

    //==============================================================================
    // Norma panel in the right pane.
    NormaLookAndFeel laf;
    RightPaneHost host(edit, controller, laf);
    host.setSize(360, 760);
    host.openPane(RightPaneHost::Pane::smartControls);

    auto* panel = host.getSmartControlsPanel();
    check("J01 the right pane hosts a Smart Controls panel",
          panel != nullptr && panel->getMacroCountForTest() == SmartControls::kMacroCount);

    if (panel != nullptr) {
        panel->selectTrack(track->itemID.toString());
        panel->setMacroValueForTest(1, 0.0f);
        check("J01 a panel knob moves the mapped parameters ("
                  + juce::String(volume->volume.get(), 4) + ")",
              nearValue(volume->volume.get(), 0.2f)
                  && panel->getMacroNameForTest(1) == "Knob 1");

        const auto image = panel->createComponentSnapshot(panel->getLocalBounds(), true);
        const auto snapshot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile("KantusSmartControlsPanel.png");
        juce::PNGImageFormat png;
        bool wrote = false;

        if (auto stream = std::unique_ptr<juce::FileOutputStream>(snapshot.createOutputStream()))
            wrote = png.writeImageToStream(image, *stream);

        check("J01 the panel renders a snapshot (" + snapshot.getFullPathName() + ")",
              wrote && image.isValid() && image.getWidth() > 0);
    }

    //==============================================================================
    // Patch persistence: the user .kpatch carries the macros and their mappings.
    PatchRootGuard patchRoot;
    SavePatchOptions options;
    options.name = "J01 Smart Patch";
    juce::String saveError;
    const auto saved = PatchLibrary().savePatchFromTrack(edit, *track, options, &saveError);
    const auto patchText = saved.file.existsAsFile() ? saved.file.loadFileAsString() : juce::String();

    check("J01 a user .kpatch stores smartControls",
          saved.file.existsAsFile() && patchText.contains("\"smartControls\""));

    PatchInfo info;
    juce::String parseError;
    const bool parsed = PatchLibrary::parsePatch(patchText, saved.file, info, &parseError);
    check("J01 the .kpatch parses its smartControls document ('" + parseError + "')",
          parsed && info.smartControls.isObject());

    auto* target = controller.addAudioTrack("J01 Patch Target");
    auto* targetVolume = target != nullptr ? target->getVolumePlugin() : nullptr;
    const bool patchApplied = target != nullptr
                              && SmartControls::applyPatchVar(edit, *target,
                                                              info.smartControls, true);
    const auto targetMacro = target != nullptr ? SmartControls::readMacro(*target, 1)
                                               : SmartControlMacro();

    check("J01 the .kpatch restores two mapped parameters on a new track",
          patchApplied && targetMacro.mappings.size() == 2 && targetVolume != nullptr
              && nearValue(targetVolume->volume.get(), 0.2f));
}

void runJ02Checks(const CheckFn& check)
{
    commands::CommandRegistry registry;
    for (const auto& spec : commands::makeCoreCommandCatalog())
        registry.add(spec);

    const auto settingsRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile("KantusJ02Settings_"
                                                + juce::String(juce::Time::currentTimeMillis()));
    settingsRoot.createDirectory();
    const auto settingsFile = settingsRoot.getChildFile("settings.xml");

    struct SettingsCleanup {
        juce::File root;
        ~SettingsCleanup() { root.deleteRecursively(); }
    } cleanup { settingsRoot };

    NormaLookAndFeel laf;
    KeyCommandsWindow window(registry, settingsFile, laf);
    window.setSize(720, 520);

    check("J02 the window lists every command",
          window.getRowCountForTest() == static_cast<int>(registry.all().size()));

    const juce::String quantize = "kantus.edit.quantize";
    const auto quantizeDefault = registry.keyMappingFor(quantize);

    juce::String conflictWarning;
    const juce::KeyPress conflicting('J', juce::ModifierKeys::commandModifier, 0);
    const bool conflicted = window.remap(quantize, conflicting, &conflictWarning);

    check("J02 a conflicting key is refused with a warning ('" + conflictWarning + "')",
          ! conflicted && conflictWarning.contains("Join Regions")
              && registry.keyMappingFor(quantize) == quantizeDefault);

    const juce::KeyPress chosen('K',
                                juce::ModifierKeys::commandModifier
                                    | juce::ModifierKeys::altModifier,
                                0);
    juce::String remapWarning;
    const bool remapped = window.remap(quantize, chosen, &remapWarning);

    check("J02 remap accepts a free key ('" + remapWarning + "')",
          remapped && registry.keyMappingFor(quantize) == chosen);

    juce::String saveWarning;
    const bool saved = window.saveMappings(&saveWarning);

    check("J02 mappings save to UserSettingsStore ('" + saveWarning + "')", saved);
    check("J02 settings.xml holds a KEY_MAPPINGS section",
          UserSettingsStore::readChildCopy(settingsFile, "KEY_MAPPINGS") != nullptr);

    registry.clearKeyMapping(quantize);
    check("J02 clearing the mapping returns the catalog key",
          registry.keyMappingFor(quantize) == quantizeDefault);

    juce::String loadWarning;
    const bool loaded = window.loadMappings(&loadWarning);

    check("J02 reloading settings restores the remap ('" + loadWarning + "')",
          loaded && registry.keyMappingFor(quantize) == chosen);

    const auto json = window.exportMappingsJson();
    bool exported = false;

    if (auto* object = json.getDynamicObject())
        exported = object->getProperty(quantize).toString().isNotEmpty();

    check("J02 JSON export names the remapped command", exported);

    registry.clearKeyMapping(quantize);
    juce::String importWarning;
    const bool imported = window.importMappingsJson(json, &importWarning);

    check("J02 JSON import restores the mapping ('" + importWarning + "')",
          imported && registry.keyMappingFor(quantize) == chosen);

    auto* conflictingJson = new juce::DynamicObject();
    conflictingJson->setProperty(quantize, "Ctrl+J");
    juce::String refusedWarning;
    const bool conflictImported = window.importMappingsJson(juce::var(conflictingJson),
                                                            &refusedWarning);

    check("J02 JSON import refuses a conflicting key ('" + refusedWarning + "')",
          ! conflictImported && registry.keyMappingFor(quantize) == chosen);

    int quantizeRow = -1;
    for (int row = 0; row < window.getRowCountForTest(); ++row)
        if (window.getRowCommandIdForTest(row) == quantize)
            quantizeRow = row;

    check("J02 the table shows the remapped key",
          quantizeRow >= 0
              && window.getRowShortcutTextForTest(quantizeRow)
                     .contains(commands::CommandRegistry::keyPressToText(chosen)));
}

/** Restores the MIDI Learn singleton settings file and map after a test. */
struct MidiLearnScope {
    MidiLearnScope()
        : previousFile(MidiLearnController::instance().getSettingsFile()),
          previousJson(MidiLearnController::instance().getMap().toJson())
    {
    }

    ~MidiLearnScope()
    {
        auto& learn = MidiLearnController::instance();
        learn.disarm();
        learn.setSettingsFile(previousFile);

        if (previousJson.isVoid()) {
            learn.getMap().clear();
            return;
        }

        juce::String error;
        learn.getMap().fromJson(previousJson, &error);
    }

    juce::File previousFile;
    juce::var previousJson;
};

void runJ03Checks(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& learn = MidiLearnController::instance();

    MidiLearnScope learnScope;

    const auto settingsRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile("KantusJ03Settings_"
                                                + juce::String(juce::Time::currentTimeMillis()));
    settingsRoot.createDirectory();
    const auto settingsFile = settingsRoot.getChildFile("settings.xml");

    struct SettingsCleanup {
        juce::File root;
        ~SettingsCleanup() { root.deleteRecursively(); }
    } cleanup { settingsRoot };

    learn.setSettingsFile(settingsFile);
    learn.getMap().clear();
    learn.disarm();
    MidiLearnController::install(session);

    auto* track = controller.addAudioTrack("J03 MIDI Learn");
    int trackIndex = -1;

    if (track != nullptr)
        trackIndex = te::getAudioTracks(edit).indexOf(track);

    check("J03 the test track exists", track != nullptr && trackIndex >= 0);

    if (track == nullptr || trackIndex < 0)
        return;

    check("J03 the learn queue is preallocated at 4096 events",
          session.getMidiLearnQueueCapacityForTest() == AudioSession::kMidiLearnQueueCapacity);

    // Earlier suites in the same run can leave events queued; start J03 from an empty queue.
    session.processMidiLearnQueueForTest();

    std::uint64_t allocations = 0;
    {
        ScopedAllocationCounter counter;
        session.simulateMidiMessageForTest(juce::MidiMessage::controllerEvent(1, 7, 100));
        session.simulateMidiMessageForTest(juce::MidiMessage::noteOn(1, 60,
                                                                     static_cast<juce::uint8>(100)));
        allocations = counter.getCount();
    }

    check("J03 the MIDI callback writes the learn queue with zero allocations ("
              + juce::String(static_cast<int>(allocations)) + ")",
          allocations == 0);

    check("J03 both captured events wait in the queue ("
              + juce::String(static_cast<int>(session.getMidiLearnQueuePendingForTest())) + ")",
          session.getMidiLearnQueuePendingForTest() == 2);

    MidiLearnBinding fader;
    fader.target = "fader";
    fader.trackId = track->itemID.toString();
    fader.isNote = false;
    fader.number = 7;
    fader.channel = 1;

    juce::String faderError;
    const bool faderBound = learn.bind(fader, &faderError);

    check("J03 a fader binding is accepted ('" + faderError + "')",
          faderBound && learn.getMap().bindings().size() == 1);

    session.processMidiLearnQueueForTest();

    check("J03 a simulated CC moves the mapped fader ("
              + juce::String(session.getTrackVolumeNormalized(trackIndex), 4) + ")",
          nearValue(session.getTrackVolumeNormalized(trackIndex), 100.0f / 127.0f, 0.02f));

    MidiLearnBinding play;
    play.target = "transport.play";
    play.isNote = true;
    play.number = 60;
    play.channel = 1;

    juce::String playError;
    const bool playBound = learn.bind(play, &playError);

    session.simulateMidiMessageForTest(juce::MidiMessage::noteOn(1, 60,
                                                                 static_cast<juce::uint8>(100)));
    session.processMidiLearnQueueForTest();

    check("J03 a mapped note starts playback ('" + playError + "')",
          playBound && session.isPlaying());
    session.stop(false);

    // Persistence.
    check("J03 bindings save to UserSettingsStore", learn.save());

    const auto settingsChild = UserSettingsStore::readChildCopy(settingsFile, "MIDI_LEARN");
    check("J03 settings hold a MIDI_LEARN section",
          settingsChild != nullptr && settingsChild->getNumChildElements() == 2);

    learn.getMap().clear();
    check("J03 clearing the map empties it", learn.getMap().bindings().empty());
    check("J03 loading settings restores the bindings",
          learn.load() && learn.getMap().bindings().size() == 2);

    const auto mapJson = learn.getMap().toJson();
    MidiLearnMap copied;
    juce::String jsonError;
    check("J03 the map round trips through JSON ('" + jsonError + "')",
          copied.fromJson(mapJson, &jsonError) && copied.bindings().size() == 2);

    using namespace commands;
    CommandService service(session);

    auto armArgs = makeObject();
    setProp(armArgs, "target", "smart");
    setProp(armArgs, "trackId", track->itemID.toString());
    setProp(armArgs, "macro", 2);
    const auto armResult = service.execute("kantus.midiLearn.arm", armArgs);

    check("J03 kantus.midiLearn.arm arms the next event ('" + armResult.status + "')",
          armResult.status == "applied" && learn.isArmed());

    session.simulateMidiMessageForTest(juce::MidiMessage::controllerEvent(2, 74, 64));
    session.processMidiLearnQueueForTest();

    bool learnedSmart = false;
    for (const auto& binding : learn.getMap().bindings())
        if (binding.target == "smart" && binding.number == 74 && binding.channel == 2
            && binding.macro == 2)
            learnedSmart = true;

    check("J03 the armed controller event becomes a smart control binding",
          learnedSmart && ! learn.isArmed());

    const auto listResult = service.execute("kantus.midiLearn.list", makeObject());
    bool listed = listResult.status == "applied";

    if (auto* readback = listResult.readback.getDynamicObject()) {
        const auto* bindings = readback->getProperty("bindings").getArray();
        listed = listed && bindings != nullptr && bindings->size() == 3;
    } else {
        listed = false;
    }

    check("J03 kantus.midiLearn.list reports every binding", listed);

    auto bindArgs = makeObject();
    setProp(bindArgs, "target", "mute");
    setProp(bindArgs, "kind", "cc");
    setProp(bindArgs, "number", 20);
    setProp(bindArgs, "trackId", track->itemID.toString());
    const auto bindResult = service.execute("kantus.midiLearn.bind", bindArgs);

    check("J03 kantus.midiLearn.bind adds a binding ('" + bindResult.status + "')",
          bindResult.status == "applied" && learn.getMap().bindings().size() == 4);

    auto clearOneArgs = makeObject();
    setProp(clearOneArgs, "id", learn.getMap().bindings().empty()
                                    ? juce::String("ml-1")
                                    : learn.getMap().bindings().front().id);
    const auto clearOne = service.execute("kantus.midiLearn.clear", clearOneArgs);

    check("J03 kantus.midiLearn.clear removes one binding",
          clearOne.status == "applied" && learn.getMap().bindings().size() == 3);

    const auto clearAll = service.execute("kantus.midiLearn.clear", makeObject());

    check("J03 kantus.midiLearn.clear with no id empties the map",
          clearAll.status == "applied" && learn.getMap().bindings().empty());
}

void runWaveS3SmartControlsChecks(const CheckFn& check)
{
    AudioSession s3Session(false);
    auto& edit = s3Session.getEdit();
    auto& controller = s3Session.getProjectController();
    auto& host = s3Session.getPluginHostManager();

    controller.resetToEmptyProject(host);
    auto tracks = te::getAudioTracks(edit);
    auto* track = tracks.isEmpty() ? controller.addAudioTrack("Macro Test") : tracks.getFirst();

    bool invAndUndoOk = false;
    if (track != nullptr) {
        if (auto* vol = track->getVolumePlugin()) {
            SmartControlMapping inv;
            inv.parameterId = vol->volParam->paramID;
            inv.minNormalised = 0.8f;
            inv.maxNormalised = 0.2f;
            SmartControls::mapParameter(edit, *track, 1, inv);
            SmartControls::applyMacroOnce(edit, *track, 1, 0.0f, "Test Macro Inv");
            const float atZero = vol->volParam->getCurrentNormalisedValue();
            SmartControls::applyMacroOnce(edit, *track, 1, 1.0f, "Test Macro Inv Hi");
            const float atOne = vol->volParam->getCurrentNormalisedValue();

            // followNativeMacros must not add undo transactions on timer polling.
            const int undoBefore = edit.getUndoManager().getUndoDescriptions().size();
            SmartControls::followNativeMacros(edit, *track);
            const int undoAfter = edit.getUndoManager().getUndoDescriptions().size();

            invAndUndoOk = std::abs(atZero - 0.8f) < 0.05f
                           && std::abs(atOne - 0.2f) < 0.05f
                           && undoAfter == undoBefore;
        }
    }
    check("SmartControls S3 inverted macro range and silent followNativeMacros work cleanly",
          invAndUndoOk);

    // Verify FolderTrack summing stack controllable check + SmartControlsPanel Map button
    juce::Array<te::Track*> grp;
    if (track != nullptr)
        grp.add(track);
    auto* stack = TrackStacks::createStack(edit, grp, TrackStacks::Kind::audioSumming, "Stack Macro");
    const bool controllableStack = stack != nullptr && SmartControls::isControllableTrack(*stack);

    NormaLookAndFeel laf;
    SmartControlsPanel panel(edit, controller, laf);
    panel.setSize(480, 420);
    panel.refresh();
    int mapBtnCount = 0;
    for (int i = 0; i < panel.getNumChildComponents(); ++i)
        if (auto* btn = dynamic_cast<juce::TextButton*>(panel.getChildComponent(i)))
            if (btn->getButtonText() == "Choose")
                ++mapBtnCount;

    check("SmartControls S3 stack folder is controllable and panel shows Choose buttons",
          controllableStack && mapBtnCount == SmartControls::kMacroCount);
}

} // namespace

void runSmartControlsSelfTests(AudioSession& session, const CheckFn& check)
{
    runJ01Checks(session, check);
    runJ02Checks(check);
    runJ03Checks(session, check);
    runWaveS3SmartControlsChecks(check);
}

} // namespace kantus::tests
