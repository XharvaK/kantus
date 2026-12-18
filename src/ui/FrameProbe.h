#pragma once

#include <juce_core/juce_core.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace kantus {

/** Developer probe: records how long each live-window paint takes. Message thread only. */
class FrameProbe final {
public:
    struct PhaseStats {
        juce::String name;
        int frames = 0;
        double seconds = 0.0;
        double fps = 0.0;
        double paintMsP50 = 0.0;
        double paintMsP95 = 0.0;
        double paintMsP99 = 0.0;
        double paintMsMax = 0.0;
        double intervalMsP50 = 0.0;
        double intervalMsP95 = 0.0;
        double intervalMsMax = 0.0;
        int slowFrames = 0;
        int droppedIntervals = 0;
    };

    static FrameProbe& get();

    void start(juce::String phaseName);
    void stop();
    bool isRecording() const noexcept { return recording; }

    void beginPaint() noexcept;
    void endPaint() noexcept;

    const std::vector<PhaseStats>& getPhases() const noexcept { return phases; }

    /** Pure statistics over frame paint durations and paint start times, both in ms. */
    static PhaseStats summarise(const std::vector<double>& paintMs,
                                const std::vector<double>& startMs,
                                const juce::String& name);

    /** Root JSON object with extra info fields copied in and a "phases" array. */
    static juce::var toJson(const std::vector<PhaseStats>& phases,
                            const juce::var& extraInfo = juce::var());

private:
    FrameProbe();

    static constexpr std::size_t kMaxStoredFrames = 20000;

    bool recording = false;
    juce::String currentName;
    std::int64_t phaseStartTicks = 0;
    std::int64_t paintStartTicks = 0;
    double msPerTick = 0.0;
    int frameCount = 0;
    bool paintStartStored = false;
    std::vector<double> paintMsSamples;
    std::vector<double> paintStartMsSamples;
    std::vector<PhaseStats> phases;
};

} // namespace kantus
