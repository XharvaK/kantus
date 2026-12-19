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
    const double gainD = (double) gain;
    constexpr double twoPi = 6.28318530717958647692;

    const auto renderContiguousRun = [&] (int runStart, int runEnd, std::int64_t gRunStart) noexcept
    {
        if (runStart >= runEnd)
            return;

        const double g0 = (double) gRunStart;
        const double g1 = (double) (gRunStart + (std::int64_t) (runEnd - runStart - 1));
        const int firstIndex = firstCandidateSegment (timeline, g0, half);

        for (int j = firstIndex; j < timeline.count; ++j)
        {
            const auto& segment = timeline.segments[(std::size_t) j];
            const double segStart = (double) segment.start;
            const double segEnd = (double) segment.end;
            const double winStart = segStart - half;
            const double winEnd = segEnd + half;

            if (g1 <= winStart)
                break;

            if (g0 >= winEnd || segment.numTones <= 0 || segment.amp == 0.0f)
                continue;

            int sBegin = runStart;
            const double relStart = winStart - g0;

            if (relStart >= 0.0)
                sBegin = std::max (sBegin, runStart + (int) std::floor (relStart) + 1);

            int sEnd = runEnd;
            const double relEnd = winEnd - g0;

            if (relEnd < (double) (runEnd - runStart))
                sEnd = std::min (sEnd, runStart + (int) std::ceil (relEnd));

            while (sBegin < sEnd && (double) (gRunStart + (std::int64_t) (sBegin - runStart)) <= winStart)
                ++sBegin;

            while (sEnd > sBegin && (double) (gRunStart + (std::int64_t) (sEnd - 1 - runStart)) >= winEnd)
                --sEnd;

            if (sBegin >= sEnd)
                continue;

            const int numTones = std::min (segment.numTones, ChordGuideTimeline::kMaxTones);
            constexpr int kLutSize = 8192;
            constexpr int kLutMask = kLutSize - 1;
            struct TrigEntry { double s; double c; };
            static const auto kTrigLut = [] {
                std::array<TrigEntry, kLutSize + 1> table {};
                for (int i = 0; i <= kLutSize; ++i)
                {
                    const double angle = twoPi * (double) i / (double) kLutSize;
                    table[(std::size_t) i] = { std::sin (angle), std::cos (angle) };
                }
                return table;
            }();

            std::array<double, ChordGuideTimeline::kMaxTones> phaseStep {};
            std::array<double, ChordGuideTimeline::kMaxTones> toneWeights {};

            for (int k = 0; k < numTones; ++k)
            {
                phaseStep[(std::size_t) k] = (double) segment.hz[(std::size_t) k] / sampleRate;
                toneWeights[(std::size_t) k] = (double) kGuideToneWeight (k);
            }

            const double ampGain = (double) segment.amp * gainD;
            const double fadeInEnd = segStart + half;
            const double fadeOutStart = segEnd - half;

            for (int i = sBegin; i < sEnd; ++i)
            {
                const double g = (double) (gRunStart + (std::int64_t) (i - runStart));
                double weight = 1.0;

                if (g < fadeInEnd)
                    weight *= std::clamp ((g - winStart) / frameSamples, 0.0, 1.0);

                if (g > fadeOutStart)
                    weight *= std::clamp ((winEnd - g) / frameSamples, 0.0, 1.0);

                if (weight <= 0.0)
                    continue;

                double toneSum = 0.0;

                for (int k = 0; k < numTones; ++k)
                {
                    const auto u = (std::size_t) k;
                    double p = phaseStep[u] * g;
                    p -= std::floor (p);
                    const double lutPos = p * (double) kLutSize;
                    const double lutBase = std::floor (lutPos);
                    const int idx = (int) lutBase & kLutMask;
                    const double frac = lutPos - lutBase;
                    const auto& e0 = kTrigLut[(std::size_t) idx];
                    const auto& e1 = kTrigLut[(std::size_t) (idx + 1)];
                    const double s0 = e0.s + frac * (e1.s - e0.s);
                    const double c0 = e0.c + frac * (e1.c - e0.c);
                    toneSum += toneWeights[u] * (s0 + 0.5 * s0 * c0);
                }

                const float out = (float) (ampGain * weight * toneSum);
                left[i] += out;
                right[i] += out;
            }
        }
    };

    if (! timeline.looping || timeline.loopEnd <= timeline.loopStart)
    {
        renderContiguousRun (0, numSamples, timelineStart + leadSamples);
        return;
    }

    const std::int64_t loopStart = timeline.loopStart;
    const std::int64_t loopEnd = timeline.loopEnd;
    const std::int64_t wrapStart = loopEnd - leadSamples;
    const std::int64_t timelineEnd = timelineStart + (std::int64_t) numSamples;
    int pos = 0;

    while (pos < numSamples)
    {
        const std::int64_t t = timelineStart + (std::int64_t) pos;
        std::int64_t nextT = timelineEnd;
        std::int64_t gRunStart = t + leadSamples;

        if (t < wrapStart)
        {
            nextT = std::min (nextT, wrapStart);
        }
        else if (t < loopEnd)
        {
            nextT = std::min (nextT, loopEnd);
            gRunStart = loopStart + ((t + leadSamples) - loopEnd);
        }

        const int runEnd = pos + (int) (nextT - t);
        renderContiguousRun (pos, runEnd, gRunStart);
        pos = runEnd;
    }
}

} // namespace kantus::komites
