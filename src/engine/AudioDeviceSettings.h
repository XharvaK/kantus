#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_core/juce_core.h>

#include <optional>

namespace kantus {

/** Persisted audio device setup used at start-up. Lives in settings.xml in the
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

private:
    juce::File file;
    bool fallbackNoticeTaken = false;
};

} // namespace kantus
