#include "engine/MediaFoundationAudio.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#if JUCE_WINDOWS
 #include <windows.h>
 #include <mfapi.h>
 #include <mfidl.h>
 #include <mfreadwrite.h>
 #include <wrl/client.h>
#endif

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace kantus {

bool isMediaFoundationAudioExtension(const juce::String& extension)
{
    auto ext = extension.trim().toLowerCase();
    if (ext.isNotEmpty() && ! ext.startsWithChar('.'))
        ext = "." + ext;
    return ext == ".m4a" || ext == ".aac";
}

bool writeAacM4a(const juce::File& destination,
                 const juce::AudioBuffer<float>& buffer,
                 double sampleRate,
                 int bitrateKbps,
                 juce::String* error)
{
#if JUCE_WINDOWS
    using Microsoft::WRL::ComPtr;

    if (buffer.getNumSamples() <= 0 || sampleRate <= 0.0) {
        if (error != nullptr)
            *error = "Nothing to encode";
        return false;
    }

    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool comInitialised = SUCCEEDED(comResult);

    if (FAILED(comResult) && comResult != RPC_E_CHANGED_MODE) {
        if (error != nullptr)
            *error = "Media Foundation COM initialisation failed";
        return false;
    }

    const HRESULT mfResult = MFStartup(MF_VERSION);

    if (FAILED(mfResult)) {
        if (comInitialised)
            CoUninitialize();

        if (error != nullptr)
            *error = "Media Foundation startup failed";
        return false;
    }

    bool ok = false;
    juce::String failureText;
    const auto tempFile = destination.getSiblingFile(destination.getFileNameWithoutExtension()
                                                     + ".tmp.m4a");
    tempFile.deleteFile();
    {
        auto note = [&failureText](const char* step, HRESULT result) {
            if (FAILED(result) && failureText.isEmpty())
                failureText = juce::String(step) + " failed 0x"
                              + juce::String::toHexString(static_cast<int>(result));
        };

        ComPtr<IMFSinkWriter> writer;
        DWORD streamIndex = 0;
        HRESULT hr = MFCreateSinkWriterFromURL(tempFile.getFullPathName().toWideCharPointer(),
                                               nullptr, nullptr, &writer);
        note("CreateSinkWriter", hr);

        if (SUCCEEDED(hr)) {
            ComPtr<IMFMediaType> outputType;
            hr = MFCreateMediaType(&outputType);

            if (SUCCEEDED(hr)) {
                outputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
                outputType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC);
                outputType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
                outputType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,
                                      static_cast<UINT32>(juce::jlimit(1, 2, buffer.getNumChannels())));
                outputType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,
                                      static_cast<UINT32>(std::lround(sampleRate)));
                outputType->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,
                                      static_cast<UINT32>(juce::jmax(16, bitrateKbps) * 1000 / 8));
                outputType->SetUINT32(MF_MT_AAC_PAYLOAD_TYPE, 0);
                outputType->SetUINT32(MF_MT_AAC_AUDIO_PROFILE_LEVEL_INDICATION, 0x29);
                hr = writer->AddStream(outputType.Get(), &streamIndex);
            }
        }

        note("AddStream", hr);

        if (SUCCEEDED(hr)) {
            ComPtr<IMFMediaType> inputType;
            hr = MFCreateMediaType(&inputType);

            if (SUCCEEDED(hr)) {
                const UINT32 channels = static_cast<UINT32>(
                    juce::jlimit(1, 2, buffer.getNumChannels()));
                inputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
                inputType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
                inputType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
                inputType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, channels);
                inputType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,
                                     static_cast<UINT32>(std::lround(sampleRate)));
                inputType->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, channels * 2);
                inputType->SetUINT32(
                    MF_MT_AUDIO_AVG_BYTES_PER_SECOND,
                    static_cast<UINT32>(std::lround(sampleRate)) * channels * 2);
                hr = writer->SetInputMediaType(streamIndex, inputType.Get(), nullptr);
            }
        }

        note("SetInputMediaType", hr);

        if (SUCCEEDED(hr))
            hr = writer->BeginWriting();

        note("BeginWriting", hr);

        if (SUCCEEDED(hr)) {
            const int channels = juce::jlimit(1, 2, buffer.getNumChannels());
            const int framesPerBlock = 1024;
            const UINT32 bytesPerFrame = static_cast<UINT32>(channels * 2);

            // 100 ns units per sample, rounded rather than truncated: at
            // 44.1 kHz an integer divide drifts by about 0.33 percent.
            const auto sampleTime = [sampleRate](juce::int64 sample) {
                return static_cast<LONGLONG>(
                    std::llround(static_cast<double>(sample) * 10000000.0
                                 / juce::jmax(1.0, sampleRate)));
            };

            for (int start = 0; start < buffer.getNumSamples() && SUCCEEDED(hr);
                 start += framesPerBlock) {
                const int frames = juce::jmin(framesPerBlock, buffer.getNumSamples() - start);
                const DWORD bytes = static_cast<DWORD>(frames) * bytesPerFrame;
                ComPtr<IMFMediaBuffer> mediaBuffer;
                hr = MFCreateMemoryBuffer(bytes, &mediaBuffer);

                if (FAILED(hr))
                    break;

                BYTE* data = nullptr;
                hr = mediaBuffer->Lock(&data, nullptr, nullptr);

                if (FAILED(hr))
                    break;

                auto* samples = reinterpret_cast<juce::int16*>(data);

                for (int frame = 0; frame < frames; ++frame)
                    for (int channel = 0; channel < channels; ++channel) {
                        const float value = buffer.getSample(
                            juce::jmin(channel, buffer.getNumChannels() - 1), start + frame);
                        samples[frame * channels + channel] = static_cast<juce::int16>(
                            juce::jlimit(-32768, 32767,
                                         static_cast<int>(std::lround(value * 32767.0f))));
                    }

                mediaBuffer->Unlock();
                mediaBuffer->SetCurrentLength(bytes);

                ComPtr<IMFSample> sample;
                hr = MFCreateSample(&sample);

                if (SUCCEEDED(hr))
                    hr = sample->AddBuffer(mediaBuffer.Get());

                if (SUCCEEDED(hr))
                    hr = sample->SetSampleTime(sampleTime(start));

                if (SUCCEEDED(hr))
                    hr = sample->SetSampleDuration(sampleTime(frames));

                if (SUCCEEDED(hr))
                    hr = writer->WriteSample(streamIndex, sample.Get());
            }
        }

        if (SUCCEEDED(hr))
            hr = writer->Finalize();

        note("Finalize", hr);

        ok = SUCCEEDED(hr) && tempFile.existsAsFile() && tempFile.getSize() > 0;

        if (! ok && error != nullptr)
            *error = failureText.isNotEmpty() ? failureText
                                              : "Media Foundation could not encode the M4A file";
    }

    MFShutdown();

    if (comInitialised)
        CoUninitialize();

    if (ok) {
        destination.deleteFile();

        if (! tempFile.moveFileTo(destination)) {
            tempFile.deleteFile();
            destination.deleteFile();
            ok = false;

            if (error != nullptr)
                *error = "Could not publish the M4A file";
        }
    } else {
        tempFile.deleteFile();
    }

    return ok;
#else
    juce::ignoreUnused(destination, buffer, sampleRate, bitrateKbps);

    if (error != nullptr)
        *error = "AAC M4A export needs Windows Media Foundation";

    return false;
#endif
}

bool decodeToWav(const juce::File& source, const juce::File& destination, juce::String* error)
{
#if JUCE_WINDOWS
    using Microsoft::WRL::ComPtr;

    const auto name = source.getFileName();

    if (! source.existsAsFile()) {
        if (error != nullptr)
            *error = "Could not read " + name + ".";
        return false;
    }

    if (source.getSize() <= 0) {
        if (error != nullptr)
            *error = name + " has no audio.";
        return false;
    }

    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool comInitialised = SUCCEEDED(comResult);

    if (FAILED(comResult) && comResult != RPC_E_CHANGED_MODE) {
        if (error != nullptr)
            *error = "Could not read " + name + ".";
        return false;
    }

    const HRESULT mfResult = MFStartup(MF_VERSION);

    if (FAILED(mfResult)) {
        if (comInitialised)
            CoUninitialize();
        if (error != nullptr)
            *error = "Could not read " + name + ".";
        return false;
    }

    bool ok = false;
    juce::String failure = "Could not read " + name + ".";
    {
        ComPtr<IMFSourceReader> reader;
        HRESULT hr = MFCreateSourceReaderFromURL(source.getFullPathName().toWideCharPointer(),
                                                 nullptr, &reader);

        if (FAILED(hr) || reader == nullptr) {
            failure = "Could not read " + name + ".";
        } else {
            hr = reader->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS, FALSE);
            if (SUCCEEDED(hr))
                hr = reader->SetStreamSelection(MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE);

            ComPtr<IMFMediaType> nativeType;
            if (SUCCEEDED(hr))
                hr = reader->GetNativeMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, &nativeType);

            UINT32 sampleRate = 0;
            UINT32 channelCount = 0;
            if (SUCCEEDED(hr) && nativeType != nullptr) {
                nativeType->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &sampleRate);
                nativeType->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &channelCount);
            }

            if (FAILED(hr) || nativeType == nullptr || sampleRate == 0 || channelCount == 0) {
                failure = "Could not read " + name + ".";
            } else {
                ComPtr<IMFMediaType> outputType;
                hr = MFCreateMediaType(&outputType);

                if (SUCCEEDED(hr) && outputType != nullptr) {
                    outputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
                    outputType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_Float);
                    outputType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 32);
                    outputType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, channelCount);
                    outputType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, sampleRate);
                    outputType->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, channelCount * 4);
                    outputType->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, sampleRate * channelCount * 4);
                    hr = reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr,
                                                     outputType.Get());
                }

                if (FAILED(hr)) {
                    failure = "Could not read " + name + ".";
                } else {
                    std::vector<float> interleaved;
                    bool readOk = true;

                    for (;;) {
                        DWORD flags = 0;
                        ComPtr<IMFSample> sample;
                        hr = reader->ReadSample(MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr,
                                                &flags, nullptr, &sample);

                        if (FAILED(hr)) {
                            readOk = false;
                            break;
                        }
                        if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
                            break;
                        if (flags & MF_SOURCE_READERF_STREAMTICK)
                            continue;
                        if (sample == nullptr)
                            continue;

                        ComPtr<IMFMediaBuffer> buffer;
                        hr = sample->ConvertToContiguousBuffer(&buffer);
                        if (FAILED(hr) || buffer == nullptr) {
                            readOk = false;
                            break;
                        }

                        BYTE* data = nullptr;
                        DWORD maxLength = 0;
                        DWORD currentLength = 0;
                        hr = buffer->Lock(&data, &maxLength, &currentLength);
                        if (FAILED(hr)) {
                            readOk = false;
                            break;
                        }

                        if (data != nullptr && currentLength > 0) {
                            const std::size_t floats = static_cast<std::size_t>(currentLength) / sizeof(float);
                            const std::size_t frames = floats / channelCount;
                            const auto* samples = reinterpret_cast<const float*>(data);
                            interleaved.insert(interleaved.end(), samples,
                                               samples + frames * channelCount);
                        }

                        buffer->Unlock();
                    }

                    if (! readOk) {
                        failure = "Could not read " + name + ".";
                    } else if (interleaved.empty()) {
                        failure = name + " has no audio.";
                    } else {
                        const int channels = static_cast<int>(channelCount);
                        const int numFrames = static_cast<int>(interleaved.size() / channelCount);
                        juce::AudioBuffer<float> decoded(channels, numFrames);

                        for (int channel = 0; channel < channels; ++channel) {
                            float* dst = decoded.getWritePointer(channel);
                            for (int frame = 0; frame < numFrames; ++frame)
                                dst[frame] = interleaved[static_cast<std::size_t>(frame) * channelCount
                                                         + static_cast<std::size_t>(channel)];
                        }

                        destination.deleteFile();
                        auto fileStream = std::make_unique<juce::FileOutputStream>(destination);

                        if (fileStream->openedOk()) {
                            std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
                            juce::WavAudioFormat wav;
                            auto writer = wav.createWriterFor(
                                stream,
                                juce::AudioFormatWriterOptions()
                                    .withSampleRate(static_cast<double>(sampleRate))
                                    .withNumChannels(channels)
                                    .withBitsPerSample(24));

                            if (writer != nullptr) {
                                ok = writer->writeFromAudioSampleBuffer(decoded, 0, numFrames);
                                writer.reset();
                            }
                        }

                        if (! ok) {
                            destination.deleteFile();
                            failure = "Could not read " + name + ".";
                        }
                    }
                }
            }
        }
    }

    MFShutdown();

    if (comInitialised)
        CoUninitialize();

    if (! ok && error != nullptr)
        *error = failure;

    return ok;
#else
    juce::ignoreUnused(source, destination);

    if (error != nullptr)
        *error = "Media Foundation audio needs Windows";

    return false;
#endif
}

} // namespace kantus
