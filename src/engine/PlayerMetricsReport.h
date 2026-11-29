#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <map>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

//==============================================================================
/** One band of one family and metric, from resources/players/bands.json (W1-3). */
struct PlayerMetricBand
{
    double p10 = 0.0;
    double p15 = 0.0;
    double p85 = 0.0;
    double p90 = 0.0;
    bool informative = false;
    juce::String source;
};

/** The parsed bands file: the style to family map and the bands of every family. */
class PlayerBands
{
public:
    /** Reads and parses the file. On failure isLoaded() is false and error says why. */
    static PlayerBands load(const juce::File& file, juce::String& error);

    /** The same JSON shape, already parsed. */
    static PlayerBands fromVar(const juce::var& root, juce::String& error);

    bool isLoaded() const noexcept;

    /** The family a style maps to, or an empty string when the style has none (unbanded). */
    juce::String familyFor(const juce::String& type, const juce::String& styleId) const;

    /** The band that gates a metric in a family. A fallback band wins over an informative corpus
        band for the same metric (the pedalLiftClarity case). Absent when the family has neither. */
    std::optional<PlayerMetricBand> bandFor(const juce::String& family, const juce::String& metric) const;

private:
    bool loaded = false;
    std::map<juce::String, std::map<juce::String, juce::String>> styleFamilies;  // type -> style -> family
    std::map<juce::String, std::map<juce::String, PlayerMetricBand>> families;   // family -> key -> band
};

//==============================================================================
/** The score of one metric over the window values of one style. */
struct PlayerMetricScore
{
    double median = 0.0;
    double inBandShare = 0.0;
    juce::String status;     // in, edge, out, info-in, info-edge or info-out
};

/** Scores window values against a band (contract in the W1-4 card). Empty values give nullopt,
    which means the metric is skipped, never a zero. */
std::optional<PlayerMetricScore> scorePlayerMetric(const std::vector<double>& values,
                                                   const PlayerMetricBand& band);

/** resources/players/bands.json, found from the executable's folder and the working directory. */
juce::File defaultPlayerBandsFile();

//==============================================================================
struct PlayerMetricsOptions
{
    juce::String styleFilter;    // empty means every style
    juce::String typeFilter;     // empty means every player type
    juce::File bandsFile;
    juce::String commit = "unknown";
};

struct PlayerMetricsReport
{
    bool ok = false;
    bool usageError = false;     // a --type or --style filter that matches nothing
    juce::String error;
    juce::var json;              // version 1 report, see PlayerMetricsReport.cpp
    juce::String text;           // the table and the summary, ready for stdout
    double seconds = 0.0;
};

/** Renders every style and persona at fixed seeds and tempos, scores the window values against
    the bands, and returns the table and the JSON. Report only: the caller decides the exit code. */
PlayerMetricsReport runPlayerMetricsReport(te::Engine& engine, const PlayerMetricsOptions& options);

} // namespace kantus
