#include "engine/AudioDeviceSettings.h"

namespace kantus {

AudioDeviceSettings::AudioDeviceSettings(juce::File settingsFile)
    : file(std::move(settingsFile))
{
}

juce::File AudioDeviceSettings::getDefaultFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Kantus")
        .getChildFile("settings.xml");
}

bool AudioDeviceSettings::save(const AudioDeviceSnapshot& snapshot) const
{
    juce::ignoreUnused(snapshot);
    return false;
}

bool AudioDeviceSettings::load(AudioDeviceSnapshot& snapshot) const
{
    juce::ignoreUnused(snapshot);
    return false;
}

juce::String AudioDeviceSettings::toXmlString(const AudioDeviceSnapshot& snapshot)
{
    juce::ignoreUnused(snapshot);
    return {};
}

std::optional<AudioDeviceSnapshot> AudioDeviceSettings::fromXmlString(const juce::String& xmlText)
{
    juce::ignoreUnused(xmlText);
    return std::nullopt;
}

AudioDeviceInventory AudioDeviceSettings::inventoryFromManager(juce::AudioDeviceManager& manager)
{
    juce::ignoreUnused(manager);
    return {};
}

juce::String AudioDeviceSettings::unavailableReason(const AudioDeviceSnapshot& snapshot,
                                                    const AudioDeviceInventory& inventory)
{
    juce::ignoreUnused(snapshot, inventory);
    return "not implemented";
}

bool AudioDeviceSettings::hasMotuDevice(const AudioDeviceInventory& inventory)
{
    juce::ignoreUnused(inventory);
    return false;
}

AudioDeviceSnapshot AudioDeviceSettings::motuQuickPreset(const AudioDeviceInventory& inventory)
{
    juce::ignoreUnused(inventory);
    return {};
}

AudioDeviceSnapshot AudioDeviceSettings::snapshotFromManager(juce::AudioDeviceManager& manager)
{
    juce::ignoreUnused(manager);
    return {};
}

juce::String AudioDeviceSettings::formatRequestedVersusActual(int requestedBuffer,
                                                              int actualBuffer,
                                                              double requestedRate,
                                                              double actualRate)
{
    juce::ignoreUnused(requestedBuffer, actualBuffer, requestedRate, actualRate);
    return {};
}

bool AudioDeviceSettings::takeFallbackNoticeOnce()
{
    if (fallbackNoticeTaken)
        return false;

    fallbackNoticeTaken = true;
    return true;
}

} // namespace kantus
