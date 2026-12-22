#include "tests/SmartControlsSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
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

juce::String namesOf(te::Track& track)
{
    juce::StringArray names;
    for (const auto& macro : SmartControls::readMacros(track))
        names.add(macro.name);
    return names.joinIntoString(",");
}

juce::String effectsOf(te::AudioTrack& track)
{
    juce::StringArray names;
    for (auto* plugin : track.pluginList)
        names.add(plugin->getPluginType());
    return names.joinIntoString(",");
}

void checkAutomaticKnobs(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& undoManager = edit.getUndoManager();
    const auto find = [](te::AudioTrack& track, const char* type) -> te::Plugin* {
        for (auto* plugin : track.pluginList)
            if (plugin->getPluginType() == type)
                return plugin;
        return nullptr;
    };
    const auto knob = [](te::Track& track, int index) { return SmartControls::readMacro(track, index); };

    auto* audio = controller.addAudioTrack("Automatic Audio");
    auto* notes = controller.addMidiTrack("Automatic Notes");
    if (audio == nullptr || notes == nullptr) {
        check("Automatic knobs: the tracks are there", false);
        return;
    }
    session.getPluginHostManager().insertBuiltInOnTrack(*notes, StarterInstrumentPlugin::xmlTypeName);

    const auto audioNames = namesOf(*audio);
    const auto noteNames = namesOf(*notes);
    check("Automatic knobs: an audio track has the usual eight (" + audioNames + ")",
          audioNames == "Drive,Movement,Low,Mid,High,Compress,Echo,Reverb");
    check("Automatic knobs: an instrument has its own first four (" + noteNames + ")",
          noteNames == "Brightness,Attack,Release,Low,High,Compress,Echo,Reverb");
    check("Automatic knobs: looking at them writes nothing and adds nothing",
          ! audio->state.getChildWithName(SmartControls::stateType()).isValid() && find(*audio, StudioReverbPlugin::xmlTypeName) == nullptr
              && knob(*audio, 8).off && knob(*audio, 8).text == "Off" && nearValue(knob(*audio, 8).value, 0.0f)
              && nearValue(knob(*audio, 4).value, 0.5f));

    undo::sealOpenTransaction(edit);
    undoManager.clearUndoHistory();
    SmartControls::beginGesture(edit, *audio, 8);
    SmartControls::turn(edit, *audio, 8, 0.2f);
    SmartControls::turn(edit, *audio, 8, 0.5f);
    SmartControls::endGesture(edit);
    auto* reverb = find(*audio, StudioReverbPlugin::xmlTypeName);
    const float wet = reverb != nullptr ? reverb->getAutomatableParameterByID("wetPct")->getCurrentValue() : -1.0f;
    const auto steps = undoManager.getUndoDescriptions();
    check("Automatic knobs: turning Reverb brings one (" + juce::String(wet, 1) + " %) as one step ('" + steps.joinIntoString(" | ") + "')",
          reverb != nullptr && nearValue(wet, 30.0f, 0.6f) && steps.size() == 1 && steps[0] == "Turn Reverb"
              && ! knob(*audio, 8).off && knob(*audio, 8).text == "30 %" && nearValue(knob(*audio, 8).value, 0.5f, 0.01f));

    controller.undo();
    const bool gone = find(*audio, StudioReverbPlugin::xmlTypeName) == nullptr && knob(*audio, 8).off;
    controller.redo();
    reverb = find(*audio, StudioReverbPlugin::xmlTypeName);
    check("Automatic knobs: one Undo takes it away again, and Redo brings it back as it was",
          gone && reverb != nullptr && nearValue(knob(*audio, 8).value, 0.5f, 0.01f));

    SmartControls::applyMacroOnce(edit, *audio, 6, 0.5f, {});
    SmartControls::applyMacroOnce(edit, *audio, 5, 0.75f, {});
    SmartControls::applyMacroOnce(edit, *audio, 1, 0.3f, {});
    const auto chain = effectsOf(*audio);
    const auto at = [&chain](const char* type) { return chain.indexOf(type); };
    auto* equaliser = dynamic_cast<ChannelEqPlugin*>(find(*audio, ChannelEqPlugin::xmlTypeName));
    auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(find(*audio, ChannelDynamicsPlugin::xmlTypeName));
    check("Automatic knobs: the effects come in a sensible order (" + chain + ")",
          at(StudioDrivePlugin::xmlTypeName) >= 0 && at(StudioDrivePlugin::xmlTypeName) < at(ChannelEqPlugin::xmlTypeName)
              && at(ChannelEqPlugin::xmlTypeName) < at(ChannelDynamicsPlugin::xmlTypeName)
              && at(ChannelDynamicsPlugin::xmlTypeName) < at(StudioReverbPlugin::xmlTypeName)
              && at(StudioReverbPlugin::xmlTypeName) < at(te::VolumeAndPanPlugin::xmlTypeName));
    check("Automatic knobs: High and Compress turn the settings they name",
          equaliser != nullptr && dynamics != nullptr && nearValue(equaliser->getBand(6).gainDb, 6.0f, 0.05f)
              && knob(*audio, 5).text == "+6.0 dB" && nearValue(dynamics->getParams().thresholdDb, -20.0f, 0.1f)
              && knob(*audio, 6).text == "50 %");
    if (equaliser == nullptr || reverb == nullptr)
        return;

    auto band = equaliser->getBand(6);
    band.gainDb = -3.0f;
    band.enabled = false;
    equaliser->setBand(6, band);
    const bool followed = nearValue(knob(*audio, 5).value, 0.375f, 0.01f);
    SmartControls::applyMacroOnce(edit, *audio, 5, 0.6f, {});
    check("Automatic knobs: a knob follows the effect's window, and turning it switches a silent EQ band on",
          followed && equaliser->getBand(6).enabled);

    reverb->setEnabled(false);
    const bool readsOff = knob(*audio, 8).off && nearValue(knob(*audio, 8).value, 0.5f, 0.01f);
    SmartControls::applyMacroOnce(edit, *audio, 8, 0.6f, {});
    check("Automatic knobs: an effect that is switched off reads Off, and turning the knob switches it on",
          readsOff && reverb->isEnabled() && ! knob(*audio, 8).off);

    // An instrument's first knobs turn the instrument itself.
    auto* instrument = find(*notes, StarterInstrumentPlugin::xmlTypeName);
    SmartControls::applyMacroOnce(edit, *notes, 1, 0.5f, {});
    const float cutoff = instrument != nullptr ? instrument->getAutomatableParameterByID("cutoffHz")->getCurrentValue() : 0.0f;
    check("Automatic knobs: Brightness turns the instrument (" + juce::String(cutoff, 0) + " Hz) and adds no filter",
          instrument != nullptr && cutoff > 300.0f && cutoff < 8000.0f && find(*notes, StudioFilterPlugin::xmlTypeName) == nullptr
              && ! knob(*notes, 2).off);

    // Choosing something else, and going back.
    SmartControlMapping mapping;
    mapping.parameterId = "decaySec";
    mapping.pluginId = reverb->itemID.toString();
    auto decay = reverb->getAutomatableParameterByID("decaySec");
    const float decayBefore = decay->getCurrentValue();
    const bool chosen = SmartControls::mapParameter(edit, *audio, 8, mapping);
    const auto own = knob(*audio, 8);
    const bool quiet = nearValue(decay->getCurrentValue(), decayBefore, 0.001f)
                       && nearValue(own.value, decay->getCurrentNormalisedValue(), 0.01f);
    SmartControls::clearMacro(edit, *audio, 8);
    const auto back = knob(*audio, 8);
    check("Automatic knobs: a chosen setting names the knob ('" + own.name + "'), changes nothing by itself, and the usual comes back ('"
              + back.name + "')",
          chosen && own.name == "Decay" && own.customised && ! own.automatic && quiet && back.name == "Reverb" && back.automatic
              && ! back.customised);

    // Patches: automatic knobs aren't written, and an old patch's eight empty ones turn nothing.
    juce::Array<juce::var> empties;
    for (int index = 1; index <= SmartControls::kMacroCount; ++index) {
        auto entry = std::make_unique<juce::DynamicObject>();
        entry->setProperty("index", index);
        entry->setProperty("name", "Knob " + juce::String(index));
        entry->setProperty("value", 0.5);
        entry->setProperty("mappings", juce::Array<juce::var>());
        empties.add(juce::var(entry.release()));
    }
    auto old = std::make_unique<juce::DynamicObject>();
    old->setProperty("macros", empties);
    const auto chainBefore = effectsOf(*audio);
    const float driveBefore = knob(*audio, 1).value;
    SmartControls::applyPatchVar(edit, *audio, juce::var(old.release()), true);
    check("Automatic knobs: they stay out of patches, and an old patch's empty knobs turn nothing",
          SmartControls::toPatchVar(*audio).isVoid() && effectsOf(*audio) == chainBefore && nearValue(knob(*audio, 1).value, driveBefore)
              && namesOf(*audio) == audioNames);

    // Auris.
    CommandService service(session);
    auto args = commands::makeObject();
    commands::setProp(args, "trackId", notes->itemID.toString());
    commands::setProp(args, "macro", 7);
    commands::setProp(args, "value", 0.4);
    const auto result = service.execute("kantus.smart.set", args);
    check("Automatic knobs: kantus.smart.set brings the echo it turns ('" + result.status + "', " + knob(*notes, 7).text + ")",
          result.status == "applied_verified" && find(*notes, TapeDelayPlugin::xmlTypeName) != nullptr && knob(*notes, 7).text == "24 %");

    // The keyboard's own knobs.
    check("Keyboard knobs: the setting and the knob approach each other and meet",
          nearValue(MidiLearnController::approach(0.0f, 0.5f, 0.8f), 0.9f) && nearValue(MidiLearnController::approach(0.5f, 0.0f, 0.8f), 0.0f)
              && nearValue(MidiLearnController::approach(0.5f, 1.0f, 0.2f), 1.0f) && nearValue(MidiLearnController::approach(0.5f, 0.6f, 0.505f), 0.6f)
              && nearValue(MidiLearnController::approach(0.5f, 0.25f, 0.4f), 0.2f));

    auto& learn = MidiLearnController::instance();
    const auto originalFile = learn.getSettingsFile();
    juce::TemporaryFile settings(".xml");
    learn.setSettingsFile(settings.getFile());
    learn.load();
    MidiLearnController::install(session);
    te::AudioTrack* selected = audio;
    juce::String shown;
    learn.setSelectedTrack([&selected]() -> te::Track* { return selected; });
    learn.onKeyboardKnobTurned = [&shown](te::Track& track, int index) { shown = SmartControls::readMacro(track, index).name; };
    const auto send = [&learn, &session](int number, int value) {
        AudioSession::MidiLearnEvent event;
        event.channel = 1;
        event.number = number;
        event.value = value;
        learn.processEvent(session, event);
    };

    SmartControls::applyMacroOnce(edit, *audio, 8, 0.8f, {});
    undo::sealOpenTransaction(edit);
    undoManager.clearUndoHistory();
    send(28, 0);
    const bool firstIsQuiet = nearValue(knob(*audio, 8).value, 0.8f, 0.01f) && shown.isEmpty();
    for (int value = 8; value <= 64; value += 8)
        send(28, value);
    const float partWay = knob(*audio, 8).value;
    for (int value = 72; value <= 120; value += 8)
        send(28, value);
    send(28, 127);
    const auto keyboardSteps = undoManager.getUndoDescriptions();
    check("Keyboard knobs: the eighth turns the selected track's reverb without a jump (" + juce::String(partWay, 2) + ", then "
              + juce::String(knob(*audio, 8).value, 2) + ") in one step ('" + keyboardSteps.joinIntoString(" | ") + "')",
          firstIsQuiet && partWay > 0.85f && partWay < 0.95f && nearValue(knob(*audio, 8).value, 1.0f, 0.01f) && shown == "Reverb"
              && keyboardSteps.size() == 1);

    selected = notes;
    send(28, 100);
    const bool otherTrack = find(*notes, StudioReverbPlugin::xmlTypeName) != nullptr;
    const float notesWet = knob(*notes, 8).value;
    learn.setKeyboardKnobsOn(false);
    send(28, 20);
    const bool restsWhenOff = nearValue(knob(*notes, 8).value, notesWet, 0.001f);
    learn.setKeyboardKnobsOn(true);
    check("Keyboard knobs: they follow the selection and rest when they are switched off", otherTrack && restsWhenOff);

    learn.setSelectedTrack({});
    learn.onKeyboardKnobTurned = {};
    learn.getMap().clear();
    learn.setSettingsFile(originalFile);
    controller.deleteTrack(*audio);
    controller.deleteTrack(*notes);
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

        // A setting that followed a curve goes back to where it was set by hand, for good, and the
        // way forward stays open.
        AutomationController automation(edit);
        for (auto* setting : { volume->volParam.get(), drive }) {
            const float byHand = setting->getCurrentValue();
            undo::sealOpenTransaction(edit);
            automation.addPoint(*setting, 0.0, 0.3f);
            undo::sealOpenTransaction(edit);
            setting->updateToFollowCurve(te::TimePosition());
            juce::MessageManager::getInstance()->runDispatchLoopUntil(40);
            const float followed = setting->getCurrentValue();
            controller.undo();
            juce::MessageManager::getInstance()->runDispatchLoopUntil(40);
            const float back = setting->getCurrentValue();
            controller.redo();
            const bool curveAgain = setting->hasAutomationPoints();
            controller.undo();
            juce::MessageManager::getInstance()->runDispatchLoopUntil(40);
            setting->updateFromAttachedValue();
            check("J01 undoing an automation point puts " + setting->getParameterName() + " back (" + juce::String(byHand, 3) + " -> "
                      + juce::String(followed, 3) + " -> " + juce::String(back, 3) + ")",
                  ! nearValue(followed, byHand) && nearValue(back, byHand) && curveAgain
                      && ! setting->hasAutomationPoints() && nearValue(setting->getCurrentValue(), byHand));
        }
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
                  && panel->getMacroNameForTest(1) == volume->volParam->getParameterName());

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
    int menus = 0;
    for (int index = 1; index <= SmartControls::kMacroCount; ++index)
        if (auto* button = panel.getMacroButtonForTest(index);
            button->isVisible() && ! button->getBounds().isEmpty() && button->onClick != nullptr && button->getButtonText().isNotEmpty())
            ++menus;

    check("SmartControls S3 stack folder is controllable and every knob has its menu",
          controllableStack && menus == SmartControls::kMacroCount);
}

} // namespace

void runSmartControlsSelfTests(AudioSession& session, const CheckFn& check)
{
    runJ01Checks(session, check);
    checkAutomaticKnobs(session, check);
    runJ02Checks(check);
    runJ03Checks(session, check);
    runWaveS3SmartControlsChecks(check);
}

} // namespace kantus::tests
