#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace kantus {

/** One way into a section, in samples of the song's own timeline. A part that isn't used is -1. */
struct LeadInTimes {
    std::int64_t target = 0; ///< the section starts here, and everything plays as usual again
    std::int64_t stop = -1;  ///< the music is silent from here to the target
    std::int64_t sweep = -1; ///< the low end is filtered away, more and more, from here on
    std::int64_t tape = -1;  ///< the music slows down to a standstill from here on

    /** Where the parts before the stop end: at the stop, or at the section when there is none. */
    std::int64_t end() const noexcept { return stop >= 0 ? stop : target; }

    bool operator==(const LeadInTimes&) const = default;
};

/**
    What a lead-in does to one track's sound: the stop, the filter sweep and the tape stop.

    Everything is worked out per sample from the place in the song, so the block size never changes the
    sound. The gate closes from 30 to 10 ms before its place and opens from 30 to 10 ms before the
    section, so notes played a little early keep their attack and nothing clicks.

    prepare() allocates; process() never does. After a jump in the song the filter and the tape start
    afresh.
*/
class LeadInStage final {
public:
    static constexpr double kGateFirstSeconds = 0.030; ///< a gate starts to move this long before its place
    static constexpr double kGateLastSeconds = 0.010;  ///< and has arrived this long before it
    static constexpr double kSweepFromHz = 20.0;
    static constexpr double kSweepToHz = 500.0;

    /** `leadIns` in song order; none may start before the one before it has reached its target. */
    void prepare(double sampleRate, int numChannels, std::vector<LeadInTimes> leadIns);

    /** Does the block at `position` need process()? When not, it still has to be told with skip(). */
    bool touches(std::int64_t position, int numSamples) const noexcept;
    void skip(std::int64_t position, int numSamples) noexcept;
    void process(float* const* audio, int numChannels, int numSamples, std::int64_t position) noexcept;

    bool isSameAs(double sampleRate, int numChannels, const std::vector<LeadInTimes>& leadIns) const noexcept;

private:
    /** Two-pole high-pass, TPT state variable form. */
    struct Channel {
        double s1 = 0.0, s2 = 0.0;
        std::vector<float> tape;
    };

    std::int64_t firstSampleOf(const LeadInTimes&) const noexcept;
    void startAfresh() noexcept;
    void processOne(const LeadInTimes&, float* const* audio, int numChannels, int from, int count,
                    std::int64_t position) noexcept;

    double rate = 0.0;
    std::vector<LeadInTimes> times;
    std::vector<Channel> state;
    std::uint32_t tapeMask = 0;

    std::int64_t gateFirst = 0, gateLast = 0, sweepFade = 0, tapeFade = 0;
    double gFrom = 0.0, gTo = 0.0;

    std::int64_t expected = 0;
    bool running = false;
    const LeadInTimes* current = nullptr;
    std::uint32_t tapeWritten = 0;
    double tapeRead = 0.0;
};

/** A sound that belongs to a lead-in, at the rate of the graph that plays it. */
using LeadInSound = std::shared_ptr<const juce::AudioBuffer<float>>;

struct LeadInHit {
    std::int64_t start = 0;       ///< where the sound's first sample lies
    float gain = 1.0f;
    std::int64_t fadeInFrom = 0;  ///< silent before this, full after fadeInTo; both at the start: no fade
    std::int64_t fadeInTo = 0;
    std::int64_t choke = -1;      ///< cut off here, with the stop's own gate; -1: it rings out
    LeadInSound sound;

    bool operator==(const LeadInHit&) const = default;
};

/**
    Adds the sounds of the lead-ins (snare roll, cymbal swell) to the song.

    A sound is a function of the place in the song alone, so the play head may enter it anywhere. After a
    jump, or when the song stops, what was sounding fades out in a few milliseconds.
*/
class LeadInSounds final {
public:
    void prepare(double sampleRate, std::vector<LeadInHit> hits);
    bool isSameAs(double sampleRate, const std::vector<LeadInHit>& hits) const noexcept;

    bool touches(std::int64_t position, int numSamples) const noexcept;
    void add(float* const* audio, int numChannels, int numSamples, std::int64_t position) noexcept;
    /** The song stopped: the rest of what was sounding. False when there is nothing left to add. */
    bool hasRest() const noexcept { return restLeft > 0; }
    void stop() noexcept;
    void addRest(float* const* audio, int numChannels, int numSamples) noexcept;

private:
    float gainAt(const LeadInHit&, std::int64_t position) const noexcept;
    void addHits(float* const* audio, int numChannels, int from, int count, std::int64_t position,
                 bool fadesOut) noexcept;

    double rate = 0.0;
    std::vector<LeadInHit> all;
    std::int64_t gateFirst = 0, gateLast = 0, jumpFade = 1;
    std::int64_t expected = 0, cameInAt = 0;
    std::int64_t restAt = 0, restLeft = 0;
    bool running = false;
};

} // namespace kantus
