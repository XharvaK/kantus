#pragma once

#include "engine/ChordDetector.h"
#include "engine/HumHarmonizer.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <atomic>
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
    bool usedOnnx = false;
    bool usedDirectMl = false;
    juce::String backend;
};

struct AudioToMidiOptions
{
    AudioToMidiMode mode = AudioToMidiMode::autoDetect;
    bool preferOnnx = true;
    bool preferDirectMl = true;
    bool extractPitchBends = true;
    bool inferChords = true;
    bool snapToBeatGrid = false;
    double quantizeStrength = 0.0; // 0 = preserve rubato/human timing, 1 = strict 16th grid
    double minPitchHz = 50.0;
    double maxPitchHz = 1200.0;
    double minNoteMs = 65.0;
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
                                            const AudioToMidiOptions& options = {});

    static std::vector<PitchFrame> extractMonophonicPitch(const std::vector<float>& mono16k,
                                                          const AudioToMidiOptions& options,
                                                          bool* outUsedOnnx = nullptr,
                                                          bool* outUsedDml = nullptr,
                                                          juce::String* outBackend = nullptr);

    static std::vector<TranscribedNote> segmentMonophonicNotes(const std::vector<PitchFrame>& frames,
                                                               const std::vector<float>& mono16k,
                                                               const AudioToMidiOptions& options);

    static std::vector<TranscribedNote> transcribePolyphonic(const juce::AudioBuffer<float>& buffer,
                                                             double sampleRate,
                                                             const AudioToMidiOptions& options,
                                                             bool* outUsedOnnx = nullptr,
                                                             bool* outUsedDml = nullptr,
                                                             juce::String* outBackend = nullptr);

    static std::vector<TranscribedNote> transcribeDrums(const juce::AudioBuffer<float>& buffer,
                                                        double sampleRate,
                                                        const AudioToMidiOptions& options);

    static AudioToMidiResult transcribeBuffer(const juce::AudioBuffer<float>& buffer,
                                              double sampleRate,
                                              const AudioToMidiOptions& options = {},
                                              const std::atomic<bool>* cancelFlag = nullptr);

    static AudioToMidiResult transcribeAudioFile(const juce::File& file,
                                                 const AudioToMidiOptions& options = {},
                                                 const std::atomic<bool>* cancelFlag = nullptr);

    static double secondsToQuarterBeats(double seconds, const BeatGridAnalysis& grid, double fallbackBpm = 120.0);
    static int hzToMidi(double hz) noexcept;
    static double hzToMidiFloat(double hz) noexcept;
};

} // namespace kantus
