#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <memory>
#include <thread>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Zoomed editor for one audio region.

    A Logic-style waveform view of the region's source audio with the controls a region
    needs at this zoom: a draggable Region Gain line across the top third, the fade in and
    fade out handles with their curves, transient markers from the clip's own detection,
    and the playhead. A compact toolbar under the waveform carries the same values as
    numbers, plus Normalize, Flex and Slice at Transients.

    Every write goes through the clip's setters on the message thread and then calls
    onRegionChanged, so the arrange view and the inspector follow. Nothing here runs on the
    audio thread. A region that is not audio paints a centred muted note with its toolbar
    disabled.
*/
class AudioTrackEditorView final : public juce::Component,
                                   private juce::Timer {
public:
    AudioTrackEditorView(te::Edit& edit, te::Clip& clip, NormaLookAndFeel& laf);
    ~AudioTrackEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void lookAndFeelChanged() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    /** Called after every region change this view makes. */
    std::function<void()> onRegionChanged;

    /** Called when the user asks to transcribe or build a band from this audio region. */
    std::function<void(te::WaveAudioClip*)> onAudioToMidiRequested;

    bool isAudioRegion() const;

    /** Re-reads the region and updates the controls and peaks without sending notifications.
        Does nothing while a drag gesture is in progress in this view. */
    void refreshFromClip();

    //==============================================================================
    // Test seams
    float getRegionGainDbForTest() const;
    void setRegionGainDbForTest(float db);
    double getFadeInMsForTest() const;
    double getFadeOutMsForTest() const;
    bool hasPeaksForTest() const noexcept { return ! peakMin.empty() && cachedPeakWidth > 0; }
    int getPeakRebuildCountForTest() const noexcept { return peakRebuildCount; }
    double getGainSliderValueForTest() const noexcept { return gainSlider.getValue(); }
    double getFadeInSliderValueForTest() const noexcept { return fadeInSlider.getValue(); }

private:
    struct PeakScanState;
    enum class DragMode {
        none,
        regionGain,
        fadeIn,
        fadeOut
    };

    void timerCallback() override;

    te::Clip* resolveClip() const;
    te::WaveAudioClip* resolveWaveClip() const;

    void updateToolbarValues();
    void requestPeaksAsync();
    void applyPeakScanResult(const std::shared_ptr<PeakScanState>& state);
    std::vector<double> collectTransientSeconds() const;

    void applyGainDb(float db, bool startTransaction);
    void applyFades(double fadeInMs, double fadeOutMs, bool startTransaction);
    void normalizeRegion();
    void toggleFlexMode();
    void sliceAtTransients();

    void beginGesture(const juce::String& label);
    void finishGesture();

    juce::Rectangle<int> getWaveformBounds() const;
    juce::Rectangle<float> getGainBand() const;
    juce::Rectangle<float> getFadeInHandleBounds() const;
    juce::Rectangle<float> getFadeOutHandleBounds() const;
    DragMode hitTestDragZone(juce::Point<float> position) const;

    double getTimelineLengthSeconds() const;
    double getSourceOffsetSeconds() const;
    double getSpeedRatio() const;
    float sourceSecondsToX(double seconds) const;
    float gainToY(float db) const;
    float yToGain(float y) const;
    float fadeInX() const;
    float fadeOutX() const;
    float playheadX() const;

    void applyThemeColours();

    te::Edit& edit;
    te::EditItemID clipId;
    NormaLookAndFeel& laf;
    juce::AudioFormatManager formatManager;
    bool audioRegion = false;
    bool updating = false;
    bool gestureActive = false;

    juce::Slider gainSlider;
    juce::Slider fadeInSlider;
    juce::Slider fadeOutSlider;
    juce::Label gainCaption;
    juce::Label fadeInCaption;
    juce::Label fadeOutCaption;
    juce::TextButton normalizeButton { "Normalize" };
    juce::TextButton flexButton { "Flex" };
    juce::TextButton sliceButton { "Slice at Transients" };
    juce::TextButton audioToMidiButton { "Convert Audio..." };

    std::vector<float> peakMin;
    std::vector<float> peakMax;
    int cachedPeakWidth = 0;
    juce::String loadedPeakKey;
    juce::String inFlightPeakKey;
    int peakRebuildCount = 0;
    std::shared_ptr<PeakScanState> activePeakScan;
    std::thread peakWorker;

    std::vector<double> transientSeconds;

    DragMode dragMode = DragMode::none;
    DragMode hoverMode = DragMode::none;
    float lastPlayheadX = -1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioTrackEditorView)
};

} // namespace kantus
