#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <cstdint>
#include <memory>

namespace kantus {

namespace te = tracktion;

class PluginHostManager;
class ProjectController;

/** Owns the Tracktion Engine, active Edit, PluginHostManager, ProjectController, device selection, and live telemetry. */
class AudioSession final : private juce::MidiInputCallback {
public:
    explicit AudioSession(bool openHardwareDevices = true);
    ~AudioSession() override;

    AudioSession(const AudioSession&) = delete;
    AudioSession& operator=(const AudioSession&) = delete;

    te::Engine& getEngine() noexcept { return *engine; }
    te::Edit& getEdit() noexcept { return *edit; }
    const te::Edit& getEdit() const noexcept { return *edit; }

    PluginHostManager& getPluginHostManager() noexcept { return *pluginHost; }
    const PluginHostManager& getPluginHostManager() const noexcept { return *pluginHost; }

    ProjectController& getProjectController() noexcept { return *projectController; }
    const ProjectController& getProjectController() const noexcept { return *projectController; }

    /** Replaces the active Edit (e.g. when loading a .kantus project bundle). */
    void replaceEdit(std::unique_ptr<te::Edit> newEdit);

    juce::AudioDeviceManager& getJuceDeviceManager() noexcept;
    const juce::AudioDeviceManager& getJuceDeviceManager() const noexcept;

    /** Enumerates ASIO, WASAPI, and MIDI devices into a human-readable report. */
    juce::String listDevicesReport();

    /** Enumerates all audio/MIDI devices without opening any live audio stream. */
    static juce::String probeDevicesSilently();

    /** Concise single-line hardware status for the Control Bar pill. */
    juce::String getActiveDeviceSummary() const;

    /** Returns true when an ASIO device is currently active. */
    bool isUsingAsio() const noexcept;

    // Transport and session toggles
    void togglePlay();
    void stop();
    void rewindToStart();
    void toggleRecord();
    void toggleCycle();
    void toggleMetronome();
    void toggleLowLatencyMode();

    bool isPlaying() const;
    bool isRecording() const;
    bool isCycleEnabled() const;
    bool isMetronomeEnabled() const;
    bool isLowLatencyEnabled() const noexcept { return lowLatencyEnabled.load(std::memory_order_relaxed); }

    double getBpm() const;
    void getTimeSignature(int& numerator, int& denominator) const;
    juce::String getBarsBeatsTicksString() const;

    // Track state helpers
    bool isTrackArmed(int trackIndex) const;
    void setTrackArmed(int trackIndex, bool armed);
    bool isTrackMonitoring(int trackIndex) const;
    void setTrackMonitoring(int trackIndex, bool monitoring);
    bool isTrackMuted(int trackIndex) const;
    void setTrackMuted(int trackIndex, bool muted);
    bool isTrackSoloed(int trackIndex) const;
    void setTrackSoloed(int trackIndex, bool soloed);
    float getTrackVolumeNormalized(int trackIndex) const;
    void setTrackVolumeNormalized(int trackIndex, float normalized);
    juce::String getTrackName(int trackIndex) const;

    /** Reads the live input level (0.0 .. 1.0+). */
    float consumeInputPeak() const noexcept;

    /** Reads the live hardware output level (0.0 .. 1.0+). */
    float getOutputPeak() const noexcept;

    /** Returns a recent MIDI activity string (e.g. "C4 · 96") or empty if idle. */
    juce::String getLastMidiActivity() const;

private:
    void configurePreferredHardware();
    void seedStarterProject();

    void handleIncomingMidiMessage(juce::MidiInput* source,
                                   const juce::MidiMessage& message) override;

    std::unique_ptr<te::Engine> engine;
    std::unique_ptr<te::Edit> edit;
    std::unique_ptr<PluginHostManager> pluginHost;
    std::unique_ptr<ProjectController> projectController;

    bool hardwareDevicesOpened = false;
    bool midiCallbackRegistered = false;
    juce::AudioDeviceManager::LevelMeter::Ptr inputLevelMeter;
    juce::AudioDeviceManager::LevelMeter::Ptr outputLevelMeter;

    std::atomic<bool> lowLatencyEnabled { false };
    std::atomic<int> lastMidiNote { -1 };
    std::atomic<int> lastMidiVelocity { 0 };
    std::atomic<std::int64_t> lastMidiTimestampMs { 0 };
};

} // namespace kantus
