#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <array>
#include <vector>

namespace kantus {

/** The chord qualities the detector scores. The order is the template table index. */
enum class ChordQuality : int
{
    major = 0,
    minor,
    dominantSeventh,
    majorSeventh,
    minorSeventh,
    diminished,
    augmented,
    suspendedSecond,
    suspendedFourth,
    halfDiminishedSeventh,
    sixth,
    minorSixth,
    addedNinth,
    ninth
};

inline constexpr int kChordQualityCount = 14;

/** One entry of the chord template table. Intervals are semitones above the root. */
struct ChordQualityInfo
{
    ChordQuality quality = ChordQuality::major;
    const char* symbol = "";
    int intervalCount = 0;
    std::array<int, 5> intervals { 0, 4, 7, 0, 0 };
};

const std::array<ChordQualityInfo, kChordQualityCount>& chordQualityTable();
const ChordQualityInfo& chordQualityInfo(ChordQuality quality);
const char* chordQualitySymbol(ChordQuality quality);

/** Pitch class names use sharps, matching ComposeEngine::pitchClassName. */
juce::String chordPitchClassName(int pitchClass);

/** A display and Chord track name, for example C, Dm7, F#m7b5 or A#maj7. */
juce::String chordDisplayName(int rootPc, ChordQuality quality);

/** The name of a note as musicians write it in a key, given as the major key with the same notes:
    "Bb" in F major, "C#" in A major. Outside the scale it is a flat, except the raised fourth. */
juce::String pitchNameInKey(int pitchClass, int majorKeynote);

/** One note handed to the MIDI detector. Beats are timeline beats. */
struct ChordDetectorNote
{
    double startBeat = 0.0;
    double lengthBeats = 1.0;
    int pitch = 60;
    float velocity = 0.8f; // 0..1
};

enum class ChordSegmentGrid
{
    beat,
    halfBar
};

struct ChordDetectorOptions
{
    ChordSegmentGrid grid = ChordSegmentGrid::halfBar;
    double beatsPerBar = 4.0;

    /** Viterbi cost of changing chord between two segments, in template score units. UNVERIFIED. */
    double changePenalty = 0.18;

    /** Score bonus when the detected bass is the chord root. UNVERIFIED. */
    double bassRootBonus = 0.12;
};

/** One detected segment. Beats are timeline beats. */
struct DetectedChord
{
    double startBeat = 0.0;
    double endBeat = 0.0;
    int rootPc = 0;
    int bassPc = 0;
    ChordQuality quality = ChordQuality::major;
    float confidence = 0.0f; // 0..1
    juce::String name;
};

/**
    Deterministic MIDI chord detection.

    Notes are segmented by beat or half bar. Every segment builds a pitch class histogram
    weighted by note overlap duration and velocity, template matching scores 14 chord
    qualities over 12 roots, and a Viterbi pass with a change penalty smooths the result.
    Bass notes are taken from the lowest sounding note of the segment.
*/
class MidiChordDetector
{
public:
    /** lengthBeats must be positive. A trailing partial segment shorter than a quarter beat
        joins the previous segment. */
    static std::vector<DetectedChord> detect(const std::vector<ChordDetectorNote>& notes,
                                             double lengthBeats,
                                             const ChordDetectorOptions& options = {});
};

/** Audio handed to the background FFT detector. The buffer is read only and copied per frame. */
struct AudioChordRequest
{
    const juce::AudioBuffer<float>* audio = nullptr;
    double sampleRate = 48000.0;
    double bpm = 120.0;
    double startBeat = 0.0;
    double lengthBeats = 0.0; // 0 infers the length from the buffer duration and bpm
    ChordDetectorOptions options;
};

struct AudioChordResult
{
    std::vector<DetectedChord> chords;
    double tuningCents = 0.0;
    int framesAnalysed = 0;
};

/**
    Beat-synchronous audio chord detection.

    Every FFT frame, the tuning estimate, the chroma, the low band bass chroma and the
    Viterbi match run on a worker thread that detect() joins before returning. Nothing here
    may be called from the audio thread.
*/
class AudioChordDetector
{
public:
    static AudioChordResult detect(const AudioChordRequest& request);

    /** Weighted mean spectral peak deviation from equal temperament, clamped to +/-50 cents. */
    static double estimateTuningCents(const juce::AudioBuffer<float>& audio, double sampleRate);
};

/** Names the chords as they are written in their key: Bb rather than A# next to F. Without a major
    keynote it is the scale that holds the most of the chords. */
void spellChords(std::vector<DetectedChord>& chords, int majorKeynote = -1);

/** Joins touching segments that share root and quality, so a moving bass note does not
    split one chord span. The merged span keeps the lowest confidence of its parts. */
std::vector<DetectedChord> mergeAdjacentChords(std::vector<DetectedChord> chords);

} // namespace kantus
