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

/** Komites Live L3b: the Jam dock tab. It shows who is heard, who plays, the last two minutes of
    everyone as peak lanes, and how much of it Keep saves.

    Header bar: "Jam", the state in status_working, what Kantus remembers, "New player…" and
    "Stop jamming".

    One row for you and one for every player that jams (KomitesController::getJamPlayers): name
    over a line of words, the lane over the last 120 s (you in accent_fill, players in
    track_player), and the Bass | Drums | Other segments. The span Keep takes is shaded over all
    lanes, with a mono time axis under them.

    Keep row: "Keep the last", 30 s | 1 min | 2 min, and the tempo toggle. When less has played,
    Keep takes all of it. The button itself is the main window's one Keep bar (getKeepBarText,
    keepNow); KomitesController::keepJam says where everything goes.

    The view re-reads the state at 15 Hz and repaints only what changed. While nobody is live it
    shows the player it was opened with; without one, "To jam, add a Magenta player." */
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

    /** The height that shows every row without scrolling; onHeightChanged says when it changes. */
    int getNeededHeight() const;
    std::function<void()> onHeightChanged;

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
    juce::String getPlayerTextForTesting (int row = 0) const;
    juce::String getEmptyTextForTesting() const;
    juce::String getHistoryMetaTextForTesting() const;
    bool isNewPlayerButtonVisibleForTesting() const;
    juce::String getLastNoticeForTesting() const;
    void setKeepSecondsForTesting (double seconds);
    void setTempoToggleForTesting (bool on);
    bool isTempoToggleOnForTesting() const noexcept;
    bool clickKeepForTesting();
    /** The peaks of your lane (0) or a player's (1 and up). */
    const std::vector<float>& getLaneForTesting (int row) const;
    double getSecondsForTesting() const noexcept;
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
