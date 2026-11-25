#include "dsp/ChannelEqProcessor.h"

#include "engine/Profiling.h"
#include "tests/RtAllocationProbe.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace kantus {

namespace {

constexpr float kMinFreqHz = 20.0f;
constexpr float kMaxFreqHz = 20000.0f;
constexpr float kMinGainDb = -24.0f;
constexpr float kMaxGainDb = 24.0f;
constexpr float kMinQ = 0.1f;
constexpr float kMaxQ = 18.0f;
constexpr float kSpectrumFloorDb = -100.0f;
constexpr float kSpectrumCeilingDb = 6.0f;

const std::array<juce::Identifier, ChannelEqPlugin::numBands> kBandEnabledIds = {
    juce::Identifier("b0_en"), juce::Identifier("b1_en"), juce::Identifier("b2_en"), juce::Identifier("b3_en"),
    juce::Identifier("b4_en"), juce::Identifier("b5_en"), juce::Identifier("b6_en"), juce::Identifier("b7_en")
};

const std::array<juce::Identifier, ChannelEqPlugin::numBands> kBandTypeIds = {
    juce::Identifier("b0_type"), juce::Identifier("b1_type"), juce::Identifier("b2_type"), juce::Identifier("b3_type"),
    juce::Identifier("b4_type"), juce::Identifier("b5_type"), juce::Identifier("b6_type"), juce::Identifier("b7_type")
};

const std::array<juce::Identifier, ChannelEqPlugin::numBands> kBandFreqIds = {
    juce::Identifier("b0_freq"), juce::Identifier("b1_freq"), juce::Identifier("b2_freq"), juce::Identifier("b3_freq"),
    juce::Identifier("b4_freq"), juce::Identifier("b5_freq"), juce::Identifier("b6_freq"), juce::Identifier("b7_freq")
};

const std::array<juce::Identifier, ChannelEqPlugin::numBands> kBandGainIds = {
    juce::Identifier("b0_gain"), juce::Identifier("b1_gain"), juce::Identifier("b2_gain"), juce::Identifier("b3_gain"),
    juce::Identifier("b4_gain"), juce::Identifier("b5_gain"), juce::Identifier("b6_gain"), juce::Identifier("b7_gain")
};

const std::array<juce::Identifier, ChannelEqPlugin::numBands> kBandQIds = {
    juce::Identifier("b0_q"), juce::Identifier("b1_q"), juce::Identifier("b2_q"), juce::Identifier("b3_q"),
    juce::Identifier("b4_q"), juce::Identifier("b5_q"), juce::Identifier("b6_q"), juce::Identifier("b7_q")
};

bool canMutateValueTreeSafely() noexcept
{
    auto* mm = juce::MessageManager::getInstanceWithoutCreating();
    return mm == nullptr || mm->isThisTheMessageThread();
}

double evaluateBiquadMagnitudeSq(const std::array<float, 6>& c, double freqHz, double sr) noexcept
{
    if (sr <= 0.0 || freqHz <= 0.0)
        return 1.0;

    const double b0 = static_cast<double>(c[0]);
    const double b1 = static_cast<double>(c[1]);
    const double b2 = static_cast<double>(c[2]);
    const double a0 = static_cast<double>(c[3]);
    const double a1 = static_cast<double>(c[4]);
    const double a2 = static_cast<double>(c[5]);

    const double omega = 2.0 * std::numbers::pi * (freqHz / sr);
    const double cos1 = std::cos(omega);
    const double sin1 = std::sin(omega);
    const double cos2 = std::cos(2.0 * omega);
    const double sin2 = std::sin(2.0 * omega);

    const double numRe = b0 + b1 * cos1 + b2 * cos2;
    const double numIm = -(b1 * sin1 + b2 * sin2);
    const double denRe = a0 + a1 * cos1 + a2 * cos2;
    const double denIm = -(a1 * sin1 + a2 * sin2);

    const double numSq = numRe * numRe + numIm * numIm;
    const double denSq = denRe * denRe + denIm * denIm;

    if (denSq <= 1e-24 || !std::isfinite(numSq) || !std::isfinite(denSq))
        return 1.0;

    return numSq / denSq;
}

} // namespace

const char* ChannelEqPlugin::xmlTypeName = "kantusChannelEq";

ChannelEqPlugin::Band ChannelEqPlugin::makeDefaultBand(int index) noexcept
{
    // Flat initial response (0 dB across 20 Hz..20 kHz) with Logic-style 8-band spacing.
    switch (index) {
        case 0: return { false, LowCut, 80.0f, 0.0f, 0.7071f };
        case 1: return { true, LowShelf, 100.0f, 0.0f, 0.7071f };
        case 2: return { true, Peak, 250.0f, 0.0f, 1.0f };
        case 3: return { true, Peak, 600.0f, 0.0f, 1.0f };
        case 4: return { true, Peak, 1500.0f, 0.0f, 1.0f };
        case 5: return { true, Peak, 3500.0f, 0.0f, 1.0f };
        case 6: return { true, HighShelf, 8000.0f, 0.0f, 0.7071f };
        case 7: return { false, HighCut, 18000.0f, 0.0f, 0.7071f };
        default: return {};
    }
}

ChannelEqPlugin::Band ChannelEqPlugin::sanitizeBand(const Band& band) noexcept
{
    Band clean;
    clean.enabled = band.enabled;
    clean.type = std::clamp(band.type, static_cast<int>(Peak), static_cast<int>(HighShelf));
    clean.freqHz = std::clamp(std::isfinite(band.freqHz) ? band.freqHz : 1000.0f, kMinFreqHz, kMaxFreqHz);
    clean.gainDb = std::clamp(std::isfinite(band.gainDb) ? band.gainDb : 0.0f, kMinGainDb, kMaxGainDb);
    clean.q = std::clamp(std::isfinite(band.q) ? band.q : 1.0f, kMinQ, kMaxQ);
    return clean;
}

std::array<float, 6> ChannelEqPlugin::computeCoefficients(const Band& band, double sr) noexcept
{
    const double safeSr = (std::isfinite(sr) && sr >= 8000.0) ? sr : 48000.0;
    const float maxSafeFreq = static_cast<float>(safeSr * 0.49);
    const float freq = std::clamp(band.freqHz, kMinFreqHz, std::min(kMaxFreqHz, maxSafeFreq));
    const float q = std::clamp(band.q, kMinQ, kMaxQ);
    const float gainFactor = juce::Decibels::decibelsToGain(std::clamp(band.gainDb, kMinGainDb, kMaxGainDb));

    switch (band.type) {
        case LowCut:
            return juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(safeSr, freq, q);
        case HighCut:
            return juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(safeSr, freq, q);
        case LowShelf:
            return juce::dsp::IIR::ArrayCoefficients<float>::makeLowShelf(safeSr, freq, q, gainFactor);
        case HighShelf:
            return juce::dsp::IIR::ArrayCoefficients<float>::makeHighShelf(safeSr, freq, q, gainFactor);
        case Peak:
        default:
            return juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter(safeSr, freq, q, gainFactor);
    }
}

ChannelEqPlugin::ChannelEqPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    // Precompute Hann window for lock-free FFT spectrum readout.
    for (int i = 0; i < kFftSize; ++i) {
        const double phase = (2.0 * std::numbers::pi * static_cast<double>(i)) / static_cast<double>(kFftSize - 1);
        hannWindow[static_cast<size_t>(i)] = static_cast<float>(0.5 * (1.0 - std::cos(phase)));
    }

    // Pre-allocate order-2 biquad Coefficients buffers (capacity >= 8) so audio-thread updates never allocate.
    for (int ch = 0; ch < maxChannels; ++ch) {
        for (int b = 0; b < numBands; ++b) {
            filters[static_cast<size_t>(ch)][static_cast<size_t>(b)].coefficients =
                new juce::dsp::IIR::Coefficients<float>(1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
            filters[static_cast<size_t>(ch)][static_cast<size_t>(b)].reset();
        }
    }

    clearSpectrumBuffer();

    // Seed defaults, then overlay any persisted ValueTree properties.
    for (int b = 0; b < numBands; ++b) {
        const Band def = makeDefaultBand(b);
        storeBandAtomic(b, def);
        appliedRevisions[static_cast<size_t>(b)] = 0;
        appliedEnabled[static_cast<size_t>(b)] = def.enabled;
    }

    loadBandsFromValueTree(state);

    if (info.isNewPlugin && canMutateValueTreeSafely()) {
        updatingValueTree = true;
        for (int b = 0; b < numBands; ++b)
            writeBandToValueTree(b, getBand(b), nullptr);
        updatingValueTree = false;
    }
}

ChannelEqPlugin::~ChannelEqPlugin()
{
    notifyListenersOfDeletion();
}

void ChannelEqPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    activeSampleRate.store(audioSampleRate, std::memory_order_relaxed);

    const juce::dsp::ProcessSpec spec {
        audioSampleRate,
        static_cast<juce::uint32>(std::max(1, info.blockSizeSamples)),
        1u
    };

    for (int b = 0; b < numBands; ++b) {
        const auto idx = static_cast<size_t>(b);
        const Band band = getBand(b);
        const auto coeffs = computeCoefficients(band, audioSampleRate);
        appliedRevisions[idx] = atomicBands[idx].revision.load(std::memory_order_acquire);
        appliedEnabled[idx] = band.enabled;

        for (int ch = 0; ch < maxChannels; ++ch) {
            auto& filter = filters[static_cast<size_t>(ch)][idx];
            *filter.coefficients = coeffs;
            filter.prepare(spec);
            filter.reset();
        }
    }

    clearSpectrumBuffer();
}

void ChannelEqPlugin::deinitialise()
{
    reset();
}

void ChannelEqPlugin::reset()
{
    for (int ch = 0; ch < maxChannels; ++ch) {
        for (int b = 0; b < numBands; ++b)
            filters[static_cast<size_t>(ch)][static_cast<size_t>(b)].reset();
    }

    clearSpectrumBuffer();
}

void ChannelEqPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    KANTUS_ZONE("Channel EQ applyToBuffer");
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    if (!isEnabled())
        return;

    juce::ScopedNoDenormals noDenormals;

    auto& buffer = *fc.destBuffer;
    const int numChannels = std::min(buffer.getNumChannels(), maxChannels);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    // Sanitize incoming audio against NaN/Inf before filtering.
    for (int ch = 0; ch < numChannels; ++ch) {
        float* ptr = buffer.getWritePointer(ch, startSample);
        for (int i = 0; i < numSamples; ++i) {
            if (!std::isfinite(ptr[i]))
                ptr[i] = 0.0f;
        }
    }

    // Lock-free, zero-allocation coefficient sync and biquad filtering per band.
    for (int b = 0; b < numBands; ++b) {
        const auto idx = static_cast<size_t>(b);
        const auto& ab = atomicBands[idx];
        const std::uint32_t rev = ab.revision.load(std::memory_order_acquire);

        if (rev != appliedRevisions[idx]) {
            Band updated;
            updated.enabled = ab.enabled.load(std::memory_order_relaxed);
            updated.type = ab.type.load(std::memory_order_relaxed);
            updated.freqHz = ab.freqHz.load(std::memory_order_relaxed);
            updated.gainDb = ab.gainDb.load(std::memory_order_relaxed);
            updated.q = ab.q.load(std::memory_order_relaxed);

            const auto coeffs = computeCoefficients(updated, audioSampleRate);
            const bool justEnabled = updated.enabled && !appliedEnabled[idx];

            for (int ch = 0; ch < maxChannels; ++ch) {
                auto& filter = filters[static_cast<size_t>(ch)][idx];
                *filter.coefficients = coeffs;
                if (justEnabled)
                    filter.reset();
            }

            appliedEnabled[idx] = updated.enabled;
            appliedRevisions[idx] = rev;
        }

        if (!appliedEnabled[idx])
            continue;

        for (int ch = 0; ch < numChannels; ++ch) {
            float* chanPtr = buffer.getWritePointer(ch, startSample);
            juce::dsp::AudioBlock<float> monoBlock(&chanPtr, 1u, static_cast<size_t>(numSamples));
            juce::dsp::ProcessContextReplacing<float> context(monoBlock);

            auto& filter = filters[static_cast<size_t>(ch)][idx];
            filter.process(context);
            filter.snapToZero();

            // Guard against any numerical blow-up.
            bool hadNonFinite = false;
            for (int i = 0; i < numSamples; ++i) {
                if (!std::isfinite(chanPtr[i])) {
                    chanPtr[i] = 0.0f;
                    hadNonFinite = true;
                }
            }
            if (hadNonFinite)
                filter.reset();
        }
    }

    // Feed post-EQ mono sum into lock-free ring buffer for UI FFT readout. The
    // ring is a pure UI readout, so it is written only while a view is reading
    // it (the Channel EQ editor clears analyzerActive when the spectrum is off
    // screen through the integration request in BuiltInPluginViews.cpp).
    if (analyzerActive.load(std::memory_order_relaxed)) {
        const float* ch0 = buffer.getReadPointer(0, startSample);
        const float* ch1 = numChannels > 1 ? buffer.getReadPointer(1, startSample) : nullptr;

        std::uint32_t pos = spectrumWritePos.load(std::memory_order_relaxed);
        constexpr std::uint32_t kMask = static_cast<std::uint32_t>(kFftSize - 1);

        for (int i = 0; i < numSamples; ++i) {
            const float mono = ch1 != nullptr ? 0.5f * (ch0[i] + ch1[i]) : ch0[i];
            spectrumRing[static_cast<size_t>(pos & kMask)].store(std::isfinite(mono) ? mono : 0.0f,
                                                                 std::memory_order_relaxed);
            ++pos;
        }

        spectrumWritePos.store(pos, std::memory_order_release);
        tests::countSpectrumRingWrites(static_cast<std::uint64_t>(numSamples));
    }
}

ChannelEqPlugin::Band ChannelEqPlugin::getBand(int index) const
{
    if (index < 0 || index >= numBands)
        return {};

    const auto& ab = atomicBands[static_cast<size_t>(index)];
    [[maybe_unused]] const auto rev = ab.revision.load(std::memory_order_acquire);

    Band result;
    result.enabled = ab.enabled.load(std::memory_order_relaxed);
    result.type = ab.type.load(std::memory_order_relaxed);
    result.freqHz = ab.freqHz.load(std::memory_order_relaxed);
    result.gainDb = ab.gainDb.load(std::memory_order_relaxed);
    result.q = ab.q.load(std::memory_order_relaxed);
    return result;
}

void ChannelEqPlugin::setBand(int index, const Band& band)
{
    if (index < 0 || index >= numBands)
        return;

    const Band clean = sanitizeBand(band);
    storeBandAtomic(index, clean);

    if (canMutateValueTreeSafely()) {
        updatingValueTree = true;
        writeBandToValueTree(index, clean, getUndoManager());
        updatingValueTree = false;
    }
}

std::array<ChannelEqPlugin::Band, ChannelEqPlugin::numBands> ChannelEqPlugin::getBands() const
{
    std::array<Band, numBands> out {};
    for (int b = 0; b < numBands; ++b)
        out[static_cast<size_t>(b)] = getBand(b);
    return out;
}

void ChannelEqPlugin::resetBands()
{
    for (int b = 0; b < numBands; ++b)
        setBand(b, makeDefaultBand(b));
}

float ChannelEqPlugin::evaluateBandMagnitudeDb(int index, float freqHz) const
{
    if (index < 0 || index >= numBands)
        return 0.0f;

    const Band band = getBand(index);
    if (!band.enabled)
        return 0.0f;

    const double sr = activeSampleRate.load(std::memory_order_relaxed);
    const double safeSr = (std::isfinite(sr) && sr >= 8000.0) ? sr : 48000.0;
    const double clampedFreq = std::clamp(static_cast<double>(std::isfinite(freqHz) ? freqHz : 1000.0f),
                                          static_cast<double>(kMinFreqHz),
                                          std::min(static_cast<double>(kMaxFreqHz), safeSr * 0.49));

    const auto coeffs = computeCoefficients(band, safeSr);
    const double magSq = evaluateBiquadMagnitudeSq(coeffs, clampedFreq, safeSr);
    const double db = 10.0 * std::log10(std::max(magSq, 1e-12));
    return static_cast<float>(std::clamp(db, -60.0, 36.0));
}

float ChannelEqPlugin::evaluateMagnitudeDb(float freqHz) const
{
    const double sr = activeSampleRate.load(std::memory_order_relaxed);
    const double safeSr = (std::isfinite(sr) && sr >= 8000.0) ? sr : 48000.0;
    const double clampedFreq = std::clamp(static_cast<double>(std::isfinite(freqHz) ? freqHz : 1000.0f),
                                          static_cast<double>(kMinFreqHz),
                                          std::min(static_cast<double>(kMaxFreqHz), safeSr * 0.49));

    double totalMagSq = 1.0;
    for (int b = 0; b < numBands; ++b) {
        const Band band = getBand(b);
        if (!band.enabled)
            continue;

        const auto coeffs = computeCoefficients(band, safeSr);
        totalMagSq *= evaluateBiquadMagnitudeSq(coeffs, clampedFreq, safeSr);
    }

    const double db = 10.0 * std::log10(std::max(totalMagSq, 1e-12));
    return static_cast<float>(std::clamp(db, -60.0, 36.0));
}

void ChannelEqPlugin::getSpectrumDb(float* outBins, int numBins) const
{
    if (outBins == nullptr || numBins <= 0)
        return;

    std::array<float, static_cast<size_t>(kFftSize * 2)> fftData {};

    const std::uint32_t writePos = spectrumWritePos.load(std::memory_order_acquire);
    constexpr std::uint32_t kMask = static_cast<std::uint32_t>(kFftSize - 1);

    float energySum = 0.0f;
    for (int i = 0; i < kFftSize; ++i) {
        const std::uint32_t ringIndex = (writePos - static_cast<std::uint32_t>(kFftSize) + static_cast<std::uint32_t>(i)) & kMask;
        const float sample = spectrumRing[static_cast<size_t>(ringIndex)].load(std::memory_order_relaxed);
        const float windowed = (std::isfinite(sample) ? sample : 0.0f) * hannWindow[static_cast<size_t>(i)];
        fftData[static_cast<size_t>(i)] = windowed;
        energySum += windowed * windowed;
    }

    // Exact floor output when buffer is silent.
    if (energySum <= 1e-12f) {
        std::fill_n(outBins, numBins, kSpectrumFloorDb);
        return;
    }

    fft.performFrequencyOnlyForwardTransform(fftData.data(), true);

    const double sr = activeSampleRate.load(std::memory_order_relaxed);
    const double safeSr = (std::isfinite(sr) && sr >= 8000.0) ? sr : 48000.0;
    const double binHz = safeSr / static_cast<double>(kFftSize);
    const int maxFftBin = kFftSize / 2;

    // One-sided normalization compensating Hann coherent gain (0.5) and FFT size.
    const float normScale = 4.0f / static_cast<float>(kFftSize);

    const double minLogFreq = static_cast<double>(kMinFreqHz);
    const double maxLogFreq = std::min(static_cast<double>(kMaxFreqHz), safeSr * 0.49);
    const double ratio = maxLogFreq / minLogFreq;

    for (int i = 0; i < numBins; ++i) {
        const double t0 = static_cast<double>(i) / static_cast<double>(numBins);
        const double t1 = static_cast<double>(i + 1) / static_cast<double>(numBins);
        const double f0 = minLogFreq * std::pow(ratio, t0);
        const double f1 = minLogFreq * std::pow(ratio, t1);

        const double exactBin0 = f0 / binHz;
        const double exactBin1 = f1 / binHz;
        const int idx0 = std::clamp(static_cast<int>(std::floor(exactBin0)), 1, maxFftBin);
        const int idx1 = std::clamp(static_cast<int>(std::ceil(exactBin1)), idx0, maxFftBin);

        float mag = 0.0f;
        if (idx1 <= idx0) {
            const double centerBin = std::clamp(0.5 * (exactBin0 + exactBin1), 1.0, static_cast<double>(maxFftBin - 1));
            const int lo = static_cast<int>(std::floor(centerBin));
            const int hi = std::min(lo + 1, maxFftBin);
            const float frac = static_cast<float>(centerBin - static_cast<double>(lo));
            mag = fftData[static_cast<size_t>(lo)] * (1.0f - frac) + fftData[static_cast<size_t>(hi)] * frac;
        } else {
            float peakMag = 0.0f;
            for (int k = idx0; k <= idx1; ++k)
                peakMag = std::max(peakMag, fftData[static_cast<size_t>(k)]);
            mag = peakMag;
        }

        const float scaledMag = mag * normScale;
        if (scaledMag <= 1e-5f || !std::isfinite(scaledMag)) {
            outBins[i] = kSpectrumFloorDb;
        } else {
            const float db = 20.0f * std::log10(scaledMag);
            outBins[i] = std::clamp(db, kSpectrumFloorDb, kSpectrumCeilingDb);
        }
    }
}

void ChannelEqPlugin::flushPluginStateToValueTree()
{
    if (canMutateValueTreeSafely()) {
        updatingValueTree = true;
        for (int b = 0; b < numBands; ++b)
            writeBandToValueTree(b, getBand(b), nullptr);
        updatingValueTree = false;
    }

    te::Plugin::flushPluginStateToValueTree();
}

void ChannelEqPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    loadBandsFromValueTree(v);

    if (canMutateValueTreeSafely()) {
        updatingValueTree = true;
        for (int b = 0; b < numBands; ++b)
            writeBandToValueTree(b, getBand(b), getUndoManager());
        updatingValueTree = false;
    }
}

void ChannelEqPlugin::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop)
{
    if (!updatingValueTree && tree == state) {
        for (int b = 0; b < numBands; ++b) {
            const auto idx = static_cast<size_t>(b);
            if (prop == kBandEnabledIds[idx]
                || prop == kBandTypeIds[idx]
                || prop == kBandFreqIds[idx]
                || prop == kBandGainIds[idx]
                || prop == kBandQIds[idx]) {
                Band band = getBand(b);
                if (state.hasProperty(kBandEnabledIds[idx]))
                    band.enabled = static_cast<bool>(state.getProperty(kBandEnabledIds[idx]));
                if (state.hasProperty(kBandTypeIds[idx]))
                    band.type = static_cast<int>(state.getProperty(kBandTypeIds[idx]));
                if (state.hasProperty(kBandFreqIds[idx]))
                    band.freqHz = static_cast<float>(state.getProperty(kBandFreqIds[idx]));
                if (state.hasProperty(kBandGainIds[idx]))
                    band.gainDb = static_cast<float>(state.getProperty(kBandGainIds[idx]));
                if (state.hasProperty(kBandQIds[idx]))
                    band.q = static_cast<float>(state.getProperty(kBandQIds[idx]));
                storeBandAtomic(b, sanitizeBand(band));
                break;
            }
        }
    }

    te::Plugin::valueTreePropertyChanged(tree, prop);
}

void ChannelEqPlugin::storeBandAtomic(int index, const Band& band) noexcept
{
    auto& ab = atomicBands[static_cast<size_t>(index)];
    ab.enabled.store(band.enabled, std::memory_order_relaxed);
    ab.type.store(band.type, std::memory_order_relaxed);
    ab.freqHz.store(band.freqHz, std::memory_order_relaxed);
    ab.gainDb.store(band.gainDb, std::memory_order_relaxed);
    ab.q.store(band.q, std::memory_order_relaxed);
    ab.revision.fetch_add(1u, std::memory_order_release);
}

void ChannelEqPlugin::writeBandToValueTree(int index, const Band& band, juce::UndoManager* um)
{
    const auto idx = static_cast<size_t>(index);
    state.setProperty(kBandEnabledIds[idx], band.enabled, um);
    state.setProperty(kBandTypeIds[idx], band.type, um);
    state.setProperty(kBandFreqIds[idx], band.freqHz, um);
    state.setProperty(kBandGainIds[idx], band.gainDb, um);
    state.setProperty(kBandQIds[idx], band.q, um);
}

void ChannelEqPlugin::loadBandsFromValueTree(const juce::ValueTree& sourceTree)
{
    if (!sourceTree.isValid())
        return;

    for (int b = 0; b < numBands; ++b) {
        const auto idx = static_cast<size_t>(b);
        Band band = makeDefaultBand(b);
        if (sourceTree.hasProperty(kBandEnabledIds[idx]))
            band.enabled = static_cast<bool>(sourceTree.getProperty(kBandEnabledIds[idx]));
        if (sourceTree.hasProperty(kBandTypeIds[idx]))
            band.type = static_cast<int>(sourceTree.getProperty(kBandTypeIds[idx]));
        if (sourceTree.hasProperty(kBandFreqIds[idx]))
            band.freqHz = static_cast<float>(sourceTree.getProperty(kBandFreqIds[idx]));
        if (sourceTree.hasProperty(kBandGainIds[idx]))
            band.gainDb = static_cast<float>(sourceTree.getProperty(kBandGainIds[idx]));
        if (sourceTree.hasProperty(kBandQIds[idx]))
            band.q = static_cast<float>(sourceTree.getProperty(kBandQIds[idx]));

        storeBandAtomic(b, sanitizeBand(band));
    }
}

void ChannelEqPlugin::clearSpectrumBuffer() noexcept
{
    for (auto& slot : spectrumRing)
        slot.store(0.0f, std::memory_order_relaxed);
    spectrumWritePos.store(0u, std::memory_order_release);
}

} // namespace kantus
