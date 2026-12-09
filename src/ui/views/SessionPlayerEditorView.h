#pragma once

#include "engine/AudioSession.h"
#include "engine/DrumMap.h"
#include "engine/PlayerController.h"
#include "ui/KantusKnob.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/**
 * Logic-inspired Session Player editor for Drummer, Bass Player, and Keyboard Player:
 *   - Top bar: role badge, Style picker, Curated Preset picker, Main | Details tabs,
 *     Follow Track selector (all 3 players, any non-self track), New Seed, Convert to MIDI,
 *     and Edit Chords trigger (Bass & Keys).
 *   - Main tab: role-specific tactile studio view sized for 260-340 px bottom dock
 *     without cramped scrolling (Drummer Kit Pads + scrollable groove preview + Half/1x/Double;
 *     Bass 4/5-string range + rotary Lock/Melody/Octaves/Phrasing; Keys 2-hand keyboard
 *     range visualizer + Voicing/Voices/Extensions/Strum + chord strip).
 *   - Details tab: full 2-column inspector exposing every recipe parameter cleanly.
 */
class SessionPlayerEditorView final : public juce::Component, private juce::Timer {
public:
    SessionPlayerEditorView(AudioSession& session, te::MidiClip& clip, NormaLookAndFeel& laf,
                            std::function<void()> onChanged = {});
    ~SessionPlayerEditorView() override;

    void setOnEditChords(std::function<void()> callback);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

    /** Every control shows the recipe's current value. */
    void refreshFromClip();

    /** True while the region still exists in the session's current Edit. */
    bool hasClip() const;

    /** One cell of the drummer groove preview. */
    struct DrumPreviewCell
    {
        DrumPiece piece = DrumPiece::other;   // role in the clip's kit map
        int step = 0;                         // sixteenth step from the region start
        int velocity = 0;                     // loudest note on that step for the role
    };

    /**
        Classifies a Drummer region for the groove preview: every note becomes its role
        in the kit's DrumMap, merged per role and step, and the loudest velocity wins.
        Steps are sixteenths from the region start. The hi-hat CC4 controller (pitch 4)
        is not a hit and is left out.
    */
    static std::vector<DrumPreviewCell> buildDrumPreview (const te::MidiClip& clip);

    /** One step of a bass or keys voicing preview (U-07, R20 E7). */
    struct VoicingPreviewStep
    {
        int step = 0;                       // sixteenth from the region start
        int topPitch = -1;                  // the top line at this step
        std::vector<int> pitches;           // every pitch that starts on the step
        std::vector<int> leftPitches;       // below the hand split (keys)
        std::vector<int> rightPitches;      // at or above the hand split (keys)
        bool octaveJump = false;            // bass: the top line jumped an octave
        juce::String chordSymbol;           // the chord sounding on the step
    };

    /**
        The voicing preview for bass and keys: per sixteenth step, the pitches that start
        there, the top line, the left and right hand split at the midpoint of the recipe's
        left and right hand positions, the chord symbol and, for bass, octave jumps.
    */
    static std::vector<VoicingPreviewStep> buildVoicingPreview (const te::MidiClip& clip);

    //==============================================================================
    // Test hooks.
    juce::String getPlayerType() const;
    int getStyleCount() const;
    int getControlCount() const;
    /** W5b: the recipe key of every control the view shows, in the order they were built. */
    juce::StringArray getControlKeysForTest() const;
    int getDrummerChoiceCount() const;
    bool isEditable() const;
    bool setStyleForTest(const juce::String& styleId);
    /** Tests pin Keep Settings when Changing Style here, so they never write the user's settings file. */
    void setKeepSettingsForTest(bool keep) noexcept { keepSettingsForTest = keep ? 1 : 0; }
    void setXYForTest(double complexity, double intensity);
    bool setControlForTest(const juce::String& key, const juce::var& v);
    void newSeedForTest();
    void convertForTest();
    bool xyAxisLabelsClearForTest() const;
    int xyAxisLabelCountForTest() const;
    void setPadSideForTest(int side);
    void setViewTabForTest(int tabIndex);
    int getViewTabForTest() const noexcept { return activeTab; }
    bool isPatternsButtonVisibleForTest() const noexcept { return patternsButton.isVisible(); }
    /** Bars in the region the preview can scroll through, and the bar it starts on. */
    int getDrumPreviewBarCountForTest() const;
    int getDrumPreviewFirstBarForTest() const noexcept { return drumPreviewFirstBar; }
    /** Moves the preview by whole bars, clamped; true when it moved. */
    bool scrollDrumPreviewForTest(int deltaBars);
    /** 2H-A11 test hook: the value of a main knob by recipe key, or -1 when absent. */
    double mainKnobValueForTest(const juce::String& key) const;
    /** U-04 test hook: how many parameter writes regenerated the region. */
    int getRegenerationCountForTest() const noexcept { return regenerationCount; }
    /** 2H-M01 test hook: the title label, so a test can assert it fits a narrow header. */
    juce::Label& getTitleLabelForTest() noexcept { return title; }
    /** Checks that all visible header controls fit inside headerBounds without clipping or overlap. */
    bool headerFitsBoundsForTest() const;
    /** True when the main knobs suppress floating value popups (they already render bottom value labels). */
    bool mainKnobsSuppressValuePopupForTest() const;

    /** UX wave: true when the XY pad shows (synth-bass styles) instead of the two sliders. */
    bool usesPadForTest() const noexcept { return padVisible; }
    bool usesSlidersForTest() const noexcept { return slidersVisible; }
    /** UX wave: the LinearHorizontal sliders that replaced the pad, by recipe key. */
    juce::Slider* getComplexitySliderForTest() noexcept { return complexitySlider.get(); }
    juce::Slider* getIntensitySliderForTest() noexcept { return intensitySlider.get(); }
    /** UX wave: the pattern strip's 16 dot states for the bar it shows. */
    enum class PatternDotState { empty, dim, bright };
    std::array<PatternDotState, 16> getPatternStripForTest() const;
    /** UX wave: the bar of the region the strip shows (0 based), or -1 without a region. */
    int getPatternStripBarForTest() const;
    /** UX wave: the Regenerate menu's item texts for this player, in order. */
    juce::StringArray regenerateMenuItemsForTest() const;
    /** UX wave: runs the Regenerate item with this exact text; false when it is not in the menu. */
    bool runRegenerateItemForTest (const juce::String& text);

private:
    enum class Kind { slider, integer, toggle, combo };

    class PadComponent;
    class PreviewComponent;
    class PatternsPanel;
    class StyleGalaxyComponent;
    struct Control;
    struct StyleInfo;
    struct PresetInfo;

    struct RotarySlot {
        juce::String key;
        juce::Label titleLabel;
        std::unique_ptr<KantusKnob> knob;
        juce::Label valueLabel;
        double minVal = 0.0;
        double maxVal = 1.0;
        double step = 0.01;
        bool isInteger = false;
        bool isSigned = false;
        bool isMs = false;
    };

    Control& addControl(Kind kind, const juce::String& key, const juce::String& label,
                        double minimum, double maximum, bool bottom);
    Control* findControl(const juce::String& key) const;

    void addChoice(Control& control, const juce::String& label, const juce::var& value);
    void selectChoice(Control& control, const juce::var& value);
    void rebuildFollowItems(Control& control, const juce::var& current);
    void rebuildTopFollowItems(const juce::var& current);

    void applyParams(const juce::var& params);
    void pushControl(const Control& control, const juce::var& value);
    void pushStyle(const juce::String& styleId);
    int keepSettingsForTest = -1;   // -1 reads the preference; 0 or 1 set by setKeepSettingsForTest
    void pushXY(double complexity, double intensity);
    void pushSeed();
    void showRegenerateMenu();
    void convertNow();

    /** U-02 and U-04: edits are debounced 150 ms on the message thread, so a drag or a run
        of clicks coalesces into one regeneration and one undo step. */
    void requestParams(const juce::var& params);
    void requestPatterns(const juce::var& patterns);
    void flushPendingChanges();
    void timerCallback() override;
    void openPatternsPanel(bool open);
    juce::var buildBarPattern(int bar) const;

    /** U-05: the take strip. New Take, A/B, Pin and one button per seed in takeSeeds. */
    void syncTakeStrip(const juce::var& recipe);
    void layoutTakeStrip(juce::Rectangle<int> row);
    int activeTakeSeed() const;

    /** U-04: the audition toggle loops the region range through the normal transport. */
    void toggleAudition();
    void stopAudition(bool restore);
    void setControlsEnabled(bool enabled);
    void applyThemeColours();
    void setActiveTab(int tabIndex);
    void buildMainControls();
    void setupMainKnob(RotarySlot& slot, const juce::String& key, const juce::String& titleText,
                       double minV, double maxV, double stepV, bool integer = false,
                       bool signedVal = false, bool ms = false);
    void syncMainControls(const juce::var& recipe);
    void updateComponentVisibility();
    void updateTitleText();
    void updateWhyText();
    void updateFollowStatus();
    void rebuildStyleBoxItems(const juce::String& genreFilter);
    juce::String lastStyleGenreFilter { "All Genres" };
    void toggleStyleGalaxy(bool open);

    /** UX wave: the pad stays for the synth-bass styles; every other style gets two sliders. */
    bool styleUsesPad() const;
    void syncPadOrSliders(const juce::var& recipe);
    void pushSliderPair();
    /** The 16 dot states of one bar of the region: bright at or above the bar's 70th percentile. */
    std::array<PatternDotState, 16> patternDotsForBar(int bar) const;
    int patternStripBar() const;
    void paintPatternStrip(juce::Graphics& g, juce::Rectangle<int> bounds) const;
    int patternDotSize(int innerWidth) const;
    int patternStripHeightFor(int width) const;

    /** W5b: one engine action from the style menu (chord source and reset). It drops a debounced
        control change that is still waiting, runs the action on the region and refreshes the view. */
    void runRegionAction(const std::function<bool(te::MidiClip&, juce::String&)>& action);

    int drumPreviewBarCount() const;
    bool scrollDrumPreviewByBar(int deltaBars);

    te::MidiClip* resolveClip() const;

    AudioSession& session;
    te::EditItemID clipId;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;
    bool isTrackBankLoading() const;

    std::function<void()> onEditChords;
    bool bankLoadingShown = false;
    juce::Rectangle<int> bankStatusBounds;
    juce::String playerType;
    juce::String playerDisplayName;
    bool editable = true;
    int activeTab = 0; // 0 = Main, 1 = Details
    bool updatingTopControls = false;

    std::vector<StyleInfo> styles;
    std::vector<PresetInfo> presets;
    std::vector<int> drummerValues;
    std::vector<juce::String> topFollowValues;

    // Header chrome
    juce::Rectangle<int> headerBounds;
    juce::Rectangle<int> mainBodyBounds;
    juce::Rectangle<int> detailsBodyBounds;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> detailsSectionBounds;
    juce::String detailsSection;
    juce::Rectangle<int> takeStripBounds;
    juce::Rectangle<int> drumStepsBounds;
    juce::Rectangle<int> keysVisualBounds;
    juce::Rectangle<int> chordStripBounds;
    int drumPreviewFirstBar = 0;     // first bar the groove preview shows

    juce::String titleFullText;
    juce::String whyFullText;
    juce::String followStatusFullText;
    juce::Label title;
    juce::Label whyLabel;
    juce::Label followStatusLabel;
    juce::Label styleLabel;
    juce::ComboBox facetFilterBox;
    juce::ComboBox styleBox;
    juce::Label presetLabel;
    juce::ComboBox presetBox;
    std::array<juce::TextButton, 2> tabButtons;
    juce::TextButton galaxyToggle { "Galaxy" };
    juce::Label topFollowLabel;
    juce::ComboBox topFollowBox;
    juce::Label drummerLabel;
    juce::ComboBox drummerBox;
    juce::Label description;

    std::unique_ptr<PadComponent> pad;
    std::unique_ptr<juce::Slider> complexitySlider;
    std::unique_ptr<juce::Slider> intensitySlider;
    juce::Label complexityLabel;
    juce::Label intensityLabel;
    juce::Label complexityValueLabel;
    juce::Label intensityValueLabel;
    bool padVisible = true;
    bool slidersVisible = false;
    juce::Rectangle<int> patternStripBounds;
    std::unique_ptr<StyleGalaxyComponent> galaxyView;
    std::unique_ptr<PreviewComponent> preview;
    std::unique_ptr<PatternsPanel> patternsPanel;
    std::vector<std::unique_ptr<Control>> controls;

    // U-02 and U-04 debounce state.
    juce::var pendingParams;
    juce::var pendingPatterns;
    bool pendingPatternsDirty = false;
    double pendingSinceMs = 0.0;
    bool dragGestureActive = false;
    bool dragTransactionOpened = false;
    bool patternsOpen = false;
    bool galaxyOpen = false;
    juce::String activeStyleId;
    int regenerationCount = 0;

    // Main tab interactive controls
    std::array<juce::TextButton, 7> kitPadButtons;
    std::array<juce::TextButton, 3> feelTimeButtons; // Half / 1x / Double (drummer)
    std::array<juce::TextButton, 2> bassStringButtons; // 4-String / 5-String
    juce::TextButton mainToggleA; // Slides (bass) / Follow Chords (keys)
    juce::TextButton mainToggleB; // Follow Chords (bass) / Sustain Pedal (keys)
    juce::ComboBox keysVoicingBox;
    juce::TextButton editChordsBtn { "Edit Chords..." };
    juce::TextButton extractChordsBtn { "Extract Chords" };
    std::array<RotarySlot, 4> mainKnobs;
    juce::uint32 currentPieceMask = 0xffffffffu;
    int currentLeftPos = 45;
    int currentRightPos = 62;
    int currentBassLo = 28;
    int currentBassHi = 55;
    juce::String currentChordSummary;

    juce::TextButton regenerateButton { "Regenerate" };
    juce::TextButton newSeed { "New Seed" };
    juce::TextButton convert { "Convert to MIDI" };
    juce::TextButton patternsButton { "Patterns..." };
    juce::TextButton auditionToggle { "Play" };
    juce::TextButton takeA { "A" };
    juce::TextButton takeB { "B" };
    juce::TextButton newTakeButton { "New Take" };
    juce::TextButton takePinButton { "Pin" };
    juce::TextButton newFillButton { "New Fill" };
    std::vector<std::unique_ptr<juce::TextButton>> takeSeedButtons;
    juce::Label hint;

    // U-04 audition state, saved while the loop runs.
    te::Edit* auditionedEdit = nullptr;
    bool auditioning = false;
    bool auditionSavedPlaying = false;
    bool auditionSavedCycle = false;
    double auditionSavedLoopStart = 0.0;
    double auditionSavedLoopEnd = 0.0;
    double auditionSavedPosition = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SessionPlayerEditorView)
};

} // namespace kantus
