#include "ui/views/KantusSynthEditorView.h"

#include "engine/LibraryManifest.h"
#include "engine/PatchLibrary.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr int kUiRefreshHz = 20;
constexpr int kFirstKeyboardNote = 48; // C3
constexpr int kNumKeyboardOctaves = 3;
constexpr int kLastKeyboardNote = kFirstKeyboardNote + kNumKeyboardOctaves * 12 - 1; // B5

bool isBlackKeyNote(int midiNote) noexcept
{
    switch (midiNote % 12) {
        case 1:
        case 3:
        case 6:
        case 8:
        case 10: return true;
        default: return false;
    }
}

int mapPresetIndexToCategory(int presetIdx) noexcept
{
    switch (presetIdx) {
        case 0: case 1: case 5: case 6: case 7: return 1; // Keys & Piano
        case 2: case 8: case 9:                 return 2; // Synth & Pads
        case 4: case 10:                        return 3; // Bass
        case 11: case 12: case 13:              return 4; // Strings & Brass
        case 3:                                 return 5; // Drums
        default:                                return 1;
    }
}

int fallbackSynthPresetToIndex(const juce::String& slug) noexcept
{
    if (slug == "acoustic_keys") return 1;
    if (slug == "analog_pad") return 2;
    if (slug == "studio_drums") return 3;
    if (slug == "studio_bass") return 4;
    if (slug == "wurli_reed_ep") return 5;
    if (slug == "drawbar_organ") return 6;
    if (slug == "funky_clav") return 7;
    if (slug == "poly_saw_pad") return 8;
    if (slug == "juno_brass") return 9;
    if (slug == "sub_synth_bass") return 10;
    if (slug == "plucked_nylon") return 11;
    if (slug == "ensemble_strings") return 12;
    if (slug == "brass_section") return 13;
    return 0;
}

} // namespace

KantusSynthEditorView::KantusSynthEditorView(StarterInstrumentPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : synthPlugin(&plugin), laf(lookAndFeel)
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);

    prevSoundBtn.setWantsKeyboardFocus(true);
    prevSoundBtn.setTooltip("Previous voice preset");
    prevSoundBtn.onClick = [this] { stepSound(-1); };
    addAndMakeVisible(prevSoundBtn);

    nextSoundBtn.setWantsKeyboardFocus(true);
    nextSoundBtn.setTooltip("Next voice preset");
    nextSoundBtn.onClick = [this] { stepSound(1); };
    addAndMakeVisible(nextSoundBtn);

    soundTitleLabel.setFont(laf.makeFont(norma::core::text::strong));
    soundTitleLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(soundTitleLabel);

    static constexpr const char* kTabNames[3] { "Browse", "Perform", "Shape" };
    for (std::size_t i = 0; i < tabButtons.size(); ++i) {
        auto& btn = tabButtons[i];
        btn.setButtonText(kTabNames[i]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < tabButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] { setActiveTab(static_cast<Tab>(i)); };
        addAndMakeVisible(btn);
    }

    initButton.setWantsKeyboardFocus(true);
    initButton.setTooltip("Reset synth tone, filter, LFO, and Transform Pad");
    initButton.onClick = [this] {
        if (auto* p = synthPlugin.get()) {
            studio_ui::beginGestureTransaction(p, "Init Kantus Synth");
            p->resetSynthControls();
            syncFromPlugin();
            repaint();
        }
    };
    addAndMakeVisible(initButton);

    bypassButton.setClickingTogglesState(true);
    bypassButton.setWantsKeyboardFocus(true);
    bypassButton.onClick = [this] {
        if (auto* p = synthPlugin.get()) {
            studio_ui::beginGestureTransaction(p, "Toggle Synth Active");
            p->setEnabled(bypassButton.getToggleState());
            syncFromPlugin();
            repaint();
        }
    };
    addAndMakeVisible(bypassButton);

    // Browse controls
    static constexpr const char* kCatNames[kNumBrowseCats] {
        "All Voices", "Keys & Piano", "Synth & Pads", "Bass",
        "Strings & Brass", "Drums", "Sample Banks", "Patch Library"
    };
    for (int i = 0; i < kNumBrowseCats; ++i) {
        auto& btn = catButtons[static_cast<std::size_t>(i)];
        btn.setButtonText(kCatNames[i]);
        btn.setWantsKeyboardFocus(true);
        btn.onClick = [this, i] { setActiveCategory(i); };
        addAndMakeVisible(btn);
    }

    searchBox.setTextToShowWhenEmpty("Search sounds",
                                     NormaLookAndFeel::colour(laf.theme().text_tertiary));
    searchBox.setFont(laf.makeFont(norma::core::text::body));
    searchBox.onTextChange = [this] { rebuildFilteredSounds(); };
    addAndMakeVisible(searchBox);

    soundListBox.setModel(this);
    soundListBox.setRowHeight(studio_ui::px(norma::core::space::s24));
    addAndMakeVisible(soundListBox);

    loadSoundBtn.setWantsKeyboardFocus(true);
    loadSoundBtn.onClick = [this] {
        const int row = soundListBox.getSelectedRow();
        if (row >= 0)
            loadSelectedSound(row);
    };
    addAndMakeVisible(loadSoundBtn);

    // Perform knobs: 8 Macro + 4 ADSR
    auto rep = [this] { repaint(); };
    studio_ui::setupStudioKnob(*this, laf, plugin, macroKnobs[0], "cutoffHz", "Cutoff", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, macroKnobs[1], "resonance", "Resonance", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, macroKnobs[2], "brightness", "Brightness", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, macroKnobs[3], "drive", "Drive", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, macroKnobs[4], "lfoRateHz", "LFO Rate", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, macroKnobs[5], "lfoDepth", "LFO Depth", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, macroKnobs[6], "spaceMix", "Space", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, macroKnobs[7], "width", "Width", updatingControls, rep);

    studio_ui::setupStudioKnob(*this, laf, plugin, adsrKnobs[0], "envAttack", "Attack", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, adsrKnobs[1], "envDecay", "Decay", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, adsrKnobs[2], "envSustain", "Sustain", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, adsrKnobs[3], "envRelease", "Release", updatingControls, rep);

    // Shape controls
    const auto fTypes = StarterInstrumentPlugin::getFilterTypeNames();
    for (std::size_t i = 0; i < filterTypeButtons.size(); ++i) {
        auto& btn = filterTypeButtons[i];
        btn.setButtonText(fTypes[static_cast<int>(i)]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < filterTypeButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = synthPlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Change Synth Filter");
                if (auto fp = studio_ui::findParamById(*p, "filterType"))
                    fp->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    const auto lTargets = StarterInstrumentPlugin::getLfoTargetNames();
    for (std::size_t i = 0; i < lfoTargetButtons.size(); ++i) {
        auto& btn = lfoTargetButtons[i];
        btn.setButtonText(lTargets[static_cast<int>(i)]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < lfoTargetButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = synthPlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Change LFO Target");
                if (auto lp = studio_ui::findParamById(*p, "lfoTarget"))
                    lp->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    const auto bModes = StarterInstrumentPlugin::getLayerBModeNames();
    for (std::size_t i = 0; i < layerBModeButtons.size(); ++i) {
        auto& btn = layerBModeButtons[i];
        btn.setButtonText(bModes[static_cast<int>(i)]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < layerBModeButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = synthPlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Change Layer B Oscillator");
                if (auto bp = studio_ui::findParamById(*p, "layerBMode"))
                    bp->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                if (i > 0) {
                    if (auto mp = studio_ui::findParamById(*p, "layerBMix"))
                        if (mp->getCurrentValue() < 5.0f)
                            mp->setParameter(32.0f, juce::sendNotificationSync);
                }
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    static constexpr const char* kOctLabels[5] { "-2 oct", "-1 oct", "0", "+1 oct", "+2 oct" };
    for (std::size_t i = 0; i < layerBOctButtons.size(); ++i) {
        auto& btn = layerBOctButtons[i];
        btn.setButtonText(kOctLabels[i]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < layerBOctButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, oct = static_cast<float>(static_cast<int>(i) - 2)] {
            if (auto* p = synthPlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Change Layer B Octave");
                if (auto op = studio_ui::findParamById(*p, "layerBOctave"))
                    op->setParameter(oct, juce::sendNotificationSync);
                syncFromPlugin();
            }
        };
        addAndMakeVisible(btn);
    }

    studio_ui::setupStudioKnob(*this, laf, plugin, shapeKnobs[0], "filterEnv", "Filter Env", updatingControls, rep);
    studio_ui::setupStudioKnob(*this, laf, plugin, shapeKnobs[1], "layerBMix", "Layer B Mix", updatingControls, rep);

    rebuildSoundCatalog();
    rebuildFilteredSounds();
    setSize(studio_ui::px(norma::core::space::s48 * 16.5f),
            studio_ui::px(norma::core::space::s48 * 10.8f));
    setActiveTab(Tab::perform);
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(kUiRefreshHz);
}

KantusSynthEditorView::~KantusSynthEditorView()
{
    stopTimer();
    if (heldAuditionNote >= 0)
        if (auto* p = synthPlugin.get())
            p->triggerAuditionNote(heldAuditionNote, 0.0f, false);
    setLookAndFeel(nullptr);
}

void KantusSynthEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void KantusSynthEditorView::applyThemeColours()
{
    const auto& t = laf.theme();
    soundTitleLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
    for (auto* b : { &prevSoundBtn, &nextSoundBtn, &initButton, &loadSoundBtn }) {
        b->setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.text_primary));
        b->setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_primary));
    }
    NormaLookAndFeel::makeField(searchBox);
    searchBox.setColour(juce::TextEditor::textColourId, NormaLookAndFeel::colour(t.text_primary));
    soundListBox.setColour(juce::ListBox::backgroundColourId, NormaLookAndFeel::colour(t.surface_sunken));
    for (auto& k : macroKnobs)
        studio_ui::applyStudioKnobTheme(k, laf);
    for (auto& k : adsrKnobs)
        studio_ui::applyStudioKnobTheme(k, laf);
    for (auto& k : shapeKnobs)
        studio_ui::applyStudioKnobTheme(k, laf);
    syncFromPlugin();
}

void KantusSynthEditorView::setActiveTabForTests(Tab tab)
{
    setActiveTab(tab);
}

int KantusSynthEditorView::getNativeIndexForPatchIdForTest(const juce::String& patchId) const
{
    for (const auto& sound : allSounds)
        if (sound.kind == SoundEntry::Kind::patchFile && sound.patchId == patchId)
            return sound.nativeIndex;

    return -1;
}

juce::File KantusSynthEditorView::getBankFileForPatchIdForTest(const juce::String& patchId) const
{
    for (const auto& sound : allSounds)
        if (sound.kind == SoundEntry::Kind::patchFile && sound.patchId == patchId)
            return sound.bankFile;

    return {};
}

void KantusSynthEditorView::setLoadingIndicatorForTest(bool visible, float progress)
{
    loadingIndicatorVisible = visible;
    loadingIndicatorProgress = juce::jlimit(0.0f, 1.0f, progress);
    loadingShownAtMs = juce::Time::getMillisecondCounter();
    soundTitleLabel.setBorderSize(
        juce::BorderSize<int>(0, 0, 0, visible ? studio_ui::px(norma::core::space::s48 * 1.5f) : 0));

    if (visible)
        soundTitleLabel.setText("Loading", juce::dontSendNotification);

    repaint(headerBounds);
}

void KantusSynthEditorView::setActiveTab(Tab tab)
{
    activeTab = tab;
    const bool isBrowse = (tab == Tab::browse);
    const bool isPerform = (tab == Tab::perform);
    const bool isShape = (tab == Tab::shape);

    for (auto& b : catButtons)
        b.setVisible(isBrowse);
    searchBox.setVisible(isBrowse);
    soundListBox.setVisible(isBrowse);
    loadSoundBtn.setVisible(isBrowse);

    for (auto& k : macroKnobs) {
        k.title.setVisible(isPerform);
        k.readout.setVisible(isPerform);
        if (k.slider != nullptr)
            k.slider->setVisible(isPerform);
    }
    for (auto& k : adsrKnobs) {
        k.title.setVisible(isPerform);
        k.readout.setVisible(isPerform);
        if (k.slider != nullptr)
            k.slider->setVisible(isPerform);
    }

    for (auto& b : filterTypeButtons)
        b.setVisible(isShape);
    for (auto& b : lfoTargetButtons)
        b.setVisible(isShape);
    for (auto& b : layerBModeButtons)
        b.setVisible(isShape);
    for (auto& b : layerBOctButtons)
        b.setVisible(isShape);
    for (auto& k : shapeKnobs) {
        k.title.setVisible(isShape);
        k.readout.setVisible(isShape);
        if (k.slider != nullptr)
            k.slider->setVisible(isShape);
    }

    resized();
    syncFromPlugin();
    repaint();
}

void KantusSynthEditorView::setActiveCategory(int idx)
{
    selectedCategory = std::clamp(idx, 0, kNumBrowseCats - 1);
    rebuildFilteredSounds();
    syncFromPlugin();
    repaint();
}

void KantusSynthEditorView::rebuildSoundCatalog()
{
    allSounds.clear();
    const auto names = StarterInstrumentPlugin::getPresetNames();
    static constexpr const char* kCatNames[6] {
        "All", "Keys & Piano", "Synth & Pads", "Bass", "Strings & Brass", "Drums"
    };
    for (int i = 0; i < names.size(); ++i) {
        const int catIdx = mapPresetIndexToCategory(i);
        allSounds.push_back({
            SoundEntry::Kind::nativeVoice,
            names[i],
            kCatNames[catIdx],
            "Built-in Kantus Synth voice",
            i,
            {},
            {},
            0
        });
    }

    // Instrument .kpatch entries
    PatchLibrary& patchLib = PatchLibrary::shared();
    patchLib.refresh();
    for (const auto* info : patchLib.listPatches({}, {}, "instrument")) {
        if (info == nullptr)
            continue;
        SoundEntry entry;
        entry.kind = SoundEntry::Kind::patchFile;
        entry.title = info->name;
        entry.category = "Patch Library";
        entry.subtitle = info->category + juce::String::fromUTF8(" \xc2\xb7 ") + info->subcategory;
        entry.patchId = info->id;
        entry.nativeIndex = fallbackSynthPresetToIndex(info->fallbackSynthPreset);
        if (info->preferredKind == "sfz" && info->preferredRelPath.isNotEmpty()) {
            const auto f = PatchLibrary::resolvePreferredInstrument(*info);
            if (f.existsAsFile())
                entry.bankFile = f;
        }
        allSounds.push_back(std::move(entry));
    }

    // Discovered SFZ / SF2 banks under the content root. The shared cached scan builds the
    // list once per content change instead of once per editor build.
    const auto contentRoot = PatchLibrary::contentRoot();
    const auto contentFiles = LibraryManifest::contentFiles(contentRoot);
    int bankCount = 0;

    for (const auto& file : contentFiles) {
        const auto extension = file.getFileExtension().toLowerCase();

        if (extension != ".sfz" && extension != ".sf2")
            continue;

        if (++bankCount > 128)
            break;

        allSounds.push_back({
            SoundEntry::Kind::sampleBank,
            file.getFileNameWithoutExtension(),
            "Sample Banks",
            file.getParentDirectory().getFileName() + " (" + file.getFileExtension().toUpperCase().substring(1) + ")",
            -1,
            {},
            file,
            0
        });
    }
}

void KantusSynthEditorView::rebuildFilteredSounds()
{
    filteredSounds.clear();
    const auto query = searchBox.getText().trim().toLowerCase();
    static constexpr const char* kCatMatch[kNumBrowseCats] {
        "", "Keys & Piano", "Synth & Pads", "Bass", "Strings & Brass", "Drums", "Sample Banks", "Patch Library"
    };

    for (int i = 0; i < static_cast<int>(allSounds.size()); ++i) {
        const auto& e = allSounds[static_cast<std::size_t>(i)];
        if (selectedCategory > 0 && e.category != kCatMatch[selectedCategory])
            continue;
        if (query.isNotEmpty()
            && !e.title.toLowerCase().contains(query)
            && !e.category.toLowerCase().contains(query)
            && !e.subtitle.toLowerCase().contains(query))
            continue;
        filteredSounds.push_back(i);
    }

    soundListBox.updateContent();
    if (!filteredSounds.empty() && soundListBox.getSelectedRow() < 0)
        soundListBox.selectRow(0, true, false);
    repaint(browseInfoBounds);
}

void KantusSynthEditorView::loadSelectedSound(int rowIndex)
{
    auto* p = synthPlugin.get();
    if (p == nullptr || rowIndex < 0 || rowIndex >= static_cast<int>(filteredSounds.size()))
        return;

    const auto& entry = allSounds[static_cast<std::size_t>(filteredSounds[static_cast<std::size_t>(rowIndex)])];
    if (entry.kind == SoundEntry::Kind::sampleBank || (entry.kind == SoundEntry::Kind::patchFile && entry.bankFile.existsAsFile())) {
        const auto& f = entry.bankFile;
        if (f.existsAsFile()) {
            if (f.hasFileExtension(".sf2"))
                p->loadSf2FileAsync(f, entry.sf2Preset, nullptr);
            else
                p->loadSfzFileAsync(f, nullptr);
        }
    } else if (entry.nativeIndex >= 0) {
        studio_ui::beginGestureTransaction(p, "Change Synth Sound");
        p->setPreset(entry.nativeIndex);
    }
    syncFromPlugin();
    repaint();
}

void KantusSynthEditorView::stepSound(int delta)
{
    auto* p = synthPlugin.get();
    if (p == nullptr)
        return;
    const int next = (p->getPreset() + delta + StarterInstrumentPlugin::kNumBuiltInPresets)
                     % StarterInstrumentPlugin::kNumBuiltInPresets;
    studio_ui::beginGestureTransaction(p, "Step Synth Preset");
    p->setPreset(next);
    syncFromPlugin();
    repaint();
}

int KantusSynthEditorView::getNumRows()
{
    return static_cast<int>(filteredSounds.size());
}

void KantusSynthEditorView::paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
    if (rowNumber < 0 || rowNumber >= static_cast<int>(filteredSounds.size()))
        return;
    const auto& t = laf.theme();
    const auto& entry = allSounds[static_cast<std::size_t>(filteredSounds[static_cast<std::size_t>(rowNumber)])];

    if (rowIsSelected) {
        const float highlightPad = static_cast<float>(studio_ui::px(norma::core::space::s2));
        g.setColour(NormaLookAndFeel::colour(t.accent_fill));
        g.fillRoundedRectangle(juce::Rectangle<float>(highlightPad, highlightPad * 0.5f,
                                                      static_cast<float>(width) - highlightPad * 2.0f,
                                                      static_cast<float>(height) - highlightPad),
                               norma::core::radius::xs);
    }

    auto textArea = juce::Rectangle<int>(studio_ui::px(norma::core::space::s8), 0,
                                         width - studio_ui::px(norma::core::space::s16), height);
    g.setColour(NormaLookAndFeel::colour(rowIsSelected ? t.accent_onFill : t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::label, rowIsSelected));
    g.drawFittedText(entry.title, textArea.removeFromLeft(width * 62 / 100), juce::Justification::centredLeft, 1);

    g.setColour(NormaLookAndFeel::colour(rowIsSelected ? t.accent_onFill : t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawFittedText(entry.category, textArea, juce::Justification::centredRight, 1);
}

void KantusSynthEditorView::selectedRowsChanged(int /*lastRowSelected*/)
{
    repaint(browseInfoBounds);
}

void KantusSynthEditorView::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
    loadSelectedSound(row);
}

void KantusSynthEditorView::syncFromPlugin()
{
    auto* p = synthPlugin.get();
    if (p == nullptr)
        return;

    updatingControls = true;
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    const bool loadingNow = p->isSfzLoadInProgress();
    const auto nowMs = juce::Time::getMillisecondCounter();
    const bool loadingWasVisible = loadingIndicatorVisible;

    if (loadingNow) {
        if (loadingStartedMs == 0)
            loadingStartedMs = nowMs;
        if (! loadingIndicatorVisible && nowMs - loadingStartedMs >= 250) {
            loadingIndicatorVisible = true;
            loadingShownAtMs = nowMs;
        }
        if (loadingIndicatorVisible)
            loadingIndicatorProgress = juce::jlimit(0.0f, 1.0f, p->getSfzLoadProgress());
    } else {
        loadingStartedMs = 0;
        if (loadingIndicatorVisible && nowMs - loadingShownAtMs >= 500)
            loadingIndicatorVisible = false;
    }

    soundTitleLabel.setBorderSize(
        juce::BorderSize<int>(0, 0, 0, loadingIndicatorVisible
                                          ? studio_ui::px(norma::core::space::s48 * 1.5f)
                                          : 0));

    if (loadingNow) {
        const auto name = p->getPendingBankDisplayName();
        soundTitleLabel.setText(loadingIndicatorVisible ? "Loading " + name
                                                        : "Loading: " + name,
                                juce::dontSendNotification);
    } else if (p->isSf2Loaded()) {
        soundTitleLabel.setText(p->getLoadedSf2PresetName().isNotEmpty()
                                    ? p->getLoadedSf2PresetName()
                                    : p->getLoadedSfzFile().getFileNameWithoutExtension(),
                                juce::dontSendNotification);
    } else if (p->isSfzLoaded()) {
        const auto samples = p->getLoadedSfzFile();
        auto* track = dynamic_cast<te::AudioTrack*>(p->getOwnerTrack());
        const auto name = track != nullptr ? PatchLibrary::soundNameOnTrack(*track, samples) : juce::String();
        soundTitleLabel.setText(name.isNotEmpty() ? name : samples.getFileNameWithoutExtension(), juce::dontSendNotification);
    } else {
        const auto names = StarterInstrumentPlugin::getPresetNames();
        soundTitleLabel.setText(names[std::clamp(p->getPreset(), 0, names.size() - 1)], juce::dontSendNotification);
    }

    const bool active = p->isEnabled();
    bypassButton.setButtonText(active ? "Active" : "Bypassed");
    studio_ui::styleTogglePill(bypassButton, laf, active, t.accent_fill, t.accent_onFill);

    for (std::size_t i = 0; i < tabButtons.size(); ++i)
        studio_ui::styleTogglePill(tabButtons[i], laf, static_cast<int>(activeTab) == static_cast<int>(i),
                                   t.accent_fill, t.accent_onFill);

    for (int i = 0; i < kNumBrowseCats; ++i)
        studio_ui::styleTogglePill(catButtons[static_cast<std::size_t>(i)], laf, selectedCategory == i,
                                   t.accent_fill, t.accent_onFill);

    const auto syncRadioRow = [&](auto& arr, const char* paramId, int minV, int maxV, int offset = 0) {
        int val = offset;
        if (auto prm = studio_ui::findParamById(*p, paramId))
            val = std::clamp(juce::roundToInt(prm->getCurrentValue()), minV, maxV);
        for (std::size_t i = 0; i < arr.size(); ++i)
            studio_ui::styleTogglePill(arr[i], laf, static_cast<int>(i) + offset == val, t.accent_fill, t.accent_onFill);
    };
    syncRadioRow(filterTypeButtons, "filterType", 0, 2);
    syncRadioRow(lfoTargetButtons, "lfoTarget", 0, 2);
    syncRadioRow(layerBModeButtons, "layerBMode", 0, 6);
    syncRadioRow(layerBOctButtons, "layerBOctave", -2, 2, -2);

    for (auto& k : macroKnobs)
        studio_ui::syncStudioKnob(k);
    for (auto& k : adsrKnobs)
        studio_ui::syncStudioKnob(k);
    for (auto& k : shapeKnobs)
        studio_ui::syncStudioKnob(k);

    updatingControls = false;

    if (loadingWasVisible != loadingIndicatorVisible)
        repaint(headerBounds);
}

void KantusSynthEditorView::timerCallback()
{
    syncFromPlugin();
    if (loadingIndicatorVisible) {
        repaint(headerBounds);
        return;
    }

    if (activeTab == Tab::perform && !morphPadBounds.isEmpty()) {
        auto* p = synthPlugin.get();
        auto val = [p](const char* id) {
            if (p == nullptr)
                return 0.0f;
            if (auto param = studio_ui::findParamById(*p, id))
                return param->getCurrentValue();
            return 0.0f;
        };
        const float coords[] { val("morphX"), val("morphY"), val("cutoffHz"), val("resonance") };
        std::uint64_t key = 1469598103934665603ull;
        for (const float v : coords) {
            std::uint32_t bits = 0;
            std::memcpy(&bits, &v, sizeof(bits));
            key = (key ^ bits) * 1099511628211ull;
        }
        if (key != lastPerformDisplayKey) {
            lastPerformDisplayKey = key;
            repaint(morphPadBounds);
        }
    }
}

int KantusSynthEditorView::hitTestKeyboard(juce::Point<int> pos) const noexcept
{
    if (!keyboardBounds.contains(pos))
        return -1;
    const auto area = keyboardBounds.toFloat().reduced(static_cast<float>(studio_ui::px(norma::core::space::s2)));
    const int whiteCount = kNumKeyboardOctaves * 7;
    const float whiteW = area.getWidth() / static_cast<float>(whiteCount);
    const float blackH = area.getHeight() * 0.62f;

    // Pass 1: black keys (front z-order)
    int whiteIdx = 0;
    for (int note = kFirstKeyboardNote; note <= kLastKeyboardNote; ++note) {
        if (isBlackKeyNote(note)) {
            const float bx = area.getX() + static_cast<float>(whiteIdx) * whiteW - whiteW * 0.30f;
            const juce::Rectangle<float> br(bx, area.getY(), whiteW * 0.60f, blackH);
            if (br.contains(pos.toFloat()))
                return note;
        } else {
            ++whiteIdx;
        }
    }

    // Pass 2: white keys
    whiteIdx = 0;
    for (int note = kFirstKeyboardNote; note <= kLastKeyboardNote; ++note) {
        if (!isBlackKeyNote(note)) {
            const juce::Rectangle<float> wr(area.getX() + static_cast<float>(whiteIdx) * whiteW,
                                            area.getY(), whiteW, area.getHeight());
            if (wr.contains(pos.toFloat()))
                return note;
            ++whiteIdx;
        }
    }
    return -1;
}

void KantusSynthEditorView::updateMorphFromPoint(juce::Point<int> pos)
{
    auto* p = synthPlugin.get();
    if (p == nullptr || morphPadBounds.isEmpty())
        return;
    auto inner = morphPadBounds.reduced(studio_ui::px(norma::core::space::s12));
    inner.removeFromTop(studio_ui::px(norma::core::font::lineHeight::xs + norma::core::space::s6));
    const auto puckArea = inner.toFloat().reduced(norma::core::space::s8 * 1.5f);
    const float x = std::clamp((static_cast<float>(pos.x) - puckArea.getX()) / std::max(1.0f, puckArea.getWidth()), 0.0f, 1.0f);
    const float y = std::clamp((static_cast<float>(pos.y) - puckArea.getY()) / std::max(1.0f, puckArea.getHeight()), 0.0f, 1.0f);
    p->setTransformPad(x, y);
    repaint(morphPadBounds);
}

void KantusSynthEditorView::mouseDown(const juce::MouseEvent& event)
{
    const auto pos = event.getPosition();
    if (activeTab == Tab::perform && morphPadBounds.contains(pos)) {
        draggingMorph = true;
        if (auto* p = synthPlugin.get())
            studio_ui::beginGestureTransaction(p, "Adjust Transform Pad");
        updateMorphFromPoint(pos);
        return;
    }

    const int note = hitTestKeyboard(pos);
    if (note >= 0) {
        heldAuditionNote = note;
        if (auto* p = synthPlugin.get())
            p->triggerAuditionNote(note, 0.85f, true);
        repaint(keyboardBounds);
    }
}

void KantusSynthEditorView::mouseDrag(const juce::MouseEvent& event)
{
    const auto pos = event.getPosition();
    if (draggingMorph) {
        updateMorphFromPoint(pos);
        return;
    }

    const int note = hitTestKeyboard(pos);
    if (note != heldAuditionNote) {
        if (auto* p = synthPlugin.get()) {
            if (heldAuditionNote >= 0)
                p->triggerAuditionNote(heldAuditionNote, 0.0f, false);
            if (note >= 0)
                p->triggerAuditionNote(note, 0.85f, true);
        }
        heldAuditionNote = note;
        repaint(keyboardBounds);
    }
}

void KantusSynthEditorView::mouseUp(const juce::MouseEvent&)
{
    draggingMorph = false;
    if (heldAuditionNote >= 0) {
        if (auto* p = synthPlugin.get())
            p->triggerAuditionNote(heldAuditionNote, 0.0f, false);
        heldAuditionNote = -1;
        repaint(keyboardBounds);
    }
}

void KantusSynthEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBounds = area.removeFromTop(rowH);
    auto hdr = headerBounds;

    const int bypassW = studio_ui::px(norma::core::space::s48 + norma::core::space::s24);
    const int initW = studio_ui::px(norma::core::space::s48 + norma::core::space::s4);
    const int tabBarW = studio_ui::px(norma::core::space::s48 * 4.5f);
    bypassButton.setBounds(hdr.removeFromRight(bypassW).withSizeKeepingCentre(bypassW, ctrlSm));
    hdr.removeFromRight(gap6);
    initButton.setBounds(hdr.removeFromRight(initW).withSizeKeepingCentre(initW, ctrlSm));
    hdr.removeFromRight(gap8);

    auto tArea = hdr.removeFromRight(tabBarW).withSizeKeepingCentre(tabBarW, ctrlSm);
    const int tBtnW = std::max(1, tArea.getWidth() / 3);
    for (int i = 0; i < 3; ++i)
        tabButtons[static_cast<std::size_t>(i)].setBounds(i == 2 ? tArea : tArea.removeFromLeft(tBtnW));
    hdr.removeFromRight(gap8);

    hdr.removeFromLeft(studio_ui::px(norma::core::space::s48 * 2.4f));
    const int stepW = studio_ui::px(norma::core::space::s24);
    prevSoundBtn.setBounds(hdr.removeFromLeft(stepW).withSizeKeepingCentre(stepW, ctrlSm));
    hdr.removeFromLeft(gap6 / 2);
    nextSoundBtn.setBounds(hdr.removeFromLeft(stepW).withSizeKeepingCentre(stepW, ctrlSm));
    hdr.removeFromLeft(gap8);
    soundTitleLabel.setBounds(hdr);

    area.removeFromTop(gap8);
    keyboardBounds = area.removeFromBottom(studio_ui::px(norma::core::space::s48 + norma::core::space::s12));
    area.removeFromBottom(gap8);
    bodyBounds = area;

    // Browse tab layout
    auto bArea = bodyBounds;
    browseCatBounds = bArea.removeFromLeft(studio_ui::px(norma::core::space::s48 * 3.1f));
    bArea.removeFromLeft(gap8);
    browseInfoBounds = bArea.removeFromRight(studio_ui::px(norma::core::space::s48 * 4.2f));
    bArea.removeFromRight(gap8);
    browseListBounds = bArea;

    auto catIn = browseCatBounds.reduced(gap6);
    for (int i = 0; i < kNumBrowseCats; ++i) {
        catButtons[static_cast<std::size_t>(i)].setBounds(catIn.removeFromTop(ctrlSm));
        catIn.removeFromTop(gap6 / 2);
    }
    auto listIn = browseListBounds.reduced(gap6);
    searchBox.setBounds(listIn.removeFromTop(ctrlSm));
    listIn.removeFromTop(gap6);
    soundListBox.setBounds(listIn);
    auto infoIn = browseInfoBounds.reduced(gap8);
    loadSoundBtn.setBounds(infoIn.removeFromBottom(ctrlSm + gap6 / 2));

    // Perform tab layout
    auto pArea = bodyBounds;
    morphPadBounds = pArea.removeFromLeft(pArea.getWidth() * 48 / 100);
    pArea.removeFromLeft(gap8);
    adsrCardBounds = pArea.removeFromBottom(studio_ui::px(norma::core::space::s48 * 2.0f));
    pArea.removeFromBottom(gap8);
    macroCardBounds = pArea;
    studio_ui::layoutKnobGrid(macroKnobs, macroCardBounds.reduced(gap8), 4, 2);
    studio_ui::layoutKnobGrid(adsrKnobs, adsrCardBounds.reduced(gap8), 4, 1);

    // Shape tab layout
    auto sArea = bodyBounds;
    shapeFilterBounds = sArea.removeFromLeft(sArea.getWidth() / 2 - gap6);
    sArea.removeFromLeft(gap8);
    shapeLayerBounds = sArea;

    auto sf = shapeFilterBounds.reduced(gap8);
    auto fRow = sf.removeFromTop(ctrlSm);
    const int fBtnW = std::max(1, fRow.getWidth() / 3);
    for (int i = 0; i < 3; ++i)
        filterTypeButtons[static_cast<std::size_t>(i)].setBounds(i == 2 ? fRow : fRow.removeFromLeft(fBtnW));
    auto knob0Rect = sf.removeFromBottom(studio_ui::px(norma::core::space::s48 * 2.2f));
    const int labelH = studio_ui::px(norma::core::font::lineHeight::xs);
    shapeKnobs[0].title.setBounds(knob0Rect.removeFromTop(labelH));
    shapeKnobs[0].readout.setBounds(knob0Rect.removeFromBottom(labelH));
    if (shapeKnobs[0].slider != nullptr)
        shapeKnobs[0].slider->setBounds(knob0Rect.withSizeKeepingCentre(studio_ui::px(norma::core::space::s48 + norma::core::space::s24),
                                                                       knob0Rect.getHeight()));

    auto sl = shapeLayerBounds.reduced(gap8);
    auto bRow = sl.removeFromTop(ctrlSm);
    const int bBtnW = std::max(1, bRow.getWidth() / static_cast<int>(layerBModeButtons.size()));
    for (std::size_t i = 0; i < layerBModeButtons.size(); ++i)
        layerBModeButtons[i].setBounds((i + 1 == layerBModeButtons.size()) ? bRow : bRow.removeFromLeft(bBtnW));
    sl.removeFromTop(gap6);
    auto oRow = sl.removeFromTop(ctrlSm);
    const int oBtnW = std::max(1, oRow.getWidth() / static_cast<int>(layerBOctButtons.size()));
    for (std::size_t i = 0; i < layerBOctButtons.size(); ++i)
        layerBOctButtons[i].setBounds((i + 1 == layerBOctButtons.size()) ? oRow : oRow.removeFromLeft(oBtnW));
    sl.removeFromTop(gap6);
    auto lRow = sl.removeFromTop(ctrlSm);
    const int lBtnW = std::max(1, lRow.getWidth() / static_cast<int>(lfoTargetButtons.size()));
    for (int i = 0; i < 3; ++i)
        lfoTargetButtons[static_cast<std::size_t>(i)].setBounds(i == 2 ? lRow : lRow.removeFromLeft(lBtnW));
    auto knob1Rect = sl.removeFromBottom(studio_ui::px(norma::core::space::s48 * 2.2f));
    shapeKnobs[1].title.setBounds(knob1Rect.removeFromTop(labelH));
    shapeKnobs[1].readout.setBounds(knob1Rect.removeFromBottom(labelH));
    if (shapeKnobs[1].slider != nullptr)
        shapeKnobs[1].slider->setBounds(knob1Rect.withSizeKeepingCentre(studio_ui::px(norma::core::space::s48 + norma::core::space::s24),
                                                                       knob1Rect.getHeight()));
}

void KantusSynthEditorView::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    // Top bar title & divider
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::heading));
    g.drawText("Kantus Synth", headerBounds.withWidth(studio_ui::px(norma::core::space::s48 * 2.3f)),
               juce::Justification::centredLeft);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.fillRect(headerBounds.getX(), headerBounds.getBottom() - studio_ui::px(norma::core::border::width),
               headerBounds.getWidth(), studio_ui::px(norma::core::border::width));

    // Norma loading indicator: one spinning arc plus the word and the percentage,
    // in the header's right end while the bank decodes on the loader thread.
    if (loadingIndicatorVisible && ! soundTitleLabel.getBounds().isEmpty()) {
        auto indicator = soundTitleLabel.getBounds().removeFromRight(
            studio_ui::px(norma::core::space::s48 * 1.5f));

        if (! indicator.isEmpty()) {
            const float radius = studio_ui::px(norma::core::space::s6) * 0.5f;
            const auto centre = indicator.removeFromLeft(studio_ui::px(norma::core::space::s16))
                                    .getCentre().toFloat();
            const float phase = static_cast<float>(juce::Time::getMillisecondCounter() % 900u)
                                / 900.0f * juce::MathConstants<float>::twoPi;
            juce::Path arc;
            arc.addCentredArc(centre.x, centre.y, radius, radius, 0.0f,
                              phase, phase + 1.85f, true);
            g.setColour(NormaLookAndFeel::colour(t.status_working));
            g.strokePath(arc, juce::PathStrokeType(
                studio_ui::px(norma::core::border::width * 2.0f),
                juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setFont(laf.makeFont(norma::core::text::label, true));
            g.drawText(juce::String(juce::roundToInt(loadingIndicatorProgress * 100.0f)) + "%",
                       indicator, juce::Justification::centredLeft);
        }
    }

    auto paintCard = [&](juce::Rectangle<int> b, bool sunken = false) {
        if (b.isEmpty())
            return;
        const auto rf = b.toFloat();
        g.setColour(NormaLookAndFeel::colour(sunken ? t.surface_sunken : t.surface_base));
        g.fillRoundedRectangle(rf, norma::core::radius::md);
        g.setColour(NormaLookAndFeel::colour(sunken ? t.line_edge : t.line_divider));
        g.drawRoundedRectangle(rf.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::md, norma::core::border::width);
    };

    auto* p = synthPlugin.get();
    if (activeTab == Tab::browse) {
        paintCard(browseCatBounds, false);
        paintCard(browseListBounds, true);
        paintCard(browseInfoBounds, false);
        const int row = soundListBox.getSelectedRow();
        auto infoIn = browseInfoBounds.reduced(studio_ui::px(norma::core::space::s12));
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::strong));
        if (row >= 0 && row < static_cast<int>(filteredSounds.size())) {
            const auto& e = allSounds[static_cast<std::size_t>(filteredSounds[static_cast<std::size_t>(row)])];
            g.drawFittedText(e.title, infoIn.removeFromTop(studio_ui::px(norma::core::space::s32)),
                             juce::Justification::centredLeft, 2);
            g.setColour(NormaLookAndFeel::colour(t.accent_text));
            g.setFont(laf.makeFont(norma::core::text::label, true));
            g.drawText(e.category, infoIn.removeFromTop(studio_ui::px(norma::core::font::lineHeight::xs)),
                       juce::Justification::centredLeft);
            infoIn.removeFromTop(studio_ui::px(norma::core::space::s6));
            g.setColour(NormaLookAndFeel::colour(t.text_secondary));
            g.setFont(laf.makeFont(norma::core::text::label));
            g.drawFittedText(e.subtitle, infoIn.removeFromTop(studio_ui::px(norma::core::space::s48)),
                             juce::Justification::topLeft, 3);
        } else {
            g.drawText("Select a voice or sample bank", infoIn, juce::Justification::centred);
        }
    } else if (activeTab == Tab::perform) {
        paintCard(morphPadBounds, true);
        paintCard(macroCardBounds, false);
        paintCard(adsrCardBounds, false);

        auto padIn = morphPadBounds.reduced(studio_ui::px(norma::core::space::s12));
        auto padHdr = padIn.removeFromTop(studio_ui::px(norma::core::font::lineHeight::xs));
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label, true));
        g.drawText("Transform pad", padHdr, juce::Justification::centredLeft);
        padIn.removeFromTop(studio_ui::px(norma::core::space::s6));

        const float mx = (p != nullptr && studio_ui::findParamById(*p, "morphX") != nullptr)
                             ? studio_ui::findParamById(*p, "morphX")->getCurrentValue()
                             : 0.0f;
        const float my = (p != nullptr && studio_ui::findParamById(*p, "morphY") != nullptr)
                             ? studio_ui::findParamById(*p, "morphY")->getCurrentValue()
                             : 0.0f;
        const auto& cells = StarterInstrumentPlugin::getTransformCells();
        const int cellGap = studio_ui::px(norma::core::space::s4);
        const int cw = std::max(1, (padIn.getWidth() - cellGap * 3) / 4);
        const int ch = std::max(1, (padIn.getHeight() - cellGap) / 2);

        const int hoverIdx = std::clamp(static_cast<int>(std::floor(mx * 3.99f)), 0, 3)
                             + (my >= 0.5f ? 4 : 0);
        for (int i = 0; i < 8; ++i) {
            const int r = i / 4;
            const int c = i % 4;
            const auto cellR = juce::Rectangle<float>(static_cast<float>(padIn.getX() + c * (cw + cellGap)),
                                                      static_cast<float>(padIn.getY() + r * (ch + cellGap)),
                                                      static_cast<float>(cw),
                                                      static_cast<float>(ch));
            const bool activeCell = (i == hoverIdx);
            g.setColour(NormaLookAndFeel::colour(activeCell ? t.surface_raised : t.surface_base));
            g.fillRoundedRectangle(cellR, norma::core::radius::sm);
            g.setColour(NormaLookAndFeel::colour(activeCell ? t.accent_fill : t.line_divider));
            g.drawRoundedRectangle(cellR, norma::core::radius::sm, norma::core::border::width);

            g.setColour(NormaLookAndFeel::colour(activeCell ? t.accent_text : t.text_secondary));
            g.setFont(laf.makeFont(norma::core::text::label, activeCell));
            g.drawFittedText(cells[static_cast<std::size_t>(i)].name,
                             cellR.toNearestInt().reduced(studio_ui::px(norma::core::space::s4)),
                             juce::Justification::centred, 2);
        }

        const float puckR = norma::core::space::s8;
        const auto puckArea = padIn.toFloat().reduced(puckR * 1.5f);
        const float puckX = puckArea.getX() + mx * puckArea.getWidth();
        const float puckY = puckArea.getY() + my * puckArea.getHeight();
        g.setColour(NormaLookAndFeel::colour(d.fxPill).withAlpha(0.35f));
        g.fillEllipse(puckX - puckR * 1.8f, puckY - puckR * 1.8f, puckR * 3.6f, puckR * 3.6f);
        g.setColour(NormaLookAndFeel::colour(t.accent_fill));
        g.fillEllipse(puckX - puckR, puckY - puckR, puckR * 2.0f, puckR * 2.0f);
        g.setColour(NormaLookAndFeel::colour(t.solid_onFill));
        g.drawEllipse(puckX - puckR, puckY - puckR, puckR * 2.0f, puckR * 2.0f, norma::core::border::width);
    } else {
        paintCard(shapeFilterBounds, true);
        paintCard(shapeLayerBounds, false);
    }

    // Bottom 3-octave interactive audition keyboard
    paintCard(keyboardBounds, true);
    const auto kb = keyboardBounds.toFloat().reduced(static_cast<float>(studio_ui::px(norma::core::space::s2)));
    const int whiteCount = kNumKeyboardOctaves * 7;
    const float whiteW = kb.getWidth() / static_cast<float>(whiteCount);
    const float blackH = kb.getHeight() * 0.62f;

    int whiteIdx = 0;
    for (int note = kFirstKeyboardNote; note <= kLastKeyboardNote; ++note) {
        if (!isBlackKeyNote(note)) {
            const auto kr = juce::Rectangle<float>(kb.getX() + static_cast<float>(whiteIdx) * whiteW,
                                                   kb.getY(), whiteW - 1.0f, kb.getHeight());
            const bool held = (note == heldAuditionNote);
            g.setColour(NormaLookAndFeel::colour(held ? t.accent_fill : t.surface_raised));
            g.fillRoundedRectangle(kr, norma::core::radius::xs);
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.drawRoundedRectangle(kr, norma::core::radius::xs, norma::core::border::width * 0.7f);
            ++whiteIdx;
        }
    }
    whiteIdx = 0;
    for (int note = kFirstKeyboardNote; note <= kLastKeyboardNote; ++note) {
        if (isBlackKeyNote(note)) {
            const float bx = kb.getX() + static_cast<float>(whiteIdx) * whiteW - whiteW * 0.30f;
            const auto kr = juce::Rectangle<float>(bx, kb.getY(), whiteW * 0.60f, blackH);
            const bool held = (note == heldAuditionNote);
            g.setColour(NormaLookAndFeel::colour(held ? t.accent_fill : t.surface_sunken));
            g.fillRoundedRectangle(kr, norma::core::radius::xs);
            g.setColour(NormaLookAndFeel::colour(t.line_edge));
            g.drawRoundedRectangle(kr, norma::core::radius::xs, norma::core::border::width * 0.7f);
        } else {
            ++whiteIdx;
        }
    }
}

} // namespace kantus
