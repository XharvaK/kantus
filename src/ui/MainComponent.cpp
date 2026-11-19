#include "ui/MainComponent.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "engine/TempoMapController.h"

#include <algorithm>
#include <cmath>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <dwmapi.h>
#endif

namespace kantus {

namespace {

int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
}

constexpr const char* kLibraryPatchNames[5] = {
    "Bright Vocal (PodMic)",
    "Warm Lead Vocal",
    "Podcast Dry Chain",
    "Classic Electric Piano",
    "Studio Grand (SFZ)"
};

void enableDarkTitleBarOnWindow(juce::Component& window)
{
#if JUCE_WINDOWS
    if (auto* peer = window.getPeer()) {
        if (auto hwnd = reinterpret_cast<HWND>(peer->getNativeHandle())) {
            const BOOL dark = TRUE;
            constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
            constexpr DWORD kDwmwaUseImmersiveDarkModeLegacy = 19;
            if (FAILED(DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkMode, &dark, sizeof(dark))))
                DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkModeLegacy, &dark, sizeof(dark));
        }
    }
#else
    juce::ignoreUnused(window);
#endif
}

class SettingsDialogWindow final : public juce::DialogWindow {
public:
    SettingsDialogWindow(const juce::String& title,
                         juce::Colour bg,
                         std::function<void()> onCloseCallback)
        : juce::DialogWindow(title, bg, true, true),
          onClose(std::move(onCloseCallback))
    {
    }

    void closeButtonPressed() override
    {
        if (onClose)
            onClose();
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey) {
            closeButtonPressed();
            return true;
        }
        return juce::DialogWindow::keyPressed(key);
    }

private:
    std::function<void()> onClose;
};

class DetachedPaneWindow final : public juce::DocumentWindow {
public:
    DetachedPaneWindow(const juce::String& title,
                       juce::Colour bg,
                       juce::Component& nonOwnedContent,
                       int defaultW,
                       int defaultH,
                       std::function<void()> onCloseCallback)
        : juce::DocumentWindow(title, bg, juce::DocumentWindow::allButtons),
          onClose(std::move(onCloseCallback))
    {
        setUsingNativeTitleBar(true);
        setContentNonOwned(&nonOwnedContent, false);
        setResizable(true, true);
        centreWithSize(defaultW, defaultH);
        setVisible(true);
        enableDarkTitleBarOnWindow(*this);
    }

    ~DetachedPaneWindow() override
    {
        clearContentComponent();
    }

    void closeButtonPressed() override
    {
        if (onClose)
            onClose();
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey) {
            closeButtonPressed();
            return true;
        }
        return juce::DocumentWindow::keyPressed(key);
    }

private:
    std::function<void()> onClose;
};

} // namespace

MainComponent::MainComponent(AudioSession& audioSession)
    : session(audioSession)
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    setupControls();
    setupSubViews();
    syncFromSession();
    setSize(px(norma::core::space::s48 * 30.0f), px(norma::core::space::s48 * 18.75f));
    lastSafetyTickMs = juce::Time::currentTimeMillis();
    updateWindowTitle();
    startTimerHz(30);
}

MainComponent::~MainComponent()
{
    stopTimer();
    mixerPopOutWindow.reset();
    pianoRollPopOutWindow.reset();
    builtInPluginWindow.reset();
    settingsWindow.reset();
    inlineEqOverlayView.reset();
    arrangeView.reset();
    inspectorTrackStrip.reset();
    inspectorMasterStrip.reset();
    mixerView.reset();
    pianoRollView.reset();
    setLookAndFeel(nullptr);
}

te::AudioTrack* MainComponent::getTrackAt(int trackIndex) const
{
    const auto tracks = te::getAudioTracks(session.getEdit());
    if (trackIndex >= 0 && trackIndex < tracks.size())
        return tracks.getUnchecked(trackIndex);
    return nullptr;
}

void MainComponent::setupControls()
{
    auto configureControlBarToggle = [this](juce::TextButton& btn, const juce::String& tooltip) {
        btn.setClickingTogglesState(true);
        btn.setTooltip(tooltip);
        btn.setWantsKeyboardFocus(false);
        addAndMakeVisible(btn);
    };

    configureControlBarToggle(libraryBtn, "Library (Y)");
    configureControlBarToggle(inspectorBtn, "Inspector (I)");
    configureControlBarToggle(mixerBtn, "Mixer (X)");
    configureControlBarToggle(editorBtn, "Piano Roll Editor (E)");

    libraryBtn.onClick = [this] { toggleLibraryPane(); };
    inspectorBtn.onClick = [this] { toggleInspectorPane(); };
    mixerBtn.onClick = [this] { toggleMixerPane(); };
    editorBtn.onClick = [this] { toggleEditorPane(); };

    for (auto* btn : { &rewindBtn, &playBtn, &recordBtn, &cycleBtn, &clickBtn, &lowLatencyBtn, &settingsBtn }) {
        btn->setWantsKeyboardFocus(false);
        addAndMakeVisible(btn);
    }

    rewindBtn.setTooltip("Return to Start (Return)");
    playBtn.setTooltip("Play / Stop (Space)");
    recordBtn.setTooltip("Record (R)");
    cycleBtn.setTooltip("Cycle (C)");
    clickBtn.setTooltip("Metronome Click (K)");
    lowLatencyBtn.setTooltip("Low Latency Monitoring Mode");
    settingsBtn.setTooltip("Audio & MIDI Settings (Ctrl+,)");

    rewindBtn.onClick = [this] {
        session.rewindToStart();
        syncFromSession();
    };
    playBtn.onClick = [this] {
        session.togglePlay();
        syncFromSession();
    };
    recordBtn.onClick = [this] {
        session.toggleRecord();
        syncFromSession();
    };
    cycleBtn.onClick = [this] {
        session.toggleCycle();
        syncFromSession();
    };
    clickBtn.onClick = [this] {
        session.toggleMetronome();
        syncFromSession();
    };
    lowLatencyBtn.onClick = [this] {
        session.toggleLowLatencyMode();
        syncFromSession();
    };
    settingsBtn.onClick = [this] { openAudioMidiSettings(); };

    // Library VST3 scan action button
    scanVst3Btn.setWantsKeyboardFocus(false);
    scanVst3Btn.setTooltip("Scan installed VST3 instruments and audio effects in background");
    scanVst3Btn.onClick = [this] {
        if (session.getPluginHostManager().isScanning())
            return;
        scanVst3Btn.setButtonText("Scanning VST3...");
        juce::Component::SafePointer<MainComponent> safeThis(this);
        session.getPluginHostManager().startAsyncScan([safeThis](int count, bool done) {
            if (safeThis == nullptr)
                return;
            if (done) {
                safeThis->scanVst3Btn.setButtonText("VST3 Ready (" + juce::String(count) + ")");
                safeThis->syncFromSession();
            } else {
                safeThis->scanVst3Btn.setButtonText("Scanning (" + juce::String(count) + ")...");
            }
        });
    };
    addChildComponent(scanVst3Btn);

    // Bottom pane header controls
    for (auto* btn : { &bottomMixerTabBtn, &bottomEditorTabBtn, &bottomPopOutBtn }) {
        btn->setWantsKeyboardFocus(false);
        addChildComponent(btn);
    }
    bottomMixerTabBtn.onClick = [this] {
        activeBottomTab = BottomTab::mixer;
        updatePaneButtonStates();
        resized();
        repaint();
    };
    bottomEditorTabBtn.onClick = [this] {
        activeBottomTab = BottomTab::editor;
        updatePaneButtonStates();
        resized();
        repaint();
    };
    bottomPopOutBtn.setTooltip("Pop out active dock window (Ctrl+2 Mixer / Ctrl+4 Piano Roll)");
    bottomPopOutBtn.onClick = [this] {
        if (activeBottomTab == BottomTab::mixer)
            popOutMixerWindow();
        else
            popOutPianoRollWindow();
    };
}

void MainComponent::setupSubViews()
{
    auto& edit = session.getEdit();
    auto& host = session.getPluginHostManager();
    auto& controller = session.getProjectController();

    // Arrange Timeline View
    arrangeView = std::make_unique<ArrangeTimelineComponent>(edit, controller, laf);
    arrangeView->onTrackSelected = [this](int trackIdx) {
        selectTrack(trackIdx);
    };
    arrangeView->onClipDoubleClicked = [this](te::Clip* clip) {
        if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip)) {
            if (pianoRollView != nullptr)
                pianoRollView->setTargetClip(midiClip);
            showBottomPane = true;
            activeBottomTab = BottomTab::editor;
            updatePaneButtonStates();
            resized();
            repaint();
        }
    };
    arrangeView->onEditChanged = [this] {
        syncFromSession();
    };
    addAndMakeVisible(*arrangeView);

    // Inspector Dual Channel Strips (Selected Track + Stereo Out)
    inspectorTrackStrip = std::make_unique<ChannelStripComponent>(edit, host, controller, laf, false);
    inspectorTrackStrip->setTrack(getTrackAt(selectedTrackIndex));
    inspectorTrackStrip->setSelected(true);
    inspectorTrackStrip->onOpenPluginEditor = [this](te::Plugin& plugin) {
        openPluginEditor(plugin);
    };
    inspectorTrackStrip->onTrackStateChanged = [this] {
        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();
        if (mixerView != nullptr)
            mixerView->refreshTracks();
        syncFromSession();
    };
    addAndMakeVisible(*inspectorTrackStrip);

    inspectorMasterStrip = std::make_unique<ChannelStripComponent>(edit, host, controller, laf, true);
    inspectorMasterStrip->onOpenPluginEditor = [this](te::Plugin& plugin) {
        openPluginEditor(plugin);
    };
    inspectorMasterStrip->onTrackStateChanged = [this] {
        if (mixerView != nullptr)
            mixerView->refreshTracks();
        syncFromSession();
    };
    addAndMakeVisible(*inspectorMasterStrip);

    // Docked / Pop-out Mixer View
    mixerView = std::make_unique<MixerViewComponent>(edit, host, controller, laf);
    mixerView->setTrackSelectedCallback([this](int trackIdx) {
        selectTrack(trackIdx);
    });
    mixerView->setOpenPluginEditorCallback([this](te::Plugin& plugin) {
        openPluginEditor(plugin);
    });
    mixerView->setPopOutCallback([this] {
        popOutMixerWindow();
    });
    addChildComponent(*mixerView);

    // Docked / Pop-out Piano Roll View
    pianoRollView = std::make_unique<PianoRollComponent>(edit, laf);
    pianoRollView->setPopOutCallback([this] {
        popOutPianoRollWindow();
    });
    pianoRollView->setPreviewNoteCallback([this](int midiNote, int velocity) {
        if (auto* t = getTrackAt(selectedTrackIndex)) {
            if (velocity > 0)
                t->playGuideNote(midiNote, te::MidiChannel(1), velocity, true, false, true);
            else
                t->turnOffGuideNotes();
        }
    });
    addChildComponent(*pianoRollView);

    updatePaneButtonStates();
}

void MainComponent::selectTrack(int trackIndex)
{
    const auto tracks = te::getAudioTracks(session.getEdit());
    if (tracks.isEmpty())
        return;

    selectedTrackIndex = std::clamp(trackIndex, 0, tracks.size() - 1);
    auto* track = tracks.getUnchecked(selectedTrackIndex);

    if (inspectorTrackStrip != nullptr) {
        inspectorTrackStrip->setTrack(track);
        inspectorTrackStrip->setSelected(true);
    }
    if (arrangeView != nullptr && arrangeView->getSelectedTrackIndex() != selectedTrackIndex) {
        arrangeView->setSelectedTrackIndex(selectedTrackIndex);
    }
    if (mixerView != nullptr) {
        mixerView->setSelectedTrackIndex(selectedTrackIndex);
    }
    if (pianoRollView != nullptr && track != nullptr) {
        if (ProjectController::isMidiTrack(*track))
            pianoRollView->setTargetTrack(track);
    }

    repaint(inspectorBounds);
}

void MainComponent::applyLibraryPatch(int patchIndex)
{
    selectedPatchIndex = std::clamp(patchIndex, 0, kNumLibraryPatches - 1);
    auto* track = getTrackAt(selectedTrackIndex);
    if (track == nullptr)
        return;

    auto& host = session.getPluginHostManager();

    if (selectedPatchIndex <= 2) {
        // Vocal audio chain patches
        auto* eq = track->pluginList.findFirstPluginOfType<ChannelEqPlugin>();
        if (eq == nullptr) {
            if (auto p = host.insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName))
                eq = dynamic_cast<ChannelEqPlugin*>(p.get());
        }
        auto* dyn = track->pluginList.findFirstPluginOfType<ChannelDynamicsPlugin>();
        if (dyn == nullptr) {
            if (auto p = host.insertBuiltInOnTrack(*track, ChannelDynamicsPlugin::xmlTypeName))
                dyn = dynamic_cast<ChannelDynamicsPlugin*>(p.get());
        }

        if (eq != nullptr) {
            eq->resetBands();
            ChannelEqPlugin::Band lowCut;
            lowCut.enabled = true;
            lowCut.type = ChannelEqPlugin::LowCut;
            lowCut.freqHz = (selectedPatchIndex == 0) ? 95.0f : (selectedPatchIndex == 1 ? 75.0f : 110.0f);
            lowCut.q = 0.707f;
            eq->setBand(0, lowCut);

            ChannelEqPlugin::Band air;
            air.enabled = true;
            air.type = ChannelEqPlugin::HighShelf;
            air.freqHz = 9500.0f;
            air.gainDb = (selectedPatchIndex == 0) ? 3.2f : (selectedPatchIndex == 1 ? 1.4f : 0.8f);
            air.q = 0.707f;
            eq->setBand(7, air);
        }

        if (dyn != nullptr) {
            dyn->setGateEnabled(selectedPatchIndex == 2);
            dyn->setCompEnabled(true);
            dyn->setThresholdDb(selectedPatchIndex == 2 ? -22.0f : -18.0f);
            dyn->setRatio(selectedPatchIndex == 2 ? 4.0f : 3.0f);
            dyn->setLimiterEnabled(true);
        }
    } else {
        // MIDI Instrument patches
        auto* starter = track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
        if (starter == nullptr) {
            if (auto p = host.insertBuiltInOnTrack(*track, StarterInstrumentPlugin::xmlTypeName, 0))
                starter = dynamic_cast<StarterInstrumentPlugin*>(p.get());
        }
        if (starter != nullptr) {
            starter->clearSfz();
            starter->setPreset(selectedPatchIndex == 3 ? 0 : 1);
        }
    }

    syncFromSession();
    repaint(libraryBounds);
}

void MainComponent::openPluginEditor(te::Plugin& plugin)
{
    if (inlineEqOverlayView != nullptr) {
        inlineEqOverlayView.reset();
        resized();
        repaint();
    }

    builtInPluginWindow.reset();
    if (auto win = createBuiltInEditorWindow(plugin, laf, this, [this] {
            builtInPluginWindow.reset();
            syncFromSession();
        })) {
        builtInPluginWindow = std::move(win);
        return;
    }

    pluginEditorWindows.openPluginEditorWindow(plugin, laf);
}

void MainComponent::popOutMixerWindow()
{
    if (mixerView == nullptr)
        return;

    if (mixerPopOutWindow != nullptr) {
        mixerPopOutWindow->toFront(true);
        return;
    }

    removeChildComponent(mixerView.get());
    mixerView->setVisible(true);

    const int winW = px(norma::core::space::s48 * 18.0f);
    const int winH = px(norma::core::space::s48 * 11.5f);

    mixerPopOutWindow = std::make_unique<DetachedPaneWindow>(
        juce::String::fromUTF8("Kantus \xc2\xb7 Mixer"),
        NormaLookAndFeel::colour(laf.theme().surface_chrome),
        *mixerView,
        winW,
        winH,
        [this] {
            if (mixerPopOutWindow != nullptr)
                mixerPopOutWindow->clearContentComponent();
            mixerPopOutWindow.reset();
            if (mixerView != nullptr)
                addChildComponent(*mixerView);
            updatePaneButtonStates();
            resized();
            repaint();
        });

    if (showBottomPane && activeBottomTab == BottomTab::mixer)
        showBottomPane = false;

    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::popOutPianoRollWindow()
{
    if (pianoRollView == nullptr)
        return;

    if (pianoRollPopOutWindow != nullptr) {
        pianoRollPopOutWindow->toFront(true);
        return;
    }

    removeChildComponent(pianoRollView.get());
    pianoRollView->setVisible(true);

    const int winW = px(norma::core::space::s48 * 20.0f);
    const int winH = px(norma::core::space::s48 * 12.0f);

    pianoRollPopOutWindow = std::make_unique<DetachedPaneWindow>(
        juce::String::fromUTF8("Kantus \xc2\xb7 Piano Roll"),
        NormaLookAndFeel::colour(laf.theme().surface_chrome),
        *pianoRollView,
        winW,
        winH,
        [this] {
            if (pianoRollPopOutWindow != nullptr)
                pianoRollPopOutWindow->clearContentComponent();
            pianoRollPopOutWindow.reset();
            if (pianoRollView != nullptr)
                addChildComponent(*pianoRollView);
            updatePaneButtonStates();
            resized();
            repaint();
        });

    if (showBottomPane && activeBottomTab == BottomTab::editor)
        showBottomPane = false;

    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::saveProjectInteractive()
{
    // Ctrl+S saves the main project file in place when it has one, otherwise Save As.
    saveProjectThen(nullptr);
}

void MainComponent::saveProjectThen(std::function<void()> onSuccess)
{
    const auto existing = session.getSessionSafety().getProjectFile();
    if (existing != juce::File{}) {
        performSaveToFile(existing, true, std::move(onSuccess));
        return;
    }

    projectFileChooser = std::make_unique<juce::FileChooser>(
        "Save Kantus Project Bundle (.kantus)",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Session.kantus"),
        "*.kantus");

    juce::Component::SafePointer<MainComponent> safeThis(this);
    projectFileChooser->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectDirectories,
        [safeThis, onSuccess = std::move(onSuccess)](const juce::FileChooser& chooser) {
            if (safeThis == nullptr)
                return;
            auto target = chooser.getResult();
            if (target == juce::File{})
                return; // cancelled: the caller must not continue

            if (!target.getFileName().endsWithIgnoreCase(".kantus"))
                target = target.withFileExtension(".kantus");

            safeThis->performSaveToFile(target, true, onSuccess);
        });
}

void MainComponent::performSaveToFile(const juce::File& target, bool markSaved, std::function<void()> onSuccess)
{
    auto& controller = session.getProjectController();
    auto& safety = session.getSessionSafety();

    const bool isPlainEdit = !target.isDirectory() && target.hasFileExtension("tracktionedit");
    const bool ok = isPlainEdit ? controller.writeEditFile(target, markSaved)
                                : controller.writeProjectBundle(target, markSaved);

    if (!ok) {
        showSaveFailure(target);
        return;
    }

    safety.setProjectFile(target);

    if (markSaved)
        safety.markSaved();

    updateWindowTitle();
    repaint();

    if (onSuccess)
        onSuccess();
}

void MainComponent::showSaveFailure(const juce::File& target)
{
    juce::AlertWindow::showAsync(
        juce::MessageBoxOptions()
            .withIconType(juce::MessageBoxIconType::WarningIcon)
            .withTitle("Save failed")
            .withMessage("Kantus could not write the project file:\n\n" + target.getFullPathName()
                         + "\n\nThe project on disk was not changed.")
            .withButton("OK", 1),
        nullptr);
}

juce::String MainComponent::getProjectDisplayName() const
{
    const auto file = session.getSessionSafety().getProjectFile();
    return file != juce::File{} ? file.getFileNameWithoutExtension()
                                : juce::String(SessionSafety::kUntitledProjectName);
}

void MainComponent::confirmDiscardChanges(const juce::String& actionLabel, std::function<void()> onProceed)
{
    auto& safety = session.getSessionSafety();
    if (!safety.isDirty()) {
        if (onProceed)
            onProceed();
        return;
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    const auto options = juce::MessageBoxOptions()
        .withIconType(juce::MessageBoxIconType::QuestionIcon)
        .withTitle("Unsaved changes")
        .withMessage("Save changes to \"" + getProjectDisplayName() + "\" before " + actionLabel + "?")
        .withButton("Save", 1)
        .withButton("Do not save", 2)
        .withButton("Cancel", 0);

    juce::AlertWindow::showAsync(options, [safeThis, onProceed = std::move(onProceed)](int result) {
        if (safeThis == nullptr)
            return;

        if (result == 1) {
            safeThis->saveProjectThen(onProceed);
        } else if (result == 2) {
            safeThis->session.getSessionSafety().discardUnsavedChanges();
            safeThis->updateWindowTitle();
            if (onProceed)
                onProceed();
        }
        // 0 (Cancel) and -1 (dismissed) keep the session as it is.
    });
}

void MainComponent::newProject()
{
    juce::Component::SafePointer<MainComponent> safeThis(this);
    confirmDiscardChanges("creating a new project", [safeThis] {
        if (safeThis == nullptr)
            return;

        safeThis->session.getProjectController().resetToEmptyProject(safeThis->session.getPluginHostManager());
        safeThis->session.getSessionSafety().setProjectFile({});
        safeThis->session.getSessionSafety().markClean();
        safeThis->refreshViewsAfterDocumentChange(true);
        safeThis->updateWindowTitle();
    });
}

void MainComponent::chooseAndOpenProject()
{
    projectFileChooser = std::make_unique<juce::FileChooser>(
        "Open Kantus Project Bundle (.kantus)",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.kantus;*.tracktionedit");

    juce::Component::SafePointer<MainComponent> safeThis(this);
    projectFileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectDirectories,
        [safeThis](const juce::FileChooser& chooser) {
            if (safeThis == nullptr)
                return;
            const auto target = chooser.getResult();
            if (target == juce::File{})
                return;

            if (auto loaded = safeThis->session.getProjectController().loadProjectBundle(target)) {
                safeThis->session.replaceEdit(std::move(loaded));
                safeThis->session.getSessionSafety().setProjectFile(target);
                safeThis->session.getSessionSafety().markClean();
                safeThis->refreshViewsAfterDocumentChange(true);

                const auto recovery = SessionSafety::findRecovery(target);
                if (recovery.isValid())
                    safeThis->promptForRecovery(recovery, nullptr);
            }
        });
}

void MainComponent::openProjectInteractive()
{
    juce::Component::SafePointer<MainComponent> safeThis(this);
    confirmDiscardChanges("opening another project", [safeThis] {
        if (safeThis != nullptr)
            safeThis->chooseAndOpenProject();
    });
}

void MainComponent::promptForRecovery(const SessionSafety::RecoveryInfo& info, std::function<void()> afterChoice)
{
    if (recoveryPromptActive)
        return;

    recoveryPromptActive = true;

    juce::Component::SafePointer<MainComponent> safeThis(this);
    const auto projectName = info.hasProjectFile ? info.projectFile.getFileNameWithoutExtension()
                                                 : juce::String(SessionSafety::kUntitledProjectName);

    const auto options = juce::MessageBoxOptions()
        .withIconType(juce::MessageBoxIconType::QuestionIcon)
        .withTitle("Recover autosave")
        .withMessage("An autosave newer than the project was found for \"" + projectName + "\".\n\nAutosave time: "
                     + info.autosaveTime.formatted("%Y-%m-%d %H:%M:%S")
                     + "\n\nRecover the autosave?")
        .withButton("Recover", 1)
        .withButton("Discard", 2);

    juce::AlertWindow::showAsync(options, [safeThis, info, afterChoice = std::move(afterChoice)](int result) {
        if (safeThis == nullptr)
            return;

        safeThis->recoveryPromptActive = false;

        if (result == 1) {
            if (auto loaded = safeThis->session.getProjectController().loadProjectBundle(info.autosaveFile)) {
                safeThis->session.replaceEdit(std::move(loaded));
                safeThis->session.getSessionSafety().setProjectFile(info.projectFile);
                safeThis->session.getSessionSafety().markEdited();
                safeThis->refreshViewsAfterDocumentChange(true);
                safeThis->updateWindowTitle();
            }
        } else {
            if (info.autosaveFile.isDirectory())
                info.autosaveFile.deleteRecursively();
            else if (info.autosaveFile.existsAsFile())
                info.autosaveFile.deleteFile();
        }

        if (afterChoice)
            afterChoice();
    });
}

void MainComponent::checkForRecoveryOnStartup()
{
    const auto pending = SessionSafety::findPendingStartupRecovery();
    if (pending.isValid())
        promptForRecovery(pending, nullptr);
}

void MainComponent::requestApplicationQuit()
{
    if (quitPromptActive)
        return;

    auto& safety = session.getSessionSafety();

    if (!safety.isDirty()) {
        safety.markSessionClean();
        if (auto* app = juce::JUCEApplication::getInstance())
            app->quit();
        return;
    }

    quitPromptActive = true;

    juce::Component::SafePointer<MainComponent> safeThis(this);
    const auto options = juce::MessageBoxOptions()
        .withIconType(juce::MessageBoxIconType::QuestionIcon)
        .withTitle("Unsaved changes")
        .withMessage("Save changes to \"" + getProjectDisplayName() + "\" before closing?")
        .withButton("Save", 1)
        .withButton("Do not save", 2)
        .withButton("Cancel", 0);

    juce::AlertWindow::showAsync(options, [safeThis](int result) {
        if (safeThis == nullptr)
            return;

        safeThis->quitPromptActive = false;

        if (result == 1) {
            safeThis->saveProjectThen([safeThis] {
                if (safeThis == nullptr)
                    return;
                safeThis->session.getSessionSafety().markSessionClean();
                if (auto* app = juce::JUCEApplication::getInstance())
                    app->quit();
            });
        } else if (result == 2) {
            safeThis->session.getSessionSafety().discardUnsavedChanges();
            if (auto* app = juce::JUCEApplication::getInstance())
                app->quit();
        }
    });
}

void MainComponent::refreshViewsAfterDocumentChange(bool selectFirstTrack)
{
    inlineEqOverlayView.reset();
    builtInPluginWindow.reset();

    auto& newEdit = session.getEdit();
    if (arrangeView != nullptr)
        arrangeView->setEdit(newEdit);
    if (inspectorTrackStrip != nullptr)
        inspectorTrackStrip->setEdit(newEdit);
    if (inspectorMasterStrip != nullptr)
        inspectorMasterStrip->setEdit(newEdit);
    if (mixerView != nullptr)
        mixerView->setEdit(newEdit);
    if (pianoRollView != nullptr)
        pianoRollView->setEdit(newEdit);

    if (selectFirstTrack)
        selectTrack(0);

    syncFromSession();
}

void MainComponent::updateWindowTitle()
{
    const auto title = session.getSessionSafety().getDocumentTitle();
    if (title == lastWindowTitle)
        return;

    lastWindowTitle = title;
    setName(title);

    if (auto* top = getTopLevelComponent())
        if (auto* window = dynamic_cast<juce::DocumentWindow*>(top))
            window->setName(title);
}

void MainComponent::exportWavInteractive()
{
    projectFileChooser = std::make_unique<juce::FileChooser>(
        "Bounce & Export Stereo WAV",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Kantus-Bounce.wav"),
        "*.wav");

    juce::Component::SafePointer<MainComponent> safeThis(this);
    projectFileChooser->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
        [safeThis](const juce::FileChooser& chooser) {
            if (safeThis == nullptr)
                return;
            auto target = chooser.getResult();
            if (target == juce::File{})
                return;
            if (!target.hasFileExtension(".wav"))
                target = target.withFileExtension(".wav");
            safeThis->session.getProjectController().exportWav(target);
        });
}

void MainComponent::updatePaneButtonStates()
{
    const auto& t = laf.theme();

    libraryBtn.setToggleState(showLibrary, juce::dontSendNotification);
    inspectorBtn.setToggleState(showInspector, juce::dontSendNotification);
    mixerBtn.setToggleState((showBottomPane && activeBottomTab == BottomTab::mixer) || mixerPopOutWindow != nullptr,
                            juce::dontSendNotification);
    editorBtn.setToggleState((showBottomPane && activeBottomTab == BottomTab::editor) || pianoRollPopOutWindow != nullptr,
                             juce::dontSendNotification);

    for (auto* btn : { &libraryBtn, &inspectorBtn, &mixerBtn, &editorBtn }) {
        btn->setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
        btn->setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));
    }

    scanVst3Btn.setVisible(showLibrary);

    if (inspectorTrackStrip != nullptr)
        inspectorTrackStrip->setVisible(showInspector);
    if (inspectorMasterStrip != nullptr)
        inspectorMasterStrip->setVisible(showInspector);

    bottomMixerTabBtn.setVisible(showBottomPane);
    bottomEditorTabBtn.setVisible(showBottomPane);
    bottomPopOutBtn.setVisible(false);
    bottomMixerTabBtn.setToggleState(activeBottomTab == BottomTab::mixer, juce::dontSendNotification);
    bottomEditorTabBtn.setToggleState(activeBottomTab == BottomTab::editor, juce::dontSendNotification);
    bottomMixerTabBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
    bottomEditorTabBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));

    if (mixerView != nullptr && mixerPopOutWindow == nullptr)
        mixerView->setVisible(showBottomPane && activeBottomTab == BottomTab::mixer);
    if (pianoRollView != nullptr && pianoRollPopOutWindow == nullptr)
        pianoRollView->setVisible(showBottomPane && activeBottomTab == BottomTab::editor);
}

void MainComponent::syncFromSession()
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    const bool playing = session.isPlaying();
    const bool recording = session.isRecording();
    const bool cycling = session.isCycleEnabled();
    const bool click = session.isMetronomeEnabled();
    const bool llm = session.isLowLatencyEnabled();

    playBtn.setButtonText(playing ? "||" : ">");
    playBtn.setToggleState(playing, juce::dontSendNotification);
    playBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.meterSafe));
    playBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));

    recordBtn.setToggleState(recording, juce::dontSendNotification);
    recordBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.record));
    recordBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));

    cycleBtn.setToggleState(cycling, juce::dontSendNotification);
    cycleBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.cycle));
    cycleBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));

    clickBtn.setToggleState(click, juce::dontSendNotification);
    clickBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
    clickBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));

    lowLatencyBtn.setToggleState(llm, juce::dontSendNotification);
    lowLatencyBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.monitor));
    lowLatencyBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));

    const auto tracks = te::getAudioTracks(session.getEdit());
    if (!tracks.isEmpty()) {
        selectedTrackIndex = std::clamp(selectedTrackIndex, 0, tracks.size() - 1);
    }

    if (inspectorTrackStrip != nullptr) {
        inspectorTrackStrip->setTrack(getTrackAt(selectedTrackIndex));
        inspectorTrackStrip->refreshFromTrack();
    }
    if (inspectorMasterStrip != nullptr)
        inspectorMasterStrip->refreshFromTrack();
    if (mixerView != nullptr)
        mixerView->setSelectedTrackIndex(selectedTrackIndex);
    if (arrangeView != nullptr)
        arrangeView->setSelectedTrackIndex(selectedTrackIndex);

    repaint();
}

void MainComponent::toggleLibraryPane()
{
    showLibrary = !showLibrary;
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::toggleInspectorPane()
{
    showInspector = !showInspector;
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::toggleMixerPane()
{
    if (mixerPopOutWindow != nullptr) {
        mixerPopOutWindow->closeButtonPressed();
        showBottomPane = true;
        activeBottomTab = BottomTab::mixer;
    } else if (showBottomPane && activeBottomTab == BottomTab::mixer) {
        showBottomPane = false;
    } else {
        showBottomPane = true;
        activeBottomTab = BottomTab::mixer;
    }
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::toggleEditorPane()
{
    if (pianoRollPopOutWindow != nullptr) {
        pianoRollPopOutWindow->closeButtonPressed();
        showBottomPane = true;
        activeBottomTab = BottomTab::editor;
    } else if (showBottomPane && activeBottomTab == BottomTab::editor) {
        showBottomPane = false;
    } else {
        showBottomPane = true;
        activeBottomTab = BottomTab::editor;
    }
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::openAudioMidiSettings()
{
    if (settingsWindow != nullptr) {
        settingsWindow->toFront(true);
        return;
    }

    auto* selector = new juce::AudioDeviceSelectorComponent(
        session.getJuceDeviceManager(),
        0, 32,
        1, 32,
        true,
        true,
        true,
        false);
    selector->setLookAndFeel(&laf);
    selector->setSize(px(norma::core::space::s48 * 11.0f), px(norma::core::space::s48 * 10.0f));

    settingsWindow = std::make_unique<SettingsDialogWindow>(
        "Audio & MIDI Settings",
        NormaLookAndFeel::colour(laf.theme().surface_chrome),
        [this] {
            settingsWindow.reset();
            syncFromSession();
        });

    settingsWindow->setLookAndFeel(&laf);
    settingsWindow->setContentOwned(selector, true);
    settingsWindow->centreAroundComponent(this, selector->getWidth(), selector->getHeight());
    settingsWindow->setResizable(true, false);
    settingsWindow->setVisible(true);
    enableDarkTitleBarOnWindow(*settingsWindow);
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    if (dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) != nullptr)
        return false;

    if (key == juce::KeyPress::escapeKey) {
        if (inlineEqOverlayView != nullptr) {
            inlineEqOverlayView.reset();
            resized();
            repaint();
            return true;
        }
        if (builtInPluginWindow != nullptr) {
            builtInPluginWindow.reset();
            return true;
        }
        if (settingsWindow != nullptr) {
            settingsWindow.reset();
            return true;
        }
        return false;
    }

    const auto mods = key.getModifiers();
    const juce::juce_wchar ch = juce::CharacterFunctions::toLowerCase(key.getTextCharacter());
    const int kc = key.getKeyCode();

    if (mods.isCommandDown()) {
        if (ch == ',' || kc == ',') {
            openAudioMidiSettings();
            return true;
        }
        if (ch == '2' || kc == '2') {
            popOutMixerWindow();
            return true;
        }
        if (ch == '4' || kc == '4') {
            popOutPianoRollWindow();
            return true;
        }
        if (ch == 't' || kc == 'T') {
            if (arrangeView != nullptr)
                arrangeView->splitAtPlayhead();
            return true;
        }
        if (ch == 'z' || kc == 'Z') {
            if (mods.isShiftDown())
                session.getProjectController().redo();
            else
                session.getProjectController().undo();
            if (arrangeView != nullptr)
                arrangeView->refreshFromEdit();
            if (mixerView != nullptr)
                mixerView->refreshTracks();
            if (pianoRollView != nullptr)
                pianoRollView->refreshFromClip();
            syncFromSession();
            updateWindowTitle();
            return true;
        }
        if (ch == 'y' || kc == 'Y') {
            session.getProjectController().redo();
            if (arrangeView != nullptr)
                arrangeView->refreshFromEdit();
            if (mixerView != nullptr)
                mixerView->refreshTracks();
            if (pianoRollView != nullptr)
                pianoRollView->refreshFromClip();
            syncFromSession();
            updateWindowTitle();
            return true;
        }
        if (ch == 's' || kc == 'S') {
            saveProjectInteractive();
            return true;
        }
        if (ch == 'n' || kc == 'N') {
            newProject();
            return true;
        }
        if (ch == 'o' || kc == 'O') {
            openProjectInteractive();
            return true;
        }
        if (mods.isShiftDown() && (ch == 'e' || kc == 'E')) {
            exportWavInteractive();
            return true;
        }
    }

    if (!mods.isAnyModifierKeyDown()) {
        if (key == juce::KeyPress::spaceKey) {            session.togglePlay();
            syncFromSession();
            return true;
        }
        if (key == juce::KeyPress::returnKey) {
            session.rewindToStart();
            syncFromSession();
            return true;
        }
        switch (ch) {
            case 'y': toggleLibraryPane(); return true;
            case 'i': toggleInspectorPane(); return true;
            case 'x': toggleMixerPane(); return true;
            case 'e': toggleEditorPane(); return true;
            case 'a':
                if (arrangeView != nullptr)
                    arrangeView->setAutomationVisible(!arrangeView->isAutomationVisible());
                return true;
            case 'z':
                if (arrangeView != nullptr)
                    arrangeView->zoomToSelection();
                return true;
            case 'q':
                if (showBottomPane && activeBottomTab == BottomTab::editor && pianoRollView != nullptr) {
                    pianoRollView->quantizeSelection();
                    return true;
                }
                break;
            case 'r':
                session.toggleRecord();
                syncFromSession();
                return true;
            case 'c':
                session.toggleCycle();
                syncFromSession();
                return true;
            case 'k':
                session.toggleMetronome();
                syncFromSession();
                return true;
            case 't':
                beginLcdEdit(LcdEditTarget::tempo);
                return true;
            case 'm':
                beginLcdEdit(LcdEditTarget::signature);
                return true;
            default:
                break;
        }
    }

    return false;
}

void MainComponent::mouseDown(const juce::MouseEvent& event)
{
    const auto pos = event.getPosition();

    if (lcdEditor != nullptr)
        commitLcdEdit(true);

    if (lcdTempoBounds.contains(pos)) {
        beginLcdEdit(LcdEditTarget::tempo);
        return;
    }

    if (lcdSignatureBounds.contains(pos)) {
        beginLcdEdit(LcdEditTarget::signature);
        return;
    }

    if (showLibrary && libraryBounds.contains(pos)) {
        for (int i = 0; i < kNumLibraryPatches; ++i) {
            if (libraryPatchRowBounds[static_cast<std::size_t>(i)].contains(pos)) {
                applyLibraryPatch(i);
                return;
            }
        }
    }

    if (devicePillBounds.contains(pos)) {
        openAudioMidiSettings();
    }
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    const int gap4 = px(norma::core::space::s4);
    const int gap8 = px(norma::core::space::s8);
    const int gap12 = px(norma::core::space::s12);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int ctrlMd = px(norma::core::size::controlMd);
    const int rowH = px(norma::core::size::row);

    // Top Control Bar (44 px)
    const int controlBarH = px(norma::core::size::bar + norma::core::space::s4);
    controlBarBounds = area.removeFromTop(controlBarH);
    auto bar = controlBarBounds.reduced(gap12, gap8);

    // Leading pane toggles (Y, I, X, E)
    for (auto* btn : { &libraryBtn, &inspectorBtn, &mixerBtn, &editorBtn }) {
        btn->setBounds(bar.removeFromLeft(ctrlMd));
        bar.removeFromLeft(gap4);
    }

    bar.removeFromLeft(gap8);

    // Transport buttons
    rewindBtn.setBounds(bar.removeFromLeft(ctrlMd));
    bar.removeFromLeft(gap4);
    playBtn.setBounds(bar.removeFromLeft(ctrlMd + gap4));
    bar.removeFromLeft(gap4);
    recordBtn.setBounds(bar.removeFromLeft(ctrlMd));
    bar.removeFromLeft(gap4);
    cycleBtn.setBounds(bar.removeFromLeft(ctrlMd));

    // Trailing hardware pill + Audio/MIDI settings
    const int settingsW = px(norma::core::space::s48 * 2.0f);
    settingsBtn.setBounds(bar.removeFromRight(settingsW));
    bar.removeFromRight(gap8);
    const int pillW = std::min(px(norma::core::space::s48 * 5.0f + norma::core::space::s16),
                               std::max(px(norma::core::space::s48 * 3.0f), bar.getWidth() / 3));
    devicePillBounds = bar.removeFromRight(pillW);
    bar.removeFromRight(gap12);

    // Metronome + Low Latency Mode to the left of the hardware section
    const int llmW = px(norma::core::size::bar + norma::core::space::s2);
    lowLatencyBtn.setBounds(bar.removeFromRight(llmW));
    bar.removeFromRight(gap4);
    clickBtn.setBounds(bar.removeFromRight(ctrlMd));
    bar.removeFromRight(gap12);

    // Centered recessed LCD in remaining space
    const int lcdTargetW = std::min(px(norma::core::space::s48 * 7.0f + norma::core::space::s4),
                                    std::max(px(norma::core::space::s48 * 3.75f), bar.getWidth() - gap12));
    lcdBounds = bar.withSizeKeepingCentre(lcdTargetW, ctrlMd);

    // Leading collapsible Library pane
    if (showLibrary) {
        const int libW = px(norma::core::space::s48 * 4.5f + norma::core::space::s4);
        libraryBounds = area.removeFromLeft(libW);

        auto libInner = libraryBounds.reduced(gap12, gap8);
        libInner.removeFromTop(ctrlSm + px(norma::core::space::s6) + ctrlMd + gap8);
        for (int i = 0; i < kNumLibraryPatches; ++i)
            libraryPatchRowBounds[static_cast<std::size_t>(i)] = libInner.removeFromTop(rowH);

        auto scanBounds = libraryBounds.reduced(gap12, gap8).removeFromBottom(ctrlMd);
        scanVst3Btn.setBounds(scanBounds);
    } else {
        libraryBounds = {};
    }

    // Leading collapsible Inspector pane (Dual ChannelStripComponent: Selected Track + Stereo Out)
    if (showInspector) {
        const int inspW = px(norma::core::space::s48 * 5.5f + norma::core::space::s8);
        inspectorBounds = area.removeFromLeft(inspW);

        auto insp = inspectorBounds.reduced(gap8, gap8);
        insp.removeFromTop(px(norma::core::font::lineHeight::size3xl + norma::core::space::s4));
        const int halfW = (insp.getWidth() - gap8) / 2;
        auto leftStrip = insp.removeFromLeft(halfW);
        auto rightStrip = insp.withTrimmedLeft(gap8);

        if (inspectorTrackStrip != nullptr)
            inspectorTrackStrip->setBounds(leftStrip);
        if (inspectorMasterStrip != nullptr)
            inspectorMasterStrip->setBounds(rightStrip);
    } else {
        inspectorBounds = {};
    }

    // Collapsible Bottom Pane (Mixer / Piano Roll Editor)
    if (showBottomPane) {
        const int bottomH = px(norma::core::space::s48 * 7.5f + norma::core::space::s16);
        bottomPaneBounds = area.removeFromBottom(bottomH);

        auto bottomBar = bottomPaneBounds.withHeight(rowH).reduced(gap12, gap4);
        bottomMixerTabBtn.setBounds(bottomBar.removeFromLeft(px(norma::core::space::s48 * 2.0f - norma::core::space::s8)));
        bottomBar.removeFromLeft(gap4);
        bottomEditorTabBtn.setBounds(bottomBar.removeFromLeft(px(norma::core::space::s48 * 2.0f + norma::core::space::s16)));

        auto dockContent = bottomPaneBounds.withTrimmedTop(rowH);
        if (mixerView != nullptr && mixerPopOutWindow == nullptr)
            mixerView->setBounds(dockContent);
        if (pianoRollView != nullptr && pianoRollPopOutWindow == nullptr)
            pianoRollView->setBounds(dockContent);
    } else {
        bottomPaneBounds = {};
    }

    // Center Arrange Workspace
    arrangeBounds = area;
    if (arrangeView != nullptr)
        arrangeView->setBounds(arrangeBounds);

    // Optional inline EQ editor overlay card (used by --view eq and quick inline inspect)
    if (inlineEqOverlayView != nullptr) {
        const int eqW = std::min(px(norma::core::space::s48 * 14.0f), arrangeBounds.getWidth() - gap12 * 2);
        const int eqH = std::min(px(norma::core::space::s48 * 9.0f), arrangeBounds.getHeight() - gap12 * 2);
        const auto overlayBox = arrangeBounds.withSizeKeepingCentre(eqW, eqH);
        inlineEqOverlayFrameBounds = overlayBox.expanded(px(norma::core::space::s2));
        inlineEqOverlayView->setBounds(overlayBox);
        inlineEqOverlayView->toFront(false);
    } else {
        inlineEqOverlayFrameBounds = {};
    }
}

void MainComponent::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_base));

    paintControlBar(g, controlBarBounds);
    if (showLibrary)
        paintLibraryPane(g, libraryBounds);
    if (showInspector)
        paintInspectorPane(g, inspectorBounds);
    if (showBottomPane)
        paintBottomPane(g, bottomPaneBounds);
}

void MainComponent::paintOverChildren(juce::Graphics& g)
{
    if (inlineEqOverlayView != nullptr && !inlineEqOverlayFrameBounds.isEmpty()) {
        const auto& t = laf.theme();
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(inlineEqOverlayFrameBounds.toFloat(),
                               norma::core::radius::md,
                               norma::core::focus::width);
    }
}

void MainComponent::paintControlBar(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();
    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(area);

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(area.getX(), area.getBottom() - 1, area.getWidth(), 1);

    paintLcdReadout(g, lcdBounds);

    // Device status pill
    if (!devicePillBounds.isEmpty()) {
        const auto pill = devicePillBounds.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(pill, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(pill.reduced(0.5f), norma::core::radius::sm, norma::core::border::width);

        const float dotSize = norma::core::space::s6;
        const float dotY = pill.getCentreY() - dotSize * 0.5f;
        const float dotX = pill.getX() + norma::core::space::s8;
        g.setColour(NormaLookAndFeel::colour(session.isUsingAsio() ? t.status_done : t.status_working));
        g.fillEllipse(dotX, dotY, dotSize, dotSize);

        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        auto textArea = devicePillBounds.withTrimmedLeft(px(norma::core::space::s20)).reduced(px(norma::core::space::s4), 0);
        g.drawFittedText(session.getActiveDeviceSummary(), textArea, juce::Justification::centredLeft, 1);
    }
}

void MainComponent::paintLcdReadout(juce::Graphics& g, juce::Rectangle<int> area)
{
    if (area.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto rf = area.toFloat();

    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(rf, norma::core::radius::sm);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(rf.reduced(0.5f), norma::core::radius::sm, norma::core::border::width);

    auto inner = area.reduced(px(norma::core::space::s8), px(norma::core::space::s2));

    // Left: Bar Beat Div Tick
    auto posBox = inner.removeFromLeft(inner.getWidth() * 44 / 100);
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::strong, true));
    g.drawFittedText(session.getBarsBeatsTicksString(), posBox, juce::Justification::centredLeft, 1);

    // Subtle vertical divider
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(inner.getX(), inner.getY() + 4, 1, inner.getHeight() - 8);
    inner.removeFromLeft(px(norma::core::space::s8));

    // Middle: Tempo & Time Sig as two click-to-edit fields
    auto tempoBox = inner.removeFromLeft(inner.getWidth() * 52 / 100);
    int num = 4;
    int den = 4;
    session.getTimeSignature(num, den);

    auto bpmField = tempoBox.withTrimmedRight(px(norma::core::space::s48));
    auto sigField = tempoBox.withTrimmedLeft(tempoBox.getWidth() - px(norma::core::space::s48));
    lcdTempoBounds = bpmField;
    lcdSignatureBounds = sigField;

    const bool tempoEditing = (lcdEditor != nullptr && lcdEditTarget == LcdEditTarget::tempo);
    const bool sigEditing = (lcdEditor != nullptr && lcdEditTarget == LcdEditTarget::signature);

    if (!tempoEditing) {
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label, true));
        g.drawFittedText(juce::String(session.getBpm(), 1), bpmField, juce::Justification::centredRight, 1);
    }

    if (!sigEditing) {
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label, true));
        g.drawFittedText(juce::String(num) + "/" + juce::String(den),
                         sigField.withTrimmedLeft(px(norma::core::space::s4)),
                         juce::Justification::centredLeft, 1);
    }

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(inner.getX(), inner.getY() + 4, 1, inner.getHeight() - 8);
    inner.removeFromLeft(px(norma::core::space::s6));

    // Right: MIDI activity
    const juce::String midi = session.getLastMidiActivity();
    g.setColour(NormaLookAndFeel::colour(midi.isNotEmpty() ? d.track_midi : t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::meta, true));
    g.drawFittedText(midi.isNotEmpty() ? midi : "MIDI --", inner, juce::Justification::centredRight, 1);
}

void MainComponent::paintLibraryPane(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();
    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(area);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(area.getRight() - 1, area.getY(), 1, area.getHeight());

    auto inner = area.reduced(px(norma::core::space::s12), px(norma::core::space::s8));
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::strong));
    g.drawText("Library", inner.removeFromTop(px(norma::core::size::controlSm)), juce::Justification::centredLeft);

    inner.removeFromTop(px(norma::core::space::s6));
    auto searchBox = inner.removeFromTop(px(norma::core::size::controlMd)).toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(searchBox, norma::core::radius::sm);
    g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(0.5f));
    g.drawRoundedRectangle(searchBox.reduced(0.5f), norma::core::radius::sm, norma::core::border::width);
    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawText("Channel & synth patches",
               searchBox.toNearestInt().reduced(px(norma::core::space::s8), 0),
               juce::Justification::centredLeft);

    for (int i = 0; i < kNumLibraryPatches; ++i) {
        const auto row = libraryPatchRowBounds[static_cast<std::size_t>(i)];
        const bool isSel = (i == selectedPatchIndex);
        if (isSel) {
            g.setColour(NormaLookAndFeel::colour(t.state_selected));
            g.fillRoundedRectangle(row.toFloat(), norma::core::radius::sm);
        }
        g.setColour(NormaLookAndFeel::colour(isSel ? t.text_primary : t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawFittedText(kLibraryPatchNames[i],
                         row.reduced(px(norma::core::space::s8), 0),
                         juce::Justification::centredLeft,
                         1);
    }
}

void MainComponent::paintInspectorPane(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();
    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(area);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(area.getRight() - 1, area.getY(), 1, area.getHeight());

    auto insp = area.reduced(px(norma::core::space::s8), px(norma::core::space::s8));
    auto header = insp.removeFromTop(px(norma::core::font::lineHeight::size3xl));
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::strong));
    g.drawText("Inspector", header.removeFromTop(px(norma::core::font::lineHeight::md)), juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    const juce::String trackName = session.getTrackName(selectedTrackIndex);
    g.drawFittedText(trackName.isNotEmpty() ? trackName : "Track",
                     header,
                     juce::Justification::centredLeft,
                     1);
}

void MainComponent::paintBottomPane(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();

    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(area);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(area.getX(), area.getY(), area.getWidth(), 1);

    auto bar = area.removeFromTop(px(norma::core::size::row));
    g.fillRect(bar.getX(), bar.getBottom() - 1, bar.getWidth(), 1);
}

void MainComponent::beginLcdEdit(LcdEditTarget target)
{
    if (target == LcdEditTarget::none)
        return;

    const auto& bounds = (target == LcdEditTarget::tempo) ? lcdTempoBounds : lcdSignatureBounds;
    if (bounds.isEmpty())
        return;

    int num = 4;
    int den = 4;
    session.getTimeSignature(num, den);

    const juce::String text = (target == LcdEditTarget::tempo)
                                  ? juce::String(session.getBpm(), 2)
                                  : juce::String(num) + "/" + juce::String(den);

    lcdEditor = std::make_unique<juce::TextEditor>();
    lcdEditor->setFont(laf.makeFont(norma::core::text::label, true));
    lcdEditor->setJustification(juce::Justification::centred);
    lcdEditor->setInputRestrictions(target == LcdEditTarget::tempo ? 6 : 5);
    lcdEditor->setText(text, false);
    lcdEditor->selectAll();
    lcdEditor->setBounds(bounds.expanded(px(norma::core::space::s4), px(norma::core::space::s2)));
    lcdEditor->setColour(juce::TextEditor::backgroundColourId,
                         NormaLookAndFeel::colour(laf.theme().surface_raised));
    lcdEditor->setColour(juce::TextEditor::textColourId,
                         NormaLookAndFeel::colour(laf.theme().text_primary));
    lcdEditor->setColour(juce::TextEditor::outlineColourId,
                         NormaLookAndFeel::colour(laf.theme().line_edge));
    lcdEditor->setColour(juce::TextEditor::focusedOutlineColourId,
                         NormaLookAndFeel::colour(laf.theme().accent_fill));

    lcdEditTarget = target;

    juce::Component::SafePointer<MainComponent> safeThis(this);
    lcdEditor->onReturnKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitLcdEdit(true);
    };
    lcdEditor->onEscapeKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitLcdEdit(false);
    };

    addAndMakeVisible(*lcdEditor);
    lcdEditor->grabKeyboardFocus();
    repaint(controlBarBounds);
}

void MainComponent::commitLcdEdit(bool apply)
{
    if (lcdEditor == nullptr)
        return;

    const auto target = lcdEditTarget;
    const juce::String text = lcdEditor->getText().trim();
    lcdEditor.reset();
    lcdEditTarget = LcdEditTarget::none;

    if (!apply || target == LcdEditTarget::none) {
        repaint(controlBarBounds);
        return;
    }

    auto& edit = session.getEdit();
    TempoMapController map(edit);
    const double beat = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();

    TempoMapController::Result result;
    bool parsed = false;

    if (target == LcdEditTarget::tempo) {
        if (text.containsAnyOf("0123456789")) {
            result = map.setTempoAtIndex(map.getGoverningTempoIndexAtBeat(beat), text.getDoubleValue());
            parsed = true;
        }
    } else {
        const auto parts = juce::StringArray::fromTokens(text, "/ xX", "");
        if (parts.size() >= 2) {
            result = map.setSignatureAtIndex(map.getGoverningSignatureIndexAtBeat(beat),
                                             parts[0].getIntValue(),
                                             parts[1].getIntValue());
            parsed = true;
        }
    }

    if (parsed && !result.ok)
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                                               "Tempo / Time Signature", result.message);

    if (arrangeView != nullptr)
        arrangeView->refreshFromEdit();

    session.notifySessionMutated();
    syncFromSession();
    repaint();
}

void MainComponent::timerCallback(){
    // Autosave and the dirty title marker run once per second; the meters run at 30 Hz.
    const auto nowMs = juce::Time::currentTimeMillis();
    if (nowMs - lastSafetyTickMs >= 1000) {
        lastSafetyTickMs = nowMs;
        session.getSessionSafety().runAutosave(nowMs);
        updateWindowTitle();
    }

    const float rawIn = session.consumeInputPeak();
    const float rawOut = session.getOutputPeak();
    smoothedInputPeak = std::max(rawIn, smoothedInputPeak * 0.82f);
    smoothedMasterPeak = std::max(rawOut, smoothedMasterPeak * 0.82f);

    if (inspectorTrackStrip != nullptr) {
        const float trackPeak = (selectedTrackIndex == 0) ? smoothedInputPeak : 0.0f;
        inspectorTrackStrip->setMeterLevels(trackPeak, trackPeak, 0.0f);
    }
    if (inspectorMasterStrip != nullptr) {
        inspectorMasterStrip->setMeterLevels(smoothedMasterPeak, smoothedMasterPeak, 0.0f);
    }
    if (mixerView != nullptr && mixerView->isVisible()) {
        mixerView->updateMeters(smoothedInputPeak, smoothedMasterPeak);
    }
    if (arrangeView != nullptr) {
        arrangeView->setTrackInputPeak(0, smoothedInputPeak);
    }

    repaint(controlBarBounds);
}

void MainComponent::configureForScreenshotView(const juce::String& viewMode)
{
    const juce::String mode = viewMode.trim().toLowerCase();
    inlineEqOverlayView.reset();

    if (mode == "tempo") {
        // Screenshot demo: a short version of the example map from the tempo brief
        // (meter first, then tempo, so bar numbers stay in reading order).
        TempoMapController map(session.getEdit());
        const int bar5 = static_cast<int>(map.getBeatForBarNumber(5));
        map.setSignatureAtBeat(static_cast<double>(bar5), 3, 4);
        const int bar9 = static_cast<int>(map.getBeatForBarNumber(9));
        map.setSignatureAtBeat(static_cast<double>(bar9), 4, 4);
        map.setTempoAtBeat(static_cast<double>(bar5), 100.0);
        map.setTempoAtBeat(static_cast<double>(bar9), 128.0);
        session.notifySessionMutated();

        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();

        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
    } else if (mode == "mixer") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = true;
        activeBottomTab = BottomTab::mixer;
        selectTrack(0);
    } else if (mode == "pianoroll" || mode == "editor") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = true;
        activeBottomTab = BottomTab::editor;
        selectTrack(1);
    } else if (mode == "eq") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        if (auto* vocalTrack = getTrackAt(0)) {
            if (auto* eq = vocalTrack->pluginList.findFirstPluginOfType<ChannelEqPlugin>()) {
                inlineEqOverlayView = std::make_unique<ChannelEqEditorView>(*eq, laf);
                addAndMakeVisible(*inlineEqOverlayView);
            }
        }
    } else if (mode == "library") {
        showLibrary = true;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
    } else {
        // Default "arrange" view
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
    }

    updatePaneButtonStates();
    resized();
    syncFromSession();
}

bool MainComponent::renderToPng(const juce::File& outFile, int width, int height)
{
    setBounds(0, 0, width, height);
    resized();
    syncFromSession();

    juce::Image img(juce::Image::ARGB, width, height, true);
    {
        juce::Graphics g(img);
        paintEntireComponent(g, false);
    }

    if (auto parent = outFile.getParentDirectory(); parent != juce::File{})
        parent.createDirectory();

    juce::FileOutputStream stream(outFile);
    if (!stream.openedOk())
        return false;

    stream.setPosition(0);
    stream.truncate();
    juce::PNGImageFormat png;
    return png.writeImageToStream(img, stream);
}

} // namespace kantus
