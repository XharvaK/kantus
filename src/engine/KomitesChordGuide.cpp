#include "engine/KomitesChordGuide.h"

#include "engine/ChordController.h"
#include "engine/ComposeEngine.h"

#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus::komites {

namespace {

namespace te = tracktion;

// UNVERIFIED tuning
constexpr float kGuideRms = 0.0794f; // -22 dBFS
constexpr double kToneMeanSquare = (1.0 + 0.0625) / 2.0;

constexpr float kGuideToneWeight (int index) noexcept
{
    return index == 0 ? 0.8f : 1.0f; // index 0 is the bass tone
}

float midiToHz (int note) noexcept
{
    return (float) (440.0 * std::pow (2.0, (double) (note - 69) / 12.0));
}

int positiveMod (int value, int modulus) noexcept
{
    const int result = value % modulus;
    return result < 0 ? result + modulus : result;
}

} // namespace

ChordGuideTimeline buildChordGuideTimeline (const te::Edit& edit, double deviceRate)
{
    std::vector<GuideChordSpan> spans;

    for (const auto& info : ChordController::getChords (edit))
    {
        const auto startSeconds = edit.tempoSequence.toTime (
            te::BeatPosition::fromBeats (info.startBeat)).inSeconds();
        const auto endSeconds = edit.tempoSequence.toTime (
            te::BeatPosition::fromBeats (info.startBeat + info.lengthBeats)).inSeconds();
        spans.push_back ({ (std::int64_t) std::llround (startSeconds * deviceRate),
                           (std::int64_t) std::llround (endSeconds * deviceRate), info.name });
    }

    auto timeline = buildChordGuideTimeline (spans, deviceRate);
    const auto& transport = edit.getTransport();
    timeline.looping = transport.looping.get();
    const auto loopRange = transport.getLoopRange();
    timeline.loopStart = (std::int64_t) std::llround (loopRange.getStart().inSeconds() * deviceRate);
    timeline.loopEnd = (std::int64_t) std::llround (loopRange.getEnd().inSeconds() * deviceRate);
    return timeline;
}

ChordGuideTimeline buildChordGuideTimeline (const std::vector<GuideChordSpan>& spans, double deviceRate)
{
    ChordGuideTimeline timeline;
    timeline.sampleRate = deviceRate;

    struct Pending
    {
        std::int64_t start = 0;
        std::int64_t end = 0;
        ComposeEngine::Chord chord;
    };

    std::vector<Pending> pending;

    for (const auto& span : spans)
    {
        const auto parsed = ComposeEngine::parseChordSymbol (span.name);

        if (! parsed.has_value() || parsed->noChord || parsed->intervals.empty() || span.end <= span.start)
            continue;

        pending.push_back (Pending { span.start, span.end, *parsed });
    }

    std::sort (pending.begin(), pending.end(),
               [] (const Pending& a, const Pending& b) { return a.start < b.start; });

    for (std::size_t i = 0; i + 1 < pending.size(); ++i)
        if (pending[i].end > pending[i + 1].start)
            pending[i].end = pending[i + 1].start;

    std::vector<int> previousUpper;

    for (const auto& item : pending)
    {
        if (timeline.count >= ChordGuideTimeline::kMaxSegments)
            break;

        if (item.end <= item.start)
            continue;

        auto upperChord = item.chord;
        upperChord.bassPc = -1; // the bass tone is added separately below
        auto upper = ComposeEngine::voiceChord (upperChord, previousUpper, 55, 72);

        if ((int) upper.size() > 5)
            upper.resize (5);

        if (upper.empty())
            continue;

        previousUpper = upper;

        const int bassPc = item.chord.bassPc >= 0 ? item.chord.bassPc : item.chord.rootPc;
        const int bassNote = 40 + positiveMod (bassPc - 40, 12);

        ChordGuideTimeline::Segment& segment = timeline.segments[(std::size_t) timeline.count];
        segment.start = item.start;
        segment.end = item.end;
        segment.numTones = 0;
        segment.hz[(std::size_t) segment.numTones++] = midiToHz (bassNote);

        for (const int note : upper)
            segment.hz[(std::size_t) segment.numTones++] = midiToHz (note);

        double sumSquares = 0.0;

        for (int i = 0; i < segment.numTones; ++i)
        {
            const double weight = (double) kGuideToneWeight (i);
            sumSquares += weight * weight;
        }

        segment.amp = (float) ((double) kGuideRms / std::sqrt (kToneMeanSquare * sumSquares));
        ++timeline.count;
    }

    return timeline;
}

namespace {

int firstCandidateSegment (const ChordGuideTimeline& timeline, double g, double half) noexcept
{
    int low = 0;
    int high = timeline.count;

    while (low < high)
    {
        const int mid = low + (high - low) / 2;

        if ((double) timeline.segments[(std::size_t) mid].end + half <= g)
            low = mid + 1;
        else
            high = mid;
    }

    return low;
}

} // namespace

void renderChordGuide (const ChordGuideTimeline& timeline, std::int64_t timelineStart, int numSamples,
                       std::int64_t leadSamples, float gain, float* left, float* right) noexcept
{
    if (numSamples <= 0 || left == nullptr || right == nullptr || timeline.count <= 0
        || timeline.sampleRate <= 0.0 || gain == 0.0f)
        return;

    const double sampleRate = timeline.sampleRate;
    const double frameSamples = std::max (1.0, std::round (0.040 * sampleRate));
    const double half = 0.5 * frameSamples;
    constexpr double twoPi = 6.28318530717958647692;

    int index = 0;
    bool needSearch = true;

    for (int i = 0; i < numSamples; ++i)
    {
        const std::int64_t t = timelineStart + (std::int64_t) i;
        double g = (double) t + (double) leadSamples;
        bool wrapped = false;

        if (timeline.looping && timeline.loopEnd > timeline.loopStart && t < timeline.loopEnd
            && g >= (double) timeline.loopEnd)
        {
            g = (double) timeline.loopStart + (g - (double) timeline.loopEnd);
            wrapped = true;
        }

        if (needSearch || wrapped)
        {
            index = firstCandidateSegment (timeline, g, half);
            needSearch = false;
        }
        else
        {
            while (index < timeline.count
                   && g >= (double) timeline.segments[(std::size_t) index].end + half)
                ++index;
        }

        if (index >= timeline.count)
            continue;

        double s = 0.0;

        for (int j = index; j < timeline.count; ++j)
        {
            const auto& segment = timeline.segments[(std::size_t) j];

            if (g < (double) segment.start - half)
                break;

            if (g <= (double) segment.start - half || g >= (double) segment.end + half)
                continue;

            double weight = 1.0;

            if (g < (double) segment.start + half)
                weight *= std::clamp ((g - ((double) segment.start - half)) / frameSamples, 0.0, 1.0);

            if (g > (double) segment.end - half)
                weight *= std::clamp ((((double) segment.end + half) - g) / frameSamples, 0.0, 1.0);

            if (weight <= 0.0)
                continue;

            double toneSum = 0.0;

            for (int k = 0; k < segment.numTones; ++k)
            {
                const double hz = (double) segment.hz[(std::size_t) k];
                double phase = hz * g / sampleRate;
                phase -= std::floor (phase);
                double twice = phase * 2.0;
                twice -= std::floor (twice);
                const double tone = std::sin (twoPi * phase) + 0.25 * std::sin (twoPi * twice);
                toneSum += (double) kGuideToneWeight (k) * tone;
            }

            s += (double) segment.amp * weight * toneSum;
        }

        if (s != 0.0)
        {
            const float out = (float) (s * (double) gain);
            left[i] += out;
            right[i] += out;
        }
    }
}

} // namespace kantus::komites
