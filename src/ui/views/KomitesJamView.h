#pragma once

#include "engine/KomitesController.h"
#include "ui/KomitesUiModel.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <memory>
#include <vector>

namespace kantus {
class AudioSession;
}

namespace kantus::komites {

namespace te = tracktion;

/** Komites Live L3b: the Jam dock tab. It shows who is heard, what the player is doing, the
    last two minutes of both sides as peak lanes, and how much of it Keep saves.

    Layout
    ------
    Header bar (size::bar, surface_chrome, a line_edge rule under it): "Jam", the state badge
    "● Jamming · the song is stopped" in status_working, and "Stop jamming" at the right.

    You row and Player row (controlMd * 2 high, a space::s48 * 2.5 label column):
      - You: the monitored non-player tracks as "Name · Input 1", or the line saying nothing is
        monitored, with "hum, sing, play" under it.
      - Player: name · style line, the live glyph and word (● live / ○ waiting / ○ off), and the
        Bass | Drums | Other segments.

    History strip: the title and meta lines, two peak lanes (You in text_secondary, the player in
    track_player) over the last 120 s, the kept span shaded accent_fill at 16 %, and a mono time
    axis ("−2:00" ... "now").

    Keep row: "Keep the last", 30 s | 1 min | 2 min, and the project-tempo toggle. The button
    itself is the main window's one Keep bar (getKeepBarText, keepNow). The keep adds an "Jam input" track above the player plus a take on the
    player, in one undo step ("Keep Jam").

    The view holds the player by EditItemID, re-reads the state at 15 Hz, and paints only the
    history strip and the live glyph when they change. Without a Komites player it shows only
    the header, "To jam, add a Magenta player." and the New Tracks button. */
class KomitesJamView final : public juce::Component,
                             private juce::Timer
{
public:
    KomitesJamView (AudioSession& session, NormaLookAndFeel& laf, te::EditItemID playerId);
    ~KomitesJamView() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    te::EditItemID getPlayerId() const noexcept { return trackId; }
    void setPlayer (te::EditItemID playerId);

    /** The span the Keep row offers: 30, 60 or 120 seconds. */
    double getKeepSeconds() const noexcept;

    /** Keeps the jam now with the current span and tempo toggle (the Keep bar, Shift+R, pad 39). */
    bool keepNow();

    /** The Keep bar's line while jamming, and whether enough has played to keep; empty without
        a player. */
    juce::String getKeepBarText (bool& canKeep) const;

    /** Called by "Stop jamming"; the tab closes and Jam turns off in the main window. */
    std::function<void()> onJamEnded;
    /** Called by "New player…". */
    std::function<void()> onNewPlayer;
    /** Called after every change this view makes, so the arrange view and dock repaint. */
    std::function<void()> onChanged;
    /** The main window's notice banner. */
    std::function<void (const juce::String&)> onNotice;

    //==============================================================================================
    // Test seams (live-ui)
    bool hasPlayerForTesting() const noexcept;
    juce::String getYouTextForTesting() const;
    juce::String getPlayerTextForTesting() const;
    juce::String getEmptyTextForTesting() const;
    juce::String getHistoryMetaTextForTesting() const;
    bool isNewPlayerButtonVisibleForTesting() const;
    juce::String getLastNoticeForTesting() const;
    void setKeepSecondsForTesting (double seconds);
    void setTempoToggleForTesting (bool on);
    bool clickKeepForTesting();
    const KomitesController::JamOverview& getOverviewForTesting() const;
    int getOverviewBinsForTesting() const noexcept;
    juce::StringArray getRowLabelTextsForTesting() const;
    std::vector<juce::Rectangle<int>> getRowLabelBoundsForTesting() const;
    void refreshForTesting();

private:
    void visibilityChanged() override;
    void timerCallback() override;

    te::EditItemID trackId;
    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace kantus::komites
