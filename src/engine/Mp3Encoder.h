#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

namespace kantus::audio {

/** MP3 encoding through the pinned LAME library. */
class Mp3Encoder final {
public:
    struct Options {
        int bitrateKbps = 320;
        int quality = 2;
        bool jointStereo = true;
        bool vbr = false;
        int vbrQuality = 2;
    };

    /** Encodes a WAV, AIFF or FLAC file to MP3. The destination is replaced atomically. */
    static bool encodeFile(const juce::File& source,
                           const juce::File& destination,
                           const Options& options,
                           juce::String* error = nullptr);

    /** Encodes an in-memory stereo buffer to MP3. */
    static bool encodeBuffer(const juce::AudioBuffer<float>& buffer,
                             double sampleRate,
                             const juce::File& destination,
                             const Options& options,
                             juce::String* error = nullptr);

    static bool isAvailable() noexcept;
};

} // namespace kantus::audio
