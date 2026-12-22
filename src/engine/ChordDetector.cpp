#include "engine/ChordDetector.h"

#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <thread>
#include <vector>

namespace kantus {

namespace {

constexpr double kEmissionScale = 8.0;
constexpr double kConfidenceTemperature = 6.0;
constexpr double kMinSegmentBeats = 0.25;

constexpr int kFftOrder = 14;
constexpr int kFftSize = 1 << kFftOrder;
constexpr int kHopSize = 2048;
constexpr double kMinChromaHz = 45.0;
constexpr double kMaxChromaHz = 4200.0;
constexpr double kMinBassHz = 40.0;
constexpr double kMaxBassHz = 220.0;
constexpr int kMaxTuningFrames = 96;
constexpr double kHarmonicGate = 0.012; // UNVERIFIED
constexpr double kHarmonicGateRatio = 1.35; // UNVERIFIED
constexpr double kActiveToneThreshold = 0.02; // UNVERIFIED
constexpr double kNonChordPenalty = 1.1; // UNVERIFIED
constexpr double kMissingTonePenalty = 0.4; // UNVERIFIED
constexpr double kComplexityPenalty = 0.04; // UNVERIFIED
constexpr double kNonChordBassPenalty = 0.02; // UNVERIFIED

int wrapPitchClass(int value)
{
    return ((value % 12) + 12) % 12;
}

struct SegmentEvidence
{
    double startBeat = 0.0;
    double endBeat = 0.0;
    std::array<double, 12> weights {};
    int bassPc = -1;
};

std::vector<std::pair<double, double>> makeSegments(double lengthBeats,
                                                    const ChordDetectorOptions& options)
{
    std::vector<std::pair<double, double>> segments;

    if (lengthBeats <= 0.0)
        return segments;

    const double beatsPerBar = std::max(1.0, options.beatsPerBar);
    const double rawLength = options.grid == ChordSegmentGrid::beat ? 1.0 : beatsPerBar * 0.5;
    const double segmentLength = std::max(kMinSegmentBeats, rawLength);

    for (double start = 0.0; start < lengthBeats - 1.0e-9; start += segmentLength) {
        const double end = std::min(lengthBeats, start + segmentLength);

        if (end - start < kMinSegmentBeats && ! segments.empty()) {
            segments.back().second = end;
            break;
        }

        segments.emplace_back(start, end);
    }

    return segments;
}

void normalise(std::array<double, 12>& weights)
{
    double sum = 0.0;

    for (double value : weights)
        sum += value;

    if (sum > 0.0)
        for (double& value : weights)
            value /= sum;
}

SegmentEvidence midiEvidence(const std::vector<ChordDetectorNote>& notes,
                             double startBeat,
                             double endBeat)
{
    SegmentEvidence evidence;
    evidence.startBeat = startBeat;
    evidence.endBeat = endBeat;

    for (const auto& note : notes) {
        const double noteEnd = note.startBeat + note.lengthBeats;
        const double overlap = std::min(endBeat, noteEnd) - std::max(startBeat, note.startBeat);

        if (overlap <= 0.0 || note.lengthBeats <= 0.0)
            continue;

        const double weight = overlap * std::max(0.01, static_cast<double>(note.velocity));
        evidence.weights[static_cast<std::size_t>(wrapPitchClass(note.pitch))] += weight;
    }

    normalise(evidence.weights);

    // Bass: the lowest sounding note in each quarter of the segment, so a walking bass
    // line still reports one pitch class per segment.
    constexpr int kSubWindows = 4;
    std::array<double, 12> bassWeights {};
    const double span = endBeat - startBeat;

    for (int window = 0; window < kSubWindows; ++window) {
        const double windowStart = startBeat + span * static_cast<double>(window) / kSubWindows;
        const double windowEnd = startBeat + span * static_cast<double>(window + 1) / kSubWindows;

        const ChordDetectorNote* lowest = nullptr;
        double lowestOverlap = 0.0;

        for (const auto& note : notes) {
            const double noteEnd = note.startBeat + note.lengthBeats;
            const double overlap = std::min(windowEnd, noteEnd) - std::max(windowStart, note.startBeat);

            if (overlap <= 0.0)
                continue;

            if (lowest == nullptr || note.pitch < lowest->pitch) {
                lowest = &note;
                lowestOverlap = overlap;
            }
        }

        if (lowest != nullptr)
            bassWeights[static_cast<std::size_t>(wrapPitchClass(lowest->pitch))]
                += lowestOverlap * std::max(0.01, static_cast<double>(lowest->velocity));
    }

    double bassSum = 0.0;
    int bassPc = -1;
    double bassBest = 0.0;

    for (int pc = 0; pc < 12; ++pc) {
        bassSum += bassWeights[static_cast<std::size_t>(pc)];

        if (bassWeights[static_cast<std::size_t>(pc)] > bassBest) {
            bassBest = bassWeights[static_cast<std::size_t>(pc)];
            bassPc = pc;
        }
    }

    evidence.bassPc = bassSum > 0.0 ? bassPc : -1;
    return evidence;
}

double templateScore(const std::array<double, 12>& pitchClasses,
                     int rootPc,
                     ChordQuality quality,
                     int bassPc,
                     const ChordDetectorOptions& options)
{
    const auto& info = chordQualityInfo(quality);
    std::array<bool, 12> chordTones {};

    double chordMass = 0.0;
    int activeTones = 0;

    for (int i = 0; i < info.intervalCount; ++i) {
        const int interval = info.intervals[static_cast<std::size_t>(i)];
        const int pc = wrapPitchClass(rootPc + interval);
        const double weight = pitchClasses[static_cast<std::size_t>(pc)];

        chordTones[static_cast<std::size_t>(pc)] = true;
        chordMass += weight;

        if (weight > kActiveToneThreshold)
            ++activeTones;
    }

    double nonChord = 0.0;

    for (int pc = 0; pc < 12; ++pc)
        if (! chordTones[static_cast<std::size_t>(pc)])
            nonChord += pitchClasses[static_cast<std::size_t>(pc)];

    const int missingTones = info.intervalCount - activeTones;
    const double missingRatio = info.intervalCount > 0
                                    ? static_cast<double>(missingTones) / static_cast<double>(info.intervalCount)
                                    : 0.0;
    const double complexity = info.intervalCount > 3
                                  ? static_cast<double>(info.intervalCount - 3) * kComplexityPenalty
                                  : 0.0;

    double score = chordMass - kNonChordPenalty * nonChord
                   - kMissingTonePenalty * missingRatio - complexity;

    if (bassPc >= 0) {
        if (wrapPitchClass(bassPc) == wrapPitchClass(rootPc))
            score += options.bassRootBonus;
        else if (! chordTones[static_cast<std::size_t>(wrapPitchClass(bassPc))])
            score -= kNonChordBassPenalty;
    }

    return score;
}

std::vector<DetectedChord> matchEvidence(const std::vector<SegmentEvidence>& evidence,
                                         const ChordDetectorOptions& options)
{
    const int segmentCount = static_cast<int>(evidence.size());

    if (segmentCount == 0)
        return {};

    const int states = kChordQualityCount * 12;
    std::vector<double> emission(static_cast<std::size_t>(segmentCount) * static_cast<std::size_t>(states));

    for (int segment = 0; segment < segmentCount; ++segment)
        for (int rootPc = 0; rootPc < 12; ++rootPc)
            for (int quality = 0; quality < kChordQualityCount; ++quality) {
                const int state = rootPc * kChordQualityCount + quality;
                emission[static_cast<std::size_t>(segment) * static_cast<std::size_t>(states)
                         + static_cast<std::size_t>(state)]
                    = kEmissionScale * templateScore(evidence[static_cast<std::size_t>(segment)].weights,
                                                     rootPc, static_cast<ChordQuality>(quality),
                                                     evidence[static_cast<std::size_t>(segment)].bassPc,
                                                     options);
            }

    const double changeCost = options.changePenalty * kEmissionScale;
    std::vector<double> previous(static_cast<std::size_t>(states));
    std::vector<double> current(static_cast<std::size_t>(states));
    std::vector<int> back(static_cast<std::size_t>(segmentCount) * static_cast<std::size_t>(states), 0);

    for (int state = 0; state < states; ++state)
        previous[static_cast<std::size_t>(state)] = emission[static_cast<std::size_t>(state)];

    for (int segment = 1; segment < segmentCount; ++segment) {
        int bestState = 0;
        double bestValue = -std::numeric_limits<double>::infinity();
        double secondValue = -std::numeric_limits<double>::infinity();

        for (int state = 0; state < states; ++state) {
            const double value = previous[static_cast<std::size_t>(state)];

            if (value > bestValue) {
                secondValue = bestValue;
                bestValue = value;
                bestState = state;
            } else if (value > secondValue) {
                secondValue = value;
            }
        }

        for (int state = 0; state < states; ++state) {
            const double stay = previous[static_cast<std::size_t>(state)];
            const double switchFrom = (bestState == state ? secondValue : bestValue) - changeCost;
            const double segmentEmission
                = emission[static_cast<std::size_t>(segment) * static_cast<std::size_t>(states)
                           + static_cast<std::size_t>(state)];

            if (stay >= switchFrom) {
                current[static_cast<std::size_t>(state)] = segmentEmission + stay;
                back[static_cast<std::size_t>(segment) * static_cast<std::size_t>(states)
                     + static_cast<std::size_t>(state)]
                    = state;
            } else {
                current[static_cast<std::size_t>(state)] = segmentEmission + switchFrom;
                back[static_cast<std::size_t>(segment) * static_cast<std::size_t>(states)
                     + static_cast<std::size_t>(state)]
                    = bestState;
            }
        }

        previous.swap(current);
    }

    int state = 0;
    double bestValue = -std::numeric_limits<double>::infinity();

    for (int candidate = 0; candidate < states; ++candidate)
        if (previous[static_cast<std::size_t>(candidate)] > bestValue) {
            bestValue = previous[static_cast<std::size_t>(candidate)];
            state = candidate;
        }

    std::vector<int> path(static_cast<std::size_t>(segmentCount), 0);

    for (int segment = segmentCount - 1; segment >= 0; --segment) {
        path[static_cast<std::size_t>(segment)] = state;
        state = back[static_cast<std::size_t>(segment) * static_cast<std::size_t>(states)
                     + static_cast<std::size_t>(state)];
    }

    std::vector<DetectedChord> chords;
    chords.reserve(static_cast<std::size_t>(segmentCount));

    for (int segment = 0; segment < segmentCount; ++segment) {
        const int chosen = path[static_cast<std::size_t>(segment)];
        const int rootPc = chosen / kChordQualityCount;
        const int quality = chosen % kChordQualityCount;
        const auto& evidenceSegment = evidence[static_cast<std::size_t>(segment)];

        const double chosenEmission
            = emission[static_cast<std::size_t>(segment) * static_cast<std::size_t>(states)
                       + static_cast<std::size_t>(chosen)];
        double otherBest = -std::numeric_limits<double>::infinity();

        for (int other = 0; other < states; ++other) {
            if (other == chosen)
                continue;

            const int otherRoot = other / kChordQualityCount;
            const int otherQuality = other % kChordQualityCount;

            if (otherRoot == rootPc && otherQuality == quality)
                continue;

            otherBest = std::max(otherBest,
                                 emission[static_cast<std::size_t>(segment) * static_cast<std::size_t>(states)
                                          + static_cast<std::size_t>(other)]);
        }

        const double margin = (chosenEmission - otherBest) / kEmissionScale;
        const double confidence = 1.0 - std::exp(-std::max(0.0, margin) * kConfidenceTemperature);

        DetectedChord chord;
        chord.startBeat = evidenceSegment.startBeat;
        chord.endBeat = evidenceSegment.endBeat;
        chord.rootPc = rootPc;
        chord.bassPc = evidenceSegment.bassPc >= 0 ? evidenceSegment.bassPc : rootPc;
        chord.quality = static_cast<ChordQuality>(quality);
        chord.confidence = static_cast<float>(juce::jlimit(0.0, 1.0, confidence));
        chords.push_back(chord);
    }

    spellChords(chords);
    return chords;
}

struct FrameChroma
{
    double centerSeconds = 0.0;
    std::array<double, 12> chroma {};
    std::array<double, 12> bass {};
};

void fillWindow(std::vector<float>& window)
{
    window.resize(kFftSize);

    for (int i = 0; i < kFftSize; ++i) {
        const double phase = 2.0 * juce::MathConstants<double>::pi
                             * static_cast<double>(i) / static_cast<double>(kFftSize - 1);
        window[static_cast<std::size_t>(i)] = static_cast<float>(0.5 - 0.5 * std::cos(phase));
    }
}

void fillFrame(const juce::AudioBuffer<float>& audio,
               int startSample,
               const std::vector<float>& window,
               std::vector<float>& fftData)
{
    std::fill(fftData.begin(), fftData.end(), 0.0f);

    const int numSamples = audio.getNumSamples();
    const int numChannels = audio.getNumChannels();
    if (numChannels <= 0 || startSample >= numSamples)
        return;

    const int count = std::min(kFftSize, numSamples - startSample);
    const float channelScale = 1.0f / static_cast<float>(numChannels);
    const auto* const* channelPtrs = audio.getArrayOfReadPointers();

    for (int i = 0; i < count; ++i) {
        float mono = 0.0f;

        for (int channel = 0; channel < numChannels; ++channel)
            mono += channelPtrs[channel][startSample + i];

        fftData[static_cast<std::size_t>(i)]
            = mono * channelScale * window[static_cast<std::size_t>(i)];
    }
}

struct CachedPeak {
    double frequency = 0.0;
    double weight = 0.0;
};

struct CachedFrame {
    double centerSeconds = 0.0;
    std::vector<CachedPeak> peaks;
};

void accumulateFrameFromPeaks(const std::vector<CachedPeak>& peaks,
                              double centerSeconds,
                              double tuningCents,
                              std::vector<FrameChroma>& frames)
{
    FrameChroma frame;
    frame.centerSeconds = centerSeconds;

    for (const auto& peak : peaks) {
        const double midi = 69.0 + 12.0 * std::log2(peak.frequency / 440.0)
                            - tuningCents / 100.0;
        const int pitchClass = wrapPitchClass(static_cast<int>(std::llround(midi)));

        frame.chroma[static_cast<std::size_t>(pitchClass)] += peak.weight;

        if (peak.frequency >= kMinBassHz && peak.frequency <= kMaxBassHz) {
            const double bassWeight = peak.weight * (120.0 / std::max(kMinBassHz, peak.frequency));
            frame.bass[static_cast<std::size_t>(pitchClass)] += bassWeight;
        }
    }

    normalise(frame.chroma);
    normalise(frame.bass);

    double chromaSum = 0.0;
    for (double value : frame.chroma)
        chromaSum += value;

    if (chromaSum > 0.0)
        frames.push_back(frame);
}

std::vector<FrameChroma> analyseAudioWithTuning(const juce::AudioBuffer<float>& audio,
                                                double sampleRate,
                                                juce::dsp::FFT& fft,
                                                double& tuningCentsOut,
                                                bool computeChroma = true)
{
    std::vector<FrameChroma> frames;
    tuningCentsOut = 0.0;

    if (sampleRate <= 0.0 || audio.getNumSamples() == 0)
        return frames;

    std::vector<float> window;
    fillWindow(window);

    std::vector<float> fftData(static_cast<std::size_t>(kFftSize) * 2, 0.0f);
    const bool enoughForTuning = audio.getNumSamples() >= kFftSize / 4;
    std::vector<CachedFrame> cachedFrames;
    double weightedCents = 0.0;
    double totalWeight = 0.0;
    bool tuningFinalized = ! enoughForTuning;
    int frameIndex = 0;

    for (int start = 0; start < audio.getNumSamples(); start += kHopSize, ++frameIndex) {
        if (! tuningFinalized && frameIndex >= kMaxTuningFrames) {
            tuningCentsOut = totalWeight > 0.0 ? juce::jlimit(-50.0, 50.0, weightedCents / totalWeight) : 0.0;
            tuningFinalized = true;
            if (! computeChroma)
                return frames;
            for (const auto& cached : cachedFrames)
                accumulateFrameFromPeaks(cached.peaks, cached.centerSeconds, tuningCentsOut, frames);
            cachedFrames.clear();
            cachedFrames.shrink_to_fit();
        }

        fillFrame(audio, start, window, fftData);
        fft.performFrequencyOnlyForwardTransform(fftData.data(), true);

        float maxTuningMag = 0.0f;
        float maxChromaMag = 0.0f;
        for (int bin = 1; bin < kFftSize / 2; ++bin) {
            const double frequency = static_cast<double>(bin) * sampleRate / kFftSize;
            const float mag = fftData[static_cast<std::size_t>(bin)];
            if (! tuningFinalized && frequency >= 55.0 && frequency <= 3500.0)
                maxTuningMag = std::max(maxTuningMag, mag);
            if (computeChroma && frequency >= kMinChromaHz && frequency <= kMaxChromaHz)
                maxChromaMag = std::max(maxChromaMag, mag);
        }

        const bool accumulateTuning = ! tuningFinalized && maxTuningMag > 0.0f;
        const bool accumulateChroma = computeChroma && maxChromaMag > 0.0f;
        if (! accumulateTuning && ! accumulateChroma)
            continue;

        const double centerSeconds = (static_cast<double>(start) + static_cast<double>(kFftSize) * 0.5)
                                     / sampleRate;
        CachedFrame cached;
        cached.centerSeconds = centerSeconds;
        FrameChroma directFrame;
        directFrame.centerSeconds = centerSeconds;

        for (int bin = 2; bin < kFftSize / 2 - 1; ++bin) {
            const float previous = fftData[static_cast<std::size_t>(bin - 1)];
            const float current = fftData[static_cast<std::size_t>(bin)];
            const float next = fftData[static_cast<std::size_t>(bin + 1)];

            if (current <= previous || current < next)
                continue;

            const bool isTuningPeak = accumulateTuning && current >= maxTuningMag * 0.02f;
            const bool isChromaPeak = accumulateChroma && current >= maxChromaMag * 0.02f;
            if (! isTuningPeak && ! isChromaPeak)
                continue;

            const double denominator = static_cast<double>(previous)
                                       - 2.0 * static_cast<double>(current)
                                       + static_cast<double>(next);
            double delta = 0.0;
            if (std::abs(denominator) > 1.0e-12)
                delta = 0.5 * (static_cast<double>(previous) - static_cast<double>(next))
                        / denominator;
            delta = juce::jlimit(-0.5, 0.5, delta);

            const double refined = (static_cast<double>(bin) + delta) * sampleRate / kFftSize;

            if (isTuningPeak) {
                const double binFreq = static_cast<double>(bin) * sampleRate / kFftSize;
                if (binFreq >= 55.0 && binFreq <= 3500.0) {
                    const double midi = 69.0 + 12.0 * std::log2(refined / 440.0);
                    const double cents = (midi - std::round(midi)) * 100.0;
                    const double weight = static_cast<double>(current);
                    weightedCents += cents * weight;
                    totalWeight += weight;
                }
            }

            if (isChromaPeak && refined >= kMinChromaHz && refined <= kMaxChromaHz) {
                const double relative = static_cast<double>(current) / static_cast<double>(maxChromaMag);
                if (relative <= 0.0)
                    continue;

                double weight = std::sqrt(relative);
                double subharmonic = 0.0;
                for (int divisor = 2; divisor <= 16; ++divisor) {
                    const int subBin = static_cast<int>(std::llround(
                        refined / static_cast<double>(divisor) * kFftSize / sampleRate));
                    if (subBin >= 1 && subBin < kFftSize / 2)
                        subharmonic = std::max(subharmonic,
                                               static_cast<double>(fftData[static_cast<std::size_t>(subBin)])
                                                   / static_cast<double>(maxChromaMag));
                }
                if (subharmonic > relative * kHarmonicGateRatio)
                    weight *= kHarmonicGate;

                if (! tuningFinalized) {
                    cached.peaks.push_back({ refined, weight });
                } else {
                    const double midi = 69.0 + 12.0 * std::log2(refined / 440.0)
                                        - tuningCentsOut / 100.0;
                    const int pitchClass = wrapPitchClass(static_cast<int>(std::llround(midi)));
                    directFrame.chroma[static_cast<std::size_t>(pitchClass)] += weight;
                    if (refined >= kMinBassHz && refined <= kMaxBassHz) {
                        const double bassWeight = weight * (120.0 / std::max(kMinBassHz, refined));
                        directFrame.bass[static_cast<std::size_t>(pitchClass)] += bassWeight;
                    }
                }
            }
        }

        if (! tuningFinalized) {
            if (! cached.peaks.empty())
                cachedFrames.push_back(std::move(cached));
        } else if (accumulateChroma) {
            normalise(directFrame.chroma);
            normalise(directFrame.bass);
            double chromaSum = 0.0;
            for (double value : directFrame.chroma)
                chromaSum += value;
            if (chromaSum > 0.0)
                frames.push_back(directFrame);
        }
    }

    if (! tuningFinalized) {
        tuningCentsOut = totalWeight > 0.0 ? juce::jlimit(-50.0, 50.0, weightedCents / totalWeight) : 0.0;
        if (computeChroma) {
            for (const auto& cached : cachedFrames)
                accumulateFrameFromPeaks(cached.peaks, cached.centerSeconds, tuningCentsOut, frames);
        }
    }

    return frames;
}

SegmentEvidence audioEvidence(const std::vector<FrameChroma>& frames,
                              double startSeconds,
                              double endSeconds)
{
    SegmentEvidence evidence;
    evidence.startBeat = startSeconds;
    evidence.endBeat = endSeconds;

    const double span = endSeconds - startSeconds;
    const double margin = std::min(span * 0.2, 0.12);
    const double coreStart = startSeconds + margin;
    const double coreEnd = endSeconds - margin;

    std::array<double, 12> weights {};
    std::array<double, 12> bassWeights {};
    int frameCount = 0;

    auto accumulateRange = [&](double lo, double hi) {
        auto it = std::lower_bound(frames.begin(), frames.end(), lo,
                                   [](const FrameChroma& f, double val) { return f.centerSeconds < val; });
        for (; it != frames.end() && it->centerSeconds <= hi; ++it) {
            for (int pc = 0; pc < 12; ++pc) {
                weights[static_cast<std::size_t>(pc)] += it->chroma[static_cast<std::size_t>(pc)];
                bassWeights[static_cast<std::size_t>(pc)] += it->bass[static_cast<std::size_t>(pc)];
            }
            ++frameCount;
        }
    };

    accumulateRange(coreStart, coreEnd);
    if (frameCount == 0)
        accumulateRange(startSeconds, endSeconds);

    normalise(weights);

    double bassSum = 0.0;
    int bassPc = -1;
    double bassBest = 0.0;

    for (int pc = 0; pc < 12; ++pc) {
        bassSum += bassWeights[static_cast<std::size_t>(pc)];

        if (bassWeights[static_cast<std::size_t>(pc)] > bassBest) {
            bassBest = bassWeights[static_cast<std::size_t>(pc)];
            bassPc = pc;
        }
    }

    evidence.weights = weights;
    evidence.bassPc = bassSum > 0.0 ? bassPc : -1;
    return evidence;
}

AudioChordResult analyseAudio(const AudioChordRequest& request)
{
    AudioChordResult result;

    if (request.audio == nullptr || request.sampleRate <= 0.0 || request.bpm <= 0.0)
        return result;

    const auto& audio = *request.audio;
    const int numSamples = audio.getNumSamples();

    if (numSamples <= 0 || audio.getNumChannels() <= 0)
        return result;

    const double durationSeconds = static_cast<double>(numSamples) / request.sampleRate;
    const double inferredBeats = durationSeconds * request.bpm / 60.0;
    const double lengthBeats = request.lengthBeats > 0.0 ? request.lengthBeats : inferredBeats;

    if (lengthBeats <= 0.0)
        return result;

    juce::dsp::FFT fft(kFftOrder);
    const auto frames = analyseAudioWithTuning(audio, request.sampleRate, fft, result.tuningCents);
    result.framesAnalysed = static_cast<int>(frames.size());

    if (frames.empty())
        return result;

    const auto segments = makeSegments(lengthBeats, request.options);
    std::vector<SegmentEvidence> evidence;
    evidence.reserve(segments.size());

    for (const auto& segment : segments) {
        const double startSeconds = segment.first * 60.0 / request.bpm;
        const double endSeconds = segment.second * 60.0 / request.bpm;
        evidence.push_back(audioEvidence(frames, startSeconds, endSeconds));
        evidence.back().startBeat = segment.first;
        evidence.back().endBeat = segment.second;
    }

    result.chords = matchEvidence(evidence, request.options);

    for (auto& chord : result.chords) {
        chord.startBeat += request.startBeat;
        chord.endBeat += request.startBeat;
    }

    return result;
}

} // namespace

const std::array<ChordQualityInfo, kChordQualityCount>& chordQualityTable()
{
    static const std::array<ChordQualityInfo, kChordQualityCount> table {{
        { ChordQuality::major, "", 3, { 0, 4, 7, 0, 0 } },
        { ChordQuality::minor, "m", 3, { 0, 3, 7, 0, 0 } },
        { ChordQuality::dominantSeventh, "7", 4, { 0, 4, 7, 10, 0 } },
        { ChordQuality::majorSeventh, "maj7", 4, { 0, 4, 7, 11, 0 } },
        { ChordQuality::minorSeventh, "m7", 4, { 0, 3, 7, 10, 0 } },
        { ChordQuality::diminished, "dim", 3, { 0, 3, 6, 0, 0 } },
        { ChordQuality::augmented, "aug", 3, { 0, 4, 8, 0, 0 } },
        { ChordQuality::suspendedSecond, "sus2", 3, { 0, 2, 7, 0, 0 } },
        { ChordQuality::suspendedFourth, "sus4", 3, { 0, 5, 7, 0, 0 } },
        { ChordQuality::halfDiminishedSeventh, "m7b5", 4, { 0, 3, 6, 10, 0 } },
        { ChordQuality::sixth, "6", 4, { 0, 4, 7, 9, 0 } },
        { ChordQuality::minorSixth, "m6", 4, { 0, 3, 7, 9, 0 } },
        { ChordQuality::addedNinth, "add9", 4, { 0, 4, 7, 14, 0 } },
        { ChordQuality::ninth, "9", 5, { 0, 4, 7, 10, 14 } }
    }};

    return table;
}

const ChordQualityInfo& chordQualityInfo(ChordQuality quality)
{
    const auto index = juce::jlimit(0, kChordQualityCount - 1, static_cast<int>(quality));
    return chordQualityTable()[static_cast<std::size_t>(index)];
}

const char* chordQualitySymbol(ChordQuality quality)
{
    return chordQualityInfo(quality).symbol;
}

juce::String chordPitchClassName(int pitchClass)
{
    static const char* const names[] { "C", "C#", "D", "D#", "E", "F",
                                       "F#", "G", "G#", "A", "A#", "B" };
    const auto wrapped = wrapPitchClass(pitchClass);
    return names[wrapped];
}

juce::String chordDisplayName(int rootPc, ChordQuality quality)
{
    return chordPitchClassName(rootPc) + chordQualitySymbol(quality);
}

static bool isInMajorScale(int pitchClass, int majorKeynote)
{
    constexpr int kMajorSteps = 0b101010110101;
    return (kMajorSteps >> wrapPitchClass(pitchClass - majorKeynote) & 1) != 0;
}

juce::String pitchNameInKey(int pitchClass, int majorKeynote)
{
    static const char* const flats[] { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    const int note = wrapPitchClass(pitchClass);
    const int key = wrapPitchClass(majorKeynote);
    const bool flatKey = key == 5 || key == 10 || key == 3 || key == 8 || key == 1;
    const bool sharp = isInMajorScale(note, key) ? ! flatKey : wrapPitchClass(note - key) == 6 && ! flatKey;
    return sharp ? chordPitchClassName(note) : juce::String(flats[note]);
}

void spellChords(std::vector<DetectedChord>& chords, int majorKeynote)
{
    if (majorKeynote < 0) {
        double best = -1.0;

        // From C outwards, so of two keys that fit the one with fewer signs is it.
        for (const int key : { 0, 7, 5, 2, 10, 9, 3, 4, 8, 11, 1, 6 }) {
            double fits = 0.0;

            for (const auto& chord : chords) {
                const auto& info = chordQualityInfo(chord.quality);
                bool whole = true;
                for (int i = 0; i < info.intervalCount; ++i)
                    whole = whole && isInMajorScale(chord.rootPc + info.intervals[static_cast<std::size_t>(i)], key);
                fits += whole ? chord.endBeat - chord.startBeat : 0.0;
            }

            if (fits > best + 1.0e-6) {
                best = fits;
                majorKeynote = key;
            }
        }
    }

    for (auto& chord : chords)
        chord.name = pitchNameInKey(chord.rootPc, majorKeynote) + chordQualitySymbol(chord.quality);
}

std::vector<DetectedChord> MidiChordDetector::detect(const std::vector<ChordDetectorNote>& notes,
                                                     double lengthBeats,
                                                     const ChordDetectorOptions& options)
{
    if (notes.empty())
        return {};

    const auto segments = makeSegments(lengthBeats, options);

    std::vector<SegmentEvidence> evidence;
    evidence.reserve(segments.size());

    for (const auto& segment : segments)
        evidence.push_back(midiEvidence(notes, segment.first, segment.second));

    return matchEvidence(evidence, options);
}

AudioChordResult AudioChordDetector::detect(const AudioChordRequest& request)
{
    AudioChordResult result;

    if (request.audio == nullptr)
        return result;

    // The FFT, tuning estimate and chroma run on the calling thread: the async commands call
    // this from their job worker, never from the audio callback. (A thread started and joined
    // at once here blocked the caller just the same and only added a thread per call.)
    try {
        result = analyseAudio(request);
    } catch (...) {
        result = AudioChordResult {};
    }

    return result;
}

double AudioChordDetector::estimateTuningCents(const juce::AudioBuffer<float>& audio, double sampleRate)
{
    if (sampleRate <= 0.0)
        return 0.0;

    juce::dsp::FFT fft(kFftOrder);
    double tuningCents = 0.0;
    analyseAudioWithTuning(audio, sampleRate, fft, tuningCents, false);
    return tuningCents;
}

std::vector<DetectedChord> mergeAdjacentChords(std::vector<DetectedChord> chords)
{
    if (chords.size() < 2)
        return chords;

    std::vector<DetectedChord> merged;
    merged.reserve(chords.size());

    for (auto chord : chords) {
        if (! merged.empty()
            && merged.back().rootPc == chord.rootPc
            && merged.back().quality == chord.quality
            && std::abs(merged.back().endBeat - chord.startBeat) < 1.0e-6) {
            merged.back().endBeat = chord.endBeat;
            merged.back().confidence = std::min(merged.back().confidence, chord.confidence);
            continue;
        }

        merged.push_back(chord);
    }

    return merged;
}

} // namespace kantus
