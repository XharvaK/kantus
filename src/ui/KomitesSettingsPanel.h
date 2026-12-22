#pragma once

#include "engine/KomitesEngineService.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace kantus::komites {

/** Always-compiled counters for the P4 settings checks (U3-12, U4-16). */
struct KomitesSettingsCounters
{
    int statusQueries = 0;
    int pillBuilds = 0;
    int statusTextUpdates = 0;
};

/** Komites Live L2: the "Magenta settings" page, shown in MainComponent's settings dialog
    window (like Audio & MIDI Settings) from the pill's "not set up" action and from the menu.
    Every label and line comes from ui::KomitesUiModel; Norma tokens only.

    Layout (about 640 x 645 at 1x, s16 padding, s12 between groups)
    ------
    "Engine" group, one row per ui::settingsFields() entry, each 32 px:
      label (text::body, 180 px column) · the path in a read-only text field (text_secondary,
      middle-truncated; "Not set" in text_tertiary when empty) · a status glyph (✓ status_done
      when ok, ✕ status_failed when set but missing, nothing when empty) · "Choose…" (a file
      chooser for pythonExe and serverScript, a folder chooser for the rest; async, never
      modal on the message loop).
    "Players" group:
      "Voices" segmented 1 | 2 (2 runs two players live at once as one batched step;
      changing it restarts the engine) · "Rows" 1 | 2 (Tighter style's second graph; tooltip
      "Two rows make Tighter style switch live; they take more GPU memory") · a "Start with
      Kantus" switch (startAtLaunch) · "Hardware direct monitoring" switch with a one-line
      description · "Even out my level" switch with a one-line description · "Log file" row
      like the paths (optional; "Not set").
    Footer:
      the status line (the pill's text for the service's status, text_secondary) · flexible
      space · "Check" (runs ensureStarted when stopped and reports the result line from
      ui::checkResultLine once ready or failed, up to 3 minutes; the button reads "Checking…"
      and is disabled meanwhile) · "Done" (closes; the window's close callback).

    Behaviour
    ---------
    - Every change writes through KomitesEngineService::setSettings at once (the service saves
      the settings file and restarts the engine when a path changed and it was running).
    - A path that is set but missing shows its glyph and the row's tooltip names the problem
      ("This folder does not exist"). Nothing here hides a broken path.
    - The panel never starts the engine on its own: only Check does.
    - No licence wording anywhere. */
class KomitesSettingsPanel final : public juce::Component,
                                   private juce::Timer {
public:
    KomitesSettingsPanel (KomitesEngineService& service, NormaLookAndFeel& laf);
    ~KomitesSettingsPanel() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    /** Called by "Done". */
    std::function<void()> onDone;

    //==============================================================================================
    // Test seams (live-ui)
    juce::StringArray getRowLabelsForTesting() const;
    juce::String getRowValueForTesting (const juce::String& fieldId) const;
    bool isRowOkForTesting (const juce::String& fieldId) const;
    /** As if the chooser returned `file` for that field. */
    void choosePathForTesting (const juce::String& fieldId, const juce::File& file);
    void setStartWithKantusForTesting (bool on);
    /** Clicks Voices 1 or 2; false when that button is disabled. */
    bool clickVoicesForTesting (int voices);
    /** Clicks Check. */
    void clickCheckForTesting();
    juce::String getStatusLineForTesting() const;
    void tickForTesting(); ///< one timer tick now
    void setCheckingForTesting (bool checking);
    int getPollIntervalMsForTesting() const;
    const KomitesSettingsCounters& getCountersForTesting() const noexcept;
    void resetCountersForTesting() noexcept;

private:
    void timerCallback() override;

    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace kantus::komites
