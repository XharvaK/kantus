#pragma once

#include "ui/NormaLookAndFeel.h"
#include "ui/KantusKnob.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

namespace te = tracktion;

class PluginHostManager;
class ProjectController;
class ChannelEqPlugin;
class ChannelDynamicsPlugin;
class UtilityTunerPlugin;

/**
 * Reusable Logic-style Channel Strip card for both the Inspector dual-strip
 * and the scrollable MixerViewComponent (plus pinned Stereo Out master strip).
 */
class ChannelStripComponent final : public juce::Component,
                                   public juce::TooltipClient {
public:
    enum class TrackKind {
        audio,
        midi,
        bus,
        master
    };

    /** Aux bus numbers run from 0 to kMaxAuxBusCount - 1 (the same limit ProjectController enforces). */
    static constexpr int kMaxAuxBusCount = 32;

    /** One row of an aux bus menu. A New Bus row has busIndex -1 and isNewBus set. */
    struct AuxBusMenuEntry {
        int busIndex = -1;
        juce::String label;
        bool isNewBus = false;
        bool enabled = true;
    };

    ChannelStripComponent(te::Edit& edit,
                          PluginHostManager& pluginHost,
                          ProjectController& projectController,
                          NormaLookAndFeel& laf,
                          bool isMasterStrip = false);
    ~ChannelStripComponent() override;

    void setTrack(te::AudioTrack* track);
    te::AudioTrack* getTrack() const noexcept { return audioTrack.get(); }
    /** Shows a user stack folder as its mixer master strip (fader, mute, solo, folder FX). */
    void setFolderTrack(te::FolderTrack* track);
    te::FolderTrack* getFolderTrack() const noexcept { return folderTrack.get(); }
    /** The represented AudioTrack or stack FolderTrack; null when the strip shows nothing. */
    te::Track* getRepresentedTrack() const noexcept;
    void setEdit(te::Edit& newEdit);
    /** Test hook: the Edit this strip reads and writes (plan 22 item 2H-B01). */
    te::Edit* getEditForTest() const noexcept { return edit; }
    void setSelected(bool shouldBeSelected);
    bool isSelected() const noexcept { return selected; }
    bool isMaster() const noexcept { return masterStrip; }

    void setMeterLevels(float peakL, float peakR, float gainReductionDb = 0.0f);
    void setInputMeterLevels(float linearPeakL, float linearPeakR, bool clippedNow,
                             bool active, bool stereo);
    void resetMeterClip();
    void refreshFromTrack();

    static TrackKind classifyTrack(const te::AudioTrack& track);

    /** Number of aux bus numbers claimed by any track in the edit. */
    static int countAuxBusesInUse(te::Edit& edit);

    /** Ensures Bus 0 ("Studio Room"), Bus 1 ("Vocal Plate"), or Bus 2 ("Stereo Tape Delay")
        exists with its studio effect preset loaded (100% wet). Returns nullptr outside 0..2. */
    static te::AudioTrack* ensureStudioAuxBus(te::Edit& edit,
                                              ProjectController& controller,
                                              int busIndex);

    /** Rows for the aux bus menus: buses 1 to 4 plus every bus in use, then a New Bus row. */
    std::vector<AuxBusMenuEntry> getAuxBusMenuEntries() const;

    /** Tooltip for the zone under the mouse, as the TooltipWindow asks for it. */
    juce::String getTooltip() override;
    /** Tooltip for the strip zone under a position in strip coordinates; empty outside known zones. */
    juce::String getTooltipAt(juce::Point<int> position) const;

    // Test hooks (used by UxAuditMixerSelfTests)
    std::vector<te::Plugin*> collectInsertEffectsForTest() const { return collectInsertEffects(); }
    juce::String getAuxSendLabelForTest() const { return getAuxSendLabel(); }
    void insertQuickAddFxForTest(const juce::String& query) { insertQuickAddFx(query); }
    juce::Rectangle<int> getMeterWellBoundsForTest() const noexcept { return layout.stereoMeterRect; }
    juce::Rectangle<int> getFaderBoundsForTest() const noexcept { return layout.faderRect; }
    /** UX wave: the input/instrument slot text, so a test can assert the patch display name. */
    juce::String getInputOrInstrumentLabelForTest() const { return getInputOrInstrumentLabel(); }
    /** Runs the strip layout for a hypothetical size without resizing the component. */
    auto computeLayoutForTest(juce::Rectangle<int> area) const { return computeLayout(area); }
    juce::Rectangle<int> getAutomationPillBoundsForTest() const noexcept { return layout.automationPillRect; }
    juce::Rectangle<int> getNameBoundsForTest() const { return getNameEditorBounds(); }
    juce::Rectangle<int> getSendRingHitBoundsForTest() const noexcept { return layout.sendRingHitRect; }
    juce::Rectangle<int> getFxPowerHitBoundsForTest(int slotIdx) const;
    juce::Rectangle<int> getFxChevronHitBoundsForTest(int slotIdx) const;
    /** The strip name as it is drawn, middle-cut to fit the name area. */
    juce::String getStripTitleDrawnForTest() const;
    /** True when the strip name (or an FX slot) can take keyboard focus and is shown. */
    bool isNameKeyboardStopForTest() const;
    bool isFxSlotKeyboardStopForTest(int slotIdx) const;
    /** Meter band for a level in dB: 0 safe green, 1 warn amber, 2 clip red. */
    static int meterBandForTest(float db) noexcept;
    juce::String getAutomationModeLabelForTests() const { return automationModeLabel(); }
    juce::PopupMenu buildFxListMenuForTests();
    juce::PopupMenu buildFxContextMenuForTests(te::Plugin& plugin);
    juce::PopupMenu buildReplaceFxMenuForTests();
    void beginRenameForTest() { beginRename(); }
    void setRenameTextForTest(const juce::String& text);
    void commitRenameForTest() { commitRename(true); }
    void cancelRenameForTest() { commitRename(false); }
    bool isRenamingForTest() const noexcept { return renameEditor != nullptr; }
    /** Names of the effects a Search FX query matches, in the order Return would take them. */
    juce::StringArray buildSearchFxMatchesForTest(const juce::String& query);
    /** Opens Search FX for an insert. Headless runs only count the request, see setDialogsSuppressedForTest. */
    void openSearchFxForTest() { showQuickFxSearch({}); }
    /** Builds the Search FX panel without a call-out, so a test can click and key its rows. */
    std::unique_ptr<juce::Component> createSearchFxPanelForTest();
    /** Headless tests: Search FX counts its requests here instead of opening a call-out. */
    void setDialogsSuppressedForTest(bool suppressed) noexcept { dialogsSuppressed = suppressed; }
    int getSuppressedSearchFxCountForTest() const noexcept { return suppressedSearchFxCount; }
    /** Test hook: hides the meter children, so paint() draws the wells as it did before. */
    void setMeterChildrenVisibleForTest(bool visible);
    /** Test hooks for the sidechain key row (plan 22 G-05, G-06). */
    bool hasSidechainRowForTest() const { return hasSidechainTarget(); }
    juce::Rectangle<int> getSidechainBoundsForTest() const noexcept { return layout.keyRect; }
    juce::String getSidechainLabelForTest() const { return getSidechainLabel(); }
    juce::PopupMenu buildSidechainMenuForTests();
    void selectSidechainSourceForTest(const juce::String& idOrName, bool preFader);
    void clearSidechainSourceForTest();
    /** Test hooks for Wave S1.5 Mono/Stereo input format button & live input meter. */
    juce::Rectangle<int> getInputFormatBoundsForTest() const noexcept { return layout.inputFormatRect; }
    juce::Rectangle<int> getInputSlotBoundsForTest() const noexcept { return layout.inputRect; }
    void toggleInputMonoStereoForTest();
    void applyInputFormatChoiceForTest(int choice);
    bool isClipLatchedForTest() const noexcept { return clipLatched; }
    float getMeterPeakLForTest() const noexcept { return meterPeakL; }
    float getMeterPeakRForTest() const noexcept { return meterPeakR; }
    bool isInputMeterActiveForTest() const noexcept { return inputMeterActive; }
    bool isInputMeterStereoForTest() const noexcept { return inputMeterStereo; }
    // Callbacks wired by Inspector / MixerViewComponent
    std::function<void(te::AudioTrack*)> onSelectTrack;
    std::function<void(te::Plugin&)> onOpenPluginEditor;
    /** Shows a short message to the user, such as a Quick Add with no match. Without it, an alert opens. */
    std::function<void(const juce::String&)> onNotice;
    /** Lightweight parameter change (fader, pan, mute, solo, arm, monitor, send gain). */
    std::function<void()> onTrackValueChanged;
    /** Structural change (insert/remove/bypass/replace FX, routing, add bus). */
    std::function<void()> onTrackListChanged;
    /** Fallback alias invoked when specific value/list callback is unset. */
    std::function<void()> onTrackStateChanged;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    static constexpr int kMaxVisibleFxSlots = 4;

    /** The stereo peak meter and the gain reduction bar paint as child components, so a
        meter tick never runs the whole strip paint (plan 22 item E-04). */
    class MeterChild;

    enum class HoverZone {
        none,
        eqThumb,
        inputFormat,
        inputSlot,
        fxSlot0,
        fxSlot1,
        fxSlot2,
        fxSlot3,
        addFx,
        sendSlot,
        sendRing,
        sendPrePost,
        outputSlot,
        meterWell,
        sidechainSlot
    };

    enum class FxSubZone {
        none,
        power,
        label,
        menu
    };

    struct StripLayout {
        int visibleFxSlots = kMaxVisibleFxSlots;
        bool showSeparateAddFx = true;
        bool showOutputSlot = true;
        bool twoRowRims = false;

        juce::Rectangle<int> titleRect;
        juce::Rectangle<int> eqRect;
        juce::Rectangle<int> inputFormatRect;
        juce::Rectangle<int> inputRect;
        std::array<juce::Rectangle<int>, kMaxVisibleFxSlots> fxRects {};
        juce::Rectangle<int> addFxRect;
        juce::Rectangle<int> sendRect;
        juce::Rectangle<int> sendRingRect;
        juce::Rectangle<int> sendRingHitRect;
        juce::Rectangle<int> sendPrePostRect;
        juce::Rectangle<int> keyRect;
        juce::Rectangle<int> outputRect;
        juce::Rectangle<int> rimsRect;
        juce::Rectangle<int> panRowRect;
        juce::Rectangle<int> panSliderRect;
        juce::Rectangle<int> panReadoutRect;
        juce::Rectangle<int> faderRect;
        juce::Rectangle<int> dbScaleRect;
        juce::Rectangle<int> stereoMeterRect;
        juce::Rectangle<int> clipCapRect;
        juce::Rectangle<int> grBarRect;
        juce::Rectangle<int> dbRect;
        juce::Rectangle<int> automationPillRect;

        int eqToInputDividerY = -1;
        int inputToFxDividerY = -1;
        int fxToSendDividerY = -1;
        int routingToControlsDividerY = -1;
    };

    class SemanticToggleButton;
    class FocusStop;

    StripLayout computeLayout(juce::Rectangle<int> area) const;
    HoverZone hitTestZone(juce::Point<int> pos) const noexcept;
    FxSubZone hitTestFxSubZone(const juce::Rectangle<int>& slotRect, juce::Point<int> pos) const noexcept;
    void updateHoverZone(juce::Point<int> pos);

    void notifyValueChanged();
    void notifyListChanged();

    /** Starts the in-place rename of the name area. Does nothing on the master strip. */
    void beginRename();
    void commitRename(bool apply);
    juce::Rectangle<int> getNameEditorBounds() const;
    void showQuickFxSearch(te::Plugin::Ptr pluginToReplace);

    te::PluginList* getActivePluginList() const noexcept;
    te::VolumeAndPanPlugin* getActiveVolumePlugin() const noexcept;
    ChannelEqPlugin* findChannelEq() const noexcept;
    ChannelDynamicsPlugin* findChannelDynamics() const noexcept;
    UtilityTunerPlugin* findUtilityTuner() const noexcept;
    te::Plugin* findTrackInstrument() const noexcept;
    std::vector<te::Plugin*> collectInsertEffects() const;
    te::AuxSendPlugin* findPrimaryAuxSend() const noexcept;
    bool isAuxSendPreFader(const te::AuxSendPlugin& send) const noexcept;
    bool hasSafetyLimiter() const;
    juce::String getFxSlotTooltip(int slotIdx) const;
    juce::String getStripTitle() const;
    bool isStripTitleCut() const;
    void activateFxSlotFromKeyboard(int slotIdx);
    juce::String getAuxBusLabel(int busIndex) const;
    juce::String automationModeLabel() const;
    juce::PopupMenu buildAddFxMenu(const juce::Array<juce::PluginDescription>& vstFx);
    juce::PopupMenu buildFxListMenu(const juce::Array<juce::PluginDescription>& vstFx);
    juce::PopupMenu buildFxContextMenu(te::Plugin& plugin, const juce::Array<juce::PluginDescription>& vstFx);
    juce::PopupMenu buildReplaceFxMenu(const juce::Array<juce::PluginDescription>& vstFx);
    void showFxMenu(juce::PopupMenu menu, const juce::Array<juce::PluginDescription>& vstFx);
    void replaceFxWithQuickMatch(te::Plugin::Ptr plugin, const juce::String& query);
    te::Plugin::Ptr insertPluginWithoutTransaction(const juce::ValueTree& state, int insertIndex);

    void attachLevelMeasurer();
    void detachLevelMeasurer();

    void handleEqThumbnailClick();
    void showInputOrInstrumentMenu();
    void showAddFxMenu();
    void insertQuickAddFx(const juce::String& query);
    void showFxContextMenu(te::Plugin& plugin);
    void showAuxSendMenu();
    void toggleAuxSendPrePost();
    void showOutputRoutingMenu();

    /** The plugin on this strip whose key input the sidechain row feeds. */
    te::Plugin* findSidechainTarget() const;
    bool hasSidechainTarget() const;
    /** 2H-M02 test hook: choose the plugin the key row feeds without opening the menu. */
    void selectSidechainTargetForTest(te::Plugin& plugin) { selectedSidechainTargetId = plugin.itemID; }
    juce::String getSidechainLabel() const;
    juce::PopupMenu buildSidechainMenu() const;
    void showSidechainMenu();
    void applySidechainSource(const juce::String& idOrName, bool preFader);
    void clearSidechainSource();

    void toggleRecordArm();
    void toggleInputMonitor();
    void toggleMute();
    void toggleSolo();

    bool isTrackArmed() const;
    bool isTrackMonitoring() const;
    juce::String getInputOrInstrumentLabel() const;
    /** The library patch name whose preferred SFZ is this file, or the file stem when none matches. */
    juce::String patchDisplayNameForSfz(const juce::File& sfzFile) const;
    mutable juce::HashMap<juce::String, juce::String> sfzDisplayNameCache;
    juce::String getOutputLabel() const;
    juce::String getAuxSendLabel() const;
    int getPreFaderInsertIndex() const;

    te::Edit* edit = nullptr;
    PluginHostManager& pluginHost;
    ProjectController& projectController;
    NormaLookAndFeel& laf;
    bool masterStrip = false;
    bool automationGestureActive = false;
    te::SafeSelectable<te::AudioTrack> audioTrack;
    /** Set instead of audioTrack for a user stack master strip. */
    te::SafeSelectable<te::FolderTrack> folderTrack;
    te::EditItemID selectedSidechainTargetId;
    bool selected = false;
    bool updatingControls = false;

    StripLayout layout;
    HoverZone hoverZone = HoverZone::none;
    FxSubZone hoveredFxSubZone = FxSubZone::none;

    bool draggingSendLevel = false;
    int sendDragStartX = 0;
    int sendDragStartY = 0;
    float sendDragStartPos = 0.0f;
    bool sendDidDrag = false;

    float meterPeakL = 0.0f;
    float meterPeakR = 0.0f;
    float peakHoldL = 0.0f;
    float peakHoldR = 0.0f;
    int peakHoldTicksL = 0;
    int peakHoldTicksR = 0;
    bool clipLatched = false;
    float meterGainReductionDb = 0.0f;
    float lastExternalPeakL = 0.0f;
    float lastExternalPeakR = 0.0f;
    float lastExternalGrDb = 0.0f;
    float inputMeterLinearL = 0.0f;
    float inputMeterLinearR = 0.0f;
    bool inputMeterActive = false;
    bool inputMeterStereo = false;
    bool inputMeterClippedNow = false;

    void updateMeterLevelsInternal(float peakL, float peakR, float gainReductionDb);
    void toggleInputMonoStereo();
    void showInputFormatMenu();
    void applyInputFormatChoice(int choice);

    class InputFormatTimer final : public juce::Timer {
    public:
        explicit InputFormatTimer(ChannelStripComponent& ownerIn) : owner(ownerIn) {}
        void timerCallback() override;
    private:
        ChannelStripComponent& owner;
    };
    InputFormatTimer inputFormatTimer { *this };
    bool inputFormatPressActive = false;
    bool inputFormatMenuShown = false;

    juce::WeakReference<te::LevelMeasurer> attachedMeasurer;
    te::LevelMeasurer::Client measurerClient;

    /** Child painters for the two meter wells (plan 22 item E-04). */
    std::unique_ptr<MeterChild> meterWellChild;
    std::unique_ptr<MeterChild> grBarChild;
    /** Meter well and gain reduction bar draw code, shared by paint() and the child painters. */
    void paintStereoMeter(juce::Graphics& g);
    void paintGainReductionBar(juce::Graphics& g);

    /** The cached EQ thumbnail curves. The key is a signature of the band atomics and the
        enabled state plus the thumbnail rectangle, so a repaint with an unchanged EQ
        rebuilds nothing (plan 22 item E-04). */
    struct EqThumbnailCache {
        std::uint64_t signature = 0;
        juce::Rectangle<int> rect;
        bool active = false;
        bool valid = false;
        juce::Path curve;
        juce::Path fill;
    };
    EqThumbnailCache eqThumbnailCache;
    static std::uint64_t eqThumbnailSignature(const ChannelEqPlugin& eq);
    void buildEqThumbnailPaths(const ChannelEqPlugin& eq, bool active);

    std::unique_ptr<SemanticToggleButton> recordBtn;
    std::unique_ptr<SemanticToggleButton> monitorBtn;
    std::unique_ptr<SemanticToggleButton> muteBtn;
    std::unique_ptr<SemanticToggleButton> soloBtn;
    juce::Slider volumeSlider;
    KantusKnob panSlider;

    std::unique_ptr<juce::FileChooser> sfzFileChooser;
    std::unique_ptr<juce::TextEditor> renameEditor;
    std::unique_ptr<FocusStop> nameFocusStop;
    std::array<std::unique_ptr<FocusStop>, kMaxVisibleFxSlots> fxFocusStops;
    bool dialogsSuppressed = false;
    int suppressedSearchFxCount = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelStripComponent)
};

} // namespace kantus
