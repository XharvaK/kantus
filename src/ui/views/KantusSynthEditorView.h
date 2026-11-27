#pragma once

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/PatchLibrary.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/BuiltInPluginViews.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <vector>

namespace kantus {

/**
 * Alchemy-inspired view for StarterInstrumentPlugin ("Kantus Synth"):
 *   - Top Name Bar: active sound, < > preset steppers, Browse | Perform | Shape tabs, Init, Active
 *   - Browse tab: 3-column browser (Categories, Native Voices / .kpatch / SFZ & SF2, Inspector)
 *   - Perform tab: interactive 4x2 Transform Pad morph grid + 8 macro & 4 ADSR knobs
 *   - Shape tab: Layer A/B oscillator controls, live filter response curve, LFO & ADSR visualizers
 *   - Bottom 3-octave interactive keyboard wired directly to triggerAuditionNote
 */
class KantusSynthEditorView final : public juce::Component,
                                    private juce::Timer,
                                    private juce::ListBoxModel {
public:
    enum class Tab { browse = 0, perform = 1, shape = 2 };

    KantusSynthEditorView(StarterInstrumentPlugin& plugin, NormaLookAndFeel& laf);
    ~KantusSynthEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    void setActiveTabForTests(Tab tab);
    Tab getActiveTab() const noexcept { return activeTab; }
    int getSoundItemCountForTests() const noexcept { return static_cast<int>(filteredSounds.size()); }

    /** Test hook: the native starter preset index a patch row would select. */
    int getNativeIndexForPatchIdForTest(const juce::String& patchId) const;

    /** Test hook: the resolved engine file a patch row would load. */
    juce::File getBankFileForPatchIdForTest(const juce::String& patchId) const;

    /** Test hook: force the loading indicator for a deterministic snapshot. */
    void setLoadingIndicatorForTest(bool visible, float progress);
    bool isLoadingIndicatorVisibleForTest() const noexcept { return loadingIndicatorVisible; }

private:
    struct SoundEntry {
        enum class Kind { nativeVoice = 0, patchFile = 1, sampleBank = 2 };
        Kind kind = Kind::nativeVoice;
        juce::String title;
        juce::String category;
        juce::String subtitle;
        int nativeIndex = -1;
        juce::String patchId;
        juce::File bankFile;
        int sf2Preset = 0;
    };

    void timerCallback() override;
    void applyThemeColours();
    void syncFromPlugin();
    void setActiveTab(Tab tab);
    void rebuildSoundCatalog();
    void rebuildFilteredSounds();
    void loadSelectedSound(int rowIndex);
    void stepSound(int delta);
    int hitTestKeyboard(juce::Point<int> pos) const noexcept;
    void updateMorphFromPoint(juce::Point<int> pos);
    void setActiveCategory(int idx);

    // ListBoxModel for center column sound list
    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void selectedRowsChanged(int lastRowSelected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;

    te::SafeSelectable<StarterInstrumentPlugin> synthPlugin;
    NormaLookAndFeel& laf;
    Tab activeTab = Tab::perform;
    bool updatingControls = false;

    // Header chrome
    juce::Rectangle<int> headerBounds;
    juce::TextButton prevSoundBtn { "<" };
    juce::TextButton nextSoundBtn { ">" };
    juce::Label soundTitleLabel;
    std::array<juce::TextButton, 3> tabButtons;
    juce::TextButton initButton { "Init" };
    juce::TextButton bypassButton { "Active" };

    // Loading indicator timing (Norma NRM-FBK-010: show after a quarter second,
    // keep it visible for at least half a second).
    juce::uint32 loadingStartedMs = 0;
    juce::uint32 loadingShownAtMs = 0;
    bool loadingIndicatorVisible = false;
    float loadingIndicatorProgress = 0.0f;

    // Shared work area & bottom audition keyboard
    juce::Rectangle<int> bodyBounds;
    juce::Rectangle<int> keyboardBounds;
    int heldAuditionNote = -1;

    // Browse tab controls
    static constexpr int kNumBrowseCats = 8;
    juce::Rectangle<int> browseCatBounds;
    juce::Rectangle<int> browseListBounds;
    juce::Rectangle<int> browseInfoBounds;
    std::array<juce::TextButton, kNumBrowseCats> catButtons;
    int selectedCategory = 0;
    juce::TextEditor searchBox;
    juce::ListBox soundListBox;
    juce::TextButton loadSoundBtn { "Load Sound" };
    std::vector<SoundEntry> allSounds;
    std::vector<int> filteredSounds;

    // Perform tab: Transform Pad + 8 Macro knobs + 4 ADSR knobs
    juce::Rectangle<int> morphPadBounds;
    juce::Rectangle<int> macroCardBounds;
    juce::Rectangle<int> adsrCardBounds;
    bool draggingMorph = false;
    std::array<StudioKnobControl, 8> macroKnobs;
    std::array<StudioKnobControl, 4> adsrKnobs;
    std::uint64_t lastPerformDisplayKey = 0;

    // Shape tab: Filter type + Layer B + LFO target + FilterEnv/Osc knobs
    juce::Rectangle<int> shapeFilterBounds;
    juce::Rectangle<int> shapeLayerBounds;
    std::array<juce::TextButton, 3> filterTypeButtons;
    std::array<juce::TextButton, 3> lfoTargetButtons;
    std::array<juce::TextButton, 7> layerBModeButtons;
    std::array<juce::TextButton, 5> layerBOctButtons;
    std::array<StudioKnobControl, 2> shapeKnobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KantusSynthEditorView)
};

} // namespace kantus
