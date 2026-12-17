#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_core/juce_core.h>

#include <optional>

namespace kantus {

/** Persisted audio device setup used at start-up. Lives in kantus-settings.xml in the
    user application data folder. The pure XML and inventory helpers are testable
    without opening a real device. */
struct AudioDeviceSnapshot {
    juce::String deviceType;
    juce::String inputDevice;
    juce::String outputDevice;
    double sampleRate = 0.0;
    int bufferSize = 0;

    bool isValid() const noexcept { return deviceType.isNotEmpty() || outputDevice.isNotEmpty(); }
};

struct AudioDeviceInventory {
    juce::StringArray deviceTypes;
    juce::StringArray inputNames;
    juce::StringArray outputNames;
};

enum class AudioDeviceState { ok, fallback, rateChanged, missing };

/** The device state to show the owner: missing when no device is open and running, fallback
    when the actual type or output differs from the saved setup, rateChanged when the saved
    device runs at another rate, otherwise ok. */
AudioDeviceState describeAudioDeviceState(const AudioDeviceSnapshot& saved, bool hasSaved,
                                          const AudioDeviceSnapshot& actual, bool deviceOpenAndRunning);
juce::String audioDeviceNoticeText(AudioDeviceState state,
                                   const AudioDeviceSnapshot& saved,
                                   const AudioDeviceSnapshot& actual);
bool shouldTryReconnect(AudioDeviceState state, bool hasSaved, bool transportStopped,
                        juce::int64 msSinceLastTry);

class AudioDeviceSettings {
public:
    explicit AudioDeviceSettings(juce::File settingsFile);

    static juce::File getDefaultFile();

    bool save(const AudioDeviceSnapshot& snapshot) const;
    bool load(AudioDeviceSnapshot& snapshot) const;

    static juce::String toXmlString(const AudioDeviceSnapshot& snapshot);
    static std::optional<AudioDeviceSnapshot> fromXmlString(const juce::String& xmlText);

    static AudioDeviceInventory inventoryFromManager(juce::AudioDeviceManager& manager);
    static juce::String unavailableReason(const AudioDeviceSnapshot& snapshot,
                                          const AudioDeviceInventory& inventory);
    static bool hasMotuDevice(const AudioDeviceInventory& inventory);
    static AudioDeviceSnapshot motuQuickPreset(const AudioDeviceInventory& inventory);
    static AudioDeviceSnapshot snapshotFromManager(juce::AudioDeviceManager& manager);

    /** Builds a setup for setAudioDeviceSetup from a saved snapshot. The names
        are copied even when empty: after a type switch, keeping the previous
        type's device names makes JUCE open a device that does not exist. */
    static juce::AudioDeviceManager::AudioDeviceSetup buildSetup(
        const juce::AudioDeviceManager::AudioDeviceSetup& currentSetup,
        const AudioDeviceSnapshot& snapshot);

    static juce::String formatRequestedVersusActual(int requestedBuffer,
                                                    int actualBuffer,
                                                    double requestedRate,
                                                    double actualRate);

    /** True the first time a fallback notice is taken, false afterwards. */
    bool takeFallbackNoticeOnce();

    /** A wrapper or virtual ASIO driver (ASIO4ALL, FlexASIO, FL Studio ASIO, ReaRoute,
        Voicemeeter, Generic Low Latency): never picked automatically, because these grab
        endpoints, crash when unconfigured, or hang start-up. */
    static bool isAsioWrapperDriver(const juce::String& driverName);
    /** The interface's own ASIO driver at 48 kHz / 128 samples, scanning only the ASIO type's
        device names. A MOTU driver wins; otherwise the first hardware driver. Invalid when the
        machine has no hardware ASIO driver. */
    static AudioDeviceSnapshot vendorAsioPreset(juce::AudioDeviceManager& manager);
    /** The pure part of vendorAsioPreset: the preset for an ASIO type with these driver names. */
    static AudioDeviceSnapshot vendorAsioPresetFromNames(const juce::String& asioTypeName,
                                                         const juce::StringArray& driverNames);
    static bool isAsioType(const juce::String& deviceType) { return deviceType.containsIgnoreCase("ASIO"); }

    /** The one-time move from a saved non-ASIO setup to the vendor ASIO driver has happened
        (tried once; a later manual choice of another driver sticks). */
    bool asioPreferenceApplied() const;
    void markAsioPreferenceApplied() const;

private:
    juce::File file;
    bool fallbackNoticeTaken = false;
};

} // namespace kantus
