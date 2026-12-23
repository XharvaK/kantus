#include "engine/AudioToMidiEngine.h"

#include "engine/BeatCount.h"
#include "engine/SongSketch.h"
#include "engine/SungRhythm.h"

#include "engine/OnnxRuntimeBridge.h"
#include "engine/SmartTempo.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numeric>

namespace kantus {

namespace {

constexpr double kSwiftF0SampleRate = 16000.0;
constexpr int kSwiftF0HopSamples = 256;
constexpr double kBeatThisSampleRate = 22050.0;
constexpr double kBeatThisHop = 441.0;
constexpr double kHeardLate = 0.01; // seconds after a beat starts that the beat model hears it, on 24 guitar parts
constexpr double kBasicPitchSampleRate = 22050.0;
constexpr int kBasicPitchWindowSamples = 43844;
constexpr int kBasicPitchOverlapSamples = 7680; // 30 * 256 samples (~0.348s overlap)

float sigmoid(float x) noexcept
{
    if (x >= 0.0f) {
        const float z = std::exp(-x);
        return 1.0f / (1.0f + z);
    }
    const float z = std::exp(x);
    return z / (1.0f + z);
}

bool containsIgnoreCase(const juce::String& haystack, const juce::String& needle)
{
    return haystack.toLowerCase().contains(needle.toLowerCase());
}

/** Downsamples or upsamples to mono float vector using linear interpolation with a
    two-stage low-pass anti-aliasing filter when downsampling. */
std::vector<float> toMonoResampled(const juce::AudioBuffer<float>& buffer,
                                   double sourceRate,
                                   double targetRate)
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0 || sourceRate <= 0.0 || targetRate <= 0.0)
        return {};

    std::vector<float> mono(static_cast<std::size_t>(numSamples), 0.0f);
    const float invCh = 1.0f / static_cast<float>(numChannels);
    for (int ch = 0; ch < numChannels; ++ch) {
        const float* src = buffer.getReadPointer(ch);
        for (int i = 0; i < numSamples; ++i)
            mono[static_cast<std::size_t>(i)] += src[i] * invCh;
    }

    if (std::abs(sourceRate - targetRate) < 1.0)
        return mono;

    // Gentle 2nd-order Butterworth low-pass before decimation to prevent aliasing.
    if (targetRate < sourceRate) {
        const double cutoff = std::min(0.45 * targetRate, 0.45 * sourceRate);
        const auto coeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass(sourceRate, static_cast<float>(cutoff));
        juce::dsp::IIR::Filter<float> lp1;
        juce::dsp::IIR::Filter<float> lp2;
        lp1.coefficients = coeffs;
        lp2.coefficients = coeffs;
        for (float& s : mono) {
            s = lp2.processSample(lp1.processSample(s));
        }
    }

    const double ratio = targetRate / sourceRate;
    const int outCount = std::max(1, static_cast<int>(std::llround(static_cast<double>(numSamples) * ratio)));
    std::vector<float> out(static_cast<std::size_t>(outCount), 0.0f);
    const double step = sourceRate / targetRate;

    for (int i = 0; i < outCount; ++i) {
        const double srcPos = static_cast<double>(i) * step;
        const int i0 = std::clamp(static_cast<int>(srcPos), 0, numSamples - 1);
        const int i1 = std::min(i0 + 1, numSamples - 1);
        const float frac = static_cast<float>(srcPos - static_cast<double>(i0));
        out[static_cast<std::size_t>(i)] = mono[static_cast<std::size_t>(i0)]
                                           + frac * (mono[static_cast<std::size_t>(i1)] - mono[static_cast<std::size_t>(i0)]);
    }
    return out;
}

/** Native C++20 YIN/CMNDF pitch extractor at 16 kHz for DSP fallback. */
std::vector<PitchFrame> extractPitchYin(const std::vector<float>& mono16k,
                                        const AudioToMidiOptions& options,
                                        const std::function<bool()>& shouldAbort = {})
{
    std::vector<PitchFrame> frames;
    constexpr int kWinSize = 1024;
    constexpr int kHop = kSwiftF0HopSamples;
    if (static_cast<int>(mono16k.size()) < kWinSize)
        return frames;

    const int tauMin = std::max(4, static_cast<int>(std::floor(kSwiftF0SampleRate / std::max(60.0, options.maxPitchHz))));
    const int tauMax = std::min(kWinSize / 2, static_cast<int>(std::ceil(kSwiftF0SampleRate / std::max(30.0, options.minPitchHz))));
    if (tauMax <= tauMin + 2)
        return frames;

    std::vector<double> diff(static_cast<std::size_t>(tauMax + 1), 0.0);
    std::vector<double> cmndf(static_cast<std::size_t>(tauMax + 1), 1.0);

    for (int start = 0; start + kWinSize <= static_cast<int>(mono16k.size()); start += kHop) {
        if (shouldAbort && shouldAbort())
            return {};
        double sumSq = 0.0;
        for (int i = 0; i < kWinSize; ++i) {
            const double x = mono16k[static_cast<std::size_t>(start + i)];
            sumSq += x * x;
        }
        const double rms = std::sqrt(sumSq / static_cast<double>(kWinSize));

        PitchFrame pf;
        pf.timeSeconds = (static_cast<double>(start) + 0.5 * static_cast<double>(kHop)) / kSwiftF0SampleRate;
        pf.rms = rms;

        if (rms < 0.004) {
            frames.push_back(pf);
            continue;
        }

        const int half = kWinSize / 2;
        double running = 0.0;
        cmndf[0] = 1.0;
        for (int tau = 1; tau <= tauMax; ++tau) {
            double d = 0.0;
            for (int j = 0; j < half; ++j) {
                const double delta = mono16k[static_cast<std::size_t>(start + j)]
                                     - mono16k[static_cast<std::size_t>(start + j + tau)];
                d += delta * delta;
            }
            diff[static_cast<std::size_t>(tau)] = d;
            running += d;
            cmndf[static_cast<std::size_t>(tau)] = running > 1.0e-12 ? (d * static_cast<double>(tau) / running) : 1.0;
        }

        int bestTau = -1;
        constexpr double kThreshold = 0.16;
        for (int tau = tauMin; tau <= tauMax; ++tau) {
            if (cmndf[static_cast<std::size_t>(tau)] < kThreshold) {
                while (tau + 1 <= tauMax
                       && cmndf[static_cast<std::size_t>(tau + 1)] < cmndf[static_cast<std::size_t>(tau)]) {
                    ++tau;
                }
                bestTau = tau;
                break;
            }
        }

        if (bestTau < 0) {
            double minVal = 1.0;
            for (int tau = tauMin; tau <= tauMax; ++tau) {
                if (cmndf[static_cast<std::size_t>(tau)] < minVal) {
                    minVal = cmndf[static_cast<std::size_t>(tau)];
                    bestTau = tau;
                }
            }
        }

        if (bestTau >= tauMin && bestTau <= tauMax) {
            double refined = static_cast<double>(bestTau);
            if (bestTau > tauMin && bestTau < tauMax) {
                const double y0 = cmndf[static_cast<std::size_t>(bestTau - 1)];
                const double y1 = cmndf[static_cast<std::size_t>(bestTau)];
                const double y2 = cmndf[static_cast<std::size_t>(bestTau + 1)];
                const double denom = 2.0 * (y0 - 2.0 * y1 + y2);
                if (std::abs(denom) > 1.0e-9)
                    refined += std::clamp((y0 - y2) / denom, -0.5, 0.5);
            }
            const double val = std::clamp(cmndf[static_cast<std::size_t>(bestTau)], 0.0, 1.0);
            pf.hz = kSwiftF0SampleRate / std::max(1.0, refined);
            pf.confidence = std::clamp(1.0 - val, 0.0, 1.0);
            if (pf.hz < options.minPitchHz || pf.hz > options.maxPitchHz) {
                pf.hz = 0.0;
                pf.confidence = 0.0;
            }
        }

        frames.push_back(pf);
    }

    return frames;
}

std::vector<double> computeSpectralFluxAtTimes16k(const std::vector<float>& mono16k,
                                                 const std::vector<PitchFrame>& frames,
                                                 const std::function<bool()>& shouldAbort = {})
{
    std::vector<double> flux(frames.size(), 0.0);
    if (mono16k.empty() || frames.empty())
        return flux;

    constexpr int kFftOrder = 10; // 1024 samples = 64 ms at 16 kHz
    constexpr int kFftSize = 1 << kFftOrder;
    juce::dsp::FFT fft(kFftOrder);
    std::vector<float> buf(static_cast<std::size_t>(kFftSize) * 2, 0.0f);
    std::vector<float> win(static_cast<std::size_t>(kFftSize), 0.0f);
    for (int i = 0; i < kFftSize; ++i) {
        win[static_cast<std::size_t>(i)] = 0.5f - 0.5f * std::cos(
            juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(kFftSize - 1));
    }

    std::vector<float> prevMag(static_cast<std::size_t>(kFftSize / 2), 0.0f);
    for (std::size_t f = 0; f < frames.size(); ++f) {
        if ((f & 31u) == 0u && shouldAbort && shouldAbort())
            return flux;
        const int center = static_cast<int>(std::llround(frames[f].timeSeconds * kSwiftF0SampleRate));
        const int start = center - kFftSize / 2;
        std::fill(buf.begin(), buf.end(), 0.0f);
        for (int i = 0; i < kFftSize; ++i) {
            const int idx = start + i;
            if (idx >= 0 && idx < static_cast<int>(mono16k.size()))
                buf[static_cast<std::size_t>(i)] = mono16k[static_cast<std::size_t>(idx)] * win[static_cast<std::size_t>(i)];
        }
        fft.performFrequencyOnlyForwardTransform(buf.data());
        double diffSum = 0.0;
        for (int bin = 1; bin < kFftSize / 2; ++bin) {
            const float m = std::log1p(buf[static_cast<std::size_t>(bin)]);
            const float delta = m - prevMag[static_cast<std::size_t>(bin)];
            if (delta > 0.0f)
                diffSum += static_cast<double>(delta);
            prevMag[static_cast<std::size_t>(bin)] = m;
        }
        flux[f] = diffSum;
    }
    return flux;
}

void populateSpectralFlux(std::vector<PitchFrame>& frames,
                          const std::vector<float>& mono16k,
                          const std::function<bool()>& shouldAbort = {})
{
    if (frames.empty() || mono16k.empty())
        return;
    const auto flux = computeSpectralFluxAtTimes16k(mono16k, frames, shouldAbort);
    for (std::size_t i = 0; i < frames.size(); ++i)
        frames[i].spectralFlux = flux[i];
}

std::vector<double> computeSpectralFlux16k(const std::vector<float>& mono16k,
                                           std::size_t numFrames,
                                           const std::function<bool()>& shouldAbort = {})
{
    std::vector<double> flux(numFrames, 0.0);
    constexpr int kFftOrder = 10; // 1024
    constexpr int kFftSize = 1 << kFftOrder;
    juce::dsp::FFT fft(kFftOrder);
    std::vector<float> buf(static_cast<std::size_t>(kFftSize) * 2, 0.0f);
    std::vector<float> win(static_cast<std::size_t>(kFftSize), 0.0f);
    for (int i = 0; i < kFftSize; ++i) {
        win[static_cast<std::size_t>(i)] = 0.5f - 0.5f * std::cos(
            juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(kFftSize - 1));
    }

    std::vector<float> prevMag(static_cast<std::size_t>(kFftSize / 2), 0.0f);
    for (std::size_t f = 0; f < numFrames; ++f) {
        if ((f & 31u) == 0u && shouldAbort && shouldAbort())
            return flux;
        const int center = static_cast<int>(f) * kSwiftF0HopSamples;
        const int start = center - kFftSize / 2;
        std::fill(buf.begin(), buf.end(), 0.0f);
        for (int i = 0; i < kFftSize; ++i) {
            const int idx = start + i;
            if (idx >= 0 && idx < static_cast<int>(mono16k.size()))
                buf[static_cast<std::size_t>(i)] = mono16k[static_cast<std::size_t>(idx)] * win[static_cast<std::size_t>(i)];
        }
        fft.performFrequencyOnlyForwardTransform(buf.data());
        double diffSum = 0.0;
        for (int bin = 1; bin < kFftSize / 2; ++bin) {
            const float m = std::log1p(buf[static_cast<std::size_t>(bin)]);
            const float delta = m - prevMag[static_cast<std::size_t>(bin)];
            if (delta > 0.0f)
                diffSum += static_cast<double>(delta);
            prevMag[static_cast<std::size_t>(bin)] = m;
        }
        flux[f] = diffSum;
    }
    return flux;
}

std::vector<double> pickProbabilityPeaks(const std::vector<float>& rawValues,
                                         double frameStepSeconds,
                                         double minThreshold,
                                         double minGapSeconds)
{
    std::vector<double> peaks;
    if (rawValues.size() < 3 || frameStepSeconds <= 0.0)
        return peaks;

    bool needsSigmoid = false;
    for (float v : rawValues) {
        if (v < -1.0e-4f || v > 1.0001f) {
            needsSigmoid = true;
            break;
        }
    }

    std::vector<float> probs(rawValues.size(), 0.0f);
    float maxProb = 0.0f;
    for (std::size_t i = 0; i < rawValues.size(); ++i) {
        probs[i] = needsSigmoid ? sigmoid(rawValues[i]) : std::clamp(rawValues[i], 0.0f, 1.0f);
        maxProb = std::max(maxProb, probs[i]);
    }

    const double adaptiveThreshold = std::min(minThreshold, std::max(0.12, static_cast<double>(maxProb) * 0.45));
    const double minGap = std::max(0.05, minGapSeconds);

    struct PeakCand { std::size_t idx; float val; };
    std::vector<PeakCand> cands;
    for (std::size_t i = 1; i + 1 < probs.size(); ++i) {
        if (probs[i] >= adaptiveThreshold && probs[i] >= probs[i - 1] && probs[i] > probs[i + 1])
            cands.push_back({ i, probs[i] });
    }

    std::sort(cands.begin(), cands.end(), [](const PeakCand& a, const PeakCand& b) {
        return a.val > b.val;
    });

    std::vector<double> accepted;
    for (const auto& c : cands) {
        // The top of a curve through the peak and its neighbours lies between two frames.
        const double before = rawValues[c.idx - 1], top = rawValues[c.idx], after = rawValues[c.idx + 1];
        const double bend = before - 2.0 * top + after;
        const double between = bend < -1.0e-9 ? std::clamp(0.5 * (before - after) / bend, -0.5, 0.5) : 0.0;
        const double t = std::max(0.0, (static_cast<double>(c.idx) + between) * frameStepSeconds - kHeardLate);
        bool tooClose = false;
        for (double prev : accepted) {
            if (std::abs(prev - t) < minGap) {
                tooClose = true;
                break;
            }
        }
        if (! tooClose)
            accepted.push_back(t);
    }

    std::sort(accepted.begin(), accepted.end());
    return accepted;
}

double medianInPlace(std::vector<double>& values)
{
    if (values.empty())
        return 0.0;
    const std::size_t n = values.size();
    const std::size_t mid = n / 2;
    std::nth_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(mid), values.end());
    const double upper = values[mid];
    if (n % 2 == 1)
        return upper;
    const double lower = *std::max_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(mid));
    return 0.5 * (lower + upper);
}

double medianOf(std::vector<double> values)
{
    return medianInPlace(values);
}

/** Counts half as fast: keeps every other beat, those that the downbeats fall on. */
void countHalfAsFast(BeatGridAnalysis& grid, double& beatPeriod)
{
    const auto numbers = numberBeats(grid.beatSeconds, beatPeriod);
    std::array<int, 2> downbeats {};
    for (const double downbeat : grid.downbeatSeconds)
        ++downbeats[static_cast<std::size_t>(numbers[nearestBeat(grid.beatSeconds, downbeat)] % 2)];

    const int kept = downbeats[1] > downbeats[0] ? 1 : 0;
    std::vector<double> beats;
    for (std::size_t i = 0; i < numbers.size(); ++i)
        if (numbers[i] % 2 == kept)
            beats.push_back(grid.beatSeconds[i]);

    grid.beatSeconds = std::move(beats);
    beatPeriod *= 2.0;
}

/** Counts twice as fast: a beat more in the middle of each two. */
void countTwiceAsFast(BeatGridAnalysis& grid, double& beatPeriod)
{
    std::vector<double> beats;
    for (std::size_t i = 0; i < grid.beatSeconds.size(); ++i) {
        if (i > 0 && grid.beatSeconds[i] - grid.beatSeconds[i - 1] < 1.5 * beatPeriod)
            beats.push_back(0.5 * (grid.beatSeconds[i - 1] + grid.beatSeconds[i]));
        beats.push_back(grid.beatSeconds[i]);
    }

    grid.beatSeconds = std::move(beats);
    beatPeriod *= 0.5;
}

/** Decides how many beats a bar has and which beat starts the first one. Downbeats are the least
    certain thing the beat model finds, and people sing in four or three. A rarer bar needs
    downbeats that hardly ever disagree, or the length the caller asked for. */
void settleBars(BeatGridAnalysis& grid, double beatPeriod, double firstSound)
{
    startAtSound(grid.beatSeconds, beatPeriod, firstSound);
    const auto& beats = grid.beatSeconds;
    const auto& downbeats = grid.downbeatSeconds;
    std::array<int, 13> votes {};
    int gaps = 0;
    for (std::size_t i = 1; i < downbeats.size(); ++i) {
        const double ratio = (downbeats[i] - downbeats[i - 1]) / std::max(0.1, beatPeriod);
        const int length = static_cast<int>(std::lround(ratio));
        ++gaps;
        if (length >= 2 && length <= 12 && std::abs(ratio - length) < 0.35)
            ++votes[static_cast<std::size_t>(length)];
    }

    const auto agree = [&](int length, double share, int atLeast) {
        const int count = votes[static_cast<std::size_t>(length)];
        return count >= atLeast && count >= share * gaps;
    };
    if (grid.numerator == 4 && ! agree(4, 0.4, 1)) {
        if (agree(3, 0.6, 3))
            grid.numerator = 3;
        for (const int rare : { 5, 6, 7, 9 })
            if (agree(rare, 0.8, 4))
                grid.numerator = rare;
    }

    // Number the beats by their time, then let the downbeats vote for the one that starts a bar.
    const auto numbers = numberBeats(beats, beatPeriod);

    std::vector<double> starts(static_cast<std::size_t>(grid.numerator), 0.0);
    for (const double downbeat : downbeats)
        starts[static_cast<std::size_t>(numbers[nearestBeat(beats, downbeat)] % grid.numerator)] += 1.0;

    constexpr double kStartsOnTheOne = 3.0; // most recordings do; in downbeats
    if (const auto first = nearestBeat(beats, firstSound); std::abs(beats[first] - firstSound) < 0.2 * beatPeriod)
        starts[static_cast<std::size_t>(numbers[first] % grid.numerator)] += kStartsOnTheOne;

    const int phase = static_cast<int>(std::distance(starts.begin(), std::max_element(starts.begin(), starts.end())));
    grid.downbeatSeconds.clear();
    for (std::size_t i = 0; i < beats.size(); ++i)
        if (numbers[i] % grid.numerator == phase)
            grid.downbeatSeconds.push_back(beats[i]);
    grid.firstDownbeatSeconds = grid.downbeatSeconds.empty() ? beats.front() : grid.downbeatSeconds.front();
}

/** The bar lines of a beat, from where its kicks and snares fall. Most people start on the one, so the
    first hit is it unless the pattern clearly says otherwise. The shares are of 413 performances in
    4/4 from the Groove MIDI Dataset (Google Magenta, CC BY 4.0). Measured on drummers left out: with
    four bars, 97 % right when they start on the one, and half right when they don't. */
void settleDrumBars(const std::vector<TranscribedNote>& hits, double firstSound, double durationSeconds, BeatGridAnalysis& grid)
{
    // How often a kick and a snare fall on each half beat of a bar.
    static constexpr std::array<std::array<double, 8>, 2> kShare { {
        { 0.41, 0.12, 0.12, 0.08, 0.24, 0.15, 0.13, 0.08 },
        { 0.11, 0.15, 0.62, 0.19, 0.20, 0.21, 0.61, 0.23 },
    } };
    constexpr double kStartsOnTheOne = 2.5; // log odds
    constexpr double kSameAsHeard = 1.0;    // for the bar line the beat model heard
    constexpr double kEvidence = 1.3;       // bars that count as many as one bar's hits each

    if (grid.numerator != 4 || grid.denominator != 4 || grid.beatSeconds.size() < 4 || hits.empty() || grid.bpm <= 0.0)
        return;

    auto& beats = grid.beatSeconds;
    const double period = 60.0 / grid.bpm;
    const double start = std::min(firstSound, hits.front().startSeconds); // a hit on the very first sample has no onset
    startAtSound(beats, period, start);

    const auto numbers = numberBeats(beats, period);
    const auto halfBeatOf = [&](double seconds) {
        const auto nearest = nearestBeat(beats, seconds);
        return 2 * numbers[nearest] + static_cast<int>(std::lround(2.0 * (seconds - beats[nearest]) / period));
    };

    const int length = halfBeatOf(hits.back().startSeconds) + 1;
    if (length < 8)
        return;

    // The hits are heard to the millisecond, so among tempos close by the one that they fit best is right.
    if (hits.size() >= 12) {
        constexpr double kReach = 0.012;
        const double step = std::max(1.0e-5, 0.05 * period / durationSeconds);
        double best = onSixteenths(hits, period) + 0.02, exact = period;
        for (double away = -kReach; away <= kReach; away += step)
            if (const double fits = onSixteenths(hits, period * (1.0 + away)); fits > best) {
                best = fits;
                exact = period * (1.0 + away);
            }
        if (best > 0.5)
            grid.bpm = AudioToMidiEngine::tidyBpm(60.0 / exact, durationSeconds);
    }

    std::array<std::vector<bool>, 2> played { std::vector<bool>(static_cast<std::size_t>(length)), std::vector<bool>(static_cast<std::size_t>(length)) };
    int counted = 0;
    for (const auto& hit : hits)
        if (const int at = halfBeatOf(hit.startSeconds); (hit.pitch == 36 || hit.pitch == 38) && at >= 0 && at < length) {
            played[hit.pitch == 36 ? 0u : 1u][static_cast<std::size_t>(at)] = true;
            ++counted;
        }
    if (counted < 4)
        return;

    const int firstOne = (halfBeatOf(start) + 1) / 2; // a hit between beats leads into the next one
    int phase = 0;
    const int modelPhase = grid.downbeatSeconds.empty() ? -1 : numbers[nearestBeat(beats, grid.downbeatSeconds.front())] % 4;
    double best = -std::numeric_limits<double>::max();
    for (int candidate = 0; candidate < 4; ++candidate) {
        double score = (candidate == firstOne % 4 ? kStartsOnTheOne : 0.0) + (candidate == modelPhase ? kSameAsHeard : 0.0);
        for (std::size_t kind = 0; kind < played.size(); ++kind)
            for (int at = 0; at < length; ++at) {
                const double share = kShare[kind][static_cast<std::size_t>((at - 2 * candidate + 8) % 8)];
                score += kEvidence * 8.0 / length * std::log(played[kind][static_cast<std::size_t>(at)] ? share : 1.0 - share);
            }
        if (score > best) {
            best = score;
            phase = candidate;
        }
    }

    grid.downbeatSeconds.clear();
    for (std::size_t i = 0; i < beats.size(); ++i)
        if (numbers[i] % 4 == phase)
            grid.downbeatSeconds.push_back(beats[i]);
    if (! grid.downbeatSeconds.empty())
        grid.firstDownbeatSeconds = grid.downbeatSeconds.front();
}

bool detectPercussiveSignal(const juce::AudioBuffer<float>& buffer, double sampleRate,
                            const std::vector<float>* precomputed16k = nullptr)
{
    std::vector<float> ownedMono;
    const auto& mono = precomputed16k != nullptr && ! precomputed16k->empty()
                           ? *precomputed16k
                           : (ownedMono = toMonoResampled(buffer, sampleRate, 16000.0));
    if (mono.size() < 2048)
        return false;

    // Inspect peak-to-RMS crest factor + short high-frequency transient fraction.
    double peak = 0.0;
    double sumSq = 0.0;
    int zeroCrossings = 0;
    for (std::size_t i = 1; i < mono.size(); ++i) {
        const double a = std::abs(mono[i]);
        peak = std::max(peak, a);
        sumSq += a * a;
        if ((mono[i] >= 0.0f) != (mono[i - 1] >= 0.0f))
            ++zeroCrossings;
    }
    const double rms = std::sqrt(sumSq / static_cast<double>(mono.size()));
    if (rms < 1.0e-5)
        return false;

    const double crest = peak / rms;
    const double zcrHz = (static_cast<double>(zeroCrossings) * 0.5)
                         / (static_cast<double>(mono.size()) / 16000.0);

    // Count quiet tail frames vs transient frames: drums have sharp crest + substantial silence between hits.
    int quietFrames = 0;
    int totalFrames = 0;
    for (std::size_t pos = 0; pos + 256 <= mono.size(); pos += 256) {
        double fSq = 0.0;
        for (std::size_t k = 0; k < 256; ++k) {
            const double x = mono[pos + k];
            fSq += x * x;
        }
        const double fRms = std::sqrt(fSq / 256.0);
        if (fRms < 0.15 * rms)
            ++quietFrames;
        ++totalFrames;
    }
    const double quietRatio = totalFrames > 0 ? static_cast<double>(quietFrames) / totalFrames : 0.0;
    return crest > 5.5 && (quietRatio > 0.35 || zcrHz > 1800.0);
}

bool detectPolyphonicSignal(const juce::AudioBuffer<float>& buffer, double sampleRate,
                            const std::vector<float>* precomputed22k = nullptr)
{
    std::vector<float> ownedMono22k;
    const auto& mono22k = precomputed22k != nullptr && ! precomputed22k->empty()
                              ? *precomputed22k
                              : (ownedMono22k = toMonoResampled(buffer, sampleRate, kBasicPitchSampleRate));
    constexpr int kFftOrder = 12; // 4096 (~5.38 Hz bin resolution)
    constexpr int kFftSize = 1 << kFftOrder;
    constexpr int kHop = 2048;
    if (static_cast<int>(mono22k.size()) < kFftSize)
        return false;

    juce::dsp::FFT fft(kFftOrder);
    std::vector<float> buf(static_cast<std::size_t>(kFftSize) * 2, 0.0f);
    std::vector<float> win(static_cast<std::size_t>(kFftSize), 0.0f);
    for (int i = 0; i < kFftSize; ++i) {
        win[static_cast<std::size_t>(i)] = 0.5f - 0.5f * std::cos(
            juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(kFftSize - 1));
    }

    const double binHz = kBasicPitchSampleRate / static_cast<double>(kFftSize);
    const int minBin = std::max(2, static_cast<int>(std::ceil(65.0 / binHz)));
    const int maxBin = std::min(kFftSize / 2 - 2, static_cast<int>(std::floor(1250.0 / binHz)));

    int activeFrames = 0;
    int polyFrames = 0;
    // A chord holds its notes from one window to the next. A sung legato change puts the old
    // note's tail and the new note in one window, and a room adds the old note's reverb, so a
    // pair of fundamentals counts only when the previous window held the same pair.
    std::vector<double> previousFundamentals;
    auto heldOver = [](const std::vector<double>& now, const std::vector<double>& before) {
        int matches = 0;
        for (double f : now)
            for (double g : before)
                if (std::abs(f - g) / g < 0.03) {
                    ++matches;
                    break;
                }
        return matches >= 2;
    };

    for (int start = 0; start + kFftSize <= static_cast<int>(mono22k.size()); start += kHop) {
        std::fill(buf.begin(), buf.end(), 0.0f);
        double sq = 0.0;
        for (int i = 0; i < kFftSize; ++i) {
            const float x = mono22k[static_cast<std::size_t>(start + i)];
            sq += static_cast<double>(x * x);
            buf[static_cast<std::size_t>(i)] = x * win[static_cast<std::size_t>(i)];
        }
        if (std::sqrt(sq / static_cast<double>(kFftSize)) < 0.008) {
            previousFundamentals.clear();
            continue;
        }

        fft.performFrequencyOnlyForwardTransform(buf.data());
        ++activeFrames;

        struct Peak { double hz; float amp; };
        std::vector<Peak> peaks;
        for (int b = minBin; b <= maxBin; ++b) {
            const float a = buf[static_cast<std::size_t>(b)];
            if (a > buf[static_cast<std::size_t>(b - 1)] && a >= buf[static_cast<std::size_t>(b + 1)])
                peaks.push_back({ binHz * static_cast<double>(b), a });
        }

        if (peaks.empty()) {
            previousFundamentals.clear();
            continue;
        }

        // Strong peaks only, then in pitch order: a voice's 6th or 7th harmonic can be louder
        // than its fundamental, and checked loudest-first it was taken for a second note.
        float strongest = 0.0f;
        for (const auto& pk : peaks)
            strongest = std::max(strongest, pk.amp);
        const float minAmp = strongest * 0.28f;
        peaks.erase(std::remove_if(peaks.begin(), peaks.end(),
                                   [minAmp](const Peak& pk) { return pk.amp < minAmp; }),
                    peaks.end());
        std::sort(peaks.begin(), peaks.end(), [](const Peak& a, const Peak& b) { return a.hz < b.hz; });

        std::vector<double> fundamentals;
        for (const auto& pk : peaks) {
            bool isHarmonicOrUnison = false;
            for (double f0 : fundamentals) {
                const double ratio = pk.hz / f0;
                const double nearestInt = std::round(ratio);
                if (nearestInt >= 1.0 && nearestInt <= 16.0
                    && std::abs(ratio - nearestInt) / nearestInt < 0.04) { // ~bin-width error on low f0
                    isHarmonicOrUnison = true;
                    break;
                }
            }
            if (! isHarmonicOrUnison)
                fundamentals.push_back(pk.hz);
            if (fundamentals.size() >= 4)
                break;
        }

        if (fundamentals.size() >= 2 && heldOver(fundamentals, previousFundamentals))
            ++polyFrames;
        previousFundamentals = fundamentals;
    }

    return activeFrames > 0 && static_cast<double>(polyFrames) / static_cast<double>(activeFrames) >= 0.30;
}

std::vector<TranscribedNote> extractPolyphonicDsp(const std::vector<float>& mono22k,
                                                  const AudioToMidiOptions& options,
                                                  const std::function<bool()>& shouldAbort = {})
{
    std::vector<TranscribedNote> notes;
    constexpr int kFftOrder = 12; // 4096
    constexpr int kFftSize = 1 << kFftOrder;
    constexpr int kHop = 512; // ~23.2 ms
    if (static_cast<int>(mono22k.size()) < kFftSize)
        return notes;

    juce::dsp::FFT fft(kFftOrder);
    std::vector<float> buf(static_cast<std::size_t>(kFftSize) * 2, 0.0f);
    std::vector<float> win(static_cast<std::size_t>(kFftSize), 0.0f);
    for (int i = 0; i < kFftSize; ++i) {
        win[static_cast<std::size_t>(i)] = 0.5f - 0.5f * std::cos(
            juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(kFftSize - 1));
    }

    const int nFrames = 1 + (static_cast<int>(mono22k.size()) - kFftSize) / kHop;
    if (nFrames < 2)
        return notes;

    constexpr int kMidiLo = 36;
    constexpr int kMidiHi = 96;
    constexpr int kPitchCount = kMidiHi - kMidiLo + 1;
    const double binHz = kBasicPitchSampleRate / static_cast<double>(kFftSize);
    std::array<std::array<int, 4>, kPitchCount> harmBins {};
    for (int m = 0; m < kPitchCount; ++m) {
        const double f0 = 440.0 * std::pow(2.0, static_cast<double>(kMidiLo + m - 69) / 12.0);
        for (int h = 1; h <= 4; ++h)
            harmBins[static_cast<std::size_t>(m)][static_cast<std::size_t>(h - 1)]
                = static_cast<int>(std::llround((f0 * static_cast<double>(h)) / binHz));
    }

    std::vector<float> activ(static_cast<std::size_t>(nFrames * kPitchCount), 0.0f);
    float globalPeak = 0.0f;

    for (int f = 0; f < nFrames; ++f) {
        if (shouldAbort && shouldAbort())
            return {};
        const int start = f * kHop;
        std::fill(buf.begin(), buf.end(), 0.0f);
        double sq = 0.0;
        for (int i = 0; i < kFftSize; ++i) {
            const float x = mono22k[static_cast<std::size_t>(start + i)];
            sq += static_cast<double>(x * x);
            buf[static_cast<std::size_t>(i)] = x * win[static_cast<std::size_t>(i)];
        }
        if (std::sqrt(sq / static_cast<double>(kFftSize)) < 0.005)
            continue;

        fft.performFrequencyOnlyForwardTransform(buf.data());

        // Score candidate MIDI pitches via weighted harmonic comb (fundamental strong so octaves do not dominate).
        std::array<double, kPitchCount> scores {};
        double frameBest = 0.0;
        constexpr std::array<double, 4> kHarmWeights { 1.0, 0.45, 0.25, 0.14 };
        for (int m = 0; m < kPitchCount; ++m) {
            const auto& bins = harmBins[static_cast<std::size_t>(m)];
            double s = 0.0;
            for (int h = 0; h < 4; ++h) {
                const int b = bins[static_cast<std::size_t>(h)];
                if (b <= 0 || b >= kFftSize / 2 - 1)
                    continue;
                const float local = std::max({ buf[static_cast<std::size_t>(b - 1)],
                                               buf[static_cast<std::size_t>(b)],
                                               buf[static_cast<std::size_t>(b + 1)] });
                s += static_cast<double>(local) * kHarmWeights[static_cast<std::size_t>(h)];
            }
            // Fundamental presence gate avoids mistaking an empty sub-octave for a played bass note.
            const int fb = bins[0];
            const float fAmp = (fb > 0 && fb < kFftSize / 2 - 1)
                                   ? std::max({ buf[static_cast<std::size_t>(fb - 1)],
                                                buf[static_cast<std::size_t>(fb)],
                                                buf[static_cast<std::size_t>(fb + 1)] })
                                   : 0.0f;
            if (static_cast<double>(fAmp) < s * 0.22)
                s = 0.0;

            scores[static_cast<std::size_t>(m)] = s;
            frameBest = std::max(frameBest, s);
        }

        if (frameBest <= 1.0e-5)
            continue;
        globalPeak = std::max(globalPeak, static_cast<float>(frameBest));

        // Keep up to 5 local-maximum chord voices above 32% of the frame peak.
        for (int m = 1; m + 1 < kPitchCount; ++m) {
            const double s = scores[static_cast<std::size_t>(m)];
            if (s >= frameBest * 0.32
                && s >= scores[static_cast<std::size_t>(m - 1)]
                && s > scores[static_cast<std::size_t>(m + 1)]) {
                activ[static_cast<std::size_t>(f * kPitchCount + m)] = static_cast<float>(s / frameBest);
            }
        }
    }

    if (globalPeak <= 1.0e-5f)
        return notes;

    const double frameSec = static_cast<double>(kHop) / kBasicPitchSampleRate;
    const double minNoteSec = std::max(0.04, options.minNoteMs * 0.001);

    for (int m = 0; m < kPitchCount; ++m) {
        if (shouldAbort && shouldAbort())
            return {};
        int f = 0;
        while (f < nFrames) {
            if (activ[static_cast<std::size_t>(f * kPitchCount + m)] < 0.32f) {
                ++f;
                continue;
            }
            const int segStart = f;
            float peakAct = activ[static_cast<std::size_t>(f * kPitchCount + m)];
            int segEnd = f + 1;
            while (segEnd < nFrames) {
                const float a = activ[static_cast<std::size_t>(segEnd * kPitchCount + m)];
                if (a >= 0.28f) {
                    peakAct = std::max(peakAct, a);
                    ++segEnd;
                } else if (segEnd + 1 < nFrames && activ[static_cast<std::size_t>((segEnd + 1) * kPitchCount + m)] >= 0.32f) {
                    segEnd += 2;
                } else {
                    break;
                }
            }
            const double dur = static_cast<double>(segEnd - segStart) * frameSec;
            if (dur >= minNoteSec) {
                TranscribedNote note;
                note.startSeconds = static_cast<double>(segStart) * frameSec;
                note.durationSeconds = dur;
                note.pitch = kMidiLo + m;
                note.velocity = std::clamp(static_cast<int>(std::llround(55.0 + 60.0 * peakAct)), 32, 120);
                note.confidence = std::clamp(static_cast<double>(peakAct), 0.35, 0.95);
                note.articulation = "polyphonic";
                notes.push_back(std::move(note));
            }
            f = segEnd;
        }
    }

    std::sort(notes.begin(), notes.end(), [](const TranscribedNote& a, const TranscribedNote& b) {
        if (std::abs(a.startSeconds - b.startSeconds) > 1.0e-4)
            return a.startSeconds < b.startSeconds;
        return a.pitch < b.pitch;
    });
    return notes;
}

} // namespace

//==============================================================================
int AudioToMidiEngine::hzToMidi(double hz) noexcept
{
    if (hz <= 1.0)
        return 0;
    return std::clamp(static_cast<int>(std::llround(hzToMidiFloat(hz))), 0, 127);
}

double AudioToMidiEngine::hzToMidiFloat(double hz) noexcept
{
    if (hz <= 1.0)
        return 0.0;
    // Middle C = C3 = MIDI 60 (261.6256 Hz), relative to A4 = 440 Hz = MIDI 69.
    return 69.0 + 12.0 * std::log2(hz / 440.0);
}

std::vector<float> AudioToMidiEngine::resampleMono(const juce::AudioBuffer<float>& buffer,
                                                   double sourceSampleRate,
                                                   double targetSampleRate)
{
    return toMonoResampled(buffer, sourceSampleRate, targetSampleRate);
}

double AudioToMidiEngine::secondsToQuarterBeats(double seconds,
                                                const BeatGridAnalysis& grid,
                                                double fallbackBpm)
{
    const double bpm = (grid.ok && grid.bpm > 20.0) ? grid.bpm : std::clamp(fallbackBpm, 20.0, 300.0);
    if (! grid.ok || grid.beatSeconds.size() < 2)
        return std::max(0.0, seconds * bpm / 60.0);

    const auto& beats = grid.beatSeconds;
    const double quarterPerBeat = 4.0 / static_cast<double>(std::max(1, grid.denominator));
    if (seconds <= beats.front()) {
        const double offset = (seconds - beats.front()) * bpm / 60.0;
        const double anchor = beats.front() * bpm / 60.0;
        return std::max(0.0, anchor + offset);
    }

    const auto it = std::upper_bound(beats.begin(), beats.end(), seconds);
    if (it != beats.end()) {
        const std::size_t i = static_cast<std::size_t>(std::distance(beats.begin(), it)) - 1;
        const double span = std::max(1.0e-4, beats[i + 1] - beats[i]);
        const double frac = (seconds - beats[i]) / span;
        const double beatStart = beats.front() * bpm / 60.0 + static_cast<double>(i) * quarterPerBeat;
        return std::max(0.0, beatStart + frac * quarterPerBeat);
    }

    const double base = beats.front() * bpm / 60.0
                        + static_cast<double>(beats.size() - 1) * quarterPerBeat;
    return std::max(0.0, base + (seconds - beats.back()) * bpm / 60.0);
}

double AudioToMidiEngine::tidyBpm(double bpm, double durationSeconds)
{
    const double whole = std::max(1.0, std::round(bpm));
    return std::abs(bpm / whole - 1.0) * durationSeconds < 0.04 ? whole : bpm;
}

double AudioToMidiEngine::quarterBeatsToSeconds(double quarterBeats,
                                                const BeatGridAnalysis& grid,
                                                double fallbackBpm)
{
    const double bpm = (grid.ok && grid.bpm > 20.0) ? grid.bpm : std::clamp(fallbackBpm, 20.0, 300.0);
    if (! grid.ok || grid.beatSeconds.size() < 2)
        return std::max(0.0, quarterBeats * 60.0 / bpm);

    const auto& beats = grid.beatSeconds;
    const double quarterPerBeat = 4.0 / static_cast<double>(std::max(1, grid.denominator));
    const double anchor = beats.front() * bpm / 60.0;
    if (quarterBeats <= anchor)
        return std::max(0.0, quarterBeats * 60.0 / bpm);

    const double sinceFirst = (quarterBeats - anchor) / quarterPerBeat;
    const auto i = static_cast<std::size_t>(std::floor(sinceFirst));
    if (i + 1 < beats.size()) {
        const double frac = sinceFirst - static_cast<double>(i);
        return beats[i] + frac * (beats[i + 1] - beats[i]);
    }
    const double lastQuarter = anchor + static_cast<double>(beats.size() - 1) * quarterPerBeat;
    return beats.back() + (quarterBeats - lastQuarter) * 60.0 / bpm;
}

BeatGridAnalysis AudioToMidiEngine::analyseBeatGrid(const juce::AudioBuffer<float>& buffer,
                                                    double sampleRate,
                                                    const AudioToMidiOptions& options,
                                                    const std::function<bool()>& shouldAbort)
{
    BeatGridAnalysis grid;
    grid.numerator = std::clamp(options.beatsPerBarHint, 1, 32);
    grid.denominator = 4;

    if (buffer.getNumSamples() <= 0 || buffer.getNumChannels() <= 0 || sampleRate <= 0.0)
        return grid;

    const auto aborted = [&shouldAbort] { return shouldAbort && shouldAbort(); };
    if (aborted())
        return grid;

    const double durationSec = static_cast<double>(buffer.getNumSamples()) / sampleRate;

    if (options.preferOnnx) {
        const auto logmelFile = OnnxRuntimeBridge::locateModelFile("beat_this_logmel.onnx");
        const auto beatFile = OnnxRuntimeBridge::locateModelFile("beat_this_small0.onnx");
        if (logmelFile.existsAsFile() && beatFile.existsAsFile()) {
            const bool useDmlForBeat = options.preferDirectMl && durationSec <= 45.0;
            auto& bridge = OnnxRuntimeBridge::shared();
            auto logmelSess = bridge.getOrLoadSession(logmelFile, useDmlForBeat);
            auto beatSess = bridge.getOrLoadSession(beatFile, useDmlForBeat);

            if (logmelSess != nullptr && logmelSess->isValid()
                && beatSess != nullptr && beatSess->isValid()
                && ! logmelSess->inputs().empty()
                && ! beatSess->inputs().empty()) {
                const auto pcm22k = toMonoResampled(buffer, sampleRate, kBeatThisSampleRate);
                if (! pcm22k.empty()) {
                    const auto& lmInSpec = logmelSess->inputs().front();
                    std::vector<std::int64_t> lmShape;
                    if (lmInSpec.shape.size() <= 1)
                        lmShape = { static_cast<std::int64_t>(pcm22k.size()) };
                    else if (lmInSpec.shape.size() == 2)
                        lmShape = { 1, static_cast<std::int64_t>(pcm22k.size()) };
                    else
                        lmShape = { 1, 1, static_cast<std::int64_t>(pcm22k.size()) };

                    OnnxRuntimeBridge::FloatInput lmFeed {
                        lmInSpec.name, lmShape, pcm22k.data(), pcm22k.size()
                    };
                    std::vector<OnnxRuntimeBridge::FloatOutput> lmOut;
                    if (aborted())
                        return grid;
                    if (logmelSess->run({ lmFeed }, lmOut) && ! lmOut.empty() && ! lmOut.front().data.empty()) {
                        if (aborted())
                            return grid;
                        const auto& specOut = lmOut.front();
                        std::int64_t totalFrames = 0;
                        int melBins = 128;
                        bool binsFirst = false;

                        if (specOut.shape.size() == 2) {
                            if (specOut.shape[1] == 128) {
                                totalFrames = specOut.shape[0];
                                melBins = 128;
                            } else if (specOut.shape[0] == 128) {
                                totalFrames = specOut.shape[1];
                                melBins = 128;
                                binsFirst = true;
                            }
                        } else if (specOut.shape.size() == 3) {
                            if (specOut.shape[2] == 128) {
                                totalFrames = specOut.shape[1];
                                melBins = 128;
                            } else if (specOut.shape[1] == 128) {
                                totalFrames = specOut.shape[2];
                                melBins = 128;
                                binsFirst = true;
                            }
                        }
                        if (totalFrames <= 0)
                            totalFrames = static_cast<std::int64_t>(specOut.data.size() / static_cast<std::size_t>(melBins));

                        const auto& btInSpec = beatSess->inputs().front();
                        const bool wantsBinsFirst = btInSpec.shape.size() >= 3 && btInSpec.shape[1] == melBins;

                        // Normalize layout to [totalFrames, 128] or [128, totalFrames] matching Beat This! input.
                        std::vector<float> melArranged(static_cast<std::size_t>(totalFrames) * static_cast<std::size_t>(melBins), 0.0f);
                        if (binsFirst == wantsBinsFirst) {
                            const std::size_t copyCount = std::min(melArranged.size(), specOut.data.size());
                            std::copy_n(specOut.data.begin(), copyCount, melArranged.begin());
                        } else if (binsFirst && ! wantsBinsFirst) {
                            for (std::int64_t b = 0; b < melBins; ++b)
                                for (std::int64_t t = 0; t < totalFrames; ++t)
                                    melArranged[static_cast<std::size_t>(t * melBins + b)] =
                                        specOut.data[static_cast<std::size_t>(b * totalFrames + t)];
                        } else {
                            for (std::int64_t t = 0; t < totalFrames; ++t)
                                for (std::int64_t b = 0; b < melBins; ++b)
                                    melArranged[static_cast<std::size_t>(b * totalFrames + t)] =
                                        specOut.data[static_cast<std::size_t>(t * melBins + b)];
                        }

                        // Run in chunks up to 1500 frames (30s) when frames-second, else full chunk.
                        std::vector<float> beatAct;
                        std::vector<float> downbeatAct;
                        beatAct.reserve(static_cast<std::size_t>(totalFrames));
                        downbeatAct.reserve(static_cast<std::size_t>(totalFrames));

                        const std::int64_t chunkLimit = wantsBinsFirst ? totalFrames : 1500;
                        bool chunkOk = true;
                        for (std::int64_t pos = 0; pos < totalFrames; pos += chunkLimit) {
                            if (aborted())
                                return grid;
                            const std::int64_t len = std::min(chunkLimit, totalFrames - pos);
                            std::vector<std::int64_t> btShape;
                            const float* chunkPtr = nullptr;
                            std::size_t chunkFloats = static_cast<std::size_t>(len * melBins);
                            if (wantsBinsFirst) {
                                btShape = (btInSpec.shape.size() == 2)
                                              ? std::vector<std::int64_t> { melBins, len }
                                              : std::vector<std::int64_t> { 1, melBins, len };
                                chunkPtr = melArranged.data();
                            } else {
                                btShape = (btInSpec.shape.size() == 2)
                                              ? std::vector<std::int64_t> { len, melBins }
                                              : std::vector<std::int64_t> { 1, len, melBins };
                                chunkPtr = melArranged.data() + pos * melBins;
                            }

                            OnnxRuntimeBridge::FloatInput btFeed {
                                btInSpec.name, btShape, chunkPtr, chunkFloats
                            };
                            std::vector<OnnxRuntimeBridge::FloatOutput> btOut;
                            if (! beatSess->run({ btFeed }, btOut) || btOut.size() < 2) {
                                chunkOk = false;
                                break;
                            }
                            if (aborted())
                                return grid;

                            int beatIdx = 0;
                            int downIdx = 1;
                            for (int k = 0; k < static_cast<int>(btOut.size()); ++k) {
                                if (containsIgnoreCase(btOut[static_cast<std::size_t>(k)].name, "down"))
                                    downIdx = k;
                                else if (containsIgnoreCase(btOut[static_cast<std::size_t>(k)].name, "beat"))
                                    beatIdx = k;
                            }

                            const auto& bVec = btOut[static_cast<std::size_t>(beatIdx)].data;
                            const auto& dVec = btOut[static_cast<std::size_t>(downIdx)].data;
                            beatAct.insert(beatAct.end(), bVec.begin(), bVec.end());
                            downbeatAct.insert(downbeatAct.end(), dVec.begin(), dVec.end());
                        }

                        if (chunkOk && ! beatAct.empty()) {
                            // A frame every 441 samples, the first one at the very start.
                            const double frames = static_cast<double>(beatAct.size());
                            const double frameStep = std::abs(frames - static_cast<double>(pcm22k.size()) / kBeatThisHop) < 2.0
                                                         ? kBeatThisHop / kBeatThisSampleRate : durationSec / frames;
                            grid.beatSeconds = pickProbabilityPeaks(beatAct, frameStep, 0.35, 0.22);
                            grid.downbeatSeconds = pickProbabilityPeaks(downbeatAct, frameStep, 0.25, 0.65);

                            {
                                const bool hinted = options.bpmHint > 20.0;
                                if (auto count = countBeats(grid.beatSeconds, hinted ? options.bpmHint : 105.0)) {
                                    grid.beatSeconds = std::move(count->seconds);
                                    grid.tight = count->share >= 0.7 && count->wobble <= 0.015 && grid.beatSeconds.size() >= 8;

                                    // The beats and the bars follow when the tempo is halved or doubled.
                                    double medIbi = count->period;
                                    const auto bpm = [&medIbi] { return 60.0 / medIbi; };
                                    while (bpm() < (hinted ? 0.72 * options.bpmHint : 65.0) && (! hinted || bpm() * 2.0 <= 240.0))
                                        countTwiceAsFast(grid, medIbi);
                                    while (bpm() > (hinted ? 1.38 * options.bpmHint : 185.0) && (! hinted || bpm() * 0.5 >= 45.0))
                                        countHalfAsFast(grid, medIbi);
                                    grid.bpm = AudioToMidiEngine::tidyBpm(std::clamp(bpm(), 20.0, 300.0), durationSec);
                                    grid.ok = true;
                                    grid.confidence = std::clamp(count->share * std::min(1.0, static_cast<double>(grid.beatSeconds.size())
                                                                                                  / std::max(4.0, durationSec * grid.bpm / 60.0)),
                                                                 0.45, 0.98);
                                    settleBars(grid, medIbi, SongSketch::findSoundRange(buffer, sampleRate).getStart());

                                    grid.usedOnnx = true;
                                    grid.usedDirectMl = beatSess->usedDirectMl() || logmelSess->usedDirectMl();
                                    grid.backend = grid.usedDirectMl ? "BeatThis ONNX (DirectML)" : "BeatThis ONNX (CPU)";
                                    return grid;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Native DSP onset-autocorrelation fallback via SmartTempo::analyseOnsets.
    const auto mono16 = toMonoResampled(buffer, sampleRate, kSwiftF0SampleRate);
    if (! mono16.empty()) {
        if (aborted())
            return grid;
        const auto flux = computeSpectralFlux16k(mono16, mono16.size() / kSwiftF0HopSamples, shouldAbort);
        if (aborted())
            return grid;
        std::vector<double> onsets;
        std::vector<double> strengths;
        double meanFlux = 0.0;
        for (double v : flux)
            meanFlux += v;
        meanFlux = flux.empty() ? 0.0 : meanFlux / static_cast<double>(flux.size());

        const double frameSec = static_cast<double>(kSwiftF0HopSamples) / kSwiftF0SampleRate;
        for (std::size_t i = 1; i + 1 < flux.size(); ++i) {
            if ((i & 1023u) == 0u && aborted())
                return grid;
            if (flux[i] > meanFlux * 1.45 && flux[i] >= flux[i - 1] && flux[i] > flux[i + 1]) {
                const double t = static_cast<double>(i) * frameSec;
                if (onsets.empty() || t - onsets.back() >= 0.08) {
                    onsets.push_back(t);
                    strengths.push_back(flux[i]);
                }
            }
        }

        if (const auto st = SmartTempo::analyseOnsets(onsets, grid.numerator, &strengths); st.has_value() && st->ok) {
            grid.ok = true;
            grid.bpm = std::clamp(st->bpm, 20.0, 300.0);
            grid.confidence = st->confidence;
            grid.firstDownbeatSeconds = st->firstDownbeatSeconds;
            const double spb = 60.0 / grid.bpm;
            for (double t = grid.firstDownbeatSeconds; t < durationSec; t += spb)
                grid.beatSeconds.push_back(t);
            for (std::size_t b = 0; b < grid.beatSeconds.size(); b += static_cast<std::size_t>(std::max(1, grid.numerator)))
                grid.downbeatSeconds.push_back(grid.beatSeconds[b]);
        }
    }

    if (! grid.ok) {
        grid.bpm = options.bpmHint > 20.0 ? std::clamp(options.bpmHint, 20.0, 300.0) : 120.0;
        grid.confidence = 0.25;
        grid.ok = true;
    }

    grid.usedOnnx = false;
    grid.usedDirectMl = false;
    grid.backend = "DSP Onset Tempo";
    return grid;
}

std::vector<PitchFrame> AudioToMidiEngine::extractMonophonicPitch(const std::vector<float>& mono16k,
                                                                  const AudioToMidiOptions& options,
                                                                  bool* outUsedOnnx,
                                                                  bool* outUsedDml,
                                                                  juce::String* outBackend,
                                                                  const std::function<bool()>& shouldAbort)
{
    if (outUsedOnnx != nullptr) *outUsedOnnx = false;
    if (outUsedDml != nullptr) *outUsedDml = false;
    if (outBackend != nullptr) *outBackend = "DSP YIN";

    if (mono16k.empty() || (shouldAbort && shouldAbort()))
        return {};

    if (options.preferOnnx) {
        const auto swiftFile = OnnxRuntimeBridge::locateModelFile("swift_f0.onnx");
        if (swiftFile.existsAsFile()) {
            auto& bridge = OnnxRuntimeBridge::shared();
            if (auto sess = bridge.getOrLoadSession(swiftFile, options.preferDirectMl);
                sess != nullptr && sess->isValid() && ! sess->inputs().empty()) {
                float fminVal = static_cast<float>(std::clamp(options.minPitchHz, 20.0, 500.0));
                float fmaxVal = static_cast<float>(std::clamp(options.maxPitchHz, fminVal + 50.0, 4000.0));

                auto runSwiftChunk = [&](const float* chunkPtr, std::size_t chunkLen, std::vector<float>& pitchesOut, std::vector<float>& confsOut) -> bool {
                    std::vector<OnnxRuntimeBridge::FloatInput> feeds;
                    for (const auto& spec : sess->inputs()) {
                        if (containsIgnoreCase(spec.name, "fmin")) {
                            feeds.push_back({ spec.name, spec.shape, &fminVal, 1 });
                        } else if (containsIgnoreCase(spec.name, "fmax")) {
                            feeds.push_back({ spec.name, spec.shape, &fmaxVal, 1 });
                        } else {
                            std::vector<std::int64_t> audioShape;
                            if (spec.shape.size() <= 1)
                                audioShape = { static_cast<std::int64_t>(chunkLen) };
                            else if (spec.shape.size() == 2)
                                audioShape = { 1, static_cast<std::int64_t>(chunkLen) };
                            else
                                audioShape = { 1, static_cast<std::int64_t>(chunkLen), 1 };
                            feeds.push_back({ spec.name, audioShape, chunkPtr, chunkLen });
                        }
                    }

                    if (shouldAbort && shouldAbort())
                        return false;
                    std::vector<OnnxRuntimeBridge::FloatOutput> outputs;
                    if (! sess->run(feeds, outputs) || outputs.empty())
                        return false;
                    if (shouldAbort && shouldAbort())
                        return false;

                    int pitchIdx = 0;
                    int confIdx = outputs.size() > 1 ? 1 : -1;
                    for (int i = 0; i < static_cast<int>(outputs.size()); ++i) {
                        if (containsIgnoreCase(outputs[static_cast<std::size_t>(i)].name, "pitch")
                            || containsIgnoreCase(outputs[static_cast<std::size_t>(i)].name, "f0")) {
                            pitchIdx = i;
                        } else if (containsIgnoreCase(outputs[static_cast<std::size_t>(i)].name, "conf")) {
                            confIdx = i;
                        }
                    }

                    pitchesOut = std::move(outputs[static_cast<std::size_t>(pitchIdx)].data);
                    if (confIdx >= 0)
                        confsOut = std::move(outputs[static_cast<std::size_t>(confIdx)].data);
                    else
                        confsOut.clear();
                    return ! pitchesOut.empty();
                };

                std::vector<PitchFrame> out;
                constexpr std::size_t kMaxSingleChunk = 480000; // 30 s @ 16 kHz (bounds DirectML workload)
                if (shouldAbort && shouldAbort())
                    return {};
                if (mono16k.size() <= kMaxSingleChunk) {
                    std::vector<float> pitches, confs;
                    if (runSwiftChunk(mono16k.data(), mono16k.size(), pitches, confs)) {
                        if (shouldAbort && shouldAbort())
                            return {};
                        out.reserve(pitches.size());
                        const double durationSec = static_cast<double>(mono16k.size()) / kSwiftF0SampleRate;
                        const double frameSec = durationSec / static_cast<double>(pitches.size());

                        for (std::size_t i = 0; i < pitches.size(); ++i) {
                            if ((i & 255u) == 0u && shouldAbort && shouldAbort())
                                return {};
                            const int s0 = static_cast<int>(std::floor(static_cast<double>(i) * frameSec * kSwiftF0SampleRate));
                            const int s1 = std::min(static_cast<int>(mono16k.size()), s0 + kSwiftF0HopSamples);
                            double sumSq = 0.0;
                            const int n = std::max(1, s1 - s0);
                            for (int s = s0; s < s1; ++s) {
                                const double x = mono16k[static_cast<std::size_t>(s)];
                                sumSq += x * x;
                            }

                            PitchFrame pf;
                            pf.timeSeconds = (static_cast<double>(i) + 0.5) * frameSec;
                            pf.hz = static_cast<double>(pitches[i]);
                            pf.confidence = i < confs.size() ? static_cast<double>(confs[i])
                                                             : (pf.hz > 1.0 ? 0.8 : 0.0);
                            pf.rms = std::sqrt(sumSq / static_cast<double>(n));
                            if (pf.hz < options.minPitchHz || pf.hz > options.maxPitchHz)
                                pf.confidence = 0.0;
                            out.push_back(pf);
                        }
                    }
                } else {
                    constexpr std::size_t kStride = 448000; // 28 s advance, 2 s overlap
                    bool okAll = true;
                    double coveredUntilSec = 0.0;
                    for (std::size_t start = 0; start < mono16k.size(); start += kStride) {
                        if (shouldAbort && shouldAbort())
                            return {};
                        const std::size_t len = std::min(kMaxSingleChunk, mono16k.size() - start);
                        std::vector<float> pitches, confs;
                        if (! runSwiftChunk(mono16k.data() + start, len, pitches, confs)) {
                            okAll = false;
                            break;
                        }
                        if (shouldAbort && shouldAbort())
                            return {};
                        const double chunkStartSec = static_cast<double>(start) / kSwiftF0SampleRate;
                        const double chunkDurSec = static_cast<double>(len) / kSwiftF0SampleRate;
                        const double frameSec = chunkDurSec / static_cast<double>(pitches.size());
                        const bool isLast = (start + len >= mono16k.size());
                        const double keepEndSec = isLast
                                                      ? chunkStartSec + chunkDurSec + 1.0
                                                      : (static_cast<double>(start + kStride) / kSwiftF0SampleRate) + 1.0;

                        for (std::size_t i = 0; i < pitches.size(); ++i) {
                            if ((i & 255u) == 0u && shouldAbort && shouldAbort())
                                return {};
                            const double tAbs = chunkStartSec + (static_cast<double>(i) + 0.5) * frameSec;
                            if (tAbs <= coveredUntilSec || tAbs > keepEndSec)
                                continue;
                            const int s0 = static_cast<int>(std::floor(tAbs * kSwiftF0SampleRate - 0.5 * kSwiftF0HopSamples));
                            const int clampedS0 = std::max(0, s0);
                            const int s1 = std::min(static_cast<int>(mono16k.size()), clampedS0 + kSwiftF0HopSamples);
                            double sumSq = 0.0;
                            const int n = std::max(1, s1 - clampedS0);
                            for (int s = clampedS0; s < s1; ++s) {
                                const double x = mono16k[static_cast<std::size_t>(s)];
                                sumSq += x * x;
                            }
                            PitchFrame pf;
                            pf.timeSeconds = tAbs;
                            pf.hz = static_cast<double>(pitches[i]);
                            pf.confidence = i < confs.size() ? static_cast<double>(confs[i])
                                                             : (pf.hz > 1.0 ? 0.8 : 0.0);
                            pf.rms = std::sqrt(sumSq / static_cast<double>(n));
                            if (pf.hz < options.minPitchHz || pf.hz > options.maxPitchHz)
                                pf.confidence = 0.0;
                            out.push_back(pf);
                            coveredUntilSec = tAbs;
                        }
                        if (isLast)
                            break;
                    }
                    if (! okAll)
                        out.clear();
                }

                if (! out.empty()) {
                    populateSpectralFlux(out, mono16k, shouldAbort);
                    if (shouldAbort && shouldAbort())
                        return {};
                    if (outUsedOnnx != nullptr) *outUsedOnnx = true;
                    if (outUsedDml != nullptr) *outUsedDml = sess->usedDirectMl();
                    if (outBackend != nullptr)
                        *outBackend = sess->usedDirectMl() ? "SwiftF0 ONNX (DirectML)" : "SwiftF0 ONNX (CPU)";
                    return out;
                }
            }
        }
    }

    if (shouldAbort && shouldAbort())
        return {};
    auto yinFrames = extractPitchYin(mono16k, options, shouldAbort);
    if (shouldAbort && shouldAbort())
        return {};
    populateSpectralFlux(yinFrames, mono16k, shouldAbort);
    if (shouldAbort && shouldAbort())
        return {};
    return yinFrames;
}

namespace {

double percentileOf(std::vector<double> values, double q)
{
    if (values.empty())
        return 0.0;
    std::sort(values.begin(), values.end());
    const double pos = std::clamp(q, 0.0, 1.0) * static_cast<double>(values.size() - 1);
    const auto lo = static_cast<std::size_t>(std::floor(pos));
    const auto hi = std::min(values.size() - 1, lo + 1);
    return values[lo] + (pos - static_cast<double>(lo)) * (values[hi] - values[lo]);
}

double gainToDb(double gain) noexcept
{
    return gain > 1.0e-9 ? 20.0 * std::log10(gain) : -180.0;
}

double dbToGain(double db) noexcept
{
    return std::pow(10.0, db / 20.0);
}

struct LevelGate
{
    double gate = 1.0e-4;   // frames below this level count as silence
    double active = 1.0e-3; // the take's loud level (95th percentile of frame levels)
};

/** The gate comes from the take's own level spread: a margin above its quiet frames (the noise
    floor), capped well below its loud level. The old floor was 8% of the loudest frame, which
    removed nearly every frame of a quiet take and the quiet phrases of a loud one. */
LevelGate levelGateFor(const std::vector<PitchFrame>& frames, double sensitivity)
{
    std::vector<double> levels;
    levels.reserve(frames.size());
    for (const auto& f : frames)
        levels.push_back(f.rms);

    LevelGate level;
    const double noise = percentileOf(levels, 0.10);
    level.active = std::max(1.0e-6, percentileOf(levels, 0.95));
    const double marginDb = 14.0 - 10.0 * sensitivity;   // 14 dB over the noise at 0, 4 dB at 1
    const double capDb = -(12.0 + 12.0 * sensitivity);   // never closer than 12-24 dB to the loud level
    level.gate = std::min(std::max(noise * dbToGain(marginDb), 1.0e-5), level.active * dbToGain(capDb));
    return level;
}

struct SustainShares
{
    double held = 0.0;         // active frames within 6 dB of the loudest frame around them
    double heldPitched = 0.0;  // the same, and carrying a confident pitch
};

/** How much of the take is held rather than decaying. A frame is held when it is within 6 dB of
    the loudest frame within 150 ms either side. A sung note sustains, so nearly all of its frames
    are held; a drum decays from the hit, so even a tuned kick or tom is held only at the hit. */
SustainShares sustainShares(const std::vector<PitchFrame>& frames)
{
    SustainShares shares;
    if (frames.size() < 3)
        return shares;

    const double frameStep = std::max(0.004, (frames.back().timeSeconds - frames.front().timeSeconds)
                                                 / static_cast<double>(frames.size() - 1));
    const auto reach = static_cast<std::size_t>(std::max(1L, std::lround(0.15 / frameStep)));
    const auto level = levelGateFor(frames, 0.5);
    const double heldRatio = dbToGain(-6.0);

    std::size_t active = 0, held = 0, heldPitched = 0;
    for (std::size_t t = 0; t < frames.size(); ++t) {
        if (frames[t].rms < level.gate)
            continue;
        ++active;
        double localMax = 0.0;
        for (std::size_t k = t >= reach ? t - reach : 0; k <= std::min(frames.size() - 1, t + reach); ++k)
            localMax = std::max(localMax, frames[k].rms);
        if (frames[t].rms < heldRatio * localMax)
            continue;
        ++held;
        if (frames[t].hz > 1.0 && frames[t].confidence >= 0.5)
            ++heldPitched;
    }
    if (active > 0) {
        shares.held = static_cast<double>(held) / static_cast<double>(active);
        shares.heldPitched = static_cast<double>(heldPitched) / static_cast<double>(active);
    }
    return shares;
}

/** Hits that die away at once, with silence between them and next to no pitch held. */
bool isSurelyBeat(const SustainShares& sustain, bool percussive)
{
    return percussive && sustain.held < 0.35 && sustain.heldPitched < 0.12;
}

} // namespace

/*  Melody and bass notes from pitch frames, in four steps:

    1. Soft voicing per frame from the tracker's confidence and the take's own level gate.
    2. A vibrato-proof centre line: a moving median over about one vibrato cycle. The median of
       a sine over its period is its centre, so vibrato of a semitone or more stays one note,
       where the old 3-frame median and leaky anchor split it into several.
    3. A Viterbi note model over rest + one state per semitone. Each frame scores a note by its
       distance from the raw pitch or the centre line, whichever is nearer (the centre explains
       vibrato, the raw pitch explains fast runs); leaving a note costs a fixed penalty that the
       Note Split slider lowers. Scoops and glides into a note are absorbed.
    4. Repeated notes on one pitch ("la la la") split at level dips, then notes shorter than
       the minimum merge into a neighbour of nearly the same pitch or are dropped. */
std::vector<TranscribedNote> AudioToMidiEngine::segmentMonophonicNotes(const std::vector<PitchFrame>& frames,
                                                                       const std::vector<float>& mono16k,
                                                                       const AudioToMidiOptions& options,
                                                                       const std::function<bool()>& shouldAbort)
{
    std::vector<TranscribedNote> notes;
    const std::size_t T = frames.size();
    if (T < 3)
        return notes;

    const auto aborted = [&shouldAbort] { return shouldAbort && shouldAbort(); };
    if (aborted())
        return {};

    const double frameStep = std::max(0.004, (frames.back().timeSeconds - frames.front().timeSeconds)
                                                 / static_cast<double>(T - 1));
    const double sens = std::clamp(options.sensitivity, 0.0, 1.0);
    const double split = std::clamp(options.noteSplit, 0.0, 1.0);

    // 1. Soft voicing.
    const auto level = levelGateFor(frames, sens);
    const double gateDb = gainToDb(level.gate);
    const double confFloor = std::clamp(options.minConfidence + (0.5 - sens) * 0.45, 0.08, 0.85);

    std::vector<double> raw(T, 0.0);       // MIDI pitch, 0 where the frame has none
    std::vector<double> voicing(T, 0.02);  // 0..1 belief that the frame is a sung note
    for (std::size_t t = 0; t < T; ++t) {
        if ((t & 255u) == 0u && aborted())
            return {};
        const auto& f = frames[t];
        if (f.hz <= 1.0 || f.hz < options.minPitchHz || f.hz > options.maxPitchHz)
            continue;
        raw[t] = hzToMidiFloat(f.hz);
        const double confTerm = 1.0 / (1.0 + std::exp(-(f.confidence - confFloor) * 12.0));
        const double levelTerm = 1.0 / (1.0 + std::exp(-(gainToDb(std::max(f.rms, 1.0e-9)) - gateDb) * 0.8));
        voicing[t] = std::clamp(confTerm * levelTerm, 0.02, 0.98);
    }

    // Multi-frame octave slips (up to ~6 frames / ~100 ms), a common tracker error, fold back to their context.
    std::vector<double> windowScratch;
    windowScratch.reserve(64);
    for (std::size_t t = 0; t < T; ++t) {
        if ((t & 127u) == 0u && aborted())
            return {};
        if (raw[t] <= 0.0)
            continue;
        windowScratch.clear();
        for (std::size_t k = t >= 12 ? t - 12 : 0; k <= std::min(T - 1, t + 12); ++k)
            if ((k + 3 < t || k > t + 3) && raw[k] > 0.0)
                windowScratch.push_back(raw[k]);
        if (windowScratch.size() < 6)
            continue;
        const double diff = raw[t] - medianInPlace(windowScratch);
        if (std::abs(std::abs(diff) - 12.0) < 0.9)
            raw[t] -= diff > 0.0 ? 12.0 : -12.0;
    }

    const std::vector<double> rawConcert = raw;

    // 2. Centre line: moving median over ~170 ms inside each pitched run, plus local vibrato detection.
    const int half = std::max(1, static_cast<int>(std::lround(std::max(10.0, options.centreHalfMs) * 0.001 / frameStep)));
    std::vector<double> centre(raw);
    for (std::size_t t = 0; t < T; ++t) {
        if (raw[t] <= 0.0)
            continue;
        windowScratch.clear();
        windowScratch.push_back(raw[t]);
        for (int d = 1; d <= half && t >= static_cast<std::size_t>(d) && raw[t - static_cast<std::size_t>(d)] > 0.0; ++d)
            windowScratch.push_back(raw[t - static_cast<std::size_t>(d)]);
        for (int d = 1; d <= half && t + static_cast<std::size_t>(d) < T && raw[t + static_cast<std::size_t>(d)] > 0.0; ++d)
            windowScratch.push_back(raw[t + static_cast<std::size_t>(d)]);
        centre[t] = medianInPlace(windowScratch);
    }

    std::vector<bool> inVibrato(T, false);
    {
        const int vibHalf = std::max(2, static_cast<int>(std::lround(0.150 / frameStep)));
        for (std::size_t t = 0; t < T; ++t) {
            if (raw[t] <= 0.0)
                continue;
            const std::size_t lo = t >= static_cast<std::size_t>(vibHalf) ? t - static_cast<std::size_t>(vibHalf) : 0;
            const std::size_t hi = std::min(T - 1, t + static_cast<std::size_t>(vibHalf));
            int prevSign = 0;
            int reversals = 0;
            double maxPos = 0.0;
            double minNeg = 0.0;
            int count = 0;
            for (std::size_t k = lo; k <= hi; ++k) {
                if (raw[k] <= 0.0)
                    continue;
                ++count;
                const double diff = raw[k] - centre[k];
                maxPos = std::max(maxPos, diff);
                minNeg = std::min(minNeg, diff);
                if (std::abs(diff) >= 0.07) {
                    const int sign = diff > 0.0 ? 1 : -1;
                    if (prevSign != 0 && sign != prevSign)
                        ++reversals;
                    prevSign = sign;
                }
            }
            const double spanSec = static_cast<double>(std::max(1, count - 1)) * frameStep;
            const double reversalRateHz = spanSec > 0.05 ? static_cast<double>(reversals) / spanSec : 0.0;
            // Vocal vibrato (~4-8 Hz) crosses its moving centre multiple times on both sides.
            inVibrato[t] = count >= 8
                           && reversals >= 2
                           && reversalRateHz >= 4.0 && reversalRateHz <= 18.0
                           && maxPos >= 0.12 && minNeg <= -0.12
                           && std::abs(raw[t] - centre[t]) <= 1.25;
        }
    }

    // 2a. Optional per-take tuning offset: circular mean on non-vibrato steady voiced frames.
    if (options.autoTuneReferencePitch) {
        double sumSin = 0.0, sumCos = 0.0, sumW = 0.0;
        int steadyCount = 0;
        for (std::size_t t = 1; t + 1 < T; ++t) {
            if (raw[t] <= 0.0 || voicing[t] < 0.5 || inVibrato[t])
                continue;
            const bool steadyPrev = raw[t - 1] > 0.0 && std::abs(raw[t] - raw[t - 1]) < 0.18;
            const bool steadyNext = raw[t + 1] > 0.0 && std::abs(raw[t + 1] - raw[t]) < 0.18;
            if (! (steadyPrev || steadyNext))
                continue;
            const double w = voicing[t];
            const double angle = juce::MathConstants<double>::twoPi * (raw[t] - std::floor(raw[t]));
            sumSin += w * std::sin(angle);
            sumCos += w * std::cos(angle);
            sumW += w;
            ++steadyCount;
        }
        if (steadyCount >= 12 && sumW > 1.0) {
            const double coherence = std::hypot(sumSin, sumCos) / sumW;
            const double offsetSemis = std::atan2(sumSin, sumCos) / juce::MathConstants<double>::twoPi;
            if (coherence >= 0.35 && std::abs(offsetSemis) >= 0.06) {
                for (std::size_t t = 0; t < T; ++t) {
                    if (raw[t] > 0.0) {
                        raw[t] -= offsetSemis;
                        centre[t] -= offsetSemis;
                    }
                }
            }
        }
    }

    // 2b. Multi-cue onset strength (neural pitch-gated Basic Pitch onsets + acoustic flux/RMS/confidence).
    bool hasNeuralOnset = false;
    std::vector<double> neuralOnset(T, 0.0);
    if (options.useNeuralOnsets) {
        for (std::size_t t = 0; t < T; ++t) {
            if (frames[t].onsetProb > 0.05)
                hasNeuralOnset = true;
            neuralOnset[t] = std::clamp((frames[t].onsetProb - 0.10) / 0.65, 0.0, 1.0);
        }
    }

    std::vector<double> onsetStrength(T, 0.0);
    std::vector<double> rmsValleyDepth(T, 1.0); // ratio here / min(localBeforeMax, localAfterMax) in +-150 ms
    std::vector<bool> onsetConfDip(T, false);
    std::vector<double> fluxVals(T, 0.0);
    bool hasFlux = false;
    for (std::size_t t = 0; t < T; ++t) {
        fluxVals[t] = frames[t].spectralFlux;
        if (fluxVals[t] > 1.0e-6)
            hasFlux = true;
    }
    if (! hasFlux && ! mono16k.empty()) {
        fluxVals = computeSpectralFluxAtTimes16k(mono16k, frames);
        for (double v : fluxVals)
            if (v > 1.0e-6) { hasFlux = true; break; }
    }

    if (options.useOnsetCues) {
        const int rmsReach = std::max(2, static_cast<int>(std::lround(0.150 / frameStep)));
        const int fluxHalf = std::max(4, static_cast<int>(std::lround(0.250 / frameStep)));
        for (std::size_t t = 1; t + 1 < T; ++t) {
            if (frames[t].rms < level.gate * 0.5)
                continue;

            // Local +-150 ms RMS valley
            double beforePeak = 0.0, afterPeak = 0.0;
            const std::size_t rLo = t >= static_cast<std::size_t>(rmsReach) ? t - static_cast<std::size_t>(rmsReach) : 0;
            const std::size_t rHi = std::min(T - 1, t + static_cast<std::size_t>(rmsReach));
            for (std::size_t k = rLo; k < t; ++k) beforePeak = std::max(beforePeak, frames[k].rms);
            for (std::size_t k = t + 1; k <= rHi; ++k) afterPeak = std::max(afterPeak, frames[k].rms);
            const double localSide = std::min(beforePeak, afterPeak);
            const double ratio = localSide > 1.0e-7 ? frames[t].rms / localSide : 1.0;
            rmsValleyDepth[t] = ratio;

            double rmsCue = 0.0;
            if (frames[t].rms <= frames[t - 1].rms && frames[t].rms <= frames[t + 1].rms && localSide > level.gate)
                rmsCue = std::clamp((0.80 - ratio) / 0.45, 0.0, 1.0);

            // Confidence dip around voiced frames
            double confCue = 0.0;
            if (frames[t].confidence <= frames[t - 1].confidence && frames[t].confidence <= frames[t + 1].confidence) {
                double cBefore = 0.0, cAfter = 0.0;
                for (std::size_t k = t >= 3 ? t - 3 : 0; k < t; ++k) cBefore = std::max(cBefore, frames[k].confidence);
                for (std::size_t k = t + 1; k <= std::min(T - 1, t + 3); ++k) cAfter = std::max(cAfter, frames[k].confidence);
                const double dip = std::min(cBefore, cAfter) - frames[t].confidence;
                confCue = std::clamp((dip - 0.12) / 0.45, 0.0, 1.0);
                onsetConfDip[t] = (confCue > 0.25);
            }

            // Adaptive log-spectral flux peak
            double fluxCue = 0.0;
            if (hasFlux && fluxVals[t] >= fluxVals[t - 1] && fluxVals[t] >= fluxVals[t + 1]) {
                windowScratch.clear();
                const std::size_t fLo = t >= static_cast<std::size_t>(fluxHalf) ? t - static_cast<std::size_t>(fluxHalf) : 0;
                const std::size_t fHi = std::min(T - 1, t + static_cast<std::size_t>(fluxHalf));
                for (std::size_t k = fLo; k <= fHi; ++k)
                    windowScratch.push_back(fluxVals[k]);
                const double fMed = std::max(1.0e-3, medianInPlace(windowScratch));
                const double norm = fluxVals[t] / fMed;
                fluxCue = std::clamp((norm - 1.35) / 2.0, 0.0, 1.0);
            }

            onsetStrength[t] = std::clamp(0.45 * fluxCue + 0.30 * rmsCue + 0.25 * confCue, 0.0, 1.0);
        }
    }

    // 3. Viterbi over rest (state 0) and semitone (or half-semitone) states in the pitch range.
    const bool useHalfStep = options.useRawPitchMedian || options.useVibratoBand;
    const int stepsPerSemi = useHalfStep ? 2 : 1;
    const int lowNote = std::clamp(static_cast<int>(std::floor(hzToMidiFloat(std::max(8.0, options.minPitchHz)))), 0, 127);
    const int highNote = std::clamp(static_cast<int>(std::ceil(hzToMidiFloat(std::max(16.0, options.maxPitchHz)))), lowNote, 127);
    const int numStates = (highNote - lowNote) * stepsPerSemi + 2;
    const double kSigma = useHalfStep ? options.viterbiSigma : 0.45;
    constexpr double kNoPitchPenalty = 8.0;  // a note frame with no pitch at all
    const double kCostOn = options.onsetCostOnOff;
    const double kCostOff = options.onsetCostOnOff;
    constexpr double kIntervalCost = 0.12;   // per semitone of leap, up to an octave
    const double costChange = std::max(1.0, options.changeCostBase - 6.0 * split);

    auto stateTargetMidi = [&](int s) -> double {
        return static_cast<double>(lowNote) + static_cast<double>(s - 1) / static_cast<double>(stepsPerSemi);
    };

    auto emission = [&](std::size_t t, int s) {
        if (s == 0)
            return std::log(1.0 - voicing[t]);
        const double e = std::log(voicing[t]);
        if (raw[t] <= 0.0)
            return e - kNoPitchPenalty;
        const double target = stateTargetMidi(s);
        const double guard = options.useVibratoBand
                                 ? (options.centreGuardSemis > 90.0 ? 1.2 : options.centreGuardSemis)
                                 : options.centreGuardSemis;
        const bool useCentre = std::abs(raw[t] - centre[t]) <= guard;
        const double d = (useCentre ? std::min(std::abs(raw[t] - target), std::abs(centre[t] - target))
                                    : std::abs(raw[t] - target)) / kSigma;
        return e - 0.5 * d * d;
    };

    std::vector<double> score(static_cast<std::size_t>(numStates)), next(static_cast<std::size_t>(numStates));
    std::vector<std::uint16_t> back(T * static_cast<std::size_t>(numStates), 0);
    for (int s = 0; s < numStates; ++s)
        score[static_cast<std::size_t>(s)] = emission(0, s) - (s == 0 ? 0.0 : kCostOn);

    for (std::size_t t = 1; t < T; ++t) {
        if (aborted())
            return {};
        const double combinedOnset = std::max(options.useOnsetCues ? onsetStrength[t] : 0.0,
                                              (options.useNeuralOnsets && hasNeuralOnset) ? neuralOnset[t] : 0.0);
        const double stepCostChange = (options.useOnsetCues || (options.useNeuralOnsets && hasNeuralOnset))
                                          ? std::max(1.2, costChange * (1.0 - 0.55 * combinedOnset))
                                          : costChange;
        const int maxSpan = 12 * stepsPerSemi;
        int farBestIdx = 1;
        double farBestScore = -1.0e18;
        for (int j = 1; j < numStates; ++j) {
            if (score[static_cast<std::size_t>(j)] > farBestScore) {
                farBestScore = score[static_cast<std::size_t>(j)];
                farBestIdx = j;
            }
        }
        const double farBestTransition = farBestScore - stepCostChange - kIntervalCost * 12.0;

        for (int s = 0; s < numStates; ++s) {
            double best = score[static_cast<std::size_t>(s)];
            int from = s;
            if (s == 0) {
                if (numStates > 1) {
                    const double c = farBestScore - kCostOff;
                    if (c > best) { best = c; from = farBestIdx; }
                }
            } else {
                if (score[0] - kCostOn > best) { best = score[0] - kCostOn; from = 0; }
                if (farBestIdx != s && farBestTransition > best) { best = farBestTransition; from = farBestIdx; }
                const int jLo = std::max(1, s - maxSpan);
                const int jHi = std::min(numStates - 1, s + maxSpan);
                for (int j = jLo; j <= jHi; ++j) {
                    if (j == s)
                        continue;
                    const double semis = static_cast<double>(std::abs(j - s)) / static_cast<double>(stepsPerSemi);
                    const double c = score[static_cast<std::size_t>(j)] - stepCostChange
                                     - kIntervalCost * semis;
                    if (c > best) { best = c; from = j; }
                }
            }
            next[static_cast<std::size_t>(s)] = best + emission(t, s);
            back[t * static_cast<std::size_t>(numStates) + static_cast<std::size_t>(s)] = static_cast<std::uint16_t>(from);
        }
        std::swap(score, next);
    }

    std::vector<int> path(T, 0);
    int state = static_cast<int>(std::distance(score.begin(), std::max_element(score.begin(), score.end())));
    for (std::size_t t = T; t-- > 0;) {
        if ((t & 1023u) == 0u && aborted())
            return {};
        path[t] = state;
        if (t > 0)
            state = back[t * static_cast<std::size_t>(numStates) + static_cast<std::size_t>(state)];
    }

    // 4a. Runs of one note state, then splits at level dips / onset cues for repeated same-pitch notes.
    struct Segment { std::size_t start = 0; std::size_t end = 0; int state = 0; bool splitByOnset = false; };
    std::vector<Segment> runs;
    for (std::size_t t = 0; t < T;) {
        if ((t & 1023u) == 0u && aborted())
            return {};
        if (path[t] == 0) { ++t; continue; }
        Segment seg { t, t + 1, path[t], false };
        while (seg.end < T && path[seg.end] == seg.state)
            ++seg.end;
        runs.push_back(seg);
        t = seg.end;
    }

    const double minNoteSec = std::max(0.03, options.minNoteMs * 0.001 * (1.4 - 0.6 * split));
    const double minOnsetNoteSec = std::max(0.045, minNoteSec * 0.72);
    const auto minFrames = static_cast<std::size_t>(std::max(2L, std::lround(minNoteSec / frameStep)));
    const auto repeatMinFrames = static_cast<std::size_t>(std::max(4L, std::lround(
        std::max(0.060, minNoteSec * 0.90) / frameStep)));
    const double dipRatio = 0.3 + 0.3 * split;   // -10.5 dB at 0, -4.4 dB at 1 (legacy whole-run)
    const double localDipRatio = 0.38 + 0.27 * split; // ~-5.8 dB at 0.5 with local +-150 ms side peaks

    std::vector<Segment> segments;
    std::vector<double> suffixRmsMax;
    const bool useLegacyWholeRunSplit = ! options.useOnsetCues && ! (options.useNeuralOnsets && hasNeuralOnset);
    for (const auto& run : runs) {
        if (aborted())
            return {};
        const std::size_t runLen = run.end - run.start;
        double prefixRmsMax = 0.0;
        if (useLegacyWholeRunSplit && runLen > 0) {
            suffixRmsMax.assign(runLen, 0.0);
            double running = 0.0;
            for (std::size_t idx = runLen; idx-- > 0;) {
                running = std::max(running, frames[run.start + idx].rms);
                suffixRmsMax[idx] = running;
            }
        }
        std::size_t cutStart = run.start;
        std::size_t prefixUpTo = run.start;
        bool nextSplitFlag = false;
        const auto scanMin = (options.useNeuralOnsets && hasNeuralOnset) ? repeatMinFrames : minFrames;
        for (std::size_t t = run.start + scanMin; t + scanMin < run.end; ++t) {
            if (useLegacyWholeRunSplit)
                while (prefixUpTo < t)
                    prefixRmsMax = std::max(prefixRmsMax, frames[prefixUpTo++].rms);
            if (t < cutStart + scanMin)
                continue;
            const bool neuralPeak = options.useNeuralOnsets && hasNeuralOnset
                                    && ! inVibrato[t]
                                    && frames[t].onsetProb >= (0.50 - 0.22 * split)
                                    && frames[t].onsetProb > frames[t - 1].onsetProb * 1.30
                                    && frames[t].onsetProb > frames[t + 1].onsetProb
                                    && (rmsValleyDepth[t] < 0.86 || onsetConfDip[t] || frames[t].onsetProb >= 0.72);
            bool acousticSplit = false;
            if (options.useOnsetCues) {
                const bool localRmsSplit = frames[t].rms <= frames[t - 1].rms
                                           && frames[t].rms <= frames[t + 1].rms
                                           && rmsValleyDepth[t] < localDipRatio;
                const bool strongOnsetSplit = onsetStrength[t] >= (0.68 - 0.22 * split)
                                              && onsetStrength[t] >= onsetStrength[t - 1]
                                              && onsetStrength[t] > onsetStrength[t + 1]
                                              && (rmsValleyDepth[t] < 0.78 || onsetConfDip[t]);
                acousticSplit = localRmsSplit || strongOnsetSplit;
            } else if (useLegacyWholeRunSplit) {
                const double here = frames[t].rms;
                if (here <= frames[t - 1].rms && here <= frames[t + 1].rms) {
                    const double before = prefixRmsMax;
                    const double after = (t + 1 < run.end) ? suffixRmsMax[t + 1 - run.start] : 0.0;
                    acousticSplit = here < dipRatio * std::min(before, after);
                }
            }
            if (neuralPeak || acousticSplit) {
                segments.push_back({ cutStart, t, run.state, nextSplitFlag });
                cutStart = t;
                nextSplitFlag = true;
                prefixRmsMax = 0.0;
                prefixUpTo = t;
            }
        }
        segments.push_back({ cutStart, run.end, run.state, nextSplitFlag });
    }

    // 4b. Notes: pitch from each segment, merge same-integer-pitch neighbors without an onset split,
    //     then absorb short scoops/fall-offs.
    struct Draft {
        std::size_t start = 0;
        std::size_t end = 0;
        int pitch = 60;
        double startSec = 0.0;
        double endSec = 0.0;
        bool isShort = false;
        bool splitByOnset = false;
    };
    std::vector<Draft> drafts;
    drafts.reserve(segments.size());
    for (std::size_t si = 0; si < segments.size(); ++si) {
        if (aborted())
            return {};
        const auto& seg = segments[si];
        const std::size_t len = seg.end - seg.start;
        const double stateTarget = stateTargetMidi(seg.state);
        const int statePitch = static_cast<int>(std::llround(stateTarget));

        std::vector<double> middle;
        if (! options.useRawPitchMedian) {
            const std::size_t trim = len >= 5 ? len * 15 / 100 : 0;
            for (std::size_t k = seg.start + trim; k < seg.end - trim; ++k)
                if (raw[k] > 0.0)
                    middle.push_back(centre[k]);
        } else if (len < 10) {
            const std::size_t trim = len >= 5 ? len * 20 / 100 : 0;
            for (std::size_t k = seg.start + trim; k < seg.end - trim; ++k)
                if (raw[k] > 0.0)
                    middle.push_back(raw[k]);
        } else {
            // Within-segment clamped moving median: smooths vibrato without bleeding across note boundaries.
            const std::size_t trim = len * 15 / 100;
            for (std::size_t k = seg.start + trim; k < seg.end - trim; ++k) {
                if (raw[k] <= 0.0)
                    continue;
                windowScratch.clear();
                windowScratch.push_back(raw[k]);
                for (int d = 1; d <= half && k >= seg.start + static_cast<std::size_t>(d) && raw[k - static_cast<std::size_t>(d)] > 0.0; ++d)
                    windowScratch.push_back(raw[k - static_cast<std::size_t>(d)]);
                for (int d = 1; d <= half && k + static_cast<std::size_t>(d) < seg.end && raw[k + static_cast<std::size_t>(d)] > 0.0; ++d)
                    windowScratch.push_back(raw[k + static_cast<std::size_t>(d)]);
                middle.push_back(medianInPlace(windowScratch));
            }
        }
        int pitch = statePitch;
        if (! middle.empty()) {
            const double med = medianOf(middle);
            const int measured = static_cast<int>(std::llround(med));
            if (std::abs(measured - stateTarget) <= (useHalfStep ? 1.25 : 1.0))
                pitch = measured;
        }

        Draft d;
        d.start = seg.start;
        d.end = seg.end;
        d.pitch = std::clamp(pitch, 0, 127);
        const double onsetLead = useHalfStep ? 0.70 : 0.50;
        d.startSec = std::max(0.0, frames[seg.start].timeSeconds - onsetLead * frameStep);
        d.endSec = frames[seg.end - 1].timeSeconds + 0.5 * frameStep;
        d.splitByOnset = seg.splitByOnset;
        drafts.push_back(d);
    }

    const auto touching = [frameStep](const Draft& a, const Draft& b) { return b.startSec - a.endSec <= 1.5 * frameStep; };
    if (useHalfStep && ! drafts.empty()) {
        std::vector<Draft> merged;
        merged.reserve(drafts.size());
        merged.push_back(drafts.front());
        for (std::size_t i = 1; i < drafts.size(); ++i) {
            auto& prev = merged.back();
            const auto& cur = drafts[i];
            if (touching(prev, cur) && prev.pitch == cur.pitch && ! cur.splitByOnset) {
                prev.end = cur.end;
                prev.endSec = cur.endSec;
            } else {
                merged.push_back(cur);
            }
        }
        drafts = std::move(merged);
    }

    for (std::size_t i = 0; i < drafts.size(); ++i) {
        const double durSec = static_cast<double>(drafts[i].end - drafts[i].start) * frameStep;
        double segMinSec = minNoteSec;
        const double edgeOnset = (drafts[i].start < T)
                                     ? std::max(frames[drafts[i].start].onsetProb,
                                                drafts[i].start + 1 < drafts[i].end ? frames[drafts[i].start + 1].onsetProb : 0.0)
                                     : 0.0;
        if (options.useNeuralOnsets && hasNeuralOnset && edgeOnset >= 0.38)
            segMinSec = minOnsetNoteSec;
        drafts[i].isShort = durSec < segMinSec;
    }
    for (std::size_t i = 0; i < drafts.size(); ++i) {
        if (! drafts[i].isShort)
            continue;
        const auto& d = drafts[i];
        const int prevDist = i > 0 && ! drafts[i - 1].isShort && touching(drafts[i - 1], d)
                                 ? std::abs(drafts[i - 1].pitch - d.pitch) : 99;
        const int nextDist = i + 1 < drafts.size() && ! drafts[i + 1].isShort && touching(d, drafts[i + 1])
                                 ? std::abs(drafts[i + 1].pitch - d.pitch) : 99;
        if (prevDist <= 2 && prevDist <= nextDist) {
            drafts[i - 1].end = d.end;
            drafts[i - 1].endSec = d.endSec;
        } else if (nextDist <= 2) {
            if (! options.capScoopOnset || (d.endSec - d.startSec) <= 0.035) {
                drafts[i + 1].start = d.start;
                drafts[i + 1].startSec = d.startSec;
            }
        }
    }

    for (const auto& d : drafts) {
        if (d.isShort)
            continue;
        const std::size_t len = d.end - d.start;

        double peak = 0.0, confSum = 0.0;
        for (std::size_t k = d.start; k < d.end; ++k) {
            peak = std::max(peak, frames[k].rms);
            confSum += frames[k].confidence;
        }

        TranscribedNote note;
        note.startSeconds = d.startSec;
        note.durationSeconds = d.endSec - d.startSec;
        note.pitch = d.pitch;
        note.confidence = std::clamp(confSum / static_cast<double>(len), 0.0, 1.0);
        const double normAmp = std::clamp(peak / level.active, 0.0, 1.0);
        note.velocity = std::clamp(static_cast<int>(std::llround(36.0 + 86.0 * std::sqrt(normAmp))), 24, 124);
        note.articulation = "monophonic";

        if (options.extractPitchBends) {
            for (std::size_t k = d.start; k < d.end; ++k) {
                if (rawConcert[k] <= 0.0)
                    continue;
                const double cents = std::clamp((rawConcert[k] - static_cast<double>(d.pitch)) * 100.0, -200.0, 200.0);
                note.pitchBendCents.emplace_back(frames[k].timeSeconds - d.startSec, cents);
            }
        }

        notes.push_back(std::move(note));
    }

    return notes;
}

namespace {

struct BasicPitchPosteriorgram
{
    bool ok = false;
    bool usedDirectMl = false;
    double frameSec = 0.0;
    int totalFrames = 0;
    static constexpr int kBins = 88;
    static constexpr int kContourBins = 264;
    std::vector<float> fullNote;
    std::vector<float> fullOnset;
    std::vector<float> fullContour;
};

BasicPitchPosteriorgram runBasicPitchPosteriorgram(const std::vector<float>& mono22k,
                                                  const AudioToMidiOptions& options,
                                                  bool includeContour,
                                                  const std::function<bool()>& shouldAbort = {})
{
    BasicPitchPosteriorgram out;
    if (mono22k.empty() || ! options.preferOnnx)
        return out;
    const auto aborted = [&shouldAbort] { return shouldAbort && shouldAbort(); };
    if (aborted())
        return out;

    const auto bpFile = OnnxRuntimeBridge::locateModelFile("basic_pitch.onnx");
    if (! bpFile.existsAsFile())
        return out;

    const double durationSec = static_cast<double>(mono22k.size()) / kBasicPitchSampleRate;
    const bool useDml = options.preferDirectMl && durationSec <= 45.0;

    auto& bridge = OnnxRuntimeBridge::shared();
    auto sess = bridge.getOrLoadSession(bpFile, useDml);
    if (sess == nullptr || ! sess->isValid() || sess->inputs().empty())
        return out;

    const auto& inSpec = sess->inputs().front();
    const int hopSamples = kBasicPitchWindowSamples - kBasicPitchOverlapSamples;
    const int nWinFrames = 172;
    const double frameSec = static_cast<double>(kBasicPitchWindowSamples)
                            / (kBasicPitchSampleRate * static_cast<double>(nWinFrames));

    const int totalFrames = std::max(1, static_cast<int>(std::ceil(
        static_cast<double>(mono22k.size()) / (kBasicPitchSampleRate * frameSec))));

    if (includeContour) {
        out.fullNote.assign(static_cast<std::size_t>(totalFrames * BasicPitchPosteriorgram::kBins), 0.0f);
        out.fullContour.assign(static_cast<std::size_t>(totalFrames * BasicPitchPosteriorgram::kContourBins), 0.0f);
    }
    out.fullOnset.assign(static_cast<std::size_t>(totalFrames * BasicPitchPosteriorgram::kBins), 0.0f);
    std::vector<float> frameWeight(static_cast<std::size_t>(totalFrames), 0.0f);

    std::vector<float> chunk(static_cast<std::size_t>(kBasicPitchWindowSamples), 0.0f);
    const std::vector<std::int64_t> inShape = (inSpec.shape.size() <= 2)
                                                  ? std::vector<std::int64_t> { 1, kBasicPitchWindowSamples }
                                                  : std::vector<std::int64_t> { 1, kBasicPitchWindowSamples, 1 };

    bool allOk = true;
    for (int winStart = 0; winStart < static_cast<int>(mono22k.size()) || winStart == 0; winStart += hopSamples) {
        if (aborted())
            return {};
        std::fill(chunk.begin(), chunk.end(), 0.0f);
        const int copyCount = std::min(kBasicPitchWindowSamples,
                                       std::max(0, static_cast<int>(mono22k.size()) - winStart));
        if (copyCount > 0)
            std::copy_n(mono22k.data() + winStart, copyCount, chunk.data());

        OnnxRuntimeBridge::FloatInput feed {
            inSpec.name, inShape, chunk.data(), chunk.size()
        };
        std::vector<OnnxRuntimeBridge::FloatOutput> outputs;
        if (! sess->run({ feed }, outputs) || outputs.size() < 2) {
            allOk = false;
            break;
        }
        if (aborted())
            return {};

        int contourIdx = -1;
        std::vector<int> bins88;
        for (int k = 0; k < static_cast<int>(outputs.size()); ++k) {
            const auto& s = outputs[static_cast<std::size_t>(k)].shape;
            const std::int64_t lastDim = s.empty() ? 0 : s.back();
            if (lastDim == BasicPitchPosteriorgram::kContourBins
                || containsIgnoreCase(outputs[static_cast<std::size_t>(k)].name, "contour"))
                contourIdx = k;
            else if (lastDim == BasicPitchPosteriorgram::kBins)
                bins88.push_back(k);
        }
        if (bins88.size() < 2) {
            allOk = false;
            break;
        }

        int noteIdx = bins88[0];
        int onsetIdx = bins88[1];
        if (containsIgnoreCase(outputs[static_cast<std::size_t>(bins88[0])].name, "onset")) {
            onsetIdx = bins88[0];
            noteIdx = bins88[1];
        } else if (containsIgnoreCase(outputs[static_cast<std::size_t>(bins88[1])].name, "onset")) {
            noteIdx = bins88[0];
            onsetIdx = bins88[1];
        } else {
            auto meanAbs = [](const std::vector<float>& v) {
                double s = 0.0;
                for (float x : v)
                    s += std::abs(x);
                return v.empty() ? 0.0 : s / static_cast<double>(v.size());
            };
            if (meanAbs(outputs[static_cast<std::size_t>(bins88[0])].data)
                < meanAbs(outputs[static_cast<std::size_t>(bins88[1])].data)) {
                onsetIdx = bins88[0];
                noteIdx = bins88[1];
            }
        }

        const auto& nData = outputs[static_cast<std::size_t>(noteIdx)].data;
        const auto& oData = outputs[static_cast<std::size_t>(onsetIdx)].data;
        const int actualFrames = static_cast<int>(oData.size() / static_cast<std::size_t>(BasicPitchPosteriorgram::kBins));
        const int baseFrame = static_cast<int>(std::llround(
            (static_cast<double>(winStart) / kBasicPitchSampleRate) / frameSec));

        const int trimStart = (winStart == 0) ? 0 : 12;
        const int trimEnd = (winStart + kBasicPitchWindowSamples >= static_cast<int>(mono22k.size()))
                                ? actualFrames
                                : std::max(trimStart, actualFrames - 12);

        for (int lf = trimStart; lf < trimEnd; ++lf) {
            const int gf = baseFrame + lf;
            if (gf < 0 || gf >= totalFrames)
                continue;
            const float edgeDist = static_cast<float>(std::min(lf + 1, actualFrames - lf));
            const float w = std::clamp(edgeDist / 16.0f, 0.1f, 1.0f);
            frameWeight[static_cast<std::size_t>(gf)] += w;

            for (int b = 0; b < BasicPitchPosteriorgram::kBins; ++b) {
                const std::size_t srcOff = static_cast<std::size_t>(lf * BasicPitchPosteriorgram::kBins + b);
                const std::size_t dstOff = static_cast<std::size_t>(gf * BasicPitchPosteriorgram::kBins + b);
                if (includeContour && srcOff < nData.size())
                    out.fullNote[dstOff] += nData[srcOff] * w;
                if (srcOff < oData.size())
                    out.fullOnset[dstOff] += oData[srcOff] * w;
            }
            if (includeContour && contourIdx >= 0) {
                const auto& cData = outputs[static_cast<std::size_t>(contourIdx)].data;
                for (int c = 0; c < BasicPitchPosteriorgram::kContourBins; ++c) {
                    const std::size_t srcOff = static_cast<std::size_t>(lf * BasicPitchPosteriorgram::kContourBins + c);
                    const std::size_t dstOff = static_cast<std::size_t>(gf * BasicPitchPosteriorgram::kContourBins + c);
                    if (srcOff < cData.size())
                        out.fullContour[dstOff] += cData[srcOff] * w;
                }
            }
        }

        if (winStart + kBasicPitchWindowSamples >= static_cast<int>(mono22k.size()))
            break;
    }

    if (! allOk)
        return out;

    for (int gf = 0; gf < totalFrames; ++gf) {
        const float w = frameWeight[static_cast<std::size_t>(gf)];
        if (w <= 1.0e-5f)
            continue;
        const float invW = 1.0f / w;
        for (int b = 0; b < BasicPitchPosteriorgram::kBins; ++b) {
            const std::size_t off = static_cast<std::size_t>(gf * BasicPitchPosteriorgram::kBins + b);
            if (includeContour)
                out.fullNote[off] *= invW;
            out.fullOnset[off] *= invW;
        }
        if (includeContour) {
            for (int c = 0; c < BasicPitchPosteriorgram::kContourBins; ++c)
                out.fullContour[static_cast<std::size_t>(gf * BasicPitchPosteriorgram::kContourBins + c)] *= invW;
        }
    }

    auto normalizeProbabilities = [](std::vector<float>& buf) {
        if (buf.empty())
            return;
        bool outOfRange = false;
        for (float x : buf) {
            if (x < -1.0e-4f || x > 1.0001f) {
                outOfRange = true;
                break;
            }
        }
        if (outOfRange) {
            for (float& x : buf)
                x = sigmoid(x);
        } else {
            for (float& x : buf)
                x = std::clamp(x, 0.0f, 1.0f);
        }
    };
    if (includeContour)
        normalizeProbabilities(out.fullNote);
    normalizeProbabilities(out.fullOnset);

    out.ok = true;
    out.usedDirectMl = sess->usedDirectMl();
    out.frameSec = frameSec;
    out.totalFrames = totalFrames;
    return out;
}

/** Populates PitchFrame::onsetProb from Basic Pitch's onset head, gated strictly to +/-2 semitones
    around the active SwiftF0 fundamental pitch so upper harmonics never leak into monophonic notes. */
void populateBasicPitchOnsets(const juce::AudioBuffer<float>& audio,
                              double sampleRate,
                              const AudioToMidiOptions& options,
                              std::vector<PitchFrame>& frames,
                              const std::function<bool()>& shouldAbort = {},
                              std::vector<float>* mono22kCache = nullptr)
{
    if (! options.preferOnnx || ! options.useNeuralOnsets || frames.size() < 2)
        return;

    if (shouldAbort && shouldAbort())
        return;
    std::vector<float> ownedMono22k;
    if (mono22kCache != nullptr && mono22kCache->empty())
        *mono22kCache = toMonoResampled(audio, sampleRate, kBasicPitchSampleRate);
    const auto& mono22k = mono22kCache != nullptr ? *mono22kCache : (ownedMono22k = toMonoResampled(audio, sampleRate, kBasicPitchSampleRate));
    const auto bp = runBasicPitchPosteriorgram(mono22k, options, false, shouldAbort);
    if ((shouldAbort && shouldAbort()) || ! bp.ok || bp.frameSec <= 0.0 || bp.totalFrames < 3)
        return;

    const double swiftStart = frames.front().timeSeconds;
    const double swiftStep = std::max(0.004, (frames.back().timeSeconds - swiftStart)
                                                 / static_cast<double>(frames.size() - 1));

    // Precompute per-frame SwiftF0 MIDI pitch lookup.
    std::vector<int> frameMidi(frames.size(), -1);
    for (std::size_t i = 0; i < frames.size(); ++i)
        if (frames[i].hz > 1.0 && frames[i].hz >= options.minPitchHz && frames[i].hz <= options.maxPitchHz)
            frameMidi[i] = static_cast<int>(std::llround(AudioToMidiEngine::hzToMidiFloat(frames[i].hz)));

    // Map only sharp temporal local maxima in Basic Pitch's onset posteriorgram (shifted +14 ms to align
    // with SwiftF0's note-start frames) strictly within +/-2 semitones of the active pitch.
    for (int gf = 1; gf + 1 < bp.totalFrames; ++gf) {
        if ((gf & 255) == 0 && shouldAbort && shouldAbort())
            return;
        const double onsetSec = static_cast<double>(gf) * bp.frameSec + 0.014;
        const auto swiftIdx = static_cast<long>(std::llround((onsetSec - swiftStart) / swiftStep));
        if (swiftIdx < 0 || swiftIdx >= static_cast<long>(frames.size()))
            continue;
        const auto i = static_cast<std::size_t>(swiftIdx);

        const int midi = frameMidi[i] >= 0 ? frameMidi[i]
                                           : (i + 1 < frames.size() && frameMidi[i + 1] >= 0 ? frameMidi[i + 1] : -1);
        if (midi < 0)
            continue;

        const int bLo = std::clamp(midi - 2 - 21, 0, BasicPitchPosteriorgram::kBins - 1);
        const int bHi = std::clamp(midi + 2 - 21, 0, BasicPitchPosteriorgram::kBins - 1);
        double bestPeak = 0.0;
        for (int b = bLo; b <= bHi; ++b) {
            const float v = bp.fullOnset[static_cast<std::size_t>(gf * BasicPitchPosteriorgram::kBins + b)];
            const float vPrev = bp.fullOnset[static_cast<std::size_t>((gf - 1) * BasicPitchPosteriorgram::kBins + b)];
            const float vNext = bp.fullOnset[static_cast<std::size_t>((gf + 1) * BasicPitchPosteriorgram::kBins + b)];
            if (v >= 0.25f && v >= vPrev && v > vNext)
                bestPeak = std::max(bestPeak, static_cast<double>(v));
        }
        frames[i].onsetProb = std::max(frames[i].onsetProb, std::clamp(bestPeak, 0.0, 1.0));
    }
}

} // namespace

std::vector<TranscribedNote> AudioToMidiEngine::transcribePolyphonic(const juce::AudioBuffer<float>& buffer,
                                                                     double sampleRate,
                                                                     const AudioToMidiOptions& options,
                                                                     bool* outUsedOnnx,
                                                                     bool* outUsedDml,
                                                                     juce::String* outBackend,
                                                                     const std::function<bool()>& shouldAbort)
{
    if (outUsedOnnx != nullptr) *outUsedOnnx = false;
    if (outUsedDml != nullptr) *outUsedDml = false;
    if (outBackend != nullptr) *outBackend = "DSP Harmonic Comb";

    const auto aborted = [&shouldAbort] { return shouldAbort && shouldAbort(); };
    if (aborted())
        return {};

    const auto mono22k = toMonoResampled(buffer, sampleRate, kBasicPitchSampleRate);
    if (mono22k.empty() || aborted())
        return {};

    if (options.preferOnnx) {
        const auto bp = runBasicPitchPosteriorgram(mono22k, options, true, shouldAbort);
        if (aborted())
            return {};
        if (bp.ok) {
            constexpr int nBins = BasicPitchPosteriorgram::kBins;
            constexpr int nContourBins = BasicPitchPosteriorgram::kContourBins;
            const int totalFrames = bp.totalFrames;
            const double frameSec = bp.frameSec;
            const auto& fullNote = bp.fullNote;
            const auto& fullOnset = bp.fullOnset;
            const auto& fullContour = bp.fullContour;

            std::vector<TranscribedNote> notes;
            const double onsetThr = std::clamp(options.polyOnsetThreshold, 0.15, 0.90);
            const double frameThr = std::clamp(options.polyFrameThreshold, 0.10, 0.85);
            const double minNoteSec = std::max(0.035, options.minNoteMs * 0.001);

            for (int b = 0; b < nBins; ++b) {
                if (aborted())
                    return {};
                const int midiPitch = 21 + b;
                int f = 0;
                while (f < totalFrames) {
                    if ((f & 1023) == 0 && aborted())
                        return {};
                    const float o = fullOnset[static_cast<std::size_t>(f * nBins + b)];
                    const float n = fullNote[static_cast<std::size_t>(f * nBins + b)];
                    const float oPrev = f > 0 ? fullOnset[static_cast<std::size_t>((f - 1) * nBins + b)] : 0.0f;
                    const float oNext = f + 1 < totalFrames ? fullOnset[static_cast<std::size_t>((f + 1) * nBins + b)] : 0.0f;

                    const bool onsetPeak = (o >= onsetThr && o >= oPrev && o >= oNext);
                    const bool strongSustain = (n >= std::max(frameThr + 0.18, 0.45) && o >= 0.15f);
                    if (! onsetPeak && ! strongSustain) {
                        ++f;
                        continue;
                    }

                    const int segStart = f;
                    float peakAct = n;
                    float peakOnset = o;
                    int segEnd = f + 1;
                    while (segEnd < totalFrames) {
                        const float ns = fullNote[static_cast<std::size_t>(segEnd * nBins + b)];
                        const float os = fullOnset[static_cast<std::size_t>(segEnd * nBins + b)];
                        const float osPrev = fullOnset[static_cast<std::size_t>((segEnd - 1) * nBins + b)];
                        if ((segEnd - segStart) >= 4 && os >= std::max(onsetThr, 0.48) && os > osPrev * 1.45f)
                            break;

                        if (ns >= frameThr) {
                            peakAct = std::max(peakAct, ns);
                            peakOnset = std::max(peakOnset, os);
                            ++segEnd;
                        } else if (segEnd + 1 < totalFrames
                                   && fullNote[static_cast<std::size_t>((segEnd + 1) * nBins + b)] >= frameThr) {
                            segEnd += 2;
                        } else {
                            break;
                        }
                    }

                    const double startSec = static_cast<double>(segStart) * frameSec;
                    const double durSec = static_cast<double>(segEnd - segStart) * frameSec;
                    if (durSec >= minNoteSec) {
                        TranscribedNote tn;
                        tn.startSeconds = startSec;
                        tn.durationSeconds = durSec;
                        tn.pitch = midiPitch;
                        tn.confidence = std::clamp(0.6 * peakAct + 0.4 * peakOnset, 0.0, 1.0);
                        tn.velocity = std::clamp(static_cast<int>(std::llround(40.0 + 82.0 * tn.confidence)), 28, 122);
                        tn.articulation = "polyphonic";

                        if (options.extractPitchBends) {
                            const int centerC = 3 * b + 1;
                            for (int lf = segStart; lf < segEnd; ++lf) {
                                double num = 0.0;
                                double den = 0.0;
                                for (int d = -2; d <= 2; ++d) {
                                    const int ci = centerC + d;
                                    if (ci >= 0 && ci < nContourBins) {
                                        const float w = fullContour[static_cast<std::size_t>(lf * nContourBins + ci)];
                                        num += static_cast<double>(d) * (100.0 / 3.0) * static_cast<double>(w);
                                        den += static_cast<double>(w);
                                    }
                                }
                                if (den > 0.05) {
                                    const double cents = std::clamp(num / den, -200.0, 200.0);
                                    tn.pitchBendCents.emplace_back(static_cast<double>(lf - segStart) * frameSec, cents);
                                }
                            }
                        }

                        notes.push_back(std::move(tn));
                    }
                    f = segEnd;
                }
            }

            std::sort(notes.begin(), notes.end(), [](const TranscribedNote& a, const TranscribedNote& b) {
                if (std::abs(a.startSeconds - b.startSeconds) > 1.0e-4)
                    return a.startSeconds < b.startSeconds;
                return a.pitch < b.pitch;
            });

            if (outUsedOnnx != nullptr) *outUsedOnnx = true;
            if (outUsedDml != nullptr) *outUsedDml = bp.usedDirectMl;
            if (outBackend != nullptr)
                *outBackend = bp.usedDirectMl ? "BasicPitch ONNX (DirectML)" : "BasicPitch ONNX (CPU)";
            return notes;
        }
    }

    if (aborted())
        return {};
    return extractPolyphonicDsp(mono22k, options, shouldAbort);
}

std::vector<TranscribedNote> AudioToMidiEngine::transcribeDrums(const juce::AudioBuffer<float>& buffer,
                                                                double sampleRate,
                                                                const AudioToMidiOptions& options,
                                                                const std::function<bool()>& shouldAbort)
{
    std::vector<TranscribedNote> hits;
    const auto aborted = [&shouldAbort] { return shouldAbort && shouldAbort(); };
    if (aborted())
        return hits;
    auto mono = toMonoResampled(buffer, sampleRate, 44100.0);
    if (mono.size() < 1024 || aborted())
        return hits;

    // A hit is a rise, so the very first one needs some silence to rise from.
    constexpr int kLeadSamples = 1024;
    mono.insert(mono.begin(), kLeadSamples, 0.0f);

    constexpr double kSr = 44100.0;
    constexpr int kFftOrder = 9; // 512
    constexpr int kFftSize = 1 << kFftOrder;
    constexpr int kHop = 128; // ~2.9 ms

    juce::dsp::FFT fft(kFftOrder);
    std::vector<float> buf(static_cast<std::size_t>(kFftSize) * 2, 0.0f);
    std::vector<float> win(static_cast<std::size_t>(kFftSize), 0.0f);
    for (int i = 0; i < kFftSize; ++i) {
        win[static_cast<std::size_t>(i)] = 0.5f - 0.5f * std::cos(
            juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(kFftSize - 1));
    }

    const int nFrames = std::max(0, static_cast<int>(mono.size()) / kHop);
    if (nFrames < 3)
        return hits;

    std::vector<double> flux(static_cast<std::size_t>(nFrames), 0.0);
    std::vector<double> frameRms(static_cast<std::size_t>(nFrames), 0.0);
    std::vector<double> subE(static_cast<std::size_t>(nFrames), 0.0);
    std::vector<double> midE(static_cast<std::size_t>(nFrames), 0.0);
    std::vector<double> highE(static_cast<std::size_t>(nFrames), 0.0);
    std::vector<float> prevMag(static_cast<std::size_t>(kFftSize / 2), 0.0f);

    const double binHz = kSr / static_cast<double>(kFftSize);
    double peakRms = 0.0;
    for (int f = 0; f < nFrames; ++f) {
        if ((f & 31) == 0 && aborted())
            return {};
        const int start = f * kHop;
        std::fill(buf.begin(), buf.end(), 0.0f);
        double sq = 0.0;
        for (int i = 0; i < kFftSize; ++i) {
            const int idx = start + i;
            if (idx < static_cast<int>(mono.size())) {
                const float sample = mono[static_cast<std::size_t>(idx)];
                sq += static_cast<double>(sample * sample);
                buf[static_cast<std::size_t>(i)] = sample * win[static_cast<std::size_t>(i)];
            }
        }
        frameRms[static_cast<std::size_t>(f)] = std::sqrt(sq / static_cast<double>(kFftSize));
        peakRms = std::max(peakRms, frameRms[static_cast<std::size_t>(f)]);

        fft.performFrequencyOnlyForwardTransform(buf.data());
        double dSum = 0.0;
        for (int b = 1; b < kFftSize / 2; ++b) {
            const float mag = buf[static_cast<std::size_t>(b)];
            const float logMag = std::log1p(mag);
            if (logMag > prevMag[static_cast<std::size_t>(b)])
                dSum += static_cast<double>(logMag - prevMag[static_cast<std::size_t>(b)]);
            prevMag[static_cast<std::size_t>(b)] = logMag;

            const double hz = binHz * static_cast<double>(b);
            const double p = static_cast<double>(mag) * static_cast<double>(mag);
            if (hz >= 28.0 && hz < 160.0)
                subE[static_cast<std::size_t>(f)] += p;
            else if (hz < 4200.0)
                midE[static_cast<std::size_t>(f)] += p;
            else if (hz <= 16000.0)
                highE[static_cast<std::size_t>(f)] += p;
        }
        flux[static_cast<std::size_t>(f)] = dSum;
    }

    if (peakRms < 1.0e-5)
        return hits;

    double meanFlux = 0.0;
    double maxFlux = 0.0;
    for (double v : flux) {
        meanFlux += v;
        maxFlux = std::max(maxFlux, v);
    }
    meanFlux /= static_cast<double>(nFrames);
    const double fluxThreshold = std::max({ meanFlux * 2.1, maxFlux * 0.14, 0.50 });

    // A low, clean kick barely shows next to a noisy snare, so the lowest band has a detector of its
    // own: its level rises fast, and falls again, which a held bass note doesn't.
    std::vector<double> low(static_cast<std::size_t>(nFrames), 0.0);
    double lowPeak = 0.0;
    for (std::size_t f = 0; f < low.size(); ++f) {
        low[f] = std::sqrt(subE[f]);
        lowPeak = std::max(lowPeak, low[f]);
    }
    const auto lowOver = [&low, nFrames](int from, int to) {
        double most = 0.0;
        for (int f = std::max(0, from); f < std::min(nFrames, to); ++f)
            most = std::max(most, low[static_cast<std::size_t>(f)]);
        return most;
    };
    const auto isLowKick = [&](int f) {
        const double level = lowOver(f, f + 8);
        if (level < 0.3 * lowPeak || lowPeak < 1.0e-3)
            return false;
        const double before = lowOver(f - 6, f);
        if (before > 0.4 * level || low[static_cast<std::size_t>(f)] < 0.12 * level)
            return false; // no rise, or not yet
        return lowOver(f + 95, f + 110) < 0.6 * level; // 0.28 s later
    };

    const double hopSec = static_cast<double>(kHop) / kSr;
    const double minHitGap = 0.080;
    double lastHitSec = -1.0;

    for (int f = 1; f + 2 < nFrames; ++f) {
        if ((f & 255) == 0 && aborted())
            return {};
        const auto idx = static_cast<std::size_t>(f);
        const double t = std::max(0.0, static_cast<double>(f) * hopSec - kLeadSamples / kSr);
        if (lastHitSec >= 0.0 && t - lastHitSec < minHitGap)
            continue;
        const bool wide = flux[idx] >= fluxThreshold && flux[idx] >= flux[idx - 1] && flux[idx] > flux[idx + 1];
        if (! wide && ! isLowKick(f))
            continue;

        double localPeak = std::max({ frameRms[idx], frameRms[idx + 1], frameRms[idx + 2] });
        if (! wide) // a low wave needs longer to reach its level
            for (int w = f + 3; w < std::min(nFrames, f + 8); ++w)
                localPeak = std::max(localPeak, frameRms[static_cast<std::size_t>(w)]);
        if (localPeak < peakRms * 0.12)
            continue;

        // Require an energy rise relative to the preceding frames so decaying noise tails do not re-trigger.
        double preRms = 0.0;
        const int preStart = std::max(0, f - 4);
        for (int p = preStart; p < f; ++p)
            preRms = std::max(preRms, frameRms[static_cast<std::size_t>(p)]);
        if (f > 2 && localPeak < preRms * 1.15)
            continue;

        // Integrate band energies across the 18 ms attack window.
        double sVal = 0.0, mVal = 0.0, hVal = 0.0;
        const int endW = std::min(nFrames, f + (wide ? 6 : 8));
        for (int w = f; w < endW; ++w) {
            sVal += subE[static_cast<std::size_t>(w)];
            mVal += midE[static_cast<std::size_t>(w)];
            hVal += highE[static_cast<std::size_t>(w)];
        }
        const double total = std::max(1.0e-9, sVal + mVal + hVal);
        const double sFrac = sVal / total;
        const double hFrac = hVal / total;

        int gmPitch = 38; // Snare default
        juce::String art = "drum.snare";
        if (sFrac > 0.42 && hFrac < 0.28) {
            gmPitch = 36; // Kick
            art = "drum.kick";
        } else if (hFrac > 0.62 && sFrac < 0.08 && hVal > mVal * 1.6) {
            // Long high-frequency decay -> Open Hat (46) or Crash (49), crisp short -> Closed Hat (42).
            int decayFrames = 0;
            for (int w = f + 1; w < std::min(nFrames, f + 90); ++w) {
                if (frameRms[static_cast<std::size_t>(w)] > localPeak * 0.12)
                    ++decayFrames;
            }
            const double decaySec = static_cast<double>(decayFrames) * hopSec;
            if (decaySec > 0.24 && hFrac < 0.72) {
                gmPitch = 49;
                art = "drum.crash";
            } else if (decaySec > 0.11) {
                gmPitch = 46;
                art = "drum.hatOpen";
            } else {
                gmPitch = 42;
                art = "drum.hatClosed";
            }
        } else if (sFrac > 0.22 && hFrac < 0.12) {
            gmPitch = 45; // Low-Mid Tom
            art = "drum.tom";
        }

        TranscribedNote hit;
        hit.startSeconds = t;
        hit.durationSeconds = std::max(0.08, options.minNoteMs * 0.001);
        hit.pitch = gmPitch;
        hit.velocity = std::clamp(static_cast<int>(std::llround(40.0 + 84.0 * std::sqrt(localPeak / peakRms))), 25, 126);
        hit.confidence = std::clamp(localPeak / peakRms, 0.35, 0.99);
        hit.articulation = art;
        hits.push_back(std::move(hit));
        lastHitSec = t;
    }

    return hits;
}

namespace {

AudioToMidiOptions pitchOptionsFor(AudioToMidiMode mode, const AudioToMidiOptions& options)
{
    AudioToMidiOptions o = options;
    if (mode == AudioToMidiMode::melodyMonophonic)
        o.minNoteMs = options.voiceMinNoteMs;
    if (mode == AudioToMidiMode::bassMonophonic) {
        o.minPitchHz = std::min(options.minPitchHz, 35.0);
        o.maxPitchHz = std::min(options.maxPitchHz, 360.0);
    }
    return o;
}

/** Detected-tempo beats for each note, then the chords. Shared by transcribeBuffer and resegment;
    `audio` is only needed for the polyphonic audio-chord fallback. */
void finaliseBeatsAndChords(AudioToMidiResult& result,
                            const AudioToMidiOptions& options,
                            const juce::AudioBuffer<float>* audio,
                            double sampleRate)
{
    const auto mode = result.resolvedMode;
    const double fallbackBpm = options.bpmHint > 20.0 ? options.bpmHint : result.beatGrid.bpm;
    for (auto& note : result.notes) {
        double startBeat = AudioToMidiEngine::secondsToQuarterBeats(note.startSeconds, result.beatGrid, fallbackBpm);
        const double endBeat = AudioToMidiEngine::secondsToQuarterBeats(note.startSeconds + note.durationSeconds,
                                                                        result.beatGrid, fallbackBpm);
        if (options.snapToBeatGrid && options.quantizeStrength > 0.0) {
            constexpr double step = 0.25; // 16th-note grid
            const double snappedStart = std::round(startBeat / step) * step;
            startBeat += options.quantizeStrength * (snappedStart - startBeat);
        }
        note.startBeat = std::max(0.0, startBeat);
        note.lengthBeats = std::max(0.05, endBeat - note.startBeat);
    }

    result.inferredChords.clear();
    result.keyEstimate = {};
    if (! options.inferChords || mode == AudioToMidiMode::drumsPercussion || result.notes.empty())
        return;

    const double bpb = static_cast<double>(std::max(1, result.beatGrid.numerator))
                       * (4.0 / static_cast<double>(std::max(1, result.beatGrid.denominator)));
    const double totalBeats = std::max(bpb, AudioToMidiEngine::secondsToQuarterBeats(result.audioDurationSeconds,
                                                                                     result.beatGrid, fallbackBpm));

    if (mode == AudioToMidiMode::polyphonic) {
        result.keyEstimate = HumHarmonizer::detectKey(result.notes);
        if (result.notes.size() >= 6) {
            std::vector<ChordDetectorNote> detNotes;
            detNotes.reserve(result.notes.size());
            for (const auto& tn : result.notes) {
                ChordDetectorNote dn;
                dn.startBeat = tn.startBeat;
                dn.lengthBeats = tn.lengthBeats;
                dn.pitch = tn.pitch;
                dn.velocity = static_cast<float>(tn.velocity) / 127.0f;
                detNotes.push_back(dn);
            }
            ChordDetectorOptions chordOpts;
            chordOpts.beatsPerBar = bpb;
            chordOpts.grid = ChordSegmentGrid::beat;
            result.inferredChords = MidiChordDetector::detect(detNotes, totalBeats, chordOpts);
        }
        if (result.inferredChords.empty() && audio != nullptr) {
            AudioChordRequest req;
            req.audio = audio;
            req.sampleRate = sampleRate;
            req.bpm = fallbackBpm;
            req.lengthBeats = totalBeats;
            req.options.beatsPerBar = bpb;
            result.inferredChords = AudioChordDetector::detect(req).chords;
        }
    } else {
        HarmonizerOptions hOpts;
        hOpts.beatsPerBar = bpb;
        hOpts.firstBarBeat = AudioToMidiEngine::secondsToQuarterBeats(std::max(0.0, result.beatGrid.firstDownbeatSeconds),
                                                                      result.beatGrid, fallbackBpm);
        hOpts.genre = options.harmonyGenre;
        result.inferredChords = HumHarmonizer::harmonize(result.notes, totalBeats, hOpts, &result.keyEstimate);
    }
}

juce::String formatDb(double db)
{
    return (db > 0.0 ? "+" : "") + juce::String(juce::roundToInt(db)) + " dB";
}

} // namespace

juce::String AudioToMidiEngine::modeLabel(AudioToMidiMode mode)
{
    switch (mode) {
        case AudioToMidiMode::melodyMonophonic: return "Hum or voice";
        case AudioToMidiMode::bassMonophonic: return "Bass";
        case AudioToMidiMode::polyphonic: return "Chords";
        case AudioToMidiMode::drumsPercussion: return "Drums or beatbox";
        case AudioToMidiMode::autoDetect: break;
    }
    return "Auto";
}

juce::AudioBuffer<float> AudioToMidiEngine::conditionInput(const juce::AudioBuffer<float>& buffer,
                                                           InputConditioning* outInfo)
{
    InputConditioning info;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    juce::AudioBuffer<float> mono(1, std::max(1, numSamples));
    mono.clear();
    if (numSamples <= 0 || numChannels <= 0) {
        if (outInfo != nullptr)
            *outInfo = info;
        return mono;
    }

    // The original take: per-channel level, peak and clipping.
    std::vector<double> channelRms(static_cast<std::size_t>(numChannels), 0.0);
    double peak = 0.0;
    std::int64_t clipped = 0;
    for (int ch = 0; ch < numChannels; ++ch) {
        const float* src = buffer.getReadPointer(ch);
        double sumSq = 0.0;
        for (int i = 0; i < numSamples; ++i) {
            const double a = std::abs(static_cast<double>(src[i]));
            sumSq += a * a;
            peak = std::max(peak, a);
            if (a >= 0.999)
                ++clipped;
        }
        channelRms[static_cast<std::size_t>(ch)] = std::sqrt(sumSq / static_cast<double>(numSamples));
    }
    info.peakDbfs = gainToDb(peak);
    info.clippedFraction = static_cast<double>(clipped) / (static_cast<double>(numSamples) * numChannels);

    // A mic on one side of a stereo input leaves the other side as noise: averaging would halve the
    // voice and add that noise. Use the louder side when the other is more than 6 dB down; a real
    // stereo mix rarely differs that much, and is mixed as before.
    int useChannel = -1;
    if (numChannels >= 2) {
        const auto loudest = static_cast<int>(std::distance(channelRms.begin(),
                                                            std::max_element(channelRms.begin(), channelRms.end())));
        double nextLoudest = 0.0;
        for (int ch = 0; ch < numChannels; ++ch)
            if (ch != loudest)
                nextLoudest = std::max(nextLoudest, channelRms[static_cast<std::size_t>(ch)]);
        if (gainToDb(channelRms[static_cast<std::size_t>(loudest)]) - gainToDb(nextLoudest) > 6.0)
            useChannel = loudest;
    } else {
        useChannel = 0;
    }
    info.channelUsed = numChannels >= 2 ? useChannel : -1;

    float* dst = mono.getWritePointer(0);
    if (useChannel >= 0) {
        juce::FloatVectorOperations::copy(dst, buffer.getReadPointer(useChannel), numSamples);
    } else {
        const float scale = 1.0f / static_cast<float>(numChannels);
        for (int ch = 0; ch < numChannels; ++ch)
            juce::FloatVectorOperations::addWithMultiply(dst, buffer.getReadPointer(ch), scale, numSamples);
    }

    // Bring the loud part of the take (99.9th percentile of |x|) to -1 dBFS, at most +40 dB, and
    // clamp the rare samples above full scale. A histogram keeps this cheap on long takes.
    const auto range = juce::FloatVectorOperations::findMinAndMax(dst, numSamples);
    const float monoPeak = std::max(range.getEnd(), -range.getStart());
    double gain = 1.0;
    if (monoPeak > 1.0e-7f) {
        constexpr std::size_t kBins = 4096;
        std::vector<std::int64_t> histogram(kBins, 0);
        const double binScale = static_cast<double>(kBins - 1) / static_cast<double>(monoPeak);
        for (int i = 0; i < numSamples; ++i)
            ++histogram[std::min(kBins - 1, static_cast<std::size_t>(std::abs(static_cast<double>(dst[i])) * binScale))];
        const auto target = static_cast<std::int64_t>(0.999 * static_cast<double>(numSamples));
        std::int64_t seen = 0;
        std::size_t bin = 0;
        for (; bin < kBins; ++bin) {
            seen += histogram[bin];
            if (seen >= target)
                break;
        }
        const double loud = std::max(static_cast<double>(bin + 1) / binScale, 1.0e-7);
        gain = std::min(dbToGain(40.0), 0.89 / loud);
    }
    info.gainDb = gainToDb(gain);

    if (std::abs(gain - 1.0) > 1.0e-6)
        juce::FloatVectorOperations::multiply(dst, static_cast<float>(gain), numSamples);
    juce::FloatVectorOperations::clip(dst, dst, -1.0f, 1.0f, numSamples);

    if (outInfo != nullptr)
        *outInfo = info;
    return mono;
}

double AudioToMidiEngine::measureVoicedFraction(const std::vector<PitchFrame>& frames)
{
    if (frames.empty())
        return -1.0;
    const auto level = levelGateFor(frames, 0.5);
    int active = 0;
    int voiced = 0;
    for (const auto& f : frames) {
        if (f.rms < level.gate)
            continue;
        ++active;
        if (f.hz > 1.0 && f.confidence >= 0.5)
            ++voiced;
    }
    return active > 0 ? static_cast<double>(voiced) / static_cast<double>(active) : 0.0;
}

ModeSuggestion AudioToMidiEngine::suggestMode(const juce::AudioBuffer<float>& buffer,
                                              double sampleRate,
                                              const std::vector<PitchFrame>* frames)
{
    ModeSuggestion suggestion;
    std::vector<PitchFrame> ownFrames;
    if (frames == nullptr) {
        ownFrames = extractMonophonicPitch(toMonoResampled(buffer, sampleRate, kSwiftF0SampleRate), AudioToMidiOptions {});
        frames = &ownFrames;
    }
    // A voice holds its pitch through most of its active frames, however sharp its consonants;
    // drums decay from each hit, even tuned ones (whose low crest factor the transient test misses).
    const auto sustain = sustainShares(*frames);
    if (const bool percussive = detectPercussiveSignal(buffer, sampleRate);
        sustain.held < 0.35 || (percussive && sustain.heldPitched < 0.3)) {
        suggestion.mode = AudioToMidiMode::drumsPercussion;
        suggestion.sure = isSurelyBeat(sustain, percussive);
        suggestion.reason = "It sounds percussive, short hits that fade at once: try \"Drums or beatbox\".";
        return suggestion;
    }
    if (detectPolyphonicSignal(buffer, sampleRate)) {
        suggestion.mode = AudioToMidiMode::polyphonic;
        suggestion.reason = "It sounds like several notes at once: try Chords.";
        return suggestion;
    }

    std::vector<double> pitches;
    for (const auto& f : *frames)
        if (f.hz > 1.0 && f.confidence >= 0.5)
            pitches.push_back(f.hz);
    if (! pitches.empty() && medianOf(pitches) < 85.0) {
        suggestion.mode = AudioToMidiMode::bassMonophonic;
        suggestion.reason = "It sounds low and one note at a time: try Bass.";
        return suggestion;
    }

    suggestion.mode = AudioToMidiMode::melodyMonophonic;
    suggestion.reason = "It sounds like one voice: \"Hum or voice\" fits.";
    return suggestion;
}

juce::String AudioToMidiEngine::diagnose(const AudioToMidiResult& result)
{
    if (! result.ok)
        return result.error;

    const auto& c = result.conditioning;
    if (c.peakDbfs < -55.0)
        return "The take is nearly silent (peak " + juce::String(juce::roundToInt(c.peakDbfs))
               + " dBFS). Check the track's input and record closer to the mic.";

    juce::StringArray parts;
    const bool suggestOther = result.suggestion.mode != result.resolvedMode && result.suggestion.reason.isNotEmpty();

    if (result.notes.empty()) {
        if (isMonophonicMode(result.resolvedMode)) {
            if (result.voicedFraction >= 0.0 && result.voicedFraction < 0.2)
                parts.add(result.suggestion.mode == AudioToMidiMode::drumsPercussion
                              ? juce::String("No clear pitch found. ") + result.suggestion.reason
                              : juce::String("No clear pitch found. Hum or sing one note at a time, close to the mic."));
            else
                parts.add("No notes passed the filter. Raise Sensitivity.");
        } else if (result.resolvedMode == AudioToMidiMode::drumsPercussion) {
            parts.add("No hits found.");
            if (suggestOther)
                parts.add(result.suggestion.reason);
        } else {
            parts.add("No notes found.");
            if (suggestOther)
                parts.add(result.suggestion.reason);
        }
    } else if (suggestOther) {
        parts.add(result.suggestion.reason);
    }

    if (c.clippedFraction > 0.001)
        parts.add("The take clips in places, so notes there may be wrong. Record a little quieter.");
    else if (c.peakDbfs < -30.0 && c.gainDb > 0.5)
        parts.add("The take is quiet (peak " + juce::String(juce::roundToInt(c.peakDbfs)) + " dBFS); it was raised "
                  + formatDb(c.gainDb) + " for analysis. Record louder for cleaner notes.");

    return parts.joinIntoString(" ");
}

AudioToMidiResult AudioToMidiEngine::resegment(const AudioToMidiResult& base, const AudioToMidiOptions& options)
{
    AudioToMidiResult result = base;
    if (! base.ok || ! isMonophonicMode(base.resolvedMode) || base.pitchFrames.empty())
        return result;

    const double t0 = juce::Time::getMillisecondCounterHiRes();
    const auto pitchOpts = pitchOptionsFor(base.resolvedMode, options);
    result.notes = segmentMonophonicNotes(base.pitchFrames, {}, pitchOpts);
    finaliseBeatsAndChords(result, pitchOpts, nullptr, 0.0);
    result.diagnosis = diagnose(result);
    result.elapsedMs = juce::Time::getMillisecondCounterHiRes() - t0;
    return result;
}

AudioToMidiResult AudioToMidiEngine::refinalise(const AudioToMidiResult& base, const AudioToMidiOptions& options)
{
    // Chords would need the audio again. One voice and a beat have all they need in their notes.
    if (base.resolvedMode == AudioToMidiMode::polyphonic)
        return base;

    AudioToMidiResult result = base;
    const auto pitchOpts = pitchOptionsFor(base.resolvedMode, options);
    finaliseBeatsAndChords(result, pitchOpts, nullptr, 0.0);
    result.diagnosis = diagnose(result);
    return result;
}

AudioToMidiResult AudioToMidiEngine::transcribeBuffer(const juce::AudioBuffer<float>& buffer,
                                                      double sampleRate,
                                                      const AudioToMidiOptions& options,
                                                      const std::atomic<bool>* cancelFlag,
                                                      const std::function<bool()>& shouldAbort,
                                                      const std::function<void(float)>& onProgress)
{
    AudioToMidiResult result;
    const double t0 = juce::Time::getMillisecondCounterHiRes();

    if (buffer.getNumSamples() <= 0 || buffer.getNumChannels() <= 0 || sampleRate <= 0.0) {
        result.error = "Empty or invalid audio buffer";
        return result;
    }

    const auto isCancelled = [cancelFlag, &shouldAbort] {
        if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire))
            return true;
        return shouldAbort && shouldAbort();
    };
    const auto cancelled = [&isCancelled, &result] {
        if (isCancelled()) {
            result.error = "Cancelled";
            return true;
        }
        return false;
    };
    const auto abortPredicate = [&isCancelled] { return isCancelled(); };
    const auto reportProgress = [&onProgress](float progress) {
        if (onProgress)
            onProgress(juce::jlimit(0.0f, 1.0f, progress));
    };

    result.audioDurationSeconds = static_cast<double>(buffer.getNumSamples()) / sampleRate;
    if (cancelled())
        return result;

    reportProgress(0.02f);
    juce::AudioBuffer<float> conditioned;
    if (options.conditionInput) {
        conditioned = conditionInput(buffer, &result.conditioning);
    } else {
        result.conditioning.peakDbfs = gainToDb(buffer.getMagnitude(0, buffer.getNumSamples()));
    }
    const auto& audio = options.conditionInput ? conditioned : buffer;
    if (cancelled())
        return result;

    const auto ensureResampled = [&](std::vector<float>& dst, double targetRate) -> const std::vector<float>& {
        if (dst.empty())
            dst = toMonoResampled(audio, sampleRate, targetRate);
        return dst;
    };

    std::vector<float> mono16k;
    std::vector<float> mono22k;

    reportProgress(0.08f);
    result.beatGrid = analyseBeatGrid(audio, sampleRate, options, abortPredicate);
    if (cancelled())
        return result;
    reportProgress(0.28f);

    bool pitchExtracted = false;
    AudioToMidiMode pitchMode = AudioToMidiMode::autoDetect;
    const auto extractPitchFor = [&](AudioToMidiMode m) {
        ensureResampled(mono16k, kSwiftF0SampleRate);
        result.pitchFrames = extractMonophonicPitch(mono16k, pitchOptionsFor(m, options),
                                                    &result.usedOnnx, &result.usedDirectMl, &result.backend,
                                                    abortPredicate);
        result.voicedFraction = measureVoicedFraction(result.pitchFrames);
        pitchExtracted = true;
        pitchMode = m;
    };

    const auto suggestModeCached = [&](const std::vector<PitchFrame>* framesPtr) {
        ModeSuggestion suggestion;
        const auto sustain = sustainShares(*framesPtr);
        const bool percussive = detectPercussiveSignal(audio, sampleRate, &ensureResampled(mono16k, 16000.0));
        if (sustain.held < 0.35 || (percussive && sustain.heldPitched < 0.3)) {
            suggestion.mode = AudioToMidiMode::drumsPercussion;
            suggestion.sure = isSurelyBeat(sustain, percussive);
            suggestion.reason = "It sounds percussive, short hits that fade at once: try \"Drums or beatbox\".";
            return suggestion;
        }
        if (detectPolyphonicSignal(audio, sampleRate, &ensureResampled(mono22k, kBasicPitchSampleRate))) {
            suggestion.mode = AudioToMidiMode::polyphonic;
            suggestion.reason = "It sounds like several notes at once: try Chords.";
            return suggestion;
        }
        std::vector<double> pitches;
        for (const auto& f : *framesPtr)
            if (f.hz > 1.0 && f.confidence >= 0.5)
                pitches.push_back(f.hz);
        if (! pitches.empty() && medianInPlace(pitches) < 85.0) {
            suggestion.mode = AudioToMidiMode::bassMonophonic;
            suggestion.reason = "It sounds low and one note at a time: try Bass.";
            return suggestion;
        }
        suggestion.mode = AudioToMidiMode::melodyMonophonic;
        suggestion.reason = "It sounds like one voice: \"Hum or voice\" fits.";
        return suggestion;
    };

    AudioToMidiMode mode = options.mode;
    if (mode == AudioToMidiMode::autoDetect) {
        extractPitchFor(AudioToMidiMode::melodyMonophonic);
        if (cancelled())
            return result;
        reportProgress(0.52f);
        result.suggestion = suggestModeCached(&result.pitchFrames);
        mode = result.suggestion.mode;
        if (cancelled())
            return result;
    }
    result.resolvedMode = mode;

    if (mode == AudioToMidiMode::drumsPercussion) {
        result.notes = transcribeDrums(audio, sampleRate, options, abortPredicate);
        if (options.beatsPerBarHint == 4)
            settleDrumBars(result.notes, SongSketch::findSoundRange(audio, sampleRate).getStart(), result.audioDurationSeconds, result.beatGrid);
        result.backend = "DSP 4-Band Drum Classifier";
        result.usedOnnx = result.beatGrid.usedOnnx;
        result.usedDirectMl = result.beatGrid.usedDirectMl;
    } else if (mode == AudioToMidiMode::polyphonic) {
        juce::String polyBackend;
        bool polyOnnx = false, polyDml = false;
        result.notes = transcribePolyphonic(audio, sampleRate, options, &polyOnnx, &polyDml, &polyBackend,
                                            abortPredicate);
        result.backend = polyBackend;
        result.usedOnnx = polyOnnx;
        result.usedDirectMl = polyDml;
    } else {
        const bool rangeMatches = pitchExtracted
                                  && (pitchMode == mode || (pitchMode != AudioToMidiMode::bassMonophonic
                                                            && mode != AudioToMidiMode::bassMonophonic));
        if (! rangeMatches) {
            extractPitchFor(mode);
            if (cancelled())
                return result;
        }
        reportProgress(0.52f);
        const auto pitchedOpts = pitchOptionsFor(mode, options);
        populateBasicPitchOnsets(audio, sampleRate, pitchedOpts, result.pitchFrames, abortPredicate, &mono22k);
        if (cancelled())
            return result;
        result.notes = segmentMonophonicNotes(result.pitchFrames, mono16k, pitchedOpts, abortPredicate);

        // Bars of another length than four were asked for, so those stay.
        if (options.beatsPerBarHint == 4)
            settleLineRhythm(result.notes, options.bpmHint, result.audioDurationSeconds, result.beatGrid);
    }
    if (cancelled())
        return result;
    reportProgress(0.78f);

    // A picked mode gets a second opinion only when it is cheap (the pitch frames exist) or when
    // the picked mode found almost nothing and the user needs a pointer.
    if (options.mode != AudioToMidiMode::autoDetect) {
        if (isMonophonicMode(mode)) {
            result.suggestion = suggestModeCached(&result.pitchFrames);
        } else if (result.notes.size() < 4) {
            const auto backend = result.backend;
            const bool onnx = result.usedOnnx, dml = result.usedDirectMl;
            extractPitchFor(AudioToMidiMode::melodyMonophonic);
            if (cancelled())
                return result;
            result.backend = backend;
            result.usedOnnx = onnx;
            result.usedDirectMl = dml;
            result.suggestion = suggestModeCached(&result.pitchFrames);
        } else {
            result.suggestion.mode = mode;
        }
    }
    if (cancelled())
        return result;

    reportProgress(0.88f);
    finaliseBeatsAndChords(result, pitchOptionsFor(mode, options), &audio, sampleRate);
    if (cancelled())
        return result;

    result.ok = true;
    reportProgress(1.0f);
    result.diagnosis = diagnose(result);
    result.elapsedMs = juce::Time::getMillisecondCounterHiRes() - t0;
    return result;
}

AudioToMidiResult AudioToMidiEngine::transcribeAudioFile(const juce::File& file,
                                                         const AudioToMidiOptions& options,
                                                         const std::atomic<bool>* cancelFlag,
                                                         const std::function<bool()>& shouldAbort,
                                                         const std::function<void(float)>& onProgress)
{
    AudioToMidiResult result;
    if (! file.existsAsFile()) {
        result.error = "Audio file does not exist: " + file.getFullPathName();
        return result;
    }

    if ((cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire))
        || (shouldAbort && shouldAbort())) {
        result.error = "Cancelled";
        return result;
    }

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0) {
        result.error = "Could not decode audio file: " + file.getFullPathName();
        return result;
    }

    // Cap at 10 minutes per pass to keep memory bounded cleanly.
    const int numSamples = static_cast<int>(std::min<juce::int64>(
        reader->lengthInSamples,
        static_cast<juce::int64>(reader->sampleRate * 600.0)));
    const int numCh = std::clamp(static_cast<int>(reader->numChannels), 1, 2);
    juce::AudioBuffer<float> buffer(numCh, numSamples);
    if (! reader->read(&buffer, 0, numSamples, 0, true, numCh > 1)) {
        result.error = "Failed reading samples from " + file.getFullPathName();
        return result;
    }

    return transcribeBuffer(buffer, reader->sampleRate, options, cancelFlag, shouldAbort, onProgress);
}

} // namespace kantus
