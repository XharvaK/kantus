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

/** Komites Live L2: the Komites player's dock tab (the bottom pane, like the Session Player
    editor), built from the mockup (Kantus_Reports/82_mockup/Main.dc.html) in Norma's Kantus
    theme. Every word and number comes from ui::KomitesUiModel; colours, fonts, spacing and radii
    are Norma tokens only.

    Layout (the dock is about 340 px tall at 1x)
    ------
    Header row, 40 px, a line_edge rule under it:
      name (text::heading) · style line (text_secondary) · state badge (its tone) · headroom line
      (text_tertiary, tabular figures) · flexible space · "Ask Auris for 2 takes" (disabled until
      L4, tooltip "Comes with section styles") · "Fresh start" · the Live toggle ("Live on" /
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
      - "Sound like a clip" drop well (dashed line_edge, the ⤓ glyph): accepts an audio region or
        file and shows "Clip styles come with L4" until then; it stores nothing yet.
      - Nudge style: three small steppers "broad", "medium", "fine" (0..1023, wrapping) and a dice
        (rollNudge). Wander: Off | Slow | Fast. "Save as preset…" (disabled until L4).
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
      - Follow, Style, Variation, Mirror: label, formatValue at the right (tabular figures), a
        horizontal slider 0..100 (toPercent / fromPercent), the description line under it.
      - Tighter style (a switch), Style detail (slider), Listen first (Off | 1 bar | 2 bars |
        4 bars at the edit's tempo and meter).
      - "Details ▸" expands in place: Role strength, Range, Tightness (one slider; a Link toggle
        shows a second "Fine" slider when unlinked, plus the split level 0..12), Memory, Mirror
        mode (Guided | Classic), Timing (a -60..60 ms stepper), and the headroom line again.
      - "Reset feel" in the Details footer puts the preset's values back (one undo step).
      Slider drags apply at most 15 times a second and once more on mouse up, as one undo step
      per gesture ("Change Komites Player"); the controller sends the controls.
    Takes
      - The title (takesTitle), one 28 px row per takeRows() entry (capturing rows on a
        record tint at 16 %, the in-comp row on surface_raised), a click selects that take
        in the track's take folder.
      - "Keep last pass" is the one filled button (accent_fill / accent_onFill), Shift+R
        anywhere in the main window does the same on the selected player. "Convert to MIDI"
        (disabled until L5, tooltip "Comes with L5").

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

    //==============================================================================================
    // Test seams (live-ui)
    juce::String getHeaderStateTextForTesting() const;  ///< the badge's full() text
    juce::String getHeadroomTextForTesting() const;
    juce::StringArray getListenRowNamesForTesting() const;
    juce::StringArray getTakeRowTitlesForTesting() const;
    bool isDetailsOpenForTesting() const;
    void setDetailsOpenForTesting (bool open);
    void pressRoleForTesting (ui::RoleToggle which);
    void setControlPercentForTesting (ui::Control control, float percent); ///< one gesture
    void setStyleTextForTesting (const juce::String& text);                ///< commits
    void toggleListenForTesting (const juce::String& trackId);
    bool clickKeepLastForTesting (juce::String& error);
    void refreshForTesting(); ///< one timer tick now

private:
    void timerCallback() override;

    struct Impl;
    std::unique_ptr<Impl> impl;
    te::EditItemID trackId;
};

} // namespace kantus::komites
