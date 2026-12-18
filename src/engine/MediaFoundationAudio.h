#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

namespace kantus {

/** True for the extensions the Media Foundation decoder reads: .m4a and .aac, any case. */
bool isMediaFoundationAudioExtension(const juce::String& extension);

/** Writes an AAC M4A through Windows Media Foundation. */
bool writeAacM4a(const juce::File& destination,
                 const juce::AudioBuffer<float>& buffer,
                 double sampleRate,
                 int bitrateKbps,
                 juce::String* error = nullptr);

/** Decodes Media Foundation audio (M4A, AAC) to a 24-bit WAV at its own rate and channel count. */
bool decodeToWav(const juce::File& source,
                 const juce::File& destination,
                 juce::String* error = nullptr);

} // namespace kantus
