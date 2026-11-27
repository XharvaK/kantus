#include "engine/AudioAnalysis.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/RenderThreading.h"
#include "engine/TrackStacks.h"

#include <ebur128.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <limits>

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

        fft = std::make_unique<juce::dsp::FFT>(kSpectrumFftOrder);
        fftBuffer.assign(static_cast<size_t>(kSpectrumFftSize) * 2, 0.0f);
        window.resize(static_cast<size_t>(kSpectrumFftSize));
        for (int i = 0; i < kSpectrumFftSize; ++i)
            window[static_cast<size_t>(i)] = 0.5f - 0.5f * std::cos(
                juce::MathConstants<float>::twoPi * static_cast<float>(i)
                / static_cast<float>(kSpectrumFftSize - 1));

        bandPower.fill(0.0);
        bandEdges = makeBandEdges();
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
        const double binHz = sampleRate / static_cast<double>(kSpectrumFftSize);
        const double normalisation = 16.0 / (static_cast<double>(kSpectrumFftSize)
                                             * static_cast<double>(kSpectrumFftSize));

        for (int i = 1; i < kSpectrumFftSize / 2; ++i) {
            const double hz = binHz * static_cast<double>(i);
            const double magnitude = fftBuffer[static_cast<size_t>(i)];
            const double power = magnitude * magnitude * normalisation;
            if (power <= 0.0)
                continue;

            for (int band = 0; band < kNumSpectrumBands; ++band) {
                const auto [lo, hi] = bandEdges[static_cast<size_t>(band)];
                if (hz >= lo && hz < hi) {
                    bandPower[static_cast<size_t>(band)] += power;
                    break;
                }
                if (band == kNumSpectrumBands - 1 && hz >= hi)
                    bandPower[static_cast<size_t>(band)] += power;
            }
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
    double sumMono = 0.0;
    juce::int64 clipped = 0;
    double maxMomentary = kSilenceDb;
    double maxShortTerm = kSilenceDb;

    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> fftBuffer;
    std::vector<float> window;
    std::array<std::pair<double, double>, kNumSpectrumBands> bandEdges {};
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

    const int usedChannels = juce::jmax(1, numChannelsIn);
    const int interleavedChannels = juce::jmax(usedChannels, impl->channels);
    const int channelsToCopy = juce::jmin(usedChannels, impl->channels);

    if (static_cast<int>(impl->interleaved.size()) < interleavedChannels * numSamples)
        impl->interleaved.resize(static_cast<size_t>(interleavedChannels) * static_cast<size_t>(numSamples), 0.0f);

    for (int ch = 0; ch < interleavedChannels; ++ch) {
        const bool hasSource = ch < channelsToCopy && ch < numChannelsIn && channels[ch] != nullptr;
        const float* src = hasSource ? channels[ch] : nullptr;
        for (int i = 0; i < numSamples; ++i)
            impl->interleaved[static_cast<size_t>(i) * static_cast<size_t>(interleavedChannels)
                              + static_cast<size_t>(ch)] = src != nullptr ? src[i] : 0.0f;
    }

    for (int ch = 0; ch < usedChannels; ++ch) {
        const float* src = (ch < numChannelsIn) ? channels[ch] : nullptr;
        if (src == nullptr)
            continue;
        for (int i = 0; i < numSamples; ++i) {
            const double sample = static_cast<double>(src[i]);
            impl->peak = juce::jmax(impl->peak, std::abs(sample));
            impl->sumSquares += sample * sample;
            impl->sumMono += sample;
            if (std::abs(sample) >= 0.9999)
                ++impl->clipped;
        }
    }

    if (usedChannels > 1 && channels[0] != nullptr && channels[1] != nullptr) {
        const float* left = channels[0];
        const float* right = channels[1];
        const double lowAlpha = 1.0 - std::exp(-2.0 * juce::MathConstants<double>::pi
                                               * 150.0 / impl->sampleRate);
        for (int i = 0; i < numSamples; ++i) {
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
                                 static_cast<size_t>(numSamples));
    }

    if (impl->monoState != nullptr) {
        if (static_cast<int>(impl->monoScratch.size()) < numSamples)
            impl->monoScratch.resize(static_cast<size_t>(numSamples), 0.0f);
        for (int i = 0; i < numSamples; ++i) {
            const float l = channels[0] != nullptr ? channels[0][i] : 0.0f;
            const float r = usedChannels > 1 && channels[1] != nullptr ? channels[1][i] : l;
            impl->monoScratch[static_cast<size_t>(i)] = 0.5f * (l + r);
        }
        ebur128_add_frames_float(impl->monoState, impl->monoScratch.data(),
                                 static_cast<size_t>(numSamples));
    }

    if (impl->monoScratch.size() < static_cast<size_t>(numSamples))
        impl->monoScratch.resize(static_cast<size_t>(numSamples), 0.0f);
    for (int i = 0; i < numSamples; ++i) {
        const float l = channels[0] != nullptr ? channels[0][i] : 0.0f;
        const float r = usedChannels > 1 && channels[1] != nullptr ? channels[1][i] : l;
        impl->monoScratch[static_cast<size_t>(i)] = 0.5f * (l + r);
    }
    impl->processSpectrum(impl->monoScratch.data(), numSamples);

    impl->frames += numSamples;
    samplesProcessed += numSamples;

    const double seconds = static_cast<double>(impl->frames) / impl->sampleRate;
    if (impl->stereoState != nullptr) {
        if (seconds >= 0.4) {
            double momentary = kSilenceDb;
            if (ebur128_loudness_momentary(impl->stereoState, &momentary) == EBUR128_SUCCESS
                && momentary > kMinMomentaryPollDb)
                impl->maxMomentary = juce::jmax(impl->maxMomentary, momentary);
        }
        if (seconds >= 3.0) {
            double shortTerm = kSilenceDb;
            if (ebur128_loudness_shortterm(impl->stereoState, &shortTerm) == EBUR128_SUCCESS
                && shortTerm > kMinMomentaryPollDb)
                impl->maxShortTerm = juce::jmax(impl->maxShortTerm, shortTerm);
        }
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
        analyzer.processBlock(buffer);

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

bool renderTrackToFile(te::Edit& edit,
                       const juce::Array<te::Track*>& tracks,
                       bool useMasterPlugins,
                       const te::TimeRange& range,
                       const juce::File& dest)
{
    // Analysis can run on a worker, so the render status is taken through the message thread helper.
    const MessageThreadRenderStatus scopedRender(edit);
    if (!scopedRender.isHeld())
        return false;

    te::Renderer::Parameters params(edit);
    params.destFile = dest;
    params.audioFormat = edit.engine.getAudioFileFormatManager().getWavFormat();
    params.bitDepth = 24;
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

    try {
        te::Renderer::RenderTask task("Kantus measure", params, nullptr, nullptr);
        while (task.runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
        }

        return dest.existsAsFile() && dest.getSize() > 0 && task.errorMessage.isEmpty();
    } catch (const std::exception&) {
        // The message thread could not be reached because this worker is being asked to exit.
        dest.deleteFile();
        return false;
    }
}

} // namespace

MeasurementReport measureEdit(te::Edit& edit,
                              std::optional<te::TimeRange> range,
                              bool includeTracks,
                              const std::function<void(float)>& progress,
                              const juce::StringArray* trackIds)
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

    const auto tempRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("KantusMeasure_" + juce::String(juce::Time::currentTimeMillis()));
    tempRoot.createDirectory();
    const auto cleanup = [&tempRoot] { tempRoot.deleteRecursively(); };

    const auto allTracks = te::getAllTracks(edit);
    if (allTracks.isEmpty()) {
        cleanup();
        return report;
    }

    report.master.id = "master";
    report.master.name = "Master";

    const auto masterFile = tempRoot.getChildFile("master.wav");
    if (renderTrackToFile(edit, allTracks, true, *renderRange, masterFile)) {
        auto measurement = measureFile(masterFile);
        if (measurement.ok) {
            report.master.metrics = measurement.metrics;
            report.sampleRate = measurement.sampleRate;
            report.numChannels = measurement.numChannels;
            report.durationSeconds = measurement.durationSeconds;
        }
    }

    if (progress)
        progress(0.35f);

    if (includeTracks) {
        const auto audioTracks = te::getAudioTracks(edit);
        int index = 0;
        for (auto* track : audioTracks) {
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

            const auto trackFile = tempRoot.getChildFile("track_" + juce::String(index) + ".wav");
            if (renderTrackToFile(edit, { track }, false, *renderRange, trackFile)) {
                auto measurement = measureFile(trackFile);
                if (measurement.ok)
                    bus.metrics = measurement.metrics;
            }

            report.tracks.push_back(bus);
            ++index;

            if (progress)
                progress(0.35f + 0.6f * static_cast<float>(index)
                                      / static_cast<float>(juce::jmax(1, audioTracks.size())));
        }
    }

    cleanup();

    if (progress)
        progress(1.0f);

    return report;
}

bool renderRangeToWav(te::Edit& edit,
                      const juce::Array<te::Track*>& tracks,
                      bool useMasterPlugins,
                      te::TimeRange range,
                      const juce::File& dest)
{
    if (tracks.isEmpty() || dest == juce::File()) {
        dest.deleteFile();
        return false;
    }

    if (range.getLength() <= te::TimeDuration::fromSeconds(0.0))
        return false;

    return renderTrackToFile(edit, tracks, useMasterPlugins, range, dest);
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
