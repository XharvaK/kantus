#pragma once

#include "engine/AudioAnalysis.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** Delivery settings for one bounce. */
struct ExportSettings {
    enum class Format {
        wav,
        aiff,
        flac,
        mp3,
        aacM4a
    };

    enum class RangeMode {
        autoDetect,
        wholeSong,
        cycle,
        selection
    };

    enum class DitherMode {
        none,
        tpdf,
        powr1,
        powr2,
        powr3
    };

    Format format = Format::wav;
    int bitDepth = 24;
    int mp3BitrateKbps = 320;
    bool vbr = false;
    /** 0 means the project sample rate. */
    double sampleRate = 0.0;
    std::optional<te::TimeRange> range;
    RangeMode rangeMode = RangeMode::autoDetect;
    /** Explicit bar independent beat bounds for selection and numeric ranges. */
    bool useNumericRange = false;
    double rangeStartBeat = 0.0;
    double rangeEndBeat = 0.0;

    bool normalizePeak = false;
    double peakCeilingDb = -1.0;
    std::optional<double> loudnessTargetLufs;
    bool dither = false;
    DitherMode ditherMode = DitherMode::none;

    bool stems = false;
    bool includeMaster = true;
    /** When not empty, only these tracks are rendered into the file; every other track of the edit stays
        out. Empty renders every track, as before. */
    juce::Array<te::EditItemID> onlyTracks;
};

struct ExportOutcome {
    bool success = false;
    juce::String error;
    std::vector<juce::File> files;
    bool measured = false;
    analysis::LoudnessMetrics metrics;
    /** How much quieter the files are than the song, in dB. Only a file that cannot hold more
        than 0 dB is turned down, and only when a peak would be cut off. All stems of one export
        are turned down by the same amount, so together they still make the mix. */
    double turnedDownDb = 0.0;
};

/** Renders, measures and writes delivery files. All methods are blocking; call from a worker thread. */
class ExportController final {
public:
    explicit ExportController(te::Edit& editToUse);

    static juce::String formatExtension(ExportSettings::Format);
    static juce::String formatName(ExportSettings::Format);

    /** Exports one file. For stems, pass a folder path as destination. */
    ExportOutcome exportTo(const juce::File& destination,
                           const ExportSettings& settings,
                           const std::function<void(float)>& progress = {},
                           const std::function<bool()>& shouldCancel = {});

    /** One file per audio track inside the folder, before master plugins. */
    ExportOutcome exportStems(const juce::File& folder,
                              const ExportSettings& settings,
                              const std::function<void(float)>& progress = {},
                              const std::function<bool()>& shouldCancel = {});

    /** Writes a type 1 standard MIDI file for the range, or for one track when onlyTrack is set. Track 0 is the
        conductor (quarter BPM tempo and the meters); each audio track with notes in the range follows, with
        drums on channel 10 and pitched tracks on 1 to 16 without 10. Ticks are 960 per quarter, from the range start. */
    bool exportMidi(const juce::File& destination,
                    std::optional<te::TimeRange> range = std::nullopt,
                    te::EditItemID onlyTrack = {},
                    juce::String* error = nullptr);

    /** Every note of a MIDI file in one region on a track, one undo step. MidiSongImport gives each
        part a track of its own. */
    static bool importMidi(te::Edit& edit,
                           te::AudioTrack& track,
                           const juce::File& source,
                           double startBeat,
                           juce::String* error = nullptr);

    /** Whole song, or the cycle range when cycle is on. */
    te::TimeRange resolveRange(const std::optional<te::TimeRange>& requested) const;

    /** Resolves an export range honouring settings.range and settings.rangeMode. */
    te::TimeRange resolveRange(const ExportSettings& settings) const;

private:
    bool renderRange(const te::TimeRange& range,
                     const juce::Array<te::Track*>& tracks,
                     bool includeMasterPlugins,
                     double sampleRate,
                     const juce::File& destination,
                     juce::String* error,
                     const std::function<void(float)>& renderProgress = {},
                     const std::function<bool()>& shouldCancel = {}) const;

    bool prepareBuffer(juce::AudioBuffer<float>& buffer,
                       double sampleRate,
                       const ExportSettings& settings,
                       float gain = 1.0f) const;

    ExportOutcome writeSingle(const juce::File& destination,
                              const juce::AudioBuffer<float>& buffer,
                              double sampleRate,
                              const ExportSettings& settings,
                              bool measureOutput = true);

    te::Edit& edit;
};

} // namespace kantus
