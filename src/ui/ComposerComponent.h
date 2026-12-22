#pragma once

#include "engine/AgentBridgeClient.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/** P4: always-compiled counters for the Composer transcript's markdown and height caches.
    They only count; nothing in the UI reads them. */
struct ComposerTranscriptCounters {
    int parseBlocksCalls = 0;
    int renderTranscriptPasses = 0;
    int transcriptLayouts = 0;
    int itemMeasurements = 0;
    int layoutEverythingCalls = 0;
    int deltaDrains = 0;
    int lastMeasuredItemIndex = -1;
    int transcriptTimerRepaints = 0;
    int transcriptWorkingCardRepaints = 0;
    int hoverRepaints = 0;
    int paintedItems = 0;
};

ComposerTranscriptCounters& composerTranscriptCounters();

/**
    The Composer: one pane that talks to the agent.

    Top bar    entity name, connection dot and status, and the gear.
    Stream     the person's messages, the agent's replies as they arrive, one folded row
               per run of studio tools, and the turn's action strip.
    Ask card   takes the composer's place while the agent waits on an answer.
    Composer   context chips, a one to seven line editor, attach, mic and send.

    Everything paints from Norma tokens through the look and feel. No gradients, one
    accent, quiet tool receipts.
*/
class ComposerComponent final : public juce::Component,
                                private juce::Timer,
                                private juce::TextEditor::Listener {
public:
    enum class Mode { readOnly, readWrite, stopped };

    struct ResolvedContext {
        juce::String chipLabel;
        juce::String payload;
    };

    ComposerComponent (AgentBridgeClient& bridge, NormaLookAndFeel& laf);
    ~ComposerComponent() override;

    Mode getMode() const noexcept;
    void setMode (Mode, bool notifyBridge);
    void focusInput();
    /** Sends `text` as if it were typed and sent here, with these context payloads. The
        keyboard stays where it is. False when Auris isn't connected or still works. */
    bool sendPromptFromApp (const juce::String& text, const juce::StringArray& contextPayloads);
    /** Stops the running turn. The mode stays as it was. */
    void stopTurn();

    /** How a turn that was asked for ended. */
    struct TurnResult {
        juce::String question;
        juce::String reply; // markdown, or the reason it failed
        bool failed = false;
    };

    bool isTurnRunning() const noexcept { return turnRunning; }
    bool isQuestionOpen() const noexcept { return askOpen; }
    bool canAskAgain() const { return lastUserPrompt.isNotEmpty() && ! turnRunning; }
    bool hasConversation() const noexcept { return ! items.empty(); }
    /** Connection, mode and last error as text, for a bug report. Holds no token. */
    juce::String diagnosticsText() const;
    void notifyWriteBlockedInReadOnly (const juce::String& op);
    void clearConversation();
    void retryLastPrompt();

    // Host hooks
    std::function<void()> onCloseRequested;
    /** The gear was pressed. The window owns the settings menu. */
    std::function<void (juce::Component& source)> onSettingsRequested;
    /** A turn started, stopped or changed, or Auris asked something. */
    std::function<void()> onTurnChanged;
    std::function<void (const TurnResult&)> onTurnFinished;
    std::function<void (Mode)> onModeChanged;
    std::function<void (const juce::String& barOrTrack)> onEntityPillClicked;
    /** A request is on its way to Auris, with these words. */
    std::function<void (const juce::String& words)> onRequestSent;
    /** What Auris should know with every request: the selection, the cycle, the playhead. */
    std::function<juce::StringArray()> onCollectContext;
    std::function<void()> onHearBeforeRequested;
    std::function<void()> onUndoAllRequested;
    std::function<void()> onCycleChangedRequested;
    std::function<ResolvedContext (const juce::String& kind)> onResolveContext;

    // Test seams
    /** Screenshots: stamps new items with this "HH:MM" instead of the clock, so two renders
        match. Empty goes back to the clock. */
    static void setTimestampOverrideForScreenshot (const juce::String& hhmm);
    void appendUserMessageForTest (const juce::String& text);
    void appendAgentMessageForTest (const juce::String& markdown);
    void appendProactiveNoteForTest (const juce::String& markdown);
    void beginToolGroupForTest (const juce::StringArray& toolNames);
    void endToolGroupForTest();
    void openAskCardForTest (const juce::String& prompt, const juce::StringArray& options);
    bool isAskCardOpenForTest() const;
    bool acceptAskCardForTest (double nowMs);
    int getMessageCountForTest() const;
    juce::String getModePillTextForTest() const;
    bool isToolGroupExpandedForTest() const;
    /** P4: drive one bridge event, one 30 Hz tick and the cancel path without a bridge. */
    void handleBridgeEventForTest (const AgentBridgeEvent& event);
    void runTimerTickForTest();
    void cancelTurnForTest();
    juce::String getMessageTextForTest (int index) const;
    int getTranscriptWidthForTest() const;
    int getTranscriptHeightForTest() const;
    /** Height this item lays out to at `width`, read from the cache when it is already measured. */
    int getItemHeightForTest (int index, int width);
    void setDraftTextForTest (const juce::String& text);
    juce::String getDraftTextForTest() const;
    void sendCurrentDraftForTest();
    void setLastPromptForTest (const juce::String& text, const juce::StringArray& payloads = {});
    bool isTurnRunningForTest() const noexcept { return turnRunning; }
    juce::String getBannerTextForTest() const { return bannerText; }
    juce::String getLastAskAnswerForTest() const { return lastAskAnswerForTest; }
    int measureEditorRowsForTest() const { return measureEditorRows(); }
    juce::Rectangle<int> getBannerActionRectForTest() const { return bannerActionRect; }
    juce::Rectangle<int> getBannerDismissRectForTest() const { return bannerDismissRect; }
    juce::Rectangle<int> getAskOptionRectForTest (int index) const;
    int getHoveredControlForTest() const noexcept { return hoveredControl; }
    juce::Rectangle<int> getWorkingCardRectForTest() const { return workingCardRect; }

    void paint (juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    class IconButton;
    class PillButton;
    class ComposerEditor;
    class Transcript;

    struct Token {
        enum class Type { word, chip };
        Type type = Type::word;
        juce::String text;
        bool bold = false;
        bool italic = false;
        bool code = false;
        float width = 0.0f;
    };

    struct Block {
        enum class Kind { paragraph, heading, quote, rule, codeBlock, bulletItem, numberedItem };
        Kind kind = Kind::paragraph;
        juce::String text;
        juce::String marker;
    };

    enum class ItemKind { user, agent, toolGroup, notice };

    struct Item {
        ItemKind kind = ItemKind::agent;
        juce::String text;
        juce::String timestamp;
        juce::StringArray tools;
        juce::StringArray summaries;
        juce::Array<bool> toolBlocked;
        bool expanded = false;
        bool running = false;
        bool showActions = false;
        bool streaming = false;
        bool failed = false;
        bool proactive = false;
        bool retryable = false;
        /** Bumped on every change that can alter this item's painted height. */
        int revision = 0;
    };

    /** P4: cached markdown blocks and measured heights for one item. */
    struct ItemLayoutCache {
        struct HeightEntry {
            bool valid = false;
            int width = -1;
            int revision = -1;
            int textLength = -1;
            int height = 0;
        };

        HeightEntry heights[2];
        int nextHeightSlot = 0;

        bool blocksValid = false;
        int blocksRevision = -1;
        int blocksTextLength = -1;
        std::vector<Block> blocks;
    };

    struct HitTarget {
        enum class Kind { region, example, toolGroup, action, copyMessage, retryTurn, switchToRw };
        Kind kind = Kind::region;
        juce::Rectangle<float> rect;
        juce::String label;
        int itemIndex = -1;
    };

    struct ComposerLayout {
        int height = 0;
        juce::Rectangle<int> editor;
        juce::Rectangle<int> attach;
        juce::Rectangle<int> mic;
        juce::Rectangle<int> send;
    };

    struct AskLayout {
        int height = 0;
        juce::Rectangle<int> prompt;
        std::vector<juce::Rectangle<int>> options;
        juce::Rectangle<int> allow;
        juce::Rectangle<int> switchToReadWrite;
        juce::Rectangle<int> deny;
    };

    //==============================================================================
    void timerCallback() override;
    void textEditorTextChanged (juce::TextEditor&) override;
    void textEditorReturnKeyPressed (juce::TextEditor&) override;
    void textEditorEscapeKeyPressed (juce::TextEditor&) override;

    void applyTheme();

    // Layout
    void layoutEverything();
    ComposerLayout computeComposerLayout (int width) const;
    AskLayout computeAskLayout (int width) const;
    void layoutChipRects();
    int measureEditorRows() const;
    void computeTranscriptSize();
    void scrollToBottom();
    void scrollIfPinned();
    void updateEditorRows();

    // Painting
    void paintTopBar (juce::Graphics&);
    void paintBanner (juce::Graphics&);
    void paintComposer (juce::Graphics&);
    void paintAskCard (juce::Graphics&);
    void paintTranscript (juce::Graphics&);

    int renderTranscript (juce::Graphics* g, int width);
    int renderEmptyState (juce::Graphics* g, int width, int y);
    int renderItem (juce::Graphics* g, const Item&, int index, int y, int width);
    int renderWorkingCard (juce::Graphics* g, int y, int width);
    /** Sends the words with what was attached by hand and what goes along by itself. */
    void sendToBridge (const juce::String& words, const juce::StringArray& attached);
    int renderActionStrip (juce::Graphics* g, const Item&, int index, int x, int y, int width);
    int renderFlow (juce::Graphics* g, const juce::String& text, int x, int y, int width,
                    juce::Colour colour, bool chipsClickable, int itemIndex);
    int renderWrapped (juce::Graphics* g, const juce::String& text, const juce::Font& font,
                       juce::Colour colour, int x, int y, int width, int* widestLine = nullptr,
                       int customLineHeight = 0);
    int renderMarkdown (juce::Graphics* g, const juce::String& markdown, int x, int y, int width,
                        int itemIndex, juce::Colour bodyColour,
                        const std::vector<Block>* blocks = nullptr);
    std::vector<Block> parseBlocks (const juce::String& markdown) const;
    void ensureItemLayoutCaches();
    const std::vector<Block>& blocksForItem (int index, const Item&);
    int measureItemHeight (const Item&, int index, int width);
    void drainTranscriptDeltas();
    void tokenize (const juce::String& text, std::vector<Token>& tokens) const;
    juce::String matchRegionChip (const juce::String& text, int& consumed) const;
    juce::Font fontFor (const Token&) const;
    float measureToken (const Token&) const;
    juce::String entityLabel() const;
    static juce::String currentTimestampText();
    static juce::String formatElapsedText (double seconds);
    void setBanner (const juce::String& text, bool isError, bool showsSwitchToRw);
    void dismissBanner();

    // Interaction
    void handleTranscriptClick (juce::Point<float>);
    void transcriptMouseMoved();
    const HitTarget* hitAt (juce::Point<float>) const;
    int hoverControlAt (juce::Point<int>) const;

    // Conversation
    void appendUserMessage (const juce::String&);
    void appendAgentMessage (const juce::String&, bool proactive = false);
    void appendNotice (const juce::String&, bool failed, bool retryable = false);
    void appendToolEvent (const AgentBridgeEvent&);
    void beginToolGroup (const juce::StringArray&, bool running);
    void endToolGroup();
    void foldToolGroups();
    void finishTurn (bool mutated);
    void handleBridgeEvent (const AgentBridgeEvent&);
    void applyBridgeEvent (const AgentBridgeEvent&);

    // Composer
    void sendCurrentDraft();
    void showAttachMenu();
    void attachContextByKind (const juce::String& kind, const juce::String& fallbackLabel);
    void attachContext (const juce::String& chipLabel, const juce::String& payload);
    void removeContext (int index);
    void refreshSendButton();
    void reportTurnFinished (const juce::String& reply, bool failed);
    void reportTurnChanged();
    void updatePlaceholder();

    // Ask card
    void openAskCard (const juce::String& prompt, const juce::StringArray& options, const juce::String& askId);
    void closeAskCard();
    void acceptAsk (int optionIndex);
    void denyAsk();
    void switchAskToReadWrite();
    bool acceptAskIfAllowed();
    bool askGateOpen() const;
    double nowMs() const;

    AgentBridgeClient& bridge;
    NormaLookAndFeel& laf;

    Mode mode = Mode::readOnly;
    bool turnRunning = false;
    int streamingAgentIndex = -1;
    int lastToolGroupIndex = -1;

    std::vector<Item> items;
    std::vector<ItemLayoutCache> itemLayoutCaches;
    bool transcriptDirty = false;
    std::vector<HitTarget> transcriptHits;
    juce::StringArray contextChips;
    juce::StringArray contextPayloads;
    juce::String lastUserPrompt;
    juce::StringArray lastUserContext;

    juce::String bannerText;
    bool bannerIsError = false;
    bool bannerShowsSwitchToRw = false;

    int copiedItemIndex = -1;
    double copiedUntilMs = 0.0;
    float thinkingPulsePhase = 0.0f;
    int thinkingRepaintTick = 0;

    // Ask card
    bool askOpen = false;
    bool askGatePainted = false;
    juce::String askPrompt;
    juce::String askId;
    juce::StringArray askOptions;
    double askOpenedAtMs = 0.0;
    juce::String lastAskAnswerForTest;
    /** What Auris says next answers lastUserPrompt. */
    bool answerExpected = false;

    // Geometry
    juce::Rectangle<int> topBarRect;
    juce::Rectangle<int> topDividerRect;
    juce::Rectangle<int> bannerRect;
    juce::Rectangle<int> bannerActionRect;
    juce::Rectangle<int> bannerDismissRect;
    juce::Rectangle<int> transcriptAreaRect;
    juce::Rectangle<int> modeHintRect;
    juce::Rectangle<int> composerCardRect;
    juce::Rectangle<int> chipRowRect;
    juce::Rectangle<int> askCardRect;
    juce::Rectangle<int> jumpPillRect;
    juce::Rectangle<int> workingCardRect;
    int hoveredControl = 0;
    AskLayout askLayout;
    std::vector<std::pair<juce::Rectangle<int>, int>> chipRemoveRects;

    // Scroll lock
    bool pinnedToBottom = true;
    bool inputWasFocused = false;
    bool showingJumpPill = false;
    bool hoverOverTarget = false;
    int editorRows = 1;
    int lastViewY = 0;
    mutable juce::HashMap<juce::String, int> editorLineRowCache;
    mutable int editorLineRowCacheWidth = -1;

    juce::Viewport viewport;
    std::unique_ptr<Transcript> transcript;
    std::unique_ptr<ComposerEditor> editor;

    std::unique_ptr<IconButton> gearButton;
    std::unique_ptr<IconButton> attachButton;
    std::unique_ptr<IconButton> micButton;
    std::unique_ptr<IconButton> sendButton;
    std::unique_ptr<PillButton> jumpPillButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ComposerComponent)
};

} // namespace kantus
