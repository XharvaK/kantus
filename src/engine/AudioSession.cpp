#include "engine/AudioSession.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus {

namespace {

class HeadlessDeviceEngineBehaviour final : public te::EngineBehaviour {
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

te::AudioTrack* audioTrackAt(te::Edit& edit, int index)
{
    auto tracks = te::getAudioTracks(edit);
    if (index >= 0 && index < tracks.size())
        return tracks.getUnchecked(index);
    return nullptr;
}

const te::AudioTrack* audioTrackAt(const te::Edit& edit, int index)
{
    auto tracks = te::getAudioTracks(edit);
    if (index >= 0 && index < tracks.size())
        return tracks.getUnchecked(index);
    return nullptr;
}

int sanitizeTimeSigDenominator(int denominator) noexcept
{
    switch (denominator) {
        case 1:
        case 2:
        case 4:
        case 8:
        case 16:
        case 32:
            return denominator;
        default:
            return 4;
    }
}

float levelDbToLinear(float db) noexcept
{
    if (!std::isfinite(db) || db <= -99.5f)
        return 0.0f;
    return std::max(0.0f, te::dbToGain(db));
}

} // namespace

AudioSession::AudioSession(bool openHardwareDevices)
    : hardwareDevicesOpened(openHardwareDevices)
{
    if (openHardwareDevices) {
        engine = std::make_unique<te::Engine>("Kantus");
    } else {
        engine = std::make_unique<te::Engine>(
            "Kantus",
            std::make_unique<te::UIBehaviour>(),
            std::make_unique<HeadlessDeviceEngineBehaviour>());
    }

    PluginHostManager::registerBuiltInPluginTypes(*engine);
    engine->getPluginManager().createBuiltInType<StarterInstrumentPlugin>();

    pluginHost = std::make_unique<PluginHostManager>(*engine);

    edit = te::Edit::createSingleTrackEdit(*engine);
    projectController = std::make_unique<ProjectController>(*engine, *edit);

    seedStarterProject();

    if (openHardwareDevices) {
        configurePreferredHardware();
        auto& juceDm = getJuceDeviceManager();
        inputLevelMeter = juceDm.getInputLevelGetter();
        outputLevelMeter = juceDm.getOutputLevelGetter();
        juceDm.addMidiInputDeviceCallback({}, this);
        midiCallbackRegistered = true;

        bindDefaultHardwareInputs();
        attachMasterLevelClient();
    }

    // Session safety is created last so the seed and device setup do not count as
    // unsaved work. It also applies the 100 action undo history limit.
    edit->getUndoManager().clearUndoHistory();
    sessionSafety = std::make_unique<SessionSafety>(*projectController, *edit);
}

AudioSession::~AudioSession()
{
    detachMasterLevelClient();

    if (engine != nullptr) {
        auto& juceDm = getJuceDeviceManager();
        if (midiCallbackRegistered)
            juceDm.removeMidiInputDeviceCallback({}, this);
    }

    inputLevelMeter = nullptr;
    outputLevelMeter = nullptr;

    if (edit != nullptr)
        edit->getTransport().stop(false, false);

    sessionSafety.reset();
    projectController.reset();
    pluginHost.reset();
    edit.reset();
    if (engine != nullptr)
        engine->getTemporaryFileManager().getTempDirectory().deleteRecursively();
    engine.reset();
}

void AudioSession::addListener(Listener* listener)
{
    if (listener != nullptr)
        listeners.add(listener);
}

void AudioSession::removeListener(Listener* listener)
{
    if (listener != nullptr)
        listeners.remove(listener);
}

void AudioSession::notifySessionMutated()
{
    stateRevision.fetch_add(1, std::memory_order_acq_rel);

    if (sessionSafety != nullptr)
        sessionSafety->noteStateChanged();

    listeners.call([](Listener& l) { l.onSessionMutated(); });
}

void AudioSession::attachMasterLevelClient()
{
    detachMasterLevelClient();
    if (edit == nullptr)
        return;

    if (auto* ctx = edit->getTransport().getCurrentPlaybackContext()) {
        ctx->masterLevels.addClient(masterLevelClient);
        attachedMasterLevels = &ctx->masterLevels;
    }
}

void AudioSession::detachMasterLevelClient()
{
    if (auto* lm = attachedMasterLevels.get())
        lm->removeClient(masterLevelClient);
    attachedMasterLevels = nullptr;
    masterLevelClient.reset();
    lastMasterPeakL.store(0.0f, std::memory_order_relaxed);
    lastMasterPeakR.store(0.0f, std::memory_order_relaxed);
}

void AudioSession::bindDefaultHardwareInputs()
{
    if (!hardwareDevicesOpened || engine == nullptr || edit == nullptr)
        return;

    auto& dm = engine->getDeviceManager();
    if (auto* wip = dm.getWaveInDevice(0)) {
        wip->setChannelConfiguration(te::ChannelConfiguration::mono());
        wip->setMonitorMode(te::InputDevice::MonitorMode::off);
        wip->setEnabled(true);
    }

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr)
            instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
    }

    edit->playInStopEnabled = false;
    edit->getTransport().ensureContextAllocated();

    // Track 0 (Vocals): bind WaveIn 0 safely with monitoring off & disarmed.
    if (auto* vocalTrack = audioTrackAt(*edit, 0)) {
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance != nullptr
                && instance->getInputDevice().getDeviceType() == te::InputDevice::waveDevice) {
                [[maybe_unused]] auto res = instance->setTarget(vocalTrack->itemID, true, &edit->getUndoManager(), 0);
                instance->setRecordingEnabled(vocalTrack->itemID, false);
                instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
                break;
            }
        }
    }

    // Track 1 (MIDI): prioritize Launchkey / Novation physical MIDI device, else first physical MIDI device.
    if (auto* midiTrack = audioTrackAt(*edit, 1)) {
        te::InputDeviceInstance* preferredMidi = nullptr;
        te::InputDeviceInstance* fallbackMidi = nullptr;

        for (auto* instance : edit->getAllInputDevices()) {
            if (instance == nullptr)
                continue;
            if (instance->getInputDevice().getDeviceType() != te::InputDevice::physicalMidiDevice)
                continue;

            const auto devName = instance->getInputDevice().getName();
            if (devName.containsIgnoreCase("Launchkey") || devName.containsIgnoreCase("Novation")) {
                preferredMidi = instance;
                break;
            }
            if (fallbackMidi == nullptr)
                fallbackMidi = instance;
        }

        if (auto* chosenMidi = (preferredMidi != nullptr) ? preferredMidi : fallbackMidi) {
            [[maybe_unused]] auto res = chosenMidi->setTarget(midiTrack->itemID, true, &edit->getUndoManager(), 0);
            chosenMidi->setRecordingEnabled(midiTrack->itemID, false);
            chosenMidi->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
        }
    }
}

void AudioSession::seedStarterProject()
{
    if (edit == nullptr || pluginHost == nullptr)
        return;

    edit->ensureNumberOfAudioTracks(2);

    // Master volume at unity 0.0 dB
    edit->setMasterVolumeSliderPos(te::decibelsToVolumeFaderPosition(0.0f));

    if (auto* tempoSetting = edit->tempoSequence.getTempo(0))
        tempoSetting->setBpm(120.0);

    const auto loopStart = edit->tempoSequence.toTime(te::tempo::BarsAndBeats{ 0, te::BeatDuration::fromBeats(0.0) });
    const auto loopEnd = edit->tempoSequence.toTime(te::tempo::BarsAndBeats{ 4, te::BeatDuration::fromBeats(0.0) });
    edit->getTransport().setLoopRange({ loopStart, loopEnd });
    edit->clickTrackEnabled = false;
    edit->playInStopEnabled = false;
    edit->setCountInMode(te::Edit::CountIn::none);

    // Track 0: Lead Vocal Audio Track (clean & ready to record immediately — no placeholder empty takes!)
    if (auto* vocalTrack = audioTrackAt(*edit, 0)) {
        vocalTrack->setName("Audio 1 - Vocals");
        vocalTrack->state.setProperty("kantusTrackKind", "audio", nullptr);

        auto* eq = vocalTrack->pluginList.findFirstPluginOfType<ChannelEqPlugin>();
        if (eq == nullptr) {
            if (auto eqPtr = pluginHost->insertBuiltInOnTrack(*vocalTrack, ChannelEqPlugin::xmlTypeName))
                eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get());
        }
        if (eq != nullptr) {
            ChannelEqPlugin::Band lowCut;
            lowCut.enabled = true;
            lowCut.type = ChannelEqPlugin::LowCut;
            lowCut.freqHz = 85.0f;
            lowCut.gainDb = 0.0f;
            lowCut.q = 0.707f;
            eq->setBand(0, lowCut);

            ChannelEqPlugin::Band mudDip;
            mudDip.enabled = true;
            mudDip.type = ChannelEqPlugin::Peak;
            mudDip.freqHz = 260.0f;
            mudDip.gainDb = -2.2f;
            mudDip.q = 1.4f;
            eq->setBand(2, mudDip);

            ChannelEqPlugin::Band presence;
            presence.enabled = true;
            presence.type = ChannelEqPlugin::Peak;
            presence.freqHz = 3400.0f;
            presence.gainDb = 2.0f;
            presence.q = 1.1f;
            eq->setBand(5, presence);

            ChannelEqPlugin::Band airShelf;
            airShelf.enabled = true;
            airShelf.type = ChannelEqPlugin::HighShelf;
            airShelf.freqHz = 9800.0f;
            airShelf.gainDb = 2.6f;
            airShelf.q = 0.707f;
            eq->setBand(7, airShelf);
        }

        if (vocalTrack->pluginList.findFirstPluginOfType<ChannelDynamicsPlugin>() == nullptr)
            pluginHost->insertBuiltInOnTrack(*vocalTrack, ChannelDynamicsPlugin::xmlTypeName);

        if (vocalTrack->pluginList.findFirstPluginOfType<UtilityTunerPlugin>() == nullptr)
            pluginHost->insertBuiltInOnTrack(*vocalTrack, UtilityTunerPlugin::xmlTypeName);
    }

    // Track 1: Starter Instrument MIDI Track with 4-bar chord & melody clip
    if (auto* midiTrack = audioTrackAt(*edit, 1)) {
        midiTrack->setName("Inst 1 - MIDI");
        midiTrack->state.setProperty("kantusTrackKind", "midi", nullptr);

        auto* starter = midiTrack->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
        if (starter == nullptr) {
            if (auto instPtr = pluginHost->insertBuiltInOnTrack(*midiTrack, StarterInstrumentPlugin::xmlTypeName, 0))
                starter = dynamic_cast<StarterInstrumentPlugin*>(instPtr.get());
        }
        if (starter != nullptr)
            starter->setPreset(0); // Warm Electric Piano

        auto* eq = midiTrack->pluginList.findFirstPluginOfType<ChannelEqPlugin>();
        if (eq == nullptr) {
            if (auto eqPtr = pluginHost->insertBuiltInOnTrack(*midiTrack, ChannelEqPlugin::xmlTypeName))
                eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get());
        }
        if (eq != nullptr) {
            ChannelEqPlugin::Band warmShelf;
            warmShelf.enabled = true;
            warmShelf.type = ChannelEqPlugin::LowShelf;
            warmShelf.freqHz = 140.0f;
            warmShelf.gainDb = 1.5f;
            warmShelf.q = 0.707f;
            eq->setBand(1, warmShelf);

            ChannelEqPlugin::Band tineBell;
            tineBell.enabled = true;
            tineBell.type = ChannelEqPlugin::Peak;
            tineBell.freqHz = 3200.0f;
            tineBell.gainDb = 1.4f;
            tineBell.q = 1.2f;
            eq->setBand(5, tineBell);
        }

        if (midiTrack->getClips().isEmpty()) {
            const auto startTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto endTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(16.0));
            if (auto clip = midiTrack->insertMIDIClip("Electric Piano Chords",
                                                      te::TimeRange(startTime, endTime),
                                                      nullptr)) {
                auto& seq = clip->getSequence();
                struct StarterNote {
                    int pitch;
                    double startBeat;
                    double lengthBeats;
                    int velocity;
                };
                // Cmaj9 -> Am9 -> Fmaj7 -> G13 progression + top voice motion
                static constexpr StarterNote kNotes[] = {
                    // Bar 1: Cmaj9
                    { 48, 0.0,  3.75, 92 },
                    { 55, 0.0,  3.75, 84 },
                    { 59, 0.0,  3.75, 88 },
                    { 62, 0.0,  1.75, 94 },
                    { 64, 0.5,  3.25, 98 },
                    { 67, 2.0,  1.75, 104 },
                    // Bar 2: Am9
                    { 45, 4.0,  3.75, 90 },
                    { 52, 4.0,  3.75, 82 },
                    { 55, 4.0,  3.75, 86 },
                    { 59, 4.0,  3.75, 92 },
                    { 60, 4.5,  1.50, 96 },
                    { 64, 6.0,  1.75, 102 },
                    // Bar 3: Fmaj7
                    { 41, 8.0,  3.75, 94 },
                    { 48, 8.0,  3.75, 84 },
                    { 53, 8.0,  3.75, 88 },
                    { 57, 8.0,  3.75, 90 },
                    { 60, 8.5,  1.50, 98 },
                    { 65, 10.0, 1.75, 106 },
                    // Bar 4: G13
                    { 43, 12.0, 3.75, 96 },
                    { 50, 12.0, 3.75, 84 },
                    { 53, 12.0, 3.75, 88 },
                    { 57, 12.0, 1.75, 92 },
                    { 59, 12.0, 3.75, 94 },
                    { 64, 12.5, 1.50, 102 },
                    { 62, 14.0, 1.75, 96 }
                };

                for (const auto& n : kNotes) {
                    seq.addNote(n.pitch,
                                te::BeatPosition::fromBeats(n.startBeat),
                                te::BeatDuration::fromBeats(n.lengthBeats),
                                n.velocity,
                                0,
                                nullptr);
                }
            }
        }
    }

    // Master Bus: Channel EQ + Brickwall Safety Limiter (inserted via ValueTree + initialiseFully)
    auto& masterList = edit->getMasterPluginList();
    if (masterList.findFirstPluginOfType<ChannelEqPlugin>() == nullptr) {
        if (auto masterEq = pluginHost->insertBuiltInOnMaster(*edit, ChannelEqPlugin::xmlTypeName)) {
            if (auto* eq = dynamic_cast<ChannelEqPlugin*>(masterEq.get())) {
                ChannelEqPlugin::Band masterAir;
                masterAir.enabled = true;
                masterAir.type = ChannelEqPlugin::HighShelf;
                masterAir.freqHz = 11500.0f;
                masterAir.gainDb = 1.0f;
                masterAir.q = 0.707f;
                eq->setBand(7, masterAir);
            }
        }
    }
    if (masterList.findFirstPluginOfType<ChannelDynamicsPlugin>() == nullptr) {
        if (auto masterDyn = pluginHost->insertBuiltInOnMaster(*edit, ChannelDynamicsPlugin::xmlTypeName)) {
            if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(masterDyn.get())) {
                dyn->setGateEnabled(false);
                dyn->setCompEnabled(false);
                dyn->setLimiterEnabled(true);
                dyn->setCeilingDb(-0.3f);
            }
        }
    }
}

void AudioSession::replaceEdit(std::unique_ptr<te::Edit> newEdit)
{
    if (newEdit == nullptr)
        return;

    detachMasterLevelClient();

    if (pluginHost != nullptr && edit != nullptr && lowLatencyEnabled.load(std::memory_order_relaxed))
        pluginHost->setLowLatencyMode(*edit, false);

    if (edit != nullptr)
        edit->getTransport().stop(false, false);

    newEdit->playInStopEnabled = false;
    newEdit->clickTrackEnabled = false;

    // Re-point the helpers while both edits are alive: SessionSafety detaches its
    // undo listener from the outgoing edit inside setEdit.
    if (projectController != nullptr)
        projectController->setEdit(*newEdit);

    if (sessionSafety != nullptr)
        sessionSafety->setEdit(*newEdit);

    edit = std::move(newEdit);
    lowLatencyEnabled.store(false, std::memory_order_relaxed);

    if (hardwareDevicesOpened) {
        auto& dm = engine->getDeviceManager();
        if (auto* wip = dm.getWaveInDevice(0))
            wip->setMonitorMode(te::InputDevice::MonitorMode::off);
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance != nullptr)
                instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
        }
        edit->playInStopEnabled = false;
        edit->getTransport().ensureContextAllocated();
        attachMasterLevelClient();
    }

    stateRevision.fetch_add(1, std::memory_order_acq_rel);
    listeners.call([this](Listener& l) { l.onEditReplaced(*edit); });
}

void AudioSession::configurePreferredHardware()
{
    auto& juceDm = getJuceDeviceManager();
    const auto& types = juceDm.getAvailableDeviceTypes();

    // Prefer ASIO when a MOTU interface is attached, falling back safely to active WASAPI/default.
    for (auto* type : types) {
        if (type == nullptr)
            continue;
        if (!type->getTypeName().containsIgnoreCase("ASIO"))
            continue;

        type->scanForDevices();
        const auto devices = type->getDeviceNames(false);
        for (const auto& name : devices) {
            if (!name.containsIgnoreCase("MOTU"))
                continue;

            juceDm.setCurrentAudioDeviceType(type->getTypeName(), true);
            auto setup = juceDm.getAudioDeviceSetup();
            setup.inputDeviceName = name;
            setup.outputDeviceName = name;
            setup.useDefaultInputChannels = true;
            setup.useDefaultOutputChannels = true;
            setup.sampleRate = 48000.0;
            setup.bufferSize = 64;

            const auto err = juceDm.setAudioDeviceSetup(setup, true);
            if (err.isNotEmpty()) {
                // Retry with driver's default buffer/rate before falling back.
                setup.sampleRate = 0.0;
                setup.bufferSize = 0;
                if (juceDm.setAudioDeviceSetup(setup, true).isNotEmpty()) {
                    juceDm.setCurrentAudioDeviceType("Windows Audio", true);
                }
            }
            break;
        }
        break;
    }

    // Enable available MIDI inputs, prioritizing Launchkey/Novation.
    const auto midiInputs = juce::MidiInput::getAvailableDevices();
    for (const auto& info : midiInputs) {
        if (info.name.containsIgnoreCase("Launchkey") || info.name.containsIgnoreCase("Novation"))
            juceDm.setMidiInputDeviceEnabled(info.identifier, true);
    }
    for (const auto& info : midiInputs) {
        juceDm.setMidiInputDeviceEnabled(info.identifier, true);
    }
}

juce::AudioDeviceManager& AudioSession::getJuceDeviceManager() noexcept
{
    return engine->getDeviceManager().deviceManager;
}

const juce::AudioDeviceManager& AudioSession::getJuceDeviceManager() const noexcept
{
    return engine->getDeviceManager().deviceManager;
}

namespace {
juce::String formatDeviceInventory(juce::AudioDeviceManager& juceDm, bool includeActiveState)
{
    juce::StringArray lines;

    lines.add("Kantus Audio & MIDI Device Inventory");
    lines.add("====================================");

    if (includeActiveState) {
        if (auto* current = juceDm.getCurrentAudioDevice()) {
            lines.add("Active Audio Type:   " + juceDm.getCurrentAudioDeviceType());
            lines.add("Active Audio Device: " + current->getName());
            lines.add("Sample Rate:         " + juce::String(current->getCurrentSampleRate(), 0) + " Hz");
            lines.add("Buffer Size:         " + juce::String(current->getCurrentBufferSizeSamples()) + " samples");
            lines.add("Input Channels:      " + juce::String(current->getInputChannelNames().size()));
            lines.add("Output Channels:     " + juce::String(current->getOutputChannelNames().size()));
        } else {
            lines.add("Active Audio Device: (none open)");
        }
        lines.add("");
    } else {
        lines.add("Probe Mode:          Silent (no audio streams opened)");
        lines.add("");
    }

    lines.add("Audio Device Types:");
    for (auto* type : juceDm.getAvailableDeviceTypes()) {
        if (type == nullptr)
            continue;
        type->scanForDevices();
        lines.add("  [" + type->getTypeName() + "]");

        const auto inputs = type->getDeviceNames(true);
        lines.add("    Inputs (" + juce::String(inputs.size()) + "):");
        for (const auto& name : inputs) {
            const juce::String tag = name.containsIgnoreCase("MOTU") ? " [MOTU match]" : "";
            lines.add("      - " + name + tag);
        }

        const auto outputs = type->getDeviceNames(false);
        lines.add("    Outputs (" + juce::String(outputs.size()) + "):");
        for (const auto& name : outputs) {
            const juce::String tag = name.containsIgnoreCase("MOTU") ? " [MOTU match]" : "";
            lines.add("      - " + name + tag);
        }
    }

    lines.add("");
    const auto midiInputs = juce::MidiInput::getAvailableDevices();
    lines.add("MIDI Inputs (" + juce::String(midiInputs.size()) + "):");
    for (const auto& info : midiInputs) {
        const juce::String tag = (info.name.containsIgnoreCase("Launchkey") || info.name.containsIgnoreCase("Novation"))
                                     ? " [Launchkey/Novation match]"
                                     : "";
        const juce::String enabled = (includeActiveState && juceDm.isMidiInputDeviceEnabled(info.identifier))
                                         ? " (enabled)"
                                         : "";
        lines.add("  - " + info.name + enabled + tag);
    }

    const auto midiOutputs = juce::MidiOutput::getAvailableDevices();
    lines.add("MIDI Outputs (" + juce::String(midiOutputs.size()) + "):");
    for (const auto& info : midiOutputs) {
        const juce::String tag = (info.name.containsIgnoreCase("Launchkey") || info.name.containsIgnoreCase("Novation"))
                                     ? " [Launchkey/Novation match]"
                                     : "";
        lines.add("  - " + info.name + tag);
    }

    return lines.joinIntoString("\n") + "\n";
}
} // namespace

juce::String AudioSession::probeDevicesSilently()
{
    juce::AudioDeviceManager passiveDm;
    return formatDeviceInventory(passiveDm, false);
}

juce::String AudioSession::listDevicesReport()
{
    return formatDeviceInventory(getJuceDeviceManager(), true);
}

juce::String AudioSession::getActiveDeviceSummary() const
{
    const auto& juceDm = getJuceDeviceManager();
    if (auto* current = juceDm.getCurrentAudioDevice()) {
        auto typeLabel = juceDm.getCurrentAudioDeviceType();
        if (typeLabel.containsIgnoreCase("Windows Audio"))
            typeLabel = "WASAPI";
        else if (typeLabel.containsIgnoreCase("ASIO"))
            typeLabel = "ASIO";

        const double kHz = current->getCurrentSampleRate() / 1000.0;
        const int buf = current->getCurrentBufferSizeSamples();
        const auto sep = juce::String::fromUTF8(" \xc2\xb7 ");
        return typeLabel + sep + current->getName() + sep
               + juce::String(kHz, (std::abs(kHz - std::round(kHz)) < 0.05 ? 0 : 1))
               + " kHz / " + juce::String(buf);
    }
    return juce::String::fromUTF8("Audio Standby \xc2\xb7 ASIO Ready");
}

bool AudioSession::isUsingAsio() const noexcept
{
    return getJuceDeviceManager().getCurrentAudioDeviceType().containsIgnoreCase("ASIO");
}

void AudioSession::togglePlay()
{
    auto& transport = edit->getTransport();
    if (transport.isPlaying())
        transport.stop(false, false);
    else
        transport.play(false);
}

void AudioSession::stop()
{
    edit->getTransport().stop(false, false);
}

void AudioSession::rewindToStart()
{
    edit->getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
}

void AudioSession::toggleRecord(int preferredTrackIndex)
{
    if (edit == nullptr)
        return;

    auto& transport = edit->getTransport();
    if (transport.isRecording()) {
        const bool wasLooping = transport.looping.get();
        transport.stopRecording(false);

        if (wasLooping && projectController != nullptr) {
            for (auto* track : te::getAudioTracks(*edit)) {
                if (track == nullptr
                    || ProjectController::isAuxBusTrack(*track)
                    || ProjectController::isMidiTrack(*track)
                    || !projectController->isTrackArmed(*track)) {
                    continue;
                }

                // Collect existing take files so repeated recordings don't duplicate entries.
                std::vector<juce::File> seenFiles;
                for (const auto& t : projectController->getTakes(*track))
                    seenFiles.push_back(t.audioFile);

                auto hasTakeFile = [&](const juce::File& file) {
                    return std::find(seenFiles.begin(), seenFiles.end(), file) != seenFiles.end();
                };

                // Snapshot wave clips before mutating track clips via addTakeToFolder.
                std::vector<te::WaveAudioClip*> multiTakeClips;
                for (auto* clip : track->getClips()) {
                    if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip)) {
                        if (waveClip->getTakes().size() > 1)
                            multiTakeClips.push_back(waveClip);
                    }
                }

                for (auto* waveClip : multiTakeClips) {
                    const auto takes = waveClip->getTakes();
                    const auto pos = waveClip->getPosition();
                    const double startBeat = edit->tempoSequence.toBeats(pos.getStart()).inBeats();
                    const double endBeat = edit->tempoSequence.toBeats(pos.getEnd()).inBeats();
                    const double lengthBeats = std::max(0.25, endBeat - startBeat);

                    for (int i = 0; i < takes.size(); ++i) {
                        const juce::File takeFile = te::SourceFileReference::findFileFromString(
                            *edit, takes.getUnchecked(i).toString());
                        if (takeFile.existsAsFile() && !hasTakeFile(takeFile)) {
                            seenFiles.push_back(takeFile);
                            projectController->addTakeToFolder(
                                *track,
                                takeFile,
                                startBeat,
                                lengthBeats,
                                "Take " + juce::String(projectController->getTakeCount(*track) + 1));
                        }
                    }
                }
            }
        }

        notifySessionMutated();
        return;
    }

    // Starting recording: NEVER silently roll into the void — ensure at least one track is armed.
    if (projectController != nullptr) {
        bool anyArmed = false;
        for (auto* track : te::getAudioTracks(*edit)) {
            if (track != nullptr && projectController->isTrackArmed(*track)) {
                anyArmed = true;
                break;
            }
        }

        if (!anyArmed) {
            te::AudioTrack* targetTrack = audioTrackAt(*edit, preferredTrackIndex);
            if (targetTrack == nullptr || ProjectController::isAuxBusTrack(*targetTrack))
                targetTrack = audioTrackAt(*edit, 0);
            if (targetTrack != nullptr && ProjectController::isAuxBusTrack(*targetTrack)) {
                targetTrack = nullptr;
                for (auto* candidate : te::getAudioTracks(*edit)) {
                    if (candidate != nullptr && !ProjectController::isAuxBusTrack(*candidate)) {
                        targetTrack = candidate;
                        break;
                    }
                }
            }

            if (targetTrack != nullptr)
                projectController->setTrackArmed(*targetTrack, true);
        }
    }

    transport.record(false, false);
    notifySessionMutated();
}

void AudioSession::toggleCycle()
{
    auto& transport = edit->getTransport();
    transport.looping = !transport.looping.get();
    notifySessionMutated();
}

void AudioSession::toggleMetronome()
{
    edit->clickTrackEnabled = !edit->clickTrackEnabled.get();
    notifySessionMutated();
}

void AudioSession::toggleCountIn()
{
    if (edit == nullptr)
        return;

    const bool enabled = isCountInEnabled();
    edit->setCountInMode(enabled ? te::Edit::CountIn::none : te::Edit::CountIn::oneBar);
    notifySessionMutated();
}

void AudioSession::toggleLowLatencyMode()
{
    const bool next = !lowLatencyEnabled.load(std::memory_order_relaxed);
    lowLatencyEnabled.store(next, std::memory_order_relaxed);
    if (pluginHost != nullptr && edit != nullptr)
        pluginHost->setLowLatencyMode(*edit, next);
    notifySessionMutated();
}

void AudioSession::panicSilence()
{
    if (edit == nullptr)
        return;

    edit->getTransport().stop(false, false);

    // Silence all active voices across every synth plugin in the edit.
    for (auto* plugin : te::getAllPlugins(*edit, false)) {
        if (plugin != nullptr && plugin->isSynth())
            plugin->midiPanic();
    }

    // Turn off all track input monitoring and hardware monitor modes.
    if (projectController != nullptr) {
        for (auto* track : te::getAudioTracks(*edit)) {
            if (track != nullptr)
                projectController->setTrackMonitoring(*track, false);
        }
    }
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr)
            instance->getInputDevice().setMonitorMode(te::InputDevice::MonitorMode::off);
    }
    if (hardwareDevicesOpened && engine != nullptr) {
        if (auto* wip = engine->getDeviceManager().getWaveInDevice(0))
            wip->setMonitorMode(te::InputDevice::MonitorMode::off);
    }

    edit->playInStopEnabled = false;
    notifySessionMutated();
}

void AudioSession::setBpm(double bpm)
{
    if (edit == nullptr)
        return;

    const double clamped = std::clamp(bpm, 20.0, 300.0);
    edit->getUndoManager().beginNewTransaction("Change Tempo");
    if (auto* tempoSetting = edit->tempoSequence.getTempo(0))
        tempoSetting->setBpm(clamped);
    notifySessionMutated();
}

void AudioSession::setTimeSignature(int numerator, int denominator)
{
    if (edit == nullptr)
        return;

    const int clampedNum = std::clamp(numerator, 1, 32);
    const int validDenom = sanitizeTimeSigDenominator(denominator);

    edit->getUndoManager().beginNewTransaction("Change Time Signature");
    if (auto* ts = edit->tempoSequence.getTimeSig(0)) {
        ts->numerator = clampedNum;
        ts->denominator = validDenom;
    }
    notifySessionMutated();
}

void AudioSession::setPositionBeats(double beats)
{
    if (edit == nullptr)
        return;

    const double clamped = std::max(0.0, beats);
    const auto pos = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(clamped));
    edit->getTransport().setPosition(pos);
}

void AudioSession::setCycleRangeBeats(double startBeat, double endBeat)
{
    if (edit == nullptr)
        return;

    if (endBeat < startBeat)
        std::swap(startBeat, endBeat);

    const double clampedStart = std::max(0.0, startBeat);
    const double clampedEnd = std::max(clampedStart + 0.25, endBeat);
    const auto startTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(clampedStart));
    const auto endTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(clampedEnd));
    edit->getTransport().setLoopRange({ startTime, endTime });
    notifySessionMutated();
}

bool AudioSession::isPlaying() const
{
    return edit->getTransport().isPlaying();
}

bool AudioSession::isRecording() const
{
    return edit->getTransport().isRecording();
}

bool AudioSession::isCycleEnabled() const
{
    return edit->getTransport().looping.get();
}

bool AudioSession::isMetronomeEnabled() const
{
    return edit->clickTrackEnabled.get();
}

bool AudioSession::isCountInEnabled() const
{
    return edit != nullptr && edit->getCountInMode() != te::Edit::CountIn::none;
}

double AudioSession::getBpm() const
{
    return edit->tempoSequence.getBpmAt(edit->getTransport().getPosition());
}

void AudioSession::getTimeSignature(int& numerator, int& denominator) const
{
    const auto& ts = edit->tempoSequence.getTimeSigAt(edit->getTransport().getPosition());
    numerator = ts.numerator;
    denominator = ts.denominator;
}

juce::String AudioSession::getBarsBeatsTicksString() const
{
    const auto pos = edit->getTransport().getPosition();
    const auto bb = edit->tempoSequence.toBarsAndBeats(pos);
    const int bar = std::max(1, bb.bars + 1);
    const int beat = std::max(1, bb.getWholeBeats() + 1);
    const double frac = std::clamp(bb.getFractionalBeats().inBeats(), 0.0, 0.9999);
    const int div = std::clamp(static_cast<int>(frac * 4.0) + 1, 1, 4);
    const double divFrac = (frac * 4.0) - static_cast<double>(div - 1);
    const int tick = std::clamp(static_cast<int>(divFrac * 240.0) + 1, 1, 240);

    return juce::String::formatted("%03d %d %d %03d", bar, beat, div, tick);
}

bool AudioSession::isTrackArmed(int trackIndex) const
{
    if (projectController == nullptr)
        return false;
    if (const auto* t = audioTrackAt(*edit, trackIndex))
        return projectController->isTrackArmed(*t);
    return false;
}

void AudioSession::setTrackArmed(int trackIndex, bool armed)
{
    if (projectController == nullptr)
        return;
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        projectController->setTrackArmed(*t, armed);
        notifySessionMutated();
    }
}

bool AudioSession::isTrackMonitoring(int trackIndex) const
{
    if (projectController == nullptr)
        return false;
    if (const auto* t = audioTrackAt(*edit, trackIndex))
        return projectController->isTrackMonitoring(*t);
    return false;
}

void AudioSession::setTrackMonitoring(int trackIndex, bool monitoring)
{
    if (projectController == nullptr)
        return;
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        projectController->setTrackMonitoring(*t, monitoring);
        notifySessionMutated();
    }
}

bool AudioSession::isTrackMuted(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        return t->isMuted(false);
    return false;
}

void AudioSession::setTrackMuted(int trackIndex, bool muted)
{
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        projectController->setTrackMuted(*t, muted);
        notifySessionMutated();
    }
}

bool AudioSession::isTrackSoloed(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        return t->isSolo(false);
    return false;
}

void AudioSession::setTrackSoloed(int trackIndex, bool soloed)
{
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        projectController->setTrackSoloed(*t, soloed);
        notifySessionMutated();
    }
}

float AudioSession::getTrackVolumeNormalized(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        if (auto* vol = t->getVolumePlugin())
            return vol->getSliderPos();
    return 0.78f;
}

void AudioSession::setTrackVolumeNormalized(int trackIndex, float normalized)
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        projectController->setTrackVolumeNormalized(*t, normalized);
}

juce::String AudioSession::getTrackName(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        return t->getName();
    return {};
}

float AudioSession::consumeInputPeak() const noexcept
{
    return inputLevelMeter != nullptr ? static_cast<float>(inputLevelMeter->getCurrentLevel()) : 0.0f;
}

float AudioSession::getMasterPeakL() const noexcept
{
    if (attachedMasterLevels != nullptr) {
        const float linear = levelDbToLinear(masterLevelClient.getAndClearAudioLevel(0).dB);
        lastMasterPeakL.store(linear, std::memory_order_relaxed);
        return linear;
    }
    return outputLevelMeter != nullptr ? static_cast<float>(outputLevelMeter->getCurrentLevel()) : 0.0f;
}

float AudioSession::getMasterPeakR() const noexcept
{
    if (attachedMasterLevels != nullptr) {
        const float linear = (masterLevelClient.getNumChannelsUsed() > 1)
                                 ? levelDbToLinear(masterLevelClient.getAndClearAudioLevel(1).dB)
                                 : lastMasterPeakL.load(std::memory_order_relaxed);
        lastMasterPeakR.store(linear, std::memory_order_relaxed);
        return linear;
    }
    return outputLevelMeter != nullptr ? static_cast<float>(outputLevelMeter->getCurrentLevel()) : 0.0f;
}

float AudioSession::getOutputPeak() const noexcept
{
    if (outputLevelMeter != nullptr)
        return static_cast<float>(outputLevelMeter->getCurrentLevel());
    return std::max(lastMasterPeakL.load(std::memory_order_relaxed),
                    lastMasterPeakR.load(std::memory_order_relaxed));
}

juce::String AudioSession::getLastMidiActivity() const
{
    const int note = lastMidiNote.load(std::memory_order_relaxed);
    const std::int64_t ts = lastMidiTimestampMs.load(std::memory_order_relaxed);
    if (note < 0)
        return {};
    const auto age = juce::Time::currentTimeMillis() - ts;
    if (age > 2500)
        return {};

    return juce::MidiMessage::getMidiNoteName(note, true, true, 4)
           + juce::String::fromUTF8(" \xc2\xb7 ")
           + juce::String(lastMidiVelocity.load(std::memory_order_relaxed));
}

void AudioSession::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message)
{
    if (message.isNoteOn()) {
        lastMidiNote.store(message.getNoteNumber(), std::memory_order_relaxed);
        lastMidiVelocity.store(message.getVelocity(), std::memory_order_relaxed);
        lastMidiTimestampMs.store(juce::Time::currentTimeMillis(), std::memory_order_relaxed);
    }
}

} // namespace kantus
