#pragma once

#include "engine/ChordDetector.h"
#include "engine/HumHarmonizer.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <functional>
#include <utility>
#include <vector>

namespace kantus {

enum class AudioToMidiMode
{
    autoDetect = 0,
    melodyMonophonic,
    bassMonophonic,
    polyphonic,
    drumsPercussion
};

struct PitchFrame
{
    double timeSeconds = 0.0;
    double hz = 0.0;
    double confidence = 0.0;
    double rms = 0.0;
    double spectralFlux = 0.0;
    double onsetProb = 0.0;
};

struct TranscribedNote
{
    double startSeconds = 0.0;
    double durationSeconds = 0.0;
    double startBeat = 0.0;
    double lengthBeats = 0.0;
    int pitch = 60;           // Middle C = C3 = MIDI 60
    int velocity = 90;        // 1..127
    double confidence = 0.0;  // 0..1
    std::vector<std::pair<double, double>> pitchBendCents; // { offsetSeconds, cents }
    juce::String articulation;
};

struct BeatGridAnalysis
{
    bool ok = false;
    double bpm = 120.0;
    double confidence = 0.0;
    int numerator = 4;
    int denominator = 4;
    juce::String meterGrouping;
    double firstDownbeatSeconds = 0.0;
    std::vector<double> beatSeconds;
    std::vector<double> downbeatSeconds;
    bool tight = false; // the beats lie so evenly that they are right, whatever the notes say
    bool usedOnnx = false;
    bool usedDirectMl = false;
    juce::String backend;
};

/** What the input clean-up did before analysis. */
struct InputConditioning
{
    int channelUsed = -1;          // -1 = both channels mixed, 0 = left, 1 = right
    double gainDb = 0.0;           // gain applied to bring the take to analysis level
    double peakDbfs = -120.0;      // the original take's peak
    double clippedFraction = 0.0;  // share of samples at full scale in the original
};

/** Auto only suggests a mode, and says why; it never overrides the mode the user picked. */
struct ModeSuggestion
{
    AudioToMidiMode mode = AudioToMidiMode::melodyMonophonic;
    juce::String reason;
    bool sure = false; ///< a beat by every measure, so nobody needs to be asked
};

struct AudioToMidiOptions
{
    AudioToMidiMode mode = AudioToMidiMode::autoDetect;
    /** 0..1. Higher lets quieter and less certain frames become notes. */
    double sensitivity = 0.5;
    /** 0..1. Higher splits pitch changes and repeated same-pitch notes more readily. */
    double noteSplit = 0.5;
    /** Segmenter tuning, measured on Vocadito (the benchmark's --tune-grid). Half width of the
        vibrato-proof centre line; the centre line only explains frames within centreGuardSemis
        of it (vibrato), so a quick sung step is read from the raw pitch; the base cost of a
        pitch change before Note Split lowers it. */
    double centreHalfMs = 85.0;
    double centreGuardSemis = 1.2;
    double changeCostBase = 9.0;
    double viterbiSigma = 0.55;
    double onsetCostOnOff = 3.0;
    /** S2.5 segmenter changes, each measured alone on Vocadito against the S2 settings (report 78;
        the benchmark's --legacy-s2, --only-* and --with-* switches). Kept: note pitch from the raw
        frames and the vibrato band. Off, because each one lost F1 on its own: onset cues, neural
        onsets, the 35 ms scoop cap and the per-take tuning offset. */
    bool useRawPitchMedian = true;
    bool useVibratoBand = true;
    bool useOnsetCues = false;
    bool useNeuralOnsets = false;
    bool capScoopOnset = false;
    bool autoTuneReferencePitch = false;
    /** Pick the louder channel and bring the take to analysis level first. */
    bool conditionInput = true;
    bool preferOnnx = true;
    bool preferDirectMl = true;
    bool extractPitchBends = true;
    bool inferChords = true;
    bool snapToBeatGrid = false;
    double quantizeStrength = 0.0; // 0 = preserve rubato/human timing, 1 = strict 16th grid
    double minPitchHz = 50.0;
    double maxPitchHz = 1200.0;
    double minNoteMs = 65.0;
    /** Voice mode's shortest note: sung notes under 65 ms are common (Vocadito: short-note recall
        0.37 at 65 ms, 0.42 at 50 ms). */
    double voiceMinNoteMs = 50.0;
    double minConfidence = 0.38;
    double polyOnsetThreshold = 0.42;
    double polyFrameThreshold = 0.28;
    double bpmHint = 0.0;          // 0 = infer automatically
    int beatsPerBarHint = 4;
    juce::String harmonyGenre = "pop";
};

struct AudioToMidiResult
{
    bool ok = false;
    AudioToMidiMode resolvedMode = AudioToMidiMode::melodyMonophonic;
    juce::String error;
    juce::String backend;
    bool usedOnnx = false;
    bool usedDirectMl = false;
    double elapsedMs = 0.0;
    double audioDurationSeconds = 0.0;
    BeatGridAnalysis beatGrid;
    KeyEstimate keyEstimate;
    std::vector<DetectedChord> inferredChords;
    std::vector<PitchFrame> pitchFrames;
    std::vector<TranscribedNote> notes;
    InputConditioning conditioning;
    ModeSuggestion suggestion;
    double voicedFraction = -1.0;  // share of active frames with a clear pitch; -1 when not measured
    /** A plain sentence when something needs the user's attention: no notes and why, clipping. */
    juce::String diagnosis;
};

/**
    Offline Audio-to-MIDI / Hum-to-MIDI perception engine (ONNX Runtime DirectML + DSP fallback).
    Runs strictly off the audio callback.
*/
class AudioToMidiEngine final
{
public:
    static std::vector<float> resampleMono(const juce::AudioBuffer<float>& buffer,
                                           double sourceSampleRate,
                                           double targetSampleRate);

    static BeatGridAnalysis analyseBeatGrid(const juce::AudioBuffer<float>& buffer,
                                            double sampleRate,
                                            const AudioToMidiOptions& options = {},
                                            const std::function<bool()>& shouldAbort = {});

    static std::vector<PitchFrame> extractMonophonicPitch(const std::vector<float>& mono16k,
                                                          const AudioToMidiOptions& options,
                                                          bool* outUsedOnnx = nullptr,
                                                          bool* outUsedDml = nullptr,
                                                          juce::String* outBackend = nullptr,
                                                          const std::function<bool()>& shouldAbort = {});

    static std::vector<TranscribedNote> segmentMonophonicNotes(const std::vector<PitchFrame>& frames,
                                                               const std::vector<float>& mono16k,
                                                               const AudioToMidiOptions& options,
                                                               const std::function<bool()>& shouldAbort = {});

    static std::vector<TranscribedNote> transcribePolyphonic(const juce::AudioBuffer<float>& buffer,
                                                             double sampleRate,
                                                             const AudioToMidiOptions& options,
                                                             bool* outUsedOnnx = nullptr,
                                                             bool* outUsedDml = nullptr,
                                                             juce::String* outBackend = nullptr,
                                                             const std::function<bool()>& shouldAbort = {});

    static std::vector<TranscribedNote> transcribeDrums(const juce::AudioBuffer<float>& buffer,
                                                        double sampleRate,
                                                        const AudioToMidiOptions& options,
                                                        const std::function<bool()>& shouldAbort = {});

    static AudioToMidiResult transcribeBuffer(const juce::AudioBuffer<float>& buffer,
                                              double sampleRate,
                                              const AudioToMidiOptions& options = {},
                                              const std::atomic<bool>* cancelFlag = nullptr,
                                              const std::function<bool()>& shouldAbort = {},
                                              const std::function<void(float)>& onProgress = {});

    static AudioToMidiResult transcribeAudioFile(const juce::File& file,
                                                 const AudioToMidiOptions& options = {},
                                                 const std::atomic<bool>* cancelFlag = nullptr,
                                                 const std::function<bool()>& shouldAbort = {},
                                                 const std::function<void(float)>& onProgress = {});

    /** Live re-run for the Sensitivity and Note Split sliders: segments the pitch frames of a
        melody or bass result again and re-infers its chords, without re-running pitch or beats. */
    static AudioToMidiResult resegment(const AudioToMidiResult& base, const AudioToMidiOptions& options);

    /** Recomputes note beats, chords, key and diagnosis from a result's own timing and notes,
        for a monophonic result; other modes return base unchanged. */
    static AudioToMidiResult refinalise(const AudioToMidiResult& base, const AudioToMidiOptions& options);

    /** One mono buffer for analysis: the louder channel when the other is much quieter (a mic on
        one side of a stereo input), else both mixed; scaled so its loud parts sit near -1 dBFS. */
    static juce::AudioBuffer<float> conditionInput(const juce::AudioBuffer<float>& buffer,
                                                   InputConditioning* outInfo = nullptr);

    /** What the audio sounds like, with the reason. Voice is never suggested as drums: a take
        with a clear pitch through most of it stays melody, however sharp its transients.
        Pass the pitch frames when they exist; otherwise they are extracted here. */
    static ModeSuggestion suggestMode(const juce::AudioBuffer<float>& buffer,
                                      double sampleRate,
                                      const std::vector<PitchFrame>* frames = nullptr);

    /** The mode's name as the UI shows it: "Hum or voice", "Bass", "Chords", "Drums or beatbox". */
    static juce::String modeLabel(AudioToMidiMode mode);

    /** The plain sentence for AudioToMidiResult::diagnosis. */
    static juce::String diagnose(const AudioToMidiResult& result);

    /** Share of active frames (by the take's own level) that carry a confident pitch. */
    static double measureVoicedFraction(const std::vector<PitchFrame>& frames);

    static bool isMonophonicMode(AudioToMidiMode mode) noexcept
    {
        return mode == AudioToMidiMode::melodyMonophonic || mode == AudioToMidiMode::bassMonophonic;
    }

    static double secondsToQuarterBeats(double seconds, const BeatGridAnalysis& grid, double fallbackBpm = 120.0);
    /** The whole number next to a tempo, when it fits a recording this long just as well. */
    static double tidyBpm(double bpm, double durationSeconds);
    /** The inverse of secondsToQuarterBeats: a beat on the detected grid back to seconds in the take. */
    static double quarterBeatsToSeconds(double quarterBeats, const BeatGridAnalysis& grid, double fallbackBpm = 120.0);
    static int hzToMidi(double hz) noexcept;
    static double hzToMidiFloat(double hz) noexcept;
};

} // namespace kantus
