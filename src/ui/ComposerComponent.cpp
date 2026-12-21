#include "ui/ComposerComponent.h"

#include "ui/KantusIcons.h"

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
#endif

namespace kantus {

namespace {

int px (float value) noexcept
{
    return static_cast<int> (std::lround (value));
}

float pillRadius (juce::Rectangle<float> bounds)
{
    return std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
}

juce::Colour token (std::uint32_t argb)
{
    return NormaLookAndFeel::colour (argb);
}

juce::String dotSeparator()
{
    return juce::String::fromUTF8 (" \xc2\xb7 ");
}

constexpr double kAskGateMs = 600.0;
constexpr int kMaxEditorRows = 7;
constexpr int kScrollLockSlack = static_cast<int> (norma::core::space::s24);

int wrappedRowCount (const juce::String& text, const juce::Font& font, int width,
                     int maxRows = 1000000,
                     juce::HashMap<juce::String, float>* wordWidths = nullptr)
{
    if (text.isEmpty() || width <= 0)
        return 1;

    juce::StringArray words;
    words.addTokens (text, " ", "");

    const auto widthOf = [&font, wordWidths] (const juce::String& token) -> float {
        if (wordWidths != nullptr && wordWidths->contains (token))
            return (*wordWidths)[token];

        const float measured = juce::GlyphArrangement::getStringWidth (font, token);

        if (wordWidths != nullptr)
            wordWidths->set (token, measured);

        return measured;
    };

    const float spaceWidth = widthOf (juce::String (" "));
    float x = 0.0f;
    int rows = 1;

    if (maxRows <= 1)
        return 1;

    for (const auto& word : words)
    {
        if (word.isEmpty())
            continue;

        const float wordWidth = widthOf (word);

        if (x > 0.0f && x + wordWidth > static_cast<float> (width))
        {
            ++rows;

            if (rows >= maxRows)
                return maxRows;

            x = 0.0f;
        }

        x += wordWidth + spaceWidth;
    }

    return rows;
}

bool eventMutatedEdit (const juce::var& raw)
{
    if (auto* object = raw.getDynamicObject())
    {
        const auto mutated = object->getProperty ("mutated");

        if (! mutated.isVoid())
            return static_cast<bool> (mutated);

        const auto applied = object->getProperty ("applied");

        if (applied.isArray())
            return applied.getArray()->size() > 0;
    }

    return false;
}

} // namespace

ComposerTranscriptCounters& composerTranscriptCounters()
{
    static ComposerTranscriptCounters counters;
    return counters;
}

//==============================================================================
// RO / RW / STOP segment
//==============================================================================

class ComposerComponent::AuthorityButton final : public juce::Button {
public:
    AuthorityButton (const juce::String& text, NormaLookAndFeel& lookAndFeel, Mode buttonMode)
        : juce::Button (text), laf (lookAndFeel), ownerMode (buttonMode)
    {
        setWantsKeyboardFocus (true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void setSelectedState (bool shouldBeSelected)
    {
        if (selected != shouldBeSelected)
        {
            selected = shouldBeSelected;
            repaint();
        }
    }

    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto& t = laf.theme();
        const auto& d = laf.daw();
        auto bounds = getLocalBounds().toFloat().reduced (0.5f);
        const float radius = norma::core::radius::sm;

        std::uint32_t fillToken = t.state_selected;
        std::uint32_t textToken = t.text_primary;

        switch (ownerMode)
        {
            case Mode::readOnly:
                fillToken = t.state_selected;
                textToken = t.text_primary;
                break;
            case Mode::readWrite:
                fillToken = t.accent_fill;
                textToken = t.accent_onFill;
                break;
            case Mode::stopped:
                fillToken = d.record;
                textToken = t.solid_onFill;
                break;
        }

        if (selected)
        {
            g.setColour (token (fillToken));
            g.fillRoundedRectangle (bounds, radius);
        }
        else if (down)
        {
            g.setColour (token (t.state_selected));
            g.fillRoundedRectangle (bounds, radius);
        }
        else if (highlighted)
        {
            g.setColour (token (t.state_hover));
            g.fillRoundedRectangle (bounds, radius);
        }

        if (! selected)
        {
            g.setColour (token (t.line_divider));
            g.drawRoundedRectangle (bounds, radius, norma::core::border::width);
        }

        g.setColour (! isEnabled() ? token (t.text_disabled)
                                   : (selected ? token (textToken) : token (t.text_secondary)));
        g.setFont (laf.makeFont (norma::core::text::label));
        g.drawText (getName(), getLocalBounds(), juce::Justification::centred, false);

        if (hasKeyboardFocus (true))
        {
            g.setColour (token (t.line_ring));
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), radius, norma::core::focus::width);
        }
    }

private:
    NormaLookAndFeel& laf;
    Mode ownerMode = Mode::readOnly;
    bool selected = false;
};

//==============================================================================
// Small icon button: gear, plus, mic, send and stop
//==============================================================================

class ComposerComponent::IconButton final : public juce::Button {
public:
    enum class Glyph { gear, plus, mic, send, stop };

    IconButton (const juce::String& name, Glyph glyphToDraw, NormaLookAndFeel& lookAndFeel)
        : juce::Button (name), laf (lookAndFeel), glyph (glyphToDraw)
    {
        setWantsKeyboardFocus (true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void setGlyph (Glyph newGlyph)
    {
        if (glyph != newGlyph)
        {
            glyph = newGlyph;
            repaint();
        }
    }

    void setFilled (bool shouldBeFilled)
    {
        if (filled != shouldBeFilled)
        {
            filled = shouldBeFilled;
            repaint();
        }
    }

    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto& t = laf.theme();
        const auto& d = laf.daw();
        auto bounds = getLocalBounds().toFloat().reduced (0.5f);
        const bool round = glyph == Glyph::send || glyph == Glyph::stop;
        const float radius = round ? pillRadius (bounds) : norma::core::radius::sm;
        const bool enabled = isEnabled();

        if (filled && enabled)
        {
            g.setColour (token (t.accent_fill));
            g.fillRoundedRectangle (bounds, radius);
        }
        else if (down)
        {
            g.setColour (token (t.state_selected));
            g.fillRoundedRectangle (bounds, radius);
        }
        else if (highlighted)
        {
            g.setColour (token (t.state_hover));
            g.fillRoundedRectangle (bounds, radius);
        }

        if (! filled || ! enabled)
        {
            g.setColour (token (t.line_edge));
            g.drawRoundedRectangle (bounds, radius, norma::core::border::width);
        }

        const auto foreground = ! enabled ? token (t.text_disabled)
                                          : (filled ? token (t.accent_onFill)
                                                    : (highlighted || down ? token (t.text_primary)
                                                                           : token (t.text_secondary)));

        const float strokeWidth = norma::core::border::width + norma::core::focus::offset * 0.5f;

        auto glyphArea = getLocalBounds().toFloat();
        const float side = static_cast<float> (px (norma::core::size::iconSm));
        glyphArea = glyphArea.withSizeKeepingCentre (side, side);

        g.setColour (foreground);

        switch (glyph)
        {
            case Glyph::gear:
            case Glyph::plus:
            {
                const auto icon = glyph == Glyph::gear ? KantusIcon::settings : KantusIcon::plus;
                const auto path = makeKantusIconPath (icon, glyphArea);

                if (isKantusIconFilled (icon))
                    g.fillPath (path);
                else
                    g.strokePath (path, juce::PathStrokeType (strokeWidth));

                break;
            }

            case Glyph::mic:
            {
                const float centreX = glyphArea.getCentreX();
                const float capsuleW = glyphArea.getWidth() * 0.34f;
                const float capsuleH = glyphArea.getHeight() * 0.50f;
                const juce::Rectangle<float> capsule (centreX - capsuleW * 0.5f,
                                                      glyphArea.getY() + glyphArea.getHeight() * 0.06f,
                                                      capsuleW,
                                                      capsuleH);
                juce::Path path;
                path.addRoundedRectangle (capsule, capsuleW * 0.5f);
                g.fillPath (path);

                juce::Path stand;
                const float arcY = capsule.getBottom() - capsuleH * 0.28f;
                const float cupRx = glyphArea.getWidth() * 0.30f;
                const float cupRy = glyphArea.getHeight() * 0.28f;
                const float baseY = glyphArea.getBottom() - glyphArea.getHeight() * 0.04f;
                stand.addCentredArc (centreX, arcY, cupRx, cupRy,
                                     0.0f, juce::MathConstants<float>::halfPi,
                                     juce::MathConstants<float>::pi * 1.5f, true);
                stand.startNewSubPath (centreX, arcY + cupRy);
                stand.lineTo (centreX, baseY);
                stand.startNewSubPath (centreX - glyphArea.getWidth() * 0.20f, baseY);
                stand.lineTo (centreX + glyphArea.getWidth() * 0.20f, baseY);
                g.strokePath (stand, juce::PathStrokeType (strokeWidth * 0.85f,
                                                            juce::PathStrokeType::curved,
                                                            juce::PathStrokeType::rounded));
                break;
            }

            case Glyph::send:
            {
                juce::Path arrow;
                arrow.startNewSubPath (glyphArea.getCentreX(), glyphArea.getBottom());
                arrow.lineTo (glyphArea.getCentreX(), glyphArea.getY() + 1.0f);
                arrow.startNewSubPath (glyphArea.getX() + 2.0f, glyphArea.getY() + glyphArea.getHeight() * 0.38f);
                arrow.lineTo (glyphArea.getCentreX(), glyphArea.getY() + 1.0f);
                arrow.lineTo (glyphArea.getRight() - 2.0f, glyphArea.getY() + glyphArea.getHeight() * 0.38f);
                g.strokePath (arrow, juce::PathStrokeType (strokeWidth, juce::PathStrokeType::curved,
                                                           juce::PathStrokeType::rounded));
                break;
            }

            case Glyph::stop:
            {
                g.setColour (filled ? token (t.accent_onFill) : token (d.record));
                const float square = glyphArea.getWidth() * 0.72f;
                g.fillRoundedRectangle (glyphArea.withSizeKeepingCentre (square, square),
                                        norma::core::radius::xs * 0.5f);
                break;
            }
        }

        if (hasKeyboardFocus (true))
        {
            g.setColour (token (t.line_ring));
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), radius, norma::core::focus::width);
        }
    }

private:
    NormaLookAndFeel& laf;
    Glyph glyph = Glyph::gear;
    bool filled = false;
};

//==============================================================================
// A text pill that floats over the stream, such as "Jump to latest"
//==============================================================================

class ComposerComponent::PillButton final : public juce::Button {
public:
    PillButton (const juce::String& text, NormaLookAndFeel& lookAndFeel)
        : juce::Button (text), laf (lookAndFeel)
    {
        setWantsKeyboardFocus (true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto& t = laf.theme();
        auto bounds = getLocalBounds().toFloat().reduced (0.5f);

        g.setColour (token (down ? t.state_selected : (highlighted ? t.state_hover : t.surface_overlay)));
        g.fillRoundedRectangle (bounds, pillRadius (bounds));
        g.setColour (token (t.line_edge));
        g.drawRoundedRectangle (bounds, pillRadius (bounds), norma::core::border::width);

        g.setColour (token (highlighted ? t.text_primary : t.text_secondary));
        g.setFont (laf.makeFont (norma::core::text::label));
        g.drawText (getName(), getLocalBounds(), juce::Justification::centred, false);

        if (hasKeyboardFocus (true))
        {
            g.setColour (token (t.line_ring));
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), pillRadius (bounds),
                                    norma::core::focus::width);
        }
    }

private:
    NormaLookAndFeel& laf;
};

//==============================================================================
// Editor: Enter sends, Shift+Enter breaks the line, digits answer the ask card
//==============================================================================

class ComposerComponent::ComposerEditor final : public juce::TextEditor {
public:
    std::function<bool (int)> onDigit;

    bool keyPressed (const juce::KeyPress& key) override
    {
        if (key.isKeyCode (juce::KeyPress::returnKey) && key.getModifiers().isShiftDown())
        {
            insertTextAtCaret ("\n");
            return true;
        }

        const auto character = key.getTextCharacter();

        if (character >= '1' && character <= '9' && onDigit != nullptr)
            if (onDigit (static_cast<int> (character - '0')))
                return true;

        return juce::TextEditor::keyPressed (key);
    }
};

//==============================================================================
// The painted stream inside the viewport
//==============================================================================

class ComposerComponent::Transcript final : public juce::Component {
public:
    explicit Transcript (ComposerComponent& ownerToUse) : owner (ownerToUse)
    {
        setInterceptsMouseClicks (true, false);
    }

    void paint (juce::Graphics& g) override { owner.paintTranscript (g); }
    void mouseDown (const juce::MouseEvent& event) override { owner.handleTranscriptClick (event.position); }
    void mouseMove (const juce::MouseEvent&) override { owner.transcriptMouseMoved(); }

private:
    ComposerComponent& owner;
};

//==============================================================================
// Construction
//==============================================================================

ComposerComponent::ComposerComponent (AgentBridgeClient& bridgeToUse, NormaLookAndFeel& lookAndFeel)
    : bridge (bridgeToUse), laf (lookAndFeel)
{
    setLookAndFeel (&laf);
    setWantsKeyboardFocus (true);

    readOnlyButton = std::make_unique<AuthorityButton> ("RO", laf, Mode::readOnly);
    readWriteButton = std::make_unique<AuthorityButton> ("RW", laf, Mode::readWrite);
    stopButton = std::make_unique<AuthorityButton> ("STOP", laf, Mode::stopped);

    readOnlyButton->setTooltip ("Read-only: the agent can inspect the session but not change it.");
    readWriteButton->setTooltip ("Read-write: the agent can change the session inside undo steps.");
    stopButton->setTooltip ("Stop: cancel what the agent is doing.");

    readOnlyButton->onClick = [this] { setMode (Mode::readOnly, true); };
    readWriteButton->onClick = [this] { setMode (Mode::readWrite, true); };
    stopButton->onClick = [this] { setMode (Mode::stopped, true); };

    gearButton = std::make_unique<IconButton> ("Composer settings", IconButton::Glyph::gear, laf);
    gearButton->setTooltip ("Composer settings");
    gearButton->onClick = [this] { showGearMenu(); };

    attachButton = std::make_unique<IconButton> ("Attach context", IconButton::Glyph::plus, laf);
    attachButton->setTooltip ("Attach context from the session");
    attachButton->onClick = [this] { showAttachMenu(); };

    micButton = std::make_unique<IconButton> ("Dictate", IconButton::Glyph::mic, laf);
    micButton->setTooltip ("Dictate with Windows speech (Win+H)");
    micButton->onClick = [this] {
        focusInput();

       #if JUCE_WINDOWS
        INPUT inputs[4] {};
        inputs[0].type = INPUT_KEYBOARD;
        inputs[0].ki.wVk = VK_LWIN;
        inputs[1].type = INPUT_KEYBOARD;
        inputs[1].ki.wVk = static_cast<WORD> ('H');
        inputs[2] = inputs[1];
        inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;
        inputs[3] = inputs[0];
        inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;
        ::SendInput (4, inputs, static_cast<int> (sizeof (INPUT)));
       #endif
    };

    sendButton = std::make_unique<IconButton> ("Send", IconButton::Glyph::send, laf);
    sendButton->setTooltip ("Send (Enter)");
    sendButton->onClick = [this] {
        if (turnRunning)
            stopTurn();
        else
            sendCurrentDraft();
    };

    addAndMakeVisible (*readOnlyButton);
    addAndMakeVisible (*readWriteButton);
    addAndMakeVisible (*stopButton);
    addAndMakeVisible (*gearButton);
    addAndMakeVisible (*attachButton);
    addAndMakeVisible (*micButton);
    addAndMakeVisible (*sendButton);

    viewport.setScrollBarThickness (px (norma::core::space::s8));
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollOnDragEnabled (false);

    transcript = std::make_unique<Transcript> (*this);
    viewport.setViewedComponent (transcript.get(), false);
    addAndMakeVisible (viewport);

    jumpPillButton = std::make_unique<PillButton> ("Jump to latest", laf);
    jumpPillButton->setTooltip ("Scroll back to the newest message");
    jumpPillButton->onClick = [this] {
        pinnedToBottom = true;
        showingJumpPill = false;
        jumpPillButton->setVisible (false);
        scrollToBottom();
        repaint();
    };
    addChildComponent (*jumpPillButton);

    editor = std::make_unique<ComposerEditor>();
    editor->setMultiLine (true, true);
    editor->setReturnKeyStartsNewLine (false);
    editor->setEscapeAndReturnKeysConsumed (true);
    editor->setScrollbarsShown (true);
    editor->setIndents (0, 0);
    editor->setJustification (juce::Justification::topLeft);
    editor->setFont (laf.makeFont (norma::core::text::body));
    editor->addListener (this);
    editor->onDigit = [this] (int digit) -> bool {
        if (! askOpen)
            return false;

        if (askGateOpen())
            acceptAsk (digit - 1);

        return true;
    };
    addAndMakeVisible (*editor);

    applyTheme();
    refreshModeButtons();
    refreshSendButton();
    updatePlaceholder();

    bridge.setEventCallback ([this] (const AgentBridgeEvent& event) { handleBridgeEvent (event); });

    startTimerHz (30);
}

ComposerComponent::~ComposerComponent()
{
    stopTimer();
    bridge.setEventCallback (nullptr);

    if (editor != nullptr)
        editor->removeListener (this);

    viewport.setViewedComponent (nullptr, false);
    transcript.reset();

    setLookAndFeel (nullptr);
}

void ComposerComponent::applyTheme()
{
    const auto& t = laf.theme();

    if (editor != nullptr)
    {
        editor->setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
        editor->setColour (juce::TextEditor::textColourId, token (t.text_primary));
        editor->setColour (juce::TextEditor::highlightColourId, token (t.state_selected));
        editor->setColour (juce::TextEditor::highlightedTextColourId, token (t.text_primary));
        editor->setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        editor->setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        editor->setColour (juce::TextEditor::shadowColourId, juce::Colours::transparentBlack);
        editor->setColour (juce::CaretComponent::caretColourId, token (t.accent_text));
        editor->setFont (laf.makeFont (norma::core::text::body));
    }
}

void ComposerComponent::lookAndFeelChanged()
{
    applyTheme();
    updatePlaceholder();
    itemLayoutCaches.clear();
    editorLineRowCache.clear();
    editorLineRowCacheWidth = -1;
    repaint();
}

//==============================================================================
// Modes, status and the top bar
//==============================================================================

ComposerComponent::Mode ComposerComponent::getMode() const noexcept
{
    return mode;
}

void ComposerComponent::setMode (Mode newMode, bool notifyBridge)
{
    const bool changed = mode != newMode;
    mode = newMode;

    if (newMode == Mode::stopped)
        turnRunning = false;

    if (notifyBridge)
    {
        if (newMode == Mode::stopped)
            bridge.sendStop();
        else
            bridge.sendMode (newMode == Mode::readOnly ? "RO" : "RW");
    }

    refreshModeButtons();
    refreshSendButton();
    updatePlaceholder();
    layoutEverything();

    if (changed && onModeChanged != nullptr)
        onModeChanged (mode);

    repaint();
}

void ComposerComponent::focusInput()
{
    if (editor == nullptr || askOpen)
        return;

    editor->grabKeyboardFocus();
}

void ComposerComponent::refreshModeButtons()
{
    if (readOnlyButton != nullptr)
        readOnlyButton->setSelectedState (mode == Mode::readOnly);

    if (readWriteButton != nullptr)
        readWriteButton->setSelectedState (mode == Mode::readWrite);

    if (stopButton != nullptr)
        stopButton->setSelectedState (mode == Mode::stopped);
}

juce::String ComposerComponent::getModePillTextForTest() const
{
    switch (mode)
    {
        case Mode::readOnly: return "RO";
        case Mode::readWrite: return "RW";
        case Mode::stopped: return "STOP";
    }

    return "RO";
}

juce::String ComposerComponent::entityLabel() const
{
    const auto name = bridge.getEntityName().trim();
    return name.isEmpty() ? juce::String ("Agent") : name;
}

namespace
{
juce::String& timestampOverride()
{
    static juce::String text;
    return text;
}
} // namespace

void ComposerComponent::setTimestampOverrideForScreenshot (const juce::String& hhmm)
{
    timestampOverride() = hhmm;
}

juce::String ComposerComponent::currentTimestampText()
{
    if (timestampOverride().isNotEmpty())
        return timestampOverride();

    return juce::Time::getCurrentTime().formatted ("%H:%M");
}

juce::String ComposerComponent::formatElapsedText (double seconds)
{
    const int whole = juce::jmax (0, static_cast<int> (std::floor (seconds)));
    const int mins = whole / 60;
    const int secs = whole % 60;
    return juce::String (mins) + ":" + juce::String (secs).paddedLeft ('0', 2);
}

void ComposerComponent::setBanner (const juce::String& text, bool isError, bool showsSwitchToRw)
{
    bannerText = text.trim();
    bannerIsError = isError;
    bannerShowsSwitchToRw = showsSwitchToRw && bannerText.isNotEmpty();
    layoutEverything();
}

void ComposerComponent::dismissBanner()
{
    if (bannerText.isEmpty())
        return;

    bannerText.clear();
    bannerIsError = false;
    bannerShowsSwitchToRw = false;
    layoutEverything();
}

void ComposerComponent::notifyWriteBlockedInReadOnly (const juce::String& op)
{
    setBanner ("Read Only mode blocked " + op + ".", false, true);
}

void ComposerComponent::clearConversation()
{
    items.clear();
    itemLayoutCaches.clear();
    transcriptDirty = false;
    transcriptHits.clear();
    streamingAgentIndex = -1;
    lastToolGroupIndex = -1;
    copiedItemIndex = -1;
    layoutEverything();
}

void ComposerComponent::retryLastPrompt()
{
    if (lastUserPrompt.trim().isEmpty() || turnRunning)
        return;

    // U4-12: sending while offline must not start a turn that can never finish.
    if (! bridge.isConnected())
    {
        setBanner ("The agent is not connected.", true, false);
        return;
    }

    appendUserMessage (lastUserPrompt);
    bridge.sendUserMessage (lastUserPrompt, lastUserContext);
    turnRunning = true;
    streamingAgentIndex = -1;
    dismissBanner();
    refreshSendButton();
    layoutEverything();
    focusInput();
}

void ComposerComponent::paintTopBar (juce::Graphics& g)
{
    const auto& t = laf.theme();
    auto left = topBarRect.reduced (px (norma::core::space::s12), 0);

    if (readOnlyButton != nullptr)
        left.setRight (readOnlyButton->getX() - px (norma::core::space::s6));

    if (left.getWidth() <= 0)
        return;

    const bool connected = bridge.isConnected();
    const bool showThinking = turnRunning && connected;
    const int dotSize = px (norma::core::space::s6);
    const juce::Rectangle<int> dotArea (left.getX(), left.getCentreY() - dotSize / 2, dotSize, dotSize);
    const auto dotToken = showThinking ? t.status_working
                                       : (connected ? t.status_done : t.status_idle);
    g.setColour (token (dotToken));
    g.fillEllipse (dotArea.toFloat());

    auto textArea = left.withTrimmedLeft (dotSize + px (norma::core::space::s6));
    const auto nameFont = laf.makeFont (norma::core::text::strong);
    const auto name = entityLabel();
    const int nameWidth = juce::jmin (textArea.getWidth(),
                                      static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (nameFont, name))) + 2);

    g.setColour (token (t.text_primary));
    g.setFont (nameFont);
    g.drawText (name, textArea.withWidth (juce::jmax (1, nameWidth)), juce::Justification::centredLeft, false);

    textArea.removeFromLeft (nameWidth + px (norma::core::space::s6));

    if (textArea.getWidth() > 0)
    {
        auto statusText = bridge.getStatusLine();

        if (showThinking)
            statusText = "Thinking... (" + formatElapsedText (bridge.getActiveTurnElapsedSeconds()) + ")";

        g.setColour (token (showThinking ? t.status_working : t.text_tertiary));
        g.setFont (laf.makeFont (norma::core::text::label));
        g.drawText (statusText, textArea, juce::Justification::centredLeft, true);
    }
}

void ComposerComponent::paintBanner (juce::Graphics& g)
{
    if (bannerRect.isEmpty() || bannerText.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto box = bannerRect.toFloat();
    g.setColour (token (t.surface_overlay));
    g.fillRoundedRectangle (box, norma::core::radius::sm);
    g.setColour (token (t.line_divider));
    g.drawRoundedRectangle (box.reduced (0.5f), norma::core::radius::sm, norma::core::border::width);

    const auto accent = token (bannerIsError ? t.status_failed : t.status_blocked);
    g.setColour (accent);
    g.fillRoundedRectangle (box.getX() + norma::core::border::width,
                            box.getY() + norma::core::border::width * 3.0f,
                            norma::core::border::width * 3.0f,
                            juce::jmax (4.0f, box.getHeight() - norma::core::border::width * 6.0f),
                            norma::core::border::width * 1.5f);

    const auto mouse = getMouseXYRelative().toFloat();

    if (! bannerActionRect.isEmpty())
    {
        const auto actionBox = bannerActionRect.toFloat();
        g.setColour (token (actionBox.contains (mouse) ? t.state_hover : t.surface_raised));
        g.fillRoundedRectangle (actionBox, pillRadius (actionBox));
        g.setColour (token (t.accent_text).withAlpha (0.55f));
        g.drawRoundedRectangle (actionBox.reduced (0.5f), pillRadius (actionBox), norma::core::border::width);
        g.setColour (token (t.accent_text));
        g.setFont (laf.makeFont (norma::core::text::label));
        g.drawText ("Switch to RW", bannerActionRect, juce::Justification::centred, false);
    }

    if (! bannerDismissRect.isEmpty())
    {
        if (bannerDismissRect.toFloat().contains (mouse))
        {
            g.setColour (token (t.state_hover));
            g.fillRoundedRectangle (bannerDismissRect.toFloat(), norma::core::radius::sm);
        }

        g.setColour (token (t.text_tertiary));
        g.setFont (laf.makeFont (norma::core::text::label));
        g.drawText (juce::String::charToString (static_cast<juce::juce_wchar> (0x00d7)),
                    bannerDismissRect, juce::Justification::centred, false);
    }

    auto textArea = bannerRect.reduced (px (norma::core::space::s12), px (norma::core::space::s2));
    textArea.removeFromLeft (px (norma::core::space::s4));

    if (! bannerDismissRect.isEmpty())
        textArea.setRight (bannerDismissRect.getX() - px (norma::core::space::s4));

    if (! bannerActionRect.isEmpty())
        textArea.setRight (bannerActionRect.getX() - px (norma::core::space::s6));

    g.setColour (token (t.text_secondary));
    g.setFont (laf.makeFont (norma::core::text::label));
    g.drawFittedText (bannerText, textArea, juce::Justification::centredLeft, 2);
}

//==============================================================================
// Layout
//==============================================================================

void ComposerComponent::resized()
{
    layoutEverything();
}

void ComposerComponent::layoutEverything()
{
    ++composerTranscriptCounters().layoutEverythingCalls;

    if (getWidth() <= 0 || getHeight() <= 0)
        return;

    editorRows = measureEditorRows();

    auto area = getLocalBounds();
    topBarRect = area.removeFromTop (px (norma::core::space::s32 + norma::core::space::s4));
    topDividerRect = area.removeFromTop (juce::jmax (1, px (norma::core::border::width)));

    // Top bar controls, right aligned: gear, STOP, RW, RO.
    if (gearButton != nullptr)
    {
        auto barRow = topBarRect.withSizeKeepingCentre (topBarRect.getWidth(), px (norma::core::size::controlSm));
        auto right = barRow.reduced (px (norma::core::space::s12), 0);
        const int square = px (norma::core::size::controlSm);

        gearButton->setBounds (right.removeFromRight (square));
        right.removeFromRight (px (norma::core::space::s6));
        stopButton->setBounds (right.removeFromRight (px (norma::core::space::s48)));
        right.removeFromRight (px (norma::core::space::s2));
        readWriteButton->setBounds (right.removeFromRight (px (norma::core::space::s32)));
        right.removeFromRight (px (norma::core::space::s2));
        readOnlyButton->setBounds (right.removeFromRight (px (norma::core::space::s32)));
    }

    const int pagePad = px (norma::core::space::s12);
    const int cardWidth = juce::jmax (1, getWidth() - 2 * pagePad);

    bannerActionRect = {};
    bannerDismissRect = {};

    if (bannerText.isNotEmpty())
    {
        area.removeFromTop (px (norma::core::space::s6));
        const int bannerHeight = px (norma::core::space::s32 + norma::core::space::s4);
        bannerRect = area.removeFromTop (bannerHeight).reduced (pagePad, 0);

        const int dismissSize = px (norma::core::size::controlSm);
        bannerDismissRect = { bannerRect.getRight() - px (norma::core::space::s4) - dismissSize,
                              bannerRect.getCentreY() - dismissSize / 2,
                              dismissSize, dismissSize };

        if (bannerShowsSwitchToRw)
        {
            const auto meta = laf.makeFont (norma::core::text::label);
            const int actionW = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (meta, "Switch to RW")))
                                + px (norma::core::space::s16);
            const int actionH = px (norma::core::space::s24);
            bannerActionRect = { bannerDismissRect.getX() - px (norma::core::space::s6) - actionW,
                                 bannerRect.getCentreY() - actionH / 2,
                                 actionW, actionH };
        }
    }
    else
    {
        bannerRect = {};
    }

    const bool hasChips = ! contextChips.isEmpty() && ! askOpen;
    const int chipsHeight = hasChips ? px (norma::core::space::s24) : 0;
    const int chipsGap = hasChips ? px (norma::core::space::s4) : 0;
    const bool showModeHint = ! askOpen && mode == Mode::readOnly;
    const int modeHintHeight = showModeHint ? px (norma::core::space::s20) : 0;
    const int modeHintGap = showModeHint ? px (norma::core::space::s4) : 0;

    const auto composerLayout = computeComposerLayout (cardWidth);
    const auto askMeasure = computeAskLayout (cardWidth);

    area.removeFromBottom (px (norma::core::space::s12));

    auto bottom = area.removeFromBottom (askOpen ? askMeasure.height
                                                 : composerLayout.height + chipsHeight + chipsGap + modeHintHeight + modeHintGap);

    area.removeFromBottom (px (norma::core::space::s6));
    transcriptAreaRect = area;

    if (askOpen)
    {
        askCardRect = bottom;
        askLayout = computeAskLayout (askCardRect.getWidth());

        const auto origin = askCardRect.getTopLeft();
        auto translate = [&origin] (juce::Rectangle<int>& rect) { rect.translate (origin.x, origin.y); };

        translate (askLayout.prompt);

        for (auto& option : askLayout.options)
            translate (option);

        translate (askLayout.allow);
        translate (askLayout.switchToReadWrite);
        translate (askLayout.deny);

        modeHintRect = {};
        chipRowRect = {};
        composerCardRect = {};
        chipRemoveRects.clear();
    }
    else
    {
        askLayout = {};

        if (hasChips)
        {
            chipRowRect = bottom.removeFromTop (chipsHeight);
            bottom.removeFromTop (chipsGap);
        }
        else
        {
            chipRowRect = {};
        }

        if (showModeHint)
        {
            modeHintRect = bottom.removeFromTop (modeHintHeight);
            bottom.removeFromTop (modeHintGap);
        }
        else
        {
            modeHintRect = {};
        }

        composerCardRect = bottom;

        const auto layout = computeComposerLayout (composerCardRect.getWidth());
        const auto origin = composerCardRect.getTopLeft();

        if (editor != nullptr)
            editor->setBounds (layout.editor.translated (origin.x, origin.y));

        attachButton->setBounds (layout.attach.translated (origin.x, origin.y));
        micButton->setBounds (layout.mic.translated (origin.x, origin.y));
        sendButton->setBounds (layout.send.translated (origin.x, origin.y));

        layoutChipRects();
    }

    if (editor != nullptr)
        editor->setVisible (! askOpen);

    attachButton->setVisible (! askOpen);
    micButton->setVisible (! askOpen);
    sendButton->setVisible (! askOpen);

    viewport.setBounds (transcriptAreaRect);

    if (transcriptAreaRect.isEmpty())
    {
        jumpPillRect = {};
    }
    else
    {
        const auto meta = laf.makeFont (norma::core::text::label);
        const int pillWidth = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (meta, "Jump to latest")))
                              + 2 * px (norma::core::space::s16);
        const int pillHeight = px (norma::core::space::s24);
        jumpPillRect = { transcriptAreaRect.getRight() - px (norma::core::space::s12) - pillWidth,
                         transcriptAreaRect.getBottom() - px (norma::core::space::s12) - pillHeight,
                         pillWidth, pillHeight };
    }

    if (jumpPillButton != nullptr)
    {
        jumpPillButton->setBounds (jumpPillRect);
        jumpPillButton->setVisible (showingJumpPill && ! jumpPillRect.isEmpty());
    }

    computeTranscriptSize();
    scrollIfPinned();
    repaint();
}

ComposerComponent::ComposerLayout ComposerComponent::computeComposerLayout (int width) const
{
    ComposerLayout layout;

    const int pad = px (norma::core::space::s8);
    const int gap = px (norma::core::space::s6);
    const int rowHeight = px (norma::core::size::controlMd);
    const int buttonSize = px (norma::core::size::controlSm);
    const int editorHeight = juce::jmax (1, editorRows) * px (norma::core::text::body.lineHeight) + 2;
    const int innerWidth = juce::jmax (1, width - 2 * pad);

    layout.height = pad + editorHeight + gap + rowHeight + pad;
    layout.editor = { pad, pad, innerWidth, editorHeight };

    const int rowY = pad + editorHeight + gap;
    auto row = juce::Rectangle<int> (pad, rowY + (rowHeight - buttonSize) / 2, innerWidth, buttonSize);
    layout.attach = row.removeFromLeft (buttonSize);
    row.removeFromLeft (px (norma::core::space::s4));
    layout.mic = row.removeFromLeft (buttonSize);
    layout.send = juce::Rectangle<int> (width - pad - rowHeight, rowY, rowHeight, rowHeight);

    return layout;
}

ComposerComponent::AskLayout ComposerComponent::computeAskLayout (int width) const
{
    AskLayout layout;

    const int pad = px (norma::core::space::s12);
    const int innerWidth = juce::jmax (1, width - 2 * pad);
    int y = pad;

    juce::AttributedString prompt;
    prompt.append (askPrompt.isEmpty() ? juce::String ("The agent needs an answer.") : askPrompt,
                   laf.makeFont (norma::core::text::body),
                   token (laf.theme().text_primary));

    juce::TextLayout promptLayout;
    promptLayout.createLayout (prompt, static_cast<float> (innerWidth));

    const int promptHeight = juce::jmax (px (norma::core::text::body.lineHeight),
                                         static_cast<int> (std::ceil (promptLayout.getHeight())));
    layout.prompt = { pad, y, innerWidth, promptHeight };
    y += promptHeight + px (norma::core::space::s8);

    const int rowHeight = px (norma::core::size::controlSm);

    for (int i = 0; i < askOptions.size(); ++i)
    {
        layout.options.push_back ({ pad, y, innerWidth, rowHeight });
        y += rowHeight + px (norma::core::space::s2);
    }

    if (! askOptions.isEmpty())
        y += px (norma::core::space::s6);

    const auto meta = laf.makeFont (norma::core::text::label);
    const auto textWidth = [&meta] (const juce::String& text) {
        return static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (meta, text)))
               + px (norma::core::space::s8);
    };

    auto actions = juce::Rectangle<int> (pad, y, innerWidth, px (norma::core::size::controlMd));
    layout.allow = actions.removeFromLeft (juce::jmin (actions.getWidth(), textWidth ("Allow Once (Enter)")));
    actions.removeFromLeft (px (norma::core::space::s4));
    layout.switchToReadWrite = actions.removeFromLeft (juce::jmin (actions.getWidth(), textWidth ("Switch to RW")));
    actions.removeFromLeft (px (norma::core::space::s4));
    layout.deny = actions.removeFromLeft (juce::jmin (actions.getWidth(), textWidth ("Deny (Esc)")));

    y += px (norma::core::size::controlMd) + pad;
    layout.height = y;

    return layout;
}

int ComposerComponent::measureEditorRows() const
{
    if (editor == nullptr)
        return 1;

    const int width = juce::jmax (40, getWidth() - 2 * px (norma::core::space::s12)
                                          - 2 * px (norma::core::space::s8));
    const auto font = laf.makeFont (norma::core::text::body);
    const auto text = editor->getText();

    // U4-07: stop as soon as the editor's row cap is reached; a long paste must not be measured in full.
    if (width != editorLineRowCacheWidth)
    {
        editorLineRowCache.clear();
        editorLineRowCacheWidth = width;
    }

    if (editorLineRowCache.size() > 2048)
        editorLineRowCache.clear();

    juce::HashMap<juce::String, float> wordWidths;
    int rows = 0;
    int lineStart = 0;

    for (;;)
    {
        int lineEnd = lineStart;

        while (lineEnd < text.length() && text[lineEnd] != '\n' && text[lineEnd] != '\r')
            ++lineEnd;

        const auto line = text.substring (lineStart, lineEnd);
        int lineRows = 0;

        if (editorLineRowCache.contains (line))
        {
            lineRows = editorLineRowCache[line];
        }
        else
        {
            lineRows = wrappedRowCount (line, font, width, kMaxEditorRows, &wordWidths);
            editorLineRowCache.set (line, lineRows);
        }

        rows += lineRows;

        if (rows >= kMaxEditorRows)
            return kMaxEditorRows;

        if (lineEnd >= text.length())
            break;

        if (text[lineEnd] == '\r' && lineEnd + 1 < text.length() && text[lineEnd + 1] == '\n')
            lineStart = lineEnd + 2;
        else
            lineStart = lineEnd + 1;

        if (lineStart > text.length())
            break;
    }

    return juce::jlimit (1, kMaxEditorRows, rows);
}

void ComposerComponent::updateEditorRows()
{
    const int rows = measureEditorRows();

    if (rows != editorRows)
    {
        editorRows = rows;
        layoutEverything();
    }
}

void ComposerComponent::layoutChipRects()
{
    chipRemoveRects.clear();

    if (contextChips.isEmpty() || chipRowRect.isEmpty())
        return;

    const auto meta = laf.makeFont (norma::core::text::label);
    const int gap = px (norma::core::space::s4);
    const int cap = juce::jmax (px (norma::core::space::s48),
                                (chipRowRect.getWidth() - gap * (contextChips.size() - 1))
                                    / juce::jmax (1, contextChips.size()));

    int x = chipRowRect.getX();

    for (int i = 0; i < contextChips.size(); ++i)
    {
        const auto& text = contextChips[i];
        const int wanted = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (meta, text)))
                           + px (norma::core::space::s32);
        const int width = juce::jmin (juce::jmax (px (norma::core::space::s32), wanted), cap);
        const juce::Rectangle<int> rect (x, chipRowRect.getY(), width, chipRowRect.getHeight());
        chipRemoveRects.emplace_back (rect, i);
        x += width + gap;

        if (x >= chipRowRect.getRight())
            break;
    }
}

void ComposerComponent::computeTranscriptSize()
{
    ++composerTranscriptCounters().transcriptLayouts;

    if (transcript == nullptr || viewport.getWidth() <= 0)
        return;

    const int thickness = px (norma::core::space::s8);
    int width = juce::jmax (1, viewport.getWidth());
    int height = renderTranscript (nullptr, width);

    if (height > viewport.getHeight() && width > thickness + 16)
    {
        const int narrower = width - thickness;
        const int narrowerHeight = renderTranscript (nullptr, narrower);

        if (narrowerHeight != height)
        {
            width = narrower;
            height = narrowerHeight;
        }
    }

    transcript->setSize (width, juce::jmax (height, viewport.getHeight()));
    transcriptDirty = false;

    // U4-06: remember where the animated working card sits so the thinking timer repaints only it.
    const int gap = px (norma::core::space::s12);
    const int cardHeight = px (norma::core::size::controlLg + norma::core::space::s4);
    const int contentWidth = juce::jmax (1, width - 2 * px (norma::core::space::s12));

    if (turnRunning && streamingAgentIndex < 0)
        workingCardRect = { px (norma::core::space::s12), juce::jmax (0, height - gap - cardHeight),
                            contentWidth, cardHeight };
    else
        workingCardRect = {};
}

void ComposerComponent::scrollToBottom()
{
    if (transcript == nullptr)
        return;

    const int maxY = juce::jmax (0, transcript->getHeight() - viewport.getHeight());
    viewport.setViewPosition (0, maxY);
    lastViewY = maxY;
}

void ComposerComponent::scrollIfPinned()
{
    if (pinnedToBottom)
        scrollToBottom();
}

void ComposerComponent::timerCallback()
{
    if (transcript == nullptr)
        return;

    drainTranscriptDeltas();

    const int maxY = juce::jmax (0, transcript->getHeight() - viewport.getHeight());
    const int viewY = viewport.getViewPositionY();
    const int distance = maxY - viewY;

    if (pinnedToBottom)
    {
        if (distance > kScrollLockSlack)
            pinnedToBottom = false;
    }
    else if (distance <= 2)
    {
        pinnedToBottom = true;
    }

    const bool shouldShowPill = ! pinnedToBottom && maxY > 0;

    // JUCE 9's TextEditor::Listener has no focus callback, so track the ring here.
    const bool inputFocusedNow = editor != nullptr && editor->hasKeyboardFocus (true);

    if (inputFocusedNow != inputWasFocused)
    {
        inputWasFocused = inputFocusedNow;
        repaint (composerCardRect);
    }

    if (shouldShowPill != showingJumpPill)
    {
        showingJumpPill = shouldShowPill;

        if (jumpPillButton != nullptr)
            jumpPillButton->setVisible (showingJumpPill && ! jumpPillRect.isEmpty());

        repaint();
    }

    if (askOpen)
    {
        const bool gate = askGateOpen();

        if (gate != askGatePainted)
        {
            askGatePainted = gate;
            repaint (askCardRect);
        }
    }

    if (turnRunning)
    {
        thinkingPulsePhase += 0.14f;

        if (++thinkingRepaintTick >= 3)
        {
            thinkingRepaintTick = 0;
            repaint (topBarRect);

            // U4-06: only the animated working card needs timer-driven repaints.
            if (transcript != nullptr && streamingAgentIndex < 0 && ! workingCardRect.isEmpty())
            {
                ++composerTranscriptCounters().transcriptTimerRepaints;
                ++composerTranscriptCounters().transcriptWorkingCardRepaints;
                transcript->repaint (workingCardRect);
            }
        }
    }
    else
    {
        thinkingRepaintTick = 0;
    }

    if (copiedItemIndex >= 0 && nowMs() >= copiedUntilMs)
    {
        copiedItemIndex = -1;

        if (transcript != nullptr)
            transcript->repaint();
    }

    lastViewY = viewY;
}

//==============================================================================
// Text helpers
//==============================================================================

juce::Font ComposerComponent::fontFor (const Token& item) const
{
    if (item.type == Token::Type::chip)
        return laf.makeFont (norma::core::text::label);

    if (item.code)
        return laf.makeFont (norma::core::text::label, true);

    if (item.bold)
        return laf.makeFont (norma::core::text::strong);

    auto font = laf.makeFont (norma::core::text::body);

    if (item.italic)
        font = font.italicised();

    return font;
}

float ComposerComponent::measureToken (const Token& item) const
{
    if (item.type == Token::Type::chip)
        return juce::GlyphArrangement::getStringWidth (laf.makeFont (norma::core::text::label), item.text)
               + 2.0f * px (norma::core::space::s6) + 2.0f;

    if (item.code)
        return juce::GlyphArrangement::getStringWidth (fontFor (item), item.text)
               + 2.0f * px (norma::core::space::s4) + 2.0f;

    return juce::GlyphArrangement::getStringWidth (fontFor (item), item.text);
}

juce::String ComposerComponent::matchRegionChip (const juce::String& text, int& consumed) const
{
    consumed = 0;

    const auto lower = text.toLowerCase();
    int prefixLength = 0;

    if (lower.startsWith ("bars "))
        prefixLength = 5;
    else if (lower.startsWith ("bar "))
        prefixLength = 4;
    else if (lower.startsWith ("track "))
        prefixLength = 6;
    else
        return {};

    int i = prefixLength;

    if (i >= text.length() || ! juce::CharacterFunctions::isDigit (text[i]))
        return {};

    while (i < text.length() && juce::CharacterFunctions::isDigit (text[i]))
        ++i;

    if (i + 1 < text.length() && text[i] == '-' && juce::CharacterFunctions::isDigit (text[i + 1]))
    {
        i += 2;

        while (i < text.length() && juce::CharacterFunctions::isDigit (text[i]))
            ++i;
    }

    if (i < text.length() && juce::CharacterFunctions::isLetterOrDigit (text[i]))
        return {};

    consumed = i;
    return text.substring (0, i);
}

void ComposerComponent::tokenize (const juce::String& text, std::vector<Token>& tokens) const
{
    tokens.clear();

    juce::String word;
    bool bold = false;
    bool italic = false;
    bool code = false;

    const auto flush = [&tokens, &word, &bold, &italic, &code] {
        if (word.isEmpty())
            return;

        Token item;
        item.type = Token::Type::word;
        item.text = word;
        item.bold = bold;
        item.italic = italic;
        item.code = code;
        tokens.push_back (item);
        word.clear();
    };

    int i = 0;

    while (i < text.length())
    {
        const auto character = text[i];

        if (code)
        {
            if (character == '`')
            {
                flush();
                code = false;
                ++i;
                continue;
            }

            word << character;
            ++i;
            continue;
        }

        if (character == '`')
        {
            flush();
            code = true;
            ++i;
            continue;
        }

        if (character == '*' && i + 1 < text.length() && text[i + 1] == '*')
        {
            flush();
            bold = ! bold;
            i += 2;
            continue;
        }

        if (character == '*')
        {
            const bool canOpen = ! italic && word.isEmpty()
                                 && i + 1 < text.length()
                                 && text[i + 1] != ' ' && text[i + 1] != '*';
            const bool canClose = italic
                                  && (i + 1 >= text.length() || ! juce::CharacterFunctions::isLetterOrDigit (text[i + 1]));

            if (canOpen || canClose)
            {
                flush();
                italic = ! italic;
                ++i;
                continue;
            }
        }

        if (character == ' ' || character == '\t')
        {
            flush();
            ++i;
            continue;
        }

        if (word.isEmpty())
        {
            int consumed = 0;
            const auto chip = matchRegionChip (text.substring (i), consumed);

            if (chip.isNotEmpty())
            {
                flush();
                Token item;
                item.type = Token::Type::chip;
                item.text = chip;
                tokens.push_back (item);
                i += consumed;
                continue;
            }
        }

        word << character;
        ++i;
    }

    flush();
}

std::vector<ComposerComponent::Block> ComposerComponent::parseBlocks (const juce::String& markdown) const
{
    ++composerTranscriptCounters().parseBlocksCalls;

    std::vector<Block> blocks;

    juce::StringArray lines;
    lines.addLines (markdown.replace ("\r\n", "\n").replace ("\r", "\n"));

    bool inFence = false;
    juce::String fenceBuffer;

    for (const auto& rawLine : lines)
    {
        const auto line = rawLine.trimEnd();
        const auto trimmed = line.trimStart();

        if (trimmed.startsWith ("```"))
        {
            if (inFence)
            {
                blocks.push_back ({ Block::Kind::codeBlock, fenceBuffer.trimEnd(), {} });
                fenceBuffer.clear();
                inFence = false;
            }
            else
            {
                inFence = true;
                fenceBuffer.clear();
            }

            continue;
        }

        if (inFence)
        {
            fenceBuffer << line << "\n";
            continue;
        }

        if (trimmed.isEmpty())
            continue;

        if (trimmed.startsWith (">"))
        {
            auto text = trimmed.substring (1);

            if (text.startsWithChar (' '))
                text = text.substring (1);

            blocks.push_back ({ Block::Kind::quote, text, {} });
            continue;
        }

        if (trimmed.startsWithChar ('#'))
        {
            int hashes = 0;

            while (hashes < trimmed.length() && trimmed[hashes] == '#')
                ++hashes;

            if (hashes <= 6 && hashes < trimmed.length() && trimmed[hashes] == ' ')
            {
                blocks.push_back ({ Block::Kind::heading, trimmed.substring (hashes + 1).trim(), {} });
                continue;
            }
        }

        if (trimmed.startsWith ("---") && trimmed.retainCharacters ("-").length() == trimmed.length())
        {
            blocks.push_back ({ Block::Kind::rule, {}, {} });
            continue;
        }

        if (trimmed.startsWith ("- ") || trimmed.startsWith ("* ") || trimmed.startsWith ("+ "))
        {
            blocks.push_back ({ Block::Kind::bulletItem,
                                trimmed.substring (2).trim(),
                                juce::String::charToString (static_cast<juce::juce_wchar> (0x2022)) });
            continue;
        }

        // Numbered list item such as "1. text" or "12. text".
        {
            int d = 0;

            while (d < trimmed.length() && juce::CharacterFunctions::isDigit (trimmed[d]))
                ++d;

            if (d >= 1 && d <= 2 && d + 1 < trimmed.length()
                && trimmed[d] == '.' && trimmed[d + 1] == ' ')
            {
                blocks.push_back ({ Block::Kind::numberedItem,
                                    trimmed.substring (d + 2).trim(),
                                    trimmed.substring (0, d + 1) });
                continue;
            }
        }

        blocks.push_back ({ Block::Kind::paragraph, trimmed, {} });
    }

    if (inFence && fenceBuffer.trim().isNotEmpty())
        blocks.push_back ({ Block::Kind::codeBlock, fenceBuffer.trimEnd(), {} });

    return blocks;
}

//==============================================================================
// Rendering
//==============================================================================

void ComposerComponent::paintTranscript (juce::Graphics& g)
{
    const int width = transcript != nullptr ? transcript->getWidth() : getWidth();

    // A partial repaint of the working card keeps the existing hit targets.
    const bool workingCardOnlyRepaint = turnRunning && streamingAgentIndex < 0
                                        && ! workingCardRect.isEmpty()
                                        && workingCardRect.contains (g.getClipBounds());

    if (! workingCardOnlyRepaint)
        transcriptHits.clear();

    renderTranscript (&g, width);
}

int ComposerComponent::renderTranscript (juce::Graphics* g, int width)
{
    ++composerTranscriptCounters().renderTranscriptPasses;

    int y = px (norma::core::space::s12);

    if (items.empty() && ! askOpen && ! turnRunning)
        return renderEmptyState (g, width, y);

    ensureItemLayoutCaches();

    const int gap = px (norma::core::space::s12);
    const juce::Rectangle<int> clipBounds = g != nullptr ? g->getClipBounds() : juce::Rectangle<int>();

    for (int i = 0; i < static_cast<int> (items.size()); ++i)
    {
        const auto& item = items[static_cast<std::size_t> (i)];
        const int height = measureItemHeight (item, i, width);

        if (g != nullptr)
        {
            // U4-06: skip items outside the visible clip; a long transcript only paints what is on screen.
            const juce::Rectangle<int> itemBounds (0, y, width, height);

            if (itemBounds.intersects (clipBounds))
            {
                ++composerTranscriptCounters().paintedItems;
                renderItem (g, item, i, y, width);
            }
        }

        y += height + gap;
    }

    if (turnRunning && streamingAgentIndex < 0)
    {
        const int pagePad = px (norma::core::space::s12);
        const int contentWidth = juce::jmax (1, width - 2 * pagePad);
        const int cardHeight = px (norma::core::size::controlLg + norma::core::space::s4);
        const juce::Rectangle<int> cardBounds (pagePad, y, contentWidth, cardHeight);

        if (g == nullptr || cardBounds.intersects (clipBounds))
            y += renderWorkingCard (g, y, width);
        else
            y += cardHeight;

        y += gap;
    }

    return y;
}

void ComposerComponent::ensureItemLayoutCaches()
{
    if (itemLayoutCaches.size() < items.size())
        itemLayoutCaches.resize (items.size());
}

const std::vector<ComposerComponent::Block>& ComposerComponent::blocksForItem (int index, const Item& item)
{
    ensureItemLayoutCaches();
    auto& cache = itemLayoutCaches[static_cast<std::size_t> (index)];

    if (! cache.blocksValid
        || cache.blocksRevision != item.revision
        || cache.blocksTextLength != item.text.length())
    {
        cache.blocks = parseBlocks (item.text);
        cache.blocksRevision = item.revision;
        cache.blocksTextLength = item.text.length();
        cache.blocksValid = true;
    }

    return cache.blocks;
}

int ComposerComponent::measureItemHeight (const Item& item, int index, int width)
{
    ensureItemLayoutCaches();
    auto& cache = itemLayoutCaches[static_cast<std::size_t> (index)];
    const int textLength = item.text.length();

    for (const auto& entry : cache.heights)
        if (entry.valid && entry.width == width && entry.revision == item.revision
            && entry.textLength == textLength)
            return entry.height;

    ++composerTranscriptCounters().itemMeasurements;
    composerTranscriptCounters().lastMeasuredItemIndex = index;

    const int height = renderItem (nullptr, item, index, 0, width);

    int slot = -1;

    for (int i = 0; i < 2; ++i)
        if (cache.heights[i].valid && cache.heights[i].width == width)
            slot = i;

    if (slot < 0)
    {
        slot = cache.nextHeightSlot;
        cache.nextHeightSlot = (cache.nextHeightSlot + 1) % 2;
    }

    cache.heights[slot] = { true, width, item.revision, textLength, height };
    return height;
}

void ComposerComponent::drainTranscriptDeltas()
{
    if (! transcriptDirty)
        return;

    transcriptDirty = false;
    ++composerTranscriptCounters().deltaDrains;
    computeTranscriptSize();
    scrollIfPinned();
    repaint (transcriptAreaRect);
}

int ComposerComponent::renderWorkingCard (juce::Graphics* g, int y, int width)
{
    const auto& t = laf.theme();
    const int pagePad = px (norma::core::space::s12);
    const int contentWidth = juce::jmax (1, width - 2 * pagePad);
    const int cardHeight = px (norma::core::size::controlLg + norma::core::space::s4);

    if (g != nullptr)
    {
        const juce::Rectangle<float> card (static_cast<float> (pagePad), static_cast<float> (y),
                                           static_cast<float> (contentWidth), static_cast<float> (cardHeight));
        g->setColour (token (t.surface_overlay));
        g->fillRoundedRectangle (card, norma::core::radius::lg);
        g->setColour (token (t.line_divider));
        g->drawRoundedRectangle (card.reduced (0.5f), norma::core::radius::lg, norma::core::border::width);

        const float pulse = 0.55f + 0.45f * std::sin (thinkingPulsePhase);
        const int dotSize = px (norma::core::space::s8);
        const float dotX = card.getX() + px (norma::core::space::s12);
        const float dotY = card.getCentreY() - static_cast<float> (dotSize) * 0.5f;
        g->setColour (token (t.status_working).withAlpha (pulse));
        g->fillEllipse (dotX, dotY, static_cast<float> (dotSize), static_cast<float> (dotSize));

        const auto elapsed = formatElapsedText (bridge.getActiveTurnElapsedSeconds());
        const auto label = entityLabel() + " is thinking... (" + elapsed + ")";
        const auto meta = laf.makeFont (norma::core::text::label);
        const int hintWidth = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (meta, "Esc to cancel")))
                              + px (norma::core::space::s8);

        auto row = card.toNearestInt().reduced (px (norma::core::space::s12), 0);
        row.removeFromLeft (dotSize + px (norma::core::space::s8));
        auto hintRect = row.removeFromRight (juce::jmin (hintWidth, row.getWidth() / 2));

        g->setColour (token (t.text_tertiary));
        g->setFont (meta);
        g->drawText ("Esc to cancel", hintRect, juce::Justification::centredRight, true);

        g->setColour (token (t.text_secondary));
        g->setFont (laf.makeFont (norma::core::text::body));
        g->drawText (label, row, juce::Justification::centredLeft, true);
    }

    return cardHeight;
}

int ComposerComponent::renderEmptyState (juce::Graphics* g, int width, int y)
{
    const auto& t = laf.theme();
    const int pagePad = px (norma::core::space::s12);
    const int contentWidth = juce::jmax (1, width - 2 * pagePad);
    const auto name = entityLabel();

    juce::String line;

    switch (mode)
    {
        case Mode::readOnly:  line = name + " is listening in read-only mode."; break;
        case Mode::readWrite: line = name + " can change the session in read-write mode."; break;
        case Mode::stopped:   line = name + " is stopped."; break;
    }

    int dy = renderWrapped (g, line, laf.makeFont (norma::core::text::label), token (t.text_tertiary),
                            pagePad, y, contentWidth);
    dy += px (norma::core::space::s12);

    const juce::StringArray examples {
        "Give me a bassline for bars 1 to 8",
        "Tighten the timing of the drum take",
        "Balance the lead vocal against the mix"
    };

    const int rowHeight = px (norma::core::size::controlMd);
    const auto mouse = transcript != nullptr ? transcript->getMouseXYRelative().toFloat()
                                             : juce::Point<float> (-1000.0f, -1000.0f);

    for (const auto& example : examples)
    {
        const juce::Rectangle<int> row (pagePad, y + dy, contentWidth, rowHeight);

        if (g != nullptr)
        {
            if (row.toFloat().contains (mouse))
            {
                g->setColour (token (t.state_hover));
                g->fillRoundedRectangle (row.toFloat(), norma::core::radius::sm);
            }

            g->setColour (token (t.text_secondary));
            g->setFont (laf.makeFont (norma::core::text::body));
            g->drawText (example, row.reduced (px (norma::core::space::s8), 0),
                         juce::Justification::centredLeft, true);
        }

        if (g != nullptr)
            transcriptHits.push_back ({ HitTarget::Kind::example, row.toFloat(), example, -1 });

        dy += rowHeight;
    }

    return dy;
}

int ComposerComponent::renderItem (juce::Graphics* g, const Item& item, int index, int y, int width)
{
    const auto& t = laf.theme();
    const int pagePad = px (norma::core::space::s12);
    const int contentWidth = juce::jmax (1, width - 2 * pagePad);
    const auto mouse = transcript != nullptr ? transcript->getMouseXYRelative().toFloat()
                                             : juce::Point<float> (-1000.0f, -1000.0f);
    const auto metaFont = laf.makeFont (norma::core::text::label);
    const int headerHeight = px (norma::core::text::label.lineHeight);
    const int copyPad = px (norma::core::space::s6);
    const bool isCopied = (copiedItemIndex == index && nowMs() < copiedUntilMs);
    const auto copyLabel = isCopied ? juce::String ("Copied") : juce::String ("Copy");
    const int copyW = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (metaFont, copyLabel))) + 2 * copyPad;

    switch (item.kind)
    {
        case ItemKind::user:
        {
            const int cardPad = px (norma::core::space::s12);
            const int bodyLineH = px (norma::core::font::lineHeight::lg);
            const int cardMax = juce::jmax (120, static_cast<int> (static_cast<float> (contentWidth) * 0.84f));
            const int textWidth = juce::jmax (60, cardMax - 2 * cardPad);
            const auto font = laf.makeFont (norma::core::text::body);
            const auto headerText = juce::String ("You")
                                    + (item.timestamp.isNotEmpty() ? dotSeparator() + item.timestamp : juce::String());
            const int minHeaderW = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (metaFont, headerText)))
                                   + copyW + px (norma::core::space::s12) + 2 * cardPad;

            int widest = 0;
            const int textHeight = renderWrapped (nullptr, item.text, font, token (t.text_primary),
                                                  0, 0, textWidth, &widest, bodyLineH);
            const int cardWidth = juce::jmin (cardMax,
                                              juce::jmax (juce::jmax (cardMax / 2, minHeaderW),
                                                          static_cast<int> (std::ceil (widest)) + 2 * cardPad + 4));
            const int cardHeight = cardPad + headerHeight + px (norma::core::space::s4) + textHeight + cardPad;
            const int bx = width - pagePad - cardWidth;
            const juce::Rectangle<float> card (static_cast<float> (bx), static_cast<float> (y),
                                               static_cast<float> (cardWidth), static_cast<float> (cardHeight));
            const juce::Rectangle<float> copyRect (card.getRight() - cardPad - copyW,
                                                   card.getY() + cardPad - 1.0f,
                                                   static_cast<float> (copyW),
                                                   static_cast<float> (headerHeight + 2));

            if (g != nullptr)
            {
                g->setColour (token (t.surface_raised).overlaidWith (token (t.accent_fill).withAlpha (0.16f)));
                g->fillRoundedRectangle (card, norma::core::radius::lg);
                g->setColour (token (t.accent_fill).withAlpha (0.42f));
                g->drawRoundedRectangle (card.reduced (0.5f), norma::core::radius::lg, norma::core::border::width);

                g->setFont (metaFont);
                g->setColour (token (t.text_tertiary));
                g->drawText (headerText,
                             bx + cardPad, y + cardPad,
                             juce::jmax (1, cardWidth - 2 * cardPad - copyW - px (norma::core::space::s4)),
                             headerHeight, juce::Justification::centredLeft, true);

                if (card.contains (mouse) || isCopied)
                {
                    if (copyRect.contains (mouse))
                    {
                        g->setColour (token (t.state_hover));
                        g->fillRoundedRectangle (copyRect, norma::core::radius::xs);
                    }

                    g->setColour (token (isCopied ? t.status_done : t.text_tertiary));
                    g->drawText (copyLabel, copyRect.toNearestInt(), juce::Justification::centred, false);
                }

                renderWrapped (g, item.text, font, token (t.text_primary),
                               bx + cardPad, y + cardPad + headerHeight + px (norma::core::space::s4),
                               cardWidth - 2 * cardPad, nullptr, bodyLineH);
                transcriptHits.push_back ({ HitTarget::Kind::copyMessage, copyRect, item.text, index });
            }

            return cardHeight;
        }

        case ItemKind::agent:
        {
            const int cardPad = px (norma::core::space::s12);
            const int stripePad = px (norma::core::space::s4);
            const int bodyX = pagePad + cardPad + stripePad;
            const int bodyWidth = juce::jmax (40, contentWidth - 2 * cardPad - stripePad);
            const auto& blocks = blocksForItem (index, item);
            const int mdHeight = renderMarkdown (nullptr, item.text, bodyX, 0, bodyWidth, index,
                                                 token (item.proactive ? t.text_secondary : t.text_primary),
                                                 &blocks);
            const int actionsHeight = item.showActions ? (px (norma::core::space::s6) + px (norma::core::size::controlSm)) : 0;
            const int cardHeight = cardPad + headerHeight + px (norma::core::space::s6) + mdHeight + actionsHeight + cardPad;

            const juce::Rectangle<float> card (static_cast<float> (pagePad), static_cast<float> (y),
                                               static_cast<float> (contentWidth), static_cast<float> (cardHeight));
            const juce::Rectangle<float> copyRect (card.getRight() - cardPad - copyW,
                                                   card.getY() + cardPad - 1.0f,
                                                   static_cast<float> (copyW),
                                                   static_cast<float> (headerHeight + 2));

            if (g != nullptr)
            {
                g->setColour (token (item.proactive ? t.surface_sunken : t.surface_overlay));
                g->fillRoundedRectangle (card, norma::core::radius::lg);
                g->setColour (token (t.line_divider));
                g->drawRoundedRectangle (card.reduced (0.5f), norma::core::radius::lg, norma::core::border::width);

                g->setColour (token (item.proactive ? t.text_tertiary : t.accent_fill));
                g->fillRoundedRectangle (card.getX() + norma::core::border::width,
                                         card.getY() + px (norma::core::space::s8),
                                         norma::core::border::width * 2.5f,
                                         juce::jmax (2.0f * norma::core::space::s4,
                                                     card.getHeight() - 2.0f * px (norma::core::space::s8)),
                                         norma::core::border::width * 1.25f);

                int hx = bodyX;
                const int headerY = y + cardPad;

                if (item.proactive)
                {
                    const auto badgeText = juce::String ("Desk Note");
                    const int badgeW = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (metaFont, badgeText)))
                                       + px (norma::core::space::s12);
                    const juce::Rectangle<float> badge (static_cast<float> (hx), static_cast<float> (headerY),
                                                        static_cast<float> (badgeW), static_cast<float> (headerHeight));
                    g->setColour (token (t.surface_raised));
                    g->fillRoundedRectangle (badge, norma::core::radius::xs);
                    g->setColour (token (t.text_secondary));
                    g->setFont (metaFont);
                    g->drawText (badgeText, badge.toNearestInt(), juce::Justification::centred, false);
                    hx += badgeW + px (norma::core::space::s6);
                }

                const auto sender = entityLabel();
                const auto strongMeta = laf.makeFont (norma::core::text::label);
                const int senderW = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (strongMeta, sender))) + 2;
                const int maxHeaderRight = static_cast<int> (copyRect.getX()) - px (norma::core::space::s4);

                g->setFont (strongMeta);
                g->setColour (token (item.proactive ? t.text_secondary : t.accent_text));
                g->drawText (sender, hx, headerY, juce::jmax (1, juce::jmin (senderW, maxHeaderRight - hx)),
                             headerHeight, juce::Justification::centredLeft, true);
                hx += senderW;

                if (item.timestamp.isNotEmpty() && hx < maxHeaderRight)
                {
                    g->setColour (token (t.text_tertiary));
                    g->drawText (dotSeparator() + item.timestamp, hx, headerY,
                                 juce::jmax (1, maxHeaderRight - hx), headerHeight,
                                 juce::Justification::centredLeft, true);
                }

                if (card.contains (mouse) || isCopied)
                {
                    if (copyRect.contains (mouse))
                    {
                        g->setColour (token (t.state_hover));
                        g->fillRoundedRectangle (copyRect, norma::core::radius::xs);
                    }

                    g->setFont (metaFont);
                    g->setColour (token (isCopied ? t.status_done : t.text_tertiary));
                    g->drawText (copyLabel, copyRect.toNearestInt(), juce::Justification::centred, false);
                }

                transcriptHits.push_back ({ HitTarget::Kind::copyMessage, copyRect, item.text, index });

                const int bodyY = headerY + headerHeight + px (norma::core::space::s6);
                renderMarkdown (g, item.text, bodyX, bodyY, bodyWidth, index,
                                token (item.proactive ? t.text_secondary : t.text_primary), &blocks);

                if (item.showActions)
                    renderActionStrip (g, item, index, bodyX, bodyY + mdHeight + px (norma::core::space::s6), bodyWidth);
            }
            else
            {
                const int bodyY = y + cardPad + headerHeight + px (norma::core::space::s6);
                renderMarkdown (nullptr, item.text, bodyX, bodyY, bodyWidth, index,
                                token (item.proactive ? t.text_secondary : t.text_primary), &blocks);
            }

            return cardHeight;
        }

        case ItemKind::toolGroup:
        {
            const int pad = px (norma::core::space::s8);
            const int rowHeight = px (norma::core::size::controlSm);
            const int count = item.tools.size();
            const auto summary = item.running
                                     ? (count == 0 ? juce::String ("Running studio tool...")
                                                   : juce::String ("Running ") + juce::String (count)
                                                         + (count == 1 ? " studio tool" : " studio tools"))
                                     : ("Used " + juce::String (count)
                                        + (count == 1 ? " studio tool" : " studio tools"));

            const int lineHeight = px (norma::core::text::label.lineHeight);
            const int expandedHeight = item.expanded ? (count * lineHeight + px (norma::core::space::s4)) : 0;
            const int cardHeight = rowHeight + expandedHeight + px (norma::core::space::s4);
            const juce::Rectangle<float> card (static_cast<float> (pagePad), static_cast<float> (y),
                                               static_cast<float> (contentWidth), static_cast<float> (cardHeight));
            const juce::Rectangle<int> headerRow (pagePad + pad, y + 2, juce::jmax (1, contentWidth - 2 * pad), rowHeight);

            if (g != nullptr)
            {
                g->setColour (token (card.contains (mouse) ? t.surface_overlay : t.surface_chrome));
                g->fillRoundedRectangle (card, norma::core::radius::md);
                g->setColour (token (t.line_divider));
                g->drawRoundedRectangle (card.reduced (0.5f), norma::core::radius::md, norma::core::border::width);

                juce::Path chevron;
                const float cx = static_cast<float> (headerRow.getX()) + 4.0f;
                const float cy = static_cast<float> (headerRow.getCentreY());

                if (item.expanded)
                {
                    chevron.startNewSubPath (cx - 3.0f, cy - 2.0f);
                    chevron.lineTo (cx, cy + 2.0f);
                    chevron.lineTo (cx + 3.0f, cy - 2.0f);
                }
                else
                {
                    chevron.startNewSubPath (cx - 2.0f, cy - 3.0f);
                    chevron.lineTo (cx + 2.0f, cy);
                    chevron.lineTo (cx - 2.0f, cy + 3.0f);
                }

                g->setColour (token (t.text_tertiary));
                g->strokePath (chevron, juce::PathStrokeType (norma::core::border::width
                                                              + norma::core::focus::offset * 0.5f));

                g->setFont (metaFont);
                g->setColour (token (item.running ? t.status_working : t.text_secondary));
                g->drawText (summary,
                             headerRow.getX() + px (norma::core::space::s12), headerRow.getY(),
                             juce::jmax (1, headerRow.getWidth() - px (norma::core::space::s12)), rowHeight,
                             juce::Justification::centredLeft, true);

                transcriptHits.push_back ({ HitTarget::Kind::toolGroup, card, {}, index });

                if (item.expanded)
                {
                    int rowY = headerRow.getBottom();

                    for (int i = 0; i < count; ++i)
                    {
                        auto text = item.tools[i];
                        const bool isBlocked = i < item.toolBlocked.size() && item.toolBlocked[i];

                        if (i < item.summaries.size() && item.summaries[i].isNotEmpty())
                            text += dotSeparator() + item.summaries[i];

                        g->setFont (metaFont);
                        g->setColour (token (isBlocked ? t.status_blocked : t.text_tertiary));
                        g->drawText (text,
                                     headerRow.getX() + px (norma::core::space::s12), rowY,
                                     juce::jmax (1, headerRow.getWidth() - px (norma::core::space::s12)), lineHeight,
                                     juce::Justification::centredLeft, true);
                        rowY += lineHeight;
                    }
                }
            }

            return cardHeight;
        }

        case ItemKind::notice:
        {
            const int cardPad = px (norma::core::space::s12);
            const int stripePad = px (norma::core::space::s4);
            const int retryW = item.retryable
                                   ? static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (metaFont, "Retry")))
                                         + px (norma::core::space::s16)
                                   : 0;
            const int innerWidth = juce::jmax (40, contentWidth - 2 * cardPad - stripePad
                                                       - (retryW > 0 ? retryW + px (norma::core::space::s8) : 0));
            const auto colour = item.failed ? token (t.status_failed) : token (t.text_secondary);
            const int textHeight = renderWrapped (nullptr, item.text, metaFont, colour,
                                                  0, 0, innerWidth, nullptr, px (norma::core::text::label.lineHeight));
            const int cardHeight = juce::jmax (px (norma::core::size::controlLg), textHeight + 2 * px (norma::core::space::s8));

            if (g != nullptr)
            {
                const juce::Rectangle<float> card (static_cast<float> (pagePad), static_cast<float> (y),
                                                   static_cast<float> (contentWidth), static_cast<float> (cardHeight));
                g->setColour (token (t.surface_overlay));
                g->fillRoundedRectangle (card, norma::core::radius::md);
                g->setColour (token (t.line_divider));
                g->drawRoundedRectangle (card.reduced (0.5f), norma::core::radius::md, norma::core::border::width);

                g->setColour (token (item.failed ? t.status_failed : t.line_edge));
                g->fillRoundedRectangle (card.getX() + norma::core::border::width,
                                         card.getY() + norma::core::space::s4,
                                         norma::core::border::width * 2.5f,
                                         juce::jmax (norma::core::space::s4,
                                                     card.getHeight() - norma::core::space::s8),
                                         norma::core::border::width * 1.25f);

                renderWrapped (g, item.text, metaFont, colour,
                               pagePad + cardPad + stripePad,
                               y + px (norma::core::space::s8),
                               innerWidth, nullptr, px (norma::core::text::label.lineHeight));

                if (item.retryable)
                {
                    const int retryH = px (norma::core::size::controlSm);
                    const juce::Rectangle<float> retryRect (card.getRight() - cardPad - retryW,
                                                            card.getCentreY() - retryH * 0.5f,
                                                            static_cast<float> (retryW),
                                                            static_cast<float> (retryH));
                    g->setColour (token (retryRect.contains (mouse) ? t.state_hover : t.surface_raised));
                    g->fillRoundedRectangle (retryRect, pillRadius (retryRect));
                    g->setColour (token (t.accent_text).withAlpha (0.6f));
                    g->drawRoundedRectangle (retryRect.reduced (0.5f), pillRadius (retryRect), norma::core::border::width);
                    g->setColour (token (t.accent_text));
                    g->setFont (metaFont);
                    g->drawText ("Retry", retryRect.toNearestInt(), juce::Justification::centred, false);
                    transcriptHits.push_back ({ HitTarget::Kind::retryTurn, retryRect, "Retry", index });
                }
            }

            return cardHeight;
        }
    }

    return px (norma::core::text::body.lineHeight);
}

int ComposerComponent::renderActionStrip (juce::Graphics* g, const Item& item, int index, int x, int y, int width)
{
    juce::ignoreUnused (item);

    const auto& t = laf.theme();
    const int rowHeight = px (norma::core::size::controlSm);
    const int pad = px (norma::core::space::s6);
    const auto font = laf.makeFont (norma::core::text::label);
    const auto mouse = transcript != nullptr ? transcript->getMouseXYRelative().toFloat()
                                             : juce::Point<float> (-1000.0f, -1000.0f);

    const juce::StringArray actions { "Toggle A/B", "Undo Pass", "Loop Changed Bars" };

    int cursorX = x;

    for (const auto& action : actions)
    {
        const int textWidth = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, action)));
        const int buttonWidth = juce::jmin (textWidth + 2 * pad, juce::jmax (1, x + width - cursorX));

        if (buttonWidth <= pad)
            break;

        const juce::Rectangle<float> button (static_cast<float> (cursorX), static_cast<float> (y),
                                             static_cast<float> (buttonWidth), static_cast<float> (rowHeight));

        if (g != nullptr)
        {
            if (button.contains (mouse))
            {
                g->setColour (token (t.state_hover));
                g->fillRoundedRectangle (button, norma::core::radius::sm);
            }

            g->setColour (token (t.line_edge));
            g->drawRoundedRectangle (button.reduced (0.5f), norma::core::radius::sm, norma::core::border::width);

            g->setColour (token (t.accent_text));
            g->setFont (font);
            g->drawText (action, button.toNearestInt().reduced (pad, 0),
                         juce::Justification::centredLeft, true);
        }

        if (g != nullptr)
            transcriptHits.push_back ({ HitTarget::Kind::action, button, action, index });

        cursorX += buttonWidth + px (norma::core::space::s4);
    }

    return rowHeight;
}

int ComposerComponent::renderMarkdown (juce::Graphics* g, const juce::String& markdown, int x, int y, int width,
                                       int itemIndex, juce::Colour bodyColour,
                                       const std::vector<Block>* cachedBlocks)
{
    const auto& t = laf.theme();
    std::vector<Block> parsed;

    if (cachedBlocks == nullptr)
    {
        parsed = parseBlocks (markdown);
        cachedBlocks = &parsed;
    }

    const auto& blocks = *cachedBlocks;
    int dy = 0;

    for (std::size_t bi = 0; bi < blocks.size(); ++bi)
    {
        const auto& block = blocks[bi];

        switch (block.kind)
        {
            case Block::Kind::heading:
                dy += renderWrapped (g, block.text, laf.makeFont (norma::core::text::heading),
                                     token (t.text_primary), x, y + dy, width);
                break;

            case Block::Kind::quote:
            {
                const int indent = px (norma::core::space::s12);
                const int quoteHeight = renderWrapped (g, block.text, laf.makeFont (norma::core::text::body),
                                                       token (t.text_secondary),
                                                       x + indent, y + dy, juce::jmax (1, width - indent),
                                                       nullptr, px (norma::core::font::lineHeight::lg));

                if (g != nullptr)
                {
                    g->setColour (token (t.line_edge));
                    g->fillRect (juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y + dy),
                                                         norma::core::border::width * 2.0f,
                                                         static_cast<float> (quoteHeight)));
                }

                dy += quoteHeight;
                break;
            }

            case Block::Kind::codeBlock:
            {
                const int pad = px (norma::core::space::s8);
                const auto monoFont = laf.makeFont (norma::core::text::label, true);
                const int codeLineH = px (norma::core::text::label.lineHeight) + 2;
                const int codeW = juce::jmax (40, width - 2 * pad);
                const int codeHeight = renderWrapped (nullptr, block.text, monoFont, token (t.text_primary),
                                                      0, 0, codeW, nullptr, codeLineH);
                const int boxHeight = codeHeight + 2 * pad;

                if (g != nullptr)
                {
                    const juce::Rectangle<float> box (static_cast<float> (x), static_cast<float> (y + dy),
                                                      static_cast<float> (width), static_cast<float> (boxHeight));
                    g->setColour (token (t.surface_sunken));
                    g->fillRoundedRectangle (box, norma::core::radius::sm);
                    g->setColour (token (t.line_divider));
                    g->drawRoundedRectangle (box.reduced (0.5f), norma::core::radius::sm, norma::core::border::width);
                    renderWrapped (g, block.text, monoFont, token (t.text_primary),
                                   x + pad, y + dy + pad, codeW, nullptr, codeLineH);
                }

                dy += boxHeight;
                break;
            }

            case Block::Kind::bulletItem:
            case Block::Kind::numberedItem:
            {
                const int markerW = block.kind == Block::Kind::numberedItem
                                        ? px (norma::core::space::s20)
                                        : px (norma::core::space::s16);
                const int flowW = juce::jmax (24, width - markerW);
                const int lineH = px (norma::core::font::lineHeight::lg);

                if (g != nullptr)
                {
                    g->setColour (token (block.kind == Block::Kind::numberedItem ? t.accent_text : t.text_tertiary));
                    g->setFont (laf.makeFont (norma::core::text::body));
                    g->drawText (block.marker, x, y + dy, markerW - px (norma::core::space::s4), lineH,
                                 juce::Justification::centredLeft, false);
                }

                dy += renderFlow (g, block.text, x + markerW, y + dy, flowW, bodyColour, true, itemIndex);
                break;
            }

            case Block::Kind::rule:
                if (g != nullptr)
                {
                    g->setColour (token (t.line_divider));
                    g->fillRect (juce::Rectangle<float> (static_cast<float> (x),
                                                         static_cast<float> (y + dy + px (norma::core::space::s4)),
                                                         static_cast<float> (width),
                                                         norma::core::border::width));
                }

                dy += px (norma::core::space::s8);
                break;

            case Block::Kind::paragraph:
                dy += renderFlow (g, block.text, x, y + dy, width, bodyColour, true, itemIndex);
                break;
        }

        if (bi + 1 < blocks.size())
        {
            const bool compactList = (block.kind == Block::Kind::bulletItem || block.kind == Block::Kind::numberedItem)
                                     && (blocks[bi + 1].kind == Block::Kind::bulletItem || blocks[bi + 1].kind == Block::Kind::numberedItem);
            dy += px (compactList ? norma::core::space::s4 : norma::core::space::s8);
        }
    }

    return dy;
}

int ComposerComponent::renderFlow (juce::Graphics* g, const juce::String& text, int x, int y, int width,
                                   juce::Colour colour, bool chipsClickable, int itemIndex)
{
    const auto& t = laf.theme();
    const int lineHeight = px (norma::core::font::lineHeight::lg);
    const int chipHeight = juce::jmax (px (norma::core::text::label.lineHeight),
                                       lineHeight - px (norma::core::space::s4));

    std::vector<Token> rawTokens;
    tokenize (text, rawTokens);

    if (rawTokens.empty())
        return lineHeight;

    // Split any unspaced token wider than width so long URLs or IDs wrap instead of clipping.
    std::vector<Token> tokens;
    tokens.reserve (rawTokens.size());
    const float maxW = static_cast<float> (juce::jmax (24, width));

    for (auto& rawTok : rawTokens)
    {
        rawTok.width = measureToken (rawTok);

        if (rawTok.type == Token::Type::word && rawTok.width > maxW && rawTok.text.length() > 1)
        {
            const auto f = fontFor (rawTok);
            const float extra = rawTok.code ? (2.0f * px (norma::core::space::s4) + 2.0f) : 0.0f;
            juce::String chunk;

            for (int ci = 0; ci < rawTok.text.length(); ++ci)
            {
                const auto candidate = chunk + juce::String::charToString (rawTok.text[ci]);
                const float candW = juce::GlyphArrangement::getStringWidth (f, candidate) + extra;

                if (chunk.isNotEmpty() && candW > maxW)
                {
                    Token sub = rawTok;
                    sub.text = chunk;
                    sub.width = juce::GlyphArrangement::getStringWidth (f, sub.text) + extra;
                    tokens.push_back (std::move (sub));
                    chunk = juce::String::charToString (rawTok.text[ci]);
                }
                else
                {
                    chunk = candidate;
                }
            }

            if (chunk.isNotEmpty())
            {
                Token sub = rawTok;
                sub.text = chunk;
                sub.width = juce::GlyphArrangement::getStringWidth (f, sub.text) + extra;
                tokens.push_back (std::move (sub));
            }
        }
        else
        {
            tokens.push_back (std::move (rawTok));
        }
    }

    const float spaceWidth = juce::GlyphArrangement::getStringWidth (laf.makeFont (norma::core::text::body), " ");

    struct Placed {
        const Token* token;
        float x;
        int line;
    };

    std::vector<Placed> placed;
    float lineX = 0.0f;
    int line = 0;

    for (const auto& item : tokens)
    {
        if (lineX > 0.0f && lineX + item.width > static_cast<float> (width))
        {
            ++line;
            lineX = 0.0f;
        }

        placed.push_back ({ &item, lineX, line });
        lineX += item.width + spaceWidth;
    }

    const int height = (line + 1) * lineHeight;

    if (g == nullptr)
        return height;

    const auto mouse = transcript != nullptr ? transcript->getMouseXYRelative().toFloat()
                                             : juce::Point<float> (-1000.0f, -1000.0f);

    for (std::size_t pi = 0; pi < placed.size();)
    {
        const auto& entry = placed[pi];
        const int top = y + entry.line * lineHeight;
        const float left = static_cast<float> (x) + entry.x;

        if (entry.token->type == Token::Type::chip)
        {
            const juce::Rectangle<float> chip (left,
                                               static_cast<float> (top) + (lineHeight - chipHeight) * 0.5f,
                                               entry.token->width,
                                               static_cast<float> (chipHeight));

            g->setColour (token (chipsClickable && chip.contains (mouse) ? t.state_hover : t.surface_raised));
            g->fillRoundedRectangle (chip, pillRadius (chip));

            g->setColour (token (t.line_edge));
            g->drawRoundedRectangle (chip.reduced (0.5f), pillRadius (chip), norma::core::border::width);

            g->setColour (token (t.accent_text));
            g->setFont (laf.makeFont (norma::core::text::label));
            g->drawText (entry.token->text, chip.toNearestInt(), juce::Justification::centred, false);

            if (chipsClickable)
                transcriptHits.push_back ({ HitTarget::Kind::region, chip, entry.token->text, itemIndex });

            ++pi;
            continue;
        }

        if (entry.token->code)
        {
            const juce::Rectangle<float> pill (left,
                                               static_cast<float> (top) + (lineHeight - chipHeight) * 0.5f,
                                               entry.token->width,
                                               static_cast<float> (chipHeight));
            g->setColour (token (t.surface_raised));
            g->fillRoundedRectangle (pill, norma::core::radius::xs);
            g->setColour (token (t.line_divider));
            g->drawRoundedRectangle (pill.reduced (0.5f), norma::core::radius::xs, norma::core::border::width);
            g->setColour (token (t.accent_text));
            g->setFont (fontFor (*entry.token));
            g->drawText (entry.token->text, pill.toNearestInt(), juce::Justification::centred, false);
            ++pi;
            continue;
        }

        // Batch adjacent word tokens on the same line and style for cleaner kerning.
        juce::String runText = entry.token->text;
        float runEnd = entry.x + entry.token->width;
        std::size_t pj = pi + 1;

        while (pj < placed.size())
        {
            const auto& next = placed[pj];

            if (next.line != entry.line || next.token->type != Token::Type::word
                || next.token->code || next.token->bold != entry.token->bold
                || next.token->italic != entry.token->italic)
                break;

            runText << " " << next.token->text;
            runEnd = next.x + next.token->width;
            ++pj;
        }

        g->setColour (colour);
        g->setFont (fontFor (*entry.token));
        g->drawText (runText,
                     juce::Rectangle<int> (juce::roundToInt (left), top,
                                           juce::jmax (1, static_cast<int> (std::ceil (runEnd - entry.x)) + 4),
                                           lineHeight),
                     juce::Justification::centredLeft, false);
        pi = pj;
    }

    return height;
}

int ComposerComponent::renderWrapped (juce::Graphics* g, const juce::String& text, const juce::Font& font,
                                      juce::Colour colour, int x, int y, int width, int* widestLine,
                                      int customLineHeight)
{
    const int lineHeight = customLineHeight > 0 ? customLineHeight : px (norma::core::text::body.lineHeight);
    const float spaceWidth = juce::GlyphArrangement::getStringWidth (font, " ");
    const float maxW = static_cast<float> (juce::jmax (20, width));

    juce::StringArray lines;
    lines.addLines (text);

    if (lines.isEmpty())
        lines.add ({});

    int row = 0;
    float widest = 0.0f;

    for (const auto& line : lines)
    {
        juce::StringArray rawWords;
        rawWords.addTokens (line, " ", "");

        juce::StringArray words;

        for (const auto& rawWord : rawWords)
        {
            if (rawWord.isEmpty())
                continue;

            if (juce::GlyphArrangement::getStringWidth (font, rawWord) <= maxW || rawWord.length() <= 1)
            {
                words.add (rawWord);
                continue;
            }

            juce::String chunk;

            for (int ci = 0; ci < rawWord.length(); ++ci)
            {
                const auto cand = chunk + juce::String::charToString (rawWord[ci]);

                if (chunk.isNotEmpty() && juce::GlyphArrangement::getStringWidth (font, cand) > maxW)
                {
                    words.add (chunk);
                    chunk = juce::String::charToString (rawWord[ci]);
                }
                else
                {
                    chunk = cand;
                }
            }

            if (chunk.isNotEmpty())
                words.add (chunk);
        }

        float lineX = 0.0f;
        std::vector<juce::String> rowWords;

        const auto flushRow = [&] {
            if (g != nullptr && ! rowWords.empty())
            {
                g->setColour (colour);
                g->setFont (font);

                juce::String joined;

                for (std::size_t wi = 0; wi < rowWords.size(); ++wi)
                {
                    if (wi > 0)
                        joined << " ";

                    joined << rowWords[wi];
                }

                g->drawText (joined,
                             juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y + row * lineHeight),
                                                     maxW + 4.0f, static_cast<float> (lineHeight)),
                             juce::Justification::centredLeft, false);
            }

            widest = juce::jmax (widest, lineX > 0.0f ? lineX - spaceWidth : 0.0f);
            rowWords.clear();
            lineX = 0.0f;
            ++row;
        };

        for (const auto& word : words)
        {
            if (word.isEmpty())
                continue;

            const float wordWidth = juce::GlyphArrangement::getStringWidth (font, word);

            if (lineX > 0.0f && lineX + wordWidth > maxW)
                flushRow();

            rowWords.push_back (word);
            lineX += wordWidth + spaceWidth;
        }

        flushRow();
    }

    if (widestLine != nullptr)
        *widestLine = static_cast<int> (std::ceil (widest));

    return juce::jmax (1, row) * lineHeight;
}

//==============================================================================
// Painting
//==============================================================================

void ComposerComponent::paint (juce::Graphics& g)
{
    g.fillAll (token (laf.theme().surface_base));

    paintTopBar (g);

    g.setColour (token (laf.theme().line_divider));
    g.fillRect (topDividerRect);

    paintBanner (g);

    if (askOpen)
        paintAskCard (g);
    else
        paintComposer (g);
}

void ComposerComponent::paintComposer (juce::Graphics& g)
{
    const auto& t = laf.theme();

    if (! modeHintRect.isEmpty())
    {
        const auto meta = laf.makeFont (norma::core::text::label);
        const auto prefix = juce::String ("Read Only mode") + dotSeparator();
        const auto action = juce::String ("Switch to RW to edit");
        const int prefixW = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (meta, prefix))) + 2;

        g.setFont (meta);
        g.setColour (token (t.text_tertiary));
        g.drawText (prefix, modeHintRect.getX(), modeHintRect.getY(),
                    juce::jmin (prefixW, modeHintRect.getWidth()), modeHintRect.getHeight(),
                    juce::Justification::centredLeft, true);

        const int remainW = modeHintRect.getWidth() - prefixW;

        if (remainW > 8)
        {
            g.setColour (token (t.accent_text));
            g.drawText (action, modeHintRect.getX() + prefixW, modeHintRect.getY(),
                        remainW, modeHintRect.getHeight(),
                        juce::Justification::centredLeft, true);
        }
    }

    if (! chipRowRect.isEmpty())
    {
        const auto meta = laf.makeFont (norma::core::text::label);

        for (const auto& entry : chipRemoveRects)
        {
            auto rect = entry.first;

            if (entry.second < 0 || entry.second >= contextChips.size())
                continue;

            g.setColour (token (t.surface_overlay));
            g.fillRoundedRectangle (rect.toFloat(), pillRadius (rect.toFloat()));
            g.setColour (token (t.line_divider));
            g.drawRoundedRectangle (rect.toFloat().reduced (0.5f), pillRadius (rect.toFloat()), norma::core::border::width);

            const int closeArea = px (norma::core::space::s16);
            auto text = rect.reduced (px (norma::core::space::s8), 0);
            text.removeFromRight (closeArea);

            g.setColour (token (t.text_secondary));
            g.setFont (meta);
            g.drawText (contextChips[entry.second], text, juce::Justification::centredLeft, true);

            g.setColour (token (t.text_tertiary));
            g.setFont (meta);
            g.drawText (juce::String::charToString (static_cast<juce::juce_wchar> (0x00d7)),
                        rect.removeFromRight (closeArea), juce::Justification::centred, false);
        }
    }

    if (composerCardRect.isEmpty())
        return;

    const auto card = composerCardRect.toFloat();
    const float radius = norma::core::radius::lg;

    g.setColour (token (t.surface_raised));
    g.fillRoundedRectangle (card, radius);

    const bool focused = editor != nullptr && editor->hasKeyboardFocus (true);
    g.setColour (token (focused ? t.line_ring : t.line_edge));
    g.drawRoundedRectangle (card.reduced (1.0f), radius,
                            focused ? norma::core::focus::width : norma::core::border::width);
}

void ComposerComponent::paintAskCard (juce::Graphics& g)
{
    if (askCardRect.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto card = askCardRect.toFloat();
    const float radius = norma::core::radius::lg;

    g.setColour (token (t.surface_raised));
    g.fillRoundedRectangle (card, radius);
    g.setColour (token (t.line_edge));
    g.drawRoundedRectangle (card.reduced (0.5f), radius, norma::core::border::width);

    juce::AttributedString prompt;
    prompt.append (askPrompt.isEmpty() ? juce::String ("The agent needs an answer.") : askPrompt,
                   laf.makeFont (norma::core::text::body), token (t.text_primary));

    juce::TextLayout promptLayout;
    promptLayout.createLayout (prompt, static_cast<float> (askLayout.prompt.getWidth()));
    promptLayout.draw (g, askLayout.prompt.toFloat());

    const auto meta = laf.makeFont (norma::core::text::label);
    const auto mouse = getMouseXYRelative().toFloat();

    for (int i = 0; i < static_cast<int> (askLayout.options.size()); ++i)
    {
        const auto row = askLayout.options[static_cast<std::size_t> (i)];

        if (row.toFloat().contains (mouse))
        {
            g.setColour (token (t.state_hover));
            g.fillRoundedRectangle (row.toFloat(), norma::core::radius::sm);
        }

        auto inner = row.reduced (px (norma::core::space::s6), 0);
        g.setColour (token (t.text_tertiary));
        g.setFont (meta);
        g.drawText (juce::String (i + 1), inner.removeFromLeft (px (norma::core::space::s16)),
                    juce::Justification::centredLeft, false);

        g.setColour (token (t.text_secondary));
        g.setFont (meta);
        g.drawText (i < askOptions.size() ? askOptions[i] : juce::String(), inner,
                    juce::Justification::centredLeft, true);
    }

    const bool gate = askGateOpen();

    g.setFont (meta);
    g.setColour (token (gate ? t.accent_text : t.text_disabled));
    g.drawText ("Allow Once (Enter)", askLayout.allow, juce::Justification::centredLeft, true);

    g.setColour (token (t.text_secondary));
    g.drawText ("Switch to RW", askLayout.switchToReadWrite, juce::Justification::centredLeft, true);

    g.setColour (token (t.text_tertiary));
    g.drawText ("Deny (Esc)", askLayout.deny, juce::Justification::centredLeft, true);
}

//==============================================================================
// Interaction
//==============================================================================

const ComposerComponent::HitTarget* ComposerComponent::hitAt (juce::Point<float> position) const
{
    for (auto it = transcriptHits.rbegin(); it != transcriptHits.rend(); ++it)
        if (it->rect.contains (position))
            return &(*it);

    return nullptr;
}

void ComposerComponent::transcriptMouseMoved()
{
    if (transcript == nullptr)
        return;

    const auto position = transcript->getMouseXYRelative().toFloat();
    const bool overTarget = hitAt (position) != nullptr;

    if (overTarget != hoverOverTarget)
    {
        hoverOverTarget = overTarget;
        transcript->setMouseCursor (overTarget ? juce::MouseCursor::PointingHandCursor
                                               : juce::MouseCursor::NormalCursor);
        transcript->repaint();
    }
}

void ComposerComponent::handleTranscriptClick (juce::Point<float> position)
{
    const auto* target = hitAt (position);

    if (target == nullptr)
        return;

    switch (target->kind)
    {
        case HitTarget::Kind::region:
            if (onEntityPillClicked != nullptr)
                onEntityPillClicked (target->label);

            break;

        case HitTarget::Kind::example:
            if (editor != nullptr)
            {
                editor->setText (target->label, juce::dontSendNotification);
                updateEditorRows();
                refreshSendButton();
                layoutEverything();
                focusInput();
            }

            break;

        case HitTarget::Kind::toolGroup:
        {
            const int index = target->itemIndex;

            if (index >= 0 && index < static_cast<int> (items.size()))
            {
                items[static_cast<std::size_t> (index)].expanded = ! items[static_cast<std::size_t> (index)].expanded;
                ++items[static_cast<std::size_t> (index)].revision;
                layoutEverything();
            }

            break;
        }

        case HitTarget::Kind::action:
            if (target->label == "Toggle A/B" && onToggleAbRequested != nullptr)
                onToggleAbRequested();
            else if (target->label == "Undo Pass" && onUndoPassRequested != nullptr)
                onUndoPassRequested();
            else if (target->label == "Loop Changed Bars" && onLoopChangedBarsRequested != nullptr)
                onLoopChangedBarsRequested();

            break;

        case HitTarget::Kind::copyMessage:
            juce::SystemClipboard::copyTextToClipboard (target->label);
            copiedItemIndex = target->itemIndex;
            copiedUntilMs = nowMs() + 1400.0;

            if (transcript != nullptr)
                transcript->repaint();

            break;

        case HitTarget::Kind::retryTurn:
            retryLastPrompt();
            break;

        case HitTarget::Kind::switchToRw:
            setMode (Mode::readWrite, true);
            break;
    }
}

void ComposerComponent::mouseDown (const juce::MouseEvent& event)
{
    const auto position = event.getPosition();

    if (! bannerDismissRect.isEmpty() && bannerDismissRect.contains (position))
    {
        dismissBanner();
        return;
    }

    if (! bannerActionRect.isEmpty() && bannerActionRect.contains (position))
    {
        setMode (Mode::readWrite, true);
        dismissBanner();
        return;
    }

    if (! modeHintRect.isEmpty() && modeHintRect.contains (position))
    {
        setMode (Mode::readWrite, true);
        return;
    }

    if (askOpen)
    {
        for (int i = 0; i < static_cast<int> (askLayout.options.size()); ++i)
        {
            if (askLayout.options[static_cast<std::size_t> (i)].contains (position))
            {
                acceptAsk (i);
                return;
            }
        }

        if (askLayout.allow.contains (position))
        {
            acceptAsk (0);
            return;
        }

        if (askLayout.switchToReadWrite.contains (position))
        {
            switchAskToReadWrite();
            return;
        }

        if (askLayout.deny.contains (position))
        {
            denyAsk();
            return;
        }

        return;
    }

    for (const auto& entry : chipRemoveRects)
    {
        if (entry.first.contains (position))
        {
            removeContext (entry.second);
            return;
        }
    }

    if (composerCardRect.contains (position))
        focusInput();
}

int ComposerComponent::hoverControlAt (juce::Point<int> position) const
{
    if (! bannerDismissRect.isEmpty() && bannerDismissRect.contains (position))
        return 2;

    if (! bannerActionRect.isEmpty() && bannerActionRect.contains (position))
        return 1;

    if (askOpen)
    {
        for (int i = 0; i < static_cast<int> (askLayout.options.size()); ++i)
            if (askLayout.options[static_cast<std::size_t> (i)].contains (position))
                return 10 + i;

        if (askLayout.allow.contains (position))
            return 30;

        if (askLayout.switchToReadWrite.contains (position))
            return 31;

        if (askLayout.deny.contains (position))
            return 32;
    }

    return 0;
}

void ComposerComponent::mouseMove (const juce::MouseEvent& event)
{
    // U4-14: banner and ask-card hover fills follow the pointer.
    const int target = hoverControlAt (event.getPosition());

    if (target == hoveredControl)
        return;

    hoveredControl = target;
    setMouseCursor (target != 0 ? juce::MouseCursor::PointingHandCursor
                                : juce::MouseCursor::NormalCursor);
    ++composerTranscriptCounters().hoverRepaints;

    if (! bannerRect.isEmpty())
        repaint (bannerRect);

    if (askOpen && ! askCardRect.isEmpty())
        repaint (askCardRect);
}

void ComposerComponent::mouseExit (const juce::MouseEvent&)
{
    if (hoveredControl == 0)
        return;

    hoveredControl = 0;
    setMouseCursor (juce::MouseCursor::NormalCursor);
    ++composerTranscriptCounters().hoverRepaints;

    if (! bannerRect.isEmpty())
        repaint (bannerRect);

    if (askOpen && ! askCardRect.isEmpty())
        repaint (askCardRect);
}

bool ComposerComponent::keyPressed (const juce::KeyPress& key)
{
    // U4-05: while the ask card is open the composer owns the keyboard, so Enter, Escape
    // and the option digits answer the card instead of reaching the RO/RW buttons.
    if (! askOpen)
        return false;

    if (key.isKeyCode (juce::KeyPress::returnKey))
    {
        acceptAskIfAllowed();
        return true;
    }

    if (key.isKeyCode (juce::KeyPress::escapeKey))
    {
        denyAsk();
        return true;
    }

    const auto character = key.getTextCharacter();

    if (character >= '1' && character <= '9')
    {
        if (askGateOpen())
            acceptAsk (static_cast<int> (character - '0') - 1);

        return true;
    }

    return false;
}

//==============================================================================
// Conversation
//==============================================================================

void ComposerComponent::appendUserMessage (const juce::String& text)
{
    const auto trimmed = text.trim();

    if (trimmed.isEmpty())
        return;

    Item item;
    item.kind = ItemKind::user;
    item.text = trimmed;
    item.timestamp = currentTimestampText();
    items.push_back (item);

    streamingAgentIndex = -1;
    updatePlaceholder();
    layoutEverything();
}

void ComposerComponent::appendAgentMessage (const juce::String& markdown, bool proactive)
{
    if (markdown.trim().isEmpty())
        return;

    Item item;
    item.kind = ItemKind::agent;
    item.text = markdown;
    item.timestamp = currentTimestampText();
    item.proactive = proactive;
    items.push_back (item);

    if (! proactive)
        streamingAgentIndex = static_cast<int> (items.size()) - 1;

    updatePlaceholder();
    layoutEverything();
}

void ComposerComponent::appendNotice (const juce::String& text, bool failed, bool retryable)
{
    if (text.trim().isEmpty())
        return;

    Item item;
    item.kind = ItemKind::notice;
    item.text = text.trim();
    item.failed = failed;
    item.retryable = retryable && lastUserPrompt.isNotEmpty();
    item.timestamp = currentTimestampText();
    items.push_back (item);

    layoutEverything();
}

void ComposerComponent::beginToolGroup (const juce::StringArray& toolNames, bool running)
{
    Item item;
    item.kind = ItemKind::toolGroup;
    item.tools = toolNames;
    item.expanded = true;
    item.running = running;

    for (int i = 0; i < toolNames.size(); ++i)
    {
        item.summaries.add (juce::String());
        item.toolBlocked.add (false);
    }

    items.push_back (item);
    lastToolGroupIndex = static_cast<int> (items.size()) - 1;
}

void ComposerComponent::appendToolEvent (const AgentBridgeEvent& event)
{
    const bool reuse = lastToolGroupIndex >= 0
                       && lastToolGroupIndex == static_cast<int> (items.size()) - 1
                       && items[static_cast<std::size_t> (lastToolGroupIndex)].kind == ItemKind::toolGroup
                       && turnRunning;

    if (! reuse)
        beginToolGroup ({}, true);

    if (lastToolGroupIndex < 0)
        return;

    auto& group = items[static_cast<std::size_t> (lastToolGroupIndex)];
    const auto name = event.toolName.isNotEmpty() ? event.toolName : juce::String ("studio tool");
    group.tools.add (name);
    group.summaries.add (event.toolSummary);
    group.toolBlocked.add (event.blocked);
    group.expanded = true;
    group.running = true;
    ++group.revision;

    if (event.blocked && mode == Mode::readOnly)
        notifyWriteBlockedInReadOnly (name);

    layoutEverything();
}

void ComposerComponent::endToolGroup()
{
    if (lastToolGroupIndex >= 0 && lastToolGroupIndex < static_cast<int> (items.size()))
    {
        auto& group = items[static_cast<std::size_t> (lastToolGroupIndex)];

        if (group.kind == ItemKind::toolGroup)
        {
            group.expanded = false;
            group.running = false;
            ++group.revision;
        }
    }

    lastToolGroupIndex = -1;
}

void ComposerComponent::foldToolGroups()
{
    for (auto& item : items)
    {
        if (item.kind == ItemKind::toolGroup)
        {
            item.expanded = false;
            item.running = false;
            ++item.revision;
        }
    }

    lastToolGroupIndex = -1;
}

void ComposerComponent::finishTurn (bool mutated)
{
    turnRunning = false;
    foldToolGroups();

    const int target = streamingAgentIndex >= 0 ? streamingAgentIndex
                                                : static_cast<int> (items.size()) - 1;

    if (streamingAgentIndex >= 0 && streamingAgentIndex < static_cast<int> (items.size()))
    {
        items[static_cast<std::size_t> (streamingAgentIndex)].streaming = false;
        ++items[static_cast<std::size_t> (streamingAgentIndex)].revision;
    }

    if (mutated && target >= 0 && target < static_cast<int> (items.size())
        && items[static_cast<std::size_t> (target)].kind == ItemKind::agent)
    {
        items[static_cast<std::size_t> (target)].showActions = true;
        ++items[static_cast<std::size_t> (target)].revision;
    }

    streamingAgentIndex = -1;
    refreshSendButton();
    updatePlaceholder();
    layoutEverything();
}

void ComposerComponent::handleBridgeEvent (const AgentBridgeEvent& event)
{
    if (event.kind == "handshake")
    {
        repaint();
        return;
    }

    if (event.kind == "connected")
    {
        if (bannerIsError)
            dismissBanner();

        repaint();
        return;
    }

    if (event.kind == "disconnected")
    {
        if (turnRunning)
        {
            turnRunning = false;
            foldToolGroups();
            streamingAgentIndex = -1;
            appendNotice ("Lost the connection while waiting for a reply. Your draft is intact.", true, true);
        }

        refreshSendButton();
        repaint();
        return;
    }

    if (event.kind == "warning")
    {
        if (event.text.isNotEmpty())
            setBanner (event.text, false, false);

        return;
    }

    if (event.kind == "chat")
    {
        if (event.isProactive)
        {
            appendAgentMessage (event.text, true);
            return;
        }

        if (streamingAgentIndex >= 0 && streamingAgentIndex < static_cast<int> (items.size())
            && items[static_cast<std::size_t> (streamingAgentIndex)].kind == ItemKind::agent
            && items[static_cast<std::size_t> (streamingAgentIndex)].streaming)
        {
            items[static_cast<std::size_t> (streamingAgentIndex)].text = event.text;
            ++items[static_cast<std::size_t> (streamingAgentIndex)].revision;
        }
        else
        {
            appendAgentMessage (event.text, false);
        }

        finishTurn (eventMutatedEdit (event.raw));
        return;
    }

    if (event.kind == "delta")
    {
        if (event.text.isEmpty())
            return;

        if (streamingAgentIndex < 0 || streamingAgentIndex >= static_cast<int> (items.size())
            || items[static_cast<std::size_t> (streamingAgentIndex)].kind != ItemKind::agent
            || ! items[static_cast<std::size_t> (streamingAgentIndex)].streaming)
        {
            Item item;
            item.kind = ItemKind::agent;
            item.streaming = true;
            item.timestamp = currentTimestampText();
            items.push_back (item);
            streamingAgentIndex = static_cast<int> (items.size()) - 1;
        }

        items[static_cast<std::size_t> (streamingAgentIndex)].text += event.text;
        ++items[static_cast<std::size_t> (streamingAgentIndex)].revision;
        turnRunning = true;
        refreshSendButton();
        transcriptDirty = true;
        return;
    }

    if (event.kind == "tool")
    {
        appendToolEvent (event);
        return;
    }

    if (event.kind == "ask")
    {
        openAskCard (event.text, event.options, event.askId);
        return;
    }

    if (event.kind == "status")
    {
        const bool working = event.text == "thinking" || event.text == "working"
                             || event.text == "running" || event.text == "busy"
                             || event.text == "streaming";
        turnRunning = working;
        refreshSendButton();

        if (! working)
            foldToolGroups();

        layoutEverything();
        return;
    }

    if (event.kind == "error")
    {
        const bool wasRunning = turnRunning;
        const bool isTimeout = static_cast<bool> (event.raw.getProperty ("timeout", false));
        turnRunning = false;
        foldToolGroups();
        streamingAgentIndex = -1;
        refreshSendButton();
        setBanner (event.text, true, false);

        if (wasRunning || isTimeout)
            appendNotice (event.text, true, true);
    }
}

//==============================================================================
// Composer input
//==============================================================================

void ComposerComponent::sendCurrentDraft()
{
    if (editor == nullptr)
        return;

    const auto text = editor->getText().trim();

    if (text.isEmpty())
        return;

    // U4-12: never start a turn that cannot finish while the bridge is offline.
    if (! bridge.isConnected())
    {
        setBanner ("The agent is not connected.", true, false);
        return;
    }

    lastUserPrompt = text;
    lastUserContext = contextPayloads;

    appendUserMessage (text);
    bridge.sendUserMessage (text, contextPayloads);

    editor->clear();
    contextChips.clear();
    contextPayloads.clear();
    turnRunning = true;
    streamingAgentIndex = -1;
    dismissBanner();

    refreshSendButton();
    layoutEverything();
    focusInput();
}

void ComposerComponent::sendPromptFromApp (const juce::String& text,
                                            const juce::StringArray& payloads)
{
    const auto clean = text.trim();

    if (editor == nullptr || clean.isEmpty())
        return;

    if (! bridge.isConnected())
    {
        setBanner ("The agent is not connected.", true, false);
        return;
    }

    lastUserPrompt = clean;
    lastUserContext = payloads;

    appendUserMessage (clean);
    bridge.sendUserMessage (clean, payloads);

    editor->clear();
    contextChips.clear();
    contextPayloads.clear();
    turnRunning = true;
    streamingAgentIndex = -1;
    dismissBanner();

    refreshSendButton();
    layoutEverything();
    focusInput();
}

void ComposerComponent::stopTurn()
{
    bridge.cancelTurn();

    if (streamingAgentIndex >= 0 && streamingAgentIndex < static_cast<int> (items.size()))
    {
        items[static_cast<std::size_t> (streamingAgentIndex)].streaming = false;
        ++items[static_cast<std::size_t> (streamingAgentIndex)].revision;
    }

    turnRunning = false;
    foldToolGroups();
    streamingAgentIndex = -1;
    refreshSendButton();
    layoutEverything();
}

void ComposerComponent::showAttachMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Attach Selected Regions");
    menu.addItem (2, "Attach Active Cycle Range");
    menu.addItem (3, "Attach Open Comments");
    menu.addItem (4, "Attach Session Summary");

    juce::Component::SafePointer<ComposerComponent> safeThis (this);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (attachButton.get()),
                        [safeThis] (int result) {
                            if (safeThis == nullptr)
                                return;

                            switch (result)
                            {
                                case 1: safeThis->attachContextByKind ("selected_regions", "Selected regions"); break;
                                case 2: safeThis->attachContextByKind ("cycle_range", "Cycle range"); break;
                                case 3: safeThis->attachContextByKind ("open_comments", "Open comments"); break;
                                case 4: safeThis->attachContextByKind ("session_summary", "Session summary"); break;
                                default: break;
                            }
                        });
}

void ComposerComponent::attachContextByKind (const juce::String& kind, const juce::String& fallbackLabel)
{
    if (onResolveContext != nullptr)
    {
        const auto resolved = onResolveContext (kind);
        attachContext (resolved.chipLabel.isNotEmpty() ? resolved.chipLabel : fallbackLabel,
                       resolved.payload.isNotEmpty() ? resolved.payload : fallbackLabel);
        return;
    }

    attachContext (fallbackLabel, fallbackLabel);
}

void ComposerComponent::attachContext (const juce::String& chipLabel, const juce::String& payload)
{
    const auto cleanLabel = chipLabel.trim();

    if (cleanLabel.isEmpty())
        return;

    const auto cleanPayload = payload.trim().isNotEmpty() ? payload.trim() : cleanLabel;

    if (! contextChips.contains (cleanLabel))
    {
        contextChips.add (cleanLabel);
        contextPayloads.add (cleanPayload);
    }

    layoutEverything();
}

void ComposerComponent::removeContext (int index)
{
    if (index < 0 || index >= contextChips.size())
        return;

    contextChips.remove (index);

    if (index < contextPayloads.size())
        contextPayloads.remove (index);

    layoutEverything();
}

void ComposerComponent::showGearMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Read Only (RO)", true, mode == Mode::readOnly);
    menu.addItem (2, "Read Write (RW)", true, mode == Mode::readWrite);
    menu.addItem (3, "Stop", true, mode == Mode::stopped);
    menu.addSeparator();
    menu.addItem (4, "Retry Last Prompt", lastUserPrompt.isNotEmpty() && ! turnRunning);
    menu.addItem (5, "Clear Conversation", ! items.empty());
    menu.addItem (6, "Copy Diagnostics");
    menu.addItem (7, "Reconnect");
    menu.addSeparator();
    menu.addItem (8, "Close Composer");

    juce::Component::SafePointer<ComposerComponent> safeThis (this);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (gearButton.get()),
                        [safeThis] (int result) {
                            if (safeThis == nullptr || result == 0)
                                return;

                            switch (result)
                            {
                                case 1: safeThis->setMode (Mode::readOnly, true); break;
                                case 2: safeThis->setMode (Mode::readWrite, true); break;
                                case 3: safeThis->setMode (Mode::stopped, true); break;
                                case 4: safeThis->retryLastPrompt(); break;
                                case 5: safeThis->clearConversation(); break;
                                case 6:
                                {
                                    juce::String diag;
                                    diag << "Entity: " << safeThis->entityLabel() << "\n";
                                    diag << "Connected: " << (safeThis->bridge.isConnected() ? "yes" : "no") << "\n";
                                    diag << "Mode: " << safeThis->bridge.getCurrentMode() << "\n";
                                    diag << "Status: " << safeThis->bridge.getStatusLine() << "\n";
                                    diag << "Turn running: "
                                         << (safeThis->bridge.isTurnRunning()
                                                 ? "yes (" + formatElapsedText (safeThis->bridge.getActiveTurnElapsedSeconds()) + ")"
                                                 : "no")
                                         << "\n";

                                    const auto err = safeThis->bridge.getLastError();

                                    if (err.isNotEmpty())
                                        diag << "Last error: " << err << "\n";

                                    if (safeThis->bannerText.isNotEmpty())
                                        diag << "Banner: " << safeThis->bannerText << "\n";

                                    juce::SystemClipboard::copyTextToClipboard (diag.trim());
                                    break;
                                }
                                case 7: safeThis->bridge.connect (AgentBridgeConfig::load()); break;
                                case 8:
                                    if (safeThis->onCloseRequested != nullptr)
                                        safeThis->onCloseRequested();

                                    break;
                                default: break;
                            }
                        });
}

void ComposerComponent::refreshSendButton()
{
    if (sendButton == nullptr)
        return;

    const bool canSend = editor != nullptr && editor->getText().trim().isNotEmpty();

    sendButton->setGlyph (turnRunning ? IconButton::Glyph::stop : IconButton::Glyph::send);
    sendButton->setFilled (turnRunning || canSend);
    sendButton->setEnabled (turnRunning || canSend);
    sendButton->setTooltip (turnRunning ? "Stop the turn (Esc)" : "Send (Enter)");
}

void ComposerComponent::updatePlaceholder()
{
    if (editor == nullptr)
        return;

    if (! askOpen)
        editor->setTextToShowWhenEmpty ("Ask for a change, or a check", token (laf.theme().text_tertiary));
    else
        editor->setTextToShowWhenEmpty ({}, juce::Colours::transparentBlack);
}

//==============================================================================
// Editor callbacks
//==============================================================================

void ComposerComponent::textEditorTextChanged (juce::TextEditor&)
{
    updateEditorRows();
    refreshSendButton();
    repaint (composerCardRect);
}

void ComposerComponent::textEditorReturnKeyPressed (juce::TextEditor&)
{
    if (askOpen)
    {
        acceptAskIfAllowed();
        return;
    }

    sendCurrentDraft();
}

void ComposerComponent::textEditorEscapeKeyPressed (juce::TextEditor&)
{
    if (askOpen)
    {
        denyAsk();
        return;
    }

    if (turnRunning)
        stopTurn();
}

//==============================================================================
// Ask card
//==============================================================================

void ComposerComponent::openAskCard (const juce::String& prompt, const juce::StringArray& options,
                                     const juce::String& id)
{
    askOpen = true;
    askGatePainted = false;
    askPrompt = prompt;
    askOptions = options;
    askId = id;
    askOpenedAtMs = nowMs();

    if (editor != nullptr)
        editor->setVisible (false);

    hoveredControl = 0;
    layoutEverything();
    repaint();
    grabKeyboardFocus();
}

void ComposerComponent::closeAskCard()
{
    askOpen = false;
    askGatePainted = false;
    askPrompt.clear();
    askOptions.clear();
    askId.clear();
    hoveredControl = 0;

    if (editor != nullptr)
        editor->setVisible (true);

    layoutEverything();
    repaint();
    focusInput();
}

void ComposerComponent::acceptAsk (int optionIndex)
{
    if (! askOpen)
        return;

    juce::String answer;

    if (optionIndex >= 0 && optionIndex < askOptions.size())
        answer = askOptions[optionIndex];
    else if (! askOptions.isEmpty())
        answer = askOptions[0];
    else
        answer = "Allow once";

    lastAskAnswerForTest = answer;
    bridge.sendAskAnswer (askId, answer);
    closeAskCard();
}

void ComposerComponent::denyAsk()
{
    if (! askOpen)
        return;

    lastAskAnswerForTest = "Deny";
    bridge.sendAskAnswer (askId, "Deny");
    closeAskCard();
}

void ComposerComponent::switchAskToReadWrite()
{
    setMode (Mode::readWrite, true);

    // Re-arm the Enter gate so the key that granted write cannot also allow the ask.
    askOpenedAtMs = nowMs();
    askGatePainted = false;
    repaint (askCardRect);
}

bool ComposerComponent::acceptAskIfAllowed()
{
    if (! askOpen)
        return false;

    if (! askGateOpen())
        return false;

    if (editor != nullptr && editor->getText().trim().isNotEmpty())
        return false;

    acceptAsk (0);
    return true;
}

bool ComposerComponent::askGateOpen() const
{
    return nowMs() - askOpenedAtMs >= kAskGateMs;
}

double ComposerComponent::nowMs() const
{
    return juce::Time::getMillisecondCounterHiRes();
}

void ComposerComponent::openAskCardForTest (const juce::String& prompt, const juce::StringArray& options)
{
    openAskCard (prompt, options, "ask-test");
}

bool ComposerComponent::isAskCardOpenForTest() const
{
    return askOpen;
}

bool ComposerComponent::acceptAskCardForTest (double nowMsToUse)
{
    if (! askOpen)
        return false;

    if (nowMsToUse - askOpenedAtMs < kAskGateMs)
        return false;

    acceptAsk (0);
    return true;
}

//==============================================================================
// Test seams
//==============================================================================

void ComposerComponent::appendUserMessageForTest (const juce::String& text)
{
    appendUserMessage (text);
}

void ComposerComponent::appendAgentMessageForTest (const juce::String& markdown)
{
    appendAgentMessage (markdown, false);
}

void ComposerComponent::appendProactiveNoteForTest (const juce::String& markdown)
{
    appendAgentMessage (markdown, true);
}

void ComposerComponent::beginToolGroupForTest (const juce::StringArray& toolNames)
{
    beginToolGroup (toolNames, true);
    layoutEverything();
}

void ComposerComponent::endToolGroupForTest()
{
    endToolGroup();
    layoutEverything();
}

int ComposerComponent::getMessageCountForTest() const
{
    return static_cast<int> (items.size());
}

bool ComposerComponent::isToolGroupExpandedForTest() const
{
    if (lastToolGroupIndex >= 0 && lastToolGroupIndex < static_cast<int> (items.size()))
        return items[static_cast<std::size_t> (lastToolGroupIndex)].expanded;

    for (auto it = items.rbegin(); it != items.rend(); ++it)
        if (it->kind == ItemKind::toolGroup)
            return it->expanded;

    return false;
}

void ComposerComponent::handleBridgeEventForTest (const AgentBridgeEvent& event)
{
    handleBridgeEvent (event);
}

void ComposerComponent::runTimerTickForTest()
{
    timerCallback();
}

void ComposerComponent::cancelTurnForTest()
{
    stopTurn();
}

juce::String ComposerComponent::getMessageTextForTest (int index) const
{
    if (index < 0 || index >= static_cast<int> (items.size()))
        return {};

    return items[static_cast<std::size_t> (index)].text;
}

int ComposerComponent::getTranscriptWidthForTest() const
{
    return transcript != nullptr ? transcript->getWidth() : 0;
}

int ComposerComponent::getTranscriptHeightForTest() const
{
    return transcript != nullptr ? transcript->getHeight() : 0;
}

int ComposerComponent::getItemHeightForTest (int index, int width)
{
    if (index < 0 || index >= static_cast<int> (items.size()) || width <= 0)
        return -1;

    return measureItemHeight (items[static_cast<std::size_t> (index)], index, width);
}

void ComposerComponent::setDraftTextForTest (const juce::String& text)
{
    if (editor == nullptr)
        return;

    editor->setText (text, false);
    updateEditorRows();
    refreshSendButton();
}

juce::String ComposerComponent::getDraftTextForTest() const
{
    return editor != nullptr ? editor->getText() : juce::String();
}

void ComposerComponent::sendCurrentDraftForTest()
{
    sendCurrentDraft();
}

void ComposerComponent::setLastPromptForTest (const juce::String& text, const juce::StringArray& payloads)
{
    lastUserPrompt = text;
    lastUserContext = payloads;
}

juce::Rectangle<int> ComposerComponent::getAskOptionRectForTest (int index) const
{
    if (askOpen && index >= 0 && index < static_cast<int> (askLayout.options.size()))
        return askLayout.options[static_cast<std::size_t> (index)];

    return {};
}

} // namespace kantus
