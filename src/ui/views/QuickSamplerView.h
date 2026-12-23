#pragma once

#include "dsp/QuickSamplerPlugin.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace kantus {

/** Message-thread counters for the Quick Sampler poll (compiled in always). */
struct QuickSamplerViewCounters {
    int paintCalls = 0;
    int timerTicks = 0;
    int timerRepaints = 0;
    int waveformRebuilds = 0;

    void reset() noexcept { *this = QuickSamplerViewCounters {}; }
};

QuickSamplerViewCounters& quickSamplerViewCounters();

/**
    Quick Sampler editor: sample name, waveform overview with loop and slice
    markers, root note, tune, gain, release, loop mode, slice count and the
    Load Sample / Detect Slices actions. Audio files can be dropped anywhere on
    the view.

    Norma tokens only. The waveform is cached as per-column peaks and rebuilt
    when the plugin publishes a new sample revision, so the timer is cheap even
    for long samples.
*/
class QuickSamplerView final : public juce::Component,
                               public juce::FileDragAndDropTarget,
                               private juce::Timer {
public:
    QuickSamplerView(QuickSamplerPlugin& plugin, NormaLookAndFeel& lookAndFeel);
    ~QuickSamplerView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /** Test seam: the status line shown under the sample name, empty when there is none. */
    juce::String getStatusTextForTests() const { return statusText; }
    /** Test hook: the captions, tooltips and slice readout of every control, in order. */
    juce::StringArray getVisibleStringsForTests();
    /** Hit zone of a parameter slider in component coordinates, by control index. */
    juce::Rectangle<int> getParamSliderHitBoundsForTest(int index) const;
    /** Test seam: runs one poll tick. */
    void runTimerTickForTests() { timerCallback(); }
    /** Test seam: presses Detect Slices. */
    void pressDetectSlicesForTests()
    {
        if (detectButton.onClick)
            detectButton.onClick();
    }
    void pressPlayModeForTests(int mode)
    {
        if (auto& button = modeButtons[static_cast<std::size_t>(mode)]; button.onClick)
            button.onClick();
    }

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    struct ParamControl {
        ParamControl(const char* id, const char* text, const char* tip)
            : paramId(id), label(text), tooltip(tip)
        {
        }

        ParamControl(const ParamControl&) = delete;
        ParamControl& operator=(const ParamControl&) = delete;

        juce::String paramId;
        juce::String label;
        juce::String tooltip;
        juce::Slider slider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
        juce::Rectangle<int> cellBounds;
        juce::Rectangle<int> textBounds;
    };

    void timerCallback() override;
    void configureControls();
    /** Pulls the plugin state into the controls; true when anything painted changed. */
    bool syncFromPlugin();
    std::uint64_t computeSyncKey() const;
    void setFastPoll(bool fast);
    void chooseSampleFile();
    void showStatus(const juce::String& text, bool isError);
    void showLoadResult(bool loaded, const juce::File& file);
    void findSlices(QuickSamplerPlugin& sampler);

    te::AutomatableParameter* findParameter(const juce::String& paramId) const;
    void setParamCellBounds(int index, juce::Rectangle<int> cell);

    juce::Rectangle<int> getWaveformPlotBounds() const;
    void rebuildWaveformCache();
    float sampleToX(int sample, int numFrames) const;
    void paintWaveform(juce::Graphics& g);
    void paintHeader(juce::Graphics& g);
    void paintParameterCell(juce::Graphics& g, const ParamControl& control);
    juce::String sliceReadoutText() const;

    NormaLookAndFeel& laf;
    te::SafeSelectable<QuickSamplerPlugin> pluginRef;

    juce::TextButton loadButton { "Load Sample" };
    juce::TextButton detectButton { "Detect Slices" };
    std::array<juce::TextButton, 3> modeButtons;
    std::array<juce::TextButton, 3> loopButtons;

    std::array<ParamControl, 7> paramControls {
        ParamControl { "rootNote", "Root Note",
                       "Key where the sample plays at its original pitch. Other keys shift from here." },
        ParamControl { "tune", "Tune",
                       "Fine pitch in cents, from -100 to +100. 100 cents is one semitone." },
        ParamControl { "gain", "Gain",
                       "Output level in dB, from -60 to +12 dB." },
        ParamControl { "release", "Release",
                       "Fade-out time in milliseconds, from 5 to 500 ms, after the key is released. Classic mode only." },
        ParamControl { "loopStart", "Loop Start",
                       "Where the loop starts. Used by Loop and Ping-Pong in Classic mode." },
        ParamControl { "loopEnd", "Loop End",
                       "Where the loop ends. Used by Loop and Ping-Pong in Classic mode." },
        ParamControl { "sliceCount", "Slice Count",
                       "Number of slices in use, from 1 to 64. Detect Slices sets it from the transients it finds." }
    };

    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> nameBounds;
    juce::Rectangle<int> infoBounds;
    juce::Rectangle<int> waveformBounds;
    juce::Rectangle<int> sliceReadoutBounds;

    std::vector<float> peakMin;
    std::vector<float> peakMax;
    std::uint32_t cachedRevision = 0;
    int cachedPeakWidth = 0;
    bool updatingControls = false;
    bool dragHighlight = false;
    std::uint64_t lastSyncKey = 0;
    bool hasSyncKey = false;
    int idleTimerTicks = 0;
    bool fastPoll = true;
    juce::String statusText;
    bool statusIsError = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(QuickSamplerView)
};

} // namespace kantus
