#include "engine/PlayerMetricsReport.h"

// W1-4 Red: declarations only. The scorer, the bands reader and the report are not written yet,
// so the tests in PlayerMetricsSelfTests.cpp fail on them.

namespace kantus {

PlayerBands PlayerBands::load(const juce::File& file, juce::String& error)
{
    juce::ignoreUnused(file);
    error = "not implemented";
    return {};
}

PlayerBands PlayerBands::fromVar(const juce::var& root, juce::String& error)
{
    juce::ignoreUnused(root);
    error = "not implemented";
    return {};
}

bool PlayerBands::isLoaded() const noexcept
{
    return loaded;
}

juce::String PlayerBands::familyFor(const juce::String& type, const juce::String& styleId) const
{
    juce::ignoreUnused(type, styleId);
    return {};
}

std::optional<PlayerMetricBand> PlayerBands::bandFor(const juce::String& family, const juce::String& metric) const
{
    juce::ignoreUnused(family, metric);
    return std::nullopt;
}

std::optional<PlayerMetricScore> scorePlayerMetric(const std::vector<double>& values,
                                                   const PlayerMetricBand& band)
{
    juce::ignoreUnused(values, band);
    return std::nullopt;
}

juce::File defaultPlayerBandsFile()
{
    return {};
}

PlayerMetricsReport runPlayerMetricsReport(te::Engine& engine, const PlayerMetricsOptions& options)
{
    juce::ignoreUnused(engine, options);
    PlayerMetricsReport report;
    report.error = "not implemented";
    return report;
}

} // namespace kantus
