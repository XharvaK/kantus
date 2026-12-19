#include "dsp/StudioDrivePlugin.h"
#include "dsp/PluginParameterDetach.h"

#include "engine/Profiling.h"
#include "dsp/DspOpCounters.h"
#include <algorithm>
#include <cmath>

namespace kantus {
namespace {

const juce::Identifier kModeId { "mode" };
const juce::Identifier kDriveId { "drive" };
const juce::Identifier kToneId { "toneHz" };
const juce::Identifier kLowCutId { "lowCutHz" };
const juce::Identifier kOutputId { "outputDb" };
const juce::Identifier kMixId { "mix" };

constexpr double kTwoPi = 6.28318530717958647692;
constexpr double kLn2 = 0.693147180559945309417;

// Shaper constants from dsp-spec section 2. Console: u - k u^3 up to the knee u_t = 1/sqrt(3k),
// then flat at (2/3) u_t, which keeps the curve C1 and bounded.
constexpr double kConsoleK = 0.12;
const double kConsoleKnee = 1.0 / std::sqrt(3.0 * kConsoleK);
const double kConsoleFlat = (2.0 / 3.0) * kConsoleKnee;
const double kConsoleAreaAtKnee = kConsoleKnee * kConsoleKnee * (0.5 - 0.25 * kConsoleK * kConsoleKnee * kConsoleKnee);

// Oversampling factor 2^3 = 8x. At 4x the tube's 13th harmonic of a 15 kHz tone folded to 3 kHz at
// -66.7 dBFS (T6 limit -70); 8x with ADAA1 puts the worst alias at -88.6 dBFS (simulated 2026-12-08).
constexpr int kOversampleRatio = 8;

// ADAA1 falls back to the midpoint value when consecutive inputs are this close.
constexpr double kAdaaEpsilon = 1.0e-5;

/** ln(cosh x) without overflow: |x| + ln(1 + e^(-2|x|)) - ln 2. */
inline double lncosh(double x) noexcept
{
    const double ax = std::abs(x);
    // Below |x| = 0.01 the two ln 2 terms cancel to about u^2/2 and lose their digits, which ADAA1 would
    // divide by a tiny step (Neon 67 A). The Taylor series ln cosh x = x^2/2 - x^4/12 + x^6/45 is exact there.
    if (ax < 1.0e-2) {
        const double x2 = x * x;
        return x2 * (0.5 - x2 * (1.0 / 12.0 - x2 / 45.0));
    }
    return ax + std::log1p(std::exp(-2.0 * ax)) - kLn2;
}

/** The shaping curve f(u) of the drive law. */
inline double shapeCurve(int mode, double bias, double biasTanh, double u) noexcept
{
    switch (mode) {
        case StudioDrivePlugin::kModeTube:
            tests::countTanhCall();
            return std::tanh(u + bias) - biasTanh;
        case StudioDrivePlugin::kModeTape:
            return u / std::hypot(1.0, u);
        case StudioDrivePlugin::kModeConsole:
            if (std::abs(u) <= kConsoleKnee)
                return u - kConsoleK * u * u * u;
            return std::copysign(kConsoleFlat, u);
        default:
            return u;
    }
}

/** The antiderivative F of f (F' = f), used by ADAA1. */
inline double antiderivative(int mode, double bias, double biasTanh, double u) noexcept
{
    switch (mode) {
        case StudioDrivePlugin::kModeTube:
            return lncosh(u + bias) - u * biasTanh;
        case StudioDrivePlugin::kModeTape:
            // sqrt(1 + u^2) - 1, written so small u loses no precision.
            return u * u / (1.0 + std::hypot(1.0, u));
        case StudioDrivePlugin::kModeConsole: {
            const double au = std::abs(u);
            if (au <= kConsoleKnee)
                return au * au * (0.5 - 0.25 * kConsoleK * au * au);
            return kConsoleAreaAtKnee + kConsoleFlat * (au - kConsoleKnee);
        }
        default:
            return 0.5 * u * u;
    }
}

struct DriveLaw {
    double gain = 1.0;       // g
    double bias = 0.0;       // tube bias b = 0.14 d
    double biasTanh = 0.0;   // tanh(b)
    double outScale = 1.0;   // T(g) / (g f'(0)): the makeup trim over the shaper's own 1/g
};

/** The makeup trim T(g) = (1 + g^2)^(1/4): 1 at g = 0, close to sqrt(g) above g = 1. */
inline double makeupTrim(double g) noexcept
{
    return std::sqrt(std::sqrt(1.0 + g * g));
}

/** y = T(g) f(g x) / (g f'(0)) with g = G d, for one drive value d in 0..1 (dsp-spec 2).
    g is floored at 1e-6, so the law tends to identity as d falls to 0 and never divides by zero. */
inline DriveLaw driveLaw(int mode, double drive) noexcept
{
    constexpr double kMinGain = 1.0e-6;
    DriveLaw law;
    switch (mode) {
        case StudioDrivePlugin::kModeTube:
            law.gain = std::max(8.5 * drive, kMinGain);
            law.bias = 0.14 * drive;
            law.biasTanh = std::tanh(law.bias);
            // f'(0) = sech^2(b) = 1 - tanh^2(b)
            law.outScale = makeupTrim(law.gain) / (law.gain * (1.0 - law.biasTanh * law.biasTanh));
            break;
        case StudioDrivePlugin::kModeTape:
            law.gain = std::max(5.5 * drive, kMinGain);
            law.outScale = makeupTrim(law.gain) / law.gain;
            break;
        case StudioDrivePlugin::kModeConsole:
            law.gain = std::max(3.4 * drive, kMinGain);
            law.outScale = makeupTrim(law.gain) / law.gain;
            break;
        default:
            break;
    }
    return law;
}

/** Bitcrush: quantise the pre-gained sample to `levels` steps. */
inline double crushSample(double x, double drive, double levels) noexcept
{
    const double driven = std::clamp(x * (1.0 + 1.5 * drive), -1.0, 1.0);
    return std::round(driven * levels) / levels;
}

/** One step of a one-pole smoother, snapped to the target once the gap is negligible. */
inline double smoothToward(double value, double target, double coeff) noexcept
{
    const double next = value + coeff * (target - value);
    return std::abs(target - next) < 1.0e-12 ? target : next;
}

/** Moves a fade toward its target by at most `step` per sample. */
inline double fadeToward(double value, double target, double step) noexcept
{
    if (value < target)
        return std::min(target, value + step);
    return std::max(target, value - step);
}

juce::String formatHz(float hz)
{
    if (hz >= 1000.0f)
        return juce::String(hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + " kHz";
    return juce::String(juce::roundToInt(hz)) + " Hz";
}

} // namespace

const char* StudioDrivePlugin::xmlTypeName = "kantusStudioDrive";

juce::ValueTree StudioDrivePlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray StudioDrivePlugin::getModeNames()
{
    return { "Tube", "Tape", "Console", "Bitcrush" };
}

StudioDrivePlugin::StudioDrivePlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    auto* um = getUndoManager();

    modeValue.referTo(state, kModeId, um, 0.0f);
    modeParam = addParam("mode", "Mode", juce::NormalisableRange<float> { 0.0f, 3.0f, 1.0f },
                         [](float v) { return getModeNames()[juce::jlimit(0, 3, juce::roundToInt(v))]; },
                         [](const juce::String& s) {
                             const int idx = getModeNames().indexOf(s.trim(), true);
                             return static_cast<float>(idx >= 0 ? idx : 0);
                         });
    modeParam->attachToCurrentValue(modeValue);

    driveValue.referTo(state, kDriveId, um, 28.0f);
    driveParam = addParam("drive", "Drive", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                          [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                          [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    driveParam->attachToCurrentValue(driveValue);

    juce::NormalisableRange<float> toneRange { 800.0f, 18000.0f, 1.0f };
    toneRange.setSkewForCentre(4500.0f);
    toneValue.referTo(state, kToneId, um, 10000.0f);
    toneParam = addParam("toneHz", "Tone", toneRange,
                         formatHz,
                         [](const juce::String& s) { return std::clamp(s.getFloatValue(), 800.0f, 18000.0f); });
    toneParam->attachToCurrentValue(toneValue);

    juce::NormalisableRange<float> lowCutRange { 20.0f, 400.0f, 1.0f };
    lowCutRange.setSkewForCentre(90.0f);
    lowCutValue.referTo(state, kLowCutId, um, 40.0f);
    lowCutParam = addParam("lowCutHz", "Low Cut", lowCutRange,
                           formatHz,
                           [](const juce::String& s) { return std::clamp(s.getFloatValue(), 20.0f, 400.0f); });
    lowCutParam->attachToCurrentValue(lowCutValue);

    outputValue.referTo(state, kOutputId, um, 0.0f);
    outputParam = addParam("outputDb", "Output", juce::NormalisableRange<float> { -18.0f, 12.0f, 0.1f },
                           [](float v) { return (v > 0.0f ? "+" : "") + juce::String(v, 1) + " dB"; },
                           [](const juce::String& s) { return std::clamp(s.getFloatValue(), -18.0f, 12.0f); });
    outputParam->attachToCurrentValue(outputValue);

    mixValue.referTo(state, kMixId, um, 100.0f);
    mixParam = addParam("mix", "Mix", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                        [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                        [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    mixParam->attachToCurrentValue(mixValue);
}

StudioDrivePlugin::~StudioDrivePlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void StudioDrivePlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    maxBlockSamples = std::max(1, info.blockSizeSamples);

    // Half-band FIR, max quality, with an integer latency. The filter design allocates, so it
    // happens here, never on the audio thread.
    if (oversampling == nullptr)
        oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
            static_cast<size_t>(2), static_cast<size_t>(3),
            juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampling->initProcessing(static_cast<size_t>(maxBlockSamples));
    latencySamples = juce::roundToInt(oversampling->getLatencyInSamples());

    int ringSize = 1;
    while (ringSize < latencySamples + 1)
        ringSize <<= 1;
    dryMask = ringSize - 1;

    for (size_t ch = 0; ch < 2; ++ch) {
        dryRing[ch].assign(static_cast<size_t>(ringSize), 0.0f);
        hpBuffer[ch].assign(static_cast<size_t>(maxBlockSamples), 0.0f);
        dryBuffer[ch].assign(static_cast<size_t>(maxBlockSamples), 0.0f);
        wetBuffer[ch].assign(static_cast<size_t>(maxBlockSamples), 0.0f);
    }
    sampleParams.assign(static_cast<size_t>(maxBlockSamples), SampleParams {});

    smoothCoeff10ms = 1.0 - std::exp(-1.0 / (0.010 * audioSampleRate));
    smoothCoeff20ms = 1.0 - std::exp(-1.0 / (0.020 * audioSampleRate));
    gateStep = 1.0 / (0.010 * audioSampleRate);
    dcR = std::exp(-kTwoPi * 7.0 / audioSampleRate);

    reset();
}

void StudioDrivePlugin::deinitialise()
{
    reset();
}

void StudioDrivePlugin::reset()
{
    // Smoothers and fades jump to their targets, so nothing glides when playback starts.
    const Targets targets = readTargets();
    smoothDrive = targets.drive;
    smoothToneOct = targets.toneOct;
    smoothLowCutOct = targets.lowCutOct;
    smoothOutGain = targets.outGain;
    smoothMix = targets.mix;
    gateLevel = targets.drive > 0.0 ? 1.0 : 0.0;
    enableLevel = targets.enabled;

    hpState.fill(0.0);
    lpState.fill(0.0);
    dcInput.fill(0.0);
    dcOutput.fill(0.0);
    holdSample.fill(0.0);
    holdCounter = 0.0;
    holdEngaged = false;

    adaaValid = { false, false };
    adaaPrevU.fill(0.0);
    adaaPrevF.fill(0.0);
    adaaMode = -1;
    adaaBias = -1.0;
    skippedBypass = false;
    bypassWarmupRemaining = 0;
    cachedToneOct = -1.0;
    cachedLpAlpha = 0.0;
    cachedLowCutOct = -1.0;
    cachedHpAlpha = 0.0;

    for (auto& ring : dryRing)
        std::fill(ring.begin(), ring.end(), 0.0f);
    dryPos = 0;

    if (oversampling != nullptr)
        oversampling->reset();

    activity.store(0.0f, std::memory_order_relaxed);
}

double StudioDrivePlugin::getLatencySeconds()
{
    return audioSampleRate > 0.0 ? static_cast<double>(latencySamples) / audioSampleRate : 0.0;
}

float StudioDrivePlugin::transferSample(int mode, float driveNorm, float x) noexcept
{
    // Single-sample callers (the editor curve preview) compute the level count here; the
    // audio block computes it once per block.
    return transferSample(mode, driveNorm, x,
                          std::pow(2.0f, std::max(3.0f,
                                                      16.0f - std::clamp(driveNorm, 0.0f, 1.0f) * 12.0f)));
}

float StudioDrivePlugin::transferSample(int mode, float driveNorm, float x, float crushLevels) noexcept
{
    // Plain curve with no ADAA: the same law as the audio path, sample by sample.
    const double d = std::clamp(static_cast<double>(driveNorm), 0.0, 1.0);
    if (d <= 1.0e-5 || x == 0.0f)
        return x;

    if (mode == kModeTube || mode == kModeTape || mode == kModeConsole) {
        const DriveLaw law = driveLaw(mode, d);
        return static_cast<float>(law.outScale * shapeCurve(mode, law.bias, law.biasTanh, law.gain * x));
    }

    return static_cast<float>(crushSample(x, d, crushLevels));
}

StudioDrivePlugin::Targets StudioDrivePlugin::readTargets() const
{
    Targets t;
    t.mode = getCurrentMode();

    const double drive = driveParam != nullptr ? driveParam->getCurrentValue() : 28.0f;
    t.drive = std::clamp(drive * 0.01, 0.0, 1.0);

    const double tone = toneParam != nullptr ? toneParam->getCurrentValue() : 10000.0f;
    t.toneOct = std::log2(std::clamp(tone, 800.0, audioSampleRate * 0.45));

    const double lowCut = lowCutParam != nullptr ? lowCutParam->getCurrentValue() : 40.0f;
    t.lowCutOct = std::log2(std::clamp(lowCut, 20.0, 400.0));

    const double outputDb = outputParam != nullptr ? outputParam->getCurrentValue() : 0.0f;
    t.outGain = juce::Decibels::decibelsToGain(std::clamp(outputDb, -18.0, 12.0));

    const double mix = mixParam != nullptr ? mixParam->getCurrentValue() : 100.0f;
    t.mix = std::clamp(mix * 0.01, 0.0, 1.0);

    t.enabled = isEnabled() ? 1.0 : 0.0;
    return t;
}

void StudioDrivePlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    KANTUS_ZONE("Studio Drive applyToBuffer");
    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0 || fc.destBuffer->getNumChannels() <= 0)
        return;

    if (oversampling == nullptr || maxBlockSamples <= 0)
        return;

    juce::ScopedNoDenormals noDenormals;

    auto& buffer = *fc.destBuffer;
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    Targets targets = readTargets();
    if (targets.mode == kModeBitcrush) {
        // The level count is one pow per call, from the target drive (see the report).
        tests::countPowCall();
        targets.crushLevels = std::pow(2.0, std::max(3.0, 16.0 - targets.drive * 12.0));
    }

    float* ch0 = buffer.getWritePointer(0, startSample);
    float* ch1 = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    // Long blocks are split so every buffer sized in initialise is large enough.
    for (int offset = 0; offset < numSamples; offset += maxBlockSamples) {
        const int chunk = std::min(maxBlockSamples, numSamples - offset);
        processChunk(ch0 + offset, ch1 != nullptr ? ch1 + offset : nullptr, chunk, targets);
    }
}

void StudioDrivePlugin::processChunk(float* left, float* right, int numSamples, const Targets& targets)
{
    const int mode = targets.mode;
    const double rate = audioSampleRate;

    // Settled bypass fast path: keep dryRing populated for constant PDC latency and clear
    // wet state once on entry so re-enabling never replays an old tail.
    if (targets.enabled == 0.0 && enableLevel == 0.0) {
        if (! skippedBypass) {
            hpState.fill(0.0);
            lpState.fill(0.0);
            dcInput.fill(0.0);
            dcOutput.fill(0.0);
            holdSample.fill(0.0);
            holdCounter = 0.0;
            holdEngaged = false;
            adaaPrevU.fill(0.0);
            adaaPrevF.fill(0.0);
            adaaValid = { false, false };
            adaaMode = -1;
            adaaBias = -1.0;
            oversampling->reset();
            skippedBypass = true;
        }
        bypassWarmupRemaining = latencySamples;

        const double targetGate = targets.drive > 0.0 ? 1.0 : 0.0;
        for (int i = 0; i < numSamples; ++i) {
            smoothDrive = smoothToward(smoothDrive, targets.drive, smoothCoeff10ms);
            smoothToneOct = smoothToward(smoothToneOct, targets.toneOct, smoothCoeff20ms);
            smoothLowCutOct = smoothToward(smoothLowCutOct, targets.lowCutOct, smoothCoeff20ms);
            smoothOutGain = smoothToward(smoothOutGain, targets.outGain, smoothCoeff10ms);
            smoothMix = smoothToward(smoothMix, targets.mix, smoothCoeff10ms);
            gateLevel = fadeToward(gateLevel, targetGate, gateStep);

            const float inLeft = std::isfinite(left[i]) ? left[i] : 0.0f;
            const float inRight = (right != nullptr && std::isfinite(right[i])) ? right[i] : inLeft;
            const int readIdx = (dryPos - latencySamples) & dryMask;
            const int writeIdx = dryPos & dryMask;
            left[i] = dryRing[0][static_cast<size_t>(readIdx)];
            dryRing[0][static_cast<size_t>(writeIdx)] = inLeft;
            const float outRight = dryRing[1][static_cast<size_t>(readIdx)];
            dryRing[1][static_cast<size_t>(writeIdx)] = inRight;
            if (right != nullptr)
                right[i] = outRight;
            dryPos = (dryPos + 1) & dryMask;
        }

        activity.store(0.0f, std::memory_order_relaxed);
        return;
    }
    skippedBypass = false;

    // Pass A, per base-rate sample: smoothers, fades, shaper constants, the low cut and the
    // dry path delayed by the oversampler latency.
    DriveLaw law;
    double lawDrive = -1.0; // no drive value yet: the first sample computes the law
    for (int i = 0; i < numSamples; ++i) {
        smoothDrive = smoothToward(smoothDrive, targets.drive, smoothCoeff10ms);
        smoothToneOct = smoothToward(smoothToneOct, targets.toneOct, smoothCoeff20ms);
        smoothLowCutOct = smoothToward(smoothLowCutOct, targets.lowCutOct, smoothCoeff20ms);
        smoothOutGain = smoothToward(smoothOutGain, targets.outGain, smoothCoeff10ms);
        smoothMix = smoothToward(smoothMix, targets.mix, smoothCoeff10ms);
        gateLevel = fadeToward(gateLevel, targets.drive > 0.0 ? 1.0 : 0.0, gateStep);
        // After leaving settled bypass (which cleared the 8x FIR pipeline), keep output pure dry
        // while the oversampler refills with live audio so the fade-in starts smoothly at latencySamples.
        if (targets.enabled > 0.0 && bypassWarmupRemaining > 0) {
            --bypassWarmupRemaining;
            enableLevel = 0.0;
        } else {
            enableLevel = fadeToward(enableLevel, targets.enabled, gateStep);
        }

        SampleParams& p = sampleParams[static_cast<size_t>(i)];
        p.drive = smoothDrive;
        p.outGain = smoothOutGain;
        p.mix = smoothMix;
        p.gate = gateLevel;
        p.enable = enableLevel;
        if (smoothToneOct != cachedToneOct) {
            cachedToneOct = smoothToneOct;
            cachedLpAlpha = 1.0 - std::exp(-kTwoPi * std::exp2(smoothToneOct) / rate);
        }
        if (smoothLowCutOct != cachedLowCutOct) {
            cachedLowCutOct = smoothLowCutOct;
            cachedHpAlpha = 1.0 - std::exp(-kTwoPi * std::exp2(smoothLowCutOct) / rate);
        }
        p.lpAlpha = cachedLpAlpha;
        p.hpAlpha = cachedHpAlpha;
        // The hold is a time: (1 + 14 d) / 48000 s, in base-rate samples.
        p.crushHold = (1.0 + 14.0 * smoothDrive) * rate / 48000.0;

        // The law's constants change only while the drive glides; a settled drive costs one tanh(bias)
        // per chunk.
        if (smoothDrive != lawDrive) {
            if (mode == kModeTube)
                tests::countTanhCall(); // tanh(bias)
            law = driveLaw(mode, smoothDrive);
            lawDrive = smoothDrive;
        }
        p.gain = law.gain;
        p.bias = law.bias;
        p.biasTanh = law.biasTanh;
        p.outScale = law.outScale;

        // A mono buffer is processed as identical left and right channels; only channel 0 is written back.
        const double inLeft = std::isfinite(left[i]) ? static_cast<double>(left[i]) : 0.0;
        const double inRight = (right != nullptr && std::isfinite(right[i])) ? static_cast<double>(right[i]) : inLeft;
        const std::array<double, 2> in { inLeft, inRight };

        for (size_t ch = 0; ch < 2; ++ch) {
            hpState[ch] += p.hpAlpha * (in[ch] - hpState[ch]);
            hpBuffer[ch][static_cast<size_t>(i)] = static_cast<float>(in[ch] - hpState[ch]);

            // The dry path reads the input from latencySamples ago, so Mix stays aligned with the wet path.
            auto& ring = dryRing[ch];
            dryBuffer[ch][static_cast<size_t>(i)] = ring[static_cast<size_t>((dryPos - latencySamples) & dryMask)];
            ring[static_cast<size_t>(dryPos & dryMask)] = static_cast<float>(in[ch]);
        }
        dryPos = (dryPos + 1) & dryMask;
    }

    // Upsample the low-cut output to 8x.
    std::array<float*, 2> hpPointers { hpBuffer[0].data(), hpBuffer[1].data() };
    juce::dsp::AudioBlock<float> hpBlock(hpPointers.data(), 2, static_cast<size_t>(numSamples));
    juce::dsp::AudioBlock<float> upBlock = oversampling->processSamplesUp(hpBlock);

    // Pass C, 8x: the shaper with ADAA1 and the drive gate. Bitcrush works at the base rate.
    if (mode != kModeBitcrush) {
        std::array<float*, 2> up { upBlock.getChannelPointer(0), upBlock.getChannelPointer(1) };

        const auto runMode = [&]<int Mode>() noexcept {
            for (int i = 0; i < numSamples; ++i) {
                const SampleParams& p = sampleParams[static_cast<size_t>(i)];

                // Gate off: exact bypass of the shaper, and no ADAA history is kept.
                if (p.gate <= 0.0) {
                    adaaValid = { false, false };
                    continue;
                }

                // The antiderivative depends on the mode and, for tube, on the bias. When either
                // changes, the cached F of the previous sample is recomputed with the new curve.
                const bool keyChanged = Mode != adaaMode || p.bias != adaaBias;
                adaaMode = Mode;
                adaaBias = p.bias;

                for (size_t ch = 0; ch < 2; ++ch) {
                    if (keyChanged && adaaValid[ch])
                        adaaPrevF[ch] = antiderivative(Mode, p.bias, p.biasTanh, adaaPrevU[ch]);

                    double prevU = adaaPrevU[ch];
                    double prevF = adaaPrevF[ch];
                    bool valid = adaaValid[ch];

                    for (int k = 0; k < kOversampleRatio; ++k) {
                        float& sample = up[ch][static_cast<size_t>(kOversampleRatio * i + k)];
                        const double x = static_cast<double>(sample);
                        const double u = p.gain * x;
                        const double fu = antiderivative(Mode, p.bias, p.biasTanh, u);

                        double y;
                        if (! valid) {
                            y = shapeCurve(Mode, p.bias, p.biasTanh, u);
                        } else {
                            const double du = u - prevU;
                            if (std::abs(du) < kAdaaEpsilon)
                                y = shapeCurve(Mode, p.bias, p.biasTanh, 0.5 * (u + prevU));
                            else
                                y = (fu - prevF) / du;
                        }

                        prevU = u;
                        prevF = fu;
                        valid = true;

                        const double shaped = p.outScale * y;
                        const double out = x + p.gate * (shaped - x);
                        sample = static_cast<float>(std::isfinite(out) ? out : x);
                    }

                    adaaPrevU[ch] = prevU;
                    adaaPrevF[ch] = prevF;
                    adaaValid[ch] = valid;
                }
            }
        };

        switch (mode) {
            case kModeTube:    runMode.template operator()<kModeTube>(); break;
            case kModeTape:    runMode.template operator()<kModeTape>(); break;
            case kModeConsole: runMode.template operator()<kModeConsole>(); break;
            default:           break;
        }
    }

    // Downsample back to the base rate: the wet path is now latencySamples behind the input.
    std::array<float*, 2> wetPointers { wetBuffer[0].data(), wetBuffer[1].data() };
    juce::dsp::AudioBlock<float> wetBlock(wetPointers.data(), 2, static_cast<size_t>(numSamples));
    oversampling->processSamplesDown(wetBlock);

    // Pass E, per base-rate sample: bitcrush, DC blocker, tone low-pass, output gain, Mix and the
    // plugin enable fade.
    float peak = 0.0f;
    for (int i = 0; i < numSamples; ++i) {
        const SampleParams& p = sampleParams[static_cast<size_t>(i)];

        bool refreshHold = false;
        if (mode == kModeBitcrush && p.crushHold > 1.25) {
            if (! holdEngaged) {
                // The hold starts on this sample: take it now. Holding the value left from the last
                // time the hold ran was a step of up to the signal's full swing (T5, 2026-12-08).
                holdEngaged = true;
                holdCounter = 0.0;
                refreshHold = true;
            } else {
                holdCounter += 1.0;
                if (holdCounter >= p.crushHold) {
                    holdCounter -= p.crushHold;
                    refreshHold = true;
                }
            }
        } else {
            holdEngaged = false;
        }

        for (size_t ch = 0; ch < 2; ++ch) {
            const double dry = static_cast<double>(dryBuffer[ch][static_cast<size_t>(i)]);
            double wet = static_cast<double>(wetBuffer[ch][static_cast<size_t>(i)]);

            if (mode == kModeBitcrush) {
                double crushed;
                if (p.crushHold > 1.25) {
                    if (refreshHold)
                        holdSample[ch] = crushSample(wet, p.drive, targets.crushLevels);
                    crushed = wet == 0.0 ? 0.0 : holdSample[ch];
                } else {
                    crushed = crushSample(wet, p.drive, targets.crushLevels);
                }
                wet += p.gate * (crushed - wet);
            }

            const double blocked = wet - dcInput[ch] + dcR * dcOutput[ch];
            dcInput[ch] = wet;
            dcOutput[ch] = blocked;

            lpState[ch] += p.lpAlpha * (blocked - lpState[ch]);
            const double toned = lpState[ch] * p.outGain;
            const double mixed = dry * (1.0 - p.mix) + toned * p.mix;
            const double output = dry + p.enable * (mixed - dry);

            peak = std::max(peak, static_cast<float>(std::abs(p.enable * (mixed - dry))));

            const float value = std::isfinite(output) ? static_cast<float>(output) : 0.0f;
            if (ch == 0)
                left[i] = value;
            else if (right != nullptr)
                right[i] = value;
        }
    }

    activity.store(std::clamp(peak, 0.0f, 1.0f), std::memory_order_relaxed);
}

void StudioDrivePlugin::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void StudioDrivePlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, modeValue, driveValue, toneValue, lowCutValue, outputValue, mixValue);
    for (auto* param : getAutomatableParameters())
        if (param != nullptr)
            param->updateFromAttachedValue();
}

int StudioDrivePlugin::getCurrentMode() const noexcept
{
    const float raw = modeParam != nullptr ? modeParam->getCurrentValue() : 0.0f;
    return juce::jlimit(0, kNumModes - 1, juce::roundToInt(raw));
}

} // namespace kantus
