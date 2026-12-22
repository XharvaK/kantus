#pragma once

#include "ui/KomitesUiModel.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <memory>

namespace kantus {
class AudioSession;
}

namespace kantus::komites {

namespace te = tracktion;

/** Always-compiled counters for the P4 dock checks (U4-13 to U4-15). */
struct KomitesPlayerPaintCounters
{
    int headerPaints = 0;
    int bodyPaints = 0;
    int playsPaints = 0;
    int listensPaints = 0;
    int feelPaints = 0;
    int takesPaints = 0;
    int dropPathBuilds = 0;
    int headerStringBuilds = 0;
    int buildCurrentCalls = 0;
    int layoutBodyCalls = 0;
};

/** The Magenta player's tab in the dock: four cards that answer four questions, in Norma's Kantus
    theme. The words and numbers come from ui::KomitesUiModel.

    Header: one row with the dock's own tabs (setEmbeddedLeftInset): the state in a word, "Playing
    live" (the track's I button), "Ask Auris for two takes", "Try another version" and "All
    settings". In a narrow dock the offer for Auris leaves first, then the other version.

    The cards stand side by side, or two by two under 960 px, and scroll when the dock is low:
      - "What Bass should play": the description (Enter or a click elsewhere commits it), chips
        with ready words, a recording it should sound like (dropped or chosen; it is copied into
        the song's folder), and how much the recording counts against the words.
      - "What it hears": the other tracks with their levels, a menu for the usual choices, and
        "Follow the song's chords".
      - "How it plays": Follow, Surprise and Make room for me, each with its two ends named.
      - "Takes": a click on a take uses it, its triangle also plays it. "Write the Chorus" writes
        a part for the cycle, the section at the playhead or the whole song (PartWriter); a click
        while it writes stops it. "Turn this take into notes" makes a MIDI track of it.
    "All settings" shows everything else in four cards of the same kind.

    Behaviour:
      - The view holds the track by its EditItemID and reads the state on every timer tick (15 Hz)
        and on the edit's change messages; it never keeps a te::Track pointer. A deleted track
        reads "This player was removed.".
      - A slider drag applies at most 15 times a second and is one step in Undo.
      - All writes go through KomitesController::setState and PartWriter on the message thread;
        nothing here touches the audio thread or the engine client. */
class KomitesPlayerEditorView final : public juce::Component,
                                      private juce::Timer {
public:
    KomitesPlayerEditorView (AudioSession& session, te::AudioTrack& track, NormaLookAndFeel& laf);
    ~KomitesPlayerEditorView() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    te::EditItemID getTrackId() const noexcept { return trackId; }

    static int headerHeight() noexcept; ///< the dock's tab row

    /** How much of the header's left end the dock's tabs take. */
    void setEmbeddedLeftInset (int insetPx);

    void setAllSettingsOpen (bool open);
    bool isAllSettingsOpen() const;

    /** Called after every change this view makes, so the arrange view repaints the header. */
    std::function<void()> onPlayerChanged;

    /** Called with a line for the main window's notice (a take turned into MIDI, a failure). */
    std::function<void (const juce::String& message)> onNotice;

    /** Called when "Ask Auris for two takes" is clicked, with the message and the player's track
        id (the main window turns it into a composer context chip). */
    std::function<void (const juce::String& text, const juce::String& trackId)> onAskAuris;

    /** The agent's state, set by the main window: Ask Auris needs her connected and writable.
        The view reads no bridge. */
    void setAgentState (bool connected, bool writable);

    //==============================================================================================
    // Test seams (live-ui)
    juce::String getHeaderStateTextForTesting() const;  ///< the badge's full() text
    juce::String getHeadroomTextForTesting() const;
    juce::StringArray getListenRowNamesForTesting() const;
    juce::StringArray getTakeRowTitlesForTesting() const;
    juce::StringArray getControlsForTesting() const; ///< the visible buttons' texts and the sliders' names
    void clickTakeForTesting (int index, bool play);
    void pressRoleForTesting (ui::RoleToggle which);
    void setControlPercentForTesting (ui::Control control, float percent); ///< one gesture
    void setStyleTextForTesting (const juce::String& text);                ///< commits
    void toggleListenForTesting (const juce::String& trackId);
    juce::String getWriteButtonTextForTesting() const;
    bool isWriteEnabledForTesting() const;
    void clickWriteForTesting();
    void refreshForTesting(); ///< one full refresh now
    void simulateTimerTickForTesting(); ///< one timer tick, with the cheap idle guard
    juce::String getStyleTextForTesting() const;
    juce::String getListenCapNoteForTesting() const;
    const KomitesPlayerPaintCounters& getPaintCountersForTesting() const noexcept;
    void resetPaintCountersForTesting() noexcept;
    juce::Rectangle<int> getListenMeterBoundsForTesting (int index) const;

    bool isFollowChordsToggleOnForTesting() const;
    juce::String getFollowChordsTooltipForTesting() const;
    void clickFollowChordsForTesting();

    bool isAskAurisEnabledForTesting() const;
    juce::String getAskAurisTooltipForTesting() const;
    void clickAskAurisForTesting();

    bool dropClipFileForTesting (const juce::File& file, juce::String& error);
    float getClipWeightForTesting() const;
    void setClipWeightForTesting (float weight); ///< one gesture
    void removeClipForTesting();

    bool isConvertEnabledForTesting() const;
    juce::String getConvertTooltipForTesting() const;
    bool clickConvertForTesting (juce::String& error);
    bool isLiveEnabledForTesting() const;
    juce::String getLiveTooltipForTesting() const;

private:
    void visibilityChanged() override;
    void timerCallback() override;

    struct Impl;
    std::unique_ptr<Impl> impl;
    te::EditItemID trackId;
};

} // namespace kantus::komites
