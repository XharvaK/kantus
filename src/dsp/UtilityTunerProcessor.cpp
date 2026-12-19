#include "dsp/UtilityTunerProcessor.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr float kMinGainDb = -36.0f;
constexpr float kMaxGainDb = 24.0f;
constexpr float kMinWidth = 0.0f;
constexpr float kMaxWidth = 2.0f;

const juce::Identifier kGainDbId("gainDb");
const juce::Identifier kPolarityInvertId("polarityInvert");
const juce::Identifier kWidthId("width");
const juce::Identifier kMonoSumId("monoSum");

bool canMutateValueTreeSafely() noexcept
{
    auto* mm = juce::MessageManager::getInstanceWithoutCreating();
    return mm == nullptr || mm->isThisTheMessageThread();
}

float sanitizeFloat(float v, float fallback, float lo, float hi) noexcept
{
    return std::clamp(std::isfinite(v) ? v : fallback, lo, hi);
}

} // namespace

const char* UtilityTunerPlugin::xmlTypeName = "kantusUtilityTuner";

UtilityTunerPlugin::UtilityTunerPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    clearPitchBuffer();
    loadFromValueTree(state);

    if (info.isNewPlugin && canMutateValueTreeSafely())
        writeAllToValueTree(nullptr);
}

UtilityTunerPlugin::~UtilityTunerPlugin()
{
    notifyListenersOfDeletion();
}

void UtilityTunerPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    audioSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0) ? info.sampleRate : 48000.0;
    activeSampleRate.store(audioSampleRate, std::memory_order_relaxed);
    smoothAlpha = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.005 * audioSampleRate)));
    bypassCrossfade.prepare(audioSampleRate, info.blockSizeSamples);
    reset();
}

void UtilityTunerPlugin::deinitialise()
{
    reset();
}

void UtilityTunerPlugin::reset()
{
    const float gLin = juce::Decibels::decibelsToGain(gainDb.load(std::memory_order_relaxed));
    const float sign = polarityInvert.load(std::memory_order_relaxed) ? -1.0f : 1.0f;
    smoothedGainLinear = gLin * sign;
    smoothedWidth = width.load(std::memory_order_relaxed);
    clearPitchBuffer();
    bypassCrossfade.reset(isEnabled());
}

void UtilityTunerPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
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
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = fc.bufferNumSamples;
    const int startSample = fc.bufferStartSample;

    if (! bypassCrossfade.isSettledEnabled(enabled))
        bypassCrossfade.captureDry(buffer, startSample, numSamples, numChannels);

    const float targetGainDb = gainDb.load(std::memory_order_relaxed);
    const float targetSign = polarityInvert.load(std::memory_order_relaxed) ? -1.0f : 1.0f;
    const float targetGain = (targetGainDb == 0.0f ? 1.0f : juce::Decibels::decibelsToGain(targetGainDb)) * targetSign;
    const float targetWidth = width.load(std::memory_order_relaxed);
    const bool sumToMono = monoSum.load(std::memory_order_relaxed);
    const bool capturePitch = tunerReaders.load(std::memory_order_relaxed) > 0;

    if (! capturePitch && ! sumToMono && targetGain == 1.0f && smoothedGainLinear == 1.0f
        && targetWidth == 1.0f && smoothedWidth == 1.0f && bypassCrossfade.isSettledEnabled(enabled))
        return;

    float* ch0 = buffer.getWritePointer(0, startSample);
    float* ch1 = numChannels > 1 ? buffer.getWritePointer(1, startSample) : nullptr;

    std::uint32_t writePos = capturePitch ? pitchWritePos.load(std::memory_order_relaxed) : 0u;
    constexpr std::uint32_t kMask = static_cast<std::uint32_t>(kPitchBufferSize - 1);

    for (int i = 0; i < numSamples; ++i) {
        float l = std::isfinite(ch0[i]) ? ch0[i] : 0.0f;
        float r = ch1 != nullptr ? (std::isfinite(ch1[i]) ? ch1[i] : 0.0f) : l;

        // Capture pre-gain sanitized mono signal for lock-free pitch tracker only while a view is open.
        const float monoIn = ch1 != nullptr ? 0.5f * (l + r) : l;
        if (capturePitch) {
            pitchRing[static_cast<size_t>(writePos & kMask)].store(monoIn, std::memory_order_relaxed);
            ++writePos;
        }

        smoothedGainLinear += smoothAlpha * (targetGain - smoothedGainLinear);
        smoothedWidth += smoothAlpha * (targetWidth - smoothedWidth);

        if (ch1 != nullptr) {
            if (sumToMono) {
                const float out = monoIn * smoothedGainLinear;
                const float clean = (std::isfinite(out) && out != 0.0f) ? out : 0.0f;
                ch0[i] = clean;
                ch1[i] = clean;
            } else {
                const float mid = 0.5f * (l + r);
                const float side = 0.5f * (l - r) * smoothedWidth;
                const float outL = (mid + side) * smoothedGainLinear;
                const float outR = (mid - side) * smoothedGainLinear;
                ch0[i] = (std::isfinite(outL) && outL != 0.0f) ? outL : 0.0f;
                ch1[i] = (std::isfinite(outR) && outR != 0.0f) ? outR : 0.0f;
            }
        } else {
            const float out = l * smoothedGainLinear;
            ch0[i] = (std::isfinite(out) && out != 0.0f) ? out : 0.0f;
        }
    }

    if (capturePitch)
        pitchWritePos.store(writePos, std::memory_order_release);

    bypassCrossfade.apply(buffer, startSample, numSamples, numChannels, enabled);
}

void UtilityTunerPlugin::setGainDb(float db)
{
    const float v = sanitizeFloat(db, 0.0f, kMinGainDb, kMaxGainDb);
    gainDb.store(v, std::memory_order_relaxed);
    setPropertySafely(kGainDbId, v, getUndoManager());
}

void UtilityTunerPlugin::setPolarityInvert(bool invert)
{
    polarityInvert.store(invert, std::memory_order_relaxed);
    setPropertySafely(kPolarityInvertId, invert, getUndoManager());
}

void UtilityTunerPlugin::setWidth(float stereoWidth)
{
    const float v = sanitizeFloat(stereoWidth, 1.0f, kMinWidth, kMaxWidth);
    width.store(v, std::memory_order_relaxed);
    setPropertySafely(kWidthId, v, getUndoManager());
}

void UtilityTunerPlugin::setMonoSum(bool mono)
{
    monoSum.store(mono, std::memory_order_relaxed);
    setPropertySafely(kMonoSumId, mono, getUndoManager());
}

UtilityTunerPlugin::TunerReading UtilityTunerPlugin::getTunerReading() const noexcept
{
    TunerReading reading;

    const double srRaw = activeSampleRate.load(std::memory_order_relaxed);
    const double sr = (std::isfinite(srRaw) && srRaw >= 8000.0) ? srRaw : 48000.0;

    // Copy the latest kPitchBufferSize samples from the lock-free ring buffer.
    std::array<float, static_cast<size_t>(kPitchBufferSize)> raw {};
    const std::uint32_t writePos = pitchWritePos.load(std::memory_order_acquire);
    constexpr std::uint32_t kMask = static_cast<std::uint32_t>(kPitchBufferSize - 1);

    for (int i = 0; i < kPitchBufferSize; ++i) {
        const std::uint32_t idx = (writePos - static_cast<std::uint32_t>(kPitchBufferSize) + static_cast<std::uint32_t>(i)) & kMask;
        const float s = pitchRing[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
        raw[static_cast<size_t>(i)] = std::isfinite(s) ? s : 0.0f;
    }

    // Decimate to ~24 kHz for fast, wide-range vocal YIN coarse lag search.
    constexpr int kDecimWindow = 1024;
    constexpr int kHalfWindow = kDecimWindow / 2;
    const int decim = std::clamp(static_cast<int>(std::round(sr / 24000.0)), 1, 4);
    const int fullWindow = kDecimWindow * decim;
    const int startOffset = kPitchBufferSize - fullWindow;
    const double effectiveSr = sr / static_cast<double>(decim);

    std::array<float, static_cast<size_t>(kDecimWindow)> decimated {};
    double mean = 0.0;
    const float invDecim = 1.0f / static_cast<float>(decim);
    for (int i = 0; i < kDecimWindow; ++i) {
        float acc = 0.0f;
        const int base = startOffset + i * decim;
        for (int k = 0; k < decim; ++k)
            acc += raw[static_cast<size_t>(base + k)];
        const float v = acc * invDecim;
        decimated[static_cast<size_t>(i)] = v;
        mean += static_cast<double>(v);
    }
    mean /= static_cast<double>(kDecimWindow);

    double sumSq = 0.0;
    const float meanF = static_cast<float>(mean);
    for (int i = 0; i < kDecimWindow; ++i) {
        const float centered = decimated[static_cast<size_t>(i)] - meanF;
        decimated[static_cast<size_t>(i)] = centered;
        sumSq += static_cast<double>(centered) * static_cast<double>(centered);
    }

    const double rms = std::sqrt(sumSq / static_cast<double>(kDecimWindow));
    if (!std::isfinite(rms) || rms < 0.003) // ~ -50 dBFS silence / noise floor gate
        return reading;

    // Vocal/instrument range: ~60 Hz (B1) to ~1200 Hz (D6).
    const int minLag = std::max(2, static_cast<int>(std::floor(effectiveSr / 1200.0)));
    const int maxLag = std::min(kHalfWindow - 2, static_cast<int>(std::ceil(effectiveSr / 60.0)));
    if (maxLag <= minLag)
        return reading;

    // Cumulative Mean Normalized Difference Function (YIN).
    std::array<float, static_cast<size_t>(kHalfWindow)> cmndf {};
    cmndf[0] = 1.0f;

    double runningSum = 0.0;
    for (int tau = 1; tau <= maxLag; ++tau) {
        double diffSum = 0.0;
        for (int j = 0; j < kHalfWindow; ++j) {
            const double d = static_cast<double>(decimated[static_cast<size_t>(j)])
                           - static_cast<double>(decimated[static_cast<size_t>(j + tau)]);
            diffSum += d * d;
        }
        runningSum += diffSum;
        cmndf[static_cast<size_t>(tau)] = (runningSum > 1e-12)
            ? static_cast<float>((diffSum * static_cast<double>(tau)) / runningSum)
            : 1.0f;
    }

    // Select first dip below the strict YIN periodicity threshold, or fallback to strong global dip.
    constexpr float kStrictThreshold = 0.15f;
    constexpr float kFallbackThreshold = 0.25f;

    int bestCoarseLag = -1;
    for (int tau = minLag; tau <= maxLag; ++tau) {
        if (cmndf[static_cast<size_t>(tau)] < kStrictThreshold) {
            while (tau + 1 <= maxLag && cmndf[static_cast<size_t>(tau + 1)] < cmndf[static_cast<size_t>(tau)])
                ++tau;
            bestCoarseLag = tau;
            break;
        }
    }

    if (bestCoarseLag < 0) {
        float bestVal = kFallbackThreshold;
        for (int tau = minLag; tau <= maxLag; ++tau) {
            if (cmndf[static_cast<size_t>(tau)] < bestVal) {
                bestVal = cmndf[static_cast<size_t>(tau)];
                bestCoarseLag = tau;
            }
        }
    }

    if (bestCoarseLag < 0)
        return reading;

    // Fine refinement at full sample rate around bestCoarseLag * decim + parabolic interpolation.
    const int fullHalf = fullWindow / 2;
    const int centerLag = bestCoarseLag * decim;
    const int radius = decim + 2;
    const int fineMin = std::max(2, centerLag - radius);
    const int fineMax = std::min(fullHalf - 2, centerLag + radius);

    constexpr int kMaxFineSpan = 32;
    std::array<double, kMaxFineSpan> fineDiff {};
    const int fineCount = std::min(kMaxFineSpan, fineMax - fineMin + 1);
    if (fineCount <= 0)
        return reading;

    int bestFineIdx = 0;
    double bestFineVal = 1e30;

    for (int k = 0; k < fineCount; ++k) {
        const int tau = fineMin + k;
        double diffSum = 0.0;
        for (int j = 0; j < fullHalf; ++j) {
            const double d = static_cast<double>(raw[static_cast<size_t>(startOffset + j)])
                           - static_cast<double>(raw[static_cast<size_t>(startOffset + j + tau)]);
            diffSum += d * d;
        }
        fineDiff[static_cast<size_t>(k)] = diffSum;
        if (diffSum < bestFineVal) {
            bestFineVal = diffSum;
            bestFineIdx = k;
        }
    }

    double exactLag = static_cast<double>(fineMin + bestFineIdx);
    if (bestFineIdx > 0 && bestFineIdx + 1 < fineCount) {
        const double y0 = fineDiff[static_cast<size_t>(bestFineIdx - 1)];
        const double y1 = fineDiff[static_cast<size_t>(bestFineIdx)];
        const double y2 = fineDiff[static_cast<size_t>(bestFineIdx + 1)];
        const double denom = 2.0 * (y0 - 2.0 * y1 + y2);
        if (std::abs(denom) > 1e-12) {
            const double delta = std::clamp((y0 - y2) / denom, -0.5, 0.5);
            exactLag += delta;
        }
    }

    if (exactLag <= 1.0)
        return reading;

    const double detectedHz = sr / exactLag;
    if (!std::isfinite(detectedHz) || detectedHz < 55.0 || detectedHz > 1300.0)
        return reading;

    const double midiFloat = 69.0 + 12.0 * std::log2(detectedHz / 440.0);
    const int midiNote = std::clamp(static_cast<int>(std::lround(midiFloat)), 0, 127);
    const double cents = std::clamp((midiFloat - static_cast<double>(midiNote)) * 100.0, -50.0, 50.0);

    reading.valid = true;
    reading.freqHz = static_cast<float>(detectedHz);
    reading.midiNote = midiNote;
    reading.centsOffset = static_cast<float>(cents);
    return reading;
}

juce::String UtilityTunerPlugin::midiNoteToName(int midiNote)
{
    const int clamped = std::clamp(midiNote, 0, 127);
    return juce::MidiMessage::getMidiNoteName(clamped, true, true, 4);
}

void UtilityTunerPlugin::flushPluginStateToValueTree()
{
    if (canMutateValueTreeSafely())
        writeAllToValueTree(nullptr);

    te::Plugin::flushPluginStateToValueTree();
}

void UtilityTunerPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    loadFromValueTree(v);

    if (canMutateValueTreeSafely())
        writeAllToValueTree(getUndoManager());
}

void UtilityTunerPlugin::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& prop)
{
    if (!updatingValueTree && tree == state) {
        if (prop == kGainDbId)
            gainDb.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), 0.0f, kMinGainDb, kMaxGainDb), std::memory_order_relaxed);
        else if (prop == kPolarityInvertId)
            polarityInvert.store(static_cast<bool>(state.getProperty(prop)), std::memory_order_relaxed);
        else if (prop == kWidthId)
            width.store(sanitizeFloat(static_cast<float>(state.getProperty(prop)), 1.0f, kMinWidth, kMaxWidth), std::memory_order_relaxed);
        else if (prop == kMonoSumId)
            monoSum.store(static_cast<bool>(state.getProperty(prop)), std::memory_order_relaxed);
    }

    te::Plugin::valueTreePropertyChanged(tree, prop);
}

void UtilityTunerPlugin::writeAllToValueTree(juce::UndoManager* um)
{
    updatingValueTree = true;
    state.setProperty(kGainDbId, gainDb.load(std::memory_order_relaxed), um);
    state.setProperty(kPolarityInvertId, polarityInvert.load(std::memory_order_relaxed), um);
    state.setProperty(kWidthId, width.load(std::memory_order_relaxed), um);
    state.setProperty(kMonoSumId, monoSum.load(std::memory_order_relaxed), um);
    updatingValueTree = false;
}

void UtilityTunerPlugin::loadFromValueTree(const juce::ValueTree& sourceTree)
{
    if (!sourceTree.isValid())
        return;

    if (sourceTree.hasProperty(kGainDbId))
        gainDb.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kGainDbId)), 0.0f, kMinGainDb, kMaxGainDb), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kPolarityInvertId))
        polarityInvert.store(static_cast<bool>(sourceTree.getProperty(kPolarityInvertId)), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kWidthId))
        width.store(sanitizeFloat(static_cast<float>(sourceTree.getProperty(kWidthId)), 1.0f, kMinWidth, kMaxWidth), std::memory_order_relaxed);
    if (sourceTree.hasProperty(kMonoSumId))
        monoSum.store(static_cast<bool>(sourceTree.getProperty(kMonoSumId)), std::memory_order_relaxed);
}

void UtilityTunerPlugin::setPropertySafely(const juce::Identifier& id, const juce::var& value, juce::UndoManager* um)
{
    if (!canMutateValueTreeSafely())
        return;

    updatingValueTree = true;
    state.setProperty(id, value, um);
    updatingValueTree = false;
}

void UtilityTunerPlugin::clearPitchBuffer() noexcept
{
    for (auto& slot : pitchRing)
        slot.store(0.0f, std::memory_order_relaxed);
    pitchWritePos.store(0u, std::memory_order_release);
}

} // namespace kantus
