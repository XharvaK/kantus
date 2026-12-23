#pragma once

#include "engine/KomitesController.h"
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

/** Phase 1 L3: the Sections dock tab, the one place to shape the band section by section.

    Layout, top to bottom (Norma tokens only):
      - A pill per arrangement section (markers with a length), in song order, reading the
        section's name and bar count ("Verse  8 bars"). The selected pill uses the accent
        fill. A click selects the section; a double-click also moves the playhead to its
        start.
      - The selected section's line: "<Name>, bars <a>-<b>", then "Chords: Am . F . C . G"
        (or "Chords: No chords") and what leads into it, when something does, then "Cycle it",
        "Rehearse", "Lead-in" with its menu and "Write every part", which asks every player that plays here for a part (PartWriter) and reads "Stop Writing"
        while any is on its way.
      - "Everyone:" and a four-button segment Auto | Low | Med | High. No button
        is lit while the players differ.
      - One controlMd row per Komites player: name and role badge (the preset's family, or
        Auto), an energy menu button, a section style field (placeholder "Player's own
        style", committed as "Section Style"), a Silent toggle, and "Write", which has
        the player write this section in the background; it then shows the progress, and a
        click stops it.
      - Empty states, centred in text_secondary: no sections, or sections but no players.

    The view reads the edit on a 10 Hz timer and rebuilds only when a signature of markers,
    chords, players and their section styles changes. It holds players by track id and
    resolves track ids again on every refresh. */
class SectionBandView final : public juce::Component,
                              private juce::Timer {
public:
    SectionBandView (AudioSession& session, NormaLookAndFeel& laf);
    ~SectionBandView() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    /** Selects a section (from the arrangement lane or the host). 0 follows the playhead. */
    void setSelectedSection (int markerId);
    int getSelectedSection() const noexcept;

    /** A pill click asks the host to select the same section in the arrangement lane. */
    std::function<void (int markerId)> onSectionSelected;
    /** Called after every change this view makes. */
    std::function<void()> onChanged;
    /** A line for the main window's notice. */
    std::function<void (const juce::String&)> onNotice;
    /** Rehearse asks the host to start the section's rehearsal (the section menu's path). */
    std::function<void (int markerId)> onRehearseSection;
    /** Hear It in the Lead-in menu asks the host to play from this beat. */
    std::function<void (double beat)> onPlayFrom;

    //==============================================================================================
    // Test seams (live-ui)
    void refreshForTesting();
    juce::StringArray getSectionPillTextsForTesting() const;
    juce::StringArray getSectionNamesForTesting() const;
    juce::StringArray getPlayerNamesForTesting() const;
    juce::StringArray getPlayerRoleBadgesForTesting() const;
    juce::StringArray getPlayerEnergyButtonTextsForTesting() const;
    int getLitEnergyForAllForTesting() const;
    juce::String getEmptyTextForTesting() const;
    juce::String getSelectedSectionLineForTesting() const;
    juce::String getSelectedChordsLineForTesting() const;
    int getSelectedSectionForTesting() const noexcept;
    void clickPillForTesting (int markerId);
    void doubleClickPillForTesting (int markerId);
    void chooseEnergyForAllForTesting (int energy);
    void chooseEnergyForPlayerForTesting (int playerIndex, int energy);
    void setSectionStyleForTesting (int playerIndex, const juce::String& text);
    void toggleTacetForTesting (int playerIndex);
    bool isTacetOnForTesting (int playerIndex) const;
    juce::StringArray getWriteButtonTextsForTesting() const;
    bool isWriteEnabledForTesting (int playerIndex) const;
    void clickWriteForTesting (int playerIndex);
    juce::String getWriteAllTextForTesting() const;
    void clickWriteAllForTesting();
    void clickLoopForTesting();
    void clickRehearseForTesting();
    juce::String getLeadInLineForTesting() const;
    /** Why the Lead-in button is off, or empty. */
    juce::String getLeadInObstacleForTesting() const;
    void chooseLeadInForTesting (int itemId);

private:
    void visibilityChanged() override;
    void timerCallback() override;

    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace kantus::komites
