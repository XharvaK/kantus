#pragma once

#include "engine/StemSeparation.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace kantus {

class AudioSession;

/** Demucs stem separation panel: choose the stem count, model and output folder. */
class StemSeparationWindow final : public juce::Component,
                                   private juce::Timer {
public:
    StemSeparationWindow(AudioSession& session, NormaLookAndFeel& laf,
                         std::function<void()> onChanged = {});
    ~StemSeparationWindow() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    /** Starts one job through the same path as the Start button. */
    bool startSeparation(juce::String* error = nullptr);
    void cancelSeparation();

    /** Test seams: set the paths the panel would use. */
    void setPythonPathForTests(const juce::File& file);
    void setScriptPathForTests(const juce::File& file);
    void setOutputDirForTests(const juce::File& folder);
    void resolvePythonForTests();

    juce::String getStatusText() const { return status.getText(); }
    bool isRunning() const;

    /** Ends the session's shared sidecar client (U4-09), cancelling any job. Call it after
        the window is gone and before the Edit it was made for is replaced or destroyed. */
    static void releaseSharedClient();

    /** Test seams for the shared client and the Python lookup (GAP-9, U4-09). */
    const StemSeparationClient* getClientForTest() const noexcept { return client; }
    juce::File getPythonPathForTest() const { return pythonPath; }

    /** Test hooks for the progress timer (P4 finding U3-15). */
    void setSimulatedJobForTests(bool running, double progressValue);
    void runTimerForTest() { timerCallback(); }
    bool isTimerRunningForTest() const { return isTimerRunning(); }

    /** Message-thread counters for the progress repaint gate (P4 finding U3-15). */
    struct PaintCounters {
        int timerTicks = 0;
        int progressRepaints = 0;

        void reset() noexcept
        {
            timerTicks = 0;
            progressRepaints = 0;
        }
    };
    static PaintCounters& paintCountersForTest() noexcept;

private:
    void applyThemeColours();
    void timerCallback() override;
    void choosePython();
    void chooseOutputFolder();
    void refreshPathLabels();
    /** True when the splitter and its Python are there. */
    bool isSetUp() const;
    void setStatus(const juce::String& text);
    void requestProgressRepaint();

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;
    /** Borrowed from the session-lifetime holder in StemSeparationWindow.cpp (U4-09). */
    StemSeparationClient* client = nullptr;

    juce::File pythonPath;
    juce::File scriptPath;
    juce::File outputDir;

    juce::Label summary;
    juce::Label presetLabel;
    juce::Label modelLabel;
    juce::Label outputLabel;
    juce::Label outputPath;
    juce::Label setupLabel;
    juce::Label status;
    juce::ComboBox presetBox;
    juce::ComboBox modelBox;
    juce::TextButton choosePythonButton { "Choose Python..." };
    juce::TextButton chooseOutputButton { "Change..." };
    juce::TextButton startButton { "Split" };
    juce::TextButton cancelButton { "Stop" };
    double progress = 0.0;
    juce::ProgressBar progressBar { progress };

    std::unique_ptr<juce::FileChooser> chooser;
    /** Simulated job for the headless timer test; a real client always wins (P4 U3-15). */
    bool simulatedJob = false;
    bool simulatedRunning = false;
    double simulatedProgress = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StemSeparationWindow)
};

} // namespace kantus
