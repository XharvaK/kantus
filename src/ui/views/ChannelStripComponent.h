#pragma once

#include "ui/AutomationDrag.h"
#include "ui/LiveSwitch.h"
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

class AudioSession;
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
        bool hasStrip = false; // a bus the song has, so what is sent to it is heard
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
    /** Test hook: the top classification stripe colour, including a custom track colour. */
    std::uint32_t getStripeColourForTest() const;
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

    /** What a new bus can have on it: a room, a plate or a tape delay (0 to 2), fully wet. */
    static constexpr int kBusEffectCount = 3;

    /** A new bus with one of those effects, or an empty one for any other number. Its bus number is the
        next free one. Null when all are in use. */
    static te::AudioTrack* addBus(te::Edit& edit, ProjectController& controller, int effect);
    /** The bus that was made with this effect and still has it. */
    static te::AudioTrack* findEffectBus(te::Edit& edit, int effect);
    static int busNumberOf(te::AudioTrack& bus);
    /** Menu rows for a new bus, one id per effect and the last for an empty one. */
    static void addNewBusItems(juce::PopupMenu& menu, te::Edit& edit, int firstId, bool offerExisting);
    /** Sends this track to a new bus, in one undo step: the send in that row goes there, or one more is
        added when there is none. */
    void sendToNewBus(int effect, int row = -1);

    /** Rows for the aux bus menus: buses 1 to 4 plus every bus in use, then a New Bus row. */
    std::vector<AuxBusMenuEntry> getAuxBusMenuEntries() const;

    /** Tooltip for the zone under the mouse, as the TooltipWindow asks for it. */
    juce::String getTooltip() override;
    /** Tooltip for the strip zone under a position in strip coordinates; empty outside known zones. */
    juce::String getTooltipAt(juce::Point<int> position) const;

    // Test hooks (used by UxAuditMixerSelfTests)
    std::vector<te::Plugin*> collectInsertEffectsForTest() const { return collectInsertEffects(); }
    juce::String getAuxSendLabelForTest(int row = 0) const { return getSendLabel(row); }
    int getNumSendRowsForTest() const noexcept { return layout.visibleSends; }
    juce::PopupMenu buildSendMenuForTest(int row) const { return buildSendMenu(row); }
    void applySendMenuForTest(int row, int result) { applySendMenu(row, result); }
    void insertQuickAddFxForTest(const juce::String& query) { insertQuickAddFx(query); }
    juce::Rectangle<int> getMeterWellBoundsForTest() const noexcept { return layout.stereoMeterRect; }
    juce::Rectangle<int> getFaderBoundsForTest() const noexcept { return layout.faderRect; }
    /** UX wave: the input/instrument slot text, so a test can assert the patch display name. */
    juce::String getInputOrInstrumentLabelForTest() const { return getInputOrInstrumentLabel(); }
    /** Runs the strip layout for a hypothetical size without resizing the component. */
    auto computeLayoutForTest(juce::Rectangle<int> area) const { return computeLayout(area); }
    juce::Rectangle<int> getAutomationPillBoundsForTest() const noexcept { return layout.automationPillRect; }
    juce::Rectangle<int> getNameBoundsForTest() const { return getNameEditorBounds(); }
    juce::Rectangle<int> getSendRingHitBoundsForTest(int row = 0) const noexcept { return layout.sends[static_cast<std::size_t>(row)].ringHit; }
    juce::Rectangle<int> getFxPowerHitBoundsForTest(int slotIdx) const;
    juce::Rectangle<int> getFxChevronHitBoundsForTest(int slotIdx) const;
    /** The "N more" or "+" slot; empty when an empty insert slot does that job. */
    juce::Rectangle<int> getAddFxBoundsForTest() const noexcept { return layout.addFxRect; }
    /** Bounds of one insert slot, for hover-repaint checks. */
    juce::Rectangle<int> getFxSlotBoundsForTest(int slotIdx) const noexcept
    {
        return slotIdx >= 0 && slotIdx < kMaxVisibleFxSlots
                   ? layout.fxRects[static_cast<std::size_t>(slotIdx)]
                   : juce::Rectangle<int>{};
    }

    /** Message-thread counters for the paint caches, hover repaints, send drag and input
        meter probe. Compiled in always; a self-test resets them, runs the view twice and
        reads them again (P4 findings U3-23, U3-25, U4-04, U4-05, U3-05, U4-06). */
    struct PaintCounters {
        int paints = 0;
        int labelRebuilds = 0;
        int panLabelBuilds = 0;
        int faderLabelBuilds = 0;
        int insertListRebuilds = 0;
        int iconPathBuilds = 0;
        int sendArcBuilds = 0;
        int hoverRepaints = 0;
        std::int64_t hoverRepaintAreaPx = 0;
        int sendDragModelWrites = 0;
        int sendDragUndoSteps = 0;
        int inputMeterReads = 0;

        void reset() noexcept
        {
            paints = 0;
            labelRebuilds = 0;
            panLabelBuilds = 0;
            faderLabelBuilds = 0;
            insertListRebuilds = 0;
            iconPathBuilds = 0;
            sendArcBuilds = 0;
            hoverRepaints = 0;
            hoverRepaintAreaPx = 0;
            sendDragModelWrites = 0;
            sendDragUndoSteps = 0;
            inputMeterReads = 0;
        }
    };
    static PaintCounters& paintCountersForTest() noexcept;

    /** Reads the live input meter through the session, unless the last reading was inactive
        and every meter value has settled; returns true when the session was read. */
    bool updateInputMeterFromSession(const AudioSession& session,
                                     const std::array<float, 32>& hwInPeaks,
                                     const std::array<bool, 32>& hwInClipped);
    bool isInputMeterProbeSettledForTest() const noexcept { return inputMeterProbeSettled; }
    /** The strip name as it is drawn, middle-cut to fit the name area. */
    juce::String getStripTitleDrawnForTest() const;
    /** True when the strip name (or an FX slot) can take keyboard focus and is shown. */
    bool isNameKeyboardStopForTest() const;
    bool isFxSlotKeyboardStopForTest(int slotIdx) const;
    /** Meter band for a level in dB: 0 safe cyan, 1 warn yellow, 2 clip red. */
    static int meterBandForTest(float db) noexcept;
    juce::String getAutomationModeLabelForTests() const { return automationModeLabel(); }
    juce::PopupMenu buildFxListMenuForTests();
    juce::PopupMenu buildFxContextMenuForTests(te::Plugin& plugin);
    juce::PopupMenu buildReplaceFxMenuForTests();
    juce::PopupMenu buildFxListMenuForTests(const juce::Array<juce::PluginDescription>& vstFx);
    juce::PopupMenu buildReplaceFxMenuForTests(const juce::Array<juce::PluginDescription>& vstFx);
    int resolveVstEffectChoiceForTest(int menuId, int vstCount) const noexcept;
    bool isCompactFxMenuChoiceForTest(int menuId) const noexcept;
    void replaceFxWithQuickMatchForTest(te::Plugin::Ptr plugin, const juce::String& query)
    {
        replaceFxWithQuickMatch(plugin, query);
    }
    void beginPanDragForTest();
    void setPanValueForTest(float value);
    void endPanDragForTest();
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
    bool hasSidechainRowForTest() const { return ! layout.keyRect.isEmpty(); }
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
    /** The master strip's button: Balance and master. */
    std::function<void()> onOpenMaster;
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
    static constexpr int kMaxVisibleSends = 3;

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
        struct SendRow {
            juce::Rectangle<int> rect, ring, ringHit, prePost;
        };
        /** One row a send, by bus number, so the same bus is in the same order on every strip. The
            further ones take rows that the effects do not need. */
        std::array<SendRow, kMaxVisibleSends> sends {};
        int visibleSends = 1;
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
    static void addBusEffect(te::Edit& edit, te::AudioTrack& bus, int effect);

    juce::TextButton masterBtn { "Master..." };

    /** The classification stripe colour at the card's top edge. */
    std::uint32_t stripeColour() const;

    /** Keeps the stripe in step when the represented track's colour changes. */
    class TrackColourListener final : public juce::ValueTree::Listener {
    public:
        explicit TrackColourListener(ChannelStripComponent& ownerIn) : owner(ownerIn) {}
        void valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier& property) override;
    private:
        ChannelStripComponent& owner;
    };
    TrackColourListener trackColourListener { *this };
    juce::ValueTree listenedTrackState;
    void attachTrackColourListener();
    void detachTrackColourListener();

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
    int countSends() const noexcept;
    /** The send in that row, or null. */
    te::AuxSendPlugin* findSend(int row) const noexcept;
    /** True for the last row when it stands for the sends that have none: "3 sends". */
    bool isSendSummary(int row) const noexcept;
    /** The row at a position, or -1. */
    int sendRowAt(juce::Point<int> pos) const noexcept;
    bool isAuxSendPreFader(const te::AuxSendPlugin& send) const noexcept;
    bool hasSafetyLimiter() const;
    /** How far it holds the peaks down right now. */
    float safetyLimiterReductionDb() const;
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
    void showSendMenu(int row);
    juce::PopupMenu buildSendMenu(int row) const;
    juce::PopupMenu buildOneSendMenu(int row) const;
    void applySendMenu(int row, int result);
    void toggleSendPrePost(int row);
    void showOutputRoutingMenu();

    /** The plugin on this strip whose key input the sidechain row feeds. */
    te::Plugin* findSidechainTarget() const;
    bool hasSidechainTarget() const;
    bool hasAssignedSidechainKey() const;
    /** 2H-M02 test hook: choose the plugin the key row feeds without opening the menu. */
    void selectSidechainTargetForTest(te::Plugin& plugin) { selectedSidechainTargetId = plugin.itemID; }
    juce::String getSidechainLabel() const;
    juce::PopupMenu buildSidechainMenu() const;
    void showSidechainMenu();
    bool handleSidechainMenuResult(int result);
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
    juce::String getSendLabel(int row) const;
    int getPreFaderInsertIndex() const;

    te::Edit* edit = nullptr;
    PluginHostManager& pluginHost;
    ProjectController& projectController;
    NormaLookAndFeel& laf;
    bool masterStrip = false;
    AutomationDrag automationDrag;
    te::SafeSelectable<te::AudioTrack> audioTrack;
    /** Set instead of audioTrack for a user stack master strip. */
    te::SafeSelectable<te::FolderTrack> folderTrack;
    mutable te::SafeSelectable<ChannelDynamicsPlugin> cachedDynamicsPlugin;
    mutable bool dynamicsPluginCacheValid = false;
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

    /** Writes a held send drag: the pointer stopped moving before the write interval passed. */
    class SendDragFlushTimer final : public juce::Timer {
    public:
        explicit SendDragFlushTimer(ChannelStripComponent& ownerIn) : owner(ownerIn) {}
        void timerCallback() override;
    private:
        ChannelStripComponent& owner;
    };
    SendDragFlushTimer sendDragFlushTimer { *this };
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

    /** Collected strip labels, built when the model changes rather than on every paint
        (P4 findings U3-25 and U4-05). */
    struct LabelCache {
        bool valid = false;
        juce::String title;
        juce::String automation;
        juce::String inputOrInstrument;
        juce::String output;
        std::array<juce::String, kMaxVisibleSends> sends;
        juce::String sidechain;
        juce::String fxSummary;
        juce::String extraFxSummary;
        bool hasInstrument = false;
        bool sidechainKeyed = false;
    };
    mutable LabelCache labelCache;
    /** The automation mode the label cache was built with; -1 when not applicable. */
    mutable int automationModeValue = -1;
    mutable bool labelPlayContextActive = false;
    /** What the send rows were built from: automation can move it without a refresh. */
    mutable std::uint64_t sendsLabelKey = 0;
    std::uint64_t computeSendsKey() const noexcept;
    /** An instrument's samples arrive later than the instrument, and its name on the strip with them. */
    enum class SamplesState { none, loading, missing, ready };
    SamplesState instrumentSamplesState() const;
    mutable SamplesState labelSamplesState = SamplesState::none;
    const LabelCache& labels() const;
    void rebuildLabels() const;
    void invalidateLabels() noexcept { labelCache.valid = false; }

    /** The insert effects of the active plugin list, rebuilt only when the list changes
        (P4 finding U4-05). The snapshot validates the cache against the live list without
        allocating, so an undo that reorders or removes plugins is caught before use. */
    struct InsertEffectsCache {
        bool valid = false;
        std::vector<te::Plugin*> snapshot;
        std::vector<te::Plugin*> effects;
        std::vector<juce::String> names;
    };
    mutable InsertEffectsCache insertEffectsCache;
    const std::vector<te::Plugin*>& insertEffects() const;
    void invalidateInsertEffects() noexcept { insertEffectsCache.valid = false; }

    /** Icon and send-ring background paths rebuilt in resized() (P4 finding U3-23). */
    std::array<juce::Path, kMaxVisibleFxSlots> fxPowerIconPaths;
    std::array<juce::Path, kMaxVisibleFxSlots> fxChevronIconPaths;
    struct RingArc {
        juce::Path path;
        juce::Rectangle<int> rect;
    };
    std::array<RingArc, kMaxVisibleSends> sendRingBackgroundArcs;
    juce::Path sendRingValueArc;
    void rebuildPaintPaths();

    /** Pan and fader readouts, rebuilt only when the slider value changes (U3-25). */
    struct ReadoutCache {
        bool valid = false;
        float value = 0.0f;
        juce::String text;
    };
    mutable ReadoutCache panReadoutCache;
    mutable ReadoutCache faderReadoutCache;
    const juce::String& panReadoutText() const;
    const juce::String& faderReadoutText() const;

    /** Hover repaint area: only the old and new zone rectangles (P4 finding U4-04). */
    juce::Rectangle<int> hoverZoneBounds(HoverZone zone, int sendRow) const noexcept;
    void repaintHoverZones(HoverZone oldZone, int oldSendRow, HoverZone newZone, int newSendRow);

    /** Aux send drag: a local preview and at most one model write per 66 ms, plus the
        final value on mouse-up, inside the gesture's one undo transaction (U3-05). */
    double lastSendDragWriteMs = 0.0;
    float sendDragPreviewPos = 0.0f;
    float lastSendDragWrittenPos = -1.0f;
    int draggedSend = 0;
    int hoverSend = -1;
    const juce::String& sendReadout(int row) const;
    mutable ReadoutCache sendPreviewLabelCache;
    void writeSendDragValue(te::AuxSendPlugin& send, float pos);

    /** True once an inactive reading has left every meter value at rest, so the mixer probes
        this strip only every kSettledProbeEvery ticks until refreshFromTrack runs again (P4
        finding U4-06). Arming from the arrange header, the Launchkey or Auris does not always
        refresh the strip, so a settled strip still looks now and then. */
    bool inputMeterProbeSettled = false;
    int inputMeterSettledTicks = 0;
    bool isInputMeterIdle() const noexcept;

    std::unique_ptr<SemanticToggleButton> recordBtn;
    std::unique_ptr<SemanticToggleButton> monitorBtn;
    std::unique_ptr<LiveSwitch> liveSwitch; ///< on a Magenta track, in place of I and the input
    bool isPlayerStrip() const;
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
