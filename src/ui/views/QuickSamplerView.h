#pragma once

#include "dsp/QuickSamplerPlugin.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace kantus {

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

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    struct ParamControl {
        ParamControl(const char* id, const char* text)
            : paramId(id), label(text)
        {
        }

        ParamControl(const ParamControl&) = delete;
        ParamControl& operator=(const ParamControl&) = delete;

        juce::String paramId;
        juce::String label;
        juce::Slider slider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
        juce::Rectangle<int> cellBounds;
        juce::Rectangle<int> textBounds;
    };

    void timerCallback() override;
    void configureControls();
    void syncFromPlugin();
    void chooseSampleFile();

    te::AutomatableParameter* findParameter(const juce::String& paramId) const;
    void setParamCellBounds(int index, juce::Rectangle<int> cell);

    juce::Rectangle<int> getWaveformPlotBounds() const;
    void rebuildWaveformCache();
    float sampleToX(int sample, int numFrames) const;
    void paintWaveform(juce::Graphics& g);
    void paintHeader(juce::Graphics& g);
    void paintParameterCell(juce::Graphics& g, const ParamControl& control);

    NormaLookAndFeel& laf;
    te::SafeSelectable<QuickSamplerPlugin> pluginRef;

    juce::TextButton loadButton { "Load Sample" };
    juce::TextButton detectButton { "Detect Slices" };
    std::array<juce::TextButton, 3> modeButtons;
    std::array<juce::TextButton, 3> loopButtons;

    std::array<ParamControl, 7> paramControls {
        ParamControl { "rootNote", "Root Note" },
        ParamControl { "tune", "Tune" },
        ParamControl { "gain", "Gain" },
        ParamControl { "release", "Release" },
        ParamControl { "loopStart", "Loop Start" },
        ParamControl { "loopEnd", "Loop End" },
        ParamControl { "sliceCount", "Slice Count" }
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
    int cachedPeakFrames = 0;
    bool updatingControls = false;
    bool dragHighlight = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(QuickSamplerView)
};

} // namespace kantus
