#include "ui/FrameProbe.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

double nearestRankPercentile(const std::vector<double>& sorted, double percentile)
{
    if (sorted.empty())
        return 0.0;

    const auto count = static_cast<double>(sorted.size());
    const double rank = std::ceil(percentile / 100.0 * count);
    const double clamped = std::clamp(rank, 1.0, count);
    return sorted[static_cast<std::size_t>(clamped) - 1];
}

} // namespace

FrameProbe::FrameProbe()
{
    paintMsSamples.reserve(kMaxStoredFrames);
    paintStartMsSamples.reserve(kMaxStoredFrames);
}

FrameProbe& FrameProbe::get()
{
    static FrameProbe instance;
    return instance;
}

void FrameProbe::start(juce::String phaseName)
{
    currentName = std::move(phaseName);
    phaseStartTicks = juce::Time::getHighResolutionTicks();
    const auto ticksPerSecond = juce::Time::getHighResolutionTicksPerSecond();
    msPerTick = ticksPerSecond > 0 ? 1000.0 / static_cast<double>(ticksPerSecond) : 0.0;
    paintStartTicks = phaseStartTicks;
    frameCount = 0;
    paintStartStored = false;
    paintMsSamples.clear();
    paintStartMsSamples.clear();
    recording = true;
}

void FrameProbe::stop()
{
    if (! recording)
        return;

    recording = false;
    auto stats = summarise(paintMsSamples, paintStartMsSamples, currentName);
    stats.frames = frameCount;
    phases.push_back(std::move(stats));
}

void FrameProbe::beginPaint() noexcept
{
    if (! recording)
        return;

    paintStartTicks = juce::Time::getHighResolutionTicks();
    paintStartStored = paintStartMsSamples.size() < kMaxStoredFrames;
    if (paintStartStored)
        paintStartMsSamples.push_back(static_cast<double>(paintStartTicks - phaseStartTicks) * msPerTick);
}

void FrameProbe::endPaint() noexcept
{
    if (! recording)
        return;

    const auto nowTicks = juce::Time::getHighResolutionTicks();
    ++frameCount;
    if (paintStartStored && paintMsSamples.size() < paintStartMsSamples.size())
        paintMsSamples.push_back(static_cast<double>(nowTicks - paintStartTicks) * msPerTick);
}

FrameProbe::PhaseStats FrameProbe::summarise(const std::vector<double>& paintMs,
                                             const std::vector<double>& startMs,
                                             const juce::String& name)
{
    PhaseStats stats;
    stats.name = name;
    stats.frames = static_cast<int>(paintMs.size());

    auto sortedPaint = paintMs;
    std::sort(sortedPaint.begin(), sortedPaint.end());
    stats.paintMsP50 = nearestRankPercentile(sortedPaint, 50.0);
    stats.paintMsP95 = nearestRankPercentile(sortedPaint, 95.0);
    stats.paintMsP99 = nearestRankPercentile(sortedPaint, 99.0);
    stats.paintMsMax = sortedPaint.empty() ? 0.0 : sortedPaint.back();
    for (double ms : paintMs) {
        if (ms > 8.0)
            ++stats.slowFrames;
    }

    std::vector<double> intervals;
    if (startMs.size() > 1) {
        intervals.reserve(startMs.size() - 1);
        for (std::size_t i = 1; i < startMs.size(); ++i)
            intervals.push_back(startMs[i] - startMs[i - 1]);
    }

    if (startMs.size() > 1) {
        const double spanSeconds = std::max(0.0, startMs.back() - startMs.front()) / 1000.0;
        stats.seconds = spanSeconds;
        if (spanSeconds > 0.0)
            stats.fps = static_cast<double>(startMs.size() - 1) / spanSeconds;
    }

    auto sortedIntervals = intervals;
    std::sort(sortedIntervals.begin(), sortedIntervals.end());
    stats.intervalMsP50 = nearestRankPercentile(sortedIntervals, 50.0);
    stats.intervalMsP95 = nearestRankPercentile(sortedIntervals, 95.0);
    stats.intervalMsMax = sortedIntervals.empty() ? 0.0 : sortedIntervals.back();
    for (double interval : intervals) {
        if (interval > 33.4)
            ++stats.droppedIntervals;
    }

    return stats;
}

juce::var FrameProbe::toJson(const std::vector<PhaseStats>& phaseList, const juce::var& extraInfo)
{
    auto* root = new juce::DynamicObject();

    if (extraInfo.isObject()) {
        if (auto* extra = extraInfo.getDynamicObject()) {
            for (const auto& property : extra->getProperties())
                root->setProperty(property.name, property.value);
        }
    }

    juce::Array<juce::var> phaseArray;
    for (const auto& phase : phaseList) {
        auto* object = new juce::DynamicObject();
        object->setProperty("name", phase.name);
        object->setProperty("frames", phase.frames);
        object->setProperty("seconds", phase.seconds);
        object->setProperty("fps", phase.fps);

        auto* paint = new juce::DynamicObject();
        paint->setProperty("p50", phase.paintMsP50);
        paint->setProperty("p95", phase.paintMsP95);
        paint->setProperty("p99", phase.paintMsP99);
        paint->setProperty("max", phase.paintMsMax);
        object->setProperty("paintMs", juce::var(paint));

        auto* interval = new juce::DynamicObject();
        interval->setProperty("p50", phase.intervalMsP50);
        interval->setProperty("p95", phase.intervalMsP95);
        interval->setProperty("max", phase.intervalMsMax);
        object->setProperty("intervalMs", juce::var(interval));

        object->setProperty("slowFrames", phase.slowFrames);
        object->setProperty("droppedIntervals", phase.droppedIntervals);
        phaseArray.add(juce::var(object));
    }

    root->setProperty("phases", phaseArray);
    return juce::var(root);
}

} // namespace kantus
