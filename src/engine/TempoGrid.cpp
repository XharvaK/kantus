#include "engine/TempoGrid.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace kantus::tempoGrid {

namespace {

constexpr double kBeatEpsilon = 1.0e-6;

bool sameBeat(double a, double b) noexcept
{
    return std::abs(a - b) <= kBeatEpsilon;
}

/**
    One time signature region, expressed purely in the beat domain.

    This mirrors tracktion::tempo::Sequence's section maths without going through
    seconds, so a bar line never drifts because of floating point time rounding.
    firstBarNumber is the 1-based number of the first bar line at or after startBeat
    and firstBarBeat is that bar line. A meter change in the middle of a bar leaves
    the running bar to finish on the previous grid, exactly like the engine plays it.
*/
struct Segment {
    double startBeat = 0.0;
    int numerator = 4;
    int denominator = 4;
    int firstBarNumber = 1;
    double firstBarBeat = 0.0;
};

std::vector<Segment> buildSegments(const te::TempoSequence& sequence)
{
    std::vector<Segment> segments;
    const int count = sequence.getNumTimeSigs();

    for (int i = 0; i < count; ++i) {
        auto* sig = sequence.getTimeSig(i);
        if (sig == nullptr)
            continue;

        Segment segment;
        segment.startBeat = std::max(0.0, sig->getStartBeat().inBeats());
        segment.numerator = std::max(1, sig->numerator.get());
        segment.denominator = std::max(1, sig->denominator.get());

        if (segments.empty()) {
            segment.firstBarNumber = 1;
            segment.firstBarBeat = segment.startBeat;
        } else {
            const auto& previous = segments.back();
            const double previousBarLength = static_cast<double>(previous.numerator);
            const double delta = segment.startBeat - previous.firstBarBeat;

            int barsSince = 0;
            if (delta > 0.0)
                barsSince = static_cast<int>(std::ceil(delta / previousBarLength - 1.0e-5));
            barsSince = std::max(0, barsSince);

            segment.firstBarNumber = previous.firstBarNumber + barsSince;
            segment.firstBarBeat = previous.firstBarBeat + static_cast<double>(barsSince) * previousBarLength;
        }

        segments.push_back(segment);
    }

    if (segments.empty()) {
        Segment fallback;
        fallback.firstBarNumber = 1;
        fallback.firstBarBeat = 0.0;
        segments.push_back(fallback);
    }

    return segments;
}

/** Returns the last segment whose start beat is at or before the beat. */
int findSegmentForBeat(const std::vector<Segment>& segments, double beat) noexcept
{
    int index = 0;
    for (int i = 0; i < static_cast<int>(segments.size()); ++i)
        if (segments[static_cast<std::size_t>(i)].startBeat <= beat + kBeatEpsilon)
            index = i;
    return index;
}

struct BarPosition {
    double startBeat = 0.0;
    int barNumber = 1;
    int numerator = 4;
    int denominator = 4;
};

BarPosition barPositionForBeat(const std::vector<Segment>& segments, double beat)
{
    BarPosition result;
    const double clamped = std::max(0.0, beat);
    int index = findSegmentForBeat(segments, clamped);

    // The beat may sit in the tail of the previous segment's last bar when a
    // meter change happened inside that bar.
    if (clamped < segments[static_cast<std::size_t>(index)].firstBarBeat && index > 0)
        --index;

    const auto& segment = segments[static_cast<std::size_t>(index)];
    const double length = static_cast<double>(segment.numerator);
    const double barsIn = std::floor((clamped - segment.firstBarBeat) / length + kBeatEpsilon);
    const double barOffset = std::max(0.0, barsIn);

    result.startBeat = segment.firstBarBeat + barOffset * length;
    result.barNumber = segment.firstBarNumber + static_cast<int>(std::lround(barOffset));
    result.numerator = segment.numerator;
    result.denominator = segment.denominator;
    return result;
}

} // namespace

double barStartBeatForBeat(const te::TempoSequence& sequence, double beat)
{
    const auto segments = buildSegments(sequence);
    return barPositionForBeat(segments, beat).startBeat;
}

int barNumberForBeat(const te::TempoSequence& sequence, double beat)
{
    const auto segments = buildSegments(sequence);
    return std::max(1, barPositionForBeat(segments, beat).barNumber);
}

double beatForBarNumber(const te::TempoSequence& sequence, int barNumber)
{
    const int target = std::max(1, barNumber);
    const auto segments = buildSegments(sequence);

    for (std::size_t i = 0; i < segments.size(); ++i) {
        const auto& segment = segments[i];
        const int nextFirstBar = (i + 1 < segments.size())
                                     ? segments[i + 1].firstBarNumber
                                     : std::numeric_limits<int>::max();

        if (target >= segment.firstBarNumber && target < nextFirstBar)
            return segment.firstBarBeat + static_cast<double>(target - segment.firstBarNumber)
                                             * static_cast<double>(segment.numerator);
    }

    const auto& last = segments.back();
    return last.firstBarBeat + static_cast<double>(target - last.firstBarNumber)
                                   * static_cast<double>(last.numerator);
}

std::vector<BarInfo> buildBars(const te::TempoSequence& sequence, double fromBeat, double toBeat, int maxBars)
{
    std::vector<BarInfo> bars;
    if (!(toBeat > fromBeat) || maxBars <= 0)
        return bars;

    const auto segments = buildSegments(sequence);
    const auto start = barPositionForBeat(segments, fromBeat);

    // Signature starts, used to flag a bar whose meter changes inside it.
    std::vector<double> signatureBeats;
    signatureBeats.reserve(segments.size());
    for (const auto& segment : segments)
        signatureBeats.push_back(segment.startBeat);

    BarInfo current;
    current.startBeat = start.startBeat;
    current.barNumber = start.barNumber;
    current.numerator = start.numerator;
    current.denominator = start.denominator;
    current.endBeat = current.startBeat + static_cast<double>(current.numerator);

    bars.reserve(static_cast<std::size_t>(std::min(maxBars, 256)));

    while (static_cast<int>(bars.size()) < maxBars && current.startBeat < toBeat) {
        BarInfo bar = current;
        bar.truncated = false;
        for (double signatureBeat : signatureBeats)
            if (signatureBeat > bar.startBeat + kBeatEpsilon && signatureBeat < bar.endBeat - kBeatEpsilon)
                bar.truncated = true;

        bars.push_back(bar);

        const double nextStart = bar.endBeat;
        if (!(nextStart > bar.startBeat))
            break;

        const auto nextPosition = barPositionForBeat(segments, nextStart + kBeatEpsilon * 0.5);
        current.startBeat = nextPosition.startBeat;
        current.barNumber = nextPosition.barNumber;
        current.numerator = nextPosition.numerator;
        current.denominator = nextPosition.denominator;
        current.endBeat = current.startBeat + static_cast<double>(current.numerator);
    }

    return bars;
}

std::vector<BarSpan> shadedBarSpans(const te::TempoSequence& sequence, double fromBeat, double toBeat, int maxBars)
{
    std::vector<BarSpan> spans;
    for (const auto& bar : buildBars(sequence, fromBeat, toBeat, maxBars)) {
        if ((bar.barNumber % 2) == 0)
            spans.push_back({ bar.startBeat, bar.endBeat, bar.barNumber });
    }
    return spans;
}

double snapToBar(const te::TempoSequence& sequence, double beat)
{
    const double clamped = std::max(0.0, beat);
    const auto segments = buildSegments(sequence);
    const auto position = barPositionForBeat(segments, clamped);

    const double start = position.startBeat;
    const double end = start + static_cast<double>(position.numerator);

    if (!(end > start))
        return start;

    return (clamped - start) <= (end - clamped) ? start : end;
}

double snapToDivision(double beat, double divisionBeats)
{
    const double clamped = std::max(0.0, beat);
    if (divisionBeats <= kBeatEpsilon)
        return clamped;

    return std::max(0.0, std::round(clamped / divisionBeats) * divisionBeats);
}

std::vector<GridTick> buildTicks(const te::TempoSequence& sequence,
                                 double fromBeat,
                                 double toBeat,
                                 double divisionBeats,
                                 int maxTicks)
{
    std::vector<GridTick> ticks;
    if (!(toBeat > fromBeat) || maxTicks <= 0)
        return ticks;

    const double division = divisionBeats > kBeatEpsilon ? divisionBeats : 1.0;
    const auto bars = buildBars(sequence, fromBeat, toBeat, std::max(1, maxTicks / 2));

    auto addTick = [&](const GridTick& tick) {
        if (tick.beat < fromBeat - kBeatEpsilon || tick.beat >= toBeat - kBeatEpsilon)
            return;
        ticks.push_back(tick);
    };

    for (const auto& bar : bars) {
        const int wholeBeats = std::max(1, static_cast<int>(std::lround(bar.endBeat - bar.startBeat)));
        const double barLength = bar.endBeat - bar.startBeat;

        if (division >= 0.999) {
            const int step = std::max(1, static_cast<int>(std::lround(division)));
            for (int i = 0; i < wholeBeats; i += step) {
                GridTick tick;
                tick.beat = bar.startBeat + static_cast<double>(i);
                tick.isBarStart = (i == 0);
                tick.barNumber = bar.barNumber;
                tick.beatInBar = i + 1;
                addTick(tick);
                if (static_cast<int>(ticks.size()) >= maxTicks)
                    return ticks;
            }
        } else {
            for (double offset = 0.0; offset < barLength - kBeatEpsilon; offset += division) {
                GridTick tick;
                tick.beat = bar.startBeat + offset;
                tick.isBarStart = sameBeat(offset, 0.0);
                tick.barNumber = bar.barNumber;
                tick.beatInBar = static_cast<int>(std::floor(offset)) + 1;
                addTick(tick);
                if (static_cast<int>(ticks.size()) >= maxTicks)
                    return ticks;
            }
        }
    }

    return ticks;
}

/** At most two decimals, and none when it's whole. */
static juce::String shortNumber(double value)
{
    auto text = juce::String(value, 2);
    return text.trimCharactersAtEnd("0").trimCharactersAtEnd(".");
}

juce::String describeLength(double beats)
{
    const auto number = shortNumber(beats);
    return number + (number == "1" ? " beat" : " beats");
}

juce::String describeBeat(const te::TempoSequence& sequence, double beat)
{
    const double within = std::max(0.0, beat - barStartBeatForBeat(sequence, beat));
    const auto bar = "Bar " + juce::String(barNumberForBeat(sequence, beat));
    return within < 0.005 ? bar : bar + ", beat " + shortNumber(within + 1.0);
}

juce::String formatBarsBeatsTicks(const te::TempoSequence& sequence, double beat)
{
    const double clamped = std::max(0.0, beat);
    const auto segments = buildSegments(sequence);
    const auto position = barPositionForBeat(segments, clamped);

    const double within = std::max(0.0, clamped - position.startBeat + kBeatEpsilon * 0.5);
    const int wholeBeats = static_cast<int>(std::floor(within));
    const double fractional = within - static_cast<double>(wholeBeats);

    const int bar = std::max(1, position.barNumber);
    const int beatInBar = wholeBeats + 1;
    const int division = std::clamp(static_cast<int>(fractional * 4.0) + 1, 1, 4);
    const double divisionFraction = (fractional * 4.0) - static_cast<double>(division - 1);
    const int tick = std::clamp(static_cast<int>(divisionFraction * 240.0) + 1, 1, 240);

    return juce::String::formatted("%03d %d %d %03d", bar, beatInBar, division, tick);
}

} // namespace kantus::tempoGrid
