#include "engine/SmartTempo.h"

#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace kantus {

namespace {

constexpr double kMinOnsetGapSeconds = 0.08;
constexpr double kMinBpm = 50.0;
constexpr double kMaxBpm = 220.0;
constexpr double kPreferenceBpm = 120.0;

struct Fit {
    double period = 0.0;
    double bpm = 0.0;
    double rmsSeconds = 0.0;
    int matched = 0;
    double score = 0.0;
};

Fit fitPeriod(const std::vector<double>& onsets, double candidate)
{
    Fit fit;

    if (onsets.size() < 2 || candidate <= 0.0)
        return fit;

    const double first = onsets.front();
    double period = candidate;

    for (int iteration = 0; iteration < 8; ++iteration) {
        double numerator = 0.0;
        double denominator = 0.0;

        for (const double onset : onsets) {
            const double k = std::round((onset - first) / period);

            if (k < 1.0)
                continue;

            if (std::abs(onset - (first + k * period)) > period * 0.3)
                continue;

            numerator += k * (onset - first);
            denominator += k * k;
        }

        if (denominator <= 0.0)
            break;

        const double next = numerator / denominator;

        if (! std::isfinite(next) || next <= 0.0)
            break;

        if (std::abs(next - period) < 1.0e-7) {
            period = next;
            break;
        }

        period = next;
    }

    const double tolerance = std::max(0.02, period * 0.08);
    double squared = 0.0;
    int matched = 0;

    for (const double onset : onsets) {
        const double k = std::round((onset - first) / period);
        const double residual = onset - (first + k * period);

        if (std::abs(residual) <= tolerance) {
            ++matched;
            squared += residual * residual;
        }
    }

    fit.period = period;
    fit.bpm = period > 0.0 ? 60.0 / period : 0.0;
    fit.matched = matched;
    fit.rmsSeconds = matched > 0 ? std::sqrt(squared / static_cast<double>(matched)) : 1.0e9;
    fit.score = static_cast<double>(matched) / static_cast<double>(onsets.size());
    fit.score *= 1.0 - std::min(0.5, fit.rmsSeconds / std::max(1.0e-6, period * 0.15));
    return fit;
}

} // namespace

std::optional<SmartTempo::Analysis> SmartTempo::analyseOnsets(
    const std::vector<double>& onsetSeconds, int beatsPerBar,
    const std::vector<double>* strengths)
{
    std::vector<double> onsets;

    for (const double onset : onsetSeconds)
        if (std::isfinite(onset) && onset >= 0.0)
            onsets.push_back(onset);

    std::sort(onsets.begin(), onsets.end());
    std::vector<double> uniqueOnsets;

    for (const double onset : onsets)
        if (uniqueOnsets.empty()
            || onset - uniqueOnsets.back() >= kMinOnsetGapSeconds)
            uniqueOnsets.push_back(onset);

    onsets = std::move(uniqueOnsets);

    if (onsets.size() < 4)
        return std::nullopt;

    std::vector<double> intervals;

    for (std::size_t i = 1; i < onsets.size(); ++i) {
        const double delta = onsets[i] - onsets[i - 1];

        if (delta >= kMinOnsetGapSeconds)
            intervals.push_back(delta);
    }

    if (intervals.empty())
        return std::nullopt;

    std::sort(intervals.begin(), intervals.end());
    const double median = intervals[intervals.size() / 2];
    const double mean = std::accumulate(intervals.begin(), intervals.end(), 0.0)
                        / static_cast<double>(intervals.size());

    std::vector<double> candidates { median, median * 0.5, median * 2.0, median * 2.0 / 3.0,
                                     mean, mean * 0.5, mean * 2.0 };

    Fit best;
    best.score = -1.0;

    for (const double candidate : candidates) {
        if (! std::isfinite(candidate) || candidate <= 0.0)
            continue;

        const auto fit = fitPeriod(onsets, candidate);

        if (fit.matched < 3 || fit.bpm < kMinBpm || fit.bpm > kMaxBpm)
            continue;

        const bool better = fit.score > best.score + 1.0e-6
                            || (std::abs(fit.score - best.score) <= 1.0e-6
                                && std::abs(fit.bpm - kPreferenceBpm)
                                       < std::abs(best.bpm - kPreferenceBpm));

        if (better)
            best = fit;
    }

    if (best.matched < 3)
        return std::nullopt;

    Analysis analysis;
    analysis.ok = true;
    analysis.bpm = best.bpm;
    analysis.confidence = juce::jlimit(0.0, 1.0, best.score);
    analysis.beatsPerBar = juce::jlimit(2, 12, beatsPerBar);
    analysis.transientCount = static_cast<int>(onsets.size());

    std::vector<double> beatStrengths(static_cast<std::size_t>(analysis.beatsPerBar), 0.0);

    for (std::size_t i = 0; i < onsets.size(); ++i) {
        const double k = std::round((onsets[i] - onsets.front()) / best.period);
        int beatClass = static_cast<int>(static_cast<long long>(k)
                                         % analysis.beatsPerBar);
        beatClass = (beatClass + analysis.beatsPerBar) % analysis.beatsPerBar;
        const double strength = strengths != nullptr && i < strengths->size()
                                    ? (*strengths)[i]
                                    : 1.0;
        beatStrengths[static_cast<std::size_t>(beatClass)] += juce::jmax(0.0, strength);
    }

    int downbeatClass = 0;

    for (int beat = 1; beat < analysis.beatsPerBar; ++beat)
        if (beatStrengths[static_cast<std::size_t>(beat)]
            > beatStrengths[static_cast<std::size_t>(downbeatClass)])
            downbeatClass = beat;

    double downbeat = onsets.front() + static_cast<double>(downbeatClass) * best.period;
    const double barSeconds = best.period * static_cast<double>(analysis.beatsPerBar);

    while (downbeat >= barSeconds && barSeconds > 1.0e-6)
        downbeat -= barSeconds;

    analysis.firstDownbeatSeconds = juce::jmax(0.0, downbeat);
    return analysis;
}

std::optional<SmartTempo::Analysis> SmartTempo::analyseTransients(
    const std::vector<FlexController::Transient>& transients, int beatsPerBar)
{
    std::vector<double> onsets;
    std::vector<double> strengths;
    onsets.reserve(transients.size());
    strengths.reserve(transients.size());

    for (const auto& transient : transients) {
        onsets.push_back(transient.seconds);
        strengths.push_back(transient.strength);
    }

    return analyseOnsets(onsets, beatsPerBar, &strengths);
}

std::optional<SmartTempo::Analysis> SmartTempo::analyseClip(te::WaveAudioClip& clip,
                                                            int beatsPerBar)
{
    // Offline file read on the calling background or message thread.
    const auto transients = FlexController::detectTransients(clip, 9.0, 0.05);

    if (transients.size() < 4)
        return std::nullopt;

    return analyseTransients(transients, beatsPerBar);
}

bool SmartTempo::applyProjectTempo(te::Edit& edit, const Analysis& analysis,
                                   juce::String* error)
{
    if (! analysis.ok || ! std::isfinite(analysis.bpm)
        || analysis.bpm < TempoMapController::kMinBpm
        || analysis.bpm > TempoMapController::kMaxBpm) {
        if (error != nullptr)
            *error = "The tempo analysis has no BPM inside the supported range.";

        return false;
    }

    TempoMapController tempoMap(edit);
    const int index = tempoMap.findTempoIndexAtBeat(0.0);
    const auto result = tempoMap.setTempoAtIndex(index, analysis.bpm);

    if (! result.ok) {
        if (error != nullptr)
            *error = result.message;

        return false;
    }

    return true;
}

bool SmartTempo::conformClip(te::WaveAudioClip& clip, const Analysis& analysis,
                             juce::String* error)
{
    if (! analysis.ok) {
        if (error != nullptr)
            *error = "The tempo analysis is empty.";

        return false;
    }

    undo::beginTransaction(clip.edit, "Conform Clip");
    clip.setAutoTempo(true);

    if (analysis.firstDownbeatSeconds > 1.0e-4) {
        const auto currentStart = clip.getPosition().getStart();
        const double newStart = currentStart.inSeconds() - analysis.firstDownbeatSeconds;
        const auto target = te::TimePosition::fromSeconds(juce::jmax(0.0, newStart));
        clip.setStart(target, true, true);
    }

    return true;
}

juce::var SmartTempo::toVar(const Analysis& analysis)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("ok", analysis.ok);
    object->setProperty("bpm", analysis.bpm);
    object->setProperty("confidence", analysis.confidence);
    object->setProperty("firstDownbeatSeconds", analysis.firstDownbeatSeconds);
    object->setProperty("beatsPerBar", analysis.beatsPerBar);
    object->setProperty("transientCount", analysis.transientCount);
    return juce::var(object);
}

} // namespace kantus
