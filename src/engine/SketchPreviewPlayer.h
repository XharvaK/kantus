#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace kantus {

class AudioSession;

/** Plays a rendered sketch preview through the device manager, summed with the session's own
    audio callback. The audio thread only touches a published raw pointer and atomics; the
    message thread owns the audio buffer and releases it after the callback count has moved. */
class SketchPreviewPlayer final : public juce::AudioIODeviceCallback
{
public:
    explicit SketchPreviewPlayer(AudioSession&);
    ~SketchPreviewPlayer() override;

    bool play(std::shared_ptr<const juce::AudioBuffer<float>> audio,
              double sampleRate,
              juce::String* error);
    void stop();
    bool isPlaying() const;
    double getPositionSeconds() const;
    double getOutputSampleRate() const;

    void setTestMode(bool enabled);
    void processForTest(float* const* outputs, int numChannels, int numSamples);

    /** Releases buffers that were swapped out before the callback count last moved. */
    void releaseRetiredBuffers();
    /** Stops playback and removes the callback from the device manager (message thread). */
    void shutdown();

    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                          int numInputChannels,
                                          float* const* outputChannelData,
                                          int numOutputChannels,
                                          int numSamples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

private:
    struct Playback
    {
        std::shared_ptr<const juce::AudioBuffer<float>> owner;
        const juce::AudioBuffer<float>* buffer = nullptr;
        int numSamples = 0;
        double sampleRate = 48000.0;
        std::atomic<int> position { 0 };
    };

    struct Retired
    {
        std::shared_ptr<Playback> playback;
        std::uint64_t completedAtSwap = 0;
    };

    void processBlock(float* const* outputs, int numChannels, int numSamples) noexcept;

    AudioSession& session;
    std::atomic<bool> testMode { false };
    bool callbackRegistered = false;
    std::atomic<Playback*> active { nullptr };
    std::shared_ptr<Playback> current;
    std::vector<Retired> retired;
    std::atomic<std::uint64_t> completedCallbacks { 0 };
};

} // namespace kantus
