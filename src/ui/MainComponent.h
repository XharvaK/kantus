#pragma once

#include "engine/AudioSession.h"
#include "engine/SessionSafety.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/PluginEditorWindowManager.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/BuiltInPluginViews.h"
#include "ui/views/ChannelStripComponent.h"
#include "ui/views/MixerViewComponent.h"
#include "ui/views/PianoRollComponent.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>

namespace kantus {

/** Single-window Logic-modeled workspace consuming Norma/Kantus tokens. */
class MainComponent final : public juce::Component,
                            private juce::Timer {
public:
    explicit MainComponent(AudioSession& session);
    ~MainComponent() override;

    void configureForScreenshotView(const juce::String& viewMode);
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
    void popOutMixerWindow();
    void popOutPianoRollWindow();
    void openPluginEditor(te::Plugin& plugin);

    void saveProjectInteractive();
    void openProjectInteractive();
    void exportWavInteractive();

    /** Offers to recover an autosave left behind by a previous, unclean session. */
    void checkForRecoveryOnStartup();

    /** Quits the application after the unsaved changes prompt (Save / Do not save / Cancel). */
    void requestApplicationQuit();

    /** Creates a new empty project after the unsaved changes prompt. */
    void newProject();

private:
    enum class BottomTab { mixer, editor };
    enum class LcdEditTarget { none, tempo, signature };

    static constexpr int kNumLibraryPatches = 5;

    void setupControls();
    void setupSubViews();
    void syncFromSession();
    void updatePaneButtonStates();
    void selectTrack(int trackIndex);
    void applyLibraryPatch(int patchIndex);
    te::AudioTrack* getTrackAt(int trackIndex) const;

    void chooseAndOpenProject();
    void saveProjectThen(std::function<void()> onSuccess);
    void performSaveToFile(const juce::File& target, bool markSaved, std::function<void()> onSuccess);
    void confirmDiscardChanges(const juce::String& actionLabel, std::function<void()> onProceed);
    void promptForRecovery(const SessionSafety::RecoveryInfo& info, std::function<void()> afterChoice);
    void refreshViewsAfterDocumentChange(bool selectFirstTrack);
    void updateWindowTitle();
    juce::String getProjectDisplayName() const;
    void showSaveFailure(const juce::File& target);

    void paintControlBar(juce::Graphics& g, juce::Rectangle<int> area);
    void paintLcdReadout(juce::Graphics& g, juce::Rectangle<int> area);
    void paintLibraryPane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintInspectorPane(juce::Graphics& g, juce::Rectangle<int> area);
    void paintBottomPane(juce::Graphics& g, juce::Rectangle<int> area);

    void beginLcdEdit(LcdEditTarget target);
    void commitLcdEdit(bool apply);

    void timerCallback() override;

    AudioSession& session;
    NormaLookAndFeel laf;

    // Pane visibility state
    bool showLibrary = false;
    bool showInspector = true;
    bool showBottomPane = false;
    BottomTab activeBottomTab = BottomTab::mixer;
    int selectedTrackIndex = 0;
    int selectedPatchIndex = 0;

    // Cached layout rectangles
    juce::Rectangle<int> controlBarBounds;
    juce::Rectangle<int> lcdBounds;
    juce::Rectangle<int> lcdTempoBounds;
    juce::Rectangle<int> lcdSignatureBounds;
    juce::Rectangle<int> devicePillBounds;
    juce::Rectangle<int> libraryBounds;
    std::array<juce::Rectangle<int>, kNumLibraryPatches> libraryPatchRowBounds {};
    juce::Rectangle<int> inspectorBounds;
    juce::Rectangle<int> bottomPaneBounds;
    juce::Rectangle<int> arrangeBounds;
    juce::Rectangle<int> inlineEqOverlayFrameBounds;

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

    // Library pane action button
    juce::TextButton scanVst3Btn { "Scan VST3 Plugins" };

    // Bottom pane header tab buttons
    juce::TextButton bottomMixerTabBtn { "Mixer (X)" };
    juce::TextButton bottomEditorTabBtn { "Piano Roll (E)" };
    juce::TextButton bottomPopOutBtn { "Pop Out" };

    // Real Wave 1 views
    std::unique_ptr<ArrangeTimelineComponent> arrangeView;
    std::unique_ptr<ChannelStripComponent> inspectorTrackStrip;
    std::unique_ptr<ChannelStripComponent> inspectorMasterStrip;
    std::unique_ptr<MixerViewComponent> mixerView;
    std::unique_ptr<PianoRollComponent> pianoRollView;
    std::unique_ptr<ChannelEqEditorView> inlineEqOverlayView;

    float smoothedInputPeak = 0.0f;
    float smoothedMasterPeak = 0.0f;

    std::unique_ptr<juce::DialogWindow> settingsWindow;    std::unique_ptr<juce::DialogWindow> builtInPluginWindow;
    PluginEditorWindowManager pluginEditorWindows;
    std::unique_ptr<juce::DocumentWindow> mixerPopOutWindow;
    std::unique_ptr<juce::DocumentWindow> pianoRollPopOutWindow;
    std::unique_ptr<juce::FileChooser> projectFileChooser;
    std::unique_ptr<juce::TextEditor> lcdEditor;
    LcdEditTarget lcdEditTarget = LcdEditTarget::none;

    juce::String lastWindowTitle;
    juce::int64 lastSafetyTickMs = 0;
    bool quitPromptActive = false;
    bool recoveryPromptActive = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};

} // namespace kantus
