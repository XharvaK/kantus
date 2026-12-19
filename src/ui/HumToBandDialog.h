#pragma once

#include "engine/AudioToMidiEngine.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/SongSketch.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace kantus {

class AudioSession;
class EditWorker;
namespace te = tracktion;

/**
    Verification dialog for Audio-to-MIDI transcription and 1-click Hum-to-Band creation.
    Runs ONNX / DSP analysis asynchronously off the UI thread, renders a mini piano-roll
    and chord strip preview, and applies notes, tempo/rubato map, chords, and Komites
    backing tracks inside a single undoable step.

    The user picks the mode; the analysis only suggests another one in the status line.
    Sensitivity and Note Split re-segment the cached pitch frames live, without re-analysing.
*/
class HumToBandDialog final : public juce::Component,
                              private juce::Timer {
public:
    HumToBandDialog(AudioSession& session,
                    te::EditItemID clipId,
                    AudioToMidiMode initialMode,
                    bool focusBackingBand,
                    NormaLookAndFeel& laf,
                    std::function<void()> onChanged = {},
                    bool sketchMode = false,
                    bool runAnalysisOnOpen = true);
    ~HumToBandDialog() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void mouseDown(const juce::MouseEvent& event) override;

    void startAnalysis();
    bool isAnalyzing() const noexcept { return analyzing.load(std::memory_order_acquire); }
    bool hasResult() const noexcept { return resultReady.load(std::memory_order_acquire); }
    AudioToMidiResult getResult() const;

    bool applyMidiOnly();
    bool applyBackingBand();
    void closeDialog();

    juce::String getStatusText() const { return statusLabel.getText(); }

    /** Screenshots and tests: block until the running analysis ends and show its result. */
    void waitForAnalysis();

    /** Test seam: install a result without running the audio analysis. */
    void setResultForTests(const AudioToMidiResult& result);
    /** Test seam: the Hum to Band request the dialog would send with its current toggles. */
    AudioToMidiApplyOptions buildApplyOptionsForTests(bool withBand = true, bool writeChords = true) const;
    /** Test seam: sets the band toggles and applies the combined-player rules and note. */
    void setBandTogglesForTests(bool drumsOn, bool bassOn, bool combinedOn, bool keysOn, bool guitarOn);
    juce::String getBandNoteTextForTests() const;
    bool areDrumsAndBassBandTogglesEnabledForTests() const noexcept;
    int getPreviewPitchPointCountForTest() const noexcept;
    int getPreviewPitchRebuildsForTest() const noexcept { return previewPitchRebuilds; }
    bool didExtractOffMessageThreadForTest() const noexcept
    {
        return extractionOffMessageThread.load (std::memory_order_acquire);
    }

    /** Sketch seams. */
    bool isSketchMode() const noexcept { return sketchMode; }
    std::vector<SketchSection> getSectionsForTest() const { return sections; }
    void clickSectionForTest(int index);
    bool splitSectionForTest(int section, int bar);
    bool mergeSectionForTest(int section);
    bool pressTempoButtonForTest(const juce::String& label);
    void setFeelForTest(int index);
    juce::String getPreviewButtonTextForTest() const { return previewButton.getButtonText(); }
    void pressPreviewForTest();
    void waitForPreviewForTest();
    juce::String getTitleTextForTest() const { return titleLabel.getText(); }
    juce::String getCreateButtonTextForTest() const { return buildBandButton.getButtonText(); }
    juce::String getTempoBadgeTextForTest() const { return tempoBadge.getText(); }
    bool isApplyTempoOnForTest() const noexcept { return applyTempoToggle.getToggleState(); }
    bool isMuteMelodyOnForTest() const noexcept { return muteMelodyToggle.getToggleState(); }
    bool isWriteSectionsOnForTest() const noexcept { return writeSectionsToggle.getToggleState(); }
    bool isWriteSectionsEnabledForTest() const noexcept { return writeSectionsToggle.isEnabled(); }
    juce::String getWriteSectionsTooltipForTest() { return writeSectionsToggle.getTooltip(); }

private:
    void timerCallback() override;
    void applyThemeColours();
    void stopWorker();
    void onWorkerCompleted();
    void showResult(const AudioToMidiResult& res);
    void requestResegment();
    void runResegment();
    void updateNoteControls();
    void syncBandToggles();
    void updateBandNote();
    void refreshSketchControls(const AudioToMidiResult& res);
    void replaceResultAndRefresh(const AudioToMidiResult& res);
    void applyTempoFactor(double factor);
    void applyDownbeatShift(int beats);
    void ensurePreviewAudio();
    void togglePreview();
    void startPreview();
    void stopPreview();
    void cycleSectionName(int index);
    bool splitSectionAt(int sectionIndex, int barIndex0);
    bool mergeSectionWithNext(int sectionIndex);
    int sectionIndexAt(juce::Point<int> position) const;
    void showSectionMenu(int index, juce::Point<int> screenPos);
    juce::String selectedBandFeel() const;
    SketchApplyOptions buildSketchApplyOptions() const;
    AudioToMidiOptions currentOptions() const;
    AudioToMidiApplyOptions buildApplyOptions(bool withBand, bool writeChords) const;
    bool executeApply(bool withBand, bool writeChords);
    AudioToMidiMode selectedMode() const;
    static int modeToComboId(AudioToMidiMode mode) noexcept;
    static juce::String formatChordsBarString(const AudioToMidiResult& res);

    AudioSession& session;
    te::EditItemID clipId;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;

    mutable std::mutex workerMutex;
    std::shared_ptr<std::atomic<bool>> aliveToken { std::make_shared<std::atomic<bool>>(true) };
    std::shared_ptr<std::atomic<std::uint64_t>> activeGeneration { std::make_shared<std::atomic<std::uint64_t>>(0) };
    std::shared_ptr<std::atomic<std::uint64_t>> resegmentGeneration { std::make_shared<std::atomic<std::uint64_t>>(0) };
    /** Reads the clip out of the Edit; stopped and joined before the Edit can be replaced. */
    std::unique_ptr<EditWorker> extractor;
    std::shared_ptr<std::atomic<bool>> currentCancelFlag { std::make_shared<std::atomic<bool>>(false) };
    std::shared_ptr<juce::WaitableEvent> currentJobDone;
    std::atomic<bool> analyzing { false };
    std::atomic<bool> workerDonePendingUi { false };
    std::atomic<bool> resultReady { false };
    std::atomic<bool> extractionOffMessageThread { false };
    AudioToMidiResult latestResult;
    float spinnerPhase = 0.0f;
    bool resegmentPending = false;
    juce::int64 resegmentRequestMs = 0;
    bool chordsEditedByUser = false;
    bool settingChordsText = false;
    bool sketchMode = false;
    /** Audio to MIDI alone: no band, feel or song-section controls, and "Create MIDI Track" is
        the main button. Hum to Band and Song Sketch keep them. */
    bool midiOnly = false;

    std::shared_ptr<const juce::AudioBuffer<float>> previewAudio;
    double previewAudioRate = 0.0;
    std::shared_ptr<std::atomic<std::uint64_t>> previewGeneration {
        std::make_shared<std::atomic<std::uint64_t>>(0)
    };
    std::atomic<bool> previewInFlight { false };

    std::vector<SketchSection> sections;
    std::vector<juce::Rectangle<int>> sectionBlockBounds;
    juce::Rectangle<int> previewNoteArea;
    double previewTotalSeconds = 0.0;
    double previewFirstDownbeat = 0.0;
    double previewBarLength = 1.0;

    juce::Label titleLabel;
    juce::Label clipNameLabel;
    juce::Label modeLabel;
    juce::ComboBox modeBox;
    juce::TextButton reanalyzeButton { "Re-Analyze" };

    juce::Label backendBadge;
    juce::Label tempoBadge;
    juce::Label keyBadge;
    juce::Label notesBadge;

    juce::TextButton halfTempoButton { "Half" };
    juce::TextButton doubleTempoButton { "Double" };
    juce::TextButton earlierButton { "Beat 1 Earlier" };
    juce::TextButton laterButton { "Beat 1 Later" };
    juce::Label feelLabel;
    juce::ComboBox feelBox;
    juce::ToggleButton writeSectionsToggle { "Write Sections" };
    juce::ToggleButton muteMelodyToggle { "Mute Melody Track" };
    juce::TextButton previewButton { "Preview" };

    juce::Rectangle<int> previewBounds;

    struct PreviewPitchPoint {
        float x = 0.0f;
        float y = 0.0f;
    };
    struct PreviewPitchCache {
        bool valid = false;
        std::uint64_t resultSerial = 0;
        juce::Rectangle<int> noteArea;
        int minPitch = 0;
        int maxPitch = 0;
        int pitchSpan = 0;
        double totalSeconds = 0.0;
        float rowH = 0.0f;
        float barH = 0.0f;
        std::vector<PreviewPitchPoint> points;
    };
    PreviewPitchCache pitchPreviewCache;
    std::uint64_t resultSerial = 0;
    int previewPitchRebuilds = 0;

    juce::Label sensitivityLabel;
    juce::Slider sensitivitySlider;
    juce::Label splitLabel;
    juce::Slider splitSlider;
    juce::Label quantizeLabel;
    juce::Slider quantizeSlider;

    juce::Label chordsLabel;
    juce::TextEditor chordsEditor;

    juce::ToggleButton applyTempoToggle { "Adapt Project Tempo" };
    juce::ToggleButton rubatoToggle { "Rubato Map" };
    juce::ToggleButton applyChordsToggle { "Apply Chords" };
    juce::ToggleButton pitchBendsToggle { "Pitch Bends" };

    juce::Label bandHeaderLabel;
    juce::ToggleButton drumsToggle { "Drums" };
    juce::ToggleButton bassToggle { "Bass" };
    juce::ToggleButton combinedBandToggle { "Drums and bass as one player" };
    juce::ToggleButton keysToggle { "Keys" };
    juce::ToggleButton guitarToggle { "Guitar" };
    juce::Label bandNoteLabel;

    juce::Label statusLabel;
    juce::TextButton cancelButton { "Cancel" };
    juce::TextButton applyMidiButton { "Apply MIDI Only" };
    juce::TextButton buildBandButton { "Create" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HumToBandDialog)
};

} // namespace kantus
