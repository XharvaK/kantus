#include "engine/AudioDeviceSettings.h"

#include "engine/UserSettingsStore.h"

#include <cmath>

namespace kantus {

namespace {

juce::String formatRateInKHz(double rate)
{
    const double khz = rate / 1000.0;
    if (std::abs(khz - std::round(khz)) < 0.005)
        return juce::String(static_cast<int>(std::lround(khz)));

    juce::String text(khz, 3);
    while (text.endsWithChar('0'))
        text = text.dropLastCharacters(1);
    if (text.endsWithChar('.'))
        text = text.dropLastCharacters(1);
    return text;
}

const juce::Identifier kRootTag("KANTUS_SETTINGS");
const juce::Identifier kAudioTag("AUDIO");
const juce::Identifier kDeviceTypeAttr("deviceType");
const juce::Identifier kInputAttr("inputDevice");
const juce::Identifier kOutputAttr("outputDevice");
const juce::Identifier kSampleRateAttr("sampleRate");
const juce::Identifier kBufferSizeAttr("bufferSize");
const juce::Identifier kAsioPreferenceAppliedAttr("asioPreferenceApplied");

int readIntAttribute(const juce::XmlElement& element, const juce::Identifier& name)
{
    return element.getIntAttribute(name.toString(), 0);
}

double readDoubleAttribute(const juce::XmlElement& element, const juce::Identifier& name)
{
    return element.getDoubleAttribute(name.toString(), 0.0);
}

} // namespace

AudioDeviceState describeAudioDeviceState(const AudioDeviceSnapshot& saved, bool hasSaved,
                                          const AudioDeviceSnapshot& actual, bool deviceOpenAndRunning)
{
    if (! deviceOpenAndRunning)
        return AudioDeviceState::missing;

    if (hasSaved && (actual.deviceType != saved.deviceType
                     || actual.outputDevice != saved.outputDevice))
        return AudioDeviceState::fallback;

    if (hasSaved && saved.sampleRate > 0.0
        && std::abs(saved.sampleRate - actual.sampleRate) > 0.5)
        return AudioDeviceState::rateChanged;

    return AudioDeviceState::ok;
}

juce::String audioDeviceNoticeText(AudioDeviceState state,
                                   const AudioDeviceSnapshot& saved,
                                   const AudioDeviceSnapshot& actual)
{
    switch (state) {
        case AudioDeviceState::missing:
            return "No audio device is open. Kantus reconnects when the device comes back.";
        case AudioDeviceState::fallback:
            return "Kantus is on " + actual.outputDevice + " because " + saved.outputDevice
                   + " is not available. It switches back when the device returns.";
        case AudioDeviceState::rateChanged:
            return saved.outputDevice + " runs at " + formatRateInKHz(actual.sampleRate)
                   + " kHz instead of " + formatRateInKHz(saved.sampleRate) + " kHz.";
        case AudioDeviceState::ok:
            break;
    }

    return {};
}

bool shouldTryReconnect(AudioDeviceState state, bool hasSaved, bool transportStopped,
                        juce::int64 msSinceLastTry)
{
    return (state == AudioDeviceState::missing || state == AudioDeviceState::fallback)
           && hasSaved && transportStopped && msSinceLastTry >= 3000;
}

AudioDeviceSettings::AudioDeviceSettings(juce::File settingsFile)
    : file(std::move(settingsFile))
{
}

juce::File AudioDeviceSettings::getDefaultFile()
{
    return UserSettingsStore::getDefaultFile();
}

bool AudioDeviceSettings::save(const AudioDeviceSnapshot& snapshot) const
{
    if (file == juce::File{} || !snapshot.isValid())
        return false;

    return UserSettingsStore::updateChild(file, kAudioTag.toString(), [&snapshot](juce::XmlElement& audio) {
        audio.setAttribute(kDeviceTypeAttr.toString(), snapshot.deviceType);
        audio.setAttribute(kInputAttr.toString(), snapshot.inputDevice);
        audio.setAttribute(kOutputAttr.toString(), snapshot.outputDevice);
        audio.setAttribute(kSampleRateAttr.toString(), snapshot.sampleRate);
        audio.setAttribute(kBufferSizeAttr.toString(), snapshot.bufferSize);
    });
}

bool AudioDeviceSettings::load(AudioDeviceSnapshot& snapshot) const
{
    if (file == juce::File{} || !file.existsAsFile())
        return false;

    const auto parsed = fromXmlString(file.loadFileAsString());
    if (!parsed.has_value())
        return false;

    snapshot = *parsed;
    return true;
}

juce::String AudioDeviceSettings::toXmlString(const AudioDeviceSnapshot& snapshot)
{
    if (!snapshot.isValid())
        return {};

    juce::XmlElement root(kRootTag.toString());
    root.setAttribute("version", 1);

    auto* audio = root.createNewChildElement(kAudioTag.toString());
    audio->setAttribute(kDeviceTypeAttr.toString(), snapshot.deviceType);
    audio->setAttribute(kInputAttr.toString(), snapshot.inputDevice);
    audio->setAttribute(kOutputAttr.toString(), snapshot.outputDevice);
    audio->setAttribute(kSampleRateAttr.toString(), snapshot.sampleRate);
    audio->setAttribute(kBufferSizeAttr.toString(), snapshot.bufferSize);

    return root.toString();
}

std::optional<AudioDeviceSnapshot> AudioDeviceSettings::fromXmlString(const juce::String& xmlText)
{
    auto xml = juce::XmlDocument::parse(xmlText);
    if (xml == nullptr)
        return std::nullopt;

    const juce::XmlElement* audio = xml->getChildByName(kAudioTag.toString());
    if (audio == nullptr && xml->hasAttribute(kDeviceTypeAttr.toString()))
        audio = xml.get();

    if (audio == nullptr)
        return std::nullopt;

    AudioDeviceSnapshot snapshot;
    snapshot.deviceType = audio->getStringAttribute(kDeviceTypeAttr.toString());
    snapshot.inputDevice = audio->getStringAttribute(kInputAttr.toString());
    snapshot.outputDevice = audio->getStringAttribute(kOutputAttr.toString());
    snapshot.sampleRate = readDoubleAttribute(*audio, kSampleRateAttr);
    snapshot.bufferSize = readIntAttribute(*audio, kBufferSizeAttr);

    if (!snapshot.isValid())
        return std::nullopt;

    return snapshot;
}

AudioDeviceInventory AudioDeviceSettings::inventoryFromManager(juce::AudioDeviceManager& manager)
{
    AudioDeviceInventory inventory;

    for (auto* type : manager.getAvailableDeviceTypes()) {
        if (type == nullptr)
            continue;

        type->scanForDevices();
        inventory.deviceTypes.addIfNotAlreadyThere(type->getTypeName());

        for (const auto& name : type->getDeviceNames(false))
            inventory.outputNames.addIfNotAlreadyThere(name);
        for (const auto& name : type->getDeviceNames(true))
            inventory.inputNames.addIfNotAlreadyThere(name);
    }

    return inventory;
}

juce::String AudioDeviceSettings::unavailableReason(const AudioDeviceSnapshot& snapshot,
                                                    const AudioDeviceInventory& inventory)
{
    if (snapshot.deviceType.isNotEmpty()
        && !inventory.deviceTypes.contains(snapshot.deviceType)) {
        return "Audio device type not available: " + snapshot.deviceType;
    }

    if (snapshot.outputDevice.isNotEmpty()
        && !inventory.outputNames.contains(snapshot.outputDevice)) {
        return "Audio output not available: " + snapshot.outputDevice;
    }

    if (snapshot.inputDevice.isNotEmpty()
        && !inventory.inputNames.contains(snapshot.inputDevice)) {
        return "Audio input not available: " + snapshot.inputDevice;
    }

    return {};
}

bool AudioDeviceSettings::hasMotuDevice(const AudioDeviceInventory& inventory)
{
    for (const auto& name : inventory.outputNames)
        if (name.containsIgnoreCase("MOTU"))
            return true;

    for (const auto& name : inventory.inputNames)
        if (name.containsIgnoreCase("MOTU"))
            return true;

    return false;
}

bool AudioDeviceSettings::isAsioWrapperDriver(const juce::String& driverName)
{
    static const char* const wrappers[] = { "ASIO4ALL", "FlexASIO", "FL Studio", "ReaRoute",
                                            "Voicemeeter", "Generic Low Latency", "ASIO2WASAPI",
                                            "Realtek ASIO", "Virtual" };
    for (const auto* w : wrappers)
        if (driverName.containsIgnoreCase(w))
            return true;
    return false;
}

AudioDeviceSnapshot AudioDeviceSettings::vendorAsioPreset(juce::AudioDeviceManager& manager)
{
    for (auto* type : manager.getAvailableDeviceTypes()) {
        if (type == nullptr || ! isAsioType(type->getTypeName()))
            continue;

        type->scanForDevices();
        return vendorAsioPresetFromNames(type->getTypeName(), type->getDeviceNames(false));
    }

    return {};
}

AudioDeviceSnapshot AudioDeviceSettings::vendorAsioPresetFromNames(const juce::String& asioTypeName,
                                                                   const juce::StringArray& driverNames)
{
    juce::String chosen;
    for (const auto& name : driverNames) {
        if (isAsioWrapperDriver(name))
            continue;
        if (name.containsIgnoreCase("MOTU")) {
            chosen = name;
            break;
        }
        if (chosen.isEmpty())
            chosen = name;
    }

    if (chosen.isEmpty() || asioTypeName.isEmpty())
        return {};

    AudioDeviceSnapshot preset;
    preset.deviceType = asioTypeName;
    preset.inputDevice = chosen;   // an ASIO driver is one device for input and output
    preset.outputDevice = chosen;
    preset.sampleRate = 48000.0;
    preset.bufferSize = 128;       // tracking-friendly without starving plugin-heavy sessions
    return preset;
}

bool AudioDeviceSettings::asioPreferenceApplied() const
{
    if (file == juce::File{})
        return true;
    if (const auto audio = UserSettingsStore::readChildCopy(file, kAudioTag.toString()))
        return audio->getBoolAttribute(kAsioPreferenceAppliedAttr.toString(), false);
    return false;
}

void AudioDeviceSettings::markAsioPreferenceApplied() const
{
    if (file == juce::File{})
        return;
    UserSettingsStore::updateChild(file, kAudioTag.toString(), [](juce::XmlElement& audio) {
        audio.setAttribute(kAsioPreferenceAppliedAttr.toString(), true);
    });
}

AudioDeviceSnapshot AudioDeviceSettings::motuQuickPreset(const AudioDeviceInventory& inventory)
{
    if (!hasMotuDevice(inventory))
        return {};

    // The device names below come from every driver type at once, and the first MOTU names are
    // the Windows ones ("Out 1-2 (MOTU M Series)"). Picking the ASIO type with those names asked
    // ASIO for a device it does not have, so the setup failed and fell back. ASIO is chosen by
    // vendorAsioPreset, with the ASIO driver's own name; this preset is the Windows Audio one.
    AudioDeviceSnapshot preset;
    for (const auto& typeName : inventory.deviceTypes) {
        if (typeName == "Windows Audio") {
            preset.deviceType = typeName;
            break;
        }
    }
    for (const auto& typeName : inventory.deviceTypes) {
        if (preset.deviceType.isNotEmpty())
            break;
        if (! isAsioType(typeName))
            preset.deviceType = typeName;
    }

    for (const auto& name : inventory.outputNames) {
        if (name.containsIgnoreCase("MOTU")) {
            preset.outputDevice = name;
            break;
        }
    }
    for (const auto& name : inventory.inputNames) {
        if (name.containsIgnoreCase("MOTU")) {
            preset.inputDevice = name;
            break;
        }
    }

    if (preset.outputDevice.isEmpty())
        preset.outputDevice = preset.inputDevice;
    if (preset.inputDevice.isEmpty())
        preset.inputDevice = preset.outputDevice;

    preset.sampleRate = 48000.0;
    preset.bufferSize = 64;
    return preset;
}

AudioDeviceSnapshot AudioDeviceSettings::snapshotFromManager(juce::AudioDeviceManager& manager)
{
    AudioDeviceSnapshot snapshot;
    snapshot.deviceType = manager.getCurrentAudioDeviceType();

    auto* device = manager.getCurrentAudioDevice();
    if (device == nullptr)
        return snapshot;

    const auto setup = manager.getAudioDeviceSetup();
    snapshot.inputDevice = setup.inputDeviceName;
    snapshot.outputDevice = setup.outputDeviceName;
    snapshot.sampleRate = device->getCurrentSampleRate();
    snapshot.bufferSize = device->getCurrentBufferSizeSamples();
    return snapshot;
}

juce::AudioDeviceManager::AudioDeviceSetup AudioDeviceSettings::buildSetup(
    const juce::AudioDeviceManager::AudioDeviceSetup& currentSetup,
    const AudioDeviceSnapshot& snapshot)
{
    auto setup = currentSetup;
    setup.inputDeviceName = snapshot.inputDevice;
    setup.outputDeviceName = snapshot.outputDevice;
    setup.useDefaultInputChannels = true;
    setup.useDefaultOutputChannels = true;
    if (snapshot.sampleRate > 0.0)
        setup.sampleRate = snapshot.sampleRate;
    if (snapshot.bufferSize > 0)
        setup.bufferSize = snapshot.bufferSize;
    return setup;
}

juce::String AudioDeviceSettings::formatRequestedVersusActual(int requestedBuffer,
                                                              int actualBuffer,
                                                              double requestedRate,
                                                              double actualRate)
{
    juce::StringArray parts;
    if (requestedBuffer > 0 || actualBuffer > 0) {
        parts.add("Buffer requested " + juce::String(requestedBuffer)
                  + ", actual " + juce::String(actualBuffer) + " samples");
    }
    if (requestedRate > 0.0 || actualRate > 0.0) {
        parts.add("sample rate requested " + juce::String(requestedRate, 0)
                  + ", actual " + juce::String(actualRate, 0) + " Hz");
    }

    return parts.joinIntoString(". ") + (parts.isEmpty() ? juce::String{} : juce::String("."));
}

bool AudioDeviceSettings::takeFallbackNoticeOnce()
{
    if (fallbackNoticeTaken)
        return false;

    fallbackNoticeTaken = true;
    return true;
}

} // namespace kantus
