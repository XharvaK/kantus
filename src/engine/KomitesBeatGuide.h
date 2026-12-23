#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace tracktion {
inline namespace engine {
class Edit;
}
} // namespace tracktion

namespace kantus::komites {

/** A quiet beat that only a Magenta player hears: a soft kick on the strong beats, a hi-hat on every
    beat.

    The model takes its tempo from what it hears. With nothing rhythmic to hear it picks one of its
    own: measured on the engine, drums in a song at 96 BPM played at 155. With this beat they play
    at 96, and their own kick lands on beat 1 and on the middle of the bar. */
struct BeatGuideTimeline {
    static constexpr int kMaxBeats = 8192;
    enum class Kind : std::uint8_t { beat, strong, first };
    struct Beat {
        std::int64_t at = 0; // timeline position, device samples
        Kind kind = Kind::beat;
    };
    std::array<Beat, kMaxBeats> beats {}; // in order
    int count = 0;
};

/** How a beat counts in a bar of `numerator` beats; `beatInBar` starts at 0. */
BeatGuideTimeline::Kind beatGuideKind (int beatInBar, int numerator) noexcept;

/** Every beat of the edit and a while past its end. Message thread. */
BeatGuideTimeline buildBeatGuideTimeline (const tracktion::Edit& edit, double deviceRate);

/** The three sounds, made once for a sample rate. */
class BeatGuideSounds final {
public:
    void prepare (double sampleRate); // allocates

    const std::vector<float>& get (BeatGuideTimeline::Kind kind) const noexcept
    {
        return sounds[(std::size_t) kind];
    }

private:
    std::array<std::vector<float>, 3> sounds;
};

/** Plays the beat into what one player hears, and leaves it out while there is a rhythm to follow.
    prepare() on the message thread; the rest on the audio thread, with no allocation or locks. */
class BeatGuidePlayer final {
public:
    void prepare (double sampleRate);
    void reset() noexcept;

    /** What the player hears without the guide, in order and without gaps. */
    void listen (const float* left, const float* right, int numSamples) noexcept;

    /** Adds the beats that begin in [timelineStart, timelineStart + numSamples), and the rest of
        the ones that began earlier. */
    void render (const BeatGuideTimeline& timeline, std::int64_t timelineStart, int numSamples,
                 float* left, float* right) noexcept;

    /** True when enough sounds began in the last seconds to take the tempo from. */
    bool hearsRhythm() const noexcept;

private:
    static constexpr int kHistory = 5;
    static constexpr int kOnsets = 4; // three gaps: a chord or two in a bar give no tempo

    struct Voice {
        const std::vector<float>* sound = nullptr;
        int position = 0;
    };

    void finishStep() noexcept;

    BeatGuideSounds sounds;
    std::array<Voice, 2> voices {};
    std::size_t nextVoice = 0;

    // Onsets: 10 ms steps that are suddenly four times as bright as the ones before.
    double brightnessScale = 1.0;
    int stepSamples = 480;
    int inStep = 0;
    double stepEnergy = 0.0;
    float previous = 0.0f;
    std::array<double, kHistory> history {};
    double top = 0.0;
    std::int64_t steps = 0;
    std::array<std::int64_t, kOnsets> onsetSteps {}; // oldest first
};

} // namespace kantus::komites
