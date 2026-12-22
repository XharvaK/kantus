#pragma once

#include "engine/AudioToMidiEngine.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/SongSketch.h"
#include "ui/KantusIcons.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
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
    "Make a song from your hum" or "from your beat", and the notes section of the Convert Audio
    window. What is clearly a beat is taken as one, and what may be one is only said to be;
    one button changes it over and back.

    Top to bottom: what Kantus heard (the voice, the notes, the chords, tempo, key and length),
    who plays along, what it should feel like, and one button. Everything else is behind
    "Fine-tune"; the notes section is all fine-tuning, so there it is always open.

    Runs ONNX / DSP analysis asynchronously off the UI thread and applies notes, tempo map, chords,
    sections and the Magenta players inside a single undoable step. The user picks the mode; the
    analysis only suggests another one in the status line. Sensitivity and Note Split re-segment
    the cached pitch frames live, without re-analysing.
*/
class HumToBandDialog final : public juce::Component,
                              private juce::Timer {
public:
    HumToBandDialog(AudioSession& session,
                    te::EditItemID clipId,
                    AudioToMidiMode initialMode,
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

    /** "Hum again": the owner closes this window and records a new hum in place of this one. */
    std::function<void()> onHumAgain;

    /** Shows or hides the settings behind "Fine-tune"; the window grows and shrinks with them. */
    void setFineTuneOpen(bool open);
    bool isFineTuneOpen() const noexcept { return fineTuneOpen; }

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
    /** Test seam: the request the dialog would send with its current toggles. */
    AudioToMidiApplyOptions buildApplyOptionsForTests(bool withBand = true, bool writeChords = true) const;
    /** Test seam: sets the band toggles and applies the combined-player rules and note. */
    void setBandTogglesForTests(bool drumsOn, bool bassOn, bool combinedOn, bool keysOn, bool guitarOn);
    juce::String getBandNoteTextForTests() const;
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
    void pressFeelChipForTest(int index);
    juce::String getFeelTextForTest() const { return feelEditor.getText(); }
    void pressHumAgainForTest() { humAgainButton.onClick(); }
    juce::String getPreviewButtonTextForTest() const { return previewButton.getLabelText(); }
    void pressPreviewForTest();
    void waitForPreviewForTest();
    juce::String getCreateButtonTextForTest() const { return buildBandButton.getButtonText(); }
    juce::String getTempoTextForTest() const { return tempoValue.getText(); }
    juce::String getLengthTextForTest() const { return lengthValue.getText(); }
    bool isApplyTempoOnForTest() const noexcept { return applyTempoToggle.getToggleState(); }
    juce::String getKindTextForTest() const { return kindLabel.isVisible() ? kindLabel.getText() : juce::String(); }
    bool pressKindButtonForTest();
    juce::String getKeyTextForTest() const { return keyCaption.getText() + " " + keyValue.getText(); }
    bool isMuteMelodyOnForTest() const noexcept { return muteMelodyToggle.getToggleState(); }
    bool isWriteSectionsOnForTest() const noexcept { return writeSectionsToggle.getToggleState(); }
    bool isWriteSectionsEnabledForTest() const noexcept { return writeSectionsToggle.isEnabled(); }
    juce::String getWriteSectionsTooltipForTest() { return writeSectionsToggle.getTooltip(); }

private:
    class ChoiceChip;
    class FineTuneButton;

    void timerCallback() override;
    void applyThemeColours();
    void stopWorker();
    void onWorkerCompleted();
    void showResult(const AudioToMidiResult& res);
    void requestResegment();
    void runResegment();
    void updateNoteControls();
    /** The recording is taken as a beat: the kit plays it, and there is no key and no melody. */
    bool isBeat() const;
    /** Takes a recording that is clearly a beat as one, unless someone chose. True when it did. */
    bool takeAsBeat(const AudioToMidiResult& res);
    bool kindChosen = false;  ///< someone said what it is
    bool tookAsBeat = false;  ///< Kantus did
    /** Everything that reads differently for a beat and for a hum. */
    void kindChanged();
    void updateKindRow();
    std::array<ChoiceChip*, 4> bandChips() const;
    bool drumsAndBassShareAPlayer() const;
    void updateBandNote();
    void updateFeelChips();
    void updateVisibility();
    void showHeard(const AudioToMidiResult& res);
    void showListening(bool playing);
    void paintWaveform(juce::Graphics& g, juce::Rectangle<int> area, double totalSeconds);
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
    SketchApplyOptions buildSketchApplyOptions() const;
    AudioToMidiOptions currentOptions() const;
    AudioToMidiApplyOptions buildApplyOptions(bool withBand, bool writeChords) const;
    bool executeApply(bool withBand, bool writeChords);
    AudioToMidiMode selectedMode() const;
    static int modeToComboId(AudioToMidiMode mode) noexcept;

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
    bool resegmentPending = false;
    juce::int64 resegmentRequestMs = 0;
    bool chordsEditedByUser = false;
    bool settingChordsText = false;
    bool sketchMode = false;
    /** Audio to MIDI alone: no band, feel or song-section controls, and "Make the notes" is
        the main button. */
    bool midiOnly = false;
    bool fineTuneOpen = false;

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

    juce::Label tempoCaption, tempoValue;
    juce::Label keyCaption, keyValue;
    juce::Label lengthCaption, lengthValue;
    juce::Label notesCaption, notesValue;
    juce::TextButton halfTempoButton { "Half" };
    juce::TextButton doubleTempoButton { "Double" };
    juce::Label kindLabel;
    juce::TextButton kindButton;
    VectorIconButton previewButton;
    juce::TextButton humAgainButton { "Hum again" };

    juce::Label bandHeaderLabel;
    std::unique_ptr<ChoiceChip> drumsChip, bassChip, keysChip, guitarChip;
    juce::Label bandNoteLabel;

    juce::Label feelLabel;
    juce::TextEditor feelEditor;
    juce::OwnedArray<ChoiceChip> feelChips;

    juce::Label modeLabel;
    juce::ComboBox modeBox;
    juce::TextButton reanalyzeButton { "Listen to it again" };
    juce::TextButton earlierButton { "Beat 1 left" };
    juce::TextButton laterButton { "Beat 1 right" };
    juce::ToggleButton writeSectionsToggle { "Add sections" };
    juce::ToggleButton muteMelodyToggle { "Keep my hum, silence the notes" };

    juce::Rectangle<int> footerBounds;
    juce::Rectangle<int> fineTuneBounds;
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

    /** The loudest sample of each pixel column of the recording. */
    struct WaveformCache {
        std::shared_ptr<const juce::AudioBuffer<float>> audio;
        int width = 0;
        double totalSeconds = 0.0;
        float loudest = 0.0f;
        std::vector<float> peaks;
    };
    WaveformCache waveformCache;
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

    juce::ToggleButton applyTempoToggle { "Use this tempo for the song" };
    juce::ToggleButton rubatoToggle { "Follow my tempo beat by beat" };
    juce::ToggleButton applyChordsToggle { "Add the chords" };
    juce::ToggleButton pitchBendsToggle { "Keep the slides" };

    juce::ToggleButton combinedBandToggle { "Drums and bass by one player" };

    juce::Label statusLabel;
    std::unique_ptr<FineTuneButton> fineTuneButton;
    juce::TextButton applyMidiButton { "Only the notes" };
    juce::TextButton buildBandButton { "Make the song" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HumToBandDialog)
};

} // namespace kantus
