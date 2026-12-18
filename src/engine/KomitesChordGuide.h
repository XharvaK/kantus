#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <juce_core/juce_core.h>

namespace tracktion {
inline namespace engine {
class Edit;
}
} // namespace tracktion

namespace kantus::komites {

/** One segment of the chord guide: a chord held from start to end (device samples). */
struct ChordGuideTimeline {
    static constexpr int kMaxSegments = 512;
    static constexpr int kMaxTones = 6;
    struct Segment {
        std::int64_t start = 0;      // timeline position, device samples
        std::int64_t end = 0;        // exclusive
        int numTones = 0;
        std::array<float, kMaxTones> hz {};
        float amp = 0.0f;            // per-tone amplitude that gives the guide its target RMS
    };
    std::array<Segment, kMaxSegments> segments {};
    int count = 0;
    bool looping = false;
    std::int64_t loopStart = 0, loopEnd = 0; // device samples
    double sampleRate = 0.0;                 // the device rate the positions are in
};

/** One chord of the guide: a chord symbol held over [start, end) timeline device samples. */
struct GuideChordSpan {
    std::int64_t start = 0;
    std::int64_t end = 0;
    juce::String name;
};

/** Builds the guide from chord spans (no loop); the edit overload adds the transport loop. */
ChordGuideTimeline buildChordGuideTimeline (const std::vector<GuideChordSpan>& spans, double deviceRate);

/** Builds the guide from the edit's chord track on the message thread. */
ChordGuideTimeline buildChordGuideTimeline (const tracktion::Edit& edit, double deviceRate);

/** Adds the guide into left and right (both channels get the same signal). Audio-thread safe:
    no allocation and no locks, and a pure function of the timeline position. */
void renderChordGuide (const ChordGuideTimeline& timeline, std::int64_t timelineStart, int numSamples,
                       std::int64_t leadSamples, float gain, float* left, float* right) noexcept;

} // namespace kantus::komites
