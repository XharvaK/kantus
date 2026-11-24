#pragma once

#include "engine/AgentBridgeClient.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/**
    The Composer: one pane that talks to the agent.

    Top bar    entity name, connection dot and status; RO / RW / STOP and the gear.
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

    ComposerComponent (AgentBridgeClient& bridge, NormaLookAndFeel& laf);
    ~ComposerComponent() override;

    Mode getMode() const noexcept;
    void setMode (Mode, bool notifyBridge);
    void focusInput();

    // Host hooks
    std::function<void()> onCloseRequested;
    std::function<void (Mode)> onModeChanged;
    std::function<void (const juce::String& barOrTrack)> onEntityPillClicked;
    std::function<void()> onToggleAbRequested;
    std::function<void()> onUndoPassRequested;
    std::function<void()> onLoopChangedBarsRequested;

    // Test seams
    void appendUserMessageForTest (const juce::String& text);
    void appendAgentMessageForTest (const juce::String& markdown);
    void beginToolGroupForTest (const juce::StringArray& toolNames);
    void endToolGroupForTest();
    void openAskCardForTest (const juce::String& prompt, const juce::StringArray& options);
    bool isAskCardOpenForTest() const;
    bool acceptAskCardForTest (double nowMs);
    int getMessageCountForTest() const;
    juce::String getModePillTextForTest() const;
    bool isToolGroupExpandedForTest() const;

    void paint (juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    class AuthorityButton;
    class IconButton;
    class PillButton;
    class ComposerEditor;
    class Transcript;

    struct Token {
        enum class Type { word, chip };
        Type type = Type::word;
        juce::String text;
        bool bold = false;
        bool code = false;
        float width = 0.0f;
    };

    struct Block {
        enum class Kind { paragraph, heading, quote, rule };
        Kind kind = Kind::paragraph;
        juce::String text;
    };

    enum class ItemKind { user, agent, toolGroup, notice };

    struct Item {
        ItemKind kind = ItemKind::agent;
        juce::String text;
        juce::StringArray tools;
        juce::StringArray summaries;
        bool expanded = false;
        bool running = false;
        bool showActions = false;
        bool streaming = false;
        bool failed = false;
    };

    struct HitTarget {
        enum class Kind { region, example, toolGroup, action };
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
    void paintComposer (juce::Graphics&);
    void paintAskCard (juce::Graphics&);
    void paintTranscript (juce::Graphics&);

    int renderTranscript (juce::Graphics* g, int width);
    int renderEmptyState (juce::Graphics* g, int width, int y);
    int renderItem (juce::Graphics* g, const Item&, int index, int y, int width);
    int renderActionStrip (juce::Graphics* g, const Item&, int index, int x, int y, int width);
    int renderFlow (juce::Graphics* g, const juce::String& text, int x, int y, int width,
                    juce::Colour colour, bool chipsClickable, int itemIndex);
    int renderWrapped (juce::Graphics* g, const juce::String& text, const juce::Font& font,
                       juce::Colour colour, int x, int y, int width, int* widestLine = nullptr);
    int renderMarkdown (juce::Graphics* g, const juce::String& markdown, int x, int y, int width, int itemIndex);
    std::vector<Block> parseBlocks (const juce::String& markdown) const;
    void tokenize (const juce::String& text, std::vector<Token>& tokens) const;
    juce::String matchRegionChip (const juce::String& text, int& consumed) const;
    juce::Font fontFor (const Token&) const;
    float measureToken (const Token&) const;
    juce::String entityLabel() const;

    // Interaction
    void handleTranscriptClick (juce::Point<float>);
    void transcriptMouseMoved();
    const HitTarget* hitAt (juce::Point<float>) const;

    // Conversation
    void appendUserMessage (const juce::String&);
    void appendAgentMessage (const juce::String&);
    void appendNotice (const juce::String&, bool failed);
    void appendToolEvent (const AgentBridgeEvent&);
    void beginToolGroup (const juce::StringArray&, bool running);
    void endToolGroup();
    void foldToolGroups();
    void finishTurn (bool mutated);
    void handleBridgeEvent (const AgentBridgeEvent&);

    // Composer
    void sendCurrentDraft();
    void stopTurn ();
    void showAttachMenu();
    void attachContext (const juce::String&);
    void removeContext (int index);
    void showGearMenu();
    void refreshSendButton();
    void refreshModeButtons();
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
    std::vector<HitTarget> transcriptHits;
    juce::StringArray contextChips;

    // Ask card
    bool askOpen = false;
    bool askGatePainted = false;
    juce::String askPrompt;
    juce::String askId;
    juce::StringArray askOptions;
    double askOpenedAtMs = 0.0;

    // Geometry
    juce::Rectangle<int> topBarRect;
    juce::Rectangle<int> topDividerRect;
    juce::Rectangle<int> transcriptAreaRect;
    juce::Rectangle<int> composerCardRect;
    juce::Rectangle<int> chipRowRect;
    juce::Rectangle<int> askCardRect;
    juce::Rectangle<int> jumpPillRect;
    AskLayout askLayout;
    std::vector<std::pair<juce::Rectangle<int>, int>> chipRemoveRects;

    // Scroll lock
    bool pinnedToBottom = true;
    bool inputWasFocused = false;
    bool showingJumpPill = false;
    bool hoverOverTarget = false;
    int editorRows = 1;
    int lastViewY = 0;

    juce::Viewport viewport;
    std::unique_ptr<Transcript> transcript;
    std::unique_ptr<ComposerEditor> editor;

    std::unique_ptr<AuthorityButton> readOnlyButton;
    std::unique_ptr<AuthorityButton> readWriteButton;
    std::unique_ptr<AuthorityButton> stopButton;
    std::unique_ptr<IconButton> gearButton;
    std::unique_ptr<IconButton> attachButton;
    std::unique_ptr<IconButton> micButton;
    std::unique_ptr<IconButton> sendButton;
    std::unique_ptr<PillButton> jumpPillButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ComposerComponent)
};

} // namespace kantus
