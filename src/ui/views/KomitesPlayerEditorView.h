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
    int styleStripBuilds = 0;
    int headerStringBuilds = 0;
    int buildCurrentCalls = 0;
    int layoutBodyCalls = 0;
};

/** Komites Live L2: the Komites player's dock tab (the bottom pane, like the Session Player
    editor), built from the mockup (Kantus_Reports/82_mockup/Main.dc.html) in Norma's Kantus
    theme. Every word and number comes from ui::KomitesUiModel; colours, fonts, spacing and radii
    are Norma tokens only.

    Layout (the dock is about 340 px tall at 1x)
    ------
    Header row, 40 px, a line_edge rule under it:
      name (text::heading) · style line (text_secondary) · state badge (its tone) · headroom line
      (text_tertiary, tabular figures) · flexible space · "Ask Auris for 2 takes" (enabled with
      the agent connected in Read and Write, Cycle on and the player live; otherwise disabled,
      the first failing reason as its tooltip) · "Fresh start" · the Live toggle ("Live on" /
      "Live off": it is the track's I button).
    Four columns under it, s16 gaps and s16/s12 padding, each topped by a small caps label
    (text::meta, text_tertiary): Plays 400 px · Listens to 340 px · Feel 320 px · Takes (the rest).
    Below 1280 px of width the Takes column moves under Feel's Details; below 1024 the columns
    scroll horizontally (the view never squeezes a column under its minimum).

    Plays
      - Role segments Bass | Drums | Other | Auto (toggleRole; the selected parts filled with
        surface_raised and text_primary, the rest text_secondary).
      - Style: a text field (Enter or focus loss commits; the controller re-embeds), chips from
        styleChips(role) under it (a click puts the chip's prompt in the field and commits).
      - "Sound like a clip" drop well (dashed line_edge, the ⤓ glyph): accepts a wav, aiff or flac
        dropped on it. Empty it says "Drop audio here to sound like it"; set it shows the clip's
        name, a "Words ↔ Clip" slider for clipWeight and a ✕ that falls back to words. A file
        from outside the project is copied into `<project>/Komites Clips` first. It stores
        styleClip (project-relative when inside the folder) and clipWeight (0.5).
      - Nudge style: three small steppers "broad", "medium", "fine" (0..1023, wrapping) and a dice
        (rollNudge). Wander: Off | Slow | Fast. "Save as preset…" (disabled until L4).
      - SECTIONS, under Wander (absent when the project has no markers with a length): one
        controlMd row per section in arrangement order: its name and "bars a–b", a single-line
        style field (placeholder "Player's style", committed as "Komites Section Style"), an
        energy menu button ("Energy: Auto (Low)" / "Energy: Low", one undo step "Section
        Energy"), and a Tacet toggle. The section holding the playhead shows a 2 px
        accent_fill edge while live.
      - The 12-cell style strip (styleStrip): active cells in the player amber, the rest
        surface_raised; a tooltip per cell with its level and token.
    Listens to
      - The preset menu button at the right of the label (listenPresetLabel + " ▾"): Everything
        else, Recorded tracks, Live inputs, Nothing.
      - One 30 px row per listenRows() entry: a checkbox (toggleListen), the name, the note in
        text_tertiary, and a 60 px meter fed by the hub's peak for that source (status_done fill
        on surface_sunken), repainted by the view's 15 Hz timer only when a level changed.
      - The footnote (listenFootnote) under the rows.
    Feel
      - Follow, Style, Variation, Mirror, Interact: label, formatValue at the right (tabular
        figures), a horizontal slider 0..100 (toPercent / fromPercent), the description line
        under it.
      - Tighter style and Follow Chords (switches), Style detail (slider), Listen first (Off |
        1 bar | 2 bars | 4 bars at the edit's tempo and meter).
      - "Details ▸" expands in place: Role strength, Range, Tightness (one slider; a Link toggle
        shows a second "Fine" slider when unlinked, plus the split level 0..12), Memory, Mirror
        mode (Guided | Classic), Timing (a -60..60 ms stepper), and the headroom line again.
      - "Reset feel" in the Details footer puts the preset's values back (one undo step);
        Interact returns to 0.6 and Follow Chords stays as it is.
      Slider drags apply at most 15 times a second and once more on mouse up, as one undo step
      per gesture ("Change Komites Player"); the controller sends the controls.
    Takes
      - The title (takesTitle), one 28 px row per takeRows() entry (capturing rows on a
        record tint at 16 %, the in-comp row on surface_raised), a click selects that take
        in the track's take folder.
      - "Keep last pass" is the one filled button (accent_fill / accent_onFill), Shift+R
        anywhere in the main window does the same on the selected player. "Convert to MIDI"
        (enabled once the player has a take, else disabled with "Keep a take first") turns the
        selected take into a MIDI track below the player and reports "Made <name> MIDI from take
        <n>: <count> notes". Beside it, "Freeze" renders the player and takes it off live; while
        frozen the header's Live toggle is disabled ("Frozen: unfreeze to play live") and the
        badge reads "Frozen".

    Behaviour
    ---------
    - The view holds the track by its EditItemID and re-reads the state on every timer tick
      (15 Hz) and on the edit's change messages; it never caches a te::Track pointer across
      ticks. A deleted track paints "This player was removed." and disables everything.
    - All writes go through KomitesController::setState / keepLast on the message thread.
    - "Fresh start" sends a reset: it is the same as stop and play for this voice
      (KomitesEngineService::freshStart, L2 adds it).
    - Nothing here touches the audio thread or the engine client directly. */
class KomitesPlayerEditorView final : public juce::Component,
                                      private juce::Timer {
public:
    KomitesPlayerEditorView (AudioSession& session, te::AudioTrack& track, NormaLookAndFeel& laf);
    ~KomitesPlayerEditorView() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    te::EditItemID getTrackId() const noexcept { return trackId; }

    /** Called after every change this view makes, so the arrange view repaints the header. */
    std::function<void()> onPlayerChanged;

    /** Called when "Keep last pass" made a take, with the folder and take index. */
    std::function<void (const juce::String& folderId, int takeIndex)> onTakeKept;

    /** Called with a line for the main window's notice (a take turned into MIDI, a failure). */
    std::function<void (const juce::String& message)> onNotice;

    /** Called when Freeze is clicked on a player that is not frozen, with its track id: the main
        window takes it off live and renders in the background. Unset (tests), the tab freezes
        on the spot through live.freeze. Unfreezing always happens on the spot. */
    std::function<void (const juce::String& trackId)> onFreezeRequested;

    /** Called when "Ask Auris for 2 takes" is clicked, with the message and the player's track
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
    bool isDetailsOpenForTesting() const;
    void setDetailsOpenForTesting (bool open);
    /** Scrolls the body so the Sections list is in view (screenshots). */
    void scrollToSectionsForTesting();
    void pressRoleForTesting (ui::RoleToggle which);
    void setControlPercentForTesting (ui::Control control, float percent); ///< one gesture
    void setStyleTextForTesting (const juce::String& text);                ///< commits
    void toggleListenForTesting (const juce::String& trackId);
    bool clickKeepLastForTesting (juce::String& error);
    bool isKeepLastEnabledForTesting() const;
    void clickKeepLastButtonForTesting();
    void refreshForTesting(); ///< one full refresh now
    void simulateTimerTickForTesting(); ///< one timer tick, with the cheap idle guard
    juce::String getStyleTextForTesting() const;
    juce::String getListenCapNoteForTesting() const;
    const KomitesPlayerPaintCounters& getPaintCountersForTesting() const noexcept;
    void resetPaintCountersForTesting() noexcept;
    juce::Rectangle<int> getListenMeterBoundsForTesting (int index) const;

    juce::StringArray getSectionNamesForTesting() const;
    juce::StringArray getSectionBarRangesForTesting() const;
    bool hasSectionListForTesting() const;
    void setSectionStyleForTesting (int index, const juce::String& text);
    void toggleSectionTacetForTesting (int index);
    juce::String getSectionEnergyButtonTextForTesting (int index) const;
    int getSectionEnergyForTesting (int index) const;
    void setSectionEnergyForTesting (int index, int energy);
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
    bool isFreezeOnForTesting() const;
    bool clickFreezeForTesting();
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
