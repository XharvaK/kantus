#include "engine/AudioSession.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"

#include <algorithm>
#include <cmath>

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

        auto& dm = engine->getDeviceManager();
        if (auto* wip = dm.getWaveInDevice(0)) {
            wip->setChannelConfiguration(te::ChannelConfiguration::mono());
            wip->setMonitorMode(te::InputDevice::MonitorMode::off);
            wip->setEnabled(true);
        }
        edit->playInStopEnabled = false;
        edit->getTransport().ensureContextAllocated();

        if (auto* vocalTrack = audioTrackAt(*edit, 0)) {
            for (auto* instance : edit->getAllInputDevices()) {
                if (instance->getInputDevice().getDeviceType() == te::InputDevice::waveDevice) {
                    [[maybe_unused]] auto res = instance->setTarget(vocalTrack->itemID, true, &edit->getUndoManager(), 0);
                    instance->setRecordingEnabled(vocalTrack->itemID, false);
                    break;
                }
            }
        }
        if (auto* midiTrack = audioTrackAt(*edit, 1)) {
            for (auto* instance : edit->getAllInputDevices()) {
                if (instance->getInputDevice().getDeviceType() == te::InputDevice::physicalMidiDevice) {
                    [[maybe_unused]] auto res = instance->setTarget(midiTrack->itemID, true, &edit->getUndoManager(), 0);
                    instance->setRecordingEnabled(midiTrack->itemID, false);
                    break;
                }
            }
        }
    }

    edit->getUndoManager().clearUndoHistory();
}

AudioSession::~AudioSession()
{
    if (pluginHost != nullptr)
        pluginHost->closeAllEditorWindows();

    if (engine != nullptr) {
        auto& juceDm = getJuceDeviceManager();
        if (midiCallbackRegistered)
            juceDm.removeMidiInputDeviceCallback({}, this);
    }

    inputLevelMeter = nullptr;
    outputLevelMeter = nullptr;

    if (edit != nullptr)
        edit->getTransport().stop(false, false);

    projectController.reset();
    pluginHost.reset();
    edit.reset();
    if (engine != nullptr)
        engine->getTemporaryFileManager().getTempDirectory().deleteRecursively();
    engine.reset();
}

void AudioSession::seedStarterProject()
{
    if (edit == nullptr || pluginHost == nullptr)
        return;

    edit->ensureNumberOfAudioTracks(2);

    if (auto* tempoSetting = edit->tempoSequence.getTempo(0))
        tempoSetting->setBpm(120.0);

    const auto loopStart = edit->tempoSequence.toTime(te::tempo::BarsAndBeats{ 0, te::BeatDuration::fromBeats(0.0) });
    const auto loopEnd = edit->tempoSequence.toTime(te::tempo::BarsAndBeats{ 4, te::BeatDuration::fromBeats(0.0) });
    edit->getTransport().setLoopRange({ loopStart, loopEnd });
    edit->clickTrackEnabled = false;
    edit->playInStopEnabled = false;

    // Track 0: Lead Vocal Audio Track with Channel EQ, Dynamics, and Utility/Tuner
    if (auto* vocalTrack = audioTrackAt(*edit, 0)) {
        vocalTrack->setName("Audio 1 - Vocals");
        vocalTrack->state.setProperty("kantusTrackKind", "audio", nullptr);

        if (auto eqPtr = pluginHost->insertBuiltInOnTrack(*vocalTrack, ChannelEqPlugin::xmlTypeName)) {
            if (auto* eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get())) {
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
        }

        pluginHost->insertBuiltInOnTrack(*vocalTrack, ChannelDynamicsPlugin::xmlTypeName);
        pluginHost->insertBuiltInOnTrack(*vocalTrack, UtilityTunerPlugin::xmlTypeName);

        if (projectController != nullptr && projectController->getTakeCount(*vocalTrack) == 0) {
            projectController->addTakeToFolder(
                *vocalTrack,
                juce::File{},
                0.0,
                16.0,
                juce::String::fromUTF8("Take 1 \xc2\xb7 R\xc3\x98" "DE PodMic"));
            projectController->addTakeToFolder(
                *vocalTrack,
                juce::File{},
                0.0,
                16.0,
                juce::String::fromUTF8("Take 2 \xc2\xb7 Vocal Double"));
            projectController->applyQuickSwipeComp(*vocalTrack, 0, 0.0, 8.0);
            projectController->applyQuickSwipeComp(*vocalTrack, 1, 8.0, 16.0);
            projectController->setTakeFolderExpanded(*vocalTrack, false);
        }
    }

    // Track 1: Starter Instrument MIDI Track with 4-bar chord & melody clip
    if (auto* midiTrack = audioTrackAt(*edit, 1)) {
        midiTrack->setName("Inst 1 - MIDI");
        midiTrack->state.setProperty("kantusTrackKind", "midi", nullptr);

        if (auto instPtr = pluginHost->insertBuiltInOnTrack(*midiTrack, StarterInstrumentPlugin::xmlTypeName, 0)) {
            if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(instPtr.get()))
                starter->setPreset(0); // Warm Electric Piano
        }

        if (auto eqPtr = pluginHost->insertBuiltInOnTrack(*midiTrack, ChannelEqPlugin::xmlTypeName)) {
            if (auto* eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get())) {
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

    // Master Bus: Channel EQ + Safety Limiter
    auto& masterList = edit->getMasterPluginList();
    if (masterList.findFirstPluginOfType<ChannelEqPlugin>() == nullptr) {
        if (auto masterEq = edit->getPluginCache().createNewPlugin(ChannelEqPlugin::xmlTypeName, {})) {
            if (auto* eq = dynamic_cast<ChannelEqPlugin*>(masterEq.get())) {
                ChannelEqPlugin::Band masterAir;
                masterAir.enabled = true;
                masterAir.type = ChannelEqPlugin::HighShelf;
                masterAir.freqHz = 11500.0f;
                masterAir.gainDb = 1.0f;
                masterAir.q = 0.707f;
                eq->setBand(7, masterAir);
            }
            masterList.insertPlugin(masterEq, -1, nullptr);
        }
    }
    if (masterList.findFirstPluginOfType<ChannelDynamicsPlugin>() == nullptr) {
        if (auto masterDyn = edit->getPluginCache().createNewPlugin(ChannelDynamicsPlugin::xmlTypeName, {})) {
            if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(masterDyn.get())) {
                dyn->setGateEnabled(false);
                dyn->setCompEnabled(false);
                dyn->setLimiterEnabled(true);
                dyn->setCeilingDb(-0.3f);
            }
            masterList.insertPlugin(masterDyn, -1, nullptr);
        }
    }
}

void AudioSession::replaceEdit(std::unique_ptr<te::Edit> newEdit)
{
    if (newEdit == nullptr)
        return;

    if (pluginHost != nullptr) {
        if (edit != nullptr && lowLatencyEnabled.load(std::memory_order_relaxed))
            pluginHost->setLowLatencyMode(*edit, false);
        pluginHost->closeAllEditorWindows();
    }

    if (edit != nullptr)
        edit->getTransport().stop(false, false);

    newEdit->playInStopEnabled = false;
    newEdit->clickTrackEnabled = false;
    edit = std::move(newEdit);
    lowLatencyEnabled.store(false, std::memory_order_relaxed);

    if (projectController != nullptr)
        projectController->setEdit(*edit);

    if (hardwareDevicesOpened) {
        auto& dm = engine->getDeviceManager();
        if (auto* wip = dm.getWaveInDevice(0))
            wip->setMonitorMode(te::InputDevice::MonitorMode::off);
        edit->getTransport().ensureContextAllocated();
    }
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

void AudioSession::toggleRecord()
{
    auto& transport = edit->getTransport();
    if (transport.isRecording())
        transport.stopRecording(false);
    else
        transport.record(false, true);
}

void AudioSession::toggleCycle()
{
    auto& transport = edit->getTransport();
    transport.looping = !transport.looping.get();
}

void AudioSession::toggleMetronome()
{
    edit->clickTrackEnabled = !edit->clickTrackEnabled.get();
}

void AudioSession::toggleLowLatencyMode()
{
    const bool next = !lowLatencyEnabled.load(std::memory_order_relaxed);
    lowLatencyEnabled.store(next, std::memory_order_relaxed);
    if (pluginHost != nullptr && edit != nullptr)
        pluginHost->setLowLatencyMode(*edit, next);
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
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        for (auto* instance : edit->getAllInputDevices())
            if (te::isOnTargetTrack(*instance, *t, 0))
                return instance->isRecordingEnabled(t->itemID);
    }
    return false;
}

void AudioSession::setTrackArmed(int trackIndex, bool armed)
{
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        for (auto* instance : edit->getAllInputDevices())
            if (te::isOnTargetTrack(*instance, *t, 0))
                instance->setRecordingEnabled(t->itemID, armed);
    }
}

bool AudioSession::isTrackMonitoring(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        for (auto* instance : edit->getAllInputDevices())
            if (te::isOnTargetTrack(*instance, *t, 0))
                return instance->isLivePlayEnabled(*t);
    }
    return false;
}

void AudioSession::setTrackMonitoring(int trackIndex, bool monitoring)
{
    if (auto* t = audioTrackAt(*edit, trackIndex)) {
        for (auto* instance : edit->getAllInputDevices()) {
            if (te::isOnTargetTrack(*instance, *t, 0)) {
                instance->getInputDevice().setMonitorMode(
                    monitoring ? te::InputDevice::MonitorMode::on : te::InputDevice::MonitorMode::off);
            }
        }
    }

    bool anyMonitoring = false;
    for (auto* track : te::getAudioTracks(*edit)) {
        for (auto* instance : edit->getAllInputDevices()) {
            if (te::isOnTargetTrack(*instance, *track, 0) && instance->isLivePlayEnabled(*track)) {
                anyMonitoring = true;
                break;
            }
        }
        if (anyMonitoring)
            break;
    }
    edit->playInStopEnabled = anyMonitoring;
}

bool AudioSession::isTrackMuted(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        return t->isMuted(false);
    return false;
}

void AudioSession::setTrackMuted(int trackIndex, bool muted)
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        t->setMute(muted);
}

bool AudioSession::isTrackSoloed(int trackIndex) const
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        return t->isSolo(false);
    return false;
}

void AudioSession::setTrackSoloed(int trackIndex, bool soloed)
{
    if (auto* t = audioTrackAt(*edit, trackIndex))
        t->setSolo(soloed);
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
        if (auto* vol = t->getVolumePlugin())
            vol->setSliderPos(std::clamp(normalized, 0.0f, 1.0f));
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

float AudioSession::getOutputPeak() const noexcept
{
    return outputLevelMeter != nullptr ? static_cast<float>(outputLevelMeter->getCurrentLevel()) : 0.0f;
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
