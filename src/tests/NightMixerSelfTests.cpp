#include "tests/NightMixerSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioOscillatorPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/commands/CommandSchemaHelpers.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/SmartControlsPanel.h"
#include "ui/views/BuiltInPluginViews.h"
#include "ui/views/ChannelStripComponent.h"
#include "ui/views/MixerViewComponent.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kRate = 48000.0;
constexpr int kBlock = 256;
constexpr double kTwoPi = 6.28318530717958647692;

te::Plugin::Ptr createPlugin(te::Edit& edit, const char* xmlTypeName)
{
    return edit.getPluginCache().createNewPlugin(xmlTypeName, {});
}

void initPlugin(te::Plugin& plugin, double rate = kRate, int block = kBlock)
{
    plugin.baseClassInitialise(te::PluginInitialisationInfo {
        te::TimePosition::fromSeconds(0.0), rate, block
    });
}

void destroyPlugin(te::Plugin::Ptr& plugin)
{
    if (plugin != nullptr) {
        plugin->baseClassDeinitialise();
        plugin->deleteFromParent();
        plugin.reset();
    }
}

void setParam(te::Plugin& plugin, const char* parameterID, float value)
{
    if (auto parameter = plugin.getAutomatableParameterByID(parameterID))
        parameter->setParameter(value, juce::dontSendNotification);
}

void renderPlugin(te::Plugin& plugin, juce::AudioBuffer<float>& buffer, double rate = kRate,
                  te::MidiMessageArray* midi = nullptr, double startSeconds = 0.0)
{
    te::MidiMessageArray localMidi;
    auto& midiBuffer = midi != nullptr ? *midi : localMidi;
    const te::TimeRange range(te::TimePosition::fromSeconds(startSeconds),
                              te::TimePosition::fromSeconds(startSeconds
                                                            + static_cast<double>(buffer.getNumSamples()) / rate));
    te::PluginRenderContext context(&buffer, 0, buffer.getNumSamples(), &midiBuffer, 0.0, range,
                                    true, false, false, false);
    plugin.applyToBuffer(context);
}

void fillSineBlock(juce::AudioBuffer<float>& buffer, std::int64_t startSample, double freq, float amplitude,
                   double rate = kRate)
{
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const double phase = kTwoPi * freq * static_cast<double>(startSample + i) / rate;
            buffer.setSample(ch, i, static_cast<float>(amplitude * std::sin(phase)));
        }
    }
}

bool writeWavFile(const juce::File& file, const std::vector<float>& samples, double sampleRate)
{
    file.deleteFile();
    auto output = file.createOutputStream();
    if (output == nullptr || ! output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wavFormat;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(sampleRate)
                             .withNumChannels(1)
                             .withBitsPerSample(16);
    auto writer = wavFormat.createWriterFor(stream, options);
    if (writer == nullptr)
        return false;

    juce::AudioBuffer<float> buffer(1, static_cast<int>(samples.size()));
    for (std::size_t i = 0; i < samples.size(); ++i)
        buffer.setSample(0, static_cast<int>(i), samples[i]);

    const bool ok = writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
    writer.reset();
    return ok;
}

juce::File tempFolder(const juce::String& name)
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("KantusNightMixer_" + name + "_" + juce::Uuid().toString());
}

std::vector<float> renderPinkNoise(te::Edit& edit, double rate, int numSamples)
{
    auto plugin = createPlugin(edit, StudioOscillatorPlugin::xmlTypeName);
    setParam(*plugin, "toneEnabled", 1.0f);
    setParam(*plugin, "waveform", 4.0f);
    setParam(*plugin, "levelDb", 0.0f);
    initPlugin(*plugin, rate, 512);

    std::vector<float> out(static_cast<std::size_t>(numSamples), 0.0f);
    juce::AudioBuffer<float> block(2, 1024);
    for (int pos = 0; pos < numSamples; pos += 1024) {
        block.clear();
        renderPlugin(*plugin, block, rate);
        const int count = std::min(1024, numSamples - pos);
        for (int i = 0; i < count; ++i)
            out[static_cast<std::size_t>(pos + i)] = block.getSample(0, i);
    }

    destroyPlugin(plugin);
    return out;
}

/** Fits the octave-band spectral slope in dB per octave from 125 Hz to 8 kHz. */
double pinkSpectralSlope(const std::vector<float>& samples, double rate)
{
    constexpr int kFftOrder = 16;
    constexpr int kFftSize = 1 << kFftOrder;
    const int frames = static_cast<int>(samples.size()) / kFftSize;
    if (frames <= 0)
        return 0.0;

    juce::dsp::FFT fft(kFftOrder);
    std::vector<float> fftData(static_cast<std::size_t>(kFftSize * 2), 0.0f);
    std::vector<double> power(static_cast<std::size_t>(kFftSize / 2), 0.0);

    for (int frame = 0; frame < frames; ++frame) {
        const int offset = frame * kFftSize;
        for (int i = 0; i < kFftSize; ++i) {
            const float window = static_cast<float>(0.5 - 0.5 * std::cos(kTwoPi * static_cast<double>(i)
                                                                         / static_cast<double>(kFftSize - 1)));
            fftData[static_cast<std::size_t>(i)] = samples[static_cast<std::size_t>(offset + i)] * window;
        }
        std::fill(fftData.begin() + kFftSize, fftData.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform(fftData.data(), true);

        for (int bin = 1; bin < kFftSize / 2; ++bin) {
            const double magnitude = fftData[static_cast<std::size_t>(bin)];
            power[static_cast<std::size_t>(bin)] += magnitude * magnitude;
        }
    }

    static constexpr double kCentres[] = { 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0 };
    double sumX = 0.0, sumY = 0.0, sumXX = 0.0, sumXY = 0.0;
    int count = 0;
    for (const double centre : kCentres) {
        const double lo = centre / std::sqrt(2.0);
        const double hi = centre * std::sqrt(2.0);
        if (hi >= rate * 0.45)
            continue;
        const int binLo = std::max(1, static_cast<int>(std::ceil(lo * kFftSize / rate)));
        const int binHi = std::min(kFftSize / 2 - 1, static_cast<int>(std::floor(hi * kFftSize / rate)));
        if (binHi < binLo)
            continue;

        double bandPower = 0.0;
        for (int bin = binLo; bin <= binHi; ++bin)
            bandPower += power[static_cast<std::size_t>(bin)];
        bandPower /= static_cast<double>(binHi - binLo + 1);
        const double levelDb = 10.0 * std::log10(std::max(bandPower, 1.0e-30));
        const double x = std::log2(centre);
        sumX += x;
        sumY += levelDb;
        sumXX += x * x;
        sumXY += x * levelDb;
        ++count;
    }

    const double denom = static_cast<double>(count) * sumXX - sumX * sumX;
    return std::abs(denom) > 1.0e-12 ? (static_cast<double>(count) * sumXY - sumX * sumY) / denom : 0.0;
}

double energyBelow10k(const std::vector<float>& samples)
{
    constexpr int kFftOrder = 12;
    constexpr int kFftSize = 1 << kFftOrder;
    if (static_cast<int>(samples.size()) < kFftSize)
        return 0.0;

    juce::dsp::FFT fft(kFftOrder);
    std::vector<float> fftData(static_cast<std::size_t>(kFftSize * 2), 0.0f);
    for (int i = 0; i < kFftSize; ++i)
        fftData[static_cast<std::size_t>(i)] = samples[static_cast<std::size_t>(i)];
    fft.performFrequencyOnlyForwardTransform(fftData.data(), true);

    double energy = 0.0;
    for (int bin = 1; bin < kFftSize / 2; ++bin) {
        const double frequency = static_cast<double>(bin) * 48000.0 / static_cast<double>(kFftSize);
        if (frequency > 100.0 && frequency < 10000.0) {
            const double magnitude = fftData[static_cast<std::size_t>(bin)];
            energy += magnitude * magnitude;
        }
    }
    return energy;
}

} // namespace

void runNightMixerSelfTests(AudioSession& session,
                        const std::function<void(const juce::String&, bool)>& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());

    // A2-02: the Shimmer octave granulator must read at twice the write speed (+1 octave),
    // not freeze on one sample per grain and step forward once a grain.
    {
        constexpr double rate = 48000.0;
        constexpr double inputHz = 500.0;
        const int numSamples = 24000;
        std::vector<float> input(static_cast<std::size_t>(numSamples));
        std::vector<float> output(static_cast<std::size_t>(numSamples), 0.0f);
        for (int i = 0; i < numSamples; ++i)
            input[static_cast<std::size_t>(i)] = static_cast<float>(0.5 * std::sin(kTwoPi * inputHz * i / rate));

        StudioReverbPlugin::runOctaverForTest(input.data(), output.data(), numSamples, rate);

        int crossings = 0;
        int lastSign = 0;
        double sumSquares = 0.0;
        const int from = 4800;
        for (int i = from; i < numSamples; ++i) {
            const float value = output[static_cast<std::size_t>(i)];
            sumSquares += static_cast<double>(value) * value;
            if (std::abs(value) > 0.01f) {
                const int sign = value > 0.0f ? 1 : -1;
                if (lastSign != 0 && sign != lastSign)
                    ++crossings;
                lastSign = sign;
            }
        }
        const double seconds = static_cast<double>(numSamples - from) / rate;
        const double measuredHz = static_cast<double>(crossings) / (2.0 * seconds);
        const double rms = std::sqrt(sumSquares / static_cast<double>(numSamples - from));
        std::cout << "NightMixer A2-02 octaver sine: " << measuredHz << " Hz (expected " << inputHz * 2.0
                  << " Hz), rms " << rms << "\n";
        check("A2-02 Shimmer octaver reads a 500 Hz sine at 1 kHz (2x speed)",
              rms > 0.05 && measuredHz > 750.0 && measuredHz < 1250.0);
    }

    // A2-06: reported latency stays the maximum lookahead for every Lookahead setting, and the
    // output stays aligned to that latency.
    {
        double latencyOne = 0.0;
        double latencyFive = 0.0;
        bool alignedOne = false;
        bool alignedFive = false;
        for (int setting = 0; setting < 2; ++setting) {
            auto plugin = createPlugin(*edit, MasterLimiterPlugin::xmlTypeName);
            auto* limiter = dynamic_cast<MasterLimiterPlugin*>(plugin.get());
            if (limiter == nullptr) {
                check("A2-06 Master Limiter latency constant across Lookahead", false);
                continue;
            }
            const float lookahead = setting == 0 ? 1.0f : 5.0f;
            limiter->setLookaheadMs(lookahead);
            initPlugin(*plugin);
            const double latency = limiter->getLatencySeconds();
            if (setting == 0)
                latencyOne = latency;
            else
                latencyFive = latency;

            juce::AudioBuffer<float> block(2, 1024);
            block.clear();
            block.setSample(0, 0, 0.25f);
            block.setSample(1, 0, 0.25f);
            renderPlugin(*plugin, block);

            int peakIndex = 0;
            float peakValue = 0.0f;
            for (int i = 0; i < block.getNumSamples(); ++i) {
                const float value = std::abs(block.getSample(0, i));
                if (value > peakValue) {
                    peakValue = value;
                    peakIndex = i;
                }
            }
            const int expectedIndex = static_cast<int>(std::lround(latency * kRate));
            const bool aligned = std::abs(peakValue - 0.25f) < 1.0e-4f && peakIndex == expectedIndex;
            if (setting == 0)
                alignedOne = aligned;
            else
                alignedFive = aligned;
            destroyPlugin(plugin);
        }
        std::cout << "NightMixer A2-06 limiter latency at 1 ms: " << latencyOne << " s, at 5 ms: " << latencyFive
                  << " s (aligned " << alignedOne << ", " << alignedFive << ")\n";
        check("A2-06 Master Limiter reports the same latency at 1 ms and 5 ms lookahead",
              std::abs(latencyOne - latencyFive) < 1.0e-9 && std::abs(latencyOne - 0.005) < 1.0e-6);
        check("A2-06 Master Limiter output stays aligned to the fixed latency",
              alignedOne && alignedFive);

        // Unity below the ceiling and clamping above it, as the P1 limiter check expects.
        auto plugin = createPlugin(*edit, MasterLimiterPlugin::xmlTypeName);
        auto* limiter = dynamic_cast<MasterLimiterPlugin*>(plugin.get());
        if (limiter != nullptr) {
            limiter->setCeilingDb(-1.0f);
            limiter->setLookaheadMs(2.0f);
            limiter->setReleaseMs(80.0f);
            initPlugin(*plugin, kRate, 512);
            const double latency = limiter->getLatencySeconds();
            const int latencySamples = static_cast<int>(std::lround(latency * kRate));
            constexpr int blockSize = 512;
            constexpr int totalSamples = 4 * blockSize;
            juce::AudioBuffer<float> inputAll(2, totalSamples);
            juce::AudioBuffer<float> outputAll(2, totalSamples);
            for (int i = 0; i < totalSamples; ++i) {
                const float v = static_cast<float>(0.25 * std::sin(kTwoPi * 220.0 * i / kRate));
                inputAll.setSample(0, i, v);
                inputAll.setSample(1, i, v);
            }
            for (int b = 0; b < 4; ++b) {
                juce::AudioBuffer<float> blk(2, blockSize);
                for (int ch = 0; ch < 2; ++ch)
                    blk.copyFrom(ch, 0, inputAll, ch, b * blockSize, blockSize);
                renderPlugin(*plugin, blk, kRate, nullptr, static_cast<double>(b * blockSize) / kRate);
                for (int ch = 0; ch < 2; ++ch)
                    outputAll.copyFrom(ch, b * blockSize, blk, ch, 0, blockSize);
            }
            float maxDiff = 0.0f;
            for (int i = latencySamples + blockSize; i < totalSamples; ++i)
                for (int ch = 0; ch < 2; ++ch)
                    maxDiff = std::max(maxDiff, std::abs(outputAll.getSample(ch, i)
                                                         - inputAll.getSample(ch, i - latencySamples)));
            const float gainReductionQuiet = limiter->getGainReductionDb();
            limiter->setCeilingDb(-6.0f);
            float hotPeak = 0.0f;
            float hotMaxSample = 0.0f;
            for (int b = 0; b < 4; ++b) {
                juce::AudioBuffer<float> hot(2, blockSize);
                for (int i = 0; i < blockSize; ++i) {
                    const float v = static_cast<float>(0.99 * std::sin(kTwoPi * 220.0 * i / kRate));
                    hot.setSample(0, i, v);
                    hot.setSample(1, i, v);
                }
                renderPlugin(*plugin, hot, kRate, nullptr, static_cast<double>((4 + b) * blockSize) / kRate);
                if (b >= 2) {
                    hotMaxSample = std::max(hotMaxSample, hot.getMagnitude(0, 0, blockSize));
                    hotPeak = std::max(hotPeak, MasterLimiterPlugin::estimateTruePeak4x(
                                                    hot.getReadPointer(0), hot.getReadPointer(1), blockSize));
                }
            }
            std::cout << "NightMixer A2-06 limiter unity maxDiff " << maxDiff
                      << ", quiet GR " << gainReductionQuiet << ", hotPeak " << hotPeak
                      << ", hotMaxSample " << hotMaxSample
                      << " (limit " << juce::Decibels::decibelsToGain(-5.9f) << ")\n";
            check("A2-06 Master Limiter passes unity below ceiling and clamps above",
                  maxDiff == 0.0f && gainReductionQuiet == 0.0f
                      && hotPeak > 0.1f && hotPeak <= juce::Decibels::decibelsToGain(-5.9f));
        }
        destroyPlugin(plugin);
    }

    // A2-07: moving the Studio Reverb pre-delay mid-signal glides the read position instead of
    // jumping to a new delay in one block.
    {
        auto plugin = createPlugin(*edit, StudioReverbPlugin::xmlTypeName);
        setParam(*plugin, "mode", 0.0f);
        setParam(*plugin, "preDelayMs", 5.0f);
        setParam(*plugin, "wetPct", 100.0f);
        setParam(*plugin, "dryPct", 0.0f);
        setParam(*plugin, "modDepth", 0.0f);
        setParam(*plugin, "decaySec", 2.0f);
        setParam(*plugin, "size", 50.0f);
        initPlugin(*plugin);

        const int blockSize = 256;
        const int totalBlocks = 640;
        const int changeBlock = 400;
        std::vector<float> out(static_cast<std::size_t>(totalBlocks * blockSize), 0.0f);
        juce::AudioBuffer<float> block(2, blockSize);
        for (int b = 0; b < totalBlocks; ++b) {
            if (b == changeBlock)
                setParam(*plugin, "preDelayMs", 10.0f);
            block.clear();
            fillSineBlock(block, static_cast<std::int64_t>(b) * blockSize, 100.0, 0.5f);
            renderPlugin(*plugin, block);
            for (int i = 0; i < blockSize; ++i)
                out[static_cast<std::size_t>(b * blockSize + i)] = block.getSample(0, i);
        }
        destroyPlugin(plugin);

        const int changeSample = changeBlock * blockSize;
        float steadyMax = 0.0f;
        for (int i = 16000; i < changeSample - 16; ++i)
            steadyMax = std::max(steadyMax, std::abs(out[static_cast<std::size_t>(i)]
                                                     - out[static_cast<std::size_t>(i - 1)]));
        float transitionMax = 0.0f;
        for (int i = changeSample - 2; i < changeSample + 2400; ++i)
            transitionMax = std::max(transitionMax, std::abs(out[static_cast<std::size_t>(i)]
                                                             - out[static_cast<std::size_t>(i - 1)]));
        std::cout << "NightMixer A2-07 reverb pre-delay: steady step " << steadyMax << ", transition step "
                  << transitionMax << "\n";
        check("A2-07 Studio Reverb pre-delay change glides without a sample jump",
              steadyMax > 0.0f && transitionMax < std::max(steadyMax * 6.0f, 0.02f));
    }

    // A2-08: toggling the gate off on a closed gate ramps up over ~10 ms instead of jumping from
    // silence to full level in one sample.
    {
        auto plugin = createPlugin(*edit, ChannelDynamicsPlugin::xmlTypeName);
        auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());
        if (dynamics == nullptr) {
            check("A2-08 Channel Dynamics gate off ramps instead of stepping", false);
        } else {
            dynamics->setGateEnabled(true);
            dynamics->setGateThresholdDb(-6.0f);
            dynamics->setCompEnabled(false);
            dynamics->setLimiterEnabled(false);
            initPlugin(*plugin);

            const int blockSize = 192;
            const int changeBlock = 302;
            const int postBlocks = 80;
            const int totalBlocks = changeBlock + postBlocks;
            std::vector<float> in(static_cast<std::size_t>(totalBlocks * blockSize));
            std::vector<float> out(static_cast<std::size_t>(totalBlocks * blockSize), 0.0f);
            for (std::size_t n = 0; n < in.size(); ++n)
                in[n] = static_cast<float>(0.25 * std::sin(kTwoPi * 100.0 * static_cast<double>(n) / kRate));

            juce::AudioBuffer<float> block(2, blockSize);
            for (int b = 0; b < totalBlocks; ++b) {
                if (b == changeBlock)
                    dynamics->setGateEnabled(false);
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < blockSize; ++i)
                        block.setSample(ch, i, in[static_cast<std::size_t>(b * blockSize + i)]);
                renderPlugin(*plugin, block);
                for (int i = 0; i < blockSize; ++i)
                    out[static_cast<std::size_t>(b * blockSize + i)] = block.getSample(0, i);
            }
            destroyPlugin(plugin);

            const int changeSample = changeBlock * blockSize;
            float prePeak = 0.0f;
            for (int i = changeSample - blockSize; i < changeSample; ++i)
                prePeak = std::max(prePeak, std::abs(out[static_cast<std::size_t>(i)]));
            float maxStep = 0.0f;
            for (int i = changeSample - 1; i < changeSample + blockSize; ++i)
                maxStep = std::max(maxStep, std::abs(out[static_cast<std::size_t>(i)]
                                                     - out[static_cast<std::size_t>(i - 1)]));
            float postPeak = 0.0f;
            for (int i = static_cast<int>(out.size()) - blockSize; i < static_cast<int>(out.size()); ++i)
                postPeak = std::max(postPeak, std::abs(out[static_cast<std::size_t>(i)]));
            std::cout << "NightMixer A2-08 gate off: pre peak " << prePeak << ", max step " << maxStep
                      << ", post peak " << postPeak << "\n";
            check("A2-08 Channel Dynamics gate off ramps instead of stepping",
                  prePeak < 0.005f && maxStep < 0.02f && postPeak > 0.2f);
        }
    }

    // A2-12: the Tape Delay feedback saturator uses ADAA1 on tanh, so a 15 kHz sine produces
    // less alias energy below 10 kHz than plain tanh.
    {
        constexpr int numSamples = 4096;
        std::vector<float> input(static_cast<std::size_t>(numSamples));
        std::vector<float> saturatorOut(static_cast<std::size_t>(numSamples));
        std::vector<float> plainOut(static_cast<std::size_t>(numSamples));
        for (int i = 0; i < numSamples; ++i) {
            input[static_cast<std::size_t>(i)] = static_cast<float>(0.95 * std::sin(kTwoPi * 15000.0 * i / 48000.0));
            plainOut[static_cast<std::size_t>(i)] = std::tanh(input[static_cast<std::size_t>(i)]);
        }
        TapeDelayPlugin::runSaturatorForTest(input.data(), saturatorOut.data(), numSamples, 1.0f);
        const double plainAlias = energyBelow10k(plainOut);
        const double adaaAlias = energyBelow10k(saturatorOut);
        std::cout << "NightMixer A2-12 saturator alias below 10 kHz: plain " << plainAlias << ", ADAA "
                  << adaaAlias << "\n";
        check("A2-12 Tape Delay saturator has lower alias energy below 10 kHz than plain tanh",
              plainAlias > 0.0 && adaaAlias < plainAlias * 0.5);
    }

    // A2-14: enabling a +12 dB Channel EQ band crossfades it in over ~10 ms instead of snapping.
    {
        auto plugin = createPlugin(*edit, ChannelEqPlugin::xmlTypeName);
        auto* eq = dynamic_cast<ChannelEqPlugin*>(plugin.get());
        if (eq == nullptr) {
            check("A2-14 Channel EQ enabling a band ramps it in smoothly", false);
        } else {
            auto band = eq->getBand(2);
            band.enabled = false;
            band.type = ChannelEqPlugin::Peak;
            band.freqHz = 250.0f;
            band.gainDb = 12.0f;
            band.q = 1.0f;
            eq->setBand(2, band);
            initPlugin(*plugin);

            const int blockSize = 256;
            const int changeBlock = 100;
            const int totalBlocks = 170;
            std::vector<float> out(static_cast<std::size_t>(totalBlocks * blockSize), 0.0f);
            juce::AudioBuffer<float> block(2, blockSize);
            for (int b = 0; b < totalBlocks; ++b) {
                if (b == changeBlock) {
                    band.enabled = true;
                    eq->setBand(2, band);
                }
                block.clear();
                fillSineBlock(block, static_cast<std::int64_t>(b) * blockSize, 250.0, 0.25f);
                renderPlugin(*plugin, block);
                for (int i = 0; i < blockSize; ++i)
                    out[static_cast<std::size_t>(b * blockSize + i)] = block.getSample(0, i);
            }
            destroyPlugin(plugin);

            const int changeSample = changeBlock * blockSize;
            float prePeak = 0.0f;
            for (int i = changeSample - blockSize; i < changeSample; ++i)
                prePeak = std::max(prePeak, std::abs(out[static_cast<std::size_t>(i)]));
            float maxStep = 0.0f;
            for (int i = changeSample - 1; i < changeSample + 512; ++i)
                maxStep = std::max(maxStep, std::abs(out[static_cast<std::size_t>(i)]
                                                     - out[static_cast<std::size_t>(i - 1)]));
            float postPeak = 0.0f;
            for (int i = static_cast<int>(out.size()) - blockSize; i < static_cast<int>(out.size()); ++i)
                postPeak = std::max(postPeak, std::abs(out[static_cast<std::size_t>(i)]));
            std::cout << "NightMixer A2-14 EQ enable: pre peak " << prePeak << ", max step " << maxStep
                      << ", post peak " << postPeak << "\n";
            check("A2-14 Channel EQ enabling a band ramps the level without a sample step",
                  prePeak > 0.2f && prePeak < 0.3f && maxStep < 0.05f && postPeak > 0.8f);
        }
    }

    // A2-16: loop points only apply when the region loops; a region with loop_start/loop_end but
    // no loop_mode plays the whole sample to its end.
    {
        const auto folder = tempFolder("A2_16");
        folder.createDirectory();
        std::vector<float> samples(4800, 0.5f);
        const auto wav = folder.getChildFile("loop.wav");
        const bool wrote = writeWavFile(wav, samples, 48000.0);
        const auto sfz = folder.getChildFile("region.sfz");
        sfz.replaceWithText("<region> sample=loop.wav pitch_keycenter=60 lokey=60 hikey=60 loop_start=100 loop_end=400\n");

        float latePeak = 0.0f;
        bool loaded = false;
        if (wrote && sfz.existsAsFile()) {
            auto plugin = createPlugin(*edit, StarterInstrumentPlugin::xmlTypeName);
            auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
            if (instrument != nullptr) {
                loaded = instrument->loadSfzFile(sfz);
                initPlugin(*plugin);
                juce::AudioBuffer<float> block(2, 256);
                te::MidiMessageArray midi;
                midi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0.0, {});
                renderPlugin(*plugin, block, kRate, &midi);
                for (int b = 0; b < 30; ++b) {
                    block.clear();
                    te::MidiMessageArray none;
                    renderPlugin(*plugin, block, kRate, &none);
                    for (int i = 0; i < block.getNumSamples(); ++i) {
                        const int sampleIndex = (b + 1) * block.getNumSamples() + i;
                        if (sampleIndex >= 2400 && sampleIndex < 4320)
                            latePeak = std::max(latePeak, std::abs(block.getSample(0, i)));
                    }
                }
            }
            destroyPlugin(plugin);
        }
        folder.deleteRecursively();
        std::cout << "NightMixer A2-16 no-loop region peak at 50-90 ms: " << latePeak << "\n";
        check("A2-16 SFZ region with loop points but no loop_mode plays to the sample end",
              wrote && loaded && latePeak > 0.05f);
    }

    // A2-17: a release-trigger region gets the note-on velocity with a nonzero note offset, and
    // from the UI audition queue too.
    {
        const auto folder = tempFolder("A2_17");
        folder.createDirectory();
        std::vector<float> samples(24000, 0.5f);
        const auto wav = folder.getChildFile("release.wav");
        const bool wrote = writeWavFile(wav, samples, 48000.0);
        const auto sfz = folder.getChildFile("release.sfz");
        sfz.replaceWithText("<control> note_offset=12\n"
                            "<region> sample=release.wav pitch_keycenter=48 lokey=48 hikey=48 trigger=release\n");

        float midiPeak = 0.0f;
        float auditionPeak = 0.0f;
        bool loaded = false;
        if (wrote && sfz.existsAsFile()) {
            // Scheduled MIDI: note 36 sounds key 48 through note_offset=12.
            {
                auto plugin = createPlugin(*edit, StarterInstrumentPlugin::xmlTypeName);
                auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
                if (instrument != nullptr) {
                    loaded = instrument->loadSfzFile(sfz);
                    initPlugin(*plugin);
                    juce::AudioBuffer<float> block(2, 256);
                    te::MidiMessageArray onMidi;
                    onMidi.addMidiMessage(juce::MidiMessage::noteOn(1, 36, static_cast<juce::uint8>(100)), 0.0, {});
                    renderPlugin(*plugin, block, kRate, &onMidi);
                    block.clear();
                    te::MidiMessageArray offMidi;
                    offMidi.addMidiMessage(juce::MidiMessage::noteOff(1, 36), 0.0, {});
                    renderPlugin(*plugin, block, kRate, &offMidi);
                    midiPeak = std::max(midiPeak, block.getMagnitude(0, 0, block.getNumSamples()));
                    for (int b = 0; b < 10; ++b) {
                        block.clear();
                        te::MidiMessageArray none;
                        renderPlugin(*plugin, block, kRate, &none);
                        midiPeak = std::max(midiPeak, block.getMagnitude(0, 0, block.getNumSamples()));
                    }
                }
                destroyPlugin(plugin);
            }
            // UI audition: note on and off through triggerAuditionNote().
            {
                auto plugin = createPlugin(*edit, StarterInstrumentPlugin::xmlTypeName);
                auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
                if (instrument != nullptr) {
                    instrument->loadSfzFile(sfz);
                    initPlugin(*plugin);
                    juce::AudioBuffer<float> block(2, 256);
                    instrument->triggerAuditionNote(36, 100.0f / 127.0f, true);
                    block.clear();
                    te::MidiMessageArray none;
                    renderPlugin(*plugin, block, kRate, &none);
                    block.clear();
                    instrument->triggerAuditionNote(36, 100.0f / 127.0f, false);
                    renderPlugin(*plugin, block, kRate, &none);
                    auditionPeak = std::max(auditionPeak, block.getMagnitude(0, 0, block.getNumSamples()));
                    for (int b = 0; b < 10; ++b) {
                        block.clear();
                        renderPlugin(*plugin, block, kRate, &none);
                        auditionPeak = std::max(auditionPeak, block.getMagnitude(0, 0, block.getNumSamples()));
                    }
                }
                destroyPlugin(plugin);
            }
        }
        folder.deleteRecursively();
        std::cout << "NightMixer A2-17 release peaks: MIDI " << midiPeak << ", audition " << auditionPeak << "\n";
        check("A2-17 release-trigger region gets the note-on velocity with a note offset", wrote && loaded && midiPeak > 0.02f);
        check("A2-17 release-trigger region from UI audition gets the audition velocity", wrote && loaded && auditionPeak > 0.02f);
    }

    // A2-19: pink noise is filtered for the current sample rate: the waveform changes with the
    // rate and its spectral slope at 96 kHz stays within 1 dB/octave of 48 kHz.
    {
        constexpr int numSamples = 262144;
        const auto pink48 = renderPinkNoise(*edit, 48000.0, numSamples);
        const auto pink96 = renderPinkNoise(*edit, 96000.0, numSamples);
        const double slope48 = pinkSpectralSlope(pink48, 48000.0);
        const double slope96 = pinkSpectralSlope(pink96, 96000.0);
        float maxDifference = 0.0f;
        for (int i = 0; i < numSamples; ++i)
            maxDifference = std::max(maxDifference, std::abs(pink48[static_cast<std::size_t>(i)]
                                                             - pink96[static_cast<std::size_t>(i)]));
        std::cout << "NightMixer A2-19 pink slope 48 kHz " << slope48 << " dB/oct, 96 kHz " << slope96
                  << " dB/oct, sequence difference " << maxDifference << "\n";
        check("A2-19 pink noise slope at 96 kHz is within 1 dB/octave of 48 kHz",
              std::abs(slope48 - slope96) <= 1.0 && slope48 < -1.5 && slope48 > -4.5
                  && slope96 < -1.5 && slope96 > -4.5);
        check("A2-19 pink noise filter is re-parameterized for the sample rate",
              maxDifference > 0.05f);
    }

    // A2-20: the sample decode cap is 24 seconds at the file's own sample rate, not 24 seconds of
    // 48 kHz frames, so a 7 second 192 kHz sample keeps its final frames.
    {
        const auto folder = tempFolder("A2_20");
        folder.createDirectory();
        constexpr int totalFrames = 1344000; // 7 s at 192 kHz
        const int signalStart = 1248000;
        std::vector<float> samples(static_cast<std::size_t>(totalFrames), 0.0f);
        for (int i = signalStart; i < totalFrames; ++i)
            samples[static_cast<std::size_t>(i)] =
                static_cast<float>(0.5 * std::sin(kTwoPi * 440.0 * static_cast<double>(i) / 192000.0));
        const auto wav = folder.getChildFile("long.wav");
        const bool wrote = writeWavFile(wav, samples, 192000.0);
        const auto sfz = folder.getChildFile("long.sfz");
        sfz.replaceWithText("<region> sample=long.wav pitch_keycenter=60 lokey=60 hikey=60 offset=1280000\n");

        float peak = 0.0f;
        bool loaded = false;
        if (wrote && sfz.existsAsFile()) {
            auto plugin = createPlugin(*edit, StarterInstrumentPlugin::xmlTypeName);
            auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
            if (instrument != nullptr) {
                loaded = instrument->loadSfzFile(sfz);
                initPlugin(*plugin);
                juce::AudioBuffer<float> block(2, 256);
                te::MidiMessageArray onMidi;
                onMidi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0.0, {});
                renderPlugin(*plugin, block, kRate, &onMidi);
                peak = block.getMagnitude(0, 0, block.getNumSamples());
                for (int b = 0; b < 15; ++b) {
                    block.clear();
                    te::MidiMessageArray none;
                    renderPlugin(*plugin, block, kRate, &none);
                    peak = std::max(peak, block.getMagnitude(0, 0, block.getNumSamples()));
                }
            }
            destroyPlugin(plugin);
        }
        folder.deleteRecursively();
        std::cout << "NightMixer A2-20 192 kHz long sample final-frames peak: " << peak << "\n";
        check("A2-20 SFZ sample decode cap scales with the reader sample rate",
              wrote && loaded && peak > 0.05f);
    }

    // A2-13: Wurlitzer and drum kick saturators stay finite and audible after moving to ADAA.
    {
        auto plugin = createPlugin(*edit, StarterInstrumentPlugin::xmlTypeName);
        auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
        bool finiteAndAudible = false;
        if (instrument != nullptr) {
            instrument->setPreset(5); // wurliReed
            initPlugin(*plugin);
            juce::AudioBuffer<float> block(2, kBlock);
            block.clear();
            te::MidiMessageArray midi;
            midi.addMidiMessage(juce::MidiMessage::noteOn(1, 96, static_cast<juce::uint8>(120)), 0.0, {});
            renderPlugin(*plugin, block, kRate, &midi);
            bool finite = true;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < block.getNumSamples(); ++i)
                    finite = finite && std::isfinite(block.getSample(ch, i));
            finiteAndAudible = finite && block.getMagnitude(0, 0, block.getNumSamples()) > 0.01f;
            destroyPlugin(plugin);

            auto kitPlugin = createPlugin(*edit, StarterInstrumentPlugin::xmlTypeName);
            auto* kit = dynamic_cast<StarterInstrumentPlugin*>(kitPlugin.get());
            if (kit != nullptr) {
                kit->setPreset(3); // drumKit
                initPlugin(*kitPlugin);
                block.clear();
                te::MidiMessageArray kickMidi;
                kickMidi.addMidiMessage(juce::MidiMessage::noteOn(1, 36, static_cast<juce::uint8>(127)), 0.0, {});
                renderPlugin(*kitPlugin, block, kRate, &kickMidi);
                bool finiteKick = true;
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < block.getNumSamples(); ++i)
                        finiteKick = finiteKick && std::isfinite(block.getSample(ch, i));
                finiteAndAudible = finiteAndAudible && finiteKick
                                   && block.getMagnitude(0, 0, block.getNumSamples()) > 0.01f;
            }
            destroyPlugin(kitPlugin);
        }
        check("A2-13 Wurlitzer reed and drum kick saturators render finite and audible",
              finiteAndAudible);
    }

    // GAP-5: the mixer EQ thumbnail reads every band's type, frequency, gain, Q and enable state.
    {
        auto plugin = createPlugin(*edit, ChannelEqPlugin::xmlTypeName);
        auto* eq = dynamic_cast<ChannelEqPlugin*>(plugin.get());
        bool ok = false;
        if (eq != nullptr) {
            ChannelEqPlugin::Band custom;
            custom.enabled = false;
            custom.type = ChannelEqPlugin::HighShelf;
            custom.freqHz = 4321.0f;
            custom.gainDb = -7.5f;
            custom.q = 2.25f;
            eq->setBand(4, custom);
            const auto snapshot = eq->getBands();
            const auto& got = snapshot[4];
            ok = !got.enabled && got.type == ChannelEqPlugin::HighShelf
                 && std::abs(got.freqHz - 4321.0f) < 1.0e-3f
                 && std::abs(got.gainDb - (-7.5f)) < 1.0e-3f
                 && std::abs(got.q - 2.25f) < 1.0e-4f;
            // Other bands still report their current state too.
            const auto defaults = ChannelEqPlugin::makeDefaultBand(2);
            const auto& gotDefault = snapshot[2];
            ok = ok && gotDefault.enabled == defaults.enabled && gotDefault.type == defaults.type
                 && std::abs(gotDefault.freqHz - defaults.freqHz) < 1.0e-3f;
        }
        destroyPlugin(plugin);
        check("GAP-5 Channel EQ getBands returns each band's type, frequency, gain, Q and enabled state", ok);
    }

    // GAP-7: the public limits and defaults match what the processors' own clamps do.
    {
        using EqLimits = ChannelEqPlugin::Limits;
        auto eqPlugin = createPlugin(*edit, ChannelEqPlugin::xmlTypeName);
        auto* eq = dynamic_cast<ChannelEqPlugin*>(eqPlugin.get());
        bool eqOk = false;
        if (eq != nullptr) {
            ChannelEqPlugin::Band band;
            band.enabled = true;
            band.type = 99;
            band.freqHz = EqLimits::minFreqHz - 1000.0f;
            band.gainDb = EqLimits::maxGainDb + 100.0f;
            band.q = EqLimits::minQ - 1.0f;
            eq->setBand(3, band);
            const auto low = eq->getBand(3);
            bool okLow = low.type == EqLimits::maxType
                         && low.freqHz == EqLimits::minFreqHz
                         && low.gainDb == EqLimits::maxGainDb
                         && low.q == EqLimits::minQ;

            band.type = -5;
            band.freqHz = EqLimits::maxFreqHz + 100000.0f;
            band.gainDb = EqLimits::minGainDb - 100.0f;
            band.q = EqLimits::maxQ + 100.0f;
            eq->setBand(3, band);
            const auto high = eq->getBand(3);
            bool okHigh = high.type == EqLimits::minType
                          && high.freqHz == EqLimits::maxFreqHz
                          && high.gainDb == EqLimits::minGainDb
                          && high.q == EqLimits::maxQ;
            eqOk = okLow && okHigh;
        }
        destroyPlugin(eqPlugin);

        using DynLimits = ChannelDynamicsPlugin::Limits;
        auto dynPlugin = createPlugin(*edit, ChannelDynamicsPlugin::xmlTypeName);
        auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(dynPlugin.get());
        bool dynOk = false;
        if (dyn != nullptr) {
            const auto defaults = dyn->getParams();
            const ChannelDynamicsPlugin::Params expected {};
            bool defaultsOk = defaults.gateEnabled == expected.gateEnabled
                              && defaults.gateThresholdDb == expected.gateThresholdDb
                              && defaults.compEnabled == expected.compEnabled
                              && defaults.thresholdDb == expected.thresholdDb
                              && defaults.ratio == expected.ratio
                              && defaults.attackMs == expected.attackMs
                              && defaults.releaseMs == expected.releaseMs
                              && defaults.makeupDb == expected.makeupDb
                              && defaults.limiterEnabled == expected.limiterEnabled
                              && defaults.ceilingDb == expected.ceilingDb
                              && expected.gateThresholdDb == DynLimits::defaultGateThresholdDb
                              && expected.thresholdDb == DynLimits::defaultThresholdDb
                              && expected.ratio == DynLimits::defaultRatio
                              && expected.attackMs == DynLimits::defaultAttackMs
                              && expected.releaseMs == DynLimits::defaultReleaseMs
                              && expected.makeupDb == DynLimits::defaultMakeupDb
                              && expected.ceilingDb == DynLimits::defaultCeilingDb
                              && expected.gateEnabled == DynLimits::defaultGateEnabled
                              && expected.compEnabled == DynLimits::defaultCompEnabled
                              && expected.limiterEnabled == DynLimits::defaultLimiterEnabled;

            dyn->setGateThresholdDb(-1000.0f);
            bool gateLow = dyn->getGateThresholdDb() == DynLimits::minGateThresholdDb;
            dyn->setGateThresholdDb(1000.0f);
            gateLow = gateLow && dyn->getGateThresholdDb() == DynLimits::maxGateThresholdDb;
            dyn->setThresholdDb(-1000.0f);
            bool threshLow = dyn->getThresholdDb() == DynLimits::minThresholdDb;
            dyn->setThresholdDb(1000.0f);
            threshLow = threshLow && dyn->getThresholdDb() == DynLimits::maxThresholdDb;
            dyn->setRatio(-100.0f);
            bool ratioLow = dyn->getRatio() == DynLimits::minRatio;
            dyn->setRatio(100.0f);
            ratioLow = ratioLow && dyn->getRatio() == DynLimits::maxRatio;
            dyn->setAttackMs(-100.0f);
            bool attackLow = dyn->getAttackMs() == DynLimits::minAttackMs;
            dyn->setAttackMs(100000.0f);
            attackLow = attackLow && dyn->getAttackMs() == DynLimits::maxAttackMs;
            dyn->setReleaseMs(-100.0f);
            bool releaseLow = dyn->getReleaseMs() == DynLimits::minReleaseMs;
            dyn->setReleaseMs(100000.0f);
            releaseLow = releaseLow && dyn->getReleaseMs() == DynLimits::maxReleaseMs;
            dyn->setMakeupDb(-100.0f);
            bool makeupLow = dyn->getMakeupDb() == DynLimits::minMakeupDb;
            dyn->setMakeupDb(100.0f);
            makeupLow = makeupLow && dyn->getMakeupDb() == DynLimits::maxMakeupDb;
            dyn->setCeilingDb(-100.0f);
            bool ceilingLow = dyn->getCeilingDb() == DynLimits::minCeilingDb;
            dyn->setCeilingDb(100.0f);
            ceilingLow = ceilingLow && dyn->getCeilingDb() == DynLimits::maxCeilingDb;
            dynOk = defaultsOk && gateLow && threshLow && ratioLow && attackLow && releaseLow
                    && makeupLow && ceilingLow;
        }
        destroyPlugin(dynPlugin);
        check("GAP-7 Channel EQ limits equal the band sanitizer clamps", eqOk);
        check("GAP-7 Channel Dynamics limits and Params defaults equal the setter clamps", dynOk);
    }

    // U3-01: the master peak arrives linear and must be converted to dB then to the meter scale.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);
        NormaLookAndFeel laf;

        ChannelStripComponent masterStrip(e, host, pc, laf, true);
        ChannelStripComponent inputStrip(e, host, pc, laf, false);
        masterStrip.setMeterLevels(0.25f, 0.25f, 0.0f);
        inputStrip.setInputMeterLevels(0.25f, 0.25f, false, true, true);

        const float masterPeak = masterStrip.getMeterPeakLForTest();
        const float inputPeak = inputStrip.getMeterPeakLForTest();
        const float expectedDb = juce::Decibels::gainToDecibels(0.25f, -60.0f);
        const float expectedNorm = (expectedDb + 60.0f) / 66.0f;

        MixerViewComponent mixer(e, host, pc, laf);
        mixer.setMeterVisibleForTest(1);
        mixer.updateMeters(0.0f, 0.25f);
        const float mixerMasterPeak = mixer.getMasterMeterPeakLForTest();

        const bool ok = masterPeak > 0.6f && masterPeak < 0.8f
                        && std::abs(masterPeak - expectedNorm) < 0.005f
                        && std::abs(inputPeak - masterPeak) < 0.005f
                        && std::abs(mixerMasterPeak - masterPeak) < 0.005f;
        check("U3-01 master 0.25 linear matches a -12 dB reading on the meter scale", ok);
    }

    // U3-02: every tempo-sync division computes the right delay time at 120 BPM.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        if (auto* tempo = e.tempoSequence.getTempo(0))
            tempo->setBpm(120.0);

        auto plugin = createPlugin(e, te::DelayPlugin::xmlTypeName);
        auto* delay = dynamic_cast<te::DelayPlugin*>(plugin.get());
        bool ok = delay != nullptr;
        const double bpm = e.tempoSequence.getTempoAt(te::BeatPosition::fromBeats(0.0)).getBpm();
        ok = ok && std::abs(bpm - 120.0) < 0.01;

        if (delay != nullptr) {
            NormaLookAndFeel laf;
            DelaySyncBar bar(*delay, laf);
            bar.setSize(320, 48);
            bar.setSyncEnabled(true);

            const std::array<std::pair<const char*, int>, 12> expected { {
                { "1/1", 2000 }, { "1/2", 1000 }, { "1/4", 500 }, { "1/8", 250 },
                { "1/16", 125 }, { "1/32", 63 }, { "1/4T", 333 }, { "1/8T", 167 },
                { "1/16T", 83 }, { "1/4.", 750 }, { "1/8.", 375 }, { "1/16.", 188 }
            } };

            for (const auto& item : expected) {
                const bool set = bar.setDivision(item.first);
                const bool applied = bar.applyToPlugin();
                const int got = delay->lengthMs.get();
                ok = ok && set && applied && got == item.second;
            }
        }

        destroyPlugin(plugin);
        check("U3-02 DelaySyncBar computes every combo division at 120 BPM", ok);
    }

    // U3-03: a ten-step pan drag on a submix folder strip records one undo step.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);
        NormaLookAndFeel laf;

        auto* child = pc.addAudioTrack("U3-03 child");
        bool ok = child != nullptr;
        if (ok) {
            juce::Array<te::Track*> members;
            members.add(child);
            auto* folder = pc.createTrackStack(members, true, "U3-03 Stack");
            ok = folder != nullptr && folder->isSubmixFolder() && folder->getVolumePlugin() != nullptr;
            if (ok) {
                ChannelStripComponent strip(e, host, pc, laf, false);
                strip.setFolderTrack(folder);
                strip.setBounds(0, 0, 180, 640);

                const float beforePan = folder->getVolumePlugin()->getPan();
                const double beforeStatePan = static_cast<double>(
                    folder->getVolumePlugin()->state.getProperty(te::IDs::pan, 0.0));
                const int undoBefore = static_cast<int>(e.getUndoManager().getUndoDescriptions().size());

                strip.beginPanDragForTest();
                for (int i = 1; i <= 10; ++i)
                    strip.setPanValueForTest(-0.01f * static_cast<float>(i));
                strip.endPanDragForTest();

                const int undoAfter = static_cast<int>(e.getUndoManager().getUndoDescriptions().size());
                const float afterPan = folder->getVolumePlugin()->getPan();
                const double afterStatePan = static_cast<double>(
                    folder->getVolumePlugin()->state.getProperty(te::IDs::pan, 0.0));
                const bool undone = e.getUndoManager().undo();
                const double restoredStatePan = static_cast<double>(
                    folder->getVolumePlugin()->state.getProperty(te::IDs::pan, 0.0));
                ok = undoAfter == undoBefore + 1
                     && afterPan < beforePan - 0.05f
                     && afterStatePan < beforeStatePan - 0.05
                     && undone
                     && std::abs(restoredStatePan - beforeStatePan) < 1.0e-4;
            }
        }
        check("U3-03 a ten-step folder pan drag is one undo step", ok);
    }

    // A knob or a fader moved with the arrow keys has an undo step of its own.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);
        NormaLookAndFeel laf;

        auto* track = pc.addAudioTrack("Keys");
        juce::StringArray said;
        if (track != nullptr) {
            ChannelStripComponent strip(e, host, pc, laf, false);
            strip.setTrack(track);
            strip.setBounds(0, 0, 180, 640);
            const std::function<void(juce::Component&)> nudge = [&](juce::Component& parent) {
                for (auto* child : parent.getChildren()) {
                    if (auto* slider = dynamic_cast<juce::Slider*>(child); slider != nullptr && slider->getWantsKeyboardFocus()) {
                        e.getUndoManager().clearUndoHistory();
                        e.getUndoManager().beginNewTransaction("Rename Track");
                        track->setName(track->getName() + "s");
                        const auto before = slider->getValue();
                        slider->keyPressed(juce::KeyPress(juce::KeyPress::leftKey));
                        slider->keyPressed(juce::KeyPress(juce::KeyPress::rightKey));
                        slider->keyPressed(juce::KeyPress(juce::KeyPress::leftKey));
                        said.add((slider->getValue() != before ? "" : "stood still: ")
                                 + e.getUndoManager().getUndoDescriptions().joinIntoString(", "));
                    }
                    nudge(*child);
                }
            };
            nudge(strip);
        }
        const auto line = said.joinIntoString(" | ");
        check("Slider_KeysMakeUndoStepsOfTheirOwn (" + line + ")",
              said.size() == 2 && line.contains("Adjust Pan, Adjust Pan, Adjust Pan, Rename Track")
                  && line.contains("Adjust Volume, Adjust Volume, Adjust Volume, Rename Track"));
    }

    // U3-04: a click-only toggle is its own undo step instead of joining the insert.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);
        NormaLookAndFeel laf;

        bool dynOk = false;
        if (auto* track = pc.addAudioTrack("U3-04 dynamics")) {
            auto inserted = host.insertBuiltInOnTrack(*track, ChannelDynamicsPlugin::xmlTypeName);
            auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(inserted.get());
            if (dyn != nullptr) {
                ChannelDynamicsEditorView view(*dyn, laf);
                view.setSize(640, 420);
                const bool wasOff = !dyn->isGateEnabled();
                view.clickGateToggleForTests();
                const bool clicked = dyn->isGateEnabled();
                const bool undone = e.getUndoManager().undo();
                auto* stillThere = track->pluginList.findFirstPluginOfType<ChannelDynamicsPlugin>();
                dynOk = wasOff && clicked && undone && stillThere != nullptr && !stillThere->isGateEnabled();
            }
        }

        bool eqOk = false;
        if (auto* track = pc.addAudioTrack("U3-04 eq")) {
            auto inserted = host.insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName);
            auto* eq = dynamic_cast<ChannelEqPlugin*>(inserted.get());
            if (eq != nullptr) {
                auto band = eq->getBand(0);
                band.enabled = true;
                eq->setBand(0, band);
                ChannelEqEditorView view(*eq, laf);
                view.setSize(700, 480);
                const bool wasOn = eq->getBand(0).enabled;
                view.clickBandToggleForTests();
                const bool clicked = wasOn && !eq->getBand(0).enabled;
                const bool undone = e.getUndoManager().undo();
                auto* stillThere = track->pluginList.findFirstPluginOfType<ChannelEqPlugin>();
                eqOk = wasOn && clicked && undone && stillThere != nullptr && stillThere->getBand(0).enabled;
            }
        }

        check("U3-04 a Channel Dynamics gate click undoes alone, leaving the insert", dynOk);
        check("U3-04 a Channel EQ band toggle click undoes alone, leaving the insert", eqOk);
    }

    // U3-05: the Smart Controls track chooser rebuilds after a track is added through commands.
    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();
        NormaLookAndFeel laf;

        SmartControlsPanel panel(edit, controller, laf);
        panel.setSize(400, 640);
        panel.setVisible(true);
        panel.timerCallback();
        const int countBefore = panel.getTrackChooserItemCountForTest();

        CommandService service(session);
        auto args = commands::makeObject();
        commands::setProp(args, "kind", "audio");
        commands::setProp(args, "name", "Night U3-05 Track");
        const auto result = service.execute("track.create", args);
        const auto* readback = result.readback.getDynamicObject();
        const auto trackId = readback != nullptr ? readback->getProperty("trackId").toString() : juce::String();

        panel.timerCallback();
        const int countAfterAdd = panel.getTrackChooserItemCountForTest();
        bool addedVisible = false;
        for (int i = 0; i < countAfterAdd; ++i)
            if (panel.getTrackChooserItemTextForTest(i).contains("Night U3-05 Track"))
                addedVisible = true;

        bool ok = result.status == "applied_verified" && trackId.isNotEmpty()
                  && countAfterAdd == countBefore + 1 && addedVisible;

        if (auto* track = controller.findAnyTrackById(trackId))
            controller.deleteTrack(*track);

        panel.timerCallback();
        const int countAfterDelete = panel.getTrackChooserItemCountForTest();
        ok = ok && countAfterDelete == countBefore;
        check("U3-05 the Smart Controls chooser lists a track added by command after one tick", ok);
    }

    // U3-06: the Channel EQ editor uses the DSP limits and does not clamp a band on toggle.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto plugin = createPlugin(*edit, ChannelEqPlugin::xmlTypeName);
        auto* eq = dynamic_cast<ChannelEqPlugin*>(plugin.get());
        bool ok = eq != nullptr;
        if (eq != nullptr) {
            ChannelEqPlugin::Band band;
            band.enabled = true;
            band.type = ChannelEqPlugin::Peak;
            band.freqHz = 1000.0f;
            band.gainDb = 20.0f;
            band.q = 14.0f;
            eq->setBand(0, band);

            NormaLookAndFeel laf;
            ChannelEqEditorView view(*eq, laf);
            view.setSize(700, 480);
            using EqLimits = ChannelEqPlugin::Limits;
            ok = std::abs(view.getGainSliderValueForTests() - 20.0f) < 0.05f
                 && std::abs(view.getQSliderValueForTests() - 14.0f) < 0.05f
                 && std::abs(view.getGainSliderMinimumForTests() - EqLimits::minGainDb) < 0.001f
                 && std::abs(view.getGainSliderMaximumForTests() - EqLimits::maxGainDb) < 0.001f
                 && std::abs(view.getQSliderMinimumForTests() - EqLimits::minQ) < 0.001f
                 && std::abs(view.getQSliderMaximumForTests() - EqLimits::maxQ) < 0.001f;

            view.clickBandToggleForTests();
            view.clickBandToggleForTests();
            const auto after = eq->getBand(0);
            ok = ok && after.enabled
                 && std::abs(after.gainDb - 20.0f) < 0.05f
                 && std::abs(after.q - 14.0f) < 0.05f;
        }
        destroyPlugin(plugin);
        check("U3-06 Channel EQ editor keeps +20 dB and Q 14 using the DSP limits", ok);
    }

    // U3-07: the Channel Dynamics editor follows the DSP ranges and double-click defaults.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto plugin = createPlugin(*edit, ChannelDynamicsPlugin::xmlTypeName);
        auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());
        bool ok = dyn != nullptr;
        if (dyn != nullptr) {
            dyn->setMakeupDb(-6.0f);
            dyn->setAttackMs(150.0f);

            NormaLookAndFeel laf;
            ChannelDynamicsEditorView view(*dyn, laf);
            view.setSize(640, 420);
            using DynLimits = ChannelDynamicsPlugin::Limits;
            ok = std::abs(view.getRowSliderValueForTests(5) - (-6.0)) < 0.01
                 && std::abs(view.getRowSliderMinimumForTests(5) - DynLimits::minMakeupDb) < 0.001
                 && std::abs(view.getRowSliderMaximumForTests(5) - DynLimits::maxMakeupDb) < 0.001
                 && std::abs(view.getRowSliderValueForTests(3) - 150.0) < 0.01
                 && std::abs(view.getRowSliderMinimumForTests(3) - DynLimits::minAttackMs) < 0.001
                 && std::abs(view.getRowSliderMaximumForTests(3) - DynLimits::maxAttackMs) < 0.001
                 && std::abs(view.getRowDoubleClickDefaultForTests(0) - DynLimits::defaultGateThresholdDb) < 0.001
                 && std::abs(view.getRowDoubleClickDefaultForTests(3) - DynLimits::defaultAttackMs) < 0.001
                 && std::abs(view.getRowDoubleClickDefaultForTests(6) - DynLimits::defaultCeilingDb) < 0.001;

            view.doubleClickRowForTests(3);
            ok = ok && std::abs(dyn->getAttackMs() - DynLimits::defaultAttackMs) < 0.001f;
            view.doubleClickRowForTests(5);
            ok = ok && std::abs(dyn->getMakeupDb() - DynLimits::defaultMakeupDb) < 0.001f;
        }
        destroyPlugin(plugin);
        check("U3-07 Channel Dynamics editor shows -6 dB makeup, 150 ms attack and resets by DSP defaults", ok);
    }

    // U3-08: the 103rd VST3 effect gets an ID above the built-in ranges and maps to itself.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);
        NormaLookAndFeel laf;

        ChannelStripComponent strip(e, host, pc, laf, false);
        strip.setTrack(pc.addAudioTrack("U3-08 menu"));

        juce::Array<juce::PluginDescription> fakeFx;
        fakeFx.ensureStorageAllocated(120);
        for (int i = 0; i < 120; ++i) {
            juce::PluginDescription description;
            description.name = "Fake VST " + juce::String(i + 1);
            fakeFx.add(description);
        }

        auto findItemId = [](const juce::PopupMenu& menu, const juce::String& text) {
            juce::PopupMenu::MenuItemIterator iterator(menu, true);
            while (iterator.next())
                if (iterator.getItem().text == text)
                    return iterator.getItem().itemID;
            return 0;
        };

        const auto addMenu = strip.buildFxListMenuForTests(fakeFx);
        const auto replaceMenu = strip.buildReplaceFxMenuForTests(fakeFx);
        const int addId = findItemId(addMenu, "Fake VST 103");
        const int replaceId = findItemId(replaceMenu, "Fake VST 103");

        const bool ok = addId == 10102 && replaceId == 10102
                        && strip.resolveVstEffectChoiceForTest(addId, 120) == 102
                        && strip.resolveVstEffectChoiceForTest(replaceId, 120) == 102
                        && !strip.isCompactFxMenuChoiceForTest(addId)
                        && strip.isCompactFxMenuChoiceForTest(503)
                        && strip.resolveVstEffectChoiceForTest(302, 120) == -1;
        check("U3-08 the 103rd VST3 effect menu item maps to itself, not Master Limiter", ok);
    }

    // U3-09: Search FX insert and Replace work on a submix folder strip.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& e = *edit;
        PluginHostManager host(session.getEngine());
        ProjectController pc(session.getEngine(), e);
        NormaLookAndFeel laf;

        auto* child = pc.addAudioTrack("U3-09 child");
        bool ok = child != nullptr;
        if (ok) {
            juce::Array<te::Track*> members;
            members.add(child);
            auto* folder = pc.createTrackStack(members, true, "U3-09 Stack");
            ok = folder != nullptr && folder->isSubmixFolder();
            if (ok) {
                ChannelStripComponent strip(e, host, pc, laf, false);
                strip.setFolderTrack(folder);

                strip.insertQuickAddFxForTest("EQ");
                auto* eq = folder->pluginList.findFirstPluginOfType<ChannelEqPlugin>();
                ok = eq != nullptr;
                if (eq != nullptr) {
                    strip.replaceFxWithQuickMatchForTest(te::Plugin::Ptr(eq), "Dynamics");
                    auto* dyn = folder->pluginList.findFirstPluginOfType<ChannelDynamicsPlugin>();
                    auto* eqAfter = folder->pluginList.findFirstPluginOfType<ChannelEqPlugin>();
                    ok = dyn != nullptr && eqAfter == nullptr;
                }
            }
        }
        check("U3-09 Search FX insert and Replace on a submix folder strip change the folder's plugins", ok);
    }

}

} // namespace kantus::tests
