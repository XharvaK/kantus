#include "ui/MainComponent.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
}

juce::String formatDb(float normalized)
{
    if (normalized <= 0.001f)
        return "-inf dB";
    const float db = te::volumeFaderPositionToDB(normalized);
    if (db <= -95.0f)
        return "-inf dB";
    if (std::abs(db) < 0.05f)
        return "0.0 dB";
    return (db > 0.0f ? "+" : "") + juce::String(db, 1) + " dB";
}

struct ChannelStripLayout {
    juce::Rectangle<int> titleRect;
    juce::Rectangle<int> eqRect;
    juce::Rectangle<int> slotRects[5];
    juce::Rectangle<int> rimsRect;
    juce::Rectangle<int> faderRect;
    juce::Rectangle<int> meterRect;
    juce::Rectangle<int> dbRect;
};

ChannelStripLayout computeChannelStripLayout(juce::Rectangle<int> stripArea)
{
    ChannelStripLayout out;
    const int gap4 = px(norma::core::space::s4);
    const int gap8 = px(norma::core::space::s8);
    const int ctrlSm = px(norma::core::size::controlSm);

    auto body = stripArea.reduced(gap4, gap4);
    body.removeFromTop(gap4); // stripe breathing room

    out.titleRect = body.removeFromTop(18);
    body.removeFromTop(gap4);
    out.eqRect = body.removeFromTop(42);

    for (int i = 0; i < 5; ++i) {
        body.removeFromTop(gap4);
        out.slotRects[i] = body.removeFromTop(20);
    }

    body.removeFromTop(gap8);
    out.rimsRect = body.removeFromTop(ctrlSm);
    body.removeFromTop(gap8);

    out.dbRect = body.removeFromBottom(18);
    body.removeFromBottom(gap4);

    auto meterAndFader = body.reduced(gap4, 0);
    out.meterRect = meterAndFader.removeFromRight(14);
    meterAndFader.removeFromRight(gap4);
    out.faderRect = meterAndFader;
    return out;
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
    syncFromSession();
    setSize(1440, 900);
    startTimerHz(30);
}

MainComponent::~MainComponent()
{
    stopTimer();
    settingsWindow.reset();
    setLookAndFeel(nullptr);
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
    configureControlBarToggle(editorBtn, "Editor (E)");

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

    // Bottom pane header controls
    for (auto* btn : { &bottomMixerTabBtn, &bottomEditorTabBtn, &bottomPopOutBtn }) {
        btn->setWantsKeyboardFocus(false);
        addChildComponent(btn);
    }
    bottomMixerTabBtn.onClick = [this] {
        activeBottomTab = BottomTab::mixer;
        updatePaneButtonStates();
        repaint();
    };
    bottomEditorTabBtn.onClick = [this] {
        activeBottomTab = BottomTab::editor;
        updatePaneButtonStates();
        repaint();
    };
    bottomPopOutBtn.setTooltip("Pop out pane window (Ctrl+2 Mixer / Ctrl+4 Piano Roll)");

    // Track header rows
    for (int i = 0; i < 2; ++i) {
        auto& w = trackWidgets[i];
        auto setupTrackBtn = [this](juce::TextButton& b, const juce::String& tip) {
            b.setClickingTogglesState(true);
            b.setTooltip(tip);
            b.setWantsKeyboardFocus(false);
            addAndMakeVisible(b);
        };
        setupTrackBtn(w.recordBtn, "Record Arm");
        setupTrackBtn(w.monitorBtn, "Input Monitoring");
        setupTrackBtn(w.muteBtn, "Mute");
        setupTrackBtn(w.soloBtn, "Solo");

        w.recordBtn.onClick = [this, i] {
            session.setTrackArmed(i, trackWidgets[i].recordBtn.getToggleState());
            syncFromSession();
        };
        w.monitorBtn.onClick = [this, i] {
            session.setTrackMonitoring(i, trackWidgets[i].monitorBtn.getToggleState());
            syncFromSession();
        };
        w.muteBtn.onClick = [this, i] {
            session.setTrackMuted(i, trackWidgets[i].muteBtn.getToggleState());
            syncFromSession();
        };
        w.soloBtn.onClick = [this, i] {
            session.setTrackSoloed(i, trackWidgets[i].soloBtn.getToggleState());
            syncFromSession();
        };

        w.volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        w.volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        w.volumeSlider.setRange(0.0, 1.0, 0.005);
        w.volumeSlider.setWantsKeyboardFocus(false);
        w.volumeSlider.onValueChange = [this, i] {
            session.setTrackVolumeNormalized(i, static_cast<float>(trackWidgets[i].volumeSlider.getValue()));
            inspectorWidgets.volumeSlider.setValue(trackWidgets[selectedTrackIndex].volumeSlider.getValue(), juce::dontSendNotification);
            repaint();
        };
        addAndMakeVisible(w.volumeSlider);
    }

    // Inspector selected track strip controls
    auto setupInspectorBtn = [this](juce::TextButton& b, const juce::String& tip) {
        b.setClickingTogglesState(true);
        b.setTooltip(tip);
        b.setWantsKeyboardFocus(false);
        addAndMakeVisible(b);
    };
    setupInspectorBtn(inspectorWidgets.recordBtn, "Record Arm");
    setupInspectorBtn(inspectorWidgets.monitorBtn, "Input Monitoring");
    setupInspectorBtn(inspectorWidgets.muteBtn, "Mute");
    setupInspectorBtn(inspectorWidgets.soloBtn, "Solo");

    inspectorWidgets.recordBtn.onClick = [this] {
        session.setTrackArmed(selectedTrackIndex, inspectorWidgets.recordBtn.getToggleState());
        syncFromSession();
    };
    inspectorWidgets.monitorBtn.onClick = [this] {
        session.setTrackMonitoring(selectedTrackIndex, inspectorWidgets.monitorBtn.getToggleState());
        syncFromSession();
    };
    inspectorWidgets.muteBtn.onClick = [this] {
        session.setTrackMuted(selectedTrackIndex, inspectorWidgets.muteBtn.getToggleState());
        syncFromSession();
    };
    inspectorWidgets.soloBtn.onClick = [this] {
        session.setTrackSoloed(selectedTrackIndex, inspectorWidgets.soloBtn.getToggleState());
        syncFromSession();
    };

    inspectorWidgets.volumeSlider.setSliderStyle(juce::Slider::LinearVertical);
    inspectorWidgets.volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    inspectorWidgets.volumeSlider.setRange(0.0, 1.0, 0.005);
    inspectorWidgets.volumeSlider.setWantsKeyboardFocus(false);
    inspectorWidgets.volumeSlider.onValueChange = [this] {
        const float val = static_cast<float>(inspectorWidgets.volumeSlider.getValue());
        session.setTrackVolumeNormalized(selectedTrackIndex, val);
        trackWidgets[selectedTrackIndex].volumeSlider.setValue(val, juce::dontSendNotification);
        repaint();
    };
    addAndMakeVisible(inspectorWidgets.volumeSlider);

    updatePaneButtonStates();
}

void MainComponent::updateTrackButtonVisuals(int trackIndex, TrackRowWidgets& w)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    const bool armed = session.isTrackArmed(trackIndex);
    const bool mon = session.isTrackMonitoring(trackIndex);
    const bool muted = session.isTrackMuted(trackIndex);
    const bool soloed = session.isTrackSoloed(trackIndex);

    w.recordBtn.setToggleState(armed, juce::dontSendNotification);
    w.monitorBtn.setToggleState(mon, juce::dontSendNotification);
    w.muteBtn.setToggleState(muted, juce::dontSendNotification);
    w.soloBtn.setToggleState(soloed, juce::dontSendNotification);

    w.recordBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.record));
    w.recordBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));

    w.monitorBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.monitor));
    w.monitorBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));

    w.muteBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.mute));
    w.muteBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));

    w.soloBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.solo));
    w.soloBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));
}

void MainComponent::updatePaneButtonStates()
{
    const auto& t = laf.theme();

    libraryBtn.setToggleState(showLibrary, juce::dontSendNotification);
    inspectorBtn.setToggleState(showInspector, juce::dontSendNotification);
    mixerBtn.setToggleState(showBottomPane && activeBottomTab == BottomTab::mixer, juce::dontSendNotification);
    editorBtn.setToggleState(showBottomPane && activeBottomTab == BottomTab::editor, juce::dontSendNotification);

    for (auto* btn : { &libraryBtn, &inspectorBtn, &mixerBtn, &editorBtn }) {
        btn->setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
        btn->setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));
    }

    for (juce::Component* c : { static_cast<juce::Component*>(&inspectorWidgets.recordBtn),
                                static_cast<juce::Component*>(&inspectorWidgets.monitorBtn),
                                static_cast<juce::Component*>(&inspectorWidgets.muteBtn),
                                static_cast<juce::Component*>(&inspectorWidgets.soloBtn),
                                static_cast<juce::Component*>(&inspectorWidgets.volumeSlider) }) {
        c->setVisible(showInspector);
    }

    bottomMixerTabBtn.setVisible(showBottomPane);
    bottomEditorTabBtn.setVisible(showBottomPane);
    bottomPopOutBtn.setVisible(showBottomPane);
    bottomMixerTabBtn.setToggleState(activeBottomTab == BottomTab::mixer, juce::dontSendNotification);
    bottomEditorTabBtn.setToggleState(activeBottomTab == BottomTab::editor, juce::dontSendNotification);
    bottomMixerTabBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
    bottomEditorTabBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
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

    for (int i = 0; i < 2; ++i) {
        updateTrackButtonVisuals(i, trackWidgets[i]);
        trackWidgets[i].volumeSlider.setValue(session.getTrackVolumeNormalized(i), juce::dontSendNotification);
    }

    updateTrackButtonVisuals(selectedTrackIndex, inspectorWidgets);
    inspectorWidgets.volumeSlider.setValue(session.getTrackVolumeNormalized(selectedTrackIndex), juce::dontSendNotification);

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
    if (showBottomPane && activeBottomTab == BottomTab::mixer) {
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
    if (showBottomPane && activeBottomTab == BottomTab::editor) {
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
    selector->setSize(520, 480);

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
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    if (dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) != nullptr)
        return false;

    const auto mods = key.getModifiers();
    const juce::juce_wchar ch = juce::CharacterFunctions::toLowerCase(key.getTextCharacter());

    if (mods.isCommandDown() && ch == ',') {
        openAudioMidiSettings();
        return true;
    }

    if (!mods.isAnyModifierKeyDown()) {
        if (key == juce::KeyPress::spaceKey) {
            session.togglePlay();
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
            default: break;
        }
    }

    return false;
}

void MainComponent::mouseDown(const juce::MouseEvent& event)
{
    const auto pos = event.getPosition();
    for (int i = 0; i < 2; ++i) {
        if (trackHeaderRowBounds[i].contains(pos) || trackLaneBounds[i].contains(pos)) {
            if (selectedTrackIndex != i) {
                selectedTrackIndex = i;
                syncFromSession();
            }
            return;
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

    // Top Control Bar (44 px)
    const int controlBarH = px(norma::core::size::bar + norma::core::space::s4);
    controlBarBounds = area.removeFromTop(controlBarH);
    auto bar = controlBarBounds.reduced(gap12, gap8);

    // Leading pane toggles (Y, I, X, E)
    for (auto* btn : { &libraryBtn, &inspectorBtn, &mixerBtn, &editorBtn })
        btn->setBounds(bar.removeFromLeft(ctrlMd)), bar.removeFromLeft(gap4);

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
    const int settingsW = 96;
    settingsBtn.setBounds(bar.removeFromRight(settingsW));
    bar.removeFromRight(gap8);
    const int pillW = std::min(256, std::max(140, bar.getWidth() / 3));
    devicePillBounds = bar.removeFromRight(pillW);
    bar.removeFromRight(gap12);

    // Metronome + Low Latency Mode to the left of the hardware section
    const int llmW = 42;
    lowLatencyBtn.setBounds(bar.removeFromRight(llmW));
    bar.removeFromRight(gap4);
    clickBtn.setBounds(bar.removeFromRight(ctrlMd));
    bar.removeFromRight(gap12);

    // Centered recessed LCD in remaining space (same 28 px centerline as Control Bar buttons)
    const int lcdTargetW = std::min(340, std::max(180, bar.getWidth() - gap12));
    lcdBounds = bar.withSizeKeepingCentre(lcdTargetW, ctrlMd);

    // Leading collapsible Library pane
    if (showLibrary) {
        libraryBounds = area.removeFromLeft(220);
    } else {
        libraryBounds = {};
    }

    // Leading collapsible Inspector pane
    if (showInspector) {
        inspectorBounds = area.removeFromLeft(256);

        auto insp = inspectorBounds.reduced(gap8, gap8);
        insp.removeFromTop(38); // header area
        auto leftStrip = insp.removeFromLeft((insp.getWidth() - gap8) / 2);
        auto rightStrip = insp.withTrimmedLeft(gap8);

        const auto leftLayout = computeChannelStripLayout(leftStrip);
        const int btnGap = px(norma::core::space::s2);
        auto rimsRow = leftLayout.rimsRect;
        const int btnW = (rimsRow.getWidth() - btnGap * 3) / 4;
        inspectorWidgets.recordBtn.setBounds(rimsRow.removeFromLeft(btnW));
        rimsRow.removeFromLeft(btnGap);
        inspectorWidgets.monitorBtn.setBounds(rimsRow.removeFromLeft(btnW));
        rimsRow.removeFromLeft(btnGap);
        inspectorWidgets.muteBtn.setBounds(rimsRow.removeFromLeft(btnW));
        rimsRow.removeFromLeft(btnGap);
        inspectorWidgets.soloBtn.setBounds(rimsRow);

        inspectorStripMeterBounds[0] = leftLayout.meterRect;
        inspectorWidgets.volumeSlider.setBounds(leftLayout.faderRect);

        const auto rightLayout = computeChannelStripLayout(rightStrip);
        inspectorStripMeterBounds[1] = rightLayout.meterRect;
    } else {
        inspectorBounds = {};
    }

    // Collapsible Bottom Pane (Mixer / Editor)
    if (showBottomPane) {
        bottomPaneBounds = area.removeFromBottom(224);
        auto bottomBar = bottomPaneBounds.withHeight(px(norma::core::size::row)).reduced(gap12, gap4);
        bottomMixerTabBtn.setBounds(bottomBar.removeFromLeft(88));
        bottomBar.removeFromLeft(gap4);
        bottomEditorTabBtn.setBounds(bottomBar.removeFromLeft(112));
        bottomPopOutBtn.setBounds(bottomBar.removeFromRight(76));
    } else {
        bottomPaneBounds = {};
    }

    // Center Arrange Workspace
    arrangeBounds = area;
    const int headerColW = 244;
    const int rulerH = ctrlMd;

    auto topStrip = area.removeFromTop(rulerH);
    topStrip.removeFromLeft(headerColW);
    rulerBounds = topStrip;

    trackHeaderColumnBounds = area.removeFromLeft(headerColW);
    timelineBounds = area;

    const int trackH = 84;
    for (int i = 0; i < 2; ++i) {
        trackHeaderRowBounds[i] = trackHeaderColumnBounds.withHeight(trackH).withY(trackHeaderColumnBounds.getY() + i * trackH);
        trackLaneBounds[i] = timelineBounds.withHeight(trackH).withY(timelineBounds.getY() + i * trackH);

        auto row = trackHeaderRowBounds[i].reduced(gap12, gap8);
        row.removeFromLeft(gap4); // accent stripe breathing room
        row.removeFromTop(24);    // track title line

        auto controlsLine = row.removeFromTop(ctrlSm);
        auto& w = trackWidgets[i];
        w.recordBtn.setBounds(controlsLine.removeFromLeft(ctrlSm));
        controlsLine.removeFromLeft(gap4);
        w.monitorBtn.setBounds(controlsLine.removeFromLeft(ctrlSm));
        controlsLine.removeFromLeft(gap4);
        w.muteBtn.setBounds(controlsLine.removeFromLeft(ctrlSm));
        controlsLine.removeFromLeft(gap4);
        w.soloBtn.setBounds(controlsLine.removeFromLeft(ctrlSm));
        controlsLine.removeFromLeft(gap8);
        w.volumeSlider.setBounds(controlsLine);

        row.removeFromTop(gap4);
        trackMeterBounds[i] = row.removeFromTop(px(norma::core::space::s6));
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
    paintArrangeWorkspace(g, arrangeBounds);
    if (showBottomPane)
        paintBottomPane(g, bottomPaneBounds);
}

void MainComponent::paintOverChildren(juce::Graphics& g)
{
    const auto& d = laf.daw();
    if (!timelineBounds.isEmpty()) {
        // Draw playhead across ruler and arrange lanes above grid lines
        const double posBeats = session.getEdit().tempoSequence.toBeats(
            session.getEdit().getTransport().getPosition()).inBeats();
        const float pxPerBeat = 24.0f;
        const float playheadX = static_cast<float>(timelineBounds.getX()) + static_cast<float>(posBeats) * pxPerBeat;

        if (playheadX >= static_cast<float>(timelineBounds.getX()) && playheadX <= static_cast<float>(timelineBounds.getRight())) {
            g.setColour(NormaLookAndFeel::colour(d.playhead));
            g.fillRect(playheadX - 0.75f, static_cast<float>(rulerBounds.getY()), 1.5f,
                       static_cast<float>(rulerBounds.getHeight() + timelineBounds.getHeight()));

            juce::Path cap;
            cap.addTriangle(playheadX - 5.0f, static_cast<float>(rulerBounds.getY() + 1),
                            playheadX + 5.0f, static_cast<float>(rulerBounds.getY() + 1),
                            playheadX, static_cast<float>(rulerBounds.getY() + 9));
            g.fillPath(cap);
        }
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

    // Middle: Tempo & Time Sig
    auto tempoBox = inner.removeFromLeft(inner.getWidth() * 52 / 100);
    int num = 4;
    int den = 4;
    session.getTimeSignature(num, den);
    const juce::String tempoStr = juce::String(session.getBpm(), 1) + "  " + juce::String(num) + "/" + juce::String(den);
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawFittedText(tempoStr, tempoBox, juce::Justification::centred, 1);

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
    g.drawText("Library", inner.removeFromTop(24), juce::Justification::centredLeft);

    inner.removeFromTop(px(norma::core::space::s6));
    auto searchBox = inner.removeFromTop(px(norma::core::size::controlMd)).toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(searchBox, norma::core::radius::sm);
    g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(0.5f));
    g.drawRoundedRectangle(searchBox.reduced(0.5f), norma::core::radius::sm, norma::core::border::width);
    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawText("Filter patches...", searchBox.toNearestInt().reduced(px(norma::core::space::s8), 0), juce::Justification::centredLeft);

    inner.removeFromTop(px(norma::core::space::s8));
    const char* patches[] = {
        "Bright Vocal (PodMic)",
        "Warm Lead Vocal",
        "Podcast Dry Chain",
        "Classic Electric Piano",
        "Studio Grand (SFZ)"
    };
    for (int i = 0; i < 5; ++i) {
        auto row = inner.removeFromTop(px(norma::core::size::row));
        if (i == 0) {
            g.setColour(NormaLookAndFeel::colour(t.state_selected));
            g.fillRoundedRectangle(row.toFloat(), norma::core::radius::sm);
        }
        g.setColour(NormaLookAndFeel::colour(i == 0 ? t.text_primary : t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawFittedText(patches[i], row.reduced(px(norma::core::space::s8), 0), juce::Justification::centredLeft, 1);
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
    auto header = insp.removeFromTop(34);
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::strong));
    g.drawText("Inspector", header.removeFromTop(18), juce::Justification::centredLeft);
    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    g.drawText(session.getTrackName(selectedTrackIndex), header, juce::Justification::centredLeft);

    insp.removeFromTop(px(norma::core::space::s4));
    const int gap8 = px(norma::core::space::s8);
    auto leftStrip = insp.removeFromLeft((insp.getWidth() - gap8) / 2);
    auto rightStrip = insp.withTrimmedLeft(gap8);

    const bool isMidi = (selectedTrackIndex == 1);
    paintChannelStripCard(g,
                          leftStrip,
                          isMidi ? "Inst 1" : "Audio 1",
                          isMidi ? "Launchkey" : "MOTU In 1",
                          "Stereo Out",
                          isMidi ? 0.0f : smoothedInputPeak,
                          session.getTrackVolumeNormalized(selectedTrackIndex),
                          false,
                          selectedTrackIndex);

    paintChannelStripCard(g,
                          rightStrip,
                          "Stereo Out",
                          "Bus 1-2",
                          "Out 1-2",
                          smoothedMasterPeak,
                          te::decibelsToVolumeFaderPosition(0.0f),
                          true,
                          -1);
}

void MainComponent::paintChannelStripCard(juce::Graphics& g,
                                          juce::Rectangle<int> area,
                                          const juce::String& title,
                                          const juce::String& inputLabel,
                                          const juce::String& outputLabel,
                                          float peakLevel,
                                          float faderNorm,
                                          bool isMaster,
                                          int trackIndex)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto card = area.toFloat();
    const auto layout = computeChannelStripLayout(area);

    g.setColour(NormaLookAndFeel::colour(t.surface_base));
    g.fillRoundedRectangle(card, norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(card.reduced(0.5f), norma::core::radius::md, norma::core::border::width);

    // Top classification bar
    const std::uint32_t stripeColor = isMaster
                                          ? d.track_bus
                                          : (trackIndex == 1 ? d.track_midi : d.track_audio);
    g.setColour(NormaLookAndFeel::colour(stripeColor));
    g.fillRoundedRectangle(card.getX() + 1.0f, card.getY() + 1.0f, card.getWidth() - 2.0f, 3.0f, 1.5f);

    // Strip name
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawFittedText(title, layout.titleRect, juce::Justification::centred, 1);

    // Inline EQ thumbnail
    const auto eqBox = layout.eqRect.toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(eqBox, norma::core::radius::xs);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(eqBox.reduced(0.5f), norma::core::radius::xs, norma::core::border::width);
    g.drawHorizontalLine(px(eqBox.getCentreY()), eqBox.getX() + 3.0f, eqBox.getRight() - 3.0f);

    juce::Path eqCurve;
    eqCurve.startNewSubPath(eqBox.getX() + 4.0f, eqBox.getBottom() - 8.0f);
    eqCurve.quadraticTo(eqBox.getX() + eqBox.getWidth() * 0.22f, eqBox.getCentreY() - 2.0f,
                        eqBox.getCentreX(), eqBox.getCentreY() - 3.0f);
    eqCurve.quadraticTo(eqBox.getX() + eqBox.getWidth() * 0.78f, eqBox.getCentreY() - 6.0f,
                        eqBox.getRight() - 4.0f, eqBox.getCentreY() - 1.0f);
    g.setColour(NormaLookAndFeel::colour(t.accent_text));
    g.strokePath(eqCurve, juce::PathStrokeType(1.4f));

    // Slots helper
    auto drawSlot = [&](juce::Rectangle<int> rect, const juce::String& label, bool active) {
        const auto slot = rect.toFloat();
        g.setColour(NormaLookAndFeel::colour(active ? t.surface_raised : t.surface_sunken));
        g.fillRoundedRectangle(slot, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(slot.reduced(0.5f), norma::core::radius::xs, norma::core::border::width);
        g.setColour(NormaLookAndFeel::colour(active ? t.text_secondary : t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.drawFittedText(label, rect.reduced(px(norma::core::space::s4), 0), juce::Justification::centredLeft, 1);
    };

    if (isMaster) {
        drawSlot(layout.slotRects[0], inputLabel, false);
        drawSlot(layout.slotRects[1], "Channel EQ", true);
        drawSlot(layout.slotRects[2], "Limiter", true);
        drawSlot(layout.slotRects[3], "+ Master FX", false);
        drawSlot(layout.slotRects[4], outputLabel, false);

        const auto badge = layout.rimsRect.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(badge, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(badge.reduced(0.5f), norma::core::radius::xs, norma::core::border::width);
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.drawFittedText("Master", layout.rimsRect, juce::Justification::centred, 1);
    } else {
        drawSlot(layout.slotRects[0], inputLabel, false);
        drawSlot(layout.slotRects[1], "Channel EQ", true);
        drawSlot(layout.slotRects[2], "Compressor", true);
        drawSlot(layout.slotRects[3], juce::String::fromUTF8("Bus 1 \xc2\xb7 Verb"), false);
        drawSlot(layout.slotRects[4], outputLabel, false);
    }

    // Bottom dB label
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::meta, true));
    g.drawFittedText(formatDb(faderNorm), layout.dbRect, juce::Justification::centred, 1);

    // Meter well
    paintMeterWell(g, layout.meterRect, peakLevel, false);

    // Master passive fader track on right strip matching NormaLookAndFeel::drawLinearSlider geometry
    if (isMaster) {
        const auto faderArea = layout.faderRect.toFloat();
        const float trackW = norma::core::space::s4;
        const auto track = juce::Rectangle<float>(faderArea.getCentreX() - trackW * 0.5f,
                                                  faderArea.getY(),
                                                  trackW,
                                                  faderArea.getHeight());
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(track, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(0.45f));
        g.drawRoundedRectangle(track, norma::core::radius::xs, norma::core::border::width);

        const float rawY = track.getBottom() - std::clamp(faderNorm, 0.0f, 1.0f) * track.getHeight();
        const float thumbY = std::clamp(rawY, track.getY() + norma::core::space::s4, track.getBottom() - norma::core::space::s4);
        g.setColour(NormaLookAndFeel::colour(t.accent_fill));
        g.fillRoundedRectangle(track.withTop(thumbY), norma::core::radius::xs);

        const auto cap = juce::Rectangle<float>(faderArea.getCentreX() - norma::core::space::s12 * 0.7f,
                                                thumbY - norma::core::space::s4,
                                                norma::core::space::s12 * 1.4f,
                                                norma::core::space::s8);
        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRoundedRectangle(cap, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(cap, norma::core::radius::xs, norma::core::border::width);
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.fillRect(cap.getX() + norma::core::space::s2, cap.getCentreY() - 0.5f, cap.getWidth() - norma::core::space::s4, 1.0f);
    }
}

void MainComponent::paintArrangeWorkspace(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    // Top ruler + track header toolbar
    auto topBar = area.withHeight(rulerBounds.getHeight());
    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(topBar);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(topBar.getX(), topBar.getBottom() - 1, topBar.getWidth(), 1);

    auto headerToolbar = topBar.withWidth(trackHeaderColumnBounds.getWidth());
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawText("Tracks", headerToolbar.reduced(px(norma::core::space::s12), 0), juce::Justification::centredLeft);

    // Cycle locator band (bars 1..5 -> beats 0..16)
    const float pxPerBeat = 24.0f;
    const int numBeatsVisible = (rulerBounds.getWidth() / px(pxPerBeat)) + 2;
    if (session.isCycleEnabled()) {
        const auto cycleRect = juce::Rectangle<float>(static_cast<float>(rulerBounds.getX()),
                                                      static_cast<float>(rulerBounds.getY() + 2),
                                                      16.0f * pxPerBeat,
                                                      6.0f);
        g.setColour(NormaLookAndFeel::colour(d.cycle));
        g.fillRoundedRectangle(cycleRect, 2.0f);
    }

    // Ruler bar numbers & vertical grid lines
    g.setFont(laf.makeFont(norma::core::text::meta, true));
    for (int beat = 0; beat <= numBeatsVisible; ++beat) {
        const float x = static_cast<float>(rulerBounds.getX()) + static_cast<float>(beat) * pxPerBeat;
        if (x > static_cast<float>(rulerBounds.getRight()))
            break;

        const bool isBar = (beat % 4) == 0;
        g.setColour(NormaLookAndFeel::colour(t.line_divider).withAlpha(isBar ? 0.16f : 0.06f));
        g.fillRect(x, static_cast<float>(timelineBounds.getY()), 1.0f, static_cast<float>(timelineBounds.getHeight()));

        if (isBar) {
            g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(0.55f));
            g.fillRect(x, static_cast<float>(rulerBounds.getBottom() - 8), 1.0f, 8.0f);
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.drawText(juce::String((beat / 4) + 1),
                       juce::Rectangle<int>(px(x) + 4, rulerBounds.getY() + 8, 32, 18),
                       juce::Justification::centredLeft);
        } else {
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.fillRect(x, static_cast<float>(rulerBounds.getBottom() - 4), 1.0f, 4.0f);
        }
    }

    // Track header column backdrop
    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(trackHeaderColumnBounds);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(trackHeaderColumnBounds.getRight() - 1, trackHeaderColumnBounds.getY(), 1, trackHeaderColumnBounds.getHeight());

    // Render starter tracks
    for (int i = 0; i < 2; ++i) {
        const bool isSelected = (selectedTrackIndex == i);
        const std::uint32_t trackColor = (i == 0) ? d.track_audio : d.track_midi;

        auto row = trackHeaderRowBounds[i];
        if (isSelected) {
            g.setColour(NormaLookAndFeel::colour(t.state_selected));
            g.fillRect(row);
        }

        // Track accent stripe
        g.setColour(NormaLookAndFeel::colour(trackColor));
        g.fillRect(row.getX(), row.getY(), px(norma::core::space::s4), row.getHeight());

        // Track name & index
        auto titleArea = row.reduced(px(norma::core::space::s12), px(norma::core::space::s8)).withTrimmedLeft(px(norma::core::space::s4)).withHeight(20);
        g.setColour(NormaLookAndFeel::colour(isSelected ? t.text_primary : t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::strong));
        g.drawFittedText(juce::String(i + 1) + juce::String::fromUTF8(" \xc2\xb7 ") + session.getTrackName(i),
                         titleArea, juce::Justification::centredLeft, 1);

        // Live track mini meter
        paintMeterWell(g, trackMeterBounds[i], i == 0 ? smoothedInputPeak : 0.0f, true);

        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(row.getX(), row.getBottom() - 1, row.getWidth(), 1);
        g.fillRect(trackLaneBounds[i].getX(), trackLaneBounds[i].getBottom() - 1, trackLaneBounds[i].getWidth(), 1);

        // Clean starter placeholder region card so timeline reads as a DAW workspace
        auto clipArea = trackLaneBounds[i].withX(trackLaneBounds[i].getX() + px(pxPerBeat * 0.0f) + 2)
                                          .withWidth(px(pxPerBeat * 16.0f) - 4)
                                          .reduced(0, px(norma::core::space::s6));
        const auto clipF = clipArea.toFloat();
        g.setColour(NormaLookAndFeel::colour(trackColor).withAlpha(0.22f));
        g.fillRoundedRectangle(clipF, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(trackColor).withAlpha(0.75f));
        g.drawRoundedRectangle(clipF.reduced(0.5f), norma::core::radius::sm, norma::core::border::width);

        // Clip header strip
        auto clipHdr = clipF.withHeight(20.0f);
        g.setColour(NormaLookAndFeel::colour(trackColor).withAlpha(0.45f));
        g.fillRoundedRectangle(clipHdr, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.drawFittedText(juce::String::fromUTF8(i == 0 ? "Take Folder \xc2\xb7 R\xc3\x98" "DE PodMic" : "Chords \xc2\xb7 Launchkey Mini Mk3"),
                         clipHdr.toNearestInt().reduced(px(norma::core::space::s8), 0),
                         juce::Justification::centredLeft, 1);

        // Subtle waveform / MIDI note preview inside placeholder clip
        auto body = clipArea.withTrimmedTop(22).reduced(px(norma::core::space::s8), px(norma::core::space::s6));
        if (i == 0) {
            g.setColour(NormaLookAndFeel::colour(trackColor).withAlpha(0.85f));
            const float cy = static_cast<float>(body.getCentreY());
            for (int x = body.getX(); x < body.getRight(); x += 4) {
                const float phase = static_cast<float>(x - body.getX()) * 0.07f;
                const float amp = (0.2f + 0.65f * std::abs(std::sin(phase) * std::cos(phase * 0.37f))) * (static_cast<float>(body.getHeight()) * 0.45f);
                g.fillRect(static_cast<float>(x), cy - amp, 2.0f, amp * 2.0f);
            }
        } else {
            g.setColour(NormaLookAndFeel::colour(trackColor).withAlpha(0.9f));
            for (int n = 0; n < 8; ++n) {
                const int nx = body.getX() + n * (body.getWidth() / 8);
                const int ny = body.getY() + ((n * 7) % 3) * 10 + 4;
                g.fillRoundedRectangle(static_cast<float>(nx), static_cast<float>(ny),
                                       static_cast<float>(body.getWidth() / 8 - 6), 6.0f, 2.0f);
            }
        }
    }
}

void MainComponent::paintBottomPane(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(area);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(area.getX(), area.getY(), area.getWidth(), 1);

    auto bar = area.removeFromTop(px(norma::core::size::row));
    g.fillRect(bar.getX(), bar.getBottom() - 1, bar.getWidth(), 1);

    auto content = area.reduced(px(norma::core::space::s12), px(norma::core::space::s8));
    if (activeBottomTab == BottomTab::mixer) {
        const char* names[] = { "Audio 1 - Vocals", "Inst 1 - MIDI", "Bus 1 - Reverb", "Stereo Out" };
        const std::uint32_t colors[] = { d.track_audio, d.track_midi, d.track_bus, d.track_stack };
        for (int i = 0; i < 4; ++i) {
            auto strip = content.removeFromLeft(112);
            content.removeFromLeft(px(norma::core::space::s8));
            g.setColour(NormaLookAndFeel::colour(t.surface_base));
            g.fillRoundedRectangle(strip.toFloat(), norma::core::radius::md);
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.drawRoundedRectangle(strip.toFloat().reduced(0.5f), norma::core::radius::md, norma::core::border::width);
            g.setColour(NormaLookAndFeel::colour(colors[i]));
            g.fillRect(strip.getX() + 2, strip.getY() + 2, strip.getWidth() - 4, 3);
            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.setFont(laf.makeFont(norma::core::text::label));
            g.drawFittedText(names[i], strip.reduced(px(norma::core::space::s6), px(norma::core::space::s8)).withHeight(20),
                             juce::Justification::centred, 1);

            auto mWell = strip.reduced(px(norma::core::space::s16), px(norma::core::space::s12)).withTrimmedTop(24);
            paintMeterWell(g, mWell.removeFromRight(12), i == 0 ? smoothedInputPeak : 0.0f, false);
        }
    } else {
        auto pianoArea = content;
        g.setColour(NormaLookAndFeel::colour(t.surface_base));
        g.fillRoundedRectangle(pianoArea.toFloat(), norma::core::radius::md);
        auto keysGutter = pianoArea.removeFromLeft(56);
        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRect(keysGutter);
        for (int r = 0; r < 10; ++r) {
            const int y = pianoArea.getY() + r * (pianoArea.getHeight() / 10);
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.fillRect(pianoArea.getX(), y, pianoArea.getWidth(), 1);
            g.fillRect(keysGutter.getX(), y, keysGutter.getWidth(), 1);
        }
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::meta, true));
        g.drawText("C3", keysGutter.withHeight(18).withY(keysGutter.getCentreY() - 9).reduced(6, 0), juce::Justification::centredRight);
    }
}

void MainComponent::paintMeterWell(juce::Graphics& g, juce::Rectangle<int> area, float peakLevel, bool horizontal)
{
    if (area.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto rf = area.toFloat();

    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(rf, norma::core::radius::xs);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(rf.reduced(0.5f), norma::core::radius::xs, norma::core::border::width);

    const float clamped = std::clamp(peakLevel, 0.0f, 1.0f);
    if (clamped <= 0.005f)
        return;

    const auto fillCol = clamped > 0.88f
                             ? NormaLookAndFeel::colour(d.meterClip)
                             : (clamped > 0.65f ? NormaLookAndFeel::colour(d.meterWarn) : NormaLookAndFeel::colour(d.meterSafe));

    g.setColour(fillCol);
    if (horizontal) {
        const float w = rf.getWidth() * clamped;
        g.fillRoundedRectangle(rf.withWidth(w).reduced(1.0f), norma::core::radius::xs);
    } else {
        const float h = rf.getHeight() * clamped;
        g.fillRoundedRectangle(rf.withTop(rf.getBottom() - h).reduced(1.0f), norma::core::radius::xs);
    }
}

void MainComponent::timerCallback()
{
    const float rawIn = session.consumeInputPeak();
    const float rawOut = session.getOutputPeak();
    smoothedInputPeak = std::max(rawIn, smoothedInputPeak * 0.82f);
    smoothedMasterPeak = std::max(rawOut, smoothedMasterPeak * 0.82f);
    repaint();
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
