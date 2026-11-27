#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

namespace kantus::soundfont {

/** One preset entry from an SF2 `phdr` chunk. */
struct PresetInfo {
    juce::String name;
    int bank = 0;
    int program = 0;
    /** Record index inside `phdr`, which is what loadPreset takes. */
    int index = 0;
};

/** A playable zone with its sample already decoded to float. */
struct Zone {
    int loKey = 0;
    int hiKey = 127;
    int loVel = 0;
    int hiVel = 127;
    int rootKey = 60;
    float gainLinear = 1.0f;
    float pan = 0.0f;
    float attackSec = 0.001f;
    float decaySec = 0.0f;
    float sustainGain = 1.0f;
    float releaseSec = 0.001f;
    float tuneCents = 0.0f;
    int exclusiveClass = 0;
    bool loop = false;
    int sampleModes = 0;
    /** Frame positions inside audio, inclusive for loopEnd. */
    int loopStart = 0;
    int loopEnd = 0;
    double sampleRate = 44100.0;
    /** Zones sharing a sample and address range share this buffer. */
    std::shared_ptr<const juce::AudioBuffer<float>> audio;
};

struct Preset {
    juce::String name;
    int bank = 0;
    int program = 0;
    /** phdr record index. */
    int index = 0;
    /** Index into readPresetNames(), after range clamping. */
    int listIndex = 0;
    std::vector<Zone> zones;
};

/** Reads the preset names without decoding samples. */
juce::StringArray readPresetNames(const juce::File& sf2File,
                                  juce::String* error = nullptr);

/** Reads the preset headers (name, bank, program, record index) without decoding samples. */
std::vector<PresetInfo> readPresetInfo(const juce::File& sf2File,
                                       juce::String* error = nullptr);

/** Decodes one preset (an index into readPresetNames) into float zones.
    Only the selected preset's instrument zones are decoded. */
bool loadPreset(const juce::File& sf2File,
                int presetIndex,
                Preset& preset,
                juce::String& error,
                std::atomic<float>* progress = nullptr,
                const std::function<bool()>& shouldCancel = {});

/** True when the file starts with a valid RIFF/sfbk header. */
bool looksLikeSoundFont(const juce::File& sf2File);

} // namespace kantus::soundfont
