#pragma once

#include "engine/AudioToMidiEngine.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

namespace kantus {

class AudioSession;
namespace te = tracktion;

/**
    Verification dialog for Audio-to-MIDI transcription and 1-click Hum-to-Band creation.
    Runs ONNX / DSP analysis asynchronously off the UI thread, renders a mini piano-roll
    and chord strip preview, and applies notes, tempo/rubato map, chords, and Komites
    backing tracks inside a single undoable step.
*/
class HumToBandDialog final : public juce::Component,
                              private juce::Timer {
public:
    HumToBandDialog(AudioSession& session,
                    te::EditItemID clipId,
                    AudioToMidiMode initialMode,
                    bool focusBackingBand,
                    NormaLookAndFeel& laf,
                    std::function<void()> onChanged = {});
    ~HumToBandDialog() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    void startAnalysis();
    bool isAnalyzing() const noexcept { return analyzing.load(std::memory_order_acquire); }
    bool hasResult() const noexcept { return resultReady.load(std::memory_order_acquire); }
    AudioToMidiResult getResult() const;

    bool applyMidiOnly();
    bool applyBackingBand();
    void closeDialog();

    juce::String getStatusText() const { return statusLabel.getText(); }

private:
    void timerCallback() override;
    void applyThemeColours();
    void stopWorker();
    void onWorkerCompleted();
    bool executeApply(bool withBand);
    AudioToMidiMode selectedMode() const;
    static int modeToComboId(AudioToMidiMode mode) noexcept;
    static juce::String formatChordsBarString(const AudioToMidiResult& res);

    AudioSession& session;
    te::EditItemID clipId;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;

    mutable std::mutex workerMutex;
    std::thread workerThread;
    std::atomic<bool> cancelFlag { false };
    std::atomic<bool> analyzing { false };
    std::atomic<bool> workerDonePendingUi { false };
    std::atomic<bool> resultReady { false };
    AudioToMidiResult latestResult;
    float spinnerPhase = 0.0f;

    juce::Label titleLabel;
    juce::Label clipNameLabel;
    juce::Label modeLabel;
    juce::ComboBox modeBox;
    juce::TextButton reanalyzeButton { "Re-Analyze" };

    juce::Label backendBadge;
    juce::Label tempoBadge;
    juce::Label keyBadge;
    juce::Label notesBadge;

    juce::Rectangle<int> previewBounds;

    juce::Label chordsLabel;
    juce::TextEditor chordsEditor;

    juce::ToggleButton applyTempoToggle { "Apply Tempo" };
    juce::ToggleButton rubatoToggle { "Rubato Map" };
    juce::ToggleButton applyChordsToggle { "Apply Chords" };
    juce::ToggleButton pitchBendsToggle { "Pitch Bends" };
    juce::Label quantizeLabel;
    juce::Slider quantizeSlider;

    juce::Label bandHeaderLabel;
    juce::Label genreLabel;
    juce::ComboBox genreBox;
    juce::ToggleButton drummerToggle { "Drummer" };
    juce::ToggleButton bassToggle { "Bass" };
    juce::ToggleButton keysToggle { "Keys" };
    juce::ToggleButton guitarToggle { "Guitar" };
    juce::ToggleButton percussionToggle { "Perc" };
    juce::ToggleButton stringsToggle { "Strings" };
    juce::ToggleButton hornsToggle { "Horns" };

    juce::Label statusLabel;
    juce::TextButton cancelButton { "Cancel" };
    juce::TextButton applyMidiButton { "Apply MIDI Only" };
    juce::TextButton buildBandButton { "Build Backing Band" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HumToBandDialog)
};

} // namespace kantus
