#pragma once

#include "engine/RenderThreading.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace juce {
template <typename SampleType>
class AudioBuffer;
}

namespace kantus::analysis {

/** ISO third-octave band centres from 20 Hz to 20 kHz (31 bands). */
inline constexpr int kNumSpectrumBands = 31;

inline constexpr std::array<double, kNumSpectrumBands> kSpectrumCentresHz {
    20.0, 25.0, 31.5, 40.0, 50.0, 63.0, 80.0, 100.0, 125.0, 160.0,
    200.0, 250.0, 315.0, 400.0, 500.0, 630.0, 800.0, 1000.0, 1250.0, 1600.0,
    2000.0, 2500.0, 3150.0, 4000.0, 5000.0, 6300.0, 8000.0, 10000.0, 12500.0,
    16000.0, 20000.0
};

/** One measured bus or file. Levels are dBFS, loudness is LUFS, LRA is LU. */
struct LoudnessMetrics {
    double integratedLufs = -100.0;
    double maxMomentaryLufs = -100.0;
    double maxShortTermLufs = -100.0;
    double loudnessRangeLu = 0.0;
    double samplePeakDb = -100.0;
    double truePeakDb = -100.0;
    double rmsDb = -100.0;
    double crestDb = 0.0;
    double correlation = 0.0;
    double lowBandCorrelation = 0.0;
    double stereoWidth = 0.0;
    /** Mono fold-down loudness minus stereo loudness. 0 for mono sources. */
    double monoLossDb = 0.0;
    double dcOffset = 0.0;
    juce::int64 clippedSamples = 0;
    std::array<double, kNumSpectrumBands> spectrumDb {};
};

/** Streaming EBU R128 and signal statistics meter. Feed planar blocks in order, then read metrics. */
class SignalAnalyzer final {
public:
    SignalAnalyzer(double sampleRate, int numChannels);
    ~SignalAnalyzer();

    SignalAnalyzer(const SignalAnalyzer&) = delete;
    SignalAnalyzer& operator=(const SignalAnalyzer&) = delete;

    void processBlock(const juce::AudioBuffer<float>& buffer);
    void processBlock(const float* const* channels, int numChannels, int numSamples);
    /** Finalises accumulated loudness and returns the complete metric set. */
    LoudnessMetrics finish();

    double getSampleRate() const noexcept { return sampleRate; }
    int getNumChannels() const noexcept { return numChannels; }
    juce::int64 getSamplesProcessed() const noexcept { return samplesProcessed; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    double sampleRate = 48000.0;
    int numChannels = 2;
    juce::int64 samplesProcessed = 0;
};

/** Measures a WAV, AIFF or FLAC file without loading it into memory. */
struct FileMeasurement {
    bool ok = false;
    juce::String error;
    juce::File file;
    double sampleRate = 0.0;
    int numChannels = 0;
    double durationSeconds = 0.0;
    juce::int64 numSamples = 0;
    LoudnessMetrics metrics;

    juce::var toVar() const;
    juce::String toJson() const;
};

FileMeasurement measureFile(const juce::File& file,
                            const std::function<void(float)>& progress = {});

/** One named bus inside a project measurement report. */
struct BusMeasurement {
    juce::String id;
    juce::String name;
    LoudnessMetrics metrics;

    juce::var toVar() const;
};

struct MeasurementReport {
    juce::String source;
    juce::String rangeDescription;
    double sampleRate = 48000.0;
    int numChannels = 2;
    double durationSeconds = 0.0;
    BusMeasurement master;
    std::vector<BusMeasurement> tracks;

    juce::var toVar() const;
    juce::String toJson() const;
    /** Human-readable summary used by the CLI and the master strip. */
    juce::String toSummary() const;
};

/** Renders a project range and measures the master bus and every audio track. */
MeasurementReport measureEdit(tracktion::Edit& edit,
                              std::optional<tracktion::TimeRange> range,
                              bool includeTracks = true,
                              const std::function<void(float)>& progress = {},
                              const juce::StringArray* trackIds = nullptr,
                              const std::atomic<bool>* cancelFlag = nullptr);

/** Offline render of an explicit track set to a WAV. Shared by evidence and masking. */
bool renderRangeToWav(tracktion::Edit& edit,
                      const RenderTracks& tracks,
                      bool useMasterPlugins,
                      tracktion::TimeRange range,
                      const juce::File& dest,
                      const std::function<bool()>& shouldAbort = {});

/** One named check result, matching the M2g check catalogue. */
struct CheckResult {
    juce::String id;
    bool pass = true;
    juce::String severity = "error";
    juce::String message;

    juce::var toVar() const;
};

struct CheckOptions {
    double truePeakCeilingDb = -1.0;
    std::optional<double> loudnessTargetLufs;
    double loudnessToleranceLu = 1.0;
    double minimumCorrelation = 0.0;
    double minimumMonoLossDb = -4.5;
    double maximumDcOffset = 0.001;
    double maximumIntegratedLufs = 0.0;
};

/** Runs the named checks against one measurement. Empty ids means every applicable check. */
std::vector<CheckResult> evaluate(const MeasurementReport& report,
                                  const std::vector<juce::String>& checkIds,
                                  const CheckOptions& options = {});

/** The ids and descriptions of every check this build can run. */
std::vector<std::pair<juce::String, juce::String>> listChecks();

/** Offline-renders the chosen tracks directly to a callback in memory (`E1-05`, `A-05`),
    without writing intermediate WAV files to disk. */
bool renderRangeToCallback(tracktion::Edit& edit,
                           const RenderTracks& tracks,
                           bool useMasterPlugins,
                           tracktion::TimeRange range,
                           const std::function<void(const juce::AudioBuffer<float>&, int numSamples)>& onBlock,
                           double sampleRate = 48000.0,
                           int blockSize = 512,
                           const std::atomic<bool>* cancelFlag = nullptr,
                           const std::function<bool()>& shouldAbort = {},
                           bool withoutMastering = false);

/** Runs the work on the message thread and waits for it. False when it was cancelled first. */
bool runOnMessageThread(std::function<void()> work, const std::atomic<bool>* cancelFlag = nullptr);

/** Human-readable report used by `--measure` and the master strip. */
juce::String formatChecksAsJsonLines(const std::vector<CheckResult>& results);
juce::String formatChecksSummary(const std::vector<CheckResult>& results);

} // namespace kantus::analysis
