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

int wrappedRowCount (const juce::String& text, const juce::Font& font, int width)
{
    if (text.isEmpty() || width <= 0)
        return 1;

    juce::StringArray words;
    words.addTokens (text, " ", "");
    const float spaceWidth = juce::GlyphArrangement::getStringWidth (font, " ");

    float x = 0.0f;
    int rows = 1;

    for (const auto& word : words)
    {
        if (word.isEmpty())
            continue;

        const float wordWidth = juce::GlyphArrangement::getStringWidth (font, word);

        if (x > 0.0f && x + wordWidth > static_cast<float> (width))
        {
            ++rows;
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
        g.setFont (laf.makeFont (norma::core::text::meta));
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
        const float radius = round ? norma::core::radius::full : norma::core::radius::sm;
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
        g.fillRoundedRectangle (bounds, norma::core::radius::full);
        g.setColour (token (t.line_edge));
        g.drawRoundedRectangle (bounds, norma::core::radius::full, norma::core::border::width);

        g.setColour (token (highlighted ? t.text_primary : t.text_secondary));
        g.setFont (laf.makeFont (norma::core::text::meta));
        g.drawText (getName(), getLocalBounds(), juce::Justification::centred, false);

        if (hasKeyboardFocus (true))
        {
            g.setColour (token (t.line_ring));
            g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), norma::core::radius::full,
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

void ComposerComponent::paintTopBar (juce::Graphics& g)
{
    const auto& t = laf.theme();
    auto left = topBarRect.reduced (px (norma::core::space::s12), 0);

    if (readOnlyButton != nullptr)
        left.setRight (readOnlyButton->getX() - px (norma::core::space::s6));

    if (left.getWidth() <= 0)
        return;

    const bool connected = bridge.isConnected();
    const int dotSize = px (norma::core::space::s6);
    const juce::Rectangle<int> dotArea (left.getX(), left.getCentreY() - dotSize / 2, dotSize, dotSize);
    g.setColour (token (connected ? t.status_done : t.status_idle));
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
        g.setColour (token (t.text_tertiary));
        g.setFont (laf.makeFont (norma::core::text::meta));
        g.drawText (bridge.getStatusLine(), textArea, juce::Justification::centredLeft, true);
    }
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

    const bool hasChips = ! contextChips.isEmpty() && ! askOpen;
    const int chipsHeight = hasChips ? px (norma::core::space::s24) : 0;
    const int chipsGap = hasChips ? px (norma::core::space::s4) : 0;

    const auto composerLayout = computeComposerLayout (cardWidth);
    const auto askMeasure = computeAskLayout (cardWidth);

    area.removeFromBottom (px (norma::core::space::s12));

    auto bottom = area.removeFromBottom (askOpen ? askMeasure.height
                                                 : composerLayout.height + chipsHeight + chipsGap);

    area.removeFromBottom (px (norma::core::space::s8));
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
        const auto meta = laf.makeFont (norma::core::text::meta);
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

    const auto meta = laf.makeFont (norma::core::text::meta);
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

    juce::StringArray lines;
    lines.addLines (editor->getText());

    if (lines.isEmpty())
        lines.add ({});

    int rows = 0;

    for (const auto& line : lines)
        rows += wrappedRowCount (line, font, width);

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

    const auto meta = laf.makeFont (norma::core::text::meta);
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

    lastViewY = viewY;
}

//==============================================================================
// Text helpers
//==============================================================================

juce::Font ComposerComponent::fontFor (const Token& item) const
{
    if (item.type == Token::Type::chip)
        return laf.makeFont (norma::core::text::meta);

    if (item.code)
        return laf.makeFont (norma::core::text::body, true);

    if (item.bold)
        return laf.makeFont (norma::core::text::strong);

    return laf.makeFont (norma::core::text::body);
}

float ComposerComponent::measureToken (const Token& item) const
{
    if (item.type == Token::Type::chip)
        return juce::GlyphArrangement::getStringWidth (laf.makeFont (norma::core::text::meta), item.text)
               + 2.0f * px (norma::core::space::s6) + 2.0f;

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
    bool code = false;

    const auto flush = [&tokens, &word, &bold, &code] {
        if (word.isEmpty())
            return;

        Token item;
        item.type = Token::Type::word;
        item.text = word;
        item.bold = bold;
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
    std::vector<Block> blocks;

    juce::StringArray lines;
    lines.addLines (markdown.replace ("\r\n", "\n").replace ("\r", "\n"));

    for (const auto& rawLine : lines)
    {
        const auto line = rawLine.trimEnd();

        if (line.trim().isEmpty())
            continue;

        const auto trimmed = line.trimStart();

        if (trimmed.startsWith (">"))
        {
            auto text = trimmed.substring (1);

            if (text.startsWithChar (' '))
                text = text.substring (1);

            blocks.push_back ({ Block::Kind::quote, text });
            continue;
        }

        if (trimmed.startsWithChar ('#'))
        {
            int hashes = 0;

            while (hashes < trimmed.length() && trimmed[hashes] == '#')
                ++hashes;

            if (hashes <= 6 && hashes < trimmed.length() && trimmed[hashes] == ' ')
            {
                blocks.push_back ({ Block::Kind::heading, trimmed.substring (hashes + 1).trim() });
                continue;
            }
        }

        if (trimmed.startsWith ("---") && trimmed.retainCharacters ("-").length() == trimmed.length())
        {
            blocks.push_back ({ Block::Kind::rule, {} });
            continue;
        }

        // A simple list line becomes a bulleted line; the subset renderer has no list layout.
        if (trimmed.startsWith ("- ") || trimmed.startsWith ("* ") || trimmed.startsWith ("+ "))
        {
            blocks.push_back ({ Block::Kind::paragraph,
                                juce::String::charToString (static_cast<juce::juce_wchar> (0x2022))
                                    + " " + trimmed.substring (2).trim() });
            continue;
        }

        blocks.push_back ({ Block::Kind::paragraph, trimmed });
    }

    return blocks;
}

//==============================================================================
// Rendering
//==============================================================================

void ComposerComponent::paintTranscript (juce::Graphics& g)
{
    transcriptHits.clear();
    const int width = transcript != nullptr ? transcript->getWidth() : getWidth();
    renderTranscript (&g, width);
}

int ComposerComponent::renderTranscript (juce::Graphics* g, int width)
{
    int y = px (norma::core::space::s12);

    if (items.empty() && ! askOpen)
        return renderEmptyState (g, width, y);

    const int gap = px (norma::core::space::s12);

    for (int i = 0; i < static_cast<int> (items.size()); ++i)
    {
        y += renderItem (g, items[static_cast<std::size_t> (i)], i, y, width);
        y += gap;
    }

    return y;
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

    int dy = renderWrapped (g, line, laf.makeFont (norma::core::text::meta), token (t.text_tertiary),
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

    switch (item.kind)
    {
        case ItemKind::user:
        {
            const int bubblePad = px (norma::core::space::s8);
            const int bubbleMax = juce::jmax (80, static_cast<int> (static_cast<float> (contentWidth) * 0.82f));
            const int textWidth = juce::jmax (40, bubbleMax - 2 * bubblePad);
            const auto font = laf.makeFont (norma::core::text::body);

            int widest = 0;
            const int textHeight = renderWrapped (nullptr, item.text, font, token (t.text_primary),
                                                  0, 0, textWidth, &widest);
            const int bubbleWidth = juce::jmin (bubbleMax,
                                                juce::jmax (textWidth / 2,
                                                            static_cast<int> (std::ceil (widest)) + 2 * bubblePad + 2));
            const int bubbleHeight = textHeight + 2 * bubblePad;

            if (g != nullptr)
            {
                const int bx = width - pagePad - bubbleWidth;
                const juce::Rectangle<float> bubble (static_cast<float> (bx), static_cast<float> (y),
                                                     static_cast<float> (bubbleWidth),
                                                     static_cast<float> (bubbleHeight));
                g->setColour (token (t.surface_raised));
                g->fillRoundedRectangle (bubble, norma::core::radius::lg);
                renderWrapped (g, item.text, font, token (t.text_primary), bx + bubblePad, y + bubblePad,
                               textWidth);
            }

            return bubbleHeight;
        }

        case ItemKind::agent:
        {
            int dy = renderMarkdown (g, item.text, pagePad, y, contentWidth, index);

            if (item.showActions)
            {
                dy += px (norma::core::space::s6);
                dy += renderActionStrip (g, item, index, pagePad, y + dy, contentWidth);
            }

            return juce::jmax (dy, px (norma::core::text::body.lineHeight));
        }

        case ItemKind::toolGroup:
        {
            const int rowHeight = px (norma::core::size::controlSm);
            const int count = item.tools.size();
            const auto summary = "Used " + juce::String (count)
                                 + (count == 1 ? " studio tool" : " studio tools");
            const juce::Rectangle<int> row (pagePad, y, contentWidth, rowHeight);

            if (g != nullptr)
            {
                if (row.toFloat().contains (mouse))
                {
                    g->setColour (token (t.state_hover));
                    g->fillRoundedRectangle (row.toFloat(), norma::core::radius::sm);
                }

                juce::Path chevron;
                const float cx = static_cast<float> (pagePad) + 4.0f;
                const float cy = static_cast<float> (y) + static_cast<float> (rowHeight) * 0.5f;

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

                g->setFont (laf.makeFont (norma::core::text::meta));
                g->setColour (token (t.text_secondary));
                g->drawText (summary,
                             pagePad + px (norma::core::space::s12), y,
                             contentWidth - px (norma::core::space::s12), rowHeight,
                             juce::Justification::centredLeft, false);
            }

            if (g != nullptr)
                transcriptHits.push_back ({ HitTarget::Kind::toolGroup, row.toFloat(), {}, index });

            int dy = rowHeight;

            if (item.expanded)
            {
                const int lineHeight = px (norma::core::text::meta.lineHeight);

                for (int i = 0; i < count; ++i)
                {
                    if (g != nullptr)
                    {
                        auto text = item.tools[i];

                        if (i < item.summaries.size() && item.summaries[i].isNotEmpty())
                            text += dotSeparator() + item.summaries[i];

                        g->setFont (laf.makeFont (norma::core::text::meta));
                        g->setColour (token (t.text_tertiary));
                        g->drawText (text,
                                     pagePad + px (norma::core::space::s12), y + dy,
                                     contentWidth - px (norma::core::space::s12), lineHeight,
                                     juce::Justification::centredLeft, false);
                    }

                    dy += lineHeight;
                }

                dy += px (norma::core::space::s2);
            }

            return dy;
        }

        case ItemKind::notice:
        {
            const auto colour = item.failed ? token (t.status_failed) : token (t.text_tertiary);
            return renderWrapped (g, item.text, laf.makeFont (norma::core::text::meta), colour,
                                  pagePad, y, contentWidth);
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
    const auto font = laf.makeFont (norma::core::text::meta);
    const auto mouse = transcript != nullptr ? transcript->getMouseXYRelative().toFloat()
                                             : juce::Point<float> (-1000.0f, -1000.0f);

    const juce::StringArray actions { "Toggle A/B", "Undo Pass", "Loop Changed Bars" };

    int cursor = x;

    for (const auto& action : actions)
    {
        const int textWidth = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, action)));
        const int buttonWidth = juce::jmin (textWidth + 2 * pad, juce::jmax (1, x + width - cursor));

        if (buttonWidth <= pad)
            break;

        const juce::Rectangle<float> button (static_cast<float> (cursor), static_cast<float> (y),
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

        cursor += buttonWidth + px (norma::core::space::s4);
    }

    return rowHeight;
}

int ComposerComponent::renderMarkdown (juce::Graphics* g, const juce::String& markdown, int x, int y, int width, int itemIndex)
{
    const auto& t = laf.theme();
    const auto blocks = parseBlocks (markdown);
    int dy = 0;

    for (const auto& block : blocks)
    {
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
                                                       x + indent, y + dy, juce::jmax (1, width - indent));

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
                dy += renderFlow (g, block.text, x, y + dy, width, token (t.text_primary), true, itemIndex);
                break;
        }

        dy += px (norma::core::space::s6);
    }

    return dy;
}

int ComposerComponent::renderFlow (juce::Graphics* g, const juce::String& text, int x, int y, int width,
                                   juce::Colour colour, bool chipsClickable, int itemIndex)
{
    const auto& t = laf.theme();
    const int lineHeight = px (norma::core::text::body.lineHeight);
    const int chipPad = px (norma::core::space::s6);
    const int chipHeight = juce::jmax (px (norma::core::text::meta.lineHeight),
                                       lineHeight - px (norma::core::space::s4));

    std::vector<Token> tokens;
    tokenize (text, tokens);

    if (tokens.empty())
        return lineHeight;

    const float spaceWidth = juce::GlyphArrangement::getStringWidth (laf.makeFont (norma::core::text::body), " ");

    struct Placed {
        const Token* token;
        float x;
        int line;
    };

    std::vector<Placed> placed;
    float lineX = 0.0f;
    int line = 0;

    for (auto& item : tokens)
    {
        item.width = measureToken (item);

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

    for (const auto& entry : placed)
    {
        const int top = y + entry.line * lineHeight;
        const float left = static_cast<float> (x) + entry.x;

        if (entry.token->type == Token::Type::chip)
        {
            const juce::Rectangle<float> chip (left,
                                               static_cast<float> (top) + (lineHeight - chipHeight) * 0.5f,
                                               entry.token->width,
                                               static_cast<float> (chipHeight));

            if (chipsClickable && chip.contains (mouse))
            {
                g->setColour (token (t.state_hover));
                g->fillRoundedRectangle (chip, norma::core::radius::full);
            }

            g->setColour (token (t.line_edge));
            g->drawRoundedRectangle (chip.reduced (0.5f), norma::core::radius::full, norma::core::border::width);

            g->setColour (token (t.accent_text));
            g->setFont (laf.makeFont (norma::core::text::meta));
            g->drawText (entry.token->text, chip.toNearestInt(), juce::Justification::centred, false);

            if (chipsClickable)
                transcriptHits.push_back ({ HitTarget::Kind::region, chip, entry.token->text, itemIndex });

            continue;
        }

        g->setColour (entry.token->code ? token (t.accent_text) : colour);
        g->setFont (fontFor (*entry.token));
        g->drawText (entry.token->text,
                     juce::Rectangle<int> (juce::roundToInt (left), top,
                                           juce::jmax (1, static_cast<int> (std::ceil (entry.token->width)) + 1),
                                           lineHeight),
                     juce::Justification::centredLeft, false);
    }

    return height;
}

int ComposerComponent::renderWrapped (juce::Graphics* g, const juce::String& text, const juce::Font& font,
                                      juce::Colour colour, int x, int y, int width, int* widestLine)
{
    const int lineHeight = px (norma::core::text::body.lineHeight);
    const float spaceWidth = juce::GlyphArrangement::getStringWidth (font, " ");

    juce::StringArray lines;
    lines.addLines (text);

    if (lines.isEmpty())
        lines.add ({});

    int row = 0;
    float widest = 0.0f;

    for (const auto& line : lines)
    {
        juce::StringArray words;
        words.addTokens (line, " ", "");

        float lineX = 0.0f;
        std::vector<juce::String> rowWords;

        const auto flushRow = [&] {
            if (g != nullptr && ! rowWords.empty())
            {
                g->setColour (colour);
                g->setFont (font);

                float drawX = static_cast<float> (x);

                for (const auto& word : rowWords)
                {
                    const float wordWidth = juce::GlyphArrangement::getStringWidth (font, word);
                    g->drawText (word,
                                 juce::Rectangle<float> (drawX, static_cast<float> (y + row * lineHeight),
                                                         wordWidth + 2.0f, static_cast<float> (lineHeight)),
                                 juce::Justification::centredLeft, false);
                    drawX += wordWidth + spaceWidth;
                }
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

            if (lineX > 0.0f && lineX + wordWidth > static_cast<float> (width))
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

    if (askOpen)
        paintAskCard (g);
    else
        paintComposer (g);
}

void ComposerComponent::paintComposer (juce::Graphics& g)
{
    const auto& t = laf.theme();

    if (! chipRowRect.isEmpty())
    {
        const auto meta = laf.makeFont (norma::core::text::meta);

        for (const auto& entry : chipRemoveRects)
        {
            auto rect = entry.first;

            if (entry.second < 0 || entry.second >= contextChips.size())
                continue;

            g.setColour (token (t.surface_overlay));
            g.fillRoundedRectangle (rect.toFloat(), norma::core::radius::full);
            g.setColour (token (t.line_divider));
            g.drawRoundedRectangle (rect.toFloat().reduced (0.5f), norma::core::radius::full, norma::core::border::width);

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

    const auto meta = laf.makeFont (norma::core::text::meta);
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
    }
}

void ComposerComponent::mouseDown (const juce::MouseEvent& event)
{
    const auto position = event.getPosition();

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
    items.push_back (item);

    streamingAgentIndex = -1;
    updatePlaceholder();
    layoutEverything();
}

void ComposerComponent::appendAgentMessage (const juce::String& markdown)
{
    if (markdown.trim().isEmpty())
        return;

    Item item;
    item.kind = ItemKind::agent;
    item.text = markdown;
    items.push_back (item);

    streamingAgentIndex = static_cast<int> (items.size()) - 1;
    updatePlaceholder();
    layoutEverything();
}

void ComposerComponent::appendNotice (const juce::String& text, bool failed)
{
    if (text.trim().isEmpty())
        return;

    Item item;
    item.kind = ItemKind::notice;
    item.text = text.trim();
    item.failed = failed;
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
        item.summaries.add (juce::String());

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
    group.tools.add (event.toolName.isNotEmpty() ? event.toolName : juce::String ("studio tool"));
    group.summaries.add (event.toolSummary);
    group.expanded = true;
    group.running = true;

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
        items[static_cast<std::size_t> (streamingAgentIndex)].streaming = false;

    if (mutated && target >= 0 && target < static_cast<int> (items.size())
        && items[static_cast<std::size_t> (target)].kind == ItemKind::agent)
        items[static_cast<std::size_t> (target)].showActions = true;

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
        repaint();
        return;
    }

    if (event.kind == "disconnected")
    {
        if (turnRunning)
        {
            turnRunning = false;
            appendNotice ("Lost the connection to the agent. The draft is still here.", true);
        }

        refreshSendButton();
        repaint();
        return;
    }

    if (event.kind == "chat")
    {
        if (streamingAgentIndex >= 0 && streamingAgentIndex < static_cast<int> (items.size())
            && items[static_cast<std::size_t> (streamingAgentIndex)].kind == ItemKind::agent
            && items[static_cast<std::size_t> (streamingAgentIndex)].streaming)
        {
            items[static_cast<std::size_t> (streamingAgentIndex)].text = event.text;
        }
        else
        {
            appendAgentMessage (event.text);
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
            items.push_back (item);
            streamingAgentIndex = static_cast<int> (items.size()) - 1;
        }

        items[static_cast<std::size_t> (streamingAgentIndex)].text += event.text;
        turnRunning = true;
        refreshSendButton();
        layoutEverything();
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

        repaint();
        return;
    }

    if (event.kind == "error")
    {
        turnRunning = false;
        refreshSendButton();
        appendNotice (event.text, true);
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

    appendUserMessage (text);
    bridge.sendUserMessage (text, contextChips);

    editor->clear();
    contextChips.clear();
    turnRunning = true;
    streamingAgentIndex = -1;

    refreshSendButton();
    layoutEverything();
    focusInput();
}

void ComposerComponent::stopTurn()
{
    bridge.sendStop();

    if (streamingAgentIndex >= 0 && streamingAgentIndex < static_cast<int> (items.size()))
        items[static_cast<std::size_t> (streamingAgentIndex)].streaming = false;

    turnRunning = false;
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
    menu.addItem (4, "Attach Mix Evidence Screenshot");

    juce::Component::SafePointer<ComposerComponent> safeThis (this);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (attachButton.get()),
                        [safeThis] (int result) {
                            if (safeThis == nullptr)
                                return;

                            switch (result)
                            {
                                case 1: safeThis->attachContext ("Selected regions"); break;
                                case 2: safeThis->attachContext ("Cycle range"); break;
                                case 3: safeThis->attachContext ("Open comments"); break;
                                case 4: safeThis->attachContext ("Mix evidence"); break;
                                default: break;
                            }
                        });
}

void ComposerComponent::attachContext (const juce::String& label)
{
    if (label.trim().isEmpty())
        return;

    if (! contextChips.contains (label))
        contextChips.add (label);

    layoutEverything();
}

void ComposerComponent::removeContext (int index)
{
    if (index < 0 || index >= contextChips.size())
        return;

    contextChips.remove (index);
    layoutEverything();
}

void ComposerComponent::showGearMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Read Only (RO)", true, mode == Mode::readOnly);
    menu.addItem (2, "Read Write (RW)", true, mode == Mode::readWrite);
    menu.addItem (3, "Stop", true, mode == Mode::stopped);
    menu.addSeparator();
    menu.addItem (4, "Reconnect");
    menu.addItem (5, "Copy Status");
    menu.addSeparator();
    menu.addItem (6, "Close Composer");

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
                                case 4: safeThis->bridge.connect (AgentBridgeConfig::load()); break;
                                case 5:
                                {
                                    auto text = safeThis->bridge.getStatusLine();
                                    const auto error = safeThis->bridge.getLastError();

                                    if (error.isNotEmpty())
                                        text += "\n" + error;

                                    juce::SystemClipboard::copyTextToClipboard (text);
                                    break;
                                }
                                case 6:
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

    layoutEverything();
    repaint();
}

void ComposerComponent::closeAskCard()
{
    askOpen = false;
    askGatePainted = false;
    askPrompt.clear();
    askOptions.clear();
    askId.clear();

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

    bridge.sendAskAnswer (askId, answer);
    closeAskCard();
}

void ComposerComponent::denyAsk()
{
    if (! askOpen)
        return;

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
    appendAgentMessage (markdown);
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

} // namespace kantus
