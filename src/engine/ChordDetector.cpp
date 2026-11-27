#include "engine/ChordDetector.h"

#include <algorithm>
#include <cmath>

namespace kantus {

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
    const auto wrapped = ((pitchClass % 12) + 12) % 12;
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
    juce::ignoreUnused(notes, lengthBeats, options);
    return {};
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
    return chords;
}

} // namespace kantus
