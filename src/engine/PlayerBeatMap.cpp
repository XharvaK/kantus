#include "engine/PlayerBeatMap.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus::playerbeats {

namespace {

/** One time signature span of the edit. Quarter beats at the span start are summed from the
    signatures before it, so mixed meters add up exactly. */
struct Segment {
    double startEngine = 0.0;
    double startQuarter = 0.0;
    int denominator = 4;
};

/** Every time signature in order, one segment each. A signature at the same beat as an earlier
    one replaces it, as the engine does. The first segment starts at beat 0 or earlier. */
std::vector<Segment> segmentsOf (const te::TempoSequence& sequence)
{
    std::vector<Segment> segments;
    const int count = sequence.getNumTimeSigs();

    for (int i = 0; i < count; ++i) {
        const auto* signature = sequence.getTimeSig (i);

        if (signature == nullptr)
            continue;

        Segment segment;
        segment.startEngine = signature->getStartBeat().inBeats();
        segment.denominator = juce::jmax (1, static_cast<int> (signature->denominator.get()));

        if (! segments.empty() && std::abs (segments.back().startEngine - segment.startEngine) < 1.0e-9)
            segments.back() = segment;
        else
            segments.push_back (segment);
    }

    if (segments.empty())
        segments.push_back (Segment {});

    if (segments.front().startEngine > 0.0) {
        Segment origin;
        origin.denominator = segments.front().denominator;
        segments.insert (segments.begin(), origin);
    }

    for (std::size_t i = 1; i < segments.size(); ++i) {
        const auto& previous = segments[i - 1];
        const double engineSpan = segments[i].startEngine - previous.startEngine;
        segments[i].startQuarter = previous.startQuarter + engineSpan * 4.0 / static_cast<double> (previous.denominator);
    }

    return segments;
}

/** True when every time signature has a denominator of 4, so an engine beat is a quarter. */
bool everyMeterIsQuarter (const te::TempoSequence& sequence)
{
    const int count = sequence.getNumTimeSigs();

    for (int i = 0; i < count; ++i)
        if (const auto* signature = sequence.getTimeSig (i))
            if (signature->denominator.get() != 4)
                return false;

    return true;
}

/** The last segment whose start, in the given units, is at or before the value. */
template <typename Start>
std::size_t segmentIndexAt (const std::vector<Segment>& segments, double value, Start start)
{
    std::size_t index = 0;

    for (std::size_t i = 0; i < segments.size(); ++i)
        if (start (segments[i]) <= value + 1.0e-12)
            index = i;

    return index;
}

} // namespace

double engineToQuarter (const te::TempoSequence& sequence, double engineBeat)
{
    if (! std::isfinite (engineBeat) || everyMeterIsQuarter (sequence))
        return engineBeat;

    const auto segments = segmentsOf (sequence);
    const auto& segment = segments[segmentIndexAt (segments, engineBeat,
                                                   [] (const Segment& s) { return s.startEngine; })];
    return segment.startQuarter + (engineBeat - segment.startEngine) * 4.0 / static_cast<double> (segment.denominator);
}

double quarterToEngine (const te::TempoSequence& sequence, double quarterBeat)
{
    if (! std::isfinite (quarterBeat) || everyMeterIsQuarter (sequence))
        return quarterBeat;

    const auto segments = segmentsOf (sequence);
    const auto& segment = segments[segmentIndexAt (segments, quarterBeat,
                                                   [] (const Segment& s) { return s.startQuarter; })];
    return segment.startEngine + (quarterBeat - segment.startQuarter) * static_cast<double> (segment.denominator) / 4.0;
}

double engineSpanToQuarters (const te::TempoSequence& sequence, double engineStart, double engineLength)
{
    if (everyMeterIsQuarter (sequence))
        return engineLength;

    return engineToQuarter (sequence, engineStart + engineLength) - engineToQuarter (sequence, engineStart);
}

double quarterSpanToEngine (const te::TempoSequence& sequence, double quarterStart, double quarterLength)
{
    if (everyMeterIsQuarter (sequence))
        return quarterLength;

    return quarterToEngine (sequence, quarterStart + quarterLength) - quarterToEngine (sequence, quarterStart);
}

} // namespace kantus::playerbeats
