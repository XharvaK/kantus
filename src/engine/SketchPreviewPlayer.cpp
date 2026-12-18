#include "engine/SketchPreviewPlayer.h"

#include "engine/AudioSession.h"

#include <algorithm>
#include <cmath>

namespace kantus {

SketchPreviewPlayer::SketchPreviewPlayer(AudioSession& sessionIn)
    : session(sessionIn)
{
}

SketchPreviewPlayer::~SketchPreviewPlayer()
{
    active.store(nullptr, std::memory_order_seq_cst);
    current.reset();
    retired.clear();
}

bool SketchPreviewPlayer::play(std::shared_ptr<const juce::AudioBuffer<float>> audio,
                               double sampleRate,
                               juce::String* error)
{
    releaseRetiredBuffers();

    auto fail = [error](const char* message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (audio == nullptr || audio->getNumChannels() <= 0 || audio->getNumSamples() <= 0)
        return fail("The preview is empty.");

    const bool testing = testMode.load(std::memory_order_seq_cst);
    if (! testing)
    {
        if (session.isHeadlessSession()
            || session.getJuceDeviceManager().getCurrentAudioDevice() == nullptr)
            return fail("No audio device for the preview.");
    }

    const double outputRate = getOutputSampleRate();
    if (! std::isfinite(sampleRate) || ! std::isfinite(outputRate)
        || std::abs(sampleRate - outputRate) > 1.0)
        return fail("The preview was made for another sample rate.");

    if (session.isPlaying())
        session.stop(false);

    if (! testing && ! callbackRegistered)
    {
        session.getJuceDeviceManager().addAudioCallback(this);
        callbackRegistered = true;
    }

    active.store(nullptr, std::memory_order_seq_cst);
    if (current != nullptr)
    {
        const auto countAtSwap = completedCallbacks.load(std::memory_order_seq_cst);
        retired.push_back({ std::move(current), countAtSwap });
    }

    auto playback = std::make_shared<Playback>();
    playback->buffer = audio.get();
    playback->numSamples = audio->getNumSamples();
    playback->sampleRate = sampleRate;
    playback->position.store(0, std::memory_order_seq_cst);
    playback->owner = std::move(audio);

    Playback* raw = playback.get();
    current = std::move(playback);
    active.store(raw, std::memory_order_seq_cst);

    if (error != nullptr)
        error->clear();
    return true;
}

void SketchPreviewPlayer::stop()
{
    releaseRetiredBuffers();
    active.store(nullptr, std::memory_order_seq_cst);
    if (current != nullptr)
    {
        const auto countAtSwap = completedCallbacks.load(std::memory_order_seq_cst);
        retired.push_back({ std::move(current), countAtSwap });
    }
}

bool SketchPreviewPlayer::isPlaying() const
{
    return active.load(std::memory_order_seq_cst) != nullptr;
}

double SketchPreviewPlayer::getPositionSeconds() const
{
    if (current == nullptr || current->sampleRate <= 0.0)
        return 0.0;
    return static_cast<double>(current->position.load(std::memory_order_seq_cst)) / current->sampleRate;
}

double SketchPreviewPlayer::getOutputSampleRate() const
{
    if (testMode.load(std::memory_order_seq_cst))
        return 48000.0;
    if (session.isHeadlessSession())
        return 0.0;
    if (auto* device = session.getJuceDeviceManager().getCurrentAudioDevice())
        return device->getCurrentSampleRate();
    return 0.0;
}

void SketchPreviewPlayer::setTestMode(bool enabled)
{
    testMode.store(enabled, std::memory_order_seq_cst);
}

void SketchPreviewPlayer::processForTest(float* const* outputs, int numChannels, int numSamples)
{
    processBlock(outputs, numChannels, numSamples);
}

void SketchPreviewPlayer::releaseRetiredBuffers()
{
    if (retired.empty())
        return;

    const auto now = completedCallbacks.load(std::memory_order_seq_cst);
    auto it = retired.begin();
    while (it != retired.end())
    {
        if (it->completedAtSwap != now)
            it = retired.erase(it);
        else
            ++it;
    }
}

void SketchPreviewPlayer::shutdown()
{
    if (callbackRegistered)
    {
        session.getJuceDeviceManager().removeAudioCallback(this);
        callbackRegistered = false;
    }
    active.store(nullptr, std::memory_order_seq_cst);
    current.reset();
    retired.clear();
}

void SketchPreviewPlayer::audioDeviceIOCallbackWithContext(
    const float* const*,
    int,
    float* const* outputChannelData,
    int numOutputChannels,
    int numSamples,
    const juce::AudioIODeviceCallbackContext&)
{
    processBlock(outputChannelData, numOutputChannels, numSamples);
}

void SketchPreviewPlayer::audioDeviceAboutToStart(juce::AudioIODevice*)
{
}

void SketchPreviewPlayer::audioDeviceStopped()
{
}

void SketchPreviewPlayer::processBlock(float* const* outputs, int numChannels, int numSamples) noexcept
{
    if (outputs == nullptr || numChannels <= 0 || numSamples <= 0)
    {
        completedCallbacks.fetch_add(1, std::memory_order_seq_cst);
        return;
    }

    Playback* playback = active.load(std::memory_order_seq_cst);
    int position = 0;
    const juce::AudioBuffer<float>* buffer = nullptr;
    int bufferSamples = 0;
    int bufferChannels = 0;
    if (playback != nullptr)
    {
        position = playback->position.load(std::memory_order_seq_cst);
        buffer = playback->buffer;
        bufferSamples = playback->numSamples;
        bufferChannels = buffer != nullptr ? buffer->getNumChannels() : 0;
    }

    const float* left = (buffer != nullptr && bufferChannels > 0 && bufferSamples > 0)
                            ? buffer->getReadPointer(0)
                            : nullptr;
    const float* right = (buffer != nullptr && bufferChannels > 1 && bufferSamples > 0)
                             ? buffer->getReadPointer(1)
                             : left;

    float* outLeft = numChannels > 0 ? outputs[0] : nullptr;
    float* outRight = numChannels > 1 ? outputs[1] : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        float sampleLeft = 0.0f;
        float sampleRight = 0.0f;
        if (playback != nullptr && position < bufferSamples)
        {
            if (left != nullptr)
                sampleLeft = left[position];
            if (right != nullptr)
                sampleRight = right[position];
            ++position;
        }

        if (outLeft != nullptr)
            outLeft[i] = sampleLeft;
        if (outRight != nullptr)
            outRight[i] = sampleRight;
    }

    for (int channel = 2; channel < numChannels; ++channel)
    {
        if (outputs[channel] != nullptr)
            juce::zeromem(outputs[channel], static_cast<std::size_t>(numSamples) * sizeof(float));
    }

    if (playback != nullptr)
    {
        if (position >= bufferSamples)
        {
            playback->position.store(bufferSamples, std::memory_order_seq_cst);
            // Clear only our own playback: play() may already have published a new one.
            Playback* expected = playback;
            active.compare_exchange_strong(expected, nullptr, std::memory_order_seq_cst);
        }
        else
        {
            playback->position.store(position, std::memory_order_seq_cst);
        }
    }

    completedCallbacks.fetch_add(1, std::memory_order_seq_cst);
}

} // namespace kantus
