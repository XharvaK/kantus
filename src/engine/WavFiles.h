#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <memory>

/** Small wave file helpers for the offline Magenta renders. Any thread. */
namespace kantus {

inline bool writeFloatWav (const juce::File& file, const juce::AudioBuffer<float>& audio, double sampleRate)
{
    file.getParentDirectory().createDirectory();
    file.deleteFile();
    auto fileStream = std::make_unique<juce::FileOutputStream> (file);

    if (! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions{}
                             .withSampleRate (sampleRate)
                             .withNumChannels (audio.getNumChannels())
                             .withBitsPerSample (32)
                             .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);
    auto writer = wav.createWriterFor (stream, options);
    return writer != nullptr && writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples())
           && writer->flush();
}

inline bool readWav (const juce::File& file, juce::AudioBuffer<float>& audio, double& sampleRate)
{
    juce::WavAudioFormat wav;
    auto stream = file.createInputStream();

    if (stream == nullptr)
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader (wav.createReaderFor (stream.release(), true));

    if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
        return false;

    audio.setSize (2, (int) reader->lengthInSamples);
    sampleRate = reader->sampleRate;
    return reader->read (&audio, 0, audio.getNumSamples(), 0, true, true);
}

inline float rmsOf (const juce::AudioBuffer<float>& audio)
{
    double sum = 0.0;

    for (int channel = 0; channel < audio.getNumChannels(); ++channel)
    {
        const auto rms = (double) audio.getRMSLevel (channel, 0, audio.getNumSamples());
        sum += rms * rms;
    }

    return (float) std::sqrt (sum / (double) std::max (1, audio.getNumChannels()));
}

} // namespace kantus
