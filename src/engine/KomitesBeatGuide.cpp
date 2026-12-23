#include "engine/KomitesBeatGuide.h"

#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>

namespace kantus::komites {

namespace te = tracktion;
using Kind = BeatGuideTimeline::Kind;

namespace {

constexpr double kStepsPerSecond = 100.0;
constexpr std::int64_t kRhythmSteps = 240;  // this many steps back (2.4 s) ...
constexpr std::int64_t kOnsetApart = 8;     // ... with onsets at least 80 ms apart
constexpr double kOnsetRise = 4.0;
constexpr double kOnsetFloor = 2.0e-7;      // a tone at about -45 dBFS: a chair or a breath is no rhythm
constexpr double kOnsetBelowTop = 1.0e-3;   // -30 dB under the loudest onset lately
constexpr double kTopDecay = 0.9993;        // per step; halves in about ten seconds
constexpr std::int64_t kNever = -1000000;

constexpr double kBeatsPastTheEnd = 2048.0;

} // namespace

Kind beatGuideKind (int beatInBar, int numerator) noexcept
{
    if (beatInBar <= 0)
        return Kind::first;

    const bool inThrees = numerator > 3 && numerator % 3 == 0;
    const bool strong = inThrees ? beatInBar % 3 == 0
                                 : numerator >= 4 && numerator % 2 == 0 && beatInBar == numerator / 2;
    return strong ? Kind::strong : Kind::beat;
}

BeatGuideTimeline buildBeatGuideTimeline (const te::Edit& edit, double deviceRate)
{
    BeatGuideTimeline timeline;
    const auto& tempo = edit.tempoSequence;
    const auto end = tempo.toBeats (te::TimePosition::fromSeconds (edit.getLength().inSeconds())).inBeats();
    const auto count = juce::jlimit (0, BeatGuideTimeline::kMaxBeats, (int) std::ceil (end + kBeatsPastTheEnd));

    for (int beat = 0; beat < count; ++beat)
    {
        const auto time = tempo.toTime (te::BeatPosition::fromBeats ((double) beat));
        const auto position = tempo.toBarsAndBeats (time + te::TimeDuration::fromSeconds (1.0e-4));
        timeline.beats[(std::size_t) timeline.count++] = {
            (std::int64_t) std::llround (time.inSeconds() * deviceRate),
            beatGuideKind (position.getWholeBeats(), position.numerator)
        };
    }

    return timeline;
}

void BeatGuideSounds::prepare (double sampleRate)
{
    const auto samples = [sampleRate] (double seconds) { return (int) std::ceil (seconds * sampleRate); };
    constexpr double hatSeconds = 0.1, hatAttack = 0.001, kickSeconds = 0.18, fadeSeconds = 0.02;

    // A quiet hi-hat on every beat. A metronome's click holds the tempo no better, and Magenta often
    // plays a click along: it does so three times less with a sound that belongs to music.
    std::minstd_rand random (1);
    std::uniform_real_distribution<float> white (-1.0f, 1.0f);
    std::vector<float> hat ((std::size_t) samples (hatSeconds));
    juce::IIRFilter bright;
    bright.setCoefficients (juce::IIRCoefficients::makeHighPass (sampleRate, 7000.0));

    for (int i = 0; i < (int) hat.size(); ++i)
    {
        const double t = i / sampleRate;
        hat[(std::size_t) i] = (float) (0.1 * std::min (1.0, t / hatAttack) * std::exp (-60.0 * t)
                                        * bright.processSingleSampleRaw (white (random)));
    }

    for (const auto kind : { Kind::beat, Kind::strong, Kind::first })
    {
        auto& sound = sounds[(std::size_t) kind];
        sound = hat;

        if (kind == Kind::beat)
            continue;

        sound.resize ((std::size_t) samples (kickSeconds), 0.0f);
        const double level = kind == Kind::first ? 0.35 : 0.25;

        for (int i = 0; i < (int) sound.size(); ++i)
        {
            const double t = i / sampleRate;
            const double cycles = 50.0 * t + 2.0 * (1.0 - std::exp (-30.0 * t)); // falls from 110 Hz to 50
            const double fade = std::min (1.0, (kickSeconds - t) / fadeSeconds);
            sound[(std::size_t) i] += (float) (level * fade * std::exp (-18.0 * t)
                                               * std::sin (juce::MathConstants<double>::twoPi * cycles));
        }
    }
}

void BeatGuidePlayer::prepare (double sampleRate)
{
    sounds.prepare (sampleRate);
    stepSamples = std::max (1, (int) std::llround (sampleRate / kStepsPerSecond));

    // The difference between neighbouring samples shrinks as the rate goes up.
    brightnessScale = (sampleRate / 48000.0) * (sampleRate / 48000.0) / stepSamples;
    reset();
}

void BeatGuidePlayer::reset() noexcept
{
    voices.fill ({});
    nextVoice = 0;
    inStep = 0;
    stepEnergy = 0.0;
    previous = 0.0f;
    history.fill (0.0);
    top = 0.0;
    steps = 0;
    onsetSteps.fill (kNever);
}

void BeatGuidePlayer::finishStep() noexcept
{
    const double energy = stepEnergy * brightnessScale;
    const double before = std::accumulate (history.begin(), history.end(), 0.0) / kHistory;
    top = std::max (energy, top * kTopDecay);

    if (energy > kOnsetRise * before && energy > kOnsetFloor && energy > kOnsetBelowTop * top
        && steps - onsetSteps.back() >= kOnsetApart)
    {
        std::rotate (onsetSteps.begin(), onsetSteps.begin() + 1, onsetSteps.end());
        onsetSteps.back() = steps;
    }

    history[(std::size_t) (steps % kHistory)] = energy;
    ++steps;
    inStep = 0;
    stepEnergy = 0.0;
}

void BeatGuidePlayer::listen (const float* left, const float* right, int numSamples) noexcept
{
    for (int i = 0; i < numSamples; ++i)
    {
        const float value = 0.5f * (left[i] + right[i]);
        const double change = (double) (value - previous);
        stepEnergy += change * change;
        previous = value;

        if (++inStep >= stepSamples)
            finishStep();
    }
}

bool BeatGuidePlayer::hearsRhythm() const noexcept
{
    return steps - onsetSteps.front() <= kRhythmSteps;
}

void BeatGuidePlayer::render (const BeatGuideTimeline& timeline, std::int64_t timelineStart, int numSamples,
                              float* left, float* right) noexcept
{
    const auto play = [&] (Voice& voice, int from)
    {
        if (voice.sound == nullptr)
            return;

        const auto& sound = *voice.sound;
        const int length = std::min (numSamples - from, (int) sound.size() - voice.position);

        for (int i = 0; i < length; ++i)
        {
            const float value = sound[(std::size_t) (voice.position + i)];
            left[from + i] += value;
            right[from + i] += value;
        }

        voice.position += length;

        if (voice.position >= (int) sound.size())
            voice.sound = nullptr;
    };

    for (auto& voice : voices)
        play (voice, 0);

    if (hearsRhythm())
        return;

    const auto end = timeline.beats.begin() + std::clamp (timeline.count, 0, BeatGuideTimeline::kMaxBeats);
    auto beat = std::lower_bound (timeline.beats.begin(), end, timelineStart,
                                  [] (const BeatGuideTimeline::Beat& b, std::int64_t at) { return b.at < at; });

    for (; beat != end && beat->at < timelineStart + numSamples; ++beat)
    {
        auto& voice = voices[nextVoice];
        nextVoice = (nextVoice + 1) % voices.size();
        voice = { &sounds.get (beat->kind), 0 };
        play (voice, (int) (beat->at - timelineStart));
    }
}

} // namespace kantus::komites
