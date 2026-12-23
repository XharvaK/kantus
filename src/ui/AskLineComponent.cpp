#include "ui/AskLineComponent.h"

#include "ui/KantusIcons.h"
#include "ui/TextFit.h"

namespace kantus {

namespace {

int px(float value) noexcept { return static_cast<int>(value); }

constexpr int kClockHz = 2;
constexpr int kLevelBars = 12;
const char* const kKeyHints[] = { "Ctrl", "Space" };
const char* const kHoldHint = "Hold";
const char* const kTalkHint = "to talk";
const char* const kNextWord = "Next";

/** JUCE would type a space for Ctrl+Space. The window's own command handles it. */
bool isCallKey(const juce::KeyPress& key)
{
    return key.isKeyCode(juce::KeyPress::spaceKey) && key.getModifiers().isCommandDown();
}

} // namespace

/** The text field. The keys that steer the list, and the key that calls the line, do not type. */
class AskLineComponent::Input final : public juce::TextEditor {
public:
    explicit Input(AskLineComponent& ownerToUse) : owner(ownerToUse) {}

    bool keyPressed(const juce::KeyPress& key) override
    {
        return ! isCallKey(key) && (owner.handleKey(key) || juce::TextEditor::keyPressed(key));
    }

    void focusGained(FocusChangeType cause) override
    {
        juce::TextEditor::focusGained(cause);
        owner.inputGotKeyboard();
    }

private:
    AskLineComponent& owner;
};

/** Auris's mark, which opens the settings for Auris. */
class AskLineComponent::MarkButton final : public juce::Button {
public:
    explicit MarkButton(AskLineComponent& ownerToUse) : juce::Button("Auris settings"), owner(ownerToUse) {}

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override
    {
        if (highlighted || down) {
            const auto& t = owner.laf.theme();
            g.setColour(NormaLookAndFeel::colour(down ? t.state_selected : t.state_hover));
            g.fillRoundedRectangle(getLocalBounds().toFloat(), norma::core::radius::sm);
        }

        drawAurisMark(g, getLocalBounds().toFloat().withSizeKeepingCentre(norma::core::size::iconLg,
                                                                          norma::core::size::iconLg),
                      owner.laf, owner.state.connected && ! owner.state.switchedOff);
    }

private:
    AskLineComponent& owner;
};

/** Hold it to talk. */
class AskLineComponent::MicrophoneButton final : public juce::Button {
public:
    explicit MicrophoneButton(AskLineComponent& ownerToUse) : juce::Button("Talk to Auris"), owner(ownerToUse)
    {
        setTooltip("Hold to talk to Auris");
        setMouseClickGrabsKeyboardFocus(false);
        onStateChange = [this] {
            if (isDown() && owner.onMicrophonePressed)
                owner.onMicrophonePressed();
        };
    }

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto& t = owner.laf.theme();
        const bool listening = owner.talk == Talk::listening;
        const auto area = getLocalBounds().toFloat();
        g.setColour(NormaLookAndFeel::colour(listening           ? t.accent_fill
                                             : highlighted || down ? t.state_hover
                                                                   : t.surface_raised));
        g.fillEllipse(area);
        g.setColour(NormaLookAndFeel::colour(listening ? t.accent_onFill : t.text_primary));
        g.strokePath(makeKantusIconPath(KantusIcon::microphone,
                                        area.withSizeKeepingCentre(norma::core::size::iconMd, norma::core::size::iconMd)),
                     juce::PathStrokeType(norma::core::focus::width, juce::PathStrokeType::curved,
                                          juce::PathStrokeType::rounded));
    }

private:
    AskLineComponent& owner;
};

//==============================================================================
AskLineComponent::AskLineComponent(AudioSession& session, commands::CommandRegistry& registry,
                                   NormaLookAndFeel& lookAndFeel)
    : laf(lookAndFeel), list(session, registry, lookAndFeel)
{
    setComponentID("kantus.askLine");
    setLookAndFeel(&laf);

    input = std::make_unique<Input>(*this);
    input->setComponentID("kantus.askLine.input");
    input->setTitle("Ask Auris or type a command");
    input->setMultiLine(false);
    input->setIndents(0, 0);
    input->setJustification(juce::Justification::centredLeft);
    input->setSelectAllWhenFocused(true);
    input->addListener(this);
    addAndMakeVisible(*input);

    markButton = std::make_unique<MarkButton>(*this);
    markButton->setComponentID("kantus.askLine.settings");
    markButton->onClick = [this] {
        if (onSettings)
            onSettings(*markButton);
    };
    addAndMakeVisible(*markButton);

    microphoneButton = std::make_unique<MicrophoneButton>(*this);
    microphoneButton->setComponentID("kantus.askLine.microphone");
    addAndMakeVisible(*microphoneButton);

    stopButton.setTooltip("Stop what Auris is doing");
    stopButton.onClick = [this] {
        if (onStop)
            onStop();
    };
    addChildComponent(stopButton);

    answerButton.setTooltip("Open the conversation and answer");
    answerButton.onClick = [this] {
        if (onAnswer)
            onAnswer();
    };
    addChildComponent(answerButton);

    list.onAsk = [this](const juce::String& words) {
        if (onAsk)
            onAsk(words);
    };
    list.onDone = [this] {
        lastWords = getText().trim();
        leave();
    };
    list.onHeightChanged = [this] { placeList(); };
    list.onExample = [this](const juce::String& words) {
        input->setText(words, false);
        input->moveCaretToEnd();
        textEditorTextChanged(*input);
    };
    list.onEverything = [this] { browseCommands(); };

    applyColours();
    refreshAskRow();
    refreshButtons();
}

AskLineComponent::~AskLineComponent()
{
    stopTimer();
    input->removeListener(this);
    setLookAndFeel(nullptr);
}

int AskLineComponent::preferredHeight() noexcept
{
    return px(norma::core::size::bar + norma::core::space::s20);
}

void AskLineComponent::applyColours()
{
    const auto& t = laf.theme();
    const auto clear = juce::Colours::transparentBlack;
    input->setColour(juce::TextEditor::backgroundColourId, clear);
    input->setColour(juce::TextEditor::outlineColourId, clear);
    input->setColour(juce::TextEditor::focusedOutlineColourId, clear);
    input->setColour(juce::TextEditor::shadowColourId, clear);
    input->setColour(juce::TextEditor::textColourId, NormaLookAndFeel::colour(t.text_primary));
    input->setColour(juce::TextEditor::highlightColourId, NormaLookAndFeel::colour(t.state_selected));
    input->setColour(juce::TextEditor::highlightedTextColourId, NormaLookAndFeel::colour(t.text_primary));
    input->setColour(juce::CaretComponent::caretColourId, NormaLookAndFeel::colour(laf.daw().track_player));
    input->applyFontToAllText(laf.makeFont(norma::core::text::body));

    answerButton.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(laf.daw().ai_fill));
    answerButton.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(laf.daw().ai_onFill));
}

void AskLineComponent::lookAndFeelChanged()
{
    if (input != nullptr)
        applyColours();

    repaint();
}

//==============================================================================
void AskLineComponent::setAurisState(const AurisState& newState)
{
    const bool startedWorking = newState.working && ! state.working;
    state = newState;

    if (state.working) {
        if (startedWorking)
            workingSinceMs = juce::Time::getMillisecondCounterHiRes() - state.workingSeconds * 1000.0;

        if (! isTimerRunning())
            startTimerHz(kClockHz);
    } else {
        stopTimer();
    }

    markButton->setTooltip(! state.connected || state.switchedOff ? "Auris isn't connected. Click for settings."
                           : state.mayChange                      ? "Auris is here and may change the song. Click for settings."
                                                                  : "Auris is here, and only looks. Click for settings.");
    refreshAskRow();
    refreshButtons();
    resized();
    repaint();
}

void AskLineComponent::refreshAskRow()
{
    using AskRow = CommandSearchList::AskRow;
    list.setAskRow(! state.connected || state.switchedOff ? AskRow::none
                   : state.canAsk()                       ? AskRow::ready
                                                          : AskRow::busy);
}

void AskLineComponent::refreshButtons()
{
    answerButton.setVisible(state.asking);
    stopButton.setVisible(state.working && ! state.asking);
}

void AskLineComponent::timerCallback()
{
    state.workingSeconds = (juce::Time::getMillisecondCounterHiRes() - workingSinceMs) / 1000.0;

    if (getText().isEmpty())
        repaint(pillBounds);
}

bool AskLineComponent::isMicrophoneHeld() const
{
    return microphoneButton->isDown();
}

void AskLineComponent::setTalk(Talk newTalk, float level)
{
    const bool changed = talk != newTalk;

    if (! changed && juce::approximatelyEqual(voiceLevel, level))
        return;

    talk = newTalk;
    voiceLevel = level;

    if (changed && (talk == Talk::listening || talk == Talk::writing) && list.isShowingExamples()) {
        list.close();
        placeList();
    }

    if (changed)
        resized();

    repaint();
}

void AskLineComponent::takeSpokenWords(const juce::String& words)
{
    const auto typed = getText().trim();
    const bool aurisReady = state.canAsk() && ! state.switchedOff;

    if (typed.isEmpty() && list.understand && list.onRequest)
        if (const auto request = list.understand(words); request.has_value() && ! request->nothingToDo && ! request->asksFirst && ! (request->usesMagenta && aurisReady)) {
            lastWords = words;
            list.onRequest(*request);
            return;
        }

    // Words that take music away wait in the line for Enter, and so do words Auris has nothing to add to.
    const auto shown = typed.isEmpty() && list.understand ? list.understand(words) : std::nullopt;
    const bool onlyShown = shown.has_value() && (shown->asksFirst || (shown->nothingToDo && ! shown->aurisMayKnow));

    if (typed.isEmpty() && aurisReady && ! onlyShown) {
        lastWords = words;

        if (onAsk)
            onAsk(words);

        return;
    }

    input->setText(typed.isEmpty() ? words : typed + " " + words, false);
    input->moveCaretToEnd();
    textEditorTextChanged(*input);
}

juce::String AskLineComponent::getPromptText() const
{
    if (talk == Talk::listening)
        return "Listening. Let go to send.";

    if (talk == Talk::writing)
        return "Writing down what you said";

    return state.working && ! state.asking ? auris_words::progressFor(state) : auris_words::promptFor(state);
}

juce::String AskLineComponent::getText() const
{
    return input->getText();
}

//==============================================================================
void AskLineComponent::focusInput()
{
    auto* focused = juce::Component::getCurrentlyFocusedComponent();

    if (focused != nullptr && ! isParentOf(focused))
        previousFocus = focused;

    if (isShowing())
        input->grabKeyboardFocus();
}

void AskLineComponent::browseCommands()
{
    focusInput();
    browsing = true;
    list.open(getText());
    placeList();
}

void AskLineComponent::leave()
{
    browsing = false;
    list.close();
    placeList();
    input->setText({}, false);
    repaint();

    auto* next = previousFocus.getComponent();
    previousFocus = nullptr;

    if (next != nullptr && next->isShowing())
        next->grabKeyboardFocus();
    else if (onKeyboardFree)
        onKeyboardFree();
}

void AskLineComponent::showExamples()
{
    if (state.working || state.asking || talk == Talk::listening || talk == Talk::writing || ! list.openExamples())
        list.close();

    placeList();
}

void AskLineComponent::inputGotKeyboard()
{
    if (list.isOpen()) {
        repaint();
        return;
    }

    if (getText().trim().isEmpty()) {
        showExamples();
    } else {
        list.open(getText());
        placeList();
    }

    repaint();
}

void AskLineComponent::textEditorFocusLost(juce::TextEditor&)
{
    // The words stay in the line, so looking something up in the song loses nothing.
    browsing = false;
    list.close();
    placeList();
    repaint();
}

void AskLineComponent::textEditorTextChanged(juce::TextEditor&)
{
    const auto text = getText();

    if (text.trim().isEmpty() && ! browsing)
        showExamples();
    else if (list.isOpen() && ! list.isShowingExamples())
        list.setQuery(text);
    else
        list.open(text);

    placeList();
    repaint();
}

void AskLineComponent::setTextForTest(const juce::String& text)
{
    input->setText(text, false);
    textEditorTextChanged(*input);
}

bool AskLineComponent::handleKey(const juce::KeyPress& key)
{
    const auto code = key.getKeyCode();
    const bool plain = ! key.getModifiers().isAnyModifierKeyDown();

    if (isCallKey(key))
        return false;

    if (key == juce::KeyPress(juce::KeyPress::escapeKey)) {
        if (talk == Talk::writing && onForgetSpoken) {
            onForgetSpoken();
            return true;
        }

        if (const auto text = getText().trim(); text.isNotEmpty())
            lastWords = text;
        else if (! list.isOpen() && onEscape)
            onEscape();

        leave();
        return true;
    }

    if (key == juce::KeyPress(juce::KeyPress::returnKey)) {
        if (list.isOpen())
            list.activateSelected();

        // There is nothing to do, or nothing knew these words: the next ones typed replace them.
        // Once an answer is read, Enter puts it away.
        if (list.isOpen() && list.filteredItems().empty()) {
            if (list.isOnlyAnswer() && input->getHighlightedRegion().getLength() == getText().length()) {
                lastWords = getText().trim();
                leave();
                return true;
            }

            input->selectAll();
        }

        placeList();
        return true;
    }

    if (plain && (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)) {
        if (list.isOpen()) {
            list.moveSelection(code == juce::KeyPress::upKey ? -1 : 1);
        } else if (code == juce::KeyPress::upKey && getText().isEmpty() && lastWords.isNotEmpty()) {
            input->setText(lastWords, true);
            input->moveCaretToEnd();
        } else if (code == juce::KeyPress::downKey && getText().isEmpty()) {
            browseCommands();
        }

        return true;
    }

    if (plain && list.isOpen() && (code == juce::KeyPress::pageUpKey || code == juce::KeyPress::pageDownKey)) {
        const int page = juce::jmax(1, list.getVisibleRowCount() - 1);
        const int last = static_cast<int>(list.filteredItems().size()) - 1;
        const int target = juce::jlimit(0, juce::jmax(0, last),
                                        list.getSelectedIndex() + (code == juce::KeyPress::pageUpKey ? -page : page));
        list.moveSelection(target - list.getSelectedIndex());
        return true;
    }

    return false;
}

//==============================================================================
void AskLineComponent::placeList()
{
    auto* parent = list.getParentComponent();

    if (parent == nullptr)
        return;

    if (! list.isOpen()) {
        if (onListPlaced)
            onListPlaced();

        return;
    }

    const auto pill = parent->getLocalArea(this, pillBounds);
    const int gap = px(norma::core::space::s8);
    const int margin = px(norma::core::space::s12);
    // Examples are short, and leave the song in sight.
    const int width = juce::jmin(parent->getWidth() - 2 * margin,
                                 list.isShowingExamples() ? px(norma::core::space::s48 * 7.0f)
                                                          : juce::jlimit(px(norma::core::space::s48 * 11.0f),
                                                                         px(norma::core::space::s48 * 15.0f), pill.getWidth()));
    const int bottom = pill.getY() - gap;
    const int height = list.preferredHeight(bottom - px(norma::core::space::s48 * 2.0f));
    const int x = juce::jlimit(margin, juce::jmax(margin, parent->getWidth() - margin - width), pill.getX());
    list.setBounds(x, bottom - height, width, height);

    if (onListPlaced)
        onListPlaced();
}

void AskLineComponent::setNextSteps(const juce::StringArray& labels)
{
    nextButtons.clear();

    for (int i = 0; i < labels.size(); ++i) {
        auto* button = nextButtons.add(new juce::TextButton(labels[i]));
        button->setComponentID("kantus.askLine.next." + juce::String(i));
        button->setMouseClickGrabsKeyboardFocus(false);
        button->onClick = [this, i] {
            // The answer may take the buttons away, so nothing here runs after it.
            juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<AskLineComponent>(this), i] {
                if (safeThis != nullptr && safeThis->onNextStep)
                    safeThis->onNextStep(i);
            });
        };
        addAndMakeVisible(button);
    }

    resized();
    repaint();
}

int AskLineComponent::getNumNextStepsShown() const noexcept
{
    int shown = 0;

    for (const auto* button : nextButtons)
        shown += button->isVisible() ? 1 : 0;

    return shown;
}

/** Takes the room for the buttons from the right. The line keeps enough for a sentence. */
void AskLineComponent::layoutNextSteps(juce::Rectangle<int>& area)
{
    const auto font = laf.makeFont(norma::core::text::label);
    const int gap = px(norma::core::space::s8);
    const int word = juce::GlyphArrangement::getStringWidthInt(font, kNextWord) + px(norma::core::space::s16) + gap;
    // The first one goes before the key hint, the others need room beside it.
    const int room = area.getWidth() - px(norma::core::space::s48 * 11.0f) - word;
    const int roomForOne = room + px(norma::core::space::s48 * 2.0f);
    int used = 0, fitting = 0;

    for (auto* button : nextButtons) {
        const int width = laf.fittedWidth(*button) + gap;
        const bool fits = fitting == nextButtons.indexOf(button) && used + width <= (fitting == 0 ? roomForOne : room);
        button->setVisible(fits);

        if (fits) {
            used += width;
            ++fitting;
        }
    }

    nextWordBounds = {};

    if (fitting == 0)
        return;

    auto strip = area.removeFromRight(used + word);
    strip.removeFromLeft(px(norma::core::space::s16));
    nextWordBounds = strip.removeFromLeft(word - px(norma::core::space::s16) - gap);

    for (int i = 0; i < fitting; ++i) {
        strip.removeFromLeft(gap);
        const int height = px(norma::core::size::controlLg);
        nextButtons[i]->setBounds(strip.removeFromLeft(laf.fittedWidth(*nextButtons[i])).withSizeKeepingCentre(laf.fittedWidth(*nextButtons[i]), height));
    }
}

int AskLineComponent::keyHintWidth() const
{
    const auto font = laf.makeFont(norma::core::text::label);
    int width = 0;

    for (const auto* key : kKeyHints)
        width += juce::GlyphArrangement::getStringWidthInt(font, key) + px(norma::core::space::s12 + norma::core::space::s6);

    if (talk != Talk::unavailable)
        width += juce::GlyphArrangement::getStringWidthInt(font, kHoldHint) + px(norma::core::space::s6)
                 + juce::GlyphArrangement::getStringWidthInt(font, kTalkHint) + px(norma::core::space::s6);

    return width;
}

void AskLineComponent::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s12), px(norma::core::space::s8 + norma::core::space::s2));
    const int control = px(norma::core::size::controlLg);
    markButton->setBounds(area.removeFromLeft(control).withSizeKeepingCentre(control, control));
    area.removeFromLeft(px(norma::core::space::s8));
    layoutNextSteps(area);
    pillBounds = area;

    auto inside = area.reduced(px(norma::core::space::s6), px(norma::core::space::s6));
    inside.removeFromLeft(px(norma::core::space::s12));
    microphoneButton->setBounds(inside.removeFromRight(inside.getHeight()));
    inside.removeFromRight(px(norma::core::space::s8));

    for (auto* button : { &stopButton, &answerButton })
        if (button->isVisible()) {
            button->setBounds(inside.removeFromRight(laf.fittedWidth(*button)));
            inside.removeFromRight(px(norma::core::space::s8));
        }

    // The key hint leaves before the words get cut.
    const int hint = keyHintWidth();
    const bool roomForHint = ! stopButton.isVisible() && ! answerButton.isVisible()
                             && inside.getWidth() > hint + px(norma::core::space::s48 * 8.0f);
    keyHintBounds = roomForHint ? inside.removeFromRight(hint) : juce::Rectangle<int>();
    if (roomForHint)
        inside.removeFromRight(px(norma::core::space::s12));
    input->setBounds(inside);
    placeList();
}

void AskLineComponent::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(getLocalBounds().removeFromTop(px(norma::core::border::width)));

    if (! nextWordBounds.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText(kNextWord, nextWordBounds, juce::Justification::centredLeft, false);
    }

    const bool hearing = talk == Talk::listening || talk == Talk::writing;
    const bool active = hearing || input->hasKeyboardFocus(true) || state.working || state.asking;
    const float line = active ? norma::core::focus::width : norma::core::border::width;
    const auto pill = pillBounds.toFloat().reduced(line * 0.5f);
    const float corner = pill.getHeight() * 0.5f;
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(pill, corner);
    // Cyan while it is the user's turn to speak.
    g.setColour(NormaLookAndFeel::colour(hearing ? t.accent_text : active ? laf.daw().track_player : t.line_edge));
    g.drawRoundedRectangle(pill, corner, line);

    // The words sit under the field, so they show with the keyboard in it as well.
    if (getText().isEmpty()) {
        const bool alive = state.working || state.asking;
        g.setColour(NormaLookAndFeel::colour(hearing ? t.accent_text : alive ? laf.daw().ai_text : t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::body));
        text_fit::drawSingleLine(g, getPromptText(),
                                 input->getBounds().withTrimmedLeft(px(norma::core::space::s2)),
                                 juce::Justification::centredLeft);
    }

    if (keyHintBounds.isEmpty())
        return;

    if (talk == Talk::listening)
        paintVoiceLevel(g);
    else if (! hearing && getText().isEmpty() && ! input->hasKeyboardFocus(true))
        paintKeyHint(g);
}

void AskLineComponent::paintKeyHint(juce::Graphics& g) const
{
    const auto& t = laf.theme();
    const auto font = laf.makeFont(norma::core::text::label);
    auto row = keyHintBounds;
    g.setFont(font);

    if (talk != Talk::unavailable) {
        const int width = juce::GlyphArrangement::getStringWidthInt(font, kHoldHint);
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.drawText(kHoldHint, row.removeFromLeft(width + px(norma::core::space::s6)), juce::Justification::centredLeft, false);
    }

    for (const auto* key : kKeyHints) {
        const int width = juce::GlyphArrangement::getStringWidthInt(font, key) + px(norma::core::space::s12);
        const auto cap = row.removeFromLeft(width).withSizeKeepingCentre(width, px(norma::core::space::s20));
        row.removeFromLeft(px(norma::core::space::s6));
        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRoundedRectangle(cap.toFloat(), norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.drawText(key, cap, juce::Justification::centred, false);
    }

    if (talk != Talk::unavailable)
        g.drawText(kTalkHint, row, juce::Justification::centredLeft, false);
}

/** A row of bars that light up from the left, so the user sees that the right microphone is on. */
void AskLineComponent::paintVoiceLevel(juce::Graphics& g) const
{
    const auto& t = laf.theme();
    const float width = norma::core::space::s4;
    const float step = width + norma::core::space::s4;
    const float height = norma::core::space::s16;
    const auto row = keyHintBounds.toFloat();
    float x = row.getRight() - norma::core::space::s6 - step * static_cast<float>(kLevelBars) + norma::core::space::s4;

    for (int bar = 0; bar < kLevelBars; ++bar, x += step) {
        const bool lit = voiceLevel * static_cast<float>(kLevelBars) > static_cast<float>(bar);
        g.setColour(NormaLookAndFeel::colour(lit ? t.accent_text : t.line_divider));
        g.fillRoundedRectangle(x, row.getCentreY() - height * 0.5f, width, height, norma::core::radius::xs);
    }
}

} // namespace kantus
