#include "engine/SmartTempo.h"

#include "engine/AudioAnalysis.h"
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

struct AnchorCandidate {
    double first = 0.0;
    Fit fit;
};

Fit fitPeriodFromAnchor(const std::vector<double>& onsets, double first, double candidate)
{
    Fit fit;

    if (onsets.size() < 2 || candidate <= 0.0)
        return fit;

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

Fit fitPeriod(const std::vector<double>& onsets, double candidate)
{
    Fit best;
    best.score = -1.0;

    if (onsets.empty())
        return best;

    const std::size_t anchorLimit = std::min<std::size_t>(3, onsets.size());

    for (std::size_t a = 0; a < anchorLimit; ++a) {
        const auto f = fitPeriodFromAnchor(onsets, onsets[a], candidate);
        if (f.matched > best.matched || (f.matched == best.matched && f.score > best.score))
            best = f;
    }

    return best;
}

} // namespace

std::optional<SmartTempo::Analysis> SmartTempo::analyseOnsets(
    const std::vector<double>& onsetSeconds, int beatsPerBar,
    const std::vector<double>* strengths)
{
    struct OnsetSample {
        double time = 0.0;
        double strength = 1.0;
    };

    std::vector<OnsetSample> rawSamples;
    rawSamples.reserve(onsetSeconds.size());

    for (std::size_t i = 0; i < onsetSeconds.size(); ++i) {
        const double onset = onsetSeconds[i];
        if (std::isfinite(onset) && onset >= 0.0) {
            const double strength = strengths != nullptr && i < strengths->size() && std::isfinite((*strengths)[i])
                                        ? juce::jmax(0.0, (*strengths)[i])
                                        : 1.0;
            rawSamples.push_back({ onset, strength });
        }
    }

    std::sort(rawSamples.begin(), rawSamples.end(),
              [](const OnsetSample& a, const OnsetSample& b) { return a.time < b.time; });

    std::vector<double> onsets;
    std::vector<double> alignedStrengths;
    onsets.reserve(rawSamples.size());
    alignedStrengths.reserve(rawSamples.size());

    for (const auto& sample : rawSamples) {
        if (onsets.empty() || sample.time - onsets.back() >= kMinOnsetGapSeconds) {
            onsets.push_back(sample.time);
            alignedStrengths.push_back(sample.strength);
        } else {
            alignedStrengths.back() = juce::jmax(alignedStrengths.back(), sample.strength);
        }
    }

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

    std::vector<double> candidates { median, median * 0.5, median * 2.0, median * 4.0, median * 2.0 / 3.0,
                                     mean, mean * 0.5, mean * 2.0, mean * 4.0 };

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
        beatStrengths[static_cast<std::size_t>(beatClass)] += alignedStrengths[i];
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
    const auto pos = clip.getPosition();
    const double offsetSec = juce::jmax(0.0, pos.getOffset().inSeconds());
    const double lengthSec = juce::jmax(0.0, pos.getLength().inSeconds());
    const double speed = juce::jmax(0.05, clip.getSpeedRatio());
    const bool needsTimelineRender = clip.isLooping()
                                     || clip.getAutoTempo()
                                     || clip.getActualTimeStretchMode() != te::TimeStretcher::disabled;

    std::vector<FlexController::Transient> transients;

    if (needsTimelineRender) {
        // Wrapped, stretched and looped clips do not map linearly from the source file.
        // Analyse the timeline audio the clip actually plays instead.
        auto original = clip.getOriginalFile();
        auto current = clip.getAudioFile().getFile();
        auto* track = clip.getTrack();

        if ((! original.existsAsFile() && ! current.existsAsFile())
            || track == nullptr || lengthSec <= 1.0e-6)
            return std::nullopt;

        const auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile("kantus-smarttempo-"
                                                + juce::String::toHexString(juce::Time::currentTimeMillis())
                                                + "-" + juce::String(juce::Random::getSystemRandom().nextInt(100000))
                                                + ".wav");
        struct TempFileCleanup {
            juce::File file;
            ~TempFileCleanup() { file.deleteFile(); }
        } cleanup { tempFile };

        juce::Array<te::Track*> tracks;
        tracks.add(track);

        if (! analysis::renderRangeToWav(clip.edit, tracks, false,
                                         te::TimeRange(pos.getStart(), pos.getEnd()), tempFile))
            return std::nullopt;

        transients = FlexController::detectTransientsInFile(tempFile, 9.0, 0.05);
    } else {
        // Offline file read on the calling background or message thread, sliced to clip offset
        // and source span, then converted from source seconds to timeline seconds by speed.
        transients = FlexController::detectTransients(clip, 9.0, 0.05);

        if (offsetSec > 1.0e-6 || lengthSec > 1.0e-6 || std::abs(speed - 1.0) > 1.0e-6) {
            std::vector<FlexController::Transient> clipped;
            clipped.reserve(transients.size());
            const double sourceEnd = lengthSec > 1.0e-6 ? offsetSec + lengthSec * speed : 1.0e9;

            for (auto t : transients) {
                if (t.seconds >= offsetSec - 1.0e-4 && t.seconds <= sourceEnd + 1.0e-4) {
                    t.seconds = juce::jmax(0.0, (t.seconds - offsetSec) / speed);
                    clipped.push_back(t);
                }
            }
            transients = std::move(clipped);
        }
    }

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

    undo::beginTransaction(clip.edit, "Fit Region to Tempo");
    clip.getLoopInfo().setBpm(analysis.bpm, clip.getWaveInfo());
    clip.setAutoTempo(true);

    if (analysis.firstDownbeatSeconds > 1.0e-4) {
        const auto pos = clip.getPosition();
        const double currentStart = pos.getStart().inSeconds();
        const double newStart = currentStart - analysis.firstDownbeatSeconds;

        if (newStart >= 0.0) {
            clip.setStart(te::TimePosition::fromSeconds(newStart), true, true);
        } else {
            const double advanceOffset = -newStart;
            if (currentStart > 1.0e-4)
                clip.setStart(te::TimePosition::fromSeconds(0.0), true, true);
            clip.setOffset(pos.getOffset() + te::TimeDuration::fromSeconds(advanceOffset));
        }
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
