#pragma once

#include "engine/AudioSession.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>
#include <vector>

namespace kantus {

/**
    Logic-style Musical Typing palette.

    An 18 key on-screen keyboard spanning C to F' as one octave plus a fourth. The computer
    keyboard plays it (A S D F G H J K L ; ' for the white keys, W E T Y U O P for the black
    ones), Z and X shift the octave, C and V set the velocity, Tab holds the sustain pedal,
    1 and 2 bend the pitch and 3 to 8 set the mod wheel.

    Every message plays live through the session's Musical Typing router (Tracktion's
    AudioTrack::injectLiveMidiMessage plus retrospective/MIDI-activity tracking), so the
    target track plays through whatever instrument it hosts. The
    45..60 Hz timer polls the physical keys in addition to keyStateChanged, so a note-off is
    never missed when a key comes up while the palette has no focus.

    Paint reads only Norma tokens: daw.piano.whiteKey / blackKey with their text tokens,
    accent_fill for a held key, and daw.velocity.* for the velocity band of a struck key.
*/
class MusicalTypingWindow final : public juce::Component,
                                  private juce::Timer,
                                  private juce::KeyListener {
public:
    explicit MusicalTypingWindow(AudioSession& session, NormaLookAndFeel& laf);
    ~MusicalTypingWindow() override;

    /** Shows the palette as a small always-on-top window above the anchor, or brings it forward. */
    void showOver(juce::Component* anchor);
    void close();
    bool isOpen() const noexcept;

    /** Invoked when the palette closes (button, Escape, toggle, or teardown). */
    std::function<void()> onClosed;

    void setTargetTrackName(const juce::String& name);
    juce::String getTargetTrackName() const;

    //==============================================================================
    // Test seams
    int getHeldNoteCountForTest() const noexcept;
    juce::String getOctaveReadoutForTest() const;
    juce::String getVelocityReadoutForTest() const;
    juce::String getSustainReadoutForTest() const;
    bool handleKeyPressForTest(const juce::KeyPress&);
    void setOctaveForTest(int octave);
    void setVelocityForTest(int velocity);
    int getOctaveForTest() const;
    int getVelocityForTest() const;

    /** Test seam: runs the release path for one key, as keyStateChanged does after the key is up. */
    void handleKeyReleaseForTest(const juce::KeyPress&);

    /** Test seam: every MIDI message the palette produced, oldest first (the last 64). */
    const std::vector<juce::MidiMessage>& getSentMessagesForTest() const noexcept { return sentMessages; }
    void clearSentMessagesForTest() { sentMessages.clear(); }

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    class PaletteWindow;

    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;
    bool keyStateChanged(bool isKeyDown, juce::Component* originatingComponent) override;
    void timerCallback() override;

    bool handleKey(const juce::KeyPress& key);
    void releaseKey(const juce::KeyPress& key);
    bool pollPhysicalKeys();
    int keyIndexAt(juce::Point<float> position) const;

    void startNote(int keyIndex);
    void stopNote(int keyIndex);
    void releaseAllHeldNotes();
    void shiftOctave(int delta);
    void setOctave(int newOctave);
    void setVelocity(int newVelocity);
    void setSustain(bool shouldHold);
    void setPitchBendTarget(float semitones);
    void springPitchBend();
    void sendPitchWheel();
    void sendModWheel(int value);
    void sendMessage(juce::MidiMessage message);

    int baseNote() const noexcept;
    juce::Colour velocityColour() const;
    juce::String playingReadout() const;
    juce::String octaveReadout() const;
    juce::String velocityReadout() const;
    juce::String sustainReadout() const;

    void updateHeaderBounds();
    void applyThemeColours();
    juce::Rectangle<float> keyboardBounds() const;
    juce::Rectangle<float> whiteKeyBounds(int whiteIndex) const;
    juce::Rectangle<float> blackKeyBounds(int blackIndex) const;
    void paintHeader(juce::Graphics& g);
    void paintKeyboard(juce::Graphics& g);

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::unique_ptr<PaletteWindow> window;

    /** The MIDI note of each of the 18 keys while it is held, or -1 when it is up. */
    std::array<int, 18> heldNotes {};
    int octave = 3;                  // base C: C3 is MIDI 60
    int velocity = 98;
    bool sustainDown = false;
    float pitchSemitones = 0.0f;
    float pitchTarget = 0.0f;
    int lastPitchWheel = 8192;
    int mouseKeyIndex = -1;
    juce::String targetTrackName { "Selected Track" };

    juce::TextButton closeButton { "Close" };
    juce::Rectangle<int> playingBounds;
    juce::Rectangle<int> octaveBounds;
    juce::Rectangle<int> velocityBounds;
    juce::Rectangle<int> sustainBounds;
    juce::Rectangle<int> pitchModBounds;

    std::vector<juce::MidiMessage> sentMessages;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MusicalTypingWindow)
};

} // namespace kantus
