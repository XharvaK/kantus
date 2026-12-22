#include "ui/MusicalTypingWindow.h"

#include "ui/NoteNames.h"
#include "ui/TextFit.h"

#include <cmath>
#include <iterator>

namespace kantus {
namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

// The palette geometry fixed by the brief, expressed on the Norma 8 point grid.
constexpr int kPaletteWidth = static_cast<int>(norma::core::space::s32 * 21.0f);   // 672
constexpr const char* kPitchModReadout = "Bend: 1 / 2   Wheel: 3 to 8";
constexpr int kPaletteHeight = static_cast<int>(norma::core::space::s8 * 24.5f);   // 196

constexpr int kMidiChannel = 1;
constexpr int kMinOctave = -2;   // C-2 is MIDI 0
constexpr int kMaxOctave = 7;    // C7 is MIDI 108
constexpr int kMinVelocity = 16;
constexpr int kMaxVelocity = 127;
constexpr int kVelocityStep = 16;
constexpr int kMaxSentMessages = 64;

constexpr int kWhiteKeyCount = 11;
constexpr int kBlackKeyCount = 7;
constexpr int kKeyCount = kWhiteKeyCount + kBlackKeyCount;

/** Mod wheel values for the 3..8 keys. */
constexpr int kModWheelValues[] = { 0, 32, 64, 96, 112, 127 };

/** One computer key and the note it plays, relative to the octave's C. */
struct KeyDef {
    int keyCode;
    int semitone;
    const char* label;
    bool black;
    int whiteSlot;   // black keys only: the white key the black key sits after
};

// Index order matters: the first eleven entries are the white keys, left to right, then the
// seven black keys. The sheet's KeyCard lookup and the paint pass both rely on it.
constexpr KeyDef kKeys[kKeyCount] = {
    { 'A', 0, "A", false, 0 },
    { 'S', 2, "S", false, 1 },
    { 'D', 4, "D", false, 2 },
    { 'F', 5, "F", false, 3 },
    { 'G', 7, "G", false, 4 },
    { 'H', 9, "H", false, 5 },
    { 'J', 11, "J", false, 6 },
    { 'K', 12, "K", false, 7 },
    { 'L', 14, "L", false, 8 },
    { ';', 16, ";", false, 9 },
    { '\'', 17, "'", false, 10 },
    { 'W', 1, "W", true, 0 },
    { 'E', 3, "E", true, 1 },
    { 'T', 6, "T", true, 3 },
    { 'Y', 8, "Y", true, 4 },
    { 'U', 10, "U", true, 5 },
    { 'O', 13, "O", true, 7 },
    { 'P', 15, "P", true, 8 },
};

static_assert(std::size(kKeys) == kKeyCount, "The 18 key layout must stay complete");
static_assert(kMaxOctave * 12 + 12 * 2 + 17 <= 127, "The top of the keyboard must stay in MIDI range");

/** A shifted punctuation key (":" for ";", "\"" for "'") plays the same note. */
int normaliseKeyCode(const juce::KeyPress& key) noexcept
{
    const int code = key.getKeyCode();

    if (code >= 'a' && code <= 'z')
        return code - 'a' + 'A';

    if (code == ':')
        return ';';

    if (code == '"')
        return '\'';

    return code;
}

int indexOfComputerKey(int keyCode) noexcept
{
    for (int i = 0; i < kKeyCount; ++i)
        if (kKeys[i].keyCode == keyCode)
            return i;

    return -1;
}

bool isPitchDownKey(int keyCode) noexcept
{
    return keyCode == '1' || keyCode == '2';
}

} // namespace

//==============================================================================
/** The always-on-top window that hosts the palette. It never owns the palette component. */
class MusicalTypingWindow::PaletteWindow final : public juce::DocumentWindow {
public:
    PaletteWindow(MusicalTypingWindow& ownerContent,
                  NormaLookAndFeel& lookAndFeel,
                  juce::Component* anchor)
        : juce::DocumentWindow("Musical Typing",
                               NormaLookAndFeel::colour(lookAndFeel.theme().surface_overlay),
                               juce::DocumentWindow::allButtons),
          ownerComponent(&ownerContent)
    {
        setUsingNativeTitleBar(false);
        setTitleBarButtonsRequired(0, false);
        setTitleBarHeight(0);
        setContentNonOwned(&ownerContent, true);
        setResizable(false, false);
        setAlwaysOnTop(true);
        centreAroundComponent(anchor, getWidth(), getHeight());
    }

    ~PaletteWindow() override
    {
        clearContentComponent();
    }

    void closeButtonPressed() override
    {
        if (auto* owner = ownerComponent.getComponent())
            owner->close();
    }

private:
    juce::Component::SafePointer<MusicalTypingWindow> ownerComponent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PaletteWindow)
};

//==============================================================================
MusicalTypingWindow::MusicalTypingWindow(AudioSession& sessionToUse, NormaLookAndFeel& lookAndFeel)
    : session(sessionToUse),
      laf(lookAndFeel)
{
    heldNotes.fill(-1);

    setLookAndFeel(&laf);
    setTitle("Musical Typing");
    setWantsKeyboardFocus(true);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);

    closeButton.setWantsKeyboardFocus(false);   // the palette itself takes the keys
    closeButton.onClick = [this] { close(); };
    addAndMakeVisible(closeButton);

    setSize(kPaletteWidth, kPaletteHeight);
    applyThemeColours();
    updateHeaderBounds();
}

MusicalTypingWindow::~MusicalTypingWindow()
{
    stopTimer();
    releaseAllHeldNotes();
    removeKeyListener(this);

    const bool wasOpen = window != nullptr;

    if (window != nullptr) {
        auto* palette = window.release();
        palette->clearContentComponent();
        delete palette;
    }

    setLookAndFeel(nullptr);

    if (wasOpen && onClosed)
        onClosed();
}

//==============================================================================
void MusicalTypingWindow::showOver(juce::Component* anchor)
{
    if (window != nullptr) {
        window->toFront(true);
        return;
    }

    window = std::make_unique<PaletteWindow>(*this, laf, anchor);
    addKeyListener(this);
    startTimerHz(50);
    window->setVisible(true);
    grabKeyboardFocus();
    updateHeaderBounds();
    repaint();
}

void MusicalTypingWindow::close()
{
    releaseAllHeldNotes();
    stopTimer();
    removeKeyListener(this);

    const bool wasOpen = window != nullptr;

    if (window != nullptr) {
        // The window owns no part of this component, so detach first and free the window once the
        // message that asked for the close has returned.
        auto* palette = window.release();
        palette->clearContentComponent();
        palette->setVisible(false);

        juce::MessageManager::callAsync([palette] { delete palette; });
    }

    if (wasOpen && onClosed)
        onClosed();
}

bool MusicalTypingWindow::isOpen() const noexcept
{
    return window != nullptr && window->isVisible();
}

//==============================================================================
void MusicalTypingWindow::setTargetTrackName(const juce::String& name)
{
    if (targetTrackName == name)
        return;

    targetTrackName = name;
    updateHeaderBounds();
    repaint();
}

juce::String MusicalTypingWindow::getTargetTrackName() const
{
    return targetTrackName;
}

//==============================================================================
int MusicalTypingWindow::getHeldNoteCountForTest() const noexcept
{
    int count = 0;

    for (const int note : heldNotes)
        if (note >= 0)
            ++count;

    return count;
}

juce::String MusicalTypingWindow::getOctaveReadoutForTest() const
{
    return octaveReadout();
}

juce::String MusicalTypingWindow::getVelocityReadoutForTest() const
{
    return velocityReadout();
}

juce::String MusicalTypingWindow::getSustainReadoutForTest() const
{
    return sustainReadout();
}

bool MusicalTypingWindow::handleKeyPressForTest(const juce::KeyPress& key)
{
    return handleKey(key);
}

void MusicalTypingWindow::handleKeyReleaseForTest(const juce::KeyPress& key)
{
    releaseKey(key);
}

void MusicalTypingWindow::setOctaveForTest(int newOctave)
{
    setOctave(newOctave);
}

void MusicalTypingWindow::setVelocityForTest(int newVelocity)
{
    setVelocity(newVelocity);
}

int MusicalTypingWindow::getOctaveForTest() const
{
    return octave;
}

int MusicalTypingWindow::getVelocityForTest() const
{
    return velocity;
}

//==============================================================================
bool MusicalTypingWindow::keyPressed(const juce::KeyPress& key, juce::Component*)
{
    return handleKey(key);
}

bool MusicalTypingWindow::keyStateChanged(bool, juce::Component*)
{
    return pollPhysicalKeys();
}

void MusicalTypingWindow::timerCallback()
{
    const bool changed = pollPhysicalKeys();
    springPitchBend();

    if (changed)
        repaint();
}

//==============================================================================
bool MusicalTypingWindow::handleKey(const juce::KeyPress& key)
{
    const int code = normaliseKeyCode(key);

    // Escape only closes when nothing is sounding, so no note can be left behind.
    if (code == juce::KeyPress::escapeKey) {
        if (getHeldNoteCountForTest() == 0) {
            close();
            return true;
        }

        return false;
    }

    if (code == 'Z') {
        shiftOctave(-1);
        return true;
    }

    if (code == 'X') {
        shiftOctave(1);
        return true;
    }

    if (code == 'C') {
        setVelocity(velocity - kVelocityStep);
        return true;
    }

    if (code == 'V') {
        setVelocity(velocity + kVelocityStep);
        return true;
    }

    if (code == juce::KeyPress::tabKey) {
        setSustain(! sustainDown);
        return true;
    }

    if (code == '1') {
        setPitchBendTarget(-1.0f);
        return true;
    }

    if (code == '2') {
        setPitchBendTarget(1.0f);
        return true;
    }

    for (int i = 0; i < static_cast<int>(std::size(kModWheelValues)); ++i) {
        if (code == '3' + i) {
            sendModWheel(kModWheelValues[i]);
            return true;
        }
    }

    const int keyIndex = indexOfComputerKey(code);

    if (keyIndex >= 0) {
        startNote(keyIndex);
        return true;
    }

    return false;
}

void MusicalTypingWindow::releaseKey(const juce::KeyPress& key)
{
    const int code = normaliseKeyCode(key);
    const int keyIndex = indexOfComputerKey(code);

    if (keyIndex >= 0) {
        stopNote(keyIndex);
        return;
    }

    if (code == juce::KeyPress::tabKey) {
        setSustain(false);
        return;
    }

    if (isPitchDownKey(code)) {
        // The bend springs back to centre on its own; releasing one of the two keys only drops
        // the target when neither is still down.
        if (! juce::KeyPress::isKeyCurrentlyDown('1') && ! juce::KeyPress::isKeyCurrentlyDown('2'))
            setPitchBendTarget(0.0f);
    }
}

bool MusicalTypingWindow::pollPhysicalKeys()
{
    bool changed = false;

    for (int i = 0; i < kKeyCount; ++i) {
        const bool down = juce::KeyPress::isKeyCurrentlyDown(kKeys[i].keyCode);

        if (down && heldNotes[static_cast<std::size_t>(i)] < 0) {
            startNote(i);
            changed = true;
        } else if (! down && heldNotes[static_cast<std::size_t>(i)] >= 0) {
            stopNote(i);
            changed = true;
        }
    }

    const bool tabDown = juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::tabKey);

    if (tabDown != sustainDown) {
        setSustain(tabDown);
        changed = true;
    }

    if (! juce::KeyPress::isKeyCurrentlyDown('1') && ! juce::KeyPress::isKeyCurrentlyDown('2')
        && pitchTarget != 0.0f) {
        setPitchBendTarget(0.0f);
        changed = true;
    }

    return changed;
}

//==============================================================================
void MusicalTypingWindow::startNote(int keyIndex)
{
    if (! juce::isPositiveAndBelow(keyIndex, kKeyCount))
        return;

    if (heldNotes[static_cast<std::size_t>(keyIndex)] >= 0)
        return;

    const int note = juce::jlimit(0, 127, baseNote() + kKeys[keyIndex].semitone);
    heldNotes[static_cast<std::size_t>(keyIndex)] = note;

    sendMessage(juce::MidiMessage::noteOn(kMidiChannel, note,
                                          static_cast<juce::uint8>(juce::jlimit(1, 127, velocity))));
    repaint();
}

void MusicalTypingWindow::stopNote(int keyIndex)
{
    if (! juce::isPositiveAndBelow(keyIndex, kKeyCount))
        return;

    const int note = heldNotes[static_cast<std::size_t>(keyIndex)];

    if (note < 0)
        return;

    heldNotes[static_cast<std::size_t>(keyIndex)] = -1;
    sendMessage(juce::MidiMessage::noteOff(kMidiChannel, note));
    repaint();
}

void MusicalTypingWindow::releaseAllHeldNotes()
{
    for (int i = 0; i < kKeyCount; ++i)
        stopNote(i);

    if (sustainDown)
        setSustain(false);
}

void MusicalTypingWindow::shiftOctave(int delta)
{
    setOctave(octave + delta);
}

/** Changing the octave first sends a note-off for every held note, so nothing is ever stuck. */
void MusicalTypingWindow::setOctave(int newOctave)
{
    const int clamped = juce::jlimit(kMinOctave, kMaxOctave, newOctave);

    if (clamped == octave)
        return;

    releaseAllHeldNotes();
    octave = clamped;
    updateHeaderBounds();
    repaint();
}

void MusicalTypingWindow::setVelocity(int newVelocity)
{
    const int clamped = juce::jlimit(kMinVelocity, kMaxVelocity, newVelocity);

    if (clamped == velocity)
        return;

    velocity = clamped;
    updateHeaderBounds();
    repaint();
}

void MusicalTypingWindow::setSustain(bool shouldHold)
{
    if (sustainDown == shouldHold)
        return;

    sustainDown = shouldHold;
    sendMessage(juce::MidiMessage::controllerEvent(kMidiChannel, 64, shouldHold ? 127 : 0));
    updateHeaderBounds();
    repaint();
}

//==============================================================================
void MusicalTypingWindow::setPitchBendTarget(float semitones)
{
    pitchTarget = juce::jlimit(-1.0f, 1.0f, semitones);
}

void MusicalTypingWindow::springPitchBend()
{
    if (std::abs(pitchSemitones - pitchTarget) < 0.001f) {
        if (pitchSemitones != pitchTarget) {
            pitchSemitones = pitchTarget;
            sendPitchWheel();
        }

        return;
    }

    pitchSemitones += (pitchTarget - pitchSemitones) * 0.35f;
    sendPitchWheel();
}

void MusicalTypingWindow::sendPitchWheel()
{
    // The palette bends by one semitone each way, so the wheel position follows the bend curve.
    const int wheel = juce::MidiMessage::pitchbendToPitchwheelPos(pitchSemitones, 1.0f);

    if (wheel == lastPitchWheel)
        return;

    lastPitchWheel = wheel;
    sendMessage(juce::MidiMessage::pitchWheel(kMidiChannel, wheel));
}

void MusicalTypingWindow::sendModWheel(int value)
{
    sendMessage(juce::MidiMessage::controllerEvent(kMidiChannel, 1, juce::jlimit(0, 127, value)));
}

void MusicalTypingWindow::sendMessage(juce::MidiMessage message)
{
    message.setTimeStamp(juce::Time::getMillisecondCounterHiRes() / 1000.0);

    sentMessages.push_back(message);

    if (static_cast<int>(sentMessages.size()) > kMaxSentMessages)
        sentMessages.erase(sentMessages.begin());

    // The live virtual MIDI input for the selected track, through AudioSession.
    session.sendMusicalTypingMidiMessage(message);
}

//==============================================================================
int MusicalTypingWindow::baseNote() const noexcept
{
    return 12 * (octave + 2);
}

juce::Colour MusicalTypingWindow::velocityColour() const
{
    const auto& d = laf.daw();

    if (velocity >= 112)
        return NormaLookAndFeel::colour(d.velocity_peak);

    if (velocity >= 80)
        return NormaLookAndFeel::colour(d.velocity_loud);

    if (velocity >= 48)
        return NormaLookAndFeel::colour(d.velocity_mid);

    return NormaLookAndFeel::colour(d.velocity_soft);
}

juce::String MusicalTypingWindow::playingReadout() const
{
    return targetTrackName.isNotEmpty() ? targetTrackName : juce::String("No track selected");
}

juce::String MusicalTypingWindow::octaveReadout() const
{
    return "Octave: " + note_names::forMidiNote(baseNote()) + " (Z / X)";
}

juce::String MusicalTypingWindow::velocityReadout() const
{
    return "Loudness: " + juce::String(velocity) + " (C / V)";
}

juce::String MusicalTypingWindow::sustainReadout() const
{
    return juce::String("Sustain: ") + (sustainDown ? "On" : "Off") + " (Tab)";
}

//==============================================================================
void MusicalTypingWindow::applyThemeColours()
{
    const auto& t = laf.theme();

    closeButton.setColour(juce::TextButton::buttonColourId,
                          NormaLookAndFeel::colour(t.surface_raised));
    closeButton.setColour(juce::TextButton::textColourOffId,
                          NormaLookAndFeel::colour(t.text_secondary));
}

void MusicalTypingWindow::lookAndFeelChanged()
{
    applyThemeColours();
    updateHeaderBounds();
    repaint();
}

void MusicalTypingWindow::resized()
{
    updateHeaderBounds();
}

//==============================================================================
void MusicalTypingWindow::updateHeaderBounds()
{
    auto strip = getLocalBounds()
                     .withHeight(px(norma::core::size::row))
                     .reduced(px(norma::core::space::s8), 0);

    closeButton.setBounds(strip.removeFromRight(px(norma::core::space::s48))
                              .withSizeKeepingCentre(px(norma::core::space::s48),
                                                     px(norma::core::size::controlSm)));

    const auto font = laf.makeFont(norma::core::text::label);
    const int padding = px(norma::core::space::s12);

    // Right to left, the fixed readouts; whatever is left shows the playing track and is cut
    // with an ellipsis when the name is longer than the strip.
    auto takeForText = [&strip, &font, padding](const juce::String& text) {
        const int width = static_cast<int>(std::ceil(text_fit::widthOf(font, text))) + padding;
        return strip.removeFromRight(width);
    };

    pitchModBounds = takeForText(kPitchModReadout);
    sustainBounds = takeForText(sustainReadout());
    velocityBounds = takeForText(velocityReadout());
    octaveBounds = takeForText(octaveReadout());
    playingBounds = strip;
}

juce::Rectangle<float> MusicalTypingWindow::keyboardBounds() const
{
    auto area = getLocalBounds().toFloat();
    area.removeFromTop(norma::core::size::row);
    return area.reduced(norma::core::space::s8, norma::core::space::s6);
}

juce::Rectangle<float> MusicalTypingWindow::whiteKeyBounds(int whiteIndex) const
{
    const auto area = keyboardBounds();
    const float whiteWidth = area.getWidth() / static_cast<float>(kWhiteKeyCount);

    return { area.getX() + static_cast<float>(whiteIndex) * whiteWidth,
             area.getY(),
             whiteWidth - norma::core::border::width,
             area.getHeight() };
}

juce::Rectangle<float> MusicalTypingWindow::blackKeyBounds(int blackIndex) const
{
    const auto area = keyboardBounds();
    const float whiteWidth = area.getWidth() / static_cast<float>(kWhiteKeyCount);
    const float blackWidth = whiteWidth * 0.62f;
    const float blackHeight = area.getHeight() * 0.62f;
    const int slot = kKeys[kWhiteKeyCount + blackIndex].whiteSlot;

    return { area.getX() + static_cast<float>(slot + 1) * whiteWidth - blackWidth * 0.5f,
             area.getY(),
             blackWidth,
             blackHeight };
}

int MusicalTypingWindow::keyIndexAt(juce::Point<float> position) const
{
    for (int b = 0; b < kBlackKeyCount; ++b)
        if (blackKeyBounds(b).contains(position))
            return kWhiteKeyCount + b;

    for (int w = 0; w < kWhiteKeyCount; ++w)
        if (whiteKeyBounds(w).contains(position))
            return w;

    return -1;
}

//==============================================================================
void MusicalTypingWindow::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);

    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRoundedRectangle(bounds, norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(bounds, norma::core::radius::md, norma::core::border::width);

    paintHeader(g);
    paintKeyboard(g);
}

void MusicalTypingWindow::paintHeader(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto font = laf.makeFont(norma::core::text::label);

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(px(norma::core::space::s8),
               px(norma::core::size::row) - px(norma::core::border::width),
               getWidth() - px(norma::core::space::s16),
               px(norma::core::border::width));

    g.setFont(laf.makeFont(norma::core::text::strong));
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    text_fit::drawSingleLine(g, playingReadout(), playingBounds, juce::Justification::centredLeft);
    g.setFont(font);

    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    text_fit::drawSingleLine(g, octaveReadout(), octaveBounds, juce::Justification::centredLeft);
    text_fit::drawSingleLine(g, velocityReadout(), velocityBounds, juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(sustainDown ? t.accent_text : t.text_secondary));
    text_fit::drawSingleLine(g, sustainReadout(), sustainBounds, juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    text_fit::drawSingleLine(g, kPitchModReadout, pitchModBounds,
                             juce::Justification::centredLeft);
}

void MusicalTypingWindow::paintKeyboard(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto font = laf.makeFont(norma::core::text::label);
    const float radius = norma::core::radius::xs;
    const float labelHeight = norma::core::space::s16;

    // White keys first, then the black keys over them.
    for (int i = 0; i < kWhiteKeyCount; ++i) {
        const auto bounds = whiteKeyBounds(i);
        const bool held = heldNotes[static_cast<std::size_t>(i)] >= 0;

        g.setColour(NormaLookAndFeel::colour(held ? t.accent_fill : d.piano_whiteKey));
        g.fillRoundedRectangle(bounds, radius);

        if (held) {
            const auto band = bounds.withTrimmedTop(bounds.getHeight() * 0.82f)
                                   .reduced(norma::core::border::width);
            g.setColour(velocityColour());
            g.fillRect(band);
        }

        g.setColour(NormaLookAndFeel::colour(held ? t.accent_fill : t.line_edge));
        g.drawRoundedRectangle(bounds, radius, norma::core::border::width);

        g.setColour(NormaLookAndFeel::colour(held ? t.accent_onFill : d.piano_whiteKeyText));
        g.setFont(font);
        g.drawText(kKeys[i].label,
                   bounds.withTrimmedTop(bounds.getHeight() - labelHeight).toNearestInt(),
                   juce::Justification::centred, false);
    }

    for (int b = 0; b < kBlackKeyCount; ++b) {
        const int keyIndex = kWhiteKeyCount + b;
        const auto bounds = blackKeyBounds(b);
        const bool held = heldNotes[static_cast<std::size_t>(keyIndex)] >= 0;

        g.setColour(NormaLookAndFeel::colour(held ? t.accent_fill : d.piano_blackKey));
        g.fillRoundedRectangle(bounds, radius);

        if (held) {
            const auto band = bounds.withTrimmedTop(bounds.getHeight() * 0.78f)
                                   .reduced(norma::core::border::width);
            g.setColour(velocityColour());
            g.fillRect(band);
        }

        g.setColour(NormaLookAndFeel::colour(held ? t.accent_fill : t.line_edge));
        g.drawRoundedRectangle(bounds, radius, norma::core::border::width);

        g.setColour(NormaLookAndFeel::colour(held ? t.accent_onFill : d.piano_blackKeyText));
        g.setFont(font);
        g.drawText(kKeys[keyIndex].label,
                   bounds.withTrimmedTop(bounds.getHeight() - labelHeight).toNearestInt(),
                   juce::Justification::centred, false);
    }
}

//==============================================================================
void MusicalTypingWindow::mouseDown(const juce::MouseEvent& event)
{
    if (event.y < px(norma::core::size::row))
        return;

    const int keyIndex = keyIndexAt(event.position);

    if (keyIndex >= 0) {
        mouseKeyIndex = keyIndex;
        startNote(keyIndex);
    }
}

void MusicalTypingWindow::mouseUp(const juce::MouseEvent&)
{
    if (mouseKeyIndex >= 0) {
        stopNote(mouseKeyIndex);
        mouseKeyIndex = -1;
    }
}

} // namespace kantus
