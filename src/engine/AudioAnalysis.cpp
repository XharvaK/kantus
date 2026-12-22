#include "engine/AudioAnalysis.h"

#include "dsp/MasteringChain.h"
#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/RenderThreading.h"
#include "engine/TrackStacks.h"

#include <ebur128.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <tracktion_engine/tracktion_engine.h>
#include <tracktion_graph/tracktion_graph.h>
#include <tracktion_engine/playback/graph/tracktion_TracktionEngineNode.h>
#include <tracktion_engine/playback/graph/tracktion_EditNodeBuilder.h>
#include <tracktion_engine/playback/graph/tracktion_MultiThreadedNodePlayer.h>
#include <tracktion_engine/playback/graph/tracktion_TracktionNodePlayer.h>
#include <tracktion_engine/playback/graph/tracktion_PluginNode.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <memory>

namespace kantus::analysis {
namespace {

constexpr double kSilenceDb = -100.0;
constexpr double kMinMomentaryPollDb = -70.0;
constexpr int kSpectrumFftOrder = 12;
constexpr int kSpectrumFftSize = 1 << kSpectrumFftOrder;

double linearToDb(double linear, double floorDb = kSilenceDb) noexcept
{
    return linear > 0.0 ? juce::jmax(floorDb, 20.0 * std::log10(linear)) : floorDb;
}

double powerToDb(double power, double floorDb = kSilenceDb) noexcept
{
    return power > 0.0 ? juce::jmax(floorDb, 10.0 * std::log10(power)) : floorDb;
}

double safeLufs(double value) noexcept
{
    return std::isfinite(value) ? juce::jmax(kSilenceDb, value) : kSilenceDb;
}

} // namespace

struct SignalAnalyzer::Impl {
    Impl(double rate, int channels)
        : sampleRate(rate), channels(juce::jmax(1, channels))
    {
        const int mode = EBUR128_MODE_I | EBUR128_MODE_LRA | EBUR128_MODE_TRUE_PEAK
                         | EBUR128_MODE_SAMPLE_PEAK | EBUR128_MODE_HISTOGRAM;
        stereoState = ebur128_init(static_cast<unsigned int>(channels),
                                   static_cast<unsigned long>(juce::jmax(8000.0, sampleRate)),
                                   mode);
        if (channels == 1 && stereoState != nullptr)
            ebur128_set_channel(stereoState, 0, EBUR128_CENTER);

        if (channels > 1) {
            monoState = ebur128_init(1, static_cast<unsigned long>(juce::jmax(8000.0, sampleRate)),
                                     EBUR128_MODE_I);
            if (monoState != nullptr)
                ebur128_set_channel(monoState, 0, EBUR128_CENTER);
        }

        interleaved.resize(static_cast<size_t>(channels) * 4096, 0.0f);
        monoScratch.resize(4096, 0.0f);
        lowAlpha = 1.0 - std::exp(-2.0 * juce::MathConstants<double>::pi * 150.0 / sampleRate);
        pollIntervalFrames = std::max<juce::int64>(1, std::llround(0.1 * sampleRate));

        fft = std::make_unique<juce::dsp::FFT>(kSpectrumFftOrder);
        fftBuffer.assign(static_cast<size_t>(kSpectrumFftSize) * 2, 0.0f);
        window.resize(static_cast<size_t>(kSpectrumFftSize));
        for (int i = 0; i < kSpectrumFftSize; ++i)
            window[static_cast<size_t>(i)] = 0.5f - 0.5f * std::cos(
                juce::MathConstants<float>::twoPi * static_cast<float>(i)
                / static_cast<float>(kSpectrumFftSize - 1));

        bandPower.fill(0.0);
        bandEdges = makeBandEdges();
        binToBand.fill(-1);
        const double binHz = sampleRate / static_cast<double>(kSpectrumFftSize);
        for (int i = 1; i < kSpectrumFftSize / 2; ++i) {
            const double hz = binHz * static_cast<double>(i);
            for (int band = 0; band < kNumSpectrumBands; ++band) {
                const auto [lo, hi] = bandEdges[static_cast<std::size_t>(band)];
                if ((hz >= lo && hz < hi) || (band == kNumSpectrumBands - 1 && hz >= hi)) {
                    binToBand[static_cast<std::size_t>(i)] = band;
                    break;
                }
            }
        }
    }

    ~Impl()
    {
        if (stereoState != nullptr)
            ebur128_destroy(&stereoState);
        if (monoState != nullptr)
            ebur128_destroy(&monoState);
    }

    static std::array<std::pair<double, double>, kNumSpectrumBands> makeBandEdges()
    {
        std::array<std::pair<double, double>, kNumSpectrumBands> edges {};
        constexpr double thirdOctave = 1.2599210498948732; // 2^(1/3)
        for (int i = 0; i < kNumSpectrumBands; ++i) {
            const auto centre = kSpectrumCentresHz[static_cast<size_t>(i)];
            edges[static_cast<size_t>(i)] = { centre / std::sqrt(thirdOctave),
                                               centre * std::sqrt(thirdOctave) };
        }
        return edges;
    }

    void processSpectrum(const float* mono, int numSamples)
    {
        if (fft == nullptr)
            return;

        int offset = 0;
        while (offset < numSamples) {
            const int copy = juce::jmin(kSpectrumFftSize - spectrumFill, numSamples - offset);
            for (int i = 0; i < copy; ++i)
                fftBuffer[static_cast<size_t>(spectrumFill + i)] = mono[offset + i];

            spectrumFill += copy;
            offset += copy;
            samplesInFftWindow += copy;

            if (spectrumFill == kSpectrumFftSize) {
                fftBuffer[static_cast<size_t>(kSpectrumFftSize)] = 0.0f;
                for (int i = 0; i < kSpectrumFftSize; ++i) {
                    fftBuffer[static_cast<size_t>(i)] *= window[static_cast<size_t>(i)];
                    fftBuffer[static_cast<size_t>(kSpectrumFftSize + i)] = 0.0f;
                }

                fft->performFrequencyOnlyForwardTransform(fftBuffer.data());
                accumulateBands();
                ++fftWindows;

                spectrumFill = 0;
                samplesInFftWindow = 0;
            }
        }
    }

    void accumulateBands()
    {
        const double normalisation = 16.0 / (static_cast<double>(kSpectrumFftSize)
                                             * static_cast<double>(kSpectrumFftSize));

        for (int i = 1; i < kSpectrumFftSize / 2; ++i) {
            const int band = binToBand[static_cast<std::size_t>(i)];
            if (band < 0)
                continue;
            const double magnitude = fftBuffer[static_cast<std::size_t>(i)];
            const double power = magnitude * magnitude * normalisation;
            if (power > 0.0)
                bandPower[static_cast<std::size_t>(band)] += power;
        }
    }

    void pollLoudness(bool force)
    {
        if (stereoState == nullptr)
            return;

        if (! force && framesSinceLoudnessPoll < pollIntervalFrames)
            return;

        framesSinceLoudnessPoll = 0;
        const double seconds = static_cast<double>(frames) / sampleRate;

        if (seconds >= 0.4) {
            double momentary = kSilenceDb;
            if (ebur128_loudness_momentary(stereoState, &momentary) == EBUR128_SUCCESS
                && momentary > kMinMomentaryPollDb)
                maxMomentary = juce::jmax(maxMomentary, momentary);
        }
        if (seconds >= 3.0) {
            double shortTerm = kSilenceDb;
            if (ebur128_loudness_shortterm(stereoState, &shortTerm) == EBUR128_SUCCESS
                && shortTerm > kMinMomentaryPollDb)
                maxShortTerm = juce::jmax(maxShortTerm, shortTerm);
        }
    }

    ebur128_state* stereoState = nullptr;
    ebur128_state* monoState = nullptr;
    double sampleRate = 48000.0;
    int channels = 2;

    std::vector<float> interleaved;
    std::vector<float> monoScratch;

    juce::int64 frames = 0;
    double peak = 0.0;
    double sumSquares = 0.0;
    double sumL = 0.0;
    double sumR = 0.0;
    double sumLL = 0.0;
    double sumRR = 0.0;
    double sumLR = 0.0;
    double sumLowLL = 0.0;
    double sumLowRR = 0.0;
    double sumLowLR = 0.0;
    double lowStateL = 0.0;
    double lowStateR = 0.0;
    double lowAlpha = 0.0;
    juce::int64 pollIntervalFrames = 4800;
    juce::int64 framesSinceLoudnessPoll = 0;
    double sumMono = 0.0;
    juce::int64 clipped = 0;
    double maxMomentary = kSilenceDb;
    double maxShortTerm = kSilenceDb;

    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> fftBuffer;
    std::vector<float> window;
    std::array<std::pair<double, double>, kNumSpectrumBands> bandEdges {};
    std::array<int, static_cast<std::size_t>(kSpectrumFftSize / 2)> binToBand {};
    std::array<double, kNumSpectrumBands> bandPower {};
    int spectrumFill = 0;
    int samplesInFftWindow = 0;
    juce::int64 fftWindows = 0;

    JUCE_DECLARE_NON_COPYABLE(Impl)
};

SignalAnalyzer::SignalAnalyzer(double sampleRateIn, int numChannelsIn)
    : impl(std::make_unique<Impl>(sampleRateIn, numChannelsIn)),
      sampleRate(sampleRateIn),
      numChannels(juce::jmax(1, numChannelsIn))
{
}

SignalAnalyzer::~SignalAnalyzer() = default;

void SignalAnalyzer::processBlock(const juce::AudioBuffer<float>& buffer)
{
    processBlock(buffer.getArrayOfReadPointers(), buffer.getNumChannels(), buffer.getNumSamples());
}

void SignalAnalyzer::processBlock(const float* const* channels, int numChannelsIn, int numSamples)
{
    if (impl == nullptr || channels == nullptr || numSamples <= 0)
        return;

    constexpr int kMaxChunkFrames = 4096;
    const int usedChannels = juce::jmax(1, numChannelsIn);
    const int interleavedChannels = juce::jmax(usedChannels, impl->channels);
    const int channelsToCopy = juce::jmin(usedChannels, impl->channels);

    for (int offset = 0; offset < numSamples; offset += kMaxChunkFrames) {
        const int chunk = juce::jmin(kMaxChunkFrames, numSamples - offset);

        if (static_cast<int>(impl->interleaved.size()) < interleavedChannels * chunk)
            impl->interleaved.resize(static_cast<size_t>(interleavedChannels) * static_cast<size_t>(chunk), 0.0f);

        for (int ch = 0; ch < interleavedChannels; ++ch) {
            const bool hasSource = ch < channelsToCopy && ch < numChannelsIn && channels[ch] != nullptr;
            const float* src = hasSource ? (channels[ch] + offset) : nullptr;
            for (int i = 0; i < chunk; ++i)
                impl->interleaved[static_cast<size_t>(i) * static_cast<size_t>(interleavedChannels)
                                  + static_cast<size_t>(ch)] = src != nullptr ? src[i] : 0.0f;
        }

        for (int ch = 0; ch < usedChannels; ++ch) {
            const float* src = (ch < numChannelsIn && channels[ch] != nullptr) ? (channels[ch] + offset) : nullptr;
            if (src == nullptr)
                continue;
            for (int i = 0; i < chunk; ++i) {
                const double sample = static_cast<double>(src[i]);
                impl->peak = juce::jmax(impl->peak, std::abs(sample));
                impl->sumSquares += sample * sample;
                impl->sumMono += sample;
                if (std::abs(sample) >= 0.9999)
                    ++impl->clipped;
            }
        }

        if (usedChannels > 1 && channels[0] != nullptr && channels[1] != nullptr) {
            const float* left = channels[0] + offset;
            const float* right = channels[1] + offset;
            const double lowAlpha = impl->lowAlpha;
            for (int i = 0; i < chunk; ++i) {
                const double l = left[i];
                const double r = right[i];
                impl->sumL += l;
                impl->sumR += r;
                impl->sumLL += l * l;
                impl->sumRR += r * r;
                impl->sumLR += l * r;

                impl->lowStateL += lowAlpha * (l - impl->lowStateL);
                impl->lowStateR += lowAlpha * (r - impl->lowStateR);
                impl->sumLowLL += impl->lowStateL * impl->lowStateL;
                impl->sumLowRR += impl->lowStateR * impl->lowStateR;
                impl->sumLowLR += impl->lowStateL * impl->lowStateR;
            }
        }

        if (impl->stereoState != nullptr) {
            ebur128_add_frames_float(impl->stereoState,
                                     impl->interleaved.data(),
                                     static_cast<size_t>(chunk));
        }

        if (static_cast<int>(impl->monoScratch.size()) < chunk)
            impl->monoScratch.resize(static_cast<size_t>(chunk), 0.0f);
        const float* leftIn = channels[0] != nullptr ? (channels[0] + offset) : nullptr;
        const float* rightIn = usedChannels > 1 && channels[1] != nullptr ? (channels[1] + offset) : leftIn;
        for (int i = 0; i < chunk; ++i) {
            const float l = leftIn != nullptr ? leftIn[i] : 0.0f;
            const float r = rightIn != nullptr ? rightIn[i] : l;
            impl->monoScratch[static_cast<size_t>(i)] = 0.5f * (l + r);
        }

        if (impl->monoState != nullptr) {
            ebur128_add_frames_float(impl->monoState, impl->monoScratch.data(),
                                     static_cast<size_t>(chunk));
        }

        impl->processSpectrum(impl->monoScratch.data(), chunk);

        impl->frames += chunk;
        impl->framesSinceLoudnessPoll += chunk;
        samplesProcessed += chunk;
        impl->pollLoudness(false);
    }
}

LoudnessMetrics SignalAnalyzer::finish()
{
    LoudnessMetrics result;

    if (impl == nullptr)
        return result;

    const double totalSamples = static_cast<double>(std::max<juce::int64>(1, impl->frames) * impl->channels);

    if (impl->stereoState != nullptr) {
        double integrated = kSilenceDb;
        if (ebur128_loudness_global(impl->stereoState, &integrated) == EBUR128_SUCCESS)
            result.integratedLufs = safeLufs(integrated);
        else
            result.integratedLufs = kSilenceDb;

        double lra = 0.0;
        if (ebur128_loudness_range(impl->stereoState, &lra) == EBUR128_SUCCESS)
            result.loudnessRangeLu = juce::jmax(0.0, lra);

        double samplePeak = 0.0;
        double truePeak = 0.0;
        for (int ch = 0; ch < impl->channels; ++ch) {
            double chSamplePeak = 0.0;
            double chTruePeak = 0.0;
            if (ebur128_sample_peak(impl->stereoState, static_cast<unsigned int>(ch), &chSamplePeak)
                == EBUR128_SUCCESS)
                samplePeak = juce::jmax(samplePeak, chSamplePeak);
            if (ebur128_true_peak(impl->stereoState, static_cast<unsigned int>(ch), &chTruePeak)
                == EBUR128_SUCCESS)
                truePeak = juce::jmax(truePeak, chTruePeak);
        }
        result.samplePeakDb = linearToDb(juce::jmax(samplePeak, impl->peak));
        result.truePeakDb = linearToDb(juce::jmax(truePeak, samplePeak));
    } else {
        result.samplePeakDb = linearToDb(impl->peak);
        result.truePeakDb = result.samplePeakDb;
    }

    if (impl->framesSinceLoudnessPoll > 0)
        impl->pollLoudness(true);

    result.maxMomentaryLufs = impl->maxMomentary;
    result.maxShortTermLufs = impl->maxShortTerm;

    const double rms = std::sqrt(impl->sumSquares / totalSamples);
    result.rmsDb = linearToDb(rms);
    result.crestDb = juce::jmax(0.0, result.samplePeakDb - result.rmsDb);
    result.clippedSamples = impl->clipped;

    if (impl->frames > 0)
        result.dcOffset = impl->sumMono / static_cast<double>(impl->frames * impl->channels);

    if (impl->channels > 1) {
        const double denom = std::sqrt(juce::jmax(1.0e-30, impl->sumLL * impl->sumRR));
        result.correlation = denom > 0.0
                                 ? juce::jlimit(-1.0, 1.0, impl->sumLR / denom)
                                 : 0.0;
        const double lowDenom = std::sqrt(juce::jmax(1.0e-30, impl->sumLowLL * impl->sumLowRR));
        result.lowBandCorrelation = lowDenom > 0.0
                                        ? juce::jlimit(-1.0, 1.0, impl->sumLowLR / lowDenom)
                                        : 0.0;
        result.stereoWidth = std::sqrt(juce::jmax(0.0, 1.0 - result.correlation * result.correlation));
    } else {
        result.correlation = 1.0;
        result.lowBandCorrelation = 1.0;
        result.stereoWidth = 0.0;
    }

    if (impl->monoState != nullptr) {
        double monoIntegrated = kSilenceDb;
        if (ebur128_loudness_global(impl->monoState, &monoIntegrated) == EBUR128_SUCCESS)
            result.monoLossDb = safeLufs(monoIntegrated) - result.integratedLufs;
    }

    const double windowCount = static_cast<double>(std::max<juce::int64>(1, impl->fftWindows));
    for (int band = 0; band < kNumSpectrumBands; ++band)
        result.spectrumDb[static_cast<size_t>(band)] =
            powerToDb(impl->bandPower[static_cast<size_t>(band)] / windowCount);

    return result;
}

namespace {

juce::var metricsToVar(const LoudnessMetrics& m)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("integratedLufs", m.integratedLufs);
    obj->setProperty("maxMomentaryLufs", m.maxMomentaryLufs);
    obj->setProperty("maxShortTermLufs", m.maxShortTermLufs);
    obj->setProperty("loudnessRangeLu", m.loudnessRangeLu);
    obj->setProperty("samplePeakDb", m.samplePeakDb);
    obj->setProperty("truePeakDb", m.truePeakDb);
    obj->setProperty("rmsDb", m.rmsDb);
    obj->setProperty("crestDb", m.crestDb);
    obj->setProperty("correlation", m.correlation);
    obj->setProperty("lowBandCorrelation", m.lowBandCorrelation);
    obj->setProperty("stereoWidth", m.stereoWidth);
    obj->setProperty("monoLossDb", m.monoLossDb);
    obj->setProperty("dcOffset", m.dcOffset);
    obj->setProperty("clippedSamples", static_cast<juce::int64>(m.clippedSamples));

    juce::Array<juce::var> spectrum;
    spectrum.ensureStorageAllocated(kNumSpectrumBands);
    for (int i = 0; i < kNumSpectrumBands; ++i) {
        auto* band = new juce::DynamicObject();
        band->setProperty("hz", kSpectrumCentresHz[static_cast<size_t>(i)]);
        band->setProperty("db", m.spectrumDb[static_cast<size_t>(i)]);
        spectrum.add(juce::var(band));
    }
    obj->setProperty("spectrum", juce::var(spectrum));
    return juce::var(obj);
}

juce::String dbText(double value)
{
    if (value <= kSilenceDb + 0.01)
        return "-inf";
    return juce::String(value, 1);
}

} // namespace

juce::var FileMeasurement::toVar() const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("version", 1);
    obj->setProperty("kind", "file");
    obj->setProperty("ok", ok);
    obj->setProperty("error", error);
    obj->setProperty("file", file.getFullPathName());
    obj->setProperty("sampleRate", sampleRate);
    obj->setProperty("channels", numChannels);
    obj->setProperty("durationSeconds", durationSeconds);
    obj->setProperty("numSamples", static_cast<juce::int64>(numSamples));
    obj->setProperty("metrics", metricsToVar(metrics));
    return juce::var(obj);
}

juce::String FileMeasurement::toJson() const
{
    return juce::JSON::toString(toVar(), false);
}

FileMeasurement measureFile(const juce::File& file, const std::function<void(float)>& progress)
{
    FileMeasurement result;
    result.file = file;

    if (!file.existsAsFile()) {
        result.error = "File not found";
        return result;
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr) {
        result.error = "No audio reader for this file";
        return result;
    }

    result.sampleRate = reader->sampleRate;
    result.numChannels = static_cast<int>(reader->numChannels);
    result.numSamples = reader->lengthInSamples;
    result.durationSeconds = reader->sampleRate > 0.0
                                 ? static_cast<double>(reader->lengthInSamples) / reader->sampleRate
                                 : 0.0;

    SignalAnalyzer analyzer(reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0,
                            juce::jmax(1, static_cast<int>(reader->numChannels)));

    constexpr int kChunk = 16384;
    juce::AudioBuffer<float> buffer(juce::jmax(1, static_cast<int>(reader->numChannels)), kChunk);

    juce::int64 position = 0;
    while (position < reader->lengthInSamples) {
        const int toRead = static_cast<int>(std::min<juce::int64>(kChunk, reader->lengthInSamples - position));
        if (toRead <= 0)
            break;

        reader->read(&buffer, 0, toRead, position, true, true);
        analyzer.processBlock(buffer.getArrayOfReadPointers(), buffer.getNumChannels(), toRead);

        position += toRead;
        if (progress && result.numSamples > 0)
            progress(juce::jlimit(0.0f, 1.0f,
                                  static_cast<float>(position) / static_cast<float>(result.numSamples)));
    }

    result.metrics = analyzer.finish();
    result.ok = true;
    return result;
}

juce::var BusMeasurement::toVar() const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("id", id);
    obj->setProperty("name", name);
    obj->setProperty("metrics", metricsToVar(metrics));
    return juce::var(obj);
}

juce::var MeasurementReport::toVar() const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("version", 1);
    obj->setProperty("kind", "project");
    obj->setProperty("source", source);
    obj->setProperty("range", rangeDescription);
    obj->setProperty("sampleRate", sampleRate);
    obj->setProperty("channels", numChannels);
    obj->setProperty("durationSeconds", durationSeconds);
    obj->setProperty("master", master.toVar());

    juce::Array<juce::var> trackArray;
    trackArray.ensureStorageAllocated(static_cast<int>(tracks.size()));
    for (const auto& track : tracks)
        trackArray.add(track.toVar());
    obj->setProperty("tracks", juce::var(trackArray));
    return juce::var(obj);
}

juce::String MeasurementReport::toJson() const
{
    return juce::JSON::toString(toVar(), false);
}

juce::String MeasurementReport::toSummary() const
{
    juce::String text;
    text << "Master: " << dbText(master.metrics.integratedLufs) << " LUFS, true peak "
         << dbText(master.metrics.truePeakDb) << " dBTP, LRA "
         << juce::String(master.metrics.loudnessRangeLu, 1) << " LU";

    for (const auto& track : tracks) {
        text << "\n  " << track.name << ": " << dbText(track.metrics.integratedLufs)
             << " LUFS, peak " << dbText(track.metrics.samplePeakDb) << " dBFS";
    }

    return text;
}

namespace {

bool runBlockingOnMessageThread(std::function<void()> fn, const std::atomic<bool>* cancelFlag = nullptr)
{
    if (juce::MessageManager::getInstanceWithoutCreating() == nullptr
        || juce::MessageManager::existsAndIsCurrentThread()) {
        fn();
        return true;
    }

    auto shouldAbort = [cancelFlag]() {
        if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire))
            return true;
        if (te::isCurrentThreadSupplyingExitStatus() && te::shouldCurrentThreadExit())
            return true;
        if (auto* t = juce::Thread::getCurrentThread())
            return t->threadShouldExit();
        return false;
    };

    if (shouldAbort())
        return false;

    struct SharedCall {
        std::function<void()> fn;
        juce::WaitableEvent done;
        std::atomic<bool> abandoned { false };
    };
    auto call = std::make_shared<SharedCall>();
    call->fn = std::move(fn);

    juce::MessageManager::callAsync([call]() {
        if (!call->abandoned.load(std::memory_order_acquire) && call->fn)
            call->fn();
        call->done.signal();
    });

    while (!call->done.wait(20)) {
        if (shouldAbort()) {
            call->abandoned.store(true, std::memory_order_release);
            return false;
        }
    }
    return true;
}

bool renderTrackInMemory(te::Edit& edit,
                         const juce::Array<te::Track*>& tracks,
                         bool useMasterPlugins,
                         const te::TimeRange& range,
                         const std::function<void(const juce::AudioBuffer<float>&, int)>& onBlock,
                         double sampleRate,
                         int blockSize,
                         const std::atomic<bool>* cancelFlag = nullptr,
                         bool acquireRenderStatus = true,
                         const std::function<bool()>& abortPredicate = {},
                         bool withoutMastering = false)
{
    if (tracks.isEmpty() || !onBlock || range.getLength() <= te::TimeDuration::fromSeconds(0.0)
        || (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire))
        || (abortPredicate && abortPredicate()))
        return false;

    std::unique_ptr<MessageThreadRenderStatus> scopedRender;
    if (acquireRenderStatus) {
        scopedRender = std::make_unique<MessageThreadRenderStatus>(edit);
        if (!scopedRender->isHeld())
            return false;
    }

    // Match Tracktion's renderTrackToFile stem source discovery so muted sidechain/key buses
    // feeding a rendered track still process cleanly.
    juce::Array<te::EditItemID> stemIds;
    for (auto* track : tracks)
        if (track != nullptr)
            stemIds.add(track->itemID);

    auto tracksWithSources = tracks;
    const auto sourceIds = te::findStemSourceTracks(edit, stemIds);
    for (const auto& id : sourceIds)
        if (auto* source = te::findTrackForID(edit, id))
            tracksWithSources.addIfNotAlreadyThere(source);

    auto tracksToDoBitSet = te::toBitSet(tracksWithSources);
    auto trackArray = te::toTrackArray(edit, tracksToDoBitSet);

    auto playHead = std::make_unique<tracktion::graph::PlayHead>();
    auto playHeadState = std::make_unique<tracktion::graph::PlayHeadState>(*playHead);
    auto processState = std::make_unique<te::ProcessState>(*playHeadState, edit.tempoSequence);

    std::unique_ptr<tracktion::graph::Node> graphNode;
    if (!runBlockingOnMessageThread([&]() {
            juce::Array<te::Clip*> validClips;
            bool skippedMissingAudioClip = false;
            const auto& tracksToScan = tracksToDoBitSet.isZero() ? te::getAllTracks(edit) : trackArray;
            for (auto* track : tracksToScan) {
                if (auto* ct = dynamic_cast<te::ClipTrack*>(track)) {
                    for (auto* clip : ct->getClips()) {
                        if (auto* wc = dynamic_cast<te::WaveAudioClip*>(clip)) {
                            if (! wc->getAudioFile().getFile().existsAsFile()
                                && ! wc->getOriginalFile().existsAsFile())
                            {
                                skippedMissingAudioClip = true;
                                continue;
                            }
                        }
                        validClips.add(clip);
                    }
                }
            }

            te::CreateNodeParams cnp { *processState };
            cnp.sampleRate = sampleRate;
            cnp.blockSize = blockSize;
            cnp.allowedTracks = tracksToDoBitSet.isZero() ? nullptr : &trackArray;
            if (skippedMissingAudioClip)
                cnp.allowedClips = &validClips;
            cnp.forRendering = true;
            cnp.includePlugins = true;
            cnp.includeMasterPlugins = useMasterPlugins;
            cnp.includeBypassedPlugins = false;
            cnp.allowClipSlots = edit.engine.getEngineBehaviour().areClipSlotsEnabled();
            cnp.tracksToProcessWhileMuted = sourceIds;
            const mastering_chain::ScopedLeaveOut leaveOut(withoutMastering);
            graphNode = te::createNodeForEdit(edit, cnp);
        }, cancelFlag) || graphNode == nullptr)
    {
        return false;
    }

    const AudioSession::ScopedOfflineRenderGuard singleThreadRender;
    auto nodePlayer = std::make_unique<te::TracktionNodePlayer>(*processState);
    nodePlayer->setNumThreads(0);
    nodePlayer->setNode(std::move(graphNode), sampleRate, blockSize);

    auto* rootNode = nodePlayer->getNode();
    if (rootNode == nullptr)
        return false;

    const auto props = rootNode->getNodeProperties();
    const int graphChans = juce::jmax(2, static_cast<int>(props.numberOfChannels));
    const int outputChans = juce::jmin(2, graphChans);
    int latencyToDrop = props.latencyNumSamples;

    te::Plugin::Array plugins;
    for (auto* n : tracktion::graph::getNodes(*rootNode, tracktion::graph::VertexOrdering::preordering))
        if (auto* pn = dynamic_cast<te::PluginNode*>(n))
            plugins.add(&pn->getPlugin());
    te::Renderer::RenderTask::setAllPluginsRealtime(plugins, false);

    nodePlayer->prepareToPlay(sampleRate, blockSize);
    te::Renderer::RenderTask::flushAllPlugins(plugins, sampleRate, blockSize);

    const auto graphNodes = tracktion::graph::getNodes(*nodePlayer->getNode(),
                                                       tracktion::graph::VertexOrdering::postordering);

    const te::TimeDuration blockDuration = te::TimeDuration::fromSamples(blockSize, sampleRate);
    const int numWarmupBlocks = juce::jmin(8, static_cast<int>(sampleRate / blockSize / 4 + 1));
    int precount = numWarmupBlocks;
    te::TimePosition streamTime = range.getStart() - blockDuration * precount;

    playHead->stop();
    playHead->setPosition(te::toSamples(range.getStart(), sampleRate));

    juce::int64 samplesRemaining = te::toSamples(range.getLength(), sampleRate) + latencyToDrop;
    juce::AudioBuffer<float> renderBuffer(graphChans, blockSize + 64);
    juce::AudioBuffer<float> outputViewBuffer;
    te::MidiMessageArray midiBuffer;
    std::atomic<double> currentTempoBpm { edit.tempoSequence.getTempoAt(range.getStart()).getBpm() };

    auto shouldAbort = [cancelFlag, &abortPredicate]() {
        if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire))
            return true;
        if (abortPredicate && abortPredicate())
            return true;
        if (te::isCurrentThreadSupplyingExitStatus() && te::shouldCurrentThreadExit())
            return true;
        if (auto* t = juce::Thread::getCurrentThread())
            return t->threadShouldExit();
        return false;
    };

    bool completed = true;
    bool syncStarted = false;
    while (precount > 0 || samplesRemaining > 0) {
        if (shouldAbort()) {
            completed = false;
            break;
        }

        if (precount > numWarmupBlocks / 2)
            playHead->setPosition(te::toSamples(streamTime, sampleRate));
        else if (precount == numWarmupBlocks / 2)
            playHead->playSyncedToRange({ te::toSamples(streamTime, sampleRate), std::numeric_limits<int64_t>::max() });

        if (precount == 0) {
            if (! syncStarted) {
                syncStarted = true;
                streamTime = range.getStart();
                playHead->playSyncedToRange(te::toSamples(te::TimeRange(streamTime, te::Edit::getMaximumLength()), sampleRate));
                playHeadState->update(te::toSamples(te::TimeRange(streamTime, streamTime + blockDuration), sampleRate));
            }
        }

        const auto refRange = juce::Range<int64_t>::withStartAndLength(
            te::toSamples(streamTime, sampleRate), blockSize);
        edit.updateModifierTimers(streamTime, blockSize);

        auto leafNodesReady = [&graphNodes, refRange]() {
            for (auto* n : graphNodes) {
                n->prepareForNextBlock(refRange);
                if (n->getDirectInputNodes().empty() && ! n->isReadyToProcess())
                    return false;
            }
            return true;
        };
        int leafRetries = 0;
        while (! leafNodesReady()) {
            if (++leafRetries > 200 || shouldAbort()) {
                completed = false;
                break;
            }
            juce::Thread::sleep(5);
        }
        if (! completed)
            break;

        const auto numFrames = static_cast<choc::buffer::FrameCount>(blockSize);
        renderBuffer.clear(0, blockSize);
        midiBuffer.clear();

        auto destView = choc::buffer::createChannelArrayView(renderBuffer.getArrayOfWritePointers(),
                                                             static_cast<choc::buffer::ChannelCount>(graphChans),
                                                             numFrames);
        nodePlayer->process({ numFrames, refRange, { destView, midiBuffer } });

        if (precount <= 0) {
            int nDone = static_cast<int>(juce::jmin(samplesRemaining, static_cast<juce::int64>(blockSize)));
            samplesRemaining -= nDone;

            int offset = 0;
            if (latencyToDrop > 0) {
                const int dropped = std::min(latencyToDrop, nDone);
                latencyToDrop -= dropped;
                nDone -= dropped;
                offset = dropped;
            }

            if (nDone > 0) {
                if (offset == 0 && outputChans == graphChans) {
                    onBlock(renderBuffer, nDone);
                } else {
                    float* ptrs[2] {};
                    for (int ch = 0; ch < outputChans; ++ch)
                        ptrs[ch] = renderBuffer.getWritePointer(ch, offset);
                    outputViewBuffer.setDataToReferTo(ptrs, outputChans, nDone);
                    onBlock(outputViewBuffer, nDone);
                }
            }
        }

        streamTime = streamTime + blockDuration;
        if (precount > 0)
            --precount;
    }

    playHead->stop();
    te::Renderer::RenderTask::setAllPluginsRealtime(plugins, true);
    runBlockingOnMessageThread([&]() { nodePlayer.reset(); });
    return completed;
}

bool renderTrackToFile(te::Edit& edit,
                       const juce::Array<te::Track*>& tracks,
                       bool useMasterPlugins,
                       const te::TimeRange& range,
                       const juce::File& dest,
                       const std::function<bool()>& shouldAbort = {})
{
    // A clip whose source file disappeared cannot render; fail before Tracktion's node
    // graph waits forever for it.
    for (auto* track : tracks)
        if (auto* clipTrack = dynamic_cast<te::ClipTrack*>(track))
            for (auto* clip : clipTrack->getClips())
                if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip))
                    if (! wave->getOriginalFile().existsAsFile()
                        && ! wave->getAudioFile().getFile().existsAsFile()) {
                        dest.deleteFile();
                        return false;
                    }

    // Analysis can run on a worker, so the render status is taken through the message thread helper.
    const MessageThreadRenderStatus scopedRender(edit);
    if (!scopedRender.isHeld())
        return false;

    te::Renderer::Parameters params(edit);
    params.destFile = dest;
    params.audioFormat = edit.engine.getAudioFileFormatManager().getWavFormat();
    params.bitDepth = 32; // float, so that a peak over 0 dB is measured and not cut
    params.sampleRateForAudio = 48000.0;
    params.blockSizeForAudio = 512;
    params.time = range;
    params.tracksToDo = te::toBitSet(tracks);
    params.usePlugins = true;
    params.useMasterPlugins = useMasterPlugins;
    params.canRenderInMono = false;
    params.checkNodesForAudio = false;

    // Per-track analysis still needs the sidechain sources and key buses that feed it.
    juce::Array<te::EditItemID> stemIds;

    for (auto* track : tracks)
        if (track != nullptr)
            stemIds.add(track->itemID);

    const auto sourceIds = te::findStemSourceTracks(edit, stemIds);

    if (! sourceIds.isEmpty()) {
        auto withSources = tracks;

        for (const auto& id : sourceIds)
            if (auto* source = te::findTrackForID(edit, id))
                withSources.addIfNotAlreadyThere(source);

        params.tracksToDo = te::toBitSet(withSources);
        params.tracksToProcessWhileMuted = sourceIds;
    }

    dest.deleteFile();
    const AudioSession::ScopedOfflineRenderGuard singleThreadRender;

    bool cancelled = false;
    juce::String taskError;
    try {
        auto task = std::make_unique<te::Renderer::RenderTask>("Kantus measure", params, nullptr, nullptr);
        task->setCancellationCheck([&shouldAbort] { return shouldAbort && shouldAbort(); });

        constexpr double kNoProgressTimeoutMs = 5000.0;
        float lastProgress = task->getCurrentTaskProgress();
        double lastProgressMs = juce::Time::getMillisecondCounterHiRes();

        while (task->runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
            if ((shouldAbort && shouldAbort())
                || (te::isCurrentThreadSupplyingExitStatus() && te::shouldCurrentThreadExit())) {
                task->signalJobShouldExit();
                cancelled = true;
                break;
            }

            const double now = juce::Time::getMillisecondCounterHiRes();
            const float progress = task->getCurrentTaskProgress();
            if (progress > lastProgress + 1.0e-5f) {
                lastProgress = progress;
                lastProgressMs = now;
            } else if (now - lastProgressMs > kNoProgressTimeoutMs) {
                task->signalJobShouldExit();
                cancelled = true;
                taskError = "Render stopped because it made no progress.";
                break;
            } else {
                juce::Thread::sleep(1);
            }
        }

        if (task->errorMessage.isNotEmpty())
            taskError = task->errorMessage;

        MessageThreadRenderStatus::orphanRenderTask(std::move(task));
    } catch (const std::exception&) {
        // The message thread could not be reached because this worker is being asked to exit.
        cancelled = true;
    }

    if (cancelled || taskError.isNotEmpty() || ! dest.existsAsFile() || dest.getSize() <= 0) {
        dest.deleteFile();
        return false;
    }

    return true;
}

} // namespace

MeasurementReport measureEdit(te::Edit& edit,
                              std::optional<te::TimeRange> range,
                              bool includeTracks,
                              const std::function<void(float)>& progress,
                              const juce::StringArray* trackIds,
                              const std::atomic<bool>* cancelFlag)
{
    MeasurementReport report;
    report.source = "project";
    report.rangeDescription = "whole song";

    auto renderRange = range;
    if (!renderRange.has_value() || renderRange->getLength() <= te::TimeDuration::fromSeconds(0.0)) {
        if (edit.getLength() > te::TimeDuration::fromSeconds(0.0)) {
            renderRange = te::TimeRange(te::TimePosition::fromSeconds(0.0), edit.getLength());
        } else {
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(16.0));
            renderRange = te::TimeRange(te::TimePosition::fromSeconds(0.0), end);
        }
    }

    report.durationSeconds = renderRange->getLength().inSeconds();
    if (range.has_value())
        report.rangeDescription = "custom range";

    const auto allTracks = te::getAllTracks(edit);
    if (allTracks.isEmpty() || (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire)))
        return report;

    const MessageThreadRenderStatus scopedRender(edit);
    if (!scopedRender.isHeld())
        return report;

    report.master.id = "master";
    report.master.name = "Master";

    constexpr double kMeasureSampleRate = 48000.0;
    {
        SignalAnalyzer analyzer(kMeasureSampleRate, 2);
        juce::int64 sampleCount = 0;
        if (renderTrackInMemory(edit, allTracks, true, *renderRange,
                                [&](const juce::AudioBuffer<float>& block, int numSamples) {
                                    analyzer.processBlock(block.getArrayOfReadPointers(),
                                                          block.getNumChannels(),
                                                          numSamples);
                                    sampleCount += numSamples;
                                },
                                kMeasureSampleRate, 512, cancelFlag, false)) {
            report.master.metrics = analyzer.finish();
            report.sampleRate = kMeasureSampleRate;
            report.numChannels = 2;
            report.durationSeconds = static_cast<double>(sampleCount) / kMeasureSampleRate;
        }
    }

    if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire))
        return report;

    if (progress)
        progress(0.35f);

    if (includeTracks) {
        const auto audioTracks = te::getAudioTracks(edit);
        int index = 0;
        for (auto* track : audioTracks) {
            if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire))
                break;

            const bool inMidiStack = track != nullptr
                                     && TrackStacks::findMidiSummingStackForTrack(*track) != nullptr;
            if (track == nullptr || (track->getClips().isEmpty() && ! inMidiStack)) {
                ++index;
                continue;
            }

            if (trackIds != nullptr && ! trackIds->isEmpty()
                && ! trackIds->contains(track->itemID.toString())) {
                ++index;
                continue;
            }

            BusMeasurement bus;
            bus.id = track->itemID.toString();
            bus.name = track->getName();

            SignalAnalyzer analyzer(kMeasureSampleRate, 2);
            if (renderTrackInMemory(edit, { track }, false, *renderRange,
                                    [&](const juce::AudioBuffer<float>& block, int numSamples) {
                                        analyzer.processBlock(block.getArrayOfReadPointers(),
                                                              block.getNumChannels(),
                                                              numSamples);
                                    },
                                    kMeasureSampleRate, 512, cancelFlag, false)) {
                bus.metrics = analyzer.finish();
            }

            report.tracks.push_back(bus);
            ++index;

            if (progress)
                progress(0.35f + 0.6f * static_cast<float>(index)
                                      / static_cast<float>(juce::jmax(1, audioTracks.size())));
        }
    }

    if (progress)
        progress(1.0f);

    return report;
}

bool renderRangeToCallback(te::Edit& edit,
                           const juce::Array<te::Track*>& tracks,
                           bool useMasterPlugins,
                           te::TimeRange range,
                           const std::function<void(const juce::AudioBuffer<float>&, int numSamples)>& onBlock,
                           double sampleRate,
                           int blockSize,
                           const std::atomic<bool>* cancelFlag,
                           const std::function<bool()>& shouldAbort,
                           bool withoutMastering)
{
    return renderTrackInMemory(edit, tracks, useMasterPlugins, range, onBlock, sampleRate, blockSize,
                               cancelFlag, true, shouldAbort, withoutMastering);
}

bool runOnMessageThread(std::function<void()> work, const std::atomic<bool>* cancelFlag)
{
    return runBlockingOnMessageThread(std::move(work), cancelFlag);
}

bool renderRangeToWav(te::Edit& edit,
                      const juce::Array<te::Track*>& tracks,
                      bool useMasterPlugins,
                      te::TimeRange range,
                      const juce::File& dest,
                      const std::function<bool()>& shouldAbort)
{
    if (tracks.isEmpty() || dest == juce::File()) {
        dest.deleteFile();
        return false;
    }

    if (range.getLength() <= te::TimeDuration::fromSeconds(0.0))
        return false;

    return renderTrackToFile(edit, tracks, useMasterPlugins, range, dest, shouldAbort);
}

juce::var CheckResult::toVar() const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("check", id);
    obj->setProperty("status", pass ? "pass" : "fail");
    obj->setProperty("severity", severity);
    obj->setProperty("message", message);
    return juce::var(obj);
}

namespace {

std::vector<juce::String> defaultCheckIds()
{
    return { "mix.clipping", "mix.true-peak", "mix.loudness", "mix.mono", "mix.dc" };
}

std::vector<juce::String> allCheckIds()
{
    std::vector<juce::String> ids;
    for (const auto& entry : listChecks())
        ids.push_back(entry.first);
    return ids;
}

} // namespace

std::vector<std::pair<juce::String, juce::String>> listChecks()
{
    return {
        { "mix.clipping", "No sample at or above full scale" },
        { "mix.true-peak", "True peak at or below the ceiling" },
        { "mix.loudness", "Integrated loudness within tolerance of the target" },
        { "mix.mono", "Correlation not negative and mono fold-down loss above the floor" },
        { "mix.dc", "DC offset below the threshold" },
        { "mix.phase", "Stereo correlation is not negative" },
        { "mix.sub-correlation", "Low band stays mono compatible" }
    };
}

std::vector<CheckResult> evaluate(const MeasurementReport& report,
                                  const std::vector<juce::String>& checkIds,
                                  const CheckOptions& options)
{
    const auto ids = checkIds.empty() ? defaultCheckIds() : checkIds;
    std::vector<CheckResult> results;

    const auto& master = report.master.metrics;

    for (const auto& id : ids) {
        CheckResult result;
        result.id = id;

        if (id == "mix.clipping") {
            result.pass = master.clippedSamples == 0;
            result.message = result.pass
                                 ? "No clipped samples"
                                 : juce::String(static_cast<juce::int64>(master.clippedSamples))
                                       + " samples at or above full scale";
        } else if (id == "mix.true-peak") {
            result.pass = master.truePeakDb <= options.truePeakCeilingDb + 0.01;
            result.message = "True peak " + dbText(master.truePeakDb) + " dBTP, ceiling "
                             + dbText(options.truePeakCeilingDb) + " dBTP";
        } else if (id == "mix.loudness") {
            if (!options.loudnessTargetLufs.has_value()) {
                result.pass = true;
                result.severity = "advisory";
                result.message = "Integrated " + dbText(master.integratedLufs) + " LUFS, no target set";
            } else {
                const double delta = std::abs(master.integratedLufs - *options.loudnessTargetLufs);
                result.pass = delta <= options.loudnessToleranceLu;
                result.message = "Integrated " + dbText(master.integratedLufs) + " LUFS, target "
                                 + dbText(*options.loudnessTargetLufs) + " LUFS, delta "
                                 + juce::String(delta, 1) + " LU";
            }
        } else if (id == "mix.mono") {
            const bool silent = master.integratedLufs <= -99.0 || master.truePeakDb <= -99.0;

            if (silent) {
                result.pass = true;
                result.severity = "advisory";
                result.message = "Skipped: the measured material is silent";
            } else {
                const bool corrOk = master.correlation >= options.minimumCorrelation - 0.001;
                const bool lossOk = master.monoLossDb >= options.minimumMonoLossDb;
                result.pass = corrOk && lossOk;
                result.message = "Correlation " + juce::String(master.correlation, 2)
                                 + ", mono loss " + dbText(master.monoLossDb) + " dB";
            }
        } else if (id == "mix.dc") {
            result.pass = std::abs(master.dcOffset) <= options.maximumDcOffset;
            result.message = "DC offset " + juce::String(master.dcOffset, 6);
        } else if (id == "mix.phase") {
            result.pass = master.correlation >= 0.0;
            result.message = "Correlation " + juce::String(master.correlation, 2);
        } else if (id == "mix.sub-correlation") {
            result.pass = master.lowBandCorrelation >= options.minimumCorrelation - 0.001;
            result.message = "Low band correlation "
                             + juce::String(master.lowBandCorrelation, 2);
        } else {
            result.pass = false;
            result.severity = "error";
            result.message = "Unknown check id";
        }

        if (!result.pass && result.severity == "error")
            result.message << " (fail)";

        results.push_back(result);
    }

    juce::ignoreUnused(allCheckIds);
    return results;
}

juce::String formatChecksAsJsonLines(const std::vector<CheckResult>& results)
{
    juce::String output;
    for (const auto& result : results)
        output << juce::JSON::toString(result.toVar(), true) << "\n";
    return output;
}

juce::String formatChecksSummary(const std::vector<CheckResult>& results)
{
    int passed = 0;
    int failed = 0;
    for (const auto& result : results)
        (result.pass ? passed : failed)++;

    juce::String text;
    text << "Checks: " << juce::String(passed) << " passed, " << juce::String(failed) << " failed";
    for (const auto& result : results)
        text << "\n  [" << (result.pass ? "PASS" : "FAIL") << "] " << result.id << ": "
             << result.message;
    return text;
}

} // namespace kantus::analysis
