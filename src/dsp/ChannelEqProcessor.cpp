#include "dsp/ChannelEqProcessor.h"

#include "dsp/LinkedParameter.h"

#include "engine/Profiling.h"
#include "dsp/DspOpCounters.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace kantus {

namespace {

using Limits = ChannelEqPlugin::Limits;

constexpr float kSpectrumFloorDb = -100.0f;
constexpr float kSpectrumCeilingDb = 6.0f;

// While a band's frequency, gain or Q moves, its coefficients are recomputed this often.
constexpr int kCoefficientInterval = 16;
// Glide time constant for frequency, gain and Q.
constexpr double kGlideSeconds = 0.020;
// A glide snaps to its target once the remaining gap is this small.
constexpr double kGlideSnapEpsilon = 1.0e-6;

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
    clean.type = std::clamp(band.type, Limits::minType, Limits::maxType);
    clean.freqHz = std::clamp(std::isfinite(band.freqHz) ? band.freqHz : 1000.0f, Limits::minFreqHz, Limits::maxFreqHz);
    clean.gainDb = std::clamp(std::isfinite(band.gainDb) ? band.gainDb : 0.0f, Limits::minGainDb, Limits::maxGainDb);
    clean.q = std::clamp(std::isfinite(band.q) ? band.q : 1.0f, Limits::minQ, Limits::maxQ);
    return clean;
}

// The RBJ biquad of a band, used only to draw the response curve: the SVF below has the same magnitude.
std::array<float, 6> ChannelEqPlugin::computeCoefficients(const Band& band, double sr) noexcept
{
    const double safeSr = (std::isfinite(sr) && sr >= 8000.0) ? sr : 48000.0;
    const float maxSafeFreq = static_cast<float>(safeSr * 0.49);
    const float freq = std::clamp(band.freqHz, Limits::minFreqHz, std::min(Limits::maxFreqHz, maxSafeFreq));
    const float q = std::clamp(band.q, Limits::minQ, Limits::maxQ);
    const float gainFactor = juce::Decibels::decibelsToGain(std::clamp(band.gainDb, Limits::minGainDb, Limits::maxGainDb));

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

// Cytomic SVF ("Linear Trapezoidal Integrated State Variable Filter", Andrew Simper). With A = 10^(dB/40)
// these mixes give the RBJ cookbook responses the band used before (checked within 0.05 dB): dsp-spec 3.
ChannelEqPlugin::SvfCoeffs ChannelEqPlugin::computeSvf(const Band& band, double sr) noexcept
{
    const double safeSr = (std::isfinite(sr) && sr >= 8000.0) ? sr : 48000.0;
    const double maxSafeFreq = safeSr * 0.49;
    const double freq = std::clamp(static_cast<double>(band.freqHz), static_cast<double>(Limits::minFreqHz),
                                   std::min(static_cast<double>(Limits::maxFreqHz), maxSafeFreq));
    const double q = std::clamp(static_cast<double>(band.q), static_cast<double>(Limits::minQ), static_cast<double>(Limits::maxQ));
    const double gainDb = std::clamp(static_cast<double>(band.gainDb), static_cast<double>(Limits::minGainDb),
                                     static_cast<double>(Limits::maxGainDb));
    const double a = std::pow(10.0, gainDb / 40.0);
    const double g = std::tan(std::numbers::pi * freq / safeSr);
    const double k = 1.0 / q;

    SvfCoeffs c;
    switch (band.type) {
        case LowCut:
            c = { g, k, 1.0, -k, -1.0 };
            break;
        case HighCut:
            c = { g, k, 0.0, 0.0, 1.0 };
            break;
        case LowShelf:
            c = { g / std::sqrt(a), k, 1.0, k * (a - 1.0), a * a - 1.0 };
            break;
        case HighShelf:
            c = { g * std::sqrt(a), k, a * a, k * (1.0 - a) * a, 1.0 - a * a };
            break;
        case Peak:
        default: {
            const double kb = 1.0 / (q * a);
            c = { g, kb, 1.0, kb * (a * a - 1.0), 0.0 };
            break;
        }
    }
    return c;
}

void ChannelEqPlugin::snapBandCoefficients(int band, int type) noexcept
{
    const auto idx = static_cast<size_t>(band);
    coeffNow[idx] = computeSvf(glides[idx].toBand(type), audioSampleRate);
    coeffTarget[idx] = coeffNow[idx];
    coeffStep[idx] = {};
    rampLeft[idx] = 0;
    glides[idx].dirty = false;
}

ChannelEqPlugin::ChannelEqPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    // Precompute Hann window for lock-free FFT spectrum readout.
    for (int i = 0; i < kFftSize; ++i) {
        const double phase = (2.0 * std::numbers::pi * static_cast<double>(i)) / static_cast<double>(kFftSize - 1);
        hannWindow[static_cast<size_t>(i)] = static_cast<float>(0.5 * (1.0 - std::cos(phase)));
    }

    clearSpectrumBuffer();

    // Seed defaults, then overlay any persisted ValueTree properties.
    for (int b = 0; b < numBands; ++b) {
        const Band def = makeDefaultBand(b);
        storeBandAtomic(b, def);
        appliedEnabled[static_cast<size_t>(b)] = def.enabled;
        appliedTypes[static_cast<size_t>(b)] = def.type;
        enableBlend[static_cast<size_t>(b)] = def.enabled ? 1.0f : 0.0f;
    }

    loadBandsFromValueTree(state);

    if (info.isNewPlugin && canMutateValueTreeSafely()) {
        updatingValueTree = true;
        for (int b = 0; b < numBands; ++b)
            writeBandToValueTree(b, getBand(b), nullptr);
        updatingValueTree = false;
    }

    addBandParameters();
}

ChannelEqPlugin::~ChannelEqPlugin()
{
    disconnectLinkedParameters(*this);
    notifyListenersOfDeletion();
}

void ChannelEqPlugin::addBandParameters()
{
    static const std::array<const char*, numBands> names = { "Low Cut", "Low Shelf", "Band 3", "Band 4",
                                                             "Band 5", "Band 6", "High Shelf", "High Cut" };

    // One field of one band. Automation touches only that field, so two lanes on a band don't fight.
    const auto add = [this](int index, const juce::Identifier& id, const char* what, juce::NormalisableRange<float> range,
                            std::function<juce::String(float)> toText, std::atomic<float> AtomicBand::* stored, float Band::* field) {
        auto& band = atomicBands[static_cast<size_t>(index)];
        LinkedParameter::Link link;
        link.read = [&band, stored] { return (band.*stored).load(std::memory_order_relaxed); };
        link.automate = [&band, stored](float value) {
            (band.*stored).store(value, std::memory_order_relaxed);
            band.revision.fetch_add(1u, std::memory_order_release);
        };
        link.set = [this, index, field](float value) {
            auto changed = getBand(index);
            // Turning up a band that is switched off is asking to hear it.
            if (field == &Band::gainDb && std::abs(changed.gainDb - value) > 0.01f)
                changed.enabled = true;
            changed.*field = value;
            setBand(index, changed);
        };
        addAutomatableParameter(new LinkedParameter(id.toString(), juce::String(names[static_cast<size_t>(index)]) + " " + what,
                                                    *this, std::move(range), makeDefaultBand(index).*field,
                                                    std::move(toText), std::move(link)));
    };

    for (int b = 0; b < numBands; ++b) {
        const auto idx = static_cast<size_t>(b);
        const int usualType = makeDefaultBand(b).type;
        const bool cuts = usualType == LowCut || usualType == HighCut;

        if (! cuts)
            add(b, kBandGainIds[idx], "Gain", { Limits::minGainDb, Limits::maxGainDb, 0.0f },
                parameter_text::decibels, &AtomicBand::gainDb, &Band::gainDb);
        add(b, kBandFreqIds[idx], "Frequency", makeEvenRange(Limits::minFreqHz, Limits::maxFreqHz),
            parameter_text::hertz, &AtomicBand::freqHz, &Band::freqHz);
        if (usualType == Peak)
            add(b, kBandQIds[idx], "Width (Q)", makeEvenRange(Limits::minQ, Limits::maxQ),
                [](float value) { return juce::String(value, 2); }, &AtomicBand::q, &Band::q);
    }
}

void ChannelEqPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    activeSampleRate.store(audioSampleRate, std::memory_order_relaxed);
    glideCoeff = 1.0 - std::exp(-1.0 / (kGlideSeconds * audioSampleRate));
    enableRampStep = 1.0f / std::max(1.0f, static_cast<float>(0.010 * audioSampleRate));
    coeffPhase = 0;

    for (int b = 0; b < numBands; ++b) {
        const auto idx = static_cast<size_t>(b);
        const Band band = getBand(b);
        appliedEnabled[idx] = band.enabled;
        appliedTypes[idx] = band.type;
        enableBlend[idx] = band.enabled ? 1.0f : 0.0f;

        // The glide starts at the band's current values, so nothing sweeps in on start.
        auto& glide = glides[idx];
        glide.setTargets(band);
        glide.snapToTargets();
        snapBandCoefficients(b, band.type);

        for (int ch = 0; ch < maxChannels; ++ch)
            svfState[static_cast<size_t>(ch)][idx] = {};
    }

    clearSpectrumBuffer();
    bypassCrossfade.prepare(audioSampleRate, info.blockSizeSamples);
    bypassCrossfade.reset(isEnabled());
}

void ChannelEqPlugin::deinitialise()
{
    reset();
}

void ChannelEqPlugin::reset()
{
    for (int ch = 0; ch < maxChannels; ++ch) {
        for (int b = 0; b < numBands; ++b)
            svfState[static_cast<size_t>(ch)][static_cast<size_t>(b)] = {};
    }

    // Glides and coefficients jump to the current targets, so nothing sweeps when playback starts.
    coeffPhase = 0;
    for (int b = 0; b < numBands; ++b) {
        const auto idx = static_cast<size_t>(b);
        auto& glide = glides[idx];
        appliedBandRevisions[idx] = atomicBands[idx].revision.load(std::memory_order_acquire);
        const Band band = getBand(b);
        cachedTargetBands[idx] = band;
        glide.setTargets(band);
        glide.snapToTargets();
        snapBandCoefficients(b, band.type);
        appliedEnabled[idx] = band.enabled;
        appliedTypes[idx] = band.type;
        enableBlend[idx] = band.enabled ? 1.0f : 0.0f;
    }

    clearSpectrumBuffer();
    bypassCrossfade.reset(isEnabled());
}

void ChannelEqPlugin::BandGlide::setTargets(const Band& target) noexcept
{
    const float clampedFreq = std::clamp(target.freqHz, Limits::minFreqHz, Limits::maxFreqHz);
    if (clampedFreq != lastInputFreqHz) {
        lastInputFreqHz = clampedFreq;
        targetFreqOct = std::log2(static_cast<double>(clampedFreq));
    }
    targetGainDb = static_cast<double>(target.gainDb);
    targetQ = static_cast<double>(target.q);
}

void ChannelEqPlugin::BandGlide::snapToTargets() noexcept
{
    freqOct = targetFreqOct;
    gainDb = targetGainDb;
    q = targetQ;
    dirty = true;
}

void ChannelEqPlugin::BandGlide::advance(double coeff) noexcept
{
    // One-pole glide per value. It snaps once the gap is negligible, so a settled band stops moving.
    const auto step = [coeff](double& value, double target, bool& moved) noexcept {
        if (value == target)
            return;
        double next = value + coeff * (target - value);
        if (std::abs(target - next) < kGlideSnapEpsilon)
            next = target;
        value = next;
        moved = true;
    };

    bool moved = false;
    step(freqOct, targetFreqOct, moved);
    step(gainDb, targetGainDb, moved);
    step(q, targetQ, moved);
    if (moved)
        dirty = true;
}

ChannelEqPlugin::Band ChannelEqPlugin::BandGlide::toBand(int type) const noexcept
{
    Band band;
    band.enabled = true;
    band.type = type;
    band.freqHz = static_cast<float>(std::exp2(freqOct));
    band.gainDb = static_cast<float>(gainDb);
    band.q = static_cast<float>(q);
    return band;
}

void ChannelEqPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    KANTUS_ZONE("Channel EQ applyToBuffer");
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    const bool enabled = isEnabled();
    if (bypassCrossfade.shouldSkip(enabled))
        return;

    // Back from a full bypass: the skipped blocks froze this effect on audio from before it, so start clean.
    if (bypassCrossfade.takeResumeAfterBypass(enabled)) {
        reset();
        bypassCrossfade.startFadeIn();
    }

    juce::ScopedNoDenormals noDenormals;

    auto& buffer = *fc.destBuffer;
    const int numChannels = std::min(buffer.getNumChannels(), maxChannels);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    if (! bypassCrossfade.isSettledEnabled(enabled))
        bypassCrossfade.captureDry(buffer, startSample, numSamples, numChannels);

    // Sanitize incoming audio against NaN/Inf before filtering.
    for (int ch = 0; ch < numChannels; ++ch) {
        float* ptr = buffer.getWritePointer(ch, startSample);
        for (int i = 0; i < numSamples; ++i) {
            if (!std::isfinite(ptr[i]))
                ptr[i] = 0.0f;
        }
    }

    // Per band, enable and type apply at once. Frequency, gain and Q glide per sample, and the
    // coefficients follow every kCoefficientInterval samples while they move. Enabling or
    // disabling a band crossfades its filtered output against its input over 10 ms, so it never
    // snaps a gain or clears the filter state in one sample. Lock-free and allocation-free:
    // the coefficient objects are overwritten in place.
    for (int b = 0; b < numBands; ++b) {
        const auto idx = static_cast<size_t>(b);
        const std::uint32_t rev = atomicBands[idx].revision.load(std::memory_order_acquire);
        auto& glide = glides[idx];
        if (rev != appliedBandRevisions[idx]) {
            appliedBandRevisions[idx] = rev;
            cachedTargetBands[idx] = getBand(b);
            glide.setTargets(cachedTargetBands[idx]);
        }
        const Band& target = cachedTargetBands[idx];

        const bool justEnabled = target.enabled && !appliedEnabled[idx];
        if (target.type != appliedTypes[idx]) {
            appliedTypes[idx] = target.type;
            glide.dirty = true;
        }
        appliedEnabled[idx] = target.enabled;

        const float blendTarget = target.enabled ? 1.0f : 0.0f;
        float blend = enableBlend[idx];

        if (!target.enabled) {
            glide.snapToTargets();
            if (blend <= 0.0f) {
                enableBlend[idx] = 0.0f;
                continue;
            }
        } else if (justEnabled && blend <= 0.0f) {
            // A newly enabled band starts with clean state at its full coefficients; the blend
            // below brings its filtered signal in from the dry input over 10 ms.
            glide.snapToTargets();
            snapBandCoefficients(b, target.type);
            for (int ch = 0; ch < maxChannels; ++ch)
                svfState[static_cast<size_t>(ch)][idx] = {};
        }

        auto advanceBlend = [&blend, blendTarget, this]() noexcept {
            if (blend < blendTarget) {
                blend = std::min(blendTarget, blend + enableRampStep);
            } else if (blend > blendTarget) {
                blend = std::max(blendTarget, blend - enableRampStep);
            }
            return blend;
        };

        auto& now = coeffNow[idx];
        bool hadNonFinite = false;
        int phase = coeffPhase;
        int pos = 0;

        while (pos < numSamples) {
            // A grid point: advance the glide one interval and, when it moved, ramp to the new set.
            // A band that is fading out keeps its last coefficients.
            if (target.enabled && phase == 0) {
                for (int s = 0; s < kCoefficientInterval; ++s)
                    glide.advance(glideCoeff);

                if (glide.dirty) {
                    const auto next = computeSvf(glide.toBand(target.type), audioSampleRate);
                    constexpr double inv = 1.0 / static_cast<double>(kCoefficientInterval);
                    coeffTarget[idx] = next;
                    coeffStep[idx] = { (next.g - now.g) * inv, (next.k - now.k) * inv, (next.m0 - now.m0) * inv,
                                       (next.m1 - now.m1) * inv, (next.m2 - now.m2) * inv };
                    rampLeft[idx] = kCoefficientInterval;
                    glide.dirty = false;
                }
            }

            int count = std::min(kCoefficientInterval - phase, numSamples - pos);
            const bool settledCoefficients = !target.enabled || (rampLeft[idx] == 0 && glide.isSettled());

            if (settledCoefficients) {
                // Settled: grid points ahead would change nothing, so the rest of the block runs in one pass.
                count = numSamples - pos;
                if (now.m0 == 1.0 && now.m1 == 0.0 && now.m2 == 0.0) {
                    // Identity band (e.g. 0 dB shelf or peak): output equals input bit-for-bit (P1 D-03).
                    for (int ch = 0; ch < numChannels; ++ch)
                        svfState[static_cast<size_t>(ch)][idx] = {};
                    blend = blendTarget;
                    enableBlend[idx] = blend;
                } else if (blend == 1.0f && blendTarget == 1.0f) {
                    // Steady enabled band: the original channel-outer pass, no blend work.
                    const double a1 = 1.0 / (1.0 + now.g * (now.g + now.k));
                    const double a2 = now.g * a1;
                    const double a3 = now.g * a2;
                    for (int ch = 0; ch < numChannels; ++ch) {
                        float* x = buffer.getWritePointer(ch, startSample + pos);
                        auto& st = svfState[static_cast<size_t>(ch)][idx];
                        double ic1 = st.ic1, ic2 = st.ic2;
                        for (int i = 0; i < count; ++i) {
                            const double v0 = static_cast<double>(x[i]);
                            const double v3 = v0 - ic2;
                            const double v1 = a1 * ic1 + a2 * v3;
                            const double v2 = ic2 + a2 * ic1 + a3 * v3;
                            ic1 = 2.0 * v1 - ic1;
                            ic2 = 2.0 * v2 - ic2;
                            const float y = static_cast<float>(now.m0 * v0 + now.m1 * v1 + now.m2 * v2);
                            hadNonFinite |= !std::isfinite(y);
                            x[i] = y;
                        }
                        st.ic1 = ic1;
                        st.ic2 = ic2;
                    }
                } else {
                    // Blending in or out: the filter runs on its own state and its output is
                    // mixed with the band's input by the 10 ms linear blend.
                    const double a1 = 1.0 / (1.0 + now.g * (now.g + now.k));
                    const double a2 = now.g * a1;
                    const double a3 = now.g * a2;
                    std::array<float*, maxChannels> chPtrs {};
                    for (int ch = 0; ch < numChannels; ++ch)
                        chPtrs[static_cast<size_t>(ch)] = buffer.getWritePointer(ch, startSample + pos);
                    for (int i = 0; i < count; ++i) {
                        const float blendNow = advanceBlend();
                        for (int ch = 0; ch < numChannels; ++ch) {
                            float* x = chPtrs[static_cast<size_t>(ch)];
                            auto& st = svfState[static_cast<size_t>(ch)][idx];
                            const double v0 = static_cast<double>(x[i]);
                            const double v3 = v0 - st.ic2;
                            const double v1 = a1 * st.ic1 + a2 * v3;
                            const double v2 = st.ic2 + a2 * st.ic1 + a3 * v3;
                            st.ic1 = 2.0 * v1 - st.ic1;
                            st.ic2 = 2.0 * v2 - st.ic2;
                            const double filtered = now.m0 * v0 + now.m1 * v1 + now.m2 * v2;
                            const float y = static_cast<float>(v0 + static_cast<double>(blendNow) * (filtered - v0));
                            hadNonFinite |= !std::isfinite(y);
                            x[i] = y;
                        }
                    }
                }
            } else {
                // Moving: the coefficients step once per sample, shared by both channels.
                std::array<float*, maxChannels> chPtrs {};
                for (int ch = 0; ch < numChannels; ++ch)
                    chPtrs[static_cast<size_t>(ch)] = buffer.getWritePointer(ch, startSample + pos);
                for (int i = 0; i < count; ++i) {
                    if (rampLeft[idx] > 0) {
                        if (--rampLeft[idx] == 0) {
                            now = coeffTarget[idx];
                        } else {
                            const auto& d = coeffStep[idx];
                            now.g += d.g;
                            now.k += d.k;
                            now.m0 += d.m0;
                            now.m1 += d.m1;
                            now.m2 += d.m2;
                        }
                    }
                    const float blendNow = advanceBlend();
                    const double a1 = 1.0 / (1.0 + now.g * (now.g + now.k));
                    const double a2 = now.g * a1;
                    const double a3 = now.g * a2;
                    for (int ch = 0; ch < numChannels; ++ch) {
                        float* x = chPtrs[static_cast<size_t>(ch)];
                        auto& st = svfState[static_cast<size_t>(ch)][idx];
                        const double v0 = static_cast<double>(x[i]);
                        const double v3 = v0 - st.ic2;
                        const double v1 = a1 * st.ic1 + a2 * v3;
                        const double v2 = st.ic2 + a2 * st.ic1 + a3 * v3;
                        st.ic1 = 2.0 * v1 - st.ic1;
                        st.ic2 = 2.0 * v2 - st.ic2;
                        const double filtered = now.m0 * v0 + now.m1 * v1 + now.m2 * v2;
                        const float y = static_cast<float>(v0 + static_cast<double>(blendNow) * (filtered - v0));
                        hadNonFinite |= !std::isfinite(y);
                        x[i] = y;
                    }
                }
            }

            pos += count;
            phase = (phase + count) % kCoefficientInterval;
        }

        enableBlend[idx] = blend;

        // Guard against any numerical blow-up: one check per band and block.
        if (hadNonFinite) {
            for (int ch = 0; ch < numChannels; ++ch) {
                float* x = buffer.getWritePointer(ch, startSample);
                for (int i = 0; i < numSamples; ++i)
                    if (!std::isfinite(x[i]))
                        x[i] = 0.0f;
                svfState[static_cast<size_t>(ch)][idx] = {};
            }
        }
    }

    coeffPhase = (coeffPhase + numSamples) % kCoefficientInterval;

    bypassCrossfade.apply(buffer, startSample, numSamples, numChannels, enabled);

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
        followLinkedSettings(*this);
    }
}

std::array<ChannelEqPlugin::Band, ChannelEqPlugin::numBands> ChannelEqPlugin::getBands() const noexcept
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
                                          static_cast<double>(Limits::minFreqHz),
                                          std::min(static_cast<double>(Limits::maxFreqHz), safeSr * 0.49));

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
                                          static_cast<double>(Limits::minFreqHz),
                                          std::min(static_cast<double>(Limits::maxFreqHz), safeSr * 0.49));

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

void ChannelEqPlugin::evaluateMagnitudeDbBatch(const float* freqsHz, float* outDb, int count) const
{
    if (freqsHz == nullptr || outDb == nullptr || count <= 0)
        return;

    const double sr = activeSampleRate.load(std::memory_order_relaxed);
    const double safeSr = (std::isfinite(sr) && sr >= 8000.0) ? sr : 48000.0;
    const double maxFreq = std::min(static_cast<double>(Limits::maxFreqHz), safeSr * 0.49);

    std::array<std::array<float, 6>, numBands> coeffs {};
    int activeCount = 0;
    for (int b = 0; b < numBands; ++b) {
        const Band band = getBand(b);
        if (! band.enabled)
            continue;
        coeffs[static_cast<size_t>(activeCount++)] = computeCoefficients(band, safeSr);
    }

    for (int i = 0; i < count; ++i) {
        const double raw = std::isfinite(freqsHz[i]) ? static_cast<double>(freqsHz[i]) : 1000.0;
        const double clampedFreq = std::clamp(raw, static_cast<double>(Limits::minFreqHz), maxFreq);
        double totalMagSq = 1.0;
        for (int b = 0; b < activeCount; ++b)
            totalMagSq *= evaluateBiquadMagnitudeSq(coeffs[static_cast<size_t>(b)], clampedFreq, safeSr);
        const double db = 10.0 * std::log10(std::max(totalMagSq, 1e-12));
        outDb[i] = static_cast<float>(std::clamp(db, -60.0, 36.0));
    }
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

    const double minLogFreq = static_cast<double>(Limits::minFreqHz);
    const double maxLogFreq = std::min(static_cast<double>(Limits::maxFreqHz), safeSr * 0.49);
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
        followLinkedSettings(*this);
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
                followLinkedSettings(*this);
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
