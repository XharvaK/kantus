#include "engine/PlayerMetrics.h"

#include "engine/BandContext.h"
#include "engine/DrummerGenerator.h"

namespace kantus
{

juce::var PlayerMetrics::toVar() const
{
    return {};
}

PlayerMetrics computePlayerMetrics (const PlayerMetricsInput&, const std::vector<MetricNote>*)
{
    return {};
}

void computeBandMetrics (const BandMetricsInput&, PlayerMetrics&)
{
}

namespace playerMetrics
{
std::optional<double> microtimingSdMs (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> swingRatio8 (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> swingRatio16 (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<std::array<double, 3>> polskaRatios (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> aksakRatio (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> ghostVelocityGap (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> ghostDensityPer2Bars (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> fillRate (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> plainLandingRate (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> physicalSpeedViolations (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> groupAccentRatio (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> downbeatRootShare (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> chordToneShare (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> approachShare (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> kickLockMeanMs (const PlayerMetricsInput&, const std::vector<MetricNote>&) { return std::nullopt; }
std::optional<double> kickLockJaccard (const PlayerMetricsInput&, const std::vector<MetricNote>&) { return std::nullopt; }
std::optional<double> voiceLeadingStep (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> lowIntervalViolations (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> pedalLiftClarity (const PlayerMetricsInput&) { return std::nullopt; }
std::optional<double> fillClearHits (const BandMetricsInput&) { return std::nullopt; }
std::optional<double> lowEndViolations (const BandMetricsInput&) { return std::nullopt; }
} // namespace playerMetrics

MetricPiece metricPieceForPitch (int) { return MetricPiece::perc; }

MetricPlayerType metricPlayerTypeFor (const juce::String&) { return MetricPlayerType::other; }

std::vector<MetricNote> metricNotesFromPlayerEvents (const std::vector<PlayerEvent>&) { return {}; }

std::vector<MetricControl> metricCc64FromPlayerEvents (const std::vector<PlayerEvent>&) { return {}; }

std::vector<MetricNote> metricNotesFromDrumNotes (const std::vector<DrumNote>&) { return {}; }

std::vector<MetricChord> metricChordsFromChordSpans (const std::vector<ChordSpan>&) { return {}; }

void applyBandContextToMetrics (PlayerMetricsInput&, const BandContext&)
{
}

} // namespace kantus
