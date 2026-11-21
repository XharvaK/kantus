#include "engine/Mp3Encoder.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <lame.h>

#include <memory>

namespace kantus::audio {
namespace {

struct LameHandle {
    lame_global_flags* flags = nullptr;

    LameHandle() : flags(lame_init()) {}
    ~LameHandle()
    {
        if (flags != nullptr)
            lame_close(flags);
    }

    LameHandle(const LameHandle&) = delete;
    LameHandle& operator=(const LameHandle&) = delete;
};

bool finaliseStream(lame_global_flags* flags,
                    juce::OutputStream& stream,
                    juce::String* error)
{
    constexpr int kFlushBufferSize = 16384;
    juce::HeapBlock<unsigned char> buffer(static_cast<size_t>(kFlushBufferSize));
    const int flushed = lame_encode_flush(flags, buffer.getData(), kFlushBufferSize);
    if (flushed < 0) {
        if (error != nullptr)
            *error = "MP3 flush failed";
        return false;
    }

    if (flushed > 0 && !stream.write(buffer.getData(), static_cast<size_t>(flushed))) {
        if (error != nullptr)
            *error = "Could not write the MP3 data";
        return false;
    }

    stream.flush();
    return true;
}

} // namespace

bool Mp3Encoder::isAvailable() noexcept
{
    return true;
}

bool Mp3Encoder::encodeBuffer(const juce::AudioBuffer<float>& buffer,
                              double sampleRate,
                              const juce::File& destination,
                              const Options& options,
                              juce::String* error)
{
    if (buffer.getNumSamples() <= 0 || sampleRate <= 0.0) {
        if (error != nullptr)
            *error = "Nothing to encode";
        return false;
    }

    LameHandle lame;
    if (lame.flags == nullptr) {
        if (error != nullptr)
            *error = "Could not create the MP3 encoder";
        return false;
    }

    auto* flags = lame.flags;
    lame_set_in_samplerate(flags, juce::roundToInt(sampleRate));
    lame_set_num_channels(flags, 2);
    lame_set_mode(flags, options.jointStereo ? JOINT_STEREO : STEREO);
    if (options.vbr) {
        lame_set_VBR(flags, vbr_default);
        lame_set_VBR_q(flags, juce::jlimit(0, 9, options.vbrQuality));
    } else {
        lame_set_brate(flags, juce::jlimit(32, 320, options.bitrateKbps));
    }

    lame_set_quality(flags, juce::jlimit(0, 9, options.quality));

    if (lame_init_params(flags) < 0) {
        if (error != nullptr)
            *error = "Could not initialise the MP3 encoder";
        return false;
    }

    const auto temp = destination.getSiblingFile(destination.getFileName() + ".tmp");
    temp.deleteFile();
    auto stream = temp.createOutputStream();
    if (stream == nullptr || !stream->openedOk()) {
        if (error != nullptr)
            *error = "Could not open the MP3 target";
        return false;
    }

    const int numSamples = buffer.getNumSamples();
    std::vector<float> interleaved(static_cast<size_t>(numSamples) * 2, 0.0f);
    for (int i = 0; i < numSamples; ++i) {
        interleaved[static_cast<size_t>(i) * 2] = buffer.getSample(0, i);
        interleaved[static_cast<size_t>(i) * 2 + 1] = buffer.getNumChannels() > 1
                                                          ? buffer.getSample(1, i)
                                                          : buffer.getSample(0, i);
    }

    juce::HeapBlock<unsigned char> mp3Buffer(static_cast<size_t>(numSamples) * 5 / 4 + 7200);
    const int mp3BufferSize = static_cast<int>(static_cast<size_t>(numSamples) * 5 / 4 + 7200);
    const int encoded = lame_encode_buffer_interleaved_ieee_float(
        flags,
        interleaved.data(),
        numSamples,
        mp3Buffer.getData(),
        mp3BufferSize);

    bool ok = encoded >= 0;
    if (ok && encoded > 0)
        ok = stream->write(mp3Buffer.getData(), static_cast<size_t>(encoded));

    ok = ok && finaliseStream(flags, *stream, error);
    stream.reset();

    if (!ok) {
        temp.deleteFile();
        if (error != nullptr && error->isEmpty())
            *error = "MP3 encoding failed";
        return false;
    }

    destination.deleteFile();
    if (!temp.moveFileTo(destination)) {
        temp.deleteFile();
        if (error != nullptr)
            *error = "Could not publish the MP3 file";
        return false;
    }

    return true;
}

bool Mp3Encoder::encodeFile(const juce::File& source,
                            const juce::File& destination,
                            const Options& options,
                            juce::String* error)
{
    if (!source.existsAsFile()) {
        if (error != nullptr)
            *error = "Source file not found";
        return false;
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(source));
    if (reader == nullptr || reader->lengthInSamples <= 0) {
        if (error != nullptr)
            *error = "Could not read the source audio";
        return false;
    }

    LameHandle lame;
    if (lame.flags == nullptr) {
        if (error != nullptr)
            *error = "Could not create the MP3 encoder";
        return false;
    }

    auto* flags = lame.flags;
    lame_set_in_samplerate(flags, juce::roundToInt(reader->sampleRate));
    lame_set_num_channels(flags, 2);
    lame_set_mode(flags, options.jointStereo ? JOINT_STEREO : STEREO);
    if (options.vbr) {
        lame_set_VBR(flags, vbr_default);
        lame_set_VBR_q(flags, juce::jlimit(0, 9, options.vbrQuality));
    } else {
        lame_set_brate(flags, juce::jlimit(32, 320, options.bitrateKbps));
    }

    lame_set_quality(flags, juce::jlimit(0, 9, options.quality));

    if (lame_init_params(flags) < 0) {
        if (error != nullptr)
            *error = "Could not initialise the MP3 encoder";
        return false;
    }

    const auto temp = destination.getSiblingFile(destination.getFileName() + ".tmp");
    temp.deleteFile();
    auto stream = temp.createOutputStream();
    if (stream == nullptr || !stream->openedOk()) {
        if (error != nullptr)
            *error = "Could not open the MP3 target";
        return false;
    }

    constexpr int kChunk = 16384;
    juce::AudioBuffer<float> chunk(2, kChunk);
    std::vector<float> interleaved(static_cast<size_t>(kChunk) * 2, 0.0f);
    juce::HeapBlock<unsigned char> mp3Buffer(static_cast<size_t>(kChunk) * 5 / 4 + 7200);
    const int mp3BufferSize = static_cast<int>(static_cast<size_t>(kChunk) * 5 / 4 + 7200);

    bool ok = true;
    juce::int64 position = 0;
    while (ok && position < reader->lengthInSamples) {
        const int wanted = static_cast<int>(juce::jmin<juce::int64>(kChunk, reader->lengthInSamples - position));
        if (wanted <= 0)
            break;

        chunk.clear();
        if (!reader->read(&chunk, 0, wanted, position, true, true)) {
            ok = false;
            break;
        }

        for (int i = 0; i < wanted; ++i) {
            interleaved[static_cast<size_t>(i) * 2] = chunk.getSample(0, i);
            interleaved[static_cast<size_t>(i) * 2 + 1] = chunk.getNumChannels() > 1
                                                              ? chunk.getSample(1, i)
                                                              : chunk.getSample(0, i);
        }

        const int encoded = lame_encode_buffer_interleaved_ieee_float(
            flags,
            interleaved.data(),
            wanted,
            mp3Buffer.getData(),
            mp3BufferSize);

        if (encoded < 0 || (encoded > 0 && !stream->write(mp3Buffer.getData(), static_cast<size_t>(encoded)))) {
            ok = false;
            break;
        }

        position += wanted;
    }

    ok = ok && finaliseStream(flags, *stream, error);
    stream.reset();

    if (!ok) {
        temp.deleteFile();
        if (error != nullptr && error->isEmpty())
            *error = "MP3 encoding failed";
        return false;
    }

    destination.deleteFile();
    if (!temp.moveFileTo(destination)) {
        temp.deleteFile();
        if (error != nullptr)
            *error = "Could not publish the MP3 file";
        return false;
    }

    return true;
}

} // namespace kantus::audio
