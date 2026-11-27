#include "engine/ChordDetector.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace kantus {

namespace {

constexpr double kEmissionScale = 8.0;
constexpr double kConfidenceTemperature = 6.0;
constexpr double kMinSegmentBeats = 0.25;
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

        if (weight > 0.005)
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
        chord.name = chordDisplayName(rootPc, chord.quality);
        chords.push_back(chord);
    }

    return chords;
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

std::vector<DetectedChord> MidiChordDetector::detect(const std::vector<ChordDetectorNote>& notes,
                                                     double lengthBeats,
                                                     const ChordDetectorOptions& options)
{
    const auto segments = makeSegments(lengthBeats, options);

    std::vector<SegmentEvidence> evidence;
    evidence.reserve(segments.size());

    for (const auto& segment : segments)
        evidence.push_back(midiEvidence(notes, segment.first, segment.second));

    return matchEvidence(evidence, options);
}

AudioChordResult AudioChordDetector::detect(const AudioChordRequest& request)
{
    juce::ignoreUnused(request);
    return {};
}

double AudioChordDetector::estimateTuningCents(const juce::AudioBuffer<float>& audio, double sampleRate)
{
    juce::ignoreUnused(audio, sampleRate);
    return 0.0;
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
