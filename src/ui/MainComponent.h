#pragma once

#include "engine/AudioSession.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace kantus {

/** Single-window Logic-modeled workspace consuming Norma/Kantus tokens. */
class MainComponent final : public juce::Component,
                            private juce::Timer {
public:
    explicit MainComponent(AudioSession& session);
    ~MainComponent() override;

    bool renderToPng(const juce::File& outFile, int width = 1440, int height = 900);

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void mouseDown(const juce::MouseEvent& event) override;

    void toggleLibraryPane();
    void toggleInspectorPane();
    void toggleMixerPane();
    void toggleEditorPane();
    void openAudioMidiSettings();

private:
    enum class BottomTab { mixer, editor };

    struct TrackRowWidgets {
        juce::TextButton recordBtn { "R" };
        juce::TextButton monitorBtn { "I" };
        juce::TextButton muteBtn { "M" };
        juce::TextButton soloBtn { "S" };
        juce::Slider volumeSlider;
    };

    void setupControls();
    void syncFromSession();
    void updatePaneButtonStates();
    void updateTrackButtonVisuals(int trackIndex, TrackRowWidgets& widgets);

    void paintControlBar(juce::Graphics& g, juce::Rectangle<int> area);
    void paintLcdReadout(juce::Graphics& g, juce::Rectangle<int> area);
    void paintLibraryPane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintInspectorPane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintChannelStripCard(juce::Graphics& g,
                               juce::Rectangle<int> area,
                               const juce::String& title,
                               const juce::String& inputLabel,
                               const juce::String& outputLabel,
                               float peakLevel,
                               float faderNorm,
                               bool isMaster,
                               int trackIndex);
    void paintArrangeWorkspace(juce::Graphics& g, juce::Rectangle<int> area);
    void paintBottomPane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintMeterWell(juce::Graphics& g, juce::Rectangle<int> area, float peakLevel, bool horizontal);

    void timerCallback() override;

    AudioSession& session;
    NormaLookAndFeel laf;

    // Pane visibility state
    bool showLibrary = false;
    bool showInspector = true;
    bool showBottomPane = false;
    BottomTab activeBottomTab = BottomTab::mixer;
    int selectedTrackIndex = 0;

    // Cached layout rectangles for custom painting & hit testing
    juce::Rectangle<int> controlBarBounds;
    juce::Rectangle<int> lcdBounds;
    juce::Rectangle<int> devicePillBounds;
    juce::Rectangle<int> libraryBounds;
    juce::Rectangle<int> inspectorBounds;
    juce::Rectangle<int> bottomPaneBounds;
    juce::Rectangle<int> arrangeBounds;
    juce::Rectangle<int> rulerBounds;
    juce::Rectangle<int> trackHeaderColumnBounds;
    juce::Rectangle<int> timelineBounds;
    juce::Rectangle<int> trackHeaderRowBounds[2];
    juce::Rectangle<int> trackLaneBounds[2];
    juce::Rectangle<int> trackMeterBounds[2];
    juce::Rectangle<int> inspectorStripMeterBounds[2];

    // Control bar widgets
    juce::TextButton libraryBtn { "Y" };
    juce::TextButton inspectorBtn { "I" };
    juce::TextButton mixerBtn { "X" };
    juce::TextButton editorBtn { "E" };

    juce::TextButton rewindBtn { "|<" };
    juce::TextButton playBtn { ">" };
    juce::TextButton recordBtn { "R" };
    juce::TextButton cycleBtn { "C" };
    juce::TextButton clickBtn { "K" };
    juce::TextButton lowLatencyBtn { "LLM" };
    juce::TextButton settingsBtn { "Audio / MIDI" };

    // Bottom pane header buttons
    juce::TextButton bottomMixerTabBtn { "Mixer (X)" };
    juce::TextButton bottomEditorTabBtn { "Piano Roll (E)" };
    juce::TextButton bottomPopOutBtn { "Pop Out" };

    // Inspector & Track header R/I/M/S + volume controls
    TrackRowWidgets trackWidgets[2];
    TrackRowWidgets inspectorWidgets;

    float smoothedInputPeak = 0.0f;
    float smoothedMasterPeak = 0.0f;
    std::unique_ptr<juce::DialogWindow> settingsWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};

} // namespace kantus
