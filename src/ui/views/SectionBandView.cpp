#include "ui/views/SectionBandView.h"

#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/CycleController.h"
#include "engine/FreezeController.h"
#include "engine/KomitesPresets.h"
#include "engine/MarkerController.h"
#include "engine/TempoGrid.h"
#include "engine/PartWriter.h"
#include "engine/UndoScope.h"
#include "ui/LeadInMenu.h"
#include "ui/TextFit.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus::komites {

namespace {

int px (float value) noexcept
{
    return static_cast<int> (std::lround (value));
}

juce::String middleDot()
{
    return juce::String::fromUTF8 (" \xc2\xb7 ");
}

juce::String enDash()
{
    return juce::String::fromUTF8 ("\xe2\x80\x93");
}

juce::String ellipsis()
{
    return juce::String::fromUTF8 ("\xe2\x80\xa6");
}

juce::String energyTooltip()
{
    return "Low plays less and softer, High more and a little louder. Auto goes by the "
           "section's name.";
}

struct PillButton final : public juce::TextButton
{
    std::function<void()> onDoubleClick;

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (onDoubleClick != nullptr)
            onDoubleClick();
    }
};

KomitesController::SectionStyle* findSectionStyle (KomitesController::PlayerState& state,
                                                   int markerId)
{
    for (int i = 0; i < state.sections.size(); ++i)
        if (state.sections.getReference (i).markerId == markerId)
            return &state.sections.getReference (i);

    return nullptr;
}

const KomitesController::SectionStyle* findSectionStyle (const KomitesController::PlayerState& state,
                                                          int markerId)
{
    for (const auto& section : state.sections)
        if (section.markerId == markerId)
            return &section;

    return nullptr;
}

bool setEnergyInState (KomitesController::PlayerState& state, int markerId, int energy)
{
    const int value = energy < 0 ? -1 : juce::jlimit (0, 2, energy);

    if (auto* found = findSectionStyle (state, markerId))
    {
        if (found->energy == value)
            return false;

        found->energy = value;
        return true;
    }

    KomitesController::SectionStyle section;
    section.markerId = markerId;
    section.energy = value;
    state.sections.add (section);
    return true;
}

int storedEnergy (const KomitesController::PlayerState& state, int markerId)
{
    for (const auto& section : state.sections)
        if (section.markerId == markerId)
            return section.energy;
    return -1;
}

} // namespace

//==================================================================================================
struct SectionBandView::Impl final
{
    Impl (SectionBandView& owner, AudioSession& audioSession, NormaLookAndFeel& lookAndFeel)
        : view (owner), session (audioSession), laf (lookAndFeel)
    {
    }

    ~Impl()
    {
        view.stopTimer();
    }

    struct SectionInfo
    {
        int markerId = 0;
        juce::String name, rangeText, pillText;
        double startBeat = 0.0;
        double endBeat = 0.0;
        int firstBar = 1;
        int lastBar = 1;
    };

    struct PlayerInfo
    {
        juce::String trackId, name, roleBadge, styleText;
        int energy = -1;
        bool tacet = false;
        bool frozen = false;
    };

    struct Pill
    {
        int markerId = 0;
        PillButton button;
        juce::Rectangle<int> bounds;
    };

    struct PlayerRow
    {
        juce::String trackId;
        juce::TextButton energyButton;
        juce::TextEditor styleEditor;
        juce::TextButton tacetButton { "Silent" };
        juce::TextButton writeButton { "Write" };
        juce::Rectangle<int> rowBounds, nameBounds, badgeBounds;
        juce::Rectangle<int> energyBounds, styleBounds, tacetBounds, writeBounds;
    };

    te::AudioTrack* findTrackById (const juce::String& trackId) const;
    void refreshNow (bool force = false);
    void updateComponents();
    int layoutAll();
    void paintAll (juce::Graphics& g);
    void paintRows (juce::Graphics& g);

    void selectFromPill (int markerId);
    void movePlayheadToSection (int markerId);
    void loopSelectedSection();
    void rehearseSelectedSection();
    void showLeadInMenu();
    void chooseLeadIn (int markerId, int itemId);
    void applyEnergyForAll (int energy);
    void applyEnergyForPlayer (const juce::String& trackId, int energy);
    void showEnergyMenu (const juce::String& trackId, juce::Component& target);
    void applyPlayerSectionStyle (const juce::String& trackId, const juce::String& text);
    void applyPlayerSectionTacet (const juce::String& trackId, bool tacet);
    std::optional<PartWriter::Place> selectedPlace() const;
    bool isWritingHere() const;
    void updateWriteButtons();
    void writePart (const juce::String& trackId);
    void writeAllParts();

    const SectionInfo* selectedSection() const;
    const PlayerInfo* playerInfo (const juce::String& trackId) const;
    int beatsPerBar() const;
    juce::String energyTooltipText() const { return energyTooltip(); }

    SectionBandView& view;
    AudioSession& session;
    NormaLookAndFeel& laf;

    std::vector<SectionInfo> sections;
    std::vector<PlayerInfo> players;
    int requestedMarkerId = 0;
    int resolvedMarkerId = 0;
    juce::String emptyText, selectedLine, chordsLine, leadInLine, leadInObstacle;
    int litEnergy = -2;

    juce::String lastSignature;
    bool refreshing = false;
    bool coloursDirty = true;
    bool inLayout = false;

    std::vector<std::unique_ptr<Pill>> pills;
    std::vector<std::unique_ptr<PlayerRow>> rows;

    juce::TextButton loopButton { "Cycle it" };
    juce::TextButton rehearseButton { "Rehearse" };
    juce::TextButton leadInButton { "Lead-in" };
    juce::TextButton writeAllButton { "Write every part" };
    std::array<juce::TextButton, 4> energyAllButtons;
    std::array<juce::Rectangle<int>, 4> energyAllBounds;

    juce::Rectangle<int> pillsBounds, selectedLineBounds, chordsLineBounds, leadInLineBounds;
    juce::Rectangle<int> loopBounds, rehearseBounds, writeAllBounds, energyAllLabelBounds;
    juce::Rectangle<int> emptyTextBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Impl)
};

//==================================================================================================
te::AudioTrack* SectionBandView::Impl::findTrackById (const juce::String& trackId) const
{
    if (trackId.isEmpty())
        return nullptr;

    return te::findAudioTrackForID (session.getEdit(), te::EditItemID::fromString (trackId));
}

int SectionBandView::Impl::beatsPerBar() const
{
    const auto& signature =
        session.getEdit().tempoSequence.getTimeSigAt (te::TimePosition::fromSeconds (0.0));
    return juce::jmax (1, signature.numerator.get());
}

const SectionBandView::Impl::SectionInfo* SectionBandView::Impl::selectedSection() const
{
    for (const auto& section : sections)
        if (section.markerId == resolvedMarkerId)
            return &section;

    return nullptr;
}

const SectionBandView::Impl::PlayerInfo* SectionBandView::Impl::playerInfo (
    const juce::String& trackId) const
{
    for (const auto& player : players)
        if (player.trackId == trackId)
            return &player;

    return nullptr;
}

//==================================================================================================
void SectionBandView::Impl::refreshNow (bool force)
{
    if (refreshing)
        return;

    const juce::ScopedValueSetter<bool> guard (refreshing, true);

    auto& edit = session.getEdit();
    auto* controller = session.getKomitesController();
    const int perBar = beatsPerBar();

    std::vector<SectionInfo> newSections;

    for (const auto& marker : MarkerController::getSectionMarkers (edit))
    {
        if (marker.lengthBeats <= 0.0)
            continue;

        SectionInfo info;
        info.markerId = marker.markerId;
        info.name = marker.name;
        info.startBeat = marker.startBeat;
        info.endBeat = marker.startBeat + marker.lengthBeats;
        info.firstBar = tempoGrid::barNumberForBeat (edit.tempoSequence, juce::jmax (0.0, marker.startBeat));
        info.lastBar = tempoGrid::barNumberForBeat (edit.tempoSequence, juce::jmax (0.0, marker.startBeat + marker.lengthBeats - 0.001));
        info.lastBar = juce::jmax (info.firstBar, info.lastBar);
        const int bars = juce::jmax (1, info.lastBar - info.firstBar + 1);
        info.rangeText = bars == 1 ? "bar " + juce::String (info.firstBar)
                                   : "bars " + juce::String (info.firstBar) + enDash() + juce::String (info.lastBar);
        info.pillText = marker.name + "  " + juce::String (bars) + (bars == 1 ? " bar" : " bars");
        newSections.push_back (std::move (info));
    }

    std::sort (newSections.begin(), newSections.end(),
               [] (const SectionInfo& a, const SectionInfo& b) { return a.startBeat < b.startBeat; });

    const double playheadBeat =
        edit.tempoSequence.toBeats (edit.getTransport().getPosition()).inBeats();

    int resolved = 0;

    if (requestedMarkerId > 0)
        for (const auto& section : newSections)
            if (section.markerId == requestedMarkerId)
                resolved = requestedMarkerId;

    if (resolved == 0 && ! newSections.empty())
    {
        for (const auto& section : newSections)
        {
            if (playheadBeat >= section.startBeat && playheadBeat < section.endBeat)
            {
                resolved = section.markerId;
                break;
            }
        }

        if (resolved == 0)
            resolved = newSections.front().markerId;
    }

    const auto chords = ChordController::getChords (edit);
    std::vector<PlayerInfo> newPlayers;
    juce::String playerStatesSignature;

    if (controller != nullptr)
    {
        for (auto* track : controller->getPlayerTracks())
        {
            if (track == nullptr)
                continue;

            PlayerInfo info;
            info.trackId = track->itemID.toString();
            info.name = track->getName();
            info.frozen = FreezeController::isFrozen (*track);

            const auto state = controller->getState (*track);

            if (const auto* preset = state.has_value()
                                         ? KomitesPresets::find (state->presetId)
                                         : nullptr)
                info.roleBadge = preset->family;
            else
                info.roleBadge = "Auto";

            if (state.has_value())
            {
                if (const auto* stored = findSectionStyle (*state, resolved))
                {
                    info.energy = stored->energy;
                    info.styleText = stored->styleText;
                    info.tacet = stored->tacet;
                }
                else
                {
                    info.energy = storedEnergy (*state, resolved);
                }

                playerStatesSignature << "p" << info.trackId << "={";
                for (const auto& section : state->sections)
                    playerStatesSignature << section.markerId << ":" << section.styleText << ":"
                                          << (section.tacet ? "1" : "0") << ":" << section.energy << ",";
                playerStatesSignature << "};";
            }

            newPlayers.push_back (std::move (info));
        }
    }

    juce::String signature;
    signature << "sel:" << resolved << ":" << requestedMarkerId << "|meter:" << perBar << "|s:";

    for (const auto& section : newSections)
        signature << section.markerId << "," << section.name << "," << section.startBeat << ","
                  << section.endBeat << ";";

    const auto newLeadIn = resolved > 0 ? LeadIns::describe (session.getEdit(), resolved) : juce::String();
    signature << "|l:" << newLeadIn << "|c:";

    for (const auto& chord : chords)
        signature << chord.name << "," << chord.startBeat << "," << chord.lengthBeats << ";";

    signature << "|p:";

    for (const auto& player : newPlayers)
        signature << player.trackId << "," << player.name << "," << player.roleBadge << ","
                  << (player.frozen ? "f" : "") << ";";

    signature << playerStatesSignature;

    if (! force && signature == lastSignature)
    {
        updateWriteButtons(); // a part on its way moves without any change in the project
        return;
    }

    lastSignature = signature;
    sections = std::move (newSections);
    players = std::move (newPlayers);
    resolvedMarkerId = resolved;

    selectedLine.clear();
    chordsLine.clear();
    leadInLine.clear();
    leadInObstacle.clear();
    emptyText.clear();

    if (sections.empty())
    {
        emptyText = "No sections yet. Drag in the lane above the tracks to add one, then tell each player how to play in it.";
    }
    else
    {
        if (const auto* section = selectedSection())
        {
            selectedLine = section->name + ", " + section->rangeText;

            juce::StringArray names;

            for (const auto& chord : chords)
            {
                const double chordEnd = chord.startBeat + chord.lengthBeats;

                if (chord.startBeat < section->endBeat - 1.0e-6
                    && chordEnd > section->startBeat + 1.0e-6)
                    names.add (chord.name);
            }

            leadInLine = newLeadIn.isEmpty() ? juce::String() : "Lead-in: " + newLeadIn.substring (0, 1).toLowerCase() + newLeadIn.substring (1);
            leadInObstacle = LeadIns::whyNot (session.getEdit(), section->markerId);
            chordsLine = names.isEmpty()
                             ? juce::String ("No chords here")
                             : juce::String ("Chords: ") + names.joinIntoString (middleDot());
        }

        if (players.empty())
            emptyText = "No Magenta players yet. Add one, then tell it how to play in each section.";
    }

    updateComponents();
    const int needed = layoutAll();

    if (needed > view.getHeight() && view.getWidth() > 0 && ! inLayout)
    {
        const juce::ScopedValueSetter<bool> layoutGuard (inLayout, true);
        view.setSize (view.getWidth(), needed);
    }

    view.repaint();
}

//==================================================================================================
void SectionBandView::Impl::updateComponents()
{
    const auto& theme = laf.theme();

    auto styleSegment = [this, &theme] (juce::TextButton& button, bool on)
    {
        button.setToggleState (on, juce::dontSendNotification);
        button.setColour (juce::TextButton::buttonColourId,
                          NormaLookAndFeel::colour (on ? theme.accent_fill : theme.surface_base));
        button.setColour (juce::TextButton::buttonOnColourId,
                          NormaLookAndFeel::colour (theme.accent_fill));
        button.setColour (juce::TextButton::textColourOffId,
                          NormaLookAndFeel::colour (on ? theme.accent_onFill : theme.text_secondary));
        button.setColour (juce::TextButton::textColourOnId,
                          NormaLookAndFeel::colour (theme.accent_onFill));
    };

    bool pillsChanged = pills.size() != sections.size();

    if (! pillsChanged)
        for (size_t i = 0; i < sections.size(); ++i)
            if (pills[i]->markerId != sections[i].markerId)
            {
                pillsChanged = true;
                break;
            }

    if (pillsChanged)
    {
        pills.clear();

        for (const auto& section : sections)
        {
            auto pill = std::make_unique<Pill>();
            pill->markerId = section.markerId;
            pill->button.setClickingTogglesState (false);

            const int markerId = section.markerId;
            pill->button.onClick = [this, markerId] { selectFromPill (markerId); };
            pill->button.onDoubleClick = [this, markerId] { movePlayheadToSection (markerId); };
            view.addAndMakeVisible (pill->button);
            pills.push_back (std::move (pill));
        }
    }

    for (size_t i = 0; i < pills.size() && i < sections.size(); ++i)
    {
        auto& pill = *pills[i];
        const auto& section = sections[i];

        if (pill.button.getButtonText() != section.pillText)
            pill.button.setButtonText (section.pillText);

        styleSegment (pill.button, section.markerId == resolvedMarkerId);
    }

    const bool haveSections = ! sections.empty();
    const bool havePlayers = haveSections && ! players.empty();

    loopButton.setVisible (haveSections);
    rehearseButton.setVisible (haveSections);
    leadInButton.setVisible (haveSections);
    writeAllButton.setVisible (havePlayers);

    if (coloursDirty)
    {
        loopButton.setTooltip ("Repeat this section");
        rehearseButton.setTooltip ("Repeat this section with the players live and record every lap");

        for (auto* button : { &loopButton, &rehearseButton, &leadInButton })
        {
            button->setColour (juce::TextButton::buttonColourId,
                               NormaLookAndFeel::colour (theme.surface_raised));
            button->setColour (juce::TextButton::buttonOnColourId,
                               NormaLookAndFeel::colour (theme.surface_raised));
            button->setColour (juce::TextButton::textColourOffId,
                               NormaLookAndFeel::colour (theme.text_primary));
            button->setColour (juce::TextButton::textColourOnId,
                               NormaLookAndFeel::colour (theme.text_primary));
        }

        writeAllButton.setColour (juce::TextButton::buttonColourId, NormaLookAndFeel::colour (laf.daw().ai_fill));
        writeAllButton.setColour (juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour (laf.daw().ai_fill));
        writeAllButton.setColour (juce::TextButton::textColourOffId, NormaLookAndFeel::colour (laf.daw().ai_onFill));
        writeAllButton.setColour (juce::TextButton::textColourOnId, NormaLookAndFeel::colour (laf.daw().ai_onFill));
    }

    loopButton.setEnabled (haveSections && selectedSection() != nullptr);
    rehearseButton.setEnabled (haveSections && selectedSection() != nullptr);
    leadInButton.setEnabled (haveSections && selectedSection() != nullptr && leadInObstacle.isEmpty());
    leadInButton.setTooltip (leadInObstacle.isNotEmpty() ? leadInObstacle
                                                        : juce::String ("A build up, a stop or a tape stop right before this section"));

    // Energy for all players: lit only when every player has the same stored choice.
    litEnergy = -2;

    if (havePlayers)
    {
        const int first = players.front().energy;
        bool same = true;

        for (const auto& player : players)
            if (player.energy != first)
                same = false;

        if (same)
            litEnergy = first < 0 ? -1 : juce::jlimit (0, 2, first);
    }

    for (size_t i = 0; i < energyAllButtons.size(); ++i)
    {
        auto& button = energyAllButtons[i];
        const int choice = static_cast<int> (i) - 1; // 0 -> -1 Auto, 1 -> 0 Low, ...
        button.setVisible (havePlayers);

        if (coloursDirty)
            button.setTooltip (energyTooltipText());

        styleSegment (button, havePlayers && litEnergy == choice);
    }

    bool rowsChanged = rows.size() != players.size();

    if (! rowsChanged)
        for (size_t i = 0; i < players.size(); ++i)
            if (rows[i]->trackId != players[i].trackId)
            {
                rowsChanged = true;
                break;
            }

    if (rowsChanged)
    {
        rows.clear();

        for (const auto& player : players)
        {
            auto row = std::make_unique<PlayerRow>();
            row->trackId = player.trackId;

            row->energyButton.setClickingTogglesState (false);
            row->energyButton.setTooltip (energyTooltipText());
            row->energyButton.onClick = [this, trackId = player.trackId, raw = row.get()]
            {
                showEnergyMenu (trackId, raw->energyButton);
            };

            row->styleEditor.setMultiLine (false);
            row->styleEditor.setReturnKeyStartsNewLine (false);
            row->styleEditor.setSelectAllWhenFocused (true);
            row->styleEditor.setFont (laf.makeFont (norma::core::text::label));
            NormaLookAndFeel::makeField (row->styleEditor);
            row->styleEditor.setTextToShowWhenEmpty ("As the player usually plays",
                                                     NormaLookAndFeel::colour (theme.text_tertiary));
            row->styleEditor.setTooltip ("What it should play here, if it is something else");
            row->styleEditor.onReturnKey = [this, trackId = player.trackId, raw = row.get()]
            {
                applyPlayerSectionStyle (trackId, raw->styleEditor.getText().trim());
            };
            row->styleEditor.onFocusLost = [this, trackId = player.trackId, raw = row.get()]
            {
                applyPlayerSectionStyle (trackId, raw->styleEditor.getText().trim());
            };

            row->tacetButton.setClickingTogglesState (true);
            row->tacetButton.setTooltip ("Silent here");
            row->tacetButton.onClick = [this, trackId = player.trackId, raw = row.get()]
            {
                applyPlayerSectionTacet (trackId, raw->tacetButton.getToggleState());
            };

            view.addAndMakeVisible (row->energyButton);
            view.addAndMakeVisible (row->styleEditor);
            view.addAndMakeVisible (row->tacetButton);

            row->writeButton.setClickingTogglesState (false);
            row->writeButton.onClick = [this, trackId = player.trackId] { writePart (trackId); };
            view.addAndMakeVisible (row->writeButton);
            rows.push_back (std::move (row));
        }
    }

    const auto* section = selectedSection();

    for (size_t i = 0; i < rows.size(); ++i)
    {
        auto& row = *rows[i];

        if (i >= players.size() || ! havePlayers)
        {
            row.energyButton.setVisible (false);
            row.styleEditor.setVisible (false);
            row.tacetButton.setVisible (false);
            row.writeButton.setVisible (false);
            continue;
        }

        const auto& player = players[i];
        row.energyButton.setVisible (true);
        row.styleEditor.setVisible (true);
        row.tacetButton.setVisible (true);
        row.writeButton.setVisible (true);

        const auto energyText = ui::energyButtonText (player.energy, section != nullptr ? section->name
                                                                                        : juce::String());
        if (row.energyButton.getButtonText() != energyText)
            row.energyButton.setButtonText (energyText);

        if (! row.styleEditor.hasKeyboardFocus (true) && row.styleEditor.getText() != player.styleText)
        {
            row.styleEditor.setText (player.styleText, false);
            row.styleEditor.applyFontToAllText (laf.makeFont (norma::core::text::label));
            row.styleEditor.moveCaretToTop (false);
        }

        if (row.tacetButton.getToggleState() != player.tacet)
            row.tacetButton.setToggleState (player.tacet, juce::dontSendNotification);

        const bool on = player.tacet;
        row.tacetButton.setColour (juce::TextButton::buttonColourId,
                                   NormaLookAndFeel::colour (on ? theme.accent_fill : theme.surface_base));
        row.tacetButton.setColour (juce::TextButton::buttonOnColourId,
                                   NormaLookAndFeel::colour (theme.accent_fill));
        row.tacetButton.setColour (juce::TextButton::textColourOffId,
                                   NormaLookAndFeel::colour (on ? theme.accent_onFill : theme.text_secondary));
        row.tacetButton.setColour (juce::TextButton::textColourOnId,
                                   NormaLookAndFeel::colour (theme.accent_onFill));
    }

    coloursDirty = false;
    updateWriteButtons();
}

std::optional<PartWriter::Place> SectionBandView::Impl::selectedPlace() const
{
    if (const auto* section = selectedSection())
        return PartWriter::Place { section->name, section->startBeat, section->endBeat, section->markerId };

    return std::nullopt;
}

bool SectionBandView::Impl::isWritingHere() const
{
    const auto* writer = session.getPartWriter();
    const auto place = selectedPlace();

    return writer != nullptr && place.has_value()
           && std::any_of (players.begin(), players.end(), [&] (const PlayerInfo& player)
                           { return writer->getStatus (player.trackId, *place).has_value(); });
}

void SectionBandView::Impl::updateWriteButtons()
{
    const auto* writer = session.getPartWriter();
    const auto place = selectedPlace();

    if (writer == nullptr || ! place.has_value())
        return;

    const auto apply = [] (juce::TextButton& button, const juce::String& text, const juce::String& tip, bool enabled)
    {
        if (button.getButtonText() != text)
            button.setButtonText (text);

        if (button.getTooltip() != tip)
            button.setTooltip (tip);

        button.setEnabled (enabled);
    };

    bool anyCanWrite = false;

    for (std::size_t i = 0; i < rows.size() && i < players.size(); ++i)
    {
        const auto& player = players[i];
        const auto status = writer->getStatus (player.trackId, *place);
        const bool canWrite = ! player.tacet && ! player.frozen;
        anyCanWrite = anyCanWrite || canWrite;

        apply (rows[i]->writeButton,
               status.has_value() ? PartWriter::describe (*status) : juce::String ("Write"),
               status.has_value() ? juce::String (status->held ? "The part is ready. If you add it, you can't redo what you undid." : "Stop writing")
               : player.frozen    ? juce::String ("Unfreeze this player first")
               : player.tacet     ? juce::String ("Silent here")
                                  : "Magenta writes " + player.name + "'s part for " + place->name
                                        + " while you keep working, and adds it as a take",
               status.has_value() || canWrite);
    }

    const bool writing = isWritingHere();
    apply (writeAllButton, writing ? "Stop writing" : "Write every part",
           writing ? "Stop writing the parts of this section"
                   : "Magenta writes a part for every player in this section while you keep working",
           writing || anyCanWrite);
}

//==================================================================================================
int SectionBandView::Impl::layoutAll()
{
    auto area = view.getLocalBounds();
    const int pad = px (norma::core::space::s16);
    const int x = area.getX() + pad;
    const int width = juce::jmax (0, area.getWidth() - 2 * pad);
    int y = area.getY() + pad;

    const int metaLine = px (norma::core::text::label.lineHeight);
    const int labelLine = px (norma::core::text::label.lineHeight);
    const int bodyLine = px (norma::core::text::body.lineHeight);
    const int controlSm = px (norma::core::size::controlSm);
    const int controlMd = px (norma::core::size::controlMd);

    pillsBounds = {};
    selectedLineBounds = {};
    chordsLineBounds = {};
    leadInLineBounds = {};
    loopBounds = {};
    rehearseBounds = {};
    writeAllBounds = {};
    energyAllLabelBounds = {};
    emptyTextBounds = {};

    if (sections.empty())
    {
        emptyTextBounds = area.reduced (pad, pad);

        for (auto& pill : pills)
        {
            pill->bounds = {};
            pill->button.setBounds ({});
            pill->button.setVisible (false);
        }

        for (auto& row : rows)
        {
            row->rowBounds = {};
            row->energyButton.setBounds ({});
            row->styleEditor.setBounds ({});
            row->tacetButton.setBounds ({});
            row->writeButton.setBounds ({});
        }

        loopButton.setBounds ({});
        rehearseButton.setBounds ({});
        leadInButton.setBounds ({});
        writeAllButton.setBounds ({});
        for (auto& button : energyAllButtons)
            button.setBounds ({});

        return y + pad;
    }

    // 1. Section pills.
    if (! pills.empty())
    {
        const int gap = px (norma::core::space::s8);
        const int count = static_cast<int> (pills.size());
        // Pills share the width but stay pill-sized, and wrap onto more lines in a long song.
        const int pillWidth = juce::jlimit (px (norma::core::space::s48 * 1.5f),
                                            px (norma::core::space::s48 * 4.0f),
                                            (width - gap * (count - 1)) / juce::jmax (1, count));
        int pillX = x;
        int pillY = y;

        for (int i = 0; i < count; ++i)
        {
            if (pillX > x && pillX + pillWidth > x + width)
            {
                pillX = x;
                pillY += controlMd + gap;
            }

            auto& pill = *pills[static_cast<size_t> (i)];
            pill.bounds = { pillX, pillY, pillWidth, controlMd };
            pill.button.setBounds (pill.bounds);
            pill.button.setVisible (true);
            pillX += pillWidth + gap;
        }

        pillsBounds = { x, y, width, pillY + controlMd - y };
        y = pillY + controlMd + px (norma::core::space::s12);
    }

    // 2. The selected section's line.
    selectedLineBounds = { x, y, width, labelLine };
    y += labelLine + px (norma::core::space::s2);
    chordsLineBounds = { x, y, width, metaLine };
    y += metaLine;
    if (leadInLine.isNotEmpty())
    {
        y += px (norma::core::space::s2);
        leadInLineBounds = { x, y, width, metaLine };
        y += metaLine;
    }
    y += px (norma::core::space::s8);

    const int buttonGap = px (norma::core::space::s8);
    const int loopWidth = px (norma::core::space::s48 * 2.75f);
    const int rehearseWidth = px (norma::core::space::s48 * 2.25f);
    loopBounds = { x, y, loopWidth, controlSm };
    rehearseBounds = { x + loopWidth + buttonGap, y, rehearseWidth, controlSm };
    loopButton.setBounds (loopBounds);
    rehearseButton.setBounds (rehearseBounds);
    const auto leadInBounds = rehearseBounds.translated (rehearseWidth + buttonGap, 0);
    leadInButton.setBounds (leadInBounds);
    writeAllBounds = leadInBounds.translated (rehearseWidth + buttonGap, 0)
                         .withWidth (px (norma::core::space::s48 * 2.75f));
    writeAllButton.setBounds (writeAllBounds);
    y += controlSm + px (norma::core::space::s16);

    if (players.empty())
    {
        emptyTextBounds = { x, y + px (norma::core::space::s8), width,
                            juce::jmax (bodyLine * 2, px (norma::core::space::s48 * 2)) };

        for (auto& button : energyAllButtons)
            button.setBounds ({});

        for (auto& row : rows)
        {
            row->rowBounds = {};
            row->energyButton.setBounds ({});
            row->styleEditor.setBounds ({});
            row->tacetButton.setBounds ({});
            row->writeButton.setBounds ({});
        }

        return y + px (norma::core::space::s8) + emptyTextBounds.getHeight() + pad;
    }

    // 3. Energy for all players.
    energyAllLabelBounds = { x, y, width, metaLine };
    y += metaLine + px (norma::core::space::s4);
    const int segGap = px (norma::core::space::s4);
    const int segWidth = juce::jlimit (px (norma::core::space::s48 * 1.5f),
                                       px (norma::core::space::s48 * 2.0f),
                                       (width - 3 * segGap) / 4);

    for (size_t i = 0; i < energyAllButtons.size(); ++i)
    {
        energyAllBounds[i] = { x + static_cast<int> (i) * (segWidth + segGap), y, segWidth,
                               controlSm };
        energyAllButtons[i].setBounds (energyAllBounds[i]);
    }

    y += controlSm + px (norma::core::space::s12);

    // 4. One row per Komites player.
    const int rowGap = px (norma::core::space::s4);
    const int tacetWidth = px (norma::core::space::s16 * 3.5f);
    // The longest words it can say, so that it stays as wide while they change.
    const int energyWidth = static_cast<int> (std::ceil (text_fit::widthOf (laf.makeFont (norma::core::text::label),
                                                                           ui::energyButtonText (1, {}).replace ("Medium", "Auto (Medium)"))))
                          + 2 * px (norma::core::space::s8);
    const int writeWidth = px (norma::core::space::s48 * 2.0f); // fits "Writing 100 %"
    const int nameColumnWidth = px (norma::core::space::s48 * 3.0f);
    const int badgeWidth = px (norma::core::space::s48 * 1.25f);

    for (size_t i = 0; i < rows.size(); ++i)
    {
        auto& row = *rows[i];
        row.rowBounds = { x, y, width, controlMd };
        auto inner = row.rowBounds.reduced (px (norma::core::space::s4), 0);
        row.writeBounds = inner.removeFromRight (writeWidth);
        inner.removeFromRight (px (norma::core::space::s12));
        row.tacetBounds = inner.removeFromRight (tacetWidth);
        inner.removeFromRight (px (norma::core::space::s4));
        row.energyBounds = inner.removeFromRight (energyWidth);
        inner.removeFromRight (px (norma::core::space::s12));
        row.nameBounds = inner.removeFromLeft (juce::jmin (nameColumnWidth, inner.getWidth() / 2));
        row.badgeBounds = row.nameBounds.removeFromRight (juce::jmin (badgeWidth,
                                                                       row.nameBounds.getWidth() / 2));
        row.styleBounds = inner.withTrimmedLeft (px (norma::core::space::s8));
        row.energyButton.setBounds (row.energyBounds);
        row.styleEditor.setBounds (row.styleBounds);
        row.tacetButton.setBounds (row.tacetBounds);
        row.writeButton.setBounds (row.writeBounds);
        y += controlMd + rowGap;
    }

    return y + pad;
}

//==================================================================================================
void SectionBandView::Impl::paintRows (juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const auto nameFont = laf.makeFont (norma::core::text::body);
    const auto badgeFont = laf.makeFont (norma::core::text::label);

    for (size_t i = 0; i < rows.size() && i < players.size(); ++i)
    {
        const auto& row = *rows[i];
        const auto& player = players[i];

        if (row.rowBounds.isEmpty())
            continue;

        g.setFont (nameFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_primary));
        text_fit::drawSingleLine (g, player.name, row.nameBounds, juce::Justification::centredLeft);

        if (! row.badgeBounds.isEmpty())
        {
            const auto badgeRect = row.badgeBounds.reduced (px (norma::core::space::s2), 0)
                                       .withSizeKeepingCentre (row.badgeBounds.getWidth()
                                                                   - 2 * px (norma::core::space::s2),
                                                               px (norma::core::text::label.lineHeight
                                                                   + norma::core::space::s4));
            g.setColour (NormaLookAndFeel::colour (theme.surface_raised));
            g.fillRoundedRectangle (badgeRect.toFloat(), norma::core::radius::xs);
            g.setColour (NormaLookAndFeel::colour (theme.line_edge));
            g.drawRoundedRectangle (badgeRect.toFloat().reduced (norma::core::border::width * 0.5f),
                                    norma::core::radius::xs, norma::core::border::width);
            g.setFont (badgeFont);
            g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
            text_fit::drawSingleLine (g, player.roleBadge,
                                      badgeRect.reduced (px (norma::core::space::s2), 0),
                                      juce::Justification::centred);
        }
    }
}

void SectionBandView::Impl::paintAll (juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const auto& daw = laf.daw();
    g.fillAll (NormaLookAndFeel::colour (daw.pane_dock));

    if (! emptyText.isEmpty())
    {
        g.setFont (laf.makeFont (norma::core::text::body));
        g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
        g.drawText (emptyText, emptyTextBounds, juce::Justification::centred, true);
    }

    if (sections.empty())
        return;

    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (NormaLookAndFeel::colour (theme.text_primary));
    g.drawText (selectedLine, selectedLineBounds, juce::Justification::centredLeft, true);

    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText (chordsLine, chordsLineBounds, juce::Justification::centredLeft, true);
    if (leadInLine.isNotEmpty())
        text_fit::drawSingleLine (g, leadInLine, leadInLineBounds, juce::Justification::centredLeft);

    if (players.empty())
        return;

    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText ("Everyone:", energyAllLabelBounds,
                juce::Justification::centredLeft, true);

    paintRows (g);
}

//==================================================================================================
void SectionBandView::Impl::selectFromPill (int markerId)
{
    requestedMarkerId = markerId;

    if (view.onSectionSelected != nullptr)
        view.onSectionSelected (markerId);

    refreshNow (true);
}

void SectionBandView::Impl::movePlayheadToSection (int markerId)
{
    for (const auto& section : sections)
    {
        if (section.markerId != markerId)
            continue;

        auto& edit = session.getEdit();
        edit.getTransport().setPosition (
            edit.tempoSequence.toTime (te::BeatPosition::fromBeats (section.startBeat)));

        if (view.onChanged != nullptr)
            view.onChanged();

        view.repaint();
        return;
    }
}

void SectionBandView::Impl::loopSelectedSection()
{
    const auto* section = selectedSection();

    if (section == nullptr)
        return;

    auto args = std::make_unique<juce::DynamicObject>();
    args->setProperty ("startBeat", section->startBeat);
    args->setProperty ("endBeat", section->endBeat);
    args->setProperty ("enabled", true);
    const auto result = CycleController::applyCommand (session, "kantus.cycle.setRange",
                                                       juce::var (args.release()));

    if (! result.ok)
    {
        if (view.onNotice != nullptr && result.message.isNotEmpty())
            view.onNotice (result.message);

        return;
    }

    if (view.onChanged != nullptr)
        view.onChanged();

    view.repaint();
}

void SectionBandView::Impl::rehearseSelectedSection()
{
    if (resolvedMarkerId > 0 && view.onRehearseSection != nullptr)
        view.onRehearseSection (resolvedMarkerId);
}

void SectionBandView::Impl::showLeadInMenu()
{
    if (resolvedMarkerId <= 0)
        return;

    auto safeView = juce::Component::SafePointer<SectionBandView> (&view);
    LeadInMenu::build (session.getEdit(), resolvedMarkerId)
        .showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&leadInButton),
                        [safeView, this, markerId = resolvedMarkerId] (int result)
                        {
                            if (safeView != nullptr && result != 0)
                                chooseLeadIn (markerId, result);
                        });
}

void SectionBandView::Impl::chooseLeadIn (int markerId, int itemId)
{
    auto& edit = session.getEdit();
    if (itemId == LeadInMenu::kHearId)
    {
        if (const double beat = LeadInMenu::hearFrom (edit, markerId); beat >= 0.0 && view.onPlayFrom != nullptr)
            view.onPlayFrom (beat);
        return;
    }

    if (const auto done = LeadInMenu::choose (edit, markerId, itemId); ! done.ok)
    {
        if (view.onNotice != nullptr)
            view.onNotice (done.message);
        return;
    }

    refreshNow (true);
    if (view.onChanged != nullptr)
        view.onChanged();
}

void SectionBandView::Impl::writePart (const juce::String& trackId)
{
    auto* writer = session.getPartWriter();
    auto* track = findTrackById (trackId);
    const auto place = selectedPlace();

    if (writer == nullptr || track == nullptr || ! place.has_value())
        return;

    juce::String error;

    if (const auto status = writer->getStatus (trackId, *place); status.has_value() && status->held)
        writer->land (trackId, *place);
    else if (status.has_value())
        writer->cancel (trackId, place);
    else if (! writer->write (*track, *place, error) && view.onNotice != nullptr)
        view.onNotice (error);

    updateWriteButtons();
}

void SectionBandView::Impl::writeAllParts()
{
    auto* writer = session.getPartWriter();
    const auto place = selectedPlace();

    if (writer == nullptr || ! place.has_value())
        return;

    const bool stop = isWritingHere();
    juce::String error;

    // Drums and bass first: the others then have the groove to play with.
    auto order = players;
    std::stable_sort (order.begin(), order.end(), [] (const PlayerInfo& a, const PlayerInfo& b)
    {
        const auto rank = [] (const PlayerInfo& player)
        {
            return player.roleBadge.containsIgnoreCase ("drum") ? 0 : player.roleBadge.containsIgnoreCase ("bass") ? 1 : 2;
        };
        return rank (a) < rank (b);
    });

    for (const auto& player : order)
    {
        if (stop)
            writer->cancel (player.trackId, place);
        else if (auto* track = findTrackById (player.trackId); track != nullptr && ! player.tacet && ! player.frozen)
            writer->write (*track, *place, error);
    }

    if (error.isNotEmpty() && view.onNotice != nullptr)
        view.onNotice (error);

    updateWriteButtons();
}

void SectionBandView::Impl::applyEnergyForAll (int energy)
{
    auto* controller = session.getKomitesController();

    if (controller == nullptr || resolvedMarkerId <= 0)
        return;

    auto& edit = session.getEdit();
    bool changed = false;

    {
        undo::beginTransaction (edit, "Section Energy, Everyone");
        undo::BatchScope batch;

        for (auto* track : controller->getPlayerTracks())
        {
            if (track == nullptr)
                continue;

            auto state = controller->getState (*track);

            if (! state.has_value())
                continue;

            if (! setEnergyInState (*state, resolvedMarkerId, energy))
                continue;

            controller->setState (*track, *state, KomitesController::Undo::newStep,
                                  "Section Energy, Everyone");
            changed = true;
        }
    }

    undo::sealOpenTransaction (edit);

    if (! changed)
        return;

    if (view.onChanged != nullptr)
        view.onChanged();

    refreshNow (true);
}

void SectionBandView::Impl::applyEnergyForPlayer (const juce::String& trackId, int energy)
{
    auto* controller = session.getKomitesController();
    auto* track = findTrackById (trackId);

    if (controller == nullptr || track == nullptr || resolvedMarkerId <= 0)
        return;

    auto state = controller->getState (*track);

    if (! state.has_value() || ! setEnergyInState (*state, resolvedMarkerId, energy))
        return;

    controller->setState (*track, *state, KomitesController::Undo::newStep, "Section Energy");

    if (view.onChanged != nullptr)
        view.onChanged();

    refreshNow (true);
}

void SectionBandView::Impl::showEnergyMenu (const juce::String& trackId, juce::Component& target)
{
    const auto* info = playerInfo (trackId);
    const int current = info != nullptr ? info->energy : -1;

    juce::PopupMenu menu;
    menu.addItem (1, ui::energyChoiceLabel (-1), true, current < 0);
    menu.addItem (2, ui::energyChoiceLabel (0), true, current == 0);
    menu.addItem (3, ui::energyChoiceLabel (1), true, current == 1);
    menu.addItem (4, ui::energyChoiceLabel (2), true, current == 2);

    auto safeView = juce::Component::SafePointer<SectionBandView> (&view);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target),
                        [safeView, this, trackId] (int result) mutable
                        {
                            if (safeView == nullptr || result == 0)
                                return;

                            switch (result)
                            {
                                case 1: applyEnergyForPlayer (trackId, -1); break;
                                case 2: applyEnergyForPlayer (trackId, 0); break;
                                case 3: applyEnergyForPlayer (trackId, 1); break;
                                case 4: applyEnergyForPlayer (trackId, 2); break;
                                default: break;
                            }
                        });
}

void SectionBandView::Impl::applyPlayerSectionStyle (const juce::String& trackId,
                                                     const juce::String& text)
{
    if (refreshing)
        return;

    auto* controller = session.getKomitesController();
    auto* track = findTrackById (trackId);

    if (controller == nullptr || track == nullptr || resolvedMarkerId <= 0)
        return;

    auto state = controller->getState (*track);

    if (! state.has_value())
        return;

    auto* found = findSectionStyle (*state, resolvedMarkerId);
    bool changed = false;

    if (found != nullptr)
    {
        if (found->styleText == text)
            return;

        found->styleText = text;
        found->styleTokens.clear();
        changed = true;
    }
    else if (text.isNotEmpty())
    {
        KomitesController::SectionStyle section;
        section.markerId = resolvedMarkerId;
        section.styleText = text;
        state->sections.add (section);
        changed = true;
    }

    if (! changed)
        return;

    controller->setState (*track, *state, KomitesController::Undo::newStep,
                          "Section Style");

    if (view.onChanged != nullptr)
        view.onChanged();

    refreshNow (true);
}

void SectionBandView::Impl::applyPlayerSectionTacet (const juce::String& trackId, bool tacet)
{
    if (refreshing)
        return;

    auto* controller = session.getKomitesController();
    auto* track = findTrackById (trackId);

    if (controller == nullptr || track == nullptr || resolvedMarkerId <= 0)
        return;

    auto state = controller->getState (*track);

    if (! state.has_value())
        return;

    auto* found = findSectionStyle (*state, resolvedMarkerId);

    if (found != nullptr)
    {
        if (found->tacet == tacet)
            return;

        found->tacet = tacet;
    }
    else
    {
        KomitesController::SectionStyle section;
        section.markerId = resolvedMarkerId;
        section.tacet = tacet;
        state->sections.add (section);
    }

    controller->setState (*track, *state, KomitesController::Undo::newStep,
                          "Section Style");

    if (view.onChanged != nullptr)
        view.onChanged();

    refreshNow (true);
}

//==================================================================================================
SectionBandView::SectionBandView (AudioSession& session, NormaLookAndFeel& laf)
    : impl (std::make_unique<Impl> (*this, session, laf))
{
    const std::array<const char*, 4> energyNames { "Auto", "Low", "Medium", "High" };

    for (size_t i = 0; i < impl->energyAllButtons.size(); ++i)
    {
        auto& button = impl->energyAllButtons[i];
        button.setButtonText (energyNames[i]);
        button.setClickingTogglesState (false);
        button.onClick = [this, i] { impl->applyEnergyForAll (static_cast<int> (i) - 1); };
        addAndMakeVisible (button);
    }

    impl->loopButton.setClickingTogglesState (false);
    impl->loopButton.onClick = [this] { impl->loopSelectedSection(); };
    addAndMakeVisible (impl->loopButton);

    impl->rehearseButton.setClickingTogglesState (false);
    impl->rehearseButton.onClick = [this] { impl->rehearseSelectedSection(); };
    addAndMakeVisible (impl->rehearseButton);

    impl->leadInButton.setClickingTogglesState (false);
    impl->leadInButton.onClick = [this] { impl->showLeadInMenu(); };
    addAndMakeVisible (impl->leadInButton);

    impl->writeAllButton.setClickingTogglesState (false);
    impl->writeAllButton.onClick = [this] { impl->writeAllParts(); };
    addAndMakeVisible (impl->writeAllButton);

    startTimer (100);
    impl->refreshNow (true);
}

SectionBandView::~SectionBandView()
{
    stopTimer();
}

void SectionBandView::paint (juce::Graphics& g)
{
    impl->paintAll (g);
}

void SectionBandView::resized()
{
    if (impl->inLayout)
        return;

    const int needed = impl->layoutAll();

    if (needed > getHeight() && getWidth() > 0 && ! impl->refreshing)
    {
        const juce::ScopedValueSetter<bool> guard (impl->inLayout, true);
        setSize (getWidth(), needed);
    }
}

void SectionBandView::lookAndFeelChanged()
{
    impl->coloursDirty = true;
    impl->refreshNow (true);
}

void SectionBandView::visibilityChanged()
{
    if (impl != nullptr && isVisible())
        impl->refreshNow (true);
}

void SectionBandView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    impl->refreshNow();
}

void SectionBandView::setSelectedSection (int markerId)
{
    if (markerId <= 0)
        return;

    impl->requestedMarkerId = markerId;
    impl->refreshNow (true);
}

int SectionBandView::getSelectedSection() const noexcept
{
    return impl->resolvedMarkerId;
}

//==================================================================================================
void SectionBandView::refreshForTesting()
{
    impl->refreshNow (true);
}

juce::StringArray SectionBandView::getSectionPillTextsForTesting() const
{
    juce::StringArray texts;

    for (const auto& section : impl->sections)
        texts.add (section.pillText);

    return texts;
}

juce::StringArray SectionBandView::getSectionNamesForTesting() const
{
    juce::StringArray names;

    for (const auto& section : impl->sections)
        names.add (section.name);

    return names;
}

juce::StringArray SectionBandView::getPlayerNamesForTesting() const
{
    juce::StringArray names;

    for (const auto& player : impl->players)
        names.add (player.name);

    return names;
}

juce::StringArray SectionBandView::getPlayerRoleBadgesForTesting() const
{
    juce::StringArray badges;

    for (const auto& player : impl->players)
        badges.add (player.roleBadge);

    return badges;
}

juce::StringArray SectionBandView::getPlayerEnergyButtonTextsForTesting() const
{
    juce::StringArray texts;

    for (size_t i = 0; i < impl->rows.size() && i < impl->players.size(); ++i)
        texts.add (impl->rows[i]->energyButton.getButtonText());

    return texts;
}

int SectionBandView::getLitEnergyForAllForTesting() const
{
    return impl->litEnergy;
}

juce::String SectionBandView::getEmptyTextForTesting() const
{
    return impl->emptyText;
}

juce::String SectionBandView::getSelectedSectionLineForTesting() const
{
    return impl->selectedLine;
}

juce::String SectionBandView::getSelectedChordsLineForTesting() const
{
    return impl->chordsLine;
}

int SectionBandView::getSelectedSectionForTesting() const noexcept
{
    return impl->resolvedMarkerId;
}

void SectionBandView::clickPillForTesting (int markerId)
{
    for (auto& pill : impl->pills)
        if (pill->markerId == markerId && pill->button.onClick != nullptr)
        {
            pill->button.onClick();
            return;
        }
}

void SectionBandView::doubleClickPillForTesting (int markerId)
{
    for (auto& pill : impl->pills)
        if (pill->markerId == markerId)
        {
            if (pill->button.onDoubleClick != nullptr)
                pill->button.onDoubleClick();
            return;
        }
}

void SectionBandView::chooseEnergyForAllForTesting (int energy)
{
    const int index = juce::jlimit (0, 3, energy + 1);

    if (impl->energyAllButtons[static_cast<size_t> (index)].onClick != nullptr)
        impl->energyAllButtons[static_cast<size_t> (index)].onClick();
}

void SectionBandView::chooseEnergyForPlayerForTesting (int playerIndex, int energy)
{
    if (playerIndex >= 0 && playerIndex < static_cast<int> (impl->players.size()))
        impl->applyEnergyForPlayer (impl->players[static_cast<size_t> (playerIndex)].trackId, energy);
}

void SectionBandView::setSectionStyleForTesting (int playerIndex, const juce::String& text)
{
    if (playerIndex >= 0 && playerIndex < static_cast<int> (impl->players.size()))
        impl->applyPlayerSectionStyle (impl->players[static_cast<size_t> (playerIndex)].trackId, text);
}

void SectionBandView::toggleTacetForTesting (int playerIndex)
{
    if (playerIndex < 0 || playerIndex >= static_cast<int> (impl->players.size()))
        return;

    const auto& player = impl->players[static_cast<size_t> (playerIndex)];
    impl->applyPlayerSectionTacet (player.trackId, ! player.tacet);
}

bool SectionBandView::isTacetOnForTesting (int playerIndex) const
{
    if (playerIndex < 0 || playerIndex >= static_cast<int> (impl->players.size()))
        return false;

    return impl->players[static_cast<size_t> (playerIndex)].tacet;
}

juce::StringArray SectionBandView::getWriteButtonTextsForTesting() const
{
    juce::StringArray texts;

    for (const auto& row : impl->rows)
        texts.add (row->writeButton.getButtonText());

    return texts;
}

bool SectionBandView::isWriteEnabledForTesting (int playerIndex) const
{
    return juce::isPositiveAndBelow (playerIndex, (int) impl->rows.size())
           && impl->rows[(std::size_t) playerIndex]->writeButton.isEnabled();
}

void SectionBandView::clickWriteForTesting (int playerIndex)
{
    if (juce::isPositiveAndBelow (playerIndex, (int) impl->rows.size()))
        impl->rows[(std::size_t) playerIndex]->writeButton.onClick();
}

juce::String SectionBandView::getWriteAllTextForTesting() const
{
    return impl->writeAllButton.getButtonText();
}

void SectionBandView::clickWriteAllForTesting()
{
    impl->writeAllButton.onClick();
}

void SectionBandView::clickLoopForTesting()
{
    if (impl->loopButton.onClick != nullptr)
        impl->loopButton.onClick();
}

juce::String SectionBandView::getLeadInLineForTesting() const { return impl->leadInLine; }
juce::String SectionBandView::getLeadInObstacleForTesting() const { return impl->leadInObstacle; }
void SectionBandView::chooseLeadInForTesting (int itemId) { impl->chooseLeadIn (impl->resolvedMarkerId, itemId); }

void SectionBandView::clickRehearseForTesting()
{
    if (impl->rehearseButton.onClick != nullptr)
        impl->rehearseButton.onClick();
}

} // namespace kantus::komites
