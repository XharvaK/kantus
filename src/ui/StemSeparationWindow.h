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

    juce::String getStatusText() const { return status.getText(); }
    bool isRunning() const;

private:
    void applyThemeColours();
    void timerCallback() override;
    void choosePython();
    void chooseOutputFolder();
    void refreshPathLabels();
    void setStatus(const juce::String& text);

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;
    std::unique_ptr<StemSeparationClient> client;

    juce::File pythonPath;
    juce::File scriptPath;
    juce::File outputDir;

    juce::Label title;
    juce::Label pythonLabel;
    juce::Label scriptLabel;
    juce::Label outputLabel;
    juce::Label presetLabel;
    juce::Label modelLabel;
    juce::Label status;
    juce::ComboBox presetBox;
    juce::ComboBox modelBox;
    juce::TextButton choosePythonButton { "Choose Python..." };
    juce::TextButton chooseOutputButton { "Choose Folder..." };
    juce::TextButton startButton { "Start" };
    juce::TextButton cancelButton { "Cancel" };
    double progress = 0.0;
    juce::ProgressBar progressBar { progress };

    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StemSeparationWindow)
};

} // namespace kantus
