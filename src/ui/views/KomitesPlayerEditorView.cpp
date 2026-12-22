#include "ui/views/KomitesPlayerEditorView.h"

#include "engine/AudioSession.h"
#include "engine/FreezeController.h"
#include "engine/PartWriter.h"
#include "engine/ArrangementController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesListenHub.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "engine/SongChanges.h"
#include "ui/KantusIcons.h"
#include "ui/TrackColours.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <vector>

namespace kantus::komites {

namespace {

/** The narrowest panel with its four cards side by side; under it they stand two by two. */
constexpr float kFourCardsWidth = norma::core::space::s48 * 20.0f;
constexpr float kUsedTakeAlpha = 0.2f;
constexpr float kRecordingTakeAlpha = 0.16f;

int px (float value) noexcept
{
    return static_cast<int> (std::lround (value));
}

juce::String glyphChevronDown()
{
    return juce::String::fromUTF8 ("\xe2\x96\xbe");
}

juce::String glyphCross()
{
    return juce::String::fromUTF8 ("\xe2\x9c\x95");
}

juce::String enDash()
{
    return juce::String::fromUTF8 ("\xe2\x80\x93");
}

juce::String ellipsis()
{
    return juce::String::fromUTF8 ("\xe2\x80\xa6");
}

juce::String middleTruncate (const juce::Font& font, const juce::String& text, int maxWidth)
{
    if (maxWidth <= 0 || text.isEmpty())
        return {};

    if (juce::GlyphArrangement::getStringWidth (font, text) <= (float) maxWidth)
        return text;

    for (int keep = text.length() - 1; keep > 2; --keep)
    {
        const int head = (keep + 1) / 2;
        const auto shorter = text.substring (0, head) + ellipsis() + text.substring (text.length() - (keep - head));

        if (juce::GlyphArrangement::getStringWidth (font, shorter) <= (float) maxWidth)
            return shorter;
    }

    return ellipsis();
}

bool isAudioClip (const juce::String& path)
{
    return juce::File (path).hasFileExtension ("wav;aiff;aif;flac");
}

juce::File uniqueClipDestination (const juce::File& folder, const juce::String& fileName)
{
    auto candidate = folder.getChildFile (fileName);

    if (! candidate.exists())
        return candidate;

    const auto base = candidate.getFileNameWithoutExtension();
    const auto extension = candidate.getFileExtension();

    for (int i = 2; i < 1000; ++i)
    {
        auto next = folder.getChildFile (base + " " + juce::String (i) + extension);

        if (! next.exists())
            return next;
    }

    return {};
}

/** The well for a recording the player should sound like: drop one on it, or click to choose one. */
class ClipDropArea final : public juce::Button,
                           public juce::FileDragAndDropTarget
{
public:
    ClipDropArea() : juce::Button ("Recording to sound like") {}

    std::function<void (const juce::StringArray&)> onFiles;

    /** The view paints the well; this only shows where the keyboard is. */
    std::function<void (juce::Graphics&, juce::Rectangle<int>, bool over)> onPaint;

    bool isInterestedInFileDrag (const juce::StringArray& files) override
    {
        for (const auto& file : files)
            if (isAudioClip (file))
                return true;

        return false;
    }

    void fileDragEnter (const juce::StringArray&, int, int) override { setDraggedOver (true); }
    void fileDragExit (const juce::StringArray&) override { setDraggedOver (false); }

    void filesDropped (const juce::StringArray& files, int, int) override
    {
        setDraggedOver (false);

        if (onFiles != nullptr)
            onFiles (files);
    }

    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        if (onPaint != nullptr)
            onPaint (g, getLocalBounds(), over || draggedOver);
    }

private:
    void setDraggedOver (bool next)
    {
        draggedOver = next;
        repaint();
    }

    bool draggedOver = false;
};

juce::Colour toneColour (ui::Tone tone, const norma::kantus::ThemeColors& theme,
                         const norma::kantus::DawColors& daw)
{
    switch (tone)
    {
        case ui::Tone::live:      return NormaLookAndFeel::colour (theme.status_done);
        case ui::Tone::recording: return NormaLookAndFeel::colour (daw.record);
        case ui::Tone::waiting:   return NormaLookAndFeel::colour (theme.status_working);
        case ui::Tone::warning:   return NormaLookAndFeel::colour (theme.status_blocked);
        case ui::Tone::failed:    return NormaLookAndFeel::colour (theme.status_failed);
        case ui::Tone::neutral:
        default:                  return NormaLookAndFeel::colour (theme.text_secondary);
    }
}


/** A painted area: the body, or the rows of a list. */
class DockBody final : public juce::Component
{
public:
    std::function<void (juce::Graphics&)> onPaint;

    void paint (juce::Graphics& g) override
    {
        if (onPaint != nullptr)
            onPaint (g);
    }
};

/** A list in a card. It scrolls when it is longer than the card. */
struct CardList
{
    CardList()
    {
        port.setViewedComponent (&rows, false);
        port.setScrollBarsShown (true, false);
        port.setScrollBarThickness (px (norma::core::space::s6));
    }

    /** Places the list; `height` is what all its rows take. Returns the width a row has. */
    int place (juce::Rectangle<int> area, int height)
    {
        const bool scrolls = height > area.getHeight();
        const int width = juce::jmax (0, area.getWidth() - (scrolls ? px (norma::core::space::s12) : 0));
        port.setBounds (area);
        rows.setSize (width, juce::jmax (height, area.getHeight()));
        return width;
    }

    DockBody rows;
    juce::Viewport port;
};

/** Transparent hover target that carries the model's tooltip for a painted area. */
class TooltipArea final : public juce::Component,
                          public juce::TooltipClient
{
public:
    juce::String getTooltip() override { return tip; }
    void setTip (juce::String newTip) { tip = std::move (newTip); }

private:
    juce::String tip;
};

/** One take: a click uses it. */
class TakeRowButton final : public juce::Button
{
public:
    explicit TakeRowButton (NormaLookAndFeel& lookAndFeel) : juce::Button ({}), laf (lookAndFeel) {}

    void setRow (const ui::TakeRow& next)
    {
        if (next == row)
            return;

        row = next;
        setTitle (juce::StringArray { row.title, row.place, row.status }.joinIntoString (", "));
        repaint();
    }

    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto& theme = laf.theme();
        const auto& daw = laf.daw();
        const auto area = getLocalBounds().toFloat();
        const bool recording = row.tone == ui::Tone::recording;

        if (recording || row.inUse)
        {
            g.setColour (recording ? NormaLookAndFeel::colour (daw.record).withAlpha (kRecordingTakeAlpha)
                                   : NormaLookAndFeel::colour (daw.ai_fill).withAlpha (kUsedTakeAlpha));
            g.fillRoundedRectangle (area, norma::core::radius::sm);
        }
        else if (over)
        {
            g.setColour (NormaLookAndFeel::colour (theme.state_hover));
            g.fillRoundedRectangle (area, norma::core::radius::sm);
        }

        if (hasKeyboardFocus (true))
        {
            g.setColour (NormaLookAndFeel::colour (theme.line_ring));
            g.drawRoundedRectangle (area.reduced (norma::core::focus::width * 0.5f), norma::core::radius::sm,
                                    norma::core::focus::width);
        }

        auto line = getLocalBounds().withTrimmedLeft (px (norma::core::size::controlLg)).withTrimmedRight (px (norma::core::space::s12));
        const auto labelFont = laf.makeFont (norma::core::text::label);
        const auto titleFont = laf.makeFont (norma::core::text::strong);
        const auto widthOf = [] (const juce::Font& font, const juce::String& words)
        {
            return static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, words)));
        };

        g.setFont (labelFont);
        g.setColour (NormaLookAndFeel::colour (recording ? daw.record : row.inUse ? daw.ai_text : theme.text_secondary));
        g.drawText (row.status, line.removeFromRight (widthOf (labelFont, row.status) + 1),
                    juce::Justification::centredRight, false);
        line.removeFromRight (px (norma::core::space::s8));

        g.setFont (titleFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_primary));
        g.drawText (row.title, line.removeFromLeft (widthOf (titleFont, row.title) + 1),
                    juce::Justification::centredLeft, false);
        line.removeFromLeft (px (norma::core::space::s8));

        g.setFont (labelFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
        // Too narrow for "Verse, bars 9 to 16": the section's name says enough.
        const auto place = widthOf (labelFont, row.place) <= line.getWidth()
                               ? row.place
                               : row.place.upToFirstOccurrenceOf (",", false, false);
        g.drawText (place, line, juce::Justification::centredLeft, true);
    }

private:
    NormaLookAndFeel& laf;
    ui::TakeRow row;
};

/** The small triangle in front of a take: uses it and plays it from its start. */
class PlayTakeButton final : public juce::Button
{
public:
    explicit PlayTakeButton (NormaLookAndFeel& lookAndFeel) : juce::Button ({}), laf (lookAndFeel) {}

    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto area = getLocalBounds().toFloat();

        if (hasKeyboardFocus (true))
        {
            g.setColour (NormaLookAndFeel::colour (laf.theme().line_ring));
            g.drawRoundedRectangle (area.reduced (norma::core::focus::width), norma::core::radius::xs,
                                    norma::core::focus::width);
        }

        g.setColour (NormaLookAndFeel::colour (over ? laf.theme().text_primary : laf.theme().text_secondary));
        g.fillPath (makeKantusIconPath (KantusIcon::play, area.withSizeKeepingCentre (norma::core::space::s12,
                                                                                     norma::core::space::s12)));
    }

private:
    NormaLookAndFeel& laf;
};

/** One line of words in a card, placed by the layout. */
struct Caption
{
    enum class Ink { primary, secondary, tertiary };

    juce::Rectangle<int> bounds;
    juce::String text;
    norma::core::TextRole role = norma::core::text::label;
    Ink ink = Ink::secondary;
    juce::Justification at = juce::Justification::centredLeft;
    int lines = 1;
};

struct ControlRow
{
    ui::Control control = ui::Control::follow;
    juce::Slider slider;
    bool dragging = false;
    bool gestureActive = false;
    double lastSentMs = 0.0;
    float lastSentValue = 0.0f;
};

struct TakeHit
{
    int number = 0;
    juce::String folderId;
    int takeIndex = -1;
    double startBeat = 0.0;
    bool inComp = false;
};

} // namespace

//==================================================================================================
struct KomitesPlayerEditorView::Impl final : private juce::ChangeListener
{
    Impl (KomitesPlayerEditorView& owner, AudioSession& audioSession, NormaLookAndFeel& lookAndFeel);
    ~Impl() override;

    enum class Page { player, settings };

    //==============================================================================
    // Header

    void layoutHeader();
    void paintHeader (juce::Graphics& g);
    void rebuildFonts();

    //==============================================================================
    // Body: four cards on either page. Each layout function returns the height its card needs.

    void layoutBody();
    int placeCards (const std::array<int, 4>& needs, int width);
    std::array<int, 4> layoutPlayer();
    std::array<int, 4> layoutSettings();
    int layoutPlays();
    int layoutListens();
    int layoutFeel();
    int layoutTakes();

    juce::Rectangle<int> startCard (size_t card, const juce::String& title);
    void addCaption (size_t card, juce::Rectangle<int> bounds, const juce::String& text,
                     Caption::Ink ink = Caption::Ink::secondary,
                     juce::Justification at = juce::Justification::centredLeft,
                     norma::core::TextRole role = norma::core::text::label, int lines = 1);
    ControlRow& rowOf (ui::Control control);
    int layoutControl (size_t card, ui::Control control, juce::Rectangle<int> column, int y, bool onFirstPage,
                       const juce::String& nameInstead = {});
    int layoutStepper (size_t card, juce::Button& minus, juce::Button& plus, const juce::String& name,
                       const juce::String& value, juce::Rectangle<int> column, int y);
    void placeSlider (juce::Slider& slider, juce::Rectangle<int> area);
    template <size_t count>
    static void layoutSegments (std::array<juce::TextButton, count>& buttons, juce::Rectangle<int> row);

    void paintBody (juce::Graphics& g);
    void paintCard (juce::Graphics& g, size_t card);
    void paintDropWell (juce::Graphics& g, juce::Rectangle<int> area, bool over);
    void paintListenRows (juce::Graphics& g);
    void rebuildDropDashedPath (juce::Rectangle<int> area);

    //==============================================================================
    void refreshNow (bool timerTick = false);
    void readPeaks();
    void repaintChangedMeters();
    bool inputsUnchangedSinceBuild (const KomitesEngineService::Status& status,
                                    KomitesEngineService::PlayerLiveState live) const;
    bool buildCurrent();
    void updateComponents();
    void updateListenRows();
    void updateTakeRows();
    void updateEnabled();
    void updateVisibility();
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    te::AudioTrack* findTrack() const;
    std::optional<KomitesController::PlayerState> currentState() const;
    juce::String trackIdString() const { return trackId.toString(); }
    void notifyChanged();

    void applyRole (ui::RoleToggle which);
    void applyStyleText (const juce::String& text);
    void applyListenToggle (const juce::String& listenedTrackId);
    void applyListenPreset (ui::ListenPreset preset);
    void sliderChanged (ControlRow& row);
    void sliderGestureEnded (ControlRow& row);
    void fineSliderChanged();
    void fineSliderGestureEnded();
    void applyState (const KomitesController::PlayerState& state,
                     KomitesController::Undo undo = KomitesController::Undo::newStep,
                     const juce::String& transactionName = "Change Magenta Player");
    void applyNudge (int index, int delta);
    void applyRollNudge();
    void applyTravel (ui::Wander wander);
    void applyTighterStyle (bool on);
    void applyStyleLink (bool on);
    void applyCutoff (int delta);
    void applyTiming (int delta);
    void applyMirrorMode (const juce::String& mode);
    void applyListenFirst (int bars);
    void applyResetFeel();
    void applyFollowChords (bool on);
    void showListenPresetMenu();
    void useTake (int index);
    void playTake (int index);
    void writeHere();
    void writeAt (const PartWriter::Place& place);
    void showWriteMenu();
    void updateWriteButton();
    void convertToMidiNow (juce::String* errorOut);
    static juce::String convertErrorText (const juce::String& error);
    te::WaveAudioClip* selectedTakeClip (int& takeNumber) const;
    int countMidiNotes (const juce::String& midiTrackId) const;
    int beatsPerBar() const;
    double currentBpm() const;
    int listenFirstFramesForBars (int bars) const;

    void setPage (Page next);
    void toggleListen (const juce::String& listenedTrackId);
    void setControlPercent (ui::Control control, float percent);
    void setStyleText (const juce::String& text);

    // Ask Auris
    juce::String askBlockReason() const;
    void askAurisNow();
    void clickAskAuris();

    // Clip styles
    void chooseClipFile();
    void takeClipFiles (const juce::StringArray& paths);
    bool acceptClipFile (const juce::File& file, juce::String& error);
    void clipWeightSliderChanged();
    void clipWeightSliderGestureEnded();
    void setClipWeight (float weight);
    void removeClip();
    float getClipWeight() const;

    //==============================================================================
    struct Current
    {
        bool active = false;
        juce::String name;
        KomitesController::PlayerState state;
        ui::Badge badge;
        juce::String badgeFull;
        juce::String headroom, presetLabel, footnote, listenCapNote;
        ui::TrackFacts facts;
        juce::Array<ui::ListenSource> sources;
        juce::Array<ui::ListenRow> listenRows;
        juce::Array<std::uint32_t> listenColours;
        juce::Array<float> listenPeaks;
        juce::Array<ui::TakeRow> takeRows;
        std::vector<TakeHit> takeHits; ///< in the order of takeRows
        bool monitoring = false;
        bool liveSourceOn = false;
        bool frozen = false;
        bool cycling = false;
        int cycleFirstBar = 1;
        int cycleLastBar = 1;
        ui::Wander wander = ui::Wander::off;
        int listenFirstBars = 0;
    } current;

    KomitesPlayerEditorView& view;
    AudioSession& session;
    NormaLookAndFeel& laf;
    te::EditItemID trackId;
    bool destroying = false;

    Page page = Page::player;
    DockBody body;
    juce::Viewport viewport;
    std::array<juce::Rectangle<int>, 4> cards;
    std::array<std::vector<Caption>, 4> captions;

    // Header
    int leftInset = 0; ///< the dock's tabs stand there
    juce::TextButton askButton { "Ask Auris for two takes" };
    juce::TextButton versionButton { "Try another version" };
    juce::TextButton settingsButton { "All settings" };
    juce::ToggleButton liveToggle { "Not live" };
    TooltipArea badgeArea;
    juce::Rectangle<int> headerBounds, badgeBounds;

    // What it should play
    juce::TextEditor styleEditor;
    std::array<juce::TextButton, 5> chipButtons;
    std::array<juce::String, 5> chipPrompts;
    ClipDropArea clipDrop;
    juce::TextButton removeClipButton { glyphCross() };
    juce::Slider clipWeightSlider;
    std::unique_ptr<juce::FileChooser> clipChooser;
    bool clipWeightDragging = false;
    bool clipWeightGestureActive = false;
    double clipWeightLastSentMs = 0.0;
    float clipWeightLastSentValue = 0.0f;

    // What it hears
    juce::TextButton listenPresetButton;
    CardList listenList;
    juce::OwnedArray<juce::ToggleButton> listenChecks;
    std::vector<juce::Rectangle<int>> listenNameBounds, listenMeterBounds; ///< in the list
    juce::Rectangle<int> listenRuleBounds;
    juce::ToggleButton followChordsToggle { "Follow the song's chords" };

    // How it plays, on both pages
    std::array<ControlRow, 10> controlRows;

    // Takes
    CardList takeList;
    juce::OwnedArray<TakeRowButton> takeButtons;
    juce::OwnedArray<PlayTakeButton> takePlayButtons;
    juce::TextButton writeButton { "Write a part" };
    juce::TextButton writeMenuButton;
    juce::TextButton convertButton { "Turn this take into notes" };
    std::optional<PartWriter::Place> writePlace; ///< where the button writes, or is writing
    bool writing = false;

    // All settings
    std::array<juce::TextButton, 4> roleButtons;
    std::array<juce::TextButton, 3> nudgeMinus;
    std::array<juce::TextButton, 3> nudgePlus;
    std::array<juce::TextButton, 3> wanderButtons;
    juce::TextButton freshButton { "Start over" };
    juce::ToggleButton tighterToggle { "Hold the style tighter" };
    juce::ToggleButton linkToggle { "Rough and fine style together" };
    juce::Slider fineSlider;
    bool fineDragging = false;
    bool fineGestureActive = false;
    double fineLastSentMs = 0.0;
    float fineLastSentValue = 0.0f;
    juce::TextButton cutoffMinus { "-" };
    juce::TextButton cutoffPlus { "+" };
    std::array<juce::TextButton, 2> mirrorModeButtons;
    std::array<juce::TextButton, 4> listenFirstButtons;
    juce::TextButton timingMinus { "-" };
    juce::TextButton timingPlus { "+" };
    juce::TextButton resetFeelButton { "Back to normal" };

    bool agentConnected = false;
    bool agentWritable = false;

    juce::String headerSignature, bodySignature;
    juce::String lastHeaderSignature, lastBodySignature;
    juce::Array<float> lastPeaks;
    std::vector<std::pair<double, std::uint64_t>> lateHistory;
    int lastEnabledSignature = -1;
    bool coloursDirty = true;
    bool refreshing = false;
    juce::Random random;

    // P4 caches and counters (U4-13 to U4-15).
    KomitesPlayerPaintCounters counters;
    juce::Font labelFont { juce::FontOptions() };
    juce::Path dropDashedPath;
    juce::Rectangle<int> dropDashedPathBounds;
    std::uint64_t builtDocumentRevision = 0, builtStateRevision = 0;
    KomitesEngineService::Status builtStatus;
    KomitesEngineService::PlayerLiveState builtLiveState = KomitesEngineService::PlayerLiveState::off;
    bool builtKeyValid = false;
    bool builtAgentConnected = false;
    bool builtAgentWritable = false;
    bool builtCapturing = false;
    int builtCapturingTake = 0;
    int timerTicksSinceBuild = 0;
    static constexpr int kBackstopTicks = 8;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Impl)
};

//==================================================================================================
KomitesPlayerEditorView::Impl::Impl (KomitesPlayerEditorView& owner, AudioSession& audioSession,
                                     NormaLookAndFeel& lookAndFeel)
    : view (owner), session (audioSession), laf (lookAndFeel), trackId (te::EditItemID())
{
    rebuildFonts();

    const auto name = [] (auto& buttons, std::initializer_list<const char*> names)
    {
        size_t i = 0;

        for (const auto* text : names)
            buttons[i++].setButtonText (text);
    };

    name (roleButtons, { "Bass", "Drums", "Other", "Auto" });
    name (nudgeMinus, { "-", "-", "-" });
    name (nudgePlus, { "+", "+", "+" });
    name (wanderButtons, { "Off", "Slow", "Fast" });
    name (listenFirstButtons, { "Off", "1 bar", "2 bars", "4 bars" });
    name (mirrorModeButtons, { "Steady", "Free" });

    body.onPaint = [this] (juce::Graphics& g) { paintBody (g); };
    view.addAndMakeVisible (viewport);
    viewport.setViewedComponent (&body, false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (px (norma::core::space::s6));

    //------------------------------------------------------------------ header
    view.addAndMakeVisible (badgeArea);
    view.addAndMakeVisible (liveToggle);
    view.addAndMakeVisible (askButton);
    view.addAndMakeVisible (versionButton);
    view.addAndMakeVisible (settingsButton);

    askButton.setEnabled (false);
    askButton.setTooltip ("Auris isn't connected");
    askButton.onClick = [this] { askAurisNow(); };

    versionButton.setTooltip ("The same description, played another way. Alt+V also starts the player over.");
    versionButton.onClick = [this] { applyRollNudge(); };

    settingsButton.setTooltip ("Everything else you can set for this player");
    settingsButton.onClick = [this] { setPage (page == Page::settings ? Page::player : Page::settings); };

    liveToggle.onClick = [this]
    {
        if (auto* track = findTrack())
        {
            session.getProjectController().setTrackMonitoring (*track, liveToggle.getToggleState());
            refreshNow();
            notifyChanged();
        }
    };

    //------------------------------------------------------------------ what it should play
    styleEditor.setMultiLine (false);
    styleEditor.setReturnKeyStartsNewLine (false);
    styleEditor.setSelectAllWhenFocused (true);
    styleEditor.setTitle ("Description");
    NormaLookAndFeel::makeField (styleEditor);
    styleEditor.onReturnKey = [this] { applyStyleText (styleEditor.getText().trim()); };
    styleEditor.onFocusLost = [this] { applyStyleText (styleEditor.getText().trim()); };
    body.addAndMakeVisible (styleEditor);

    for (size_t i = 0; i < chipButtons.size(); ++i)
    {
        chipButtons[i].onClick = [this, i]
        {
            if (chipPrompts[i].isNotEmpty())
            {
                styleEditor.setText (chipPrompts[i], false);
                applyStyleText (chipPrompts[i]);
            }
        };
        body.addAndMakeVisible (chipButtons[i]);
    }

    clipDrop.onFiles = [this] (const juce::StringArray& files) { takeClipFiles (files); };
    clipDrop.onClick = [this] { chooseClipFile(); };
    clipDrop.onPaint = [this] (juce::Graphics& g, juce::Rectangle<int> area, bool over) { paintDropWell (g, area, over); };
    clipDrop.setTooltip ("Drop a recording here, or click to choose one");
    body.addAndMakeVisible (clipDrop);

    removeClipButton.setTitle ("Take the recording away");
    removeClipButton.setTooltip ("Take the recording away and use only words");
    removeClipButton.onClick = [this] { removeClip(); };
    body.addAndMakeVisible (removeClipButton);

    clipWeightSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    clipWeightSlider.setRange (0.0, 1.0, 0.001);
    clipWeightSlider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    clipWeightSlider.setTooltip ("How much it goes by your words, and how much by the recording");
    clipWeightSlider.onValueChange = [this] { clipWeightSliderChanged(); };
    clipWeightSlider.onDragStart = [this] { clipWeightDragging = true; };
    clipWeightSlider.onDragEnd = [this] { clipWeightSliderGestureEnded(); };
    NormaLookAndFeel::setAi (clipWeightSlider, true);
    body.addAndMakeVisible (clipWeightSlider);

    //------------------------------------------------------------------ what it hears
    listenPresetButton.setButtonText ("Everything else");
    listenPresetButton.onClick = [this] { showListenPresetMenu(); };
    body.addAndMakeVisible (listenPresetButton);

    listenList.rows.onPaint = [this] (juce::Graphics& g) { paintListenRows (g); };
    body.addAndMakeVisible (listenList.port);

    followChordsToggle.setTooltip ("The player hears the song's chords softly, one beat early, "
                                   "so it changes chord on time. Only the player hears it.");
    followChordsToggle.onClick = [this] { applyFollowChords (followChordsToggle.getToggleState()); };
    body.addAndMakeVisible (followChordsToggle);

    //------------------------------------------------------------------ how it plays
    for (size_t i = 0; i < controlRows.size(); ++i)
    {
        auto& row = controlRows[i];
        const auto& spec = ui::allControls()[i];
        row.control = spec.control;
        row.slider.setTitle (spec.label);
        row.slider.setSliderStyle (juce::Slider::LinearHorizontal);
        row.slider.setRange (0.0, 100.0, 0.01);
        row.slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        row.slider.setTooltip (spec.description);
        row.slider.onValueChange = [this, &row] { sliderChanged (row); };
        row.slider.onDragStart = [&row] { row.dragging = true; };
        row.slider.onDragEnd = [this, &row] { sliderGestureEnded (row); };
        NormaLookAndFeel::setAi (row.slider, true);
        body.addAndMakeVisible (row.slider);
    }

    //------------------------------------------------------------------ takes
    body.addAndMakeVisible (takeList.port);
    body.addAndMakeVisible (writeButton);
    body.addAndMakeVisible (writeMenuButton);
    writeButton.onClick = [this] { writeHere(); };
    writeMenuButton.setTitle ("Another place");
    writeMenuButton.setTooltip ("Choose which part of the song it writes");
    writeMenuButton.onClick = [this] { showWriteMenu(); };

    convertButton.setEnabled (false);
    convertButton.setTooltip ("Let it write a part, or keep a take, first");
    convertButton.onClick = [this]
    {
        juce::String error;
        convertToMidiNow (&error);

        if (error.isNotEmpty() && view.onNotice != nullptr)
            view.onNotice (convertErrorText (error));
    };
    body.addAndMakeVisible (convertButton);

    //------------------------------------------------------------------ all settings
    for (size_t i = 0; i < roleButtons.size(); ++i)
    {
        roleButtons[i].onClick = [this, i] { applyRole (static_cast<ui::RoleToggle> (i)); };
        body.addAndMakeVisible (roleButtons[i]);
    }

    for (size_t i = 0; i < nudgeMinus.size(); ++i)
    {
        nudgeMinus[i].onClick = [this, i] { applyNudge (static_cast<int> (i), -1); };
        nudgePlus[i].onClick = [this, i] { applyNudge (static_cast<int> (i), 1); };
        body.addAndMakeVisible (nudgeMinus[i]);
        body.addAndMakeVisible (nudgePlus[i]);
        wanderButtons[i].onClick = [this, i] { applyTravel (static_cast<ui::Wander> (i)); };
        body.addAndMakeVisible (wanderButtons[i]);
    }

    freshButton.setTooltip ("Forget what it just played and begin again");
    freshButton.onClick = [this]
    {
        if (auto* service = session.getKomitesService())
            service->freshStart (trackIdString());

        refreshNow();
    };
    body.addAndMakeVisible (freshButton);

    tighterToggle.onClick = [this] { applyTighterStyle (tighterToggle.getToggleState()); };
    body.addAndMakeVisible (tighterToggle);
    linkToggle.setTooltip ("Off: the rough and the fine side of the style each have a slider");
    linkToggle.onClick = [this] { applyStyleLink (linkToggle.getToggleState()); };
    body.addAndMakeVisible (linkToggle);

    fineSlider.setTitle ("Fine style");
    fineSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    fineSlider.setRange (0.0, 100.0, 0.01);
    fineSlider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    fineSlider.onValueChange = [this] { fineSliderChanged(); };
    fineSlider.onDragStart = [this] { fineDragging = true; };
    fineSlider.onDragEnd = [this] { fineSliderGestureEnded(); };
    NormaLookAndFeel::setAi (fineSlider, true);
    body.addAndMakeVisible (fineSlider);

    for (size_t i = 0; i < listenFirstButtons.size(); ++i)
    {
        static constexpr int bars[] { 0, 1, 2, 4 };
        listenFirstButtons[i].onClick = [this, i] { applyListenFirst (bars[i]); };
        body.addAndMakeVisible (listenFirstButtons[i]);
    }

    mirrorModeButtons[0].onClick = [this] { applyMirrorMode ("guided"); };
    mirrorModeButtons[1].onClick = [this] { applyMirrorMode ("classic"); };
    body.addAndMakeVisible (mirrorModeButtons[0]);
    body.addAndMakeVisible (mirrorModeButtons[1]);

    cutoffMinus.onClick = [this] { applyCutoff (-1); };
    cutoffPlus.onClick = [this] { applyCutoff (1); };
    timingMinus.onClick = [this] { applyTiming (-1); };
    timingPlus.onClick = [this] { applyTiming (1); };
    resetFeelButton.setTooltip ("Put all sliders of this player back to its sound's own settings");
    resetFeelButton.onClick = [this] { applyResetFeel(); };

    for (auto* button : { &cutoffMinus, &cutoffPlus, &timingMinus, &timingPlus, &resetFeelButton })
        body.addAndMakeVisible (*button);

    session.getEdit().getUndoManager().addChangeListener (this);
    refreshNow();
}

KomitesPlayerEditorView::Impl::~Impl()
{
    destroying = true;
    styleEditor.onReturnKey = nullptr;
    styleEditor.onFocusLost = nullptr;
    session.getEdit().getUndoManager().removeChangeListener (this);
}

//==================================================================================================
te::AudioTrack* KomitesPlayerEditorView::Impl::findTrack() const
{
    if (! trackId.isValid())
        return nullptr;

    return dynamic_cast<te::AudioTrack*> (te::findTrackForID (session.getEdit(), trackId));
}

std::optional<KomitesController::PlayerState> KomitesPlayerEditorView::Impl::currentState() const
{
    if (auto* track = findTrack())
        if (auto* controller = session.getKomitesController())
            return controller->getState (*track);

    return std::nullopt;
}

void KomitesPlayerEditorView::Impl::notifyChanged()
{
    if (view.onPlayerChanged != nullptr)
        view.onPlayerChanged();
}

void KomitesPlayerEditorView::Impl::applyState (const KomitesController::PlayerState& state,
                                                KomitesController::Undo undo,
                                                const juce::String& transactionName)
{
    if (auto* track = findTrack())
        if (auto* controller = session.getKomitesController())
            controller->setState (*track, state, undo, transactionName);

    refreshNow();
    notifyChanged();
}

//==================================================================================================
void KomitesPlayerEditorView::Impl::applyRole (ui::RoleToggle which)
{
    if (auto state = currentState())
    {
        state->role = ui::toggleRole (state->role, which);
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyStyleText (const juce::String& text)
{
    if (refreshing || destroying)
        return;

    if (auto state = currentState())
    {
        if (state->styleText == text)
            return;

        state->styleText = text;
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyListenToggle (const juce::String& listenedTrackId)
{
    if (auto state = currentState())
    {
        state->listensTo = ui::toggleListen (current.sources, state->listensTo, listenedTrackId);
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyListenPreset (ui::ListenPreset preset)
{
    if (auto state = currentState())
    {
        state->listensTo = ui::listensToFor (preset, current.sources);
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::showListenPresetMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Everything else");
    menu.addItem (2, "Recorded tracks");
    menu.addItem (3, "My inputs only");
    menu.addItem (4, "Nothing");

    auto safeView = juce::Component::SafePointer<KomitesPlayerEditorView> (&view);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&listenPresetButton),
                        [safeView, this] (int result) mutable
                        {
                            if (safeView == nullptr || result == 0)
                                return;

                            switch (result)
                            {
                                case 1: applyListenPreset (ui::ListenPreset::everythingElse); break;
                                case 2: applyListenPreset (ui::ListenPreset::recordedOnly); break;
                                case 3: applyListenPreset (ui::ListenPreset::liveOnly); break;
                                case 4: applyListenPreset (ui::ListenPreset::nothing); break;
                                default: break;
                            }
                        });
}

void KomitesPlayerEditorView::Impl::sliderChanged (ControlRow& row)
{
    if (refreshing)
        return;

    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr)
        return;

    auto state = controller->getState (*track);

    if (! state.has_value())
        return;

    const auto value = ui::fromPercent (row.control, static_cast<float> (row.slider.getValue()));

    if (! row.gestureActive)
    {
        row.gestureActive = true;
        row.lastSentMs = juce::Time::getMillisecondCounterHiRes();
        row.lastSentValue = value;
        ui::setValue (*state, row.control, value);
        controller->setState (*track, *state, KomitesController::Undo::gestureStart);
        refreshNow();
        notifyChanged();
        return;
    }

    const auto now = juce::Time::getMillisecondCounterHiRes();

    if (now - row.lastSentMs < 1000.0 / 15.0 || value == row.lastSentValue)
        return;

    row.lastSentMs = now;
    row.lastSentValue = value;
    ui::setValue (*state, row.control, value);
    controller->setState (*track, *state, KomitesController::Undo::gestureContinue);
    refreshNow();
    notifyChanged();
}

void KomitesPlayerEditorView::Impl::sliderGestureEnded (ControlRow& row)
{
    row.dragging = false;

    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr)
        return;

    if (! row.gestureActive)
    {
        refreshNow();
        return;
    }

    row.gestureActive = false;

    if (auto state = controller->getState (*track))
    {
        const auto value = ui::fromPercent (row.control, static_cast<float> (row.slider.getValue()));

        if (value != ui::getValue (*state, row.control))
        {
            ui::setValue (*state, row.control, value);
            controller->setState (*track, *state, KomitesController::Undo::gestureEnd);
        }
        else
        {
            controller->endGesture();
        }
    }

    refreshNow();
    notifyChanged();
}

void KomitesPlayerEditorView::Impl::fineSliderChanged()
{
    if (refreshing)
        return;

    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr)
        return;

    auto state = controller->getState (*track);

    if (! state.has_value())
        return;

    const auto value = ui::fromPercent (ui::Control::tightness,
                                        static_cast<float> (fineSlider.getValue()));

    if (! fineGestureActive)
    {
        fineGestureActive = true;
        fineLastSentMs = juce::Time::getMillisecondCounterHiRes();
        fineLastSentValue = value;
        state->fineStyle = value;
        controller->setState (*track, *state, KomitesController::Undo::gestureStart);
        refreshNow();
        notifyChanged();
        return;
    }

    const auto now = juce::Time::getMillisecondCounterHiRes();

    if (now - fineLastSentMs < 1000.0 / 15.0 || value == fineLastSentValue)
        return;

    fineLastSentMs = now;
    fineLastSentValue = value;
    state->fineStyle = value;
    controller->setState (*track, *state, KomitesController::Undo::gestureContinue);
    refreshNow();
    notifyChanged();
}

void KomitesPlayerEditorView::Impl::fineSliderGestureEnded()
{
    fineDragging = false;

    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track != nullptr && controller != nullptr && fineGestureActive)
    {
        if (auto state = controller->getState (*track))
        {
            const auto value = ui::fromPercent (ui::Control::tightness,
                                                static_cast<float> (fineSlider.getValue()));

            if (value != state->fineStyle)
            {
                state->fineStyle = value;
                controller->setState (*track, *state, KomitesController::Undo::gestureEnd);
            }
            else
            {
                controller->endGesture();
            }
        }
    }

    fineGestureActive = false;
    refreshNow();
    notifyChanged();
}

void KomitesPlayerEditorView::Impl::setControlPercent (ui::Control control, float percent)
{
    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr)
        return;

    if (auto state = controller->getState (*track))
    {
        ui::setValue (*state, control, ui::fromPercent (control, percent));
        controller->setState (*track, *state, KomitesController::Undo::gestureStart);
        controller->endGesture();
    }

    refreshNow();
    notifyChanged();
}

void KomitesPlayerEditorView::Impl::setStyleText (const juce::String& text)
{
    styleEditor.setText (text, false);
    applyStyleText (text);
}

void KomitesPlayerEditorView::Impl::toggleListen (const juce::String& listenedTrackId)
{
    applyListenToggle (listenedTrackId);
}

//==================================================================================================
juce::String KomitesPlayerEditorView::Impl::askBlockReason() const
{
    if (! current.active)
        return "This player was removed.";

    if (! agentConnected)
        return "Auris isn't connected";

    if (! agentWritable)
        return "Auris may only look. Allow changes first";

    if (! current.cycling)
        return "Set the cycle over the bars you want";

    if (current.facts.live != KomitesEngineService::PlayerLiveState::live)
        return "Let the player play live first (I)";

    return {};
}

void KomitesPlayerEditorView::Impl::askAurisNow()
{
    if (! askBlockReason().isEmpty())
        return;

    if (view.onAskAuris == nullptr)
        return;

    const auto text = "Play two contrasting takes on " + current.name + " over the cycle (bars "
                      + juce::String (current.cycleFirstBar) + enDash()
                      + juce::String (current.cycleLastBar)
                      + "): pick two styles that differ in feel, set them as lap styles with "
                        "live.set, arm the player and record two laps, then tell me each style in "
                        "one sentence.";

    view.onAskAuris (text, trackIdString());
}

void KomitesPlayerEditorView::Impl::clickAskAuris()
{
    askAurisNow();
}

float KomitesPlayerEditorView::Impl::getClipWeight() const
{
    return current.state.clipWeight;
}

bool KomitesPlayerEditorView::Impl::acceptClipFile (const juce::File& file, juce::String& error)
{
    error.clear();

    if (! current.active)
    {
        error = "This player was removed.";
        return false;
    }

    if (! file.existsAsFile())
    {
        error = "That file is gone";
        return false;
    }

    if (! file.hasFileExtension ("wav;aiff;aif;flac"))
    {
        error = "Drop a WAV, AIFF or FLAC file";
        return false;
    }

    auto state = currentState();

    if (! state.has_value())
    {
        error = "This player was removed.";
        return false;
    }

    auto target = file;
    const auto projectFile = session.getSessionSafety().getProjectFile();

    if (projectFile != juce::File{})
    {
        const auto projectDir = projectFile.getParentDirectory();

        if (! file.isAChildOf (projectDir))
        {
            const auto clipsDir = projectDir.getChildFile ("Komites Clips");

            if (clipsDir.createDirectory().failed())
            {
                error = "The recording could not be put in the song's folder";
                return false;
            }

            target = uniqueClipDestination (clipsDir, file.getFileName());

            if (target == juce::File{} || ! file.copyFileTo (target))
            {
                error = "The recording could not be copied into the song";
                return false;
            }
        }
    }

    state->styleClip =
        projectFile != juce::File{} && target.isAChildOf (projectFile.getParentDirectory())
            ? target.getRelativePathFrom (projectFile.getParentDirectory())
            : target.getFullPathName();
    state->styleTokens.clear();

    applyState (*state);
    return true;
}

//==================================================================================================
void KomitesPlayerEditorView::Impl::takeClipFiles (const juce::StringArray& paths)
{
    for (const auto& path : paths)
    {
        if (! isAudioClip (path))
            continue;

        juce::String error;

        if (! acceptClipFile (juce::File (path), error) && view.onNotice != nullptr)
            view.onNotice (error);

        return;
    }
}

void KomitesPlayerEditorView::Impl::chooseClipFile()
{
    clipChooser = std::make_unique<juce::FileChooser> ("Choose a recording to sound like", juce::File{},
                                                       "*.wav;*.aiff;*.aif;*.flac");
    juce::Component::SafePointer<KomitesPlayerEditorView> safeView (&view);
    clipChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safeView, this] (const juce::FileChooser& chooser)
                              {
                                  if (safeView != nullptr && chooser.getResult() != juce::File{})
                                      takeClipFiles ({ chooser.getResult().getFullPathName() });
                              });
}

void KomitesPlayerEditorView::Impl::removeClip()
{
    if (auto state = currentState())
    {
        if (state->styleClip.isEmpty())
            return;

        state->styleClip.clear();
        state->styleTokens.clear();
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::setClipWeight (float weight)
{
    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr)
        return;

    if (auto state = controller->getState (*track))
    {
        state->clipWeight = juce::jlimit (0.0f, 1.0f, weight);
        controller->setState (*track, *state, KomitesController::Undo::gestureStart);
        controller->endGesture();
    }

    refreshNow();
    notifyChanged();
}

void KomitesPlayerEditorView::Impl::clipWeightSliderChanged()
{
    if (refreshing)
        return;

    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr)
        return;

    auto state = controller->getState (*track);

    if (! state.has_value())
        return;

    const auto value = static_cast<float> (clipWeightSlider.getValue());

    if (! clipWeightGestureActive)
    {
        clipWeightGestureActive = true;
        clipWeightLastSentMs = juce::Time::getMillisecondCounterHiRes();
        clipWeightLastSentValue = value;
        state->clipWeight = value;
        controller->setState (*track, *state, KomitesController::Undo::gestureStart);
        refreshNow();
        notifyChanged();
        return;
    }

    const auto now = juce::Time::getMillisecondCounterHiRes();

    if (now - clipWeightLastSentMs < 1000.0 / 15.0 || value == clipWeightLastSentValue)
        return;

    clipWeightLastSentMs = now;
    clipWeightLastSentValue = value;
    state->clipWeight = value;
    controller->setState (*track, *state, KomitesController::Undo::gestureContinue);
    refreshNow();
    notifyChanged();
}

void KomitesPlayerEditorView::Impl::clipWeightSliderGestureEnded()
{
    clipWeightDragging = false;

    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr || ! clipWeightGestureActive)
    {
        refreshNow();
        return;
    }

    clipWeightGestureActive = false;

    if (auto state = controller->getState (*track))
    {
        const auto value = static_cast<float> (clipWeightSlider.getValue());

        if (std::abs (value - state->clipWeight) > 1.0e-4f)
        {
            state->clipWeight = value;
            controller->setState (*track, *state, KomitesController::Undo::gestureEnd);
        }
        else
        {
            controller->endGesture();
        }
    }

    refreshNow();
    notifyChanged();
}

//==================================================================================================
void KomitesPlayerEditorView::Impl::applyNudge (int index, int delta)
{
    if (auto state = currentState())
    {
        auto& value = state->nudge[juce::jlimit (0, 2, index)];
        value = (value + delta + 1024) % 1024;
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyRollNudge()
{
    if (auto state = currentState())
    {
        const auto rolled = ui::rollNudge (random);

        for (size_t i = 0; i < rolled.size(); ++i)
            state->nudge[i] = rolled[i];

        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyTravel (ui::Wander wander)
{
    if (auto state = currentState())
    {
        state->wanderSeconds = ui::wanderSeconds (wander);
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyTighterStyle (bool on)
{
    if (auto state = currentState())
    {
        state->tighterStyle = on;
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyFollowChords (bool on)
{
    if (auto state = currentState())
    {
        if (state->followChords == on)
            return;

        state->followChords = on;
        applyState (*state, KomitesController::Undo::newStep, "Follow the Chords");
    }
}

void KomitesPlayerEditorView::Impl::applyStyleLink (bool on)
{
    if (auto state = currentState())
    {
        state->styleLink = on;

        if (on)
            state->fineStyle = state->coarseStyle;

        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyCutoff (int delta)
{
    if (auto state = currentState())
    {
        state->cutoff = juce::jlimit (0, 12, state->cutoff + delta);
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyTiming (int delta)
{
    if (auto state = currentState())
    {
        state->timingOffsetMs = juce::jlimit (-60, 60, state->timingOffsetMs + delta);
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyMirrorMode (const juce::String& mode)
{
    if (auto state = currentState())
    {
        state->mirrorMode = mode;
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyListenFirst (int bars)
{
    if (auto state = currentState())
    {
        state->listenFirstFrames = listenFirstFramesForBars (bars);
        applyState (*state);
    }
}

void KomitesPlayerEditorView::Impl::applyResetFeel()
{
    if (auto state = currentState())
    {
        if (const auto* preset = KomitesPresets::find (state->presetId))
        {
            const auto presetState = KomitesController::PlayerState::fromPreset (*preset);
            state->follow = presetState.follow;
            state->styleAmount = presetState.styleAmount;
            state->variation = presetState.variation;
            state->styleLevels = presetState.styleLevels;
        }

        for (const auto& spec : ui::allControls())
            ui::setValue (*state, spec.control, spec.defaultValue);

        state->styleLink = false;
        state->fineStyle = state->coarseStyle;
        applyState (*state);
    }
}

int KomitesPlayerEditorView::Impl::beatsPerBar() const
{
    const auto& signature = session.getEdit().tempoSequence.getTimeSigAt (te::TimePosition::fromSeconds (0.0));
    return juce::jmax (1, signature.numerator.get());
}

double KomitesPlayerEditorView::Impl::currentBpm() const
{
    return session.getEdit().tempoSequence.getBpmAt (te::TimePosition::fromSeconds (0.0));
}

int KomitesPlayerEditorView::Impl::listenFirstFramesForBars (int bars) const
{
    return ui::listenFirstFrames (bars, currentBpm(), beatsPerBar());
}

//==================================================================================================
bool KomitesPlayerEditorView::Impl::buildCurrent()
{
    ++counters.buildCurrentCalls;
    current = Current();

    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr)
        return false;

    const auto state = controller->getState (*track);

    if (! state.has_value())
        return false;

    current.active = true;
    current.name = track->getName();
    current.state = *state;

    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    auto* service = session.getKomitesService();
    const auto komitesSettings = service != nullptr ? service->getSettings() : KomitesEngineService::Settings {};

    //------------------------------------------------------------------ what it hears
    std::map<juce::String, std::uint32_t> colours;

    for (auto* other : te::getAudioTracks (edit))
    {
        if (other == nullptr || other->itemID == track->itemID || ProjectController::isAuxBusTrack (*other))
            continue;

        ui::ListenSource source;
        source.trackId = other->itemID.toString();
        source.name = other->getName();
        source.isPlayer = KomitesController::isPlayerTrack (*other);
        // With hardware monitoring, an armed track feeds its raw input to the players live.
        source.isLive = project.isTrackMonitoring (*other)
                        || (komitesSettings.hardwareMonitoring && ! source.isPlayer
                            && ! ProjectController::isMidiTrack (*other) && project.isTrackArmed (*other));
        current.sources.add (source);

        const auto own = project.getTrackColour (*other, 0);
        colours[source.trackId] = own != 0 ? own : trackAccentColour (*other, laf.daw());
    }

    current.listenRows = ui::listenRows (current.sources, state->listensTo);

    for (const auto& row : current.listenRows)
    {
        current.listenColours.add (colours[row.trackId]);
        current.listenPeaks.add (0.0f);

        for (const auto& source : current.sources)
            if (row.on && source.trackId == row.trackId && source.isLive)
                current.liveSourceOn = true;
    }

    readPeaks();

    KomitesEngineService::Status status;

    if (service != nullptr)
        status = service->getStatus();

    double roundTripMs = 0.0;

    if (current.liveSourceOn)
        if (auto* device = edit.engine.getDeviceManager().deviceManager.getCurrentAudioDevice())
            if (const double rate = device->getCurrentSampleRate(); rate > 0.0)
                roundTripMs = 1000.0 * static_cast<double> (device->getInputLatencyInSamples()
                                                            + device->getOutputLatencyInSamples()) / rate;

    current.presetLabel = ui::listenPresetLabel (current.sources, state->listensTo) + " " + glyphChevronDown();
    current.footnote = ui::listenFootnote (current.liveSourceOn, roundTripMs, komitesSettings.evenOutLevel);
    current.listenCapNote = current.sources.size() + 1 > KomitesListenHub::kMaxSources
                                ? "A player hears at most " + juce::String (KomitesListenHub::kMaxSources) + " tracks."
                                : juce::String();
    current.frozen = FreezeController::isFrozen (*track);

    if (! current.frozen)
        current.headroom = ui::headroomLine (status.p95FrameMs, edit.engine.getDeviceManager().getBlockSizeMs(),
                                             roundTripMs, status.lateFrames);

    //------------------------------------------------------------------ takes
    const auto capturingPass = controller->getCapturingPass (*track);
    const auto sections = ArrangementController::getSections (edit);
    juce::Array<ui::TakeFacts> takeFacts;
    int takeNumber = 0;

    const auto placeOf = [&edit, &sections] (double startBeat, double endBeat)
    {
        const auto bars = barsFor (edit, startBeat, endBeat);

        for (const auto& section : sections)
            if (startBeat >= section.startBeat - 1.0e-3 && startBeat < section.endBeat - 1.0e-3)
                return section.name + ", " + bars.toLowerCase();

        return bars;
    };

    for (const auto& folder : project.getTakeFolders (*track))
    {
        std::set<int> heard;

        for (const auto& segment : folder.compSegments)
            heard.insert (segment.takeIndex);

        if (folder.takes.size() > 1 && ! folder.compSegments.empty())
            current.facts.comped = true;

        for (size_t i = 0; i < folder.takes.size(); ++i)
        {
            const int index = static_cast<int> (i);
            const auto& info = folder.takes[i];
            ui::TakeFacts take;
            take.number = ++takeNumber;
            take.capturing = capturingPass.has_value() && capturingPass->takeNumber == take.number;
            take.inComp = index == folder.activeTakeIndex || heard.count (index) > 0;
            take.partOfMix = take.inComp && heard.size() > 1;
            take.place = placeOf (info.startBeat, info.startBeat + info.lengthBeats);
            takeFacts.add (take);
            current.takeHits.push_back ({ take.number, folder.id, index, info.startBeat, take.inComp });
        }
    }

    current.takeRows = ui::takeRows (takeFacts);
    std::sort (current.takeHits.begin(), current.takeHits.end(),
               [] (const TakeHit& a, const TakeHit& b) { return a.number > b.number; });

    //------------------------------------------------------------------ its state in a word
    current.facts.takeCount = takeNumber;
    current.facts.live = service != nullptr ? service->getLiveState (trackIdString())
                                            : KomitesEngineService::PlayerLiveState::off;

    if (service != nullptr)
        if (auto core = service->coreForTrack (trackIdString()))
            current.facts.takeHeard = core->isOwnPartHeard();

    current.facts.capturing = capturingPass.has_value();
    current.facts.capturingTake = capturingPass.has_value() ? capturingPass->takeNumber : 0;
    current.facts.listensToNothing = state->listensTo.contains (ui::kListenNothing);
    current.facts.frozen = current.frozen;

    if (current.facts.live == KomitesEngineService::PlayerLiveState::live)
    {
        const auto now = juce::Time::getMillisecondCounterHiRes() / 1000.0;
        lateHistory.push_back ({ now, status.lateFrames });

        while (now - lateHistory.front().first > 2.0)
            lateHistory.erase (lateHistory.begin());

        current.facts.fallingBehind = status.lateFrames > lateHistory.front().second;
    }
    else
    {
        lateHistory.clear();
    }

    current.badge = ui::trackStateFor (current.facts);
    current.badgeFull = current.badge.full();
    ++counters.headerStringBuilds;

    current.monitoring = project.isTrackMonitoring (*track);
    current.wander = ui::wanderFor (state->wanderSeconds);
    current.listenFirstBars = ui::listenFirstBars (state->listenFirstFrames, currentBpm(), beatsPerBar());

    const auto& transport = edit.getTransport();
    current.cycling = transport.looping.get();

    if (current.cycling)
    {
        const auto loop = transport.getLoopRange();
        const double startBeat = edit.tempoSequence.toBeats (loop.getStart()).inBeats();
        const double endBeat = edit.tempoSequence.toBeats (loop.getEnd()).inBeats();
        const int perBar = beatsPerBar();
        current.cycleFirstBar = 1 + static_cast<int> (std::floor (juce::jmax (0.0, startBeat) / perBar));
        current.cycleLastBar = juce::jmax (current.cycleFirstBar,
                                           1 + static_cast<int> (std::floor (juce::jmax (0.0, endBeat - 0.001) / perBar)));
    }

    //------------------------------------------------------------------ what a repaint depends on
    juce::StringArray header { current.name, current.badgeFull, current.badge.tooltip,
                               juce::String (static_cast<int> (page)), current.monitoring ? "1" : "0",
                               current.frozen ? "1" : "0" };
    headerSignature = header.joinIntoString ("|");

    juce::StringArray shown { current.name, state->role, state->styleText, state->styleClip,
                              juce::String (state->clipWeight), state->mirrorMode, juce::String (state->fineStyle),
                              juce::String (state->nudge[0]), juce::String (state->nudge[1]), juce::String (state->nudge[2]),
                              juce::String (state->wanderSeconds), juce::String (state->timingOffsetMs),
                              juce::String (state->cutoff), juce::String (current.listenFirstBars),
                              state->tighterStyle ? "1" : "0", state->followChords ? "1" : "0", state->styleLink ? "1" : "0",
                              current.presetLabel, current.footnote, current.listenCapNote, current.headroom,
                              juce::String (static_cast<int> (page)) };

    for (const auto& spec : ui::allControls())
        shown.add (juce::String (ui::getValue (*state, spec.control)));

    for (int i = 0; i < current.listenRows.size(); ++i)
        shown.addArray ({ current.listenRows[i].trackId, current.listenRows[i].name, current.listenRows[i].note,
                          current.listenRows[i].on ? "1" : "0",
                          juce::String::toHexString ((juce::int64) current.listenColours[i]) });

    for (const auto& row : current.takeRows)
        shown.addArray ({ row.title, row.place, row.status });

    bodySignature = shown.joinIntoString ("|");

    // The cheap timer guard compares these; buildCurrent is the one full read (U4-15).
    builtDocumentRevision = session.getDocumentRevision();
    builtStateRevision = session.getStateRevision();
    builtStatus = status;
    builtLiveState = current.facts.live;
    builtAgentConnected = agentConnected;
    builtAgentWritable = agentWritable;
    builtCapturing = current.facts.capturing;
    builtCapturingTake = current.facts.capturingTake;
    builtKeyValid = true;
    return true;
}

/** The level of every track it can hear, in the order of listenRows. */
void KomitesPlayerEditorView::Impl::readPeaks()
{
    auto* service = session.getKomitesService();
    const auto hub = service != nullptr ? service->getHub() : nullptr;

    for (int i = 0; i < current.listenRows.size(); ++i)
    {
        const auto source = hub != nullptr ? hub->findSource (current.listenRows[i].trackId) : -1;
        current.listenPeaks.set (i, source >= 0 ? hub->getPeak (source) : 0.0f);
    }
}

void KomitesPlayerEditorView::Impl::repaintChangedMeters()
{
    const bool same = lastPeaks.size() == current.listenPeaks.size()
                      && listenMeterBounds.size() == static_cast<size_t> (current.listenPeaks.size());

    if (! same)
    {
        lastPeaks = current.listenPeaks;
        return; // the rows changed too, which repaints the whole body
    }

    for (int i = 0; i < current.listenPeaks.size(); ++i)
    {
        if (std::abs (current.listenPeaks[i] - lastPeaks[i]) > 0.002f)
        {
            lastPeaks.set (i, current.listenPeaks[i]);

            if (page == Page::player)
                listenList.rows.repaint (listenMeterBounds[static_cast<size_t> (i)].expanded (px (norma::core::border::width)));
        }
    }
}

void KomitesPlayerEditorView::Impl::refreshNow (bool timerTick)
{
    if (refreshing)
        return;

    const juce::ScopedValueSetter<bool> guard (refreshing, true);
    updateWriteButton(); // follows the playhead, the cycle and the writer, so on every tick

    if (timerTick)
    {
        ++timerTicksSinceBuild;

        auto* service = session.getKomitesService();
        const auto status = service != nullptr ? service->getStatus() : KomitesEngineService::Status();
        const auto live = service != nullptr ? service->getLiveState (trackIdString())
                                             : KomitesEngineService::PlayerLiveState::off;

        if (timerTicksSinceBuild < kBackstopTicks && inputsUnchangedSinceBuild (status, live))
        {
            // Nothing the full rebuild reads has changed: only keep the listen meters live.
            if (current.active)
            {
                readPeaks();
                repaintChangedMeters();
            }

            return;
        }
    }

    timerTicksSinceBuild = 0;
    const bool active = buildCurrent();

    if (! active)
    {
        builtKeyValid = false;
        headerSignature = "removed";
        bodySignature = "removed";
    }

    const bool headerChanged = headerSignature != lastHeaderSignature;
    const bool bodyChanged = bodySignature != lastBodySignature;
    lastHeaderSignature = headerSignature;
    lastBodySignature = bodySignature;

    updateComponents();
    updateEnabled();

    if (headerChanged)
    {
        layoutHeader();
        view.repaint (headerBounds);
    }

    if (bodyChanged)
    {
        layoutBody();
        body.repaint();
    }

    repaintChangedMeters();
}

bool KomitesPlayerEditorView::Impl::inputsUnchangedSinceBuild (const KomitesEngineService::Status& status,
                                                               KomitesEngineService::PlayerLiveState live) const
{
    if (! builtKeyValid)
        return false;

    if (status.state != builtStatus.state
        || status.progress != builtStatus.progress
        || status.frameMs != builtStatus.frameMs
        || status.p95FrameMs != builtStatus.p95FrameMs
        || status.lateFrames != builtStatus.lateFrames
        || status.message != builtStatus.message)
        return false;

    // The capture pass starts a moment after Record (the first drained block).
    if (auto* track = findTrack())
        if (auto* controller = session.getKomitesController())
        {
            const auto pass = controller->getCapturingPass (*track);

            if (pass.has_value() != builtCapturing
                || (pass.has_value() ? pass->takeNumber : 0) != builtCapturingTake)
                return false;
        }

    return live == builtLiveState
           && session.getDocumentRevision() == builtDocumentRevision
           && session.getStateRevision() == builtStateRevision
           && agentConnected == builtAgentConnected
           && agentWritable == builtAgentWritable;
}

void KomitesPlayerEditorView::Impl::changeListenerCallback (juce::ChangeBroadcaster*)
{
    refreshNow();
}

//==================================================================================================
void KomitesPlayerEditorView::Impl::updateComponents()
{
    const auto& theme = laf.theme();
    const auto setText = [] (juce::Button& button, const juce::String& text)
    {
        if (button.getButtonText() != text)
            button.setButtonText (text);
    };
    const auto setOn = [] (juce::Button& button, bool on)
    {
        if (button.getToggleState() != on)
            button.setToggleState (on, juce::dontSendNotification);
    };
    const auto setValue = [] (juce::Slider& slider, double value)
    {
        if (std::abs (slider.getValue() - value) > 1.0e-6)
            slider.setValue (value, juce::dontSendNotification);
    };

    // The chosen one of a set has the accent fill, as in New Tracks and the settings.
    const auto choose = [this, &theme] (juce::TextButton& button, bool on)
    {
        if (button.getToggleState() == on && ! coloursDirty)
            return;

        button.setToggleState (on, juce::dontSendNotification);
        button.setColour (juce::TextButton::buttonColourId, NormaLookAndFeel::colour (on ? theme.accent_fill : theme.surface_base));
        button.setColour (juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour (theme.accent_fill));
        button.setColour (juce::TextButton::textColourOffId, NormaLookAndFeel::colour (theme.text_secondary));
        button.setColour (juce::TextButton::textColourOnId, NormaLookAndFeel::colour (theme.accent_onFill));
    };

    setText (liveToggle, current.monitoring ? "Playing live" : "Not live");
    setOn (liveToggle, current.monitoring);
    badgeArea.setTip (current.badge.tooltip);
    choose (settingsButton, page == Page::settings);

    const auto reason = askBlockReason();

    if (askButton.isEnabled() != reason.isEmpty())
        askButton.setEnabled (reason.isEmpty());

    if (askButton.getTooltip() != reason)
        askButton.setTooltip (reason);

    if (! current.active)
    {
        updateVisibility();
        return;
    }

    //------------------------------------------------------------------ what it should play
    if (! styleEditor.hasKeyboardFocus (true) && styleEditor.getText() != current.state.styleText)
        styleEditor.setText (current.state.styleText, false);

    const auto chips = ui::styleChips (current.state.role);

    for (size_t i = 0; i < chipButtons.size(); ++i)
    {
        const bool shown = static_cast<int> (i) < chips.size();
        chipPrompts[i] = shown ? chips[static_cast<int> (i)].prompt : juce::String();
        setText (chipButtons[i], shown ? chips[static_cast<int> (i)].label : juce::String());
    }

    if (! clipWeightDragging)
        setValue (clipWeightSlider, current.state.clipWeight);

    //------------------------------------------------------------------ what it hears, how it plays, takes
    setText (listenPresetButton, current.presetLabel);
    setOn (followChordsToggle, current.state.followChords);
    updateListenRows();
    updateTakeRows();

    for (auto& row : controlRows)
        if (! row.dragging)
            setValue (row.slider, ui::toPercent (row.control, ui::getValue (current.state, row.control)));

    //------------------------------------------------------------------ all settings
    for (size_t i = 0; i < roleButtons.size(); ++i)
        choose (roleButtons[i], ui::roleHas (current.state.role, static_cast<ui::RoleToggle> (i)));

    for (size_t i = 0; i < wanderButtons.size(); ++i)
        choose (wanderButtons[i], current.wander == static_cast<ui::Wander> (i));

    static constexpr int bars[] { 0, 1, 2, 4 };

    for (size_t i = 0; i < listenFirstButtons.size(); ++i)
        choose (listenFirstButtons[i], current.listenFirstBars == bars[i]);

    const bool classic = current.state.mirrorMode == "classic";
    choose (mirrorModeButtons[0], ! classic);
    choose (mirrorModeButtons[1], classic);

    if (! fineDragging)
        setValue (fineSlider, ui::toPercent (ui::Control::tightness, current.state.fineStyle));

    setOn (tighterToggle, current.state.tighterStyle);
    setOn (linkToggle, current.state.styleLink);

    if (coloursDirty)
    {
        const auto fill = NormaLookAndFeel::colour (laf.daw().ai_fill);
        const auto onFill = NormaLookAndFeel::colour (laf.daw().ai_onFill);
        writeButton.setColour (juce::TextButton::buttonColourId, fill);
        writeButton.setColour (juce::TextButton::buttonOnColourId, fill);
        writeButton.setColour (juce::TextButton::textColourOffId, onFill);
        writeButton.setColour (juce::TextButton::textColourOnId, onFill);
    }

    coloursDirty = false;
    updateVisibility();
}

void KomitesPlayerEditorView::Impl::updateListenRows()
{
    while (listenChecks.size() < current.listenRows.size())
    {
        const int index = listenChecks.size();
        auto* check = listenChecks.add (new juce::ToggleButton());
        check->onClick = [this, index]
        {
            if (index < current.listenRows.size())
                applyListenToggle (current.listenRows[index].trackId);
        };
        listenList.rows.addAndMakeVisible (check);
    }

    for (int i = 0; i < listenChecks.size(); ++i)
    {
        auto& check = *listenChecks[i];
        const bool shown = i < current.listenRows.size();
        check.setVisible (shown);

        if (! shown)
            continue;

        const auto& row = current.listenRows[i];
        const auto tip = "Whether " + current.name + " hears " + row.name;

        if (check.getTooltip() != tip)
        {
            check.setTooltip (tip);
            check.setTitle (row.name);
        }

        if (check.getToggleState() != row.on)
            check.setToggleState (row.on, juce::dontSendNotification);
    }
}

void KomitesPlayerEditorView::Impl::updateTakeRows()
{
    while (takeButtons.size() < current.takeRows.size())
    {
        const int index = takeButtons.size();
        auto* use = takeButtons.add (new TakeRowButton (laf));
        use->onClick = [this, index] { useTake (index); };
        takeList.rows.addAndMakeVisible (use);
        auto* play = takePlayButtons.add (new PlayTakeButton (laf));
        play->setTooltip ("Use this take and play it from its start");
        play->onClick = [this, index] { playTake (index); };
        takeList.rows.addAndMakeVisible (play);
    }

    for (int i = 0; i < takeButtons.size(); ++i)
    {
        const bool shown = i < current.takeRows.size();
        takeButtons[i]->setVisible (shown);
        takePlayButtons[i]->setVisible (shown && current.takeRows[i].tone != ui::Tone::recording);

        if (! shown)
            continue;

        takeButtons[i]->setRow (current.takeRows[i]);
        takeButtons[i]->setTooltip (current.takeRows[i].tone == ui::Tone::recording ? "This take is being recorded"
                                    : current.takeRows[i].inUse                     ? "The song plays this take"
                                                                                    : "Click to use this take in the song");
        takeButtons[i]->setEnabled (current.takeRows[i].tone != ui::Tone::recording);
        takePlayButtons[i]->setTitle ("Play " + current.takeRows[i].title);
    }
}

void KomitesPlayerEditorView::Impl::updateEnabled()
{
    const bool active = current.active;
    const bool hasTakes = current.facts.takeCount > 0;
    const int enabledSignature = (active ? 1 : 0) | (current.frozen ? 2 : 0) | (hasTakes ? 4 : 0);

    // refreshNow runs at 15 Hz: touch the buttons only when one of the inputs changed.
    if (enabledSignature == lastEnabledSignature)
        return;

    lastEnabledSignature = enabledSignature;
    body.setEnabled (active);
    liveToggle.setEnabled (active && ! current.frozen);
    convertButton.setEnabled (active && hasTakes);

    if (! active)
    {
        liveToggle.setTooltip ("This player was removed.");
        convertButton.setTooltip ("This player was removed.");
        return;
    }

    liveToggle.setTooltip (current.frozen ? "Frozen. Unfreeze it to play live"
                                          : "On: it plays along now. Off: it plays the take in use");
    convertButton.setTooltip (hasTakes ? "Write the take in use down as notes on a new track"
                                       : "Let it write a part, or keep a take, first");
}

//==================================================================================================
void KomitesPlayerEditorView::Impl::useTake (int index)
{
    auto* track = findTrack();

    if (track == nullptr || index < 0 || index >= static_cast<int> (current.takeHits.size()))
        return;

    const auto hit = current.takeHits[static_cast<size_t> (index)];

    // The one take that plays already needs no step in Undo.
    if (! (hit.inComp && current.takeRows[index].inUse && ! current.takeRows[index].partOfMix))
        session.getProjectController().selectActiveTake (*track, hit.folderId, hit.takeIndex);

    refreshNow();
    notifyChanged();
}

void KomitesPlayerEditorView::Impl::playTake (int index)
{
    if (session.isRecording() || index < 0 || index >= static_cast<int> (current.takeHits.size()))
        return;

    const auto startBeat = current.takeHits[static_cast<size_t> (index)].startBeat;
    useTake (index);
    session.setPositionBeats (startBeat);

    if (! session.isPlaying())
        session.togglePlay();
}

void KomitesPlayerEditorView::Impl::updateWriteButton()
{
    auto* writer = session.getPartWriter();
    auto* track = findTrack();

    if (writer == nullptr || track == nullptr)
    {
        writeButton.setEnabled (false);
        writeMenuButton.setEnabled (false);
        return;
    }

    const auto status = writer->getStatus (trackIdString());
    const bool frozen = FreezeController::isFrozen (*track);
    writing = status.has_value();
    writePlace = writing ? std::optional (status->place) : PartWriter::currentPlace (session.getEdit());

    const bool canWrite = writePlace.has_value() && ! frozen;
    const auto text = writing ? PartWriter::describe (*status, true)
                              : writePlace.has_value() ? "Write " + PartWriter::phraseFor (*writePlace) : juce::String ("Write a part");
    const auto tip = writing ? juce::String (status->held ? "The part is ready. If you add it, you can't redo what you undid."
                                                          : "Stop writing")
                     : frozen   ? juce::String ("Unfreeze this player first")
                     : canWrite ? "Magenta writes this player's part for " + PartWriter::phraseFor (*writePlace)
                                      + " while you keep working, and adds it as a take (Shift+W)"
                                : juce::String ("Add a section, set a cycle or record something first");

    if (writeButton.getButtonText() != text)
        writeButton.setButtonText (text);

    if (writeButton.getTooltip() != tip)
        writeButton.setTooltip (tip);

    writeButton.setEnabled (writing || canWrite);
    writeMenuButton.setEnabled (canWrite || writing);
}

void KomitesPlayerEditorView::Impl::writeHere()
{
    updateWriteButton();

    if (! writePlace.has_value())
        return;

    if (writing)
    {
        auto* writer = session.getPartWriter();
        const auto status = writer != nullptr ? writer->getStatus (trackIdString(), *writePlace) : std::nullopt;

        if (status.has_value() && status->held)
            writer->land (trackIdString(), *writePlace);
        else if (status.has_value())
            writer->cancel (trackIdString(), writePlace);

        refreshNow();
        return;
    }

    writeAt (*writePlace);
}

void KomitesPlayerEditorView::Impl::writeAt (const PartWriter::Place& place)
{
    auto* writer = session.getPartWriter();
    auto* track = findTrack();

    if (writer == nullptr || track == nullptr)
        return;

    // The style field may still hold words that were not committed.
    if (styleEditor.hasKeyboardFocus (true))
        applyStyleText (styleEditor.getText().trim());

    juce::String error;

    if (! writer->write (*track, place, error) && view.onNotice != nullptr)
        view.onNotice (error);

    refreshNow();
}

void KomitesPlayerEditorView::Impl::showWriteMenu()
{
    auto* writer = session.getPartWriter();

    if (writer == nullptr)
        return;

    const auto places = PartWriter::placesFor (session.getEdit());
    juce::PopupMenu menu;
    menu.addSectionHeader ("Write its part for");

    for (int i = 0; i < (int) places.size(); ++i)
    {
        const auto& place = places[(std::size_t) i];

        if (i > 0 && place.markerId == 0 && places[(std::size_t) (i - 1)].markerId != 0)
            menu.addSeparator();

        const bool busy = writer->getStatus (trackIdString(), place).has_value();
        menu.addItem (i + 1, place.name, ! busy, busy);
    }

    juce::Component::SafePointer<KomitesPlayerEditorView> safeView (&view);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&writeMenuButton),
                        [safeView, this, places] (int result)
                        {
                            if (safeView != nullptr && result > 0 && result <= (int) places.size())
                                writeAt (places[(std::size_t) (result - 1)]);
                        });
}

juce::String KomitesPlayerEditorView::Impl::convertErrorText (const juce::String& error)
{
    if (error == "no_takes")
        return "Keep a take first.";

    if (error == "not_a_player")
        return "This track is not a Magenta player.";

    if (error == "not_ready")
        return "Open a song first.";

    if (error.isNotEmpty() && ! error.containsChar ('_') && ! error.startsWith ("This player"))
        return "The take could not be turned into notes: " + error;

    return error.startsWith ("This player") ? error : juce::String ("The take could not be turned into notes.");
}

te::WaveAudioClip* KomitesPlayerEditorView::Impl::selectedTakeClip (int& takeNumber) const
{
    takeNumber = 0;

    auto* track = findTrack();

    if (track == nullptr)
        return nullptr;

    auto& project = session.getProjectController();

    for (const auto& hit : current.takeHits)
    {
        if (! hit.inComp || hit.takeIndex < 0)
            continue;

        takeNumber = hit.number;

        if (const auto folder = project.getTakeFolder (*track, hit.folderId))
        {
            if (hit.takeIndex < static_cast<int> (folder->takes.size()))
            {
                const auto& file = folder->takes[static_cast<std::size_t> (hit.takeIndex)].audioFile;

                for (auto* candidate : track->getClips())
                    if (auto* wave = dynamic_cast<te::WaveAudioClip*> (candidate))
                        if (wave->getOriginalFile() == file)
                            return wave;
            }
        }

        return nullptr;
    }

    // Nothing comped: the default is the newest take.
    if (! current.takeHits.empty())
        takeNumber = current.takeHits.front().number;

    return nullptr;
}

int KomitesPlayerEditorView::Impl::countMidiNotes (const juce::String& midiTrackId) const
{
    int notes = 0;

    auto* midiTrack = dynamic_cast<te::AudioTrack*> (
        te::findTrackForID (session.getEdit(), te::EditItemID::fromString (midiTrackId)));

    if (midiTrack != nullptr)
        for (auto* clip : midiTrack->getClips())
            if (auto* midi = dynamic_cast<te::MidiClip*> (clip))
                notes += midi->getSequence().getNotes().size();

    return notes;
}

void KomitesPlayerEditorView::Impl::convertToMidiNow (juce::String* errorOut)
{
    juce::String error;

    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr || ! current.active)
    {
        error = "This player was removed.";

        if (errorOut != nullptr)
            *errorOut = error;

        return;
    }

    int takeNumber = 0;
    auto* clip = selectedTakeClip (takeNumber);
    juce::String midiTrackId;

    if (! controller->takeToMidi (*track, clip, error, &midiTrackId))
    {
        if (errorOut != nullptr)
            *errorOut = error.isNotEmpty() ? error : "The take could not be turned into notes.";

        return;
    }

    const auto count = countMidiNotes (midiTrackId);
    const auto notice = "Made " + current.name + " notes from take " + juce::String (takeNumber > 0 ? takeNumber : 1)
                        + ": " + juce::String (count) + (count == 1 ? " note" : " notes");

    refreshNow();
    notifyChanged();

    if (view.onNotice != nullptr)
        view.onNotice (notice);

    if (errorOut != nullptr)
        errorOut->clear();
}

//==================================================================================================
void KomitesPlayerEditorView::Impl::setPage (Page next)
{
    if (page == next)
        return;

    page = next;
    refreshNow();
    viewport.setViewPosition (0, 0);
}

void KomitesPlayerEditorView::Impl::updateVisibility()
{
    const bool player = current.active && page == Page::player;
    const bool settings = current.active && page == Page::settings;
    const bool hasClip = current.state.styleClip.isNotEmpty();
    const auto show = [] (bool shown, std::initializer_list<juce::Component*> components)
    {
        for (auto* component : components)
            component->setVisible (shown);
    };

    show (player, { &styleEditor, &clipDrop, &listenPresetButton, &listenList.port, &followChordsToggle, &takeList.port,
                    &writeButton, &writeMenuButton, &convertButton });
    show (player && hasClip, { &removeClipButton, &clipWeightSlider });

    for (size_t i = 0; i < chipButtons.size(); ++i)
        chipButtons[i].setVisible (player && chipPrompts[i].isNotEmpty());

    for (auto& row : controlRows)
    {
        const bool first = row.control == ui::Control::follow || row.control == ui::Control::variation
                           || row.control == ui::Control::interact;
        row.slider.setVisible (first ? player
                                     : settings && (row.control != ui::Control::tightness || current.state.tighterStyle));
    }

    const auto showAll = [&show] (bool shown, auto& buttons)
    {
        for (auto& button : buttons)
            show (shown, { &button });
    };

    showAll (settings, roleButtons);
    showAll (settings, nudgeMinus);
    showAll (settings, nudgePlus);
    showAll (settings, wanderButtons);
    showAll (settings, mirrorModeButtons);
    showAll (settings, listenFirstButtons);
    show (settings, { &freshButton, &tighterToggle, &timingMinus, &timingPlus, &resetFeelButton });

    // These do nothing until the style is held tighter.
    show (settings && current.state.tighterStyle, { &linkToggle, &cutoffMinus, &cutoffPlus });
    show (settings && current.state.tighterStyle && ! current.state.styleLink, { &fineSlider });
}

//==================================================================================================
// Layout
//==================================================================================================
void KomitesPlayerEditorView::Impl::layoutHeader()
{
    const int height = px (norma::core::size::controlSm);
    const int gap = px (norma::core::space::s8);
    const int pad = px (norma::core::space::s12);

    headerBounds = view.getLocalBounds().removeFromTop (KomitesPlayerEditorView::headerHeight());
    auto area = headerBounds.withTrimmedLeft (juce::jmax (pad, leftInset + gap)).withTrimmedRight (pad);
    const auto place = [&area, height, gap] (juce::Component& component, int width)
    {
        component.setBounds (area.removeFromRight (width).withSizeKeepingCentre (width, height));
        area.removeFromRight (gap);
    };

    // From the right. In a narrow dock the offer for Auris leaves first, then the other version: Auris
    // can always be asked in the ask line, and the versions are also under All settings.
    const int settingsWidth = laf.fittedWidth (settingsButton);
    const int liveWidth = laf.fittedWidth (liveToggle);
    const int versionWidth = laf.fittedWidth (versionButton);
    const int askWidth = laf.fittedWidth (askButton);
    int room = area.getWidth() - settingsWidth - gap - liveWidth - gap;
    const bool showVersion = room >= versionWidth;
    room -= showVersion ? versionWidth + gap : 0;
    const bool showAsk = showVersion && room >= askWidth;

    settingsButton.setVisible (current.active);
    versionButton.setVisible (current.active && showVersion);
    askButton.setVisible (current.active && showAsk);
    liveToggle.setVisible (current.active);

    place (settingsButton, settingsWidth);

    if (showVersion)
        place (versionButton, versionWidth);

    if (showAsk)
        place (askButton, askWidth);

    place (liveToggle, liveWidth);

    const int badgeWidth = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (labelFont, current.badgeFull)))
                           + 2 * px (norma::core::space::s8);
    badgeBounds = badgeWidth <= area.getWidth()
                      ? area.removeFromLeft (badgeWidth).withSizeKeepingCentre (badgeWidth, px (norma::core::size::iconLg))
                      : juce::Rectangle<int>();
    badgeArea.setBounds (badgeBounds);
}

/** Four cards side by side, or two by two in a narrow dock, each at least as high as its content. */
int KomitesPlayerEditorView::Impl::placeCards (const std::array<int, 4>& needs, int width)
{
    const int pad = px (norma::core::space::s12);
    const int gap = px (norma::core::space::s12);
    const int room = viewport.getHeight() - 2 * pad;

    if (width >= px (kFourCardsWidth))
    {
        static constexpr std::array<int, 4> playerShares { 28, 21, 24, 27 };
        static constexpr std::array<int, 4> settingsShares { 25, 25, 25, 25 };
        const auto& shares = page == Page::player ? playerShares : settingsShares;
        const int height = juce::jmax (room, *std::max_element (needs.begin(), needs.end()));
        const int inner = width - 2 * pad - 3 * gap;
        int x = pad;

        for (size_t i = 0; i < cards.size(); ++i)
        {
            const int cardWidth = i + 1 == cards.size() ? width - pad - x : inner * shares[i] / 100;
            cards[i] = { x, pad, cardWidth, height };
            x += cardWidth + gap;
        }

        return height + 2 * pad;
    }

    const int cardWidth = juce::jmax (1, (width - 2 * pad - gap) / 2);
    int y = pad;

    for (size_t row = 0; row < 2; ++row)
    {
        const int height = juce::jmax ((room - gap) / 2, needs[2 * row], needs[2 * row + 1]);
        cards[2 * row] = { pad, y, cardWidth, height };
        cards[2 * row + 1] = { pad + cardWidth + gap, y, cardWidth, height };
        y += height + gap;
    }

    return y - gap + pad;
}

void KomitesPlayerEditorView::Impl::layoutBody()
{
    ++counters.layoutBodyCalls;
    const int width = viewport.getWidth();

    if (! current.active || width <= 0)
    {
        for (auto& lines : captions)
            lines.clear();

        body.setSize (juce::jmax (0, width), viewport.getHeight());
        return;
    }

    // First to learn how high the contents are, then in cards of that height.
    std::array<int, 4> needs {};
    int height = 0;

    for (int pass = 0; pass < 2; ++pass)
    {
        height = placeCards (needs, width);
        needs = page == Page::settings ? layoutSettings() : layoutPlayer();
    }

    body.setSize (width, juce::jmax (height, viewport.getHeight()));
}

/** Clears a card's words, writes its title and returns the room under it. */
juce::Rectangle<int> KomitesPlayerEditorView::Impl::startCard (size_t card, const juce::String& title)
{
    captions[card].clear();
    auto area = cards[card].reduced (px (norma::core::space::s16), px (norma::core::space::s12));
    addCaption (card, area.removeFromTop (px (norma::core::size::controlSm)), title, Caption::Ink::primary,
                juce::Justification::centredLeft, norma::core::text::heading);
    area.removeFromTop (px (norma::core::space::s8));
    return area;
}

void KomitesPlayerEditorView::Impl::addCaption (size_t card, juce::Rectangle<int> bounds, const juce::String& text,
                                                Caption::Ink ink, juce::Justification at, norma::core::TextRole role,
                                                int lines)
{
    captions[card].push_back ({ bounds, text, role, ink, at, lines });
}

ControlRow& KomitesPlayerEditorView::Impl::rowOf (ui::Control control)
{
    return controlRows[static_cast<size_t> (control)];
}

/** Places a slider so that its line, not its thumb's room, is as wide as the area. */
void KomitesPlayerEditorView::Impl::placeSlider (juce::Slider& slider, juce::Rectangle<int> area)
{
    slider.setBounds (area); // the thumb's room depends on the height
    slider.setBounds (area.expanded (laf.getSliderThumbRadius (slider) - px (norma::core::space::s4), 0));
}

/** A slider under its name and value. The first page also names both ends. Returns the next free y. */
int KomitesPlayerEditorView::Impl::layoutControl (size_t card, ui::Control control, juce::Rectangle<int> column, int y,
                                                  bool onFirstPage, const juce::String& nameInstead)
{
    const auto& spec = ui::specFor (control);
    const auto role = onFirstPage ? norma::core::text::strong : norma::core::text::label;
    const int lineHeight = px (role.lineHeight);
    const int labelHeight = px (norma::core::text::label.lineHeight);
    auto line = juce::Rectangle<int> (column.getX(), y, column.getWidth(), lineHeight);
    const auto value = line.removeFromRight (px (norma::core::space::s48 * 1.5f));

    addCaption (card, line, nameInstead.isNotEmpty() ? nameInstead : spec.label,
                onFirstPage ? Caption::Ink::primary : Caption::Ink::secondary, juce::Justification::centredLeft, role);
    addCaption (card, value, ui::formatValue (control, ui::getValue (current.state, control)), Caption::Ink::primary,
                juce::Justification::centredRight);
    y += lineHeight;

    placeSlider (rowOf (control).slider, { column.getX(), y, column.getWidth(), px (norma::core::size::controlSm) });
    y += px (norma::core::size::controlSm);

    if (onFirstPage)
    {
        const auto ends = juce::Rectangle<int> (column.getX(), y, column.getWidth(), labelHeight);
        addCaption (card, ends.withWidth (ends.getWidth() / 2), spec.lowEnd);
        addCaption (card, ends.withTrimmedLeft (ends.getWidth() / 2), spec.highEnd, Caption::Ink::secondary,
                    juce::Justification::centredRight);
        return y + labelHeight + px (norma::core::space::s12);
    }

    return y + px (norma::core::space::s6);
}

/** A name, then minus, value, plus at the right. Returns the next free y. */
int KomitesPlayerEditorView::Impl::layoutStepper (size_t card, juce::Button& minus, juce::Button& plus,
                                                  const juce::String& name, const juce::String& value,
                                                  juce::Rectangle<int> column, int y)
{
    const int side = px (norma::core::size::controlSm);
    auto line = juce::Rectangle<int> (column.getX(), y, column.getWidth(), side);
    plus.setBounds (line.removeFromRight (side));
    addCaption (card, line.removeFromRight (px (norma::core::space::s48)), value, Caption::Ink::primary,
                juce::Justification::centred);
    minus.setBounds (line.removeFromRight (side));
    addCaption (card, line, name);

    const auto nameButton = [] (juce::Button& button, const juce::String& title)
    {
        button.setTitle (title);

        if (auto* tip = dynamic_cast<juce::SettableTooltipClient*> (&button))
            tip->setTooltip (title);
    };
    const bool timing = &minus == &timingMinus;
    nameButton (minus, timing ? juce::String ("Play earlier") : name + ", less");
    nameButton (plus, timing ? juce::String ("Play later") : name + ", more");
    return y + side + px (norma::core::space::s4);
}

template <size_t count>
void KomitesPlayerEditorView::Impl::layoutSegments (std::array<juce::TextButton, count>& buttons,
                                                    juce::Rectangle<int> row)
{
    const int width = row.getWidth() / static_cast<int> (count);

    for (size_t i = 0; i < count; ++i)
    {
        const bool last = i + 1 == count;
        buttons[i].setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                                      | (last ? 0 : juce::Button::ConnectedOnRight));
        buttons[i].setBounds (last ? row : row.removeFromLeft (width));
    }
}

//==================================================================================================
std::array<int, 4> KomitesPlayerEditorView::Impl::layoutPlayer()
{
    return { layoutPlays(), layoutListens(), layoutFeel(), layoutTakes() };
}

int KomitesPlayerEditorView::Impl::layoutPlays()
{
    const auto area = startCard (0, "What " + current.name + " should play");
    const int x = area.getX(), width = area.getWidth();
    const int small = px (norma::core::size::controlSm), large = px (norma::core::size::controlLg);
    const int gap = px (norma::core::space::s8);
    int y = area.getY();

    styleEditor.setBounds (x, y, width, large);
    y += large + gap;

    // Each chip is as wide as its words, on as many lines as they take.
    const int chipGap = px (norma::core::space::s6);
    int chipX = x;

    for (size_t i = 0; i < chipButtons.size(); ++i)
    {
        if (chipPrompts[i].isEmpty())
            continue;

        const int chipWidth = juce::jmin (width, laf.fittedWidth (chipButtons[i]));

        if (chipX > x && chipX + chipWidth > x + width)
        {
            chipX = x;
            y += small + chipGap;
        }

        chipButtons[i].setBounds (chipX, y, chipWidth, small);
        chipX += chipWidth + chipGap;
    }

    y += small + gap;

    const bool hasClip = current.state.styleClip.isNotEmpty();
    const auto well = juce::Rectangle<int> (x, y, width, large);
    clipDrop.setBounds (well);
    rebuildDropDashedPath (well.withZeroOrigin());
    removeClipButton.setBounds (well.withTrimmedLeft (width - large).withSizeKeepingCentre (small, small));
    y += large + gap;

    if (hasClip)
    {
        // At the card's bottom, under everything it weighs.
        const auto line = juce::Rectangle<int> (x, juce::jmax (y, area.getBottom() - small), width, small);
        const auto widthOf = [this] (const char* words)
        {
            return static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (labelFont, words))) + px (norma::core::space::s8);
        };
        auto middle = line;
        addCaption (0, middle.removeFromLeft (widthOf ("Your words")), "Your words");
        addCaption (0, middle.removeFromRight (widthOf ("This recording")), "This recording", Caption::Ink::secondary,
                    juce::Justification::centredRight);
        placeSlider (clipWeightSlider, middle);
        y += small + gap;
    }

    return y - gap + px (norma::core::space::s12) - cards[0].getY();
}

int KomitesPlayerEditorView::Impl::layoutListens()
{
    const auto area = startCard (1, "What it hears");
    const int small = px (norma::core::size::controlSm);
    const int rowHeight = px (norma::core::size::controlMd);
    const int gap = px (norma::core::space::s8);
    const int rule = px (norma::core::border::width);
    const int noteHeight = current.listenCapNote.isEmpty() ? 0 : px (norma::core::text::label.lineHeight) + gap;
    const int numRows = current.listenRows.size();

    // The choice of what to hear stands in the title's line.
    auto titleLine = captions[1].front().bounds;
    const int titleWidth = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (
        laf.makeFont (norma::core::text::heading), captions[1].front().text))) + gap;
    const int presetWidth = juce::jmin (titleLine.getWidth() - titleWidth, laf.fittedWidth (listenPresetButton));
    listenPresetButton.setBounds (titleLine.removeFromRight (presetWidth));
    captions[1].front().bounds = titleLine;

    auto below = area;
    followChordsToggle.setBounds (below.removeFromBottom (small));
    below.removeFromBottom (gap);
    listenRuleBounds = below.removeFromBottom (rule);
    below.removeFromBottom (gap);

    if (noteHeight > 0)
    {
        addCaption (1, below.removeFromBottom (px (norma::core::text::label.lineHeight)), current.listenCapNote,
                    Caption::Ink::tertiary);
        below.removeFromBottom (gap);
    }

    const int listWidth = listenList.place (below, numRows * rowHeight);
    const int meterWidth = juce::jmin (px (norma::core::space::s48 * 2.0f), listWidth / 3);
    const int nameX = px (norma::core::space::s4 + norma::core::size::iconMd + norma::core::space::s8);
    listenNameBounds.clear();
    listenMeterBounds.clear();

    for (int i = 0; i < numRows; ++i)
    {
        const auto row = juce::Rectangle<int> (0, i * rowHeight, listWidth, rowHeight);

        if (i < listenChecks.size())
            listenChecks[i]->setBounds (row.withTrimmedRight (meterWidth + gap));

        listenNameBounds.push_back (row.withTrimmedLeft (nameX).withTrimmedRight (meterWidth + gap));
        listenMeterBounds.push_back (row.withTrimmedLeft (listWidth - meterWidth)
                                         .withSizeKeepingCentre (meterWidth, px (norma::core::space::s4)));
    }

    if (numRows == 0)
        addCaption (1, below.withHeight (px (norma::core::text::label.lineHeight) * 2),
                    "Nothing to hear yet. Other tracks show up here.", Caption::Ink::tertiary,
                    juce::Justification::topLeft, norma::core::text::label, 2);

    return below.getY() + juce::jlimit (2, 4, numRows) * rowHeight + noteHeight + 2 * gap + rule + small
           + px (norma::core::space::s12) - cards[1].getY();
}

int KomitesPlayerEditorView::Impl::layoutFeel()
{
    const auto area = startCard (2, "How it plays");
    int y = area.getY();

    for (auto control : { ui::Control::follow, ui::Control::variation, ui::Control::interact })
        y = layoutControl (2, control, area, y, true);

    return y - cards[2].getY();
}

int KomitesPlayerEditorView::Impl::layoutTakes()
{
    const auto area = startCard (3, "Takes");
    const int gap = px (norma::core::space::s8);
    const int rowHeight = px (norma::core::size::controlLg);
    const int rowStep = rowHeight + px (norma::core::space::s4);
    const int numTakes = current.takeRows.size();

    auto below = area;
    const auto convertLine = below.removeFromBottom (px (norma::core::size::controlSm));
    convertButton.setBounds (convertLine.withSizeKeepingCentre (
        juce::jmin (convertLine.getWidth(), laf.fittedWidth (convertButton)), convertLine.getHeight()));
    below.removeFromBottom (gap);

    auto writeLine = below.removeFromBottom (px (norma::core::size::controlLg));
    below.removeFromBottom (gap);
    const auto longText = "Another place " + glyphChevronDown();
    writeMenuButton.setButtonText (longText);
    const int longWidth = laf.fittedWidth (writeMenuButton);
    const bool isLong = writeLine.getWidth() - longWidth - gap >= px (norma::core::space::s48 * 3.0f);

    if (! isLong)
        writeMenuButton.setButtonText (glyphChevronDown());

    writeMenuButton.setBounds (writeLine.removeFromRight (isLong ? longWidth : writeLine.getHeight()));
    writeLine.removeFromRight (gap);
    writeButton.setBounds (writeLine);

    const int listWidth = takeList.place (below, juce::jmax (0, numTakes * rowStep - (rowStep - rowHeight)));

    for (int i = 0; i < numTakes && i < takeButtons.size(); ++i)
    {
        takeButtons[i]->setBounds (0, i * rowStep, listWidth, rowHeight);
        takePlayButtons[i]->setBounds (0, i * rowStep, rowHeight, rowHeight);
    }

    if (numTakes == 0)
        addCaption (3, below.withHeight (juce::jmin (below.getHeight(), px (norma::core::text::label.lineHeight) * 3)),
                    "No takes yet. Let it write a part, or turn on Playing live and record what it plays.",
                    Caption::Ink::secondary, juce::Justification::topLeft, norma::core::text::label, 3);

    return below.getY() + juce::jlimit (2, 3, numTakes) * rowStep + gap + px (norma::core::size::controlLg) + gap
           + px (norma::core::size::controlSm) + px (norma::core::space::s12) - cards[3].getY();
}

//==================================================================================================
std::array<int, 4> KomitesPlayerEditorView::Impl::layoutSettings()
{
    const int small = px (norma::core::size::controlSm);
    const int labelHeight = px (norma::core::text::label.lineHeight);
    const int gap = px (norma::core::space::s8);
    const int gapSmall = px (norma::core::space::s4);
    const auto& state = current.state;
    std::array<int, 4> needs {};

    const auto heading = [&] (size_t card, juce::Rectangle<int> area, int y, const juce::String& text)
    {
        addCaption (card, { area.getX(), y, area.getWidth(), labelHeight }, text);
        return y + labelHeight + gapSmall;
    };
    const auto needOf = [&] (size_t card, int y) { return y + px (norma::core::space::s12) - cards[card].getY(); };

    {
        const auto area = startCard (0, "Which part " + current.name + " plays");
        int y = area.getY();
        layoutSegments (roleButtons, area.withY (y).withHeight (small));
        y = heading (0, area, y + small + gap, "Another version of the same description");

        static const std::array<const char*, 3> steps { "Big change", "Medium change", "Small change" };

        for (size_t i = 0; i < steps.size(); ++i)
            y = layoutStepper (0, nudgeMinus[i], nudgePlus[i], steps[i], juce::String (state.nudge[i]), area, y);

        y = heading (0, area, y + gapSmall, "Keeps changing by itself");
        layoutSegments (wanderButtons, area.withY (y).withHeight (small));
        y += small + gap;
        freshButton.setBounds (area.getX(), y, laf.fittedWidth (freshButton), small);
        needs[0] = needOf (0, y + small);
    }

    {
        const auto area = startCard (1, "How it reads the description");
        int y = layoutControl (1, ui::Control::style, area, area.getY(), false);
        y = layoutControl (1, ui::Control::styleDetail, area, y, false);
        tighterToggle.setBounds (area.withY (y).withHeight (small));
        y += small + gapSmall;

        if (state.tighterStyle)
            y = layoutControl (1, ui::Control::tightness, area, y, false, state.styleLink ? juce::String() : "Rough style");

        if (state.tighterStyle && ! state.styleLink)
        {
            auto line = juce::Rectangle<int> (area.getX(), y, area.getWidth(), labelHeight);
            addCaption (1, line, "Fine style");
            addCaption (1, line, ui::formatValue (ui::Control::tightness, state.fineStyle), Caption::Ink::primary,
                        juce::Justification::centredRight);
            placeSlider (fineSlider, area.withY (y + labelHeight).withHeight (small));
            y += labelHeight + small + px (norma::core::space::s6);
        }

        if (state.tighterStyle)
        {
            linkToggle.setBounds (area.withY (y).withHeight (small));
            y = layoutStepper (1, cutoffMinus, cutoffPlus, "Fine starts at", juce::String (state.cutoff), area, y + small + gapSmall);
        }

        needs[1] = needOf (1, y - gapSmall);
    }

    {
        const auto area = startCard (2, "How it plays with the band");
        int y = layoutControl (2, ui::Control::mirror, area, area.getY(), false);
        auto line = area.withY (y).withHeight (small);
        addCaption (2, line.removeFromLeft (line.getWidth() / 2), "How it matches");
        layoutSegments (mirrorModeButtons, line);
        y += small + gap;

        for (auto control : { ui::Control::roleStrength, ui::Control::range, ui::Control::memory })
            y = layoutControl (2, control, area, y, false);

        needs[2] = needOf (2, y);
    }

    {
        const auto area = startCard (3, "When it plays");
        int y = heading (3, area, area.getY(), "Listens first, before it starts");
        layoutSegments (listenFirstButtons, area.withY (y).withHeight (small));
        y = layoutStepper (3, timingMinus, timingPlus, "Play earlier or later", juce::String (state.timingOffsetMs) + " ms",
                           area, y + small + gap);
        y += gapSmall;

        for (const auto& text : { current.headroom, current.footnote })
        {
            if (text.isEmpty())
                continue;

            addCaption (3, { area.getX(), y, area.getWidth(), 2 * labelHeight }, text, Caption::Ink::tertiary,
                        juce::Justification::topLeft, norma::core::text::label, 2);
            y += 2 * labelHeight + gapSmall;
        }

        const int resetY = juce::jmax (y + gapSmall, area.getBottom() - small);
        resetFeelButton.setBounds (area.getX(), resetY, laf.fittedWidth (resetFeelButton), small);
        needs[3] = needOf (3, y + gapSmall + small);
    }

    return needs;
}

//==================================================================================================
// Paint
//==================================================================================================
void KomitesPlayerEditorView::Impl::rebuildFonts()
{
    labelFont = laf.makeFont (norma::core::text::label);
}

void KomitesPlayerEditorView::Impl::rebuildDropDashedPath (juce::Rectangle<int> area)
{
    if (area == dropDashedPathBounds)
        return;

    juce::Path outline;
    outline.addRoundedRectangle (area.toFloat().reduced (norma::core::border::width * 0.5f), norma::core::radius::sm);
    dropDashedPath.clear();
    const float dashes[] { norma::core::space::s4, norma::core::space::s4 };
    juce::PathStrokeType (norma::core::border::width).createDashedStroke (dropDashedPath, outline, dashes, 2);
    dropDashedPathBounds = area;
    ++counters.dropPathBuilds;
}

void KomitesPlayerEditorView::Impl::paintHeader (juce::Graphics& g)
{
    ++counters.headerPaints;
    const auto& theme = laf.theme();
    g.fillAll (NormaLookAndFeel::colour (theme.surface_chrome));
    g.setColour (NormaLookAndFeel::colour (theme.line_divider));
    g.fillRect (headerBounds.withTrimmedTop (headerBounds.getHeight() - px (norma::core::border::width)));
    g.setFont (labelFont);

    if (! current.active)
    {
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText ("This player was removed.",
                    headerBounds.withTrimmedLeft (juce::jmax (0, leftInset) + px (norma::core::space::s16)),
                    juce::Justification::centredLeft, true);
        return;
    }

    if (badgeBounds.isEmpty())
        return;

    const auto tone = toneColour (current.badge.tone, theme, laf.daw());
    const auto area = badgeBounds.toFloat();
    g.setColour (tone.withAlpha (0.14f));
    g.fillRoundedRectangle (area, norma::core::radius::sm);
    g.setColour (tone);
    g.drawText (current.badgeFull, badgeBounds, juce::Justification::centred, false);
}

void KomitesPlayerEditorView::Impl::paintBody (juce::Graphics& g)
{
    ++counters.bodyPaints;
    const auto& theme = laf.theme();
    g.fillAll (NormaLookAndFeel::colour (laf.daw().pane_dock));

    if (! current.active)
    {
        g.setFont (laf.makeFont (norma::core::text::body));
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText ("This player was removed.", body.getLocalBounds().reduced (px (norma::core::space::s16)),
                    juce::Justification::topLeft, true);
        return;
    }

    // A meter repaints one card only: skip the others (U4-13).
    for (size_t i = 0; i < cards.size(); ++i)
        if (g.getClipBounds().intersects (cards[i]))
            paintCard (g, i);
}

void KomitesPlayerEditorView::Impl::paintCard (juce::Graphics& g, size_t card)
{
    const auto& theme = laf.theme();
    const auto area = cards[card].toFloat().reduced (norma::core::border::width * 0.5f);
    g.setColour (NormaLookAndFeel::colour (theme.surface_base));
    g.fillRoundedRectangle (area, norma::core::radius::md);
    g.setColour (NormaLookAndFeel::colour (theme.line_divider));
    g.drawRoundedRectangle (area, norma::core::radius::md, norma::core::border::width);

    for (const auto& caption : captions[card])
    {
        g.setFont (laf.makeFont (caption.role));
        g.setColour (NormaLookAndFeel::colour (caption.ink == Caption::Ink::primary     ? theme.text_primary
                                               : caption.ink == Caption::Ink::secondary ? theme.text_secondary
                                                                                        : theme.text_tertiary));

        if (caption.lines > 1)
            g.drawFittedText (caption.text, caption.bounds, caption.at, caption.lines, 1.0f);
        else
            g.drawText (caption.text, caption.bounds, caption.at, true);
    }

    if (page != Page::player)
        return;

    int* const paints[] { &counters.playsPaints, &counters.listensPaints, &counters.feelPaints, &counters.takesPaints };
    ++*paints[card];

    if (card == 1)
    {
        g.setColour (NormaLookAndFeel::colour (theme.line_divider));
        g.fillRect (listenRuleBounds);
    }
}

void KomitesPlayerEditorView::Impl::paintDropWell (juce::Graphics& g, juce::Rectangle<int> area, bool over)
{
    const auto& theme = laf.theme();
    const bool hasClip = current.state.styleClip.isNotEmpty();
    g.setColour (NormaLookAndFeel::colour (over ? theme.surface_raised : theme.surface_sunken));
    g.fillRoundedRectangle (area.toFloat(), norma::core::radius::sm);
    g.setColour (NormaLookAndFeel::colour (theme.line_edge));
    g.fillPath (dropDashedPath);

    if (clipDrop.hasKeyboardFocus (true))
    {
        g.setColour (NormaLookAndFeel::colour (theme.line_ring));
        g.drawRoundedRectangle (area.toFloat().reduced (norma::core::focus::width * 0.5f), norma::core::radius::sm,
                                norma::core::focus::width);
    }

    auto line = area.withTrimmedLeft (px (norma::core::space::s8));
    const auto icon = line.removeFromLeft (px (norma::core::size::iconMd)).toFloat()
                          .withSizeKeepingCentre (norma::core::size::iconMd, norma::core::size::iconMd);
    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.strokePath (makeKantusIconPath (KantusIcon::audioWaveform, icon), juce::PathStrokeType (norma::core::border::width));
    line.removeFromLeft (px (norma::core::space::s8));

    if (hasClip)
        line.removeFromRight (px (norma::core::size::controlLg));

    g.setFont (labelFont);
    g.setColour (NormaLookAndFeel::colour (hasClip ? theme.text_primary : theme.text_secondary));
    g.drawText (hasClip ? middleTruncate (labelFont, juce::File::createFileWithoutCheckingPath (current.state.styleClip).getFileName(),
                                          line.getWidth())
                        : juce::String ("Drop a recording to sound like it"),
                line, juce::Justification::centredLeft, true);
}

void KomitesPlayerEditorView::Impl::paintListenRows (juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const float dot = norma::core::space::s8;

    for (size_t i = 0; i < listenNameBounds.size() && i < static_cast<size_t> (current.listenRows.size()); ++i)
    {
        const auto& row = current.listenRows[static_cast<int> (i)];
        auto name = listenNameBounds[i];
        const auto dotArea = name.removeFromLeft (px (dot)).toFloat().withSizeKeepingCentre (dot, dot);
        name.removeFromLeft (px (norma::core::space::s8));

        g.setColour (NormaLookAndFeel::colour (current.listenColours[static_cast<int> (i)]));
        g.fillEllipse (dotArea);
        g.setFont (labelFont);
        g.setColour (NormaLookAndFeel::colour (row.on ? theme.text_primary : theme.text_secondary));
        const int nameWidth = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (labelFont, row.name))) + 1;
        g.drawText (row.name, name.removeFromLeft (juce::jmin (nameWidth, name.getWidth())), juce::Justification::centredLeft, true);

        if (row.note.isNotEmpty())
        {
            name.removeFromLeft (px (norma::core::space::s8));
            g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
            g.drawText (row.note, name, juce::Justification::centredLeft, true);
        }

        const auto meter = listenMeterBounds[i].toFloat();
        g.setColour (NormaLookAndFeel::colour (theme.surface_sunken));
        g.fillRoundedRectangle (meter, norma::core::radius::xs);
        const float peak = juce::jlimit (0.0f, 1.0f, current.listenPeaks[static_cast<int> (i)]);

        if (peak > 0.0f)
        {
            g.setColour (NormaLookAndFeel::colour (laf.daw().track_audio));
            g.fillRoundedRectangle (meter.withWidth (juce::jmax (1.0f, meter.getWidth() * peak)), norma::core::radius::xs);
        }
    }
}

//==================================================================================================
KomitesPlayerEditorView::KomitesPlayerEditorView (AudioSession& session, te::AudioTrack& track,
                                                  NormaLookAndFeel& laf)
    : impl (std::make_unique<Impl> (*this, session, laf)), trackId (track.itemID)
{
    impl->trackId = trackId;
    setOpaque (true);
    setLookAndFeel (&laf);
    impl->refreshNow();
    startTimerHz (15);
}

KomitesPlayerEditorView::~KomitesPlayerEditorView()
{
    stopTimer();
    setLookAndFeel (nullptr);
    impl.reset();
}

void KomitesPlayerEditorView::paint (juce::Graphics& g)
{
    impl->paintHeader (g);
}

void KomitesPlayerEditorView::resized()
{
    impl->layoutHeader();
    impl->viewport.setBounds (getLocalBounds().withTrimmedTop (headerHeight()));
    impl->layoutBody();
    impl->body.repaint();
}

int KomitesPlayerEditorView::headerHeight() noexcept
{
    return px (norma::core::space::s32 + norma::core::space::s2);
}

void KomitesPlayerEditorView::setEmbeddedLeftInset (int insetPx)
{
    if (impl->leftInset == insetPx)
        return;

    impl->leftInset = insetPx;
    impl->layoutHeader();
    repaint (impl->headerBounds);
}

void KomitesPlayerEditorView::setAllSettingsOpen (bool open)
{
    impl->setPage (open ? Impl::Page::settings : Impl::Page::player);
}

bool KomitesPlayerEditorView::isAllSettingsOpen() const
{
    return impl->page == Impl::Page::settings;
}

void KomitesPlayerEditorView::lookAndFeelChanged()
{
    if (impl == nullptr)
        return;

    impl->coloursDirty = true;
    impl->rebuildFonts();
    repaint();
    resized();
    impl->refreshNow();
}

void KomitesPlayerEditorView::visibilityChanged()
{
    if (impl != nullptr && isVisible())
        impl->refreshNow (true);
}

void KomitesPlayerEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    impl->refreshNow (true);
}

juce::String KomitesPlayerEditorView::getHeaderStateTextForTesting() const
{
    return impl->current.active ? impl->current.badgeFull
                                : juce::String ("This player was removed.");
}

juce::String KomitesPlayerEditorView::getHeadroomTextForTesting() const
{
    return impl->current.headroom;
}

juce::StringArray KomitesPlayerEditorView::getListenRowNamesForTesting() const
{
    juce::StringArray names;

    for (const auto& row : impl->current.listenRows)
        names.add (row.name);

    return names;
}

juce::StringArray KomitesPlayerEditorView::getTakeRowTitlesForTesting() const
{
    juce::StringArray titles;

    for (const auto& row : impl->current.takeRows)
        titles.add (row.title);

    return titles;
}

juce::StringArray KomitesPlayerEditorView::getControlsForTesting() const
{
    juce::StringArray names;

    for (auto* child : impl->body.getChildren())
    {
        if (! child->isVisible() || child->getBounds().isEmpty() || child->getRight() > impl->viewport.getMaximumVisibleWidth())
            continue;

        if (auto* button = dynamic_cast<juce::Button*> (child))
            names.add (button->getButtonText());
        else if (dynamic_cast<juce::Slider*> (child) != nullptr)
            names.add (child->getTitle());
    }

    return names;
}

void KomitesPlayerEditorView::clickTakeForTesting (int index, bool play)
{
    if (play)
        impl->playTake (index);
    else
        impl->useTake (index);
}

void KomitesPlayerEditorView::pressRoleForTesting (ui::RoleToggle which)
{
    impl->applyRole (which);
}

void KomitesPlayerEditorView::setControlPercentForTesting (ui::Control control, float percent)
{
    impl->setControlPercent (control, percent);
}

void KomitesPlayerEditorView::setStyleTextForTesting (const juce::String& text)
{
    impl->setStyleText (text);
}

void KomitesPlayerEditorView::toggleListenForTesting (const juce::String& listenedTrackId)
{
    impl->toggleListen (listenedTrackId);
}

juce::String KomitesPlayerEditorView::getWriteButtonTextForTesting() const
{
    return impl->writeButton.getButtonText();
}

bool KomitesPlayerEditorView::isWriteEnabledForTesting() const
{
    return impl->writeButton.isEnabled();
}

void KomitesPlayerEditorView::clickWriteForTesting()
{
    if (impl->writeButton.onClick != nullptr)
        impl->writeButton.onClick();
}

void KomitesPlayerEditorView::refreshForTesting()
{
    impl->refreshNow();
}

void KomitesPlayerEditorView::simulateTimerTickForTesting()
{
    impl->refreshNow (true);
}

juce::String KomitesPlayerEditorView::getStyleTextForTesting() const
{
    return impl->current.state.styleText;
}

juce::String KomitesPlayerEditorView::getListenCapNoteForTesting() const
{
    return impl->current.listenCapNote;
}

const KomitesPlayerPaintCounters& KomitesPlayerEditorView::getPaintCountersForTesting() const noexcept
{
    return impl->counters;
}

void KomitesPlayerEditorView::resetPaintCountersForTesting() noexcept
{
    impl->counters = KomitesPlayerPaintCounters();
}

juce::Rectangle<int> KomitesPlayerEditorView::getListenMeterBoundsForTesting (int index) const
{
    if (index < 0 || static_cast<size_t> (index) >= impl->listenMeterBounds.size())
        return {};

    return getLocalArea (&impl->listenList.rows, impl->listenMeterBounds[static_cast<size_t> (index)]);
}

void KomitesPlayerEditorView::setAgentState (bool connected, bool writable)
{
    if (impl->agentConnected == connected && impl->agentWritable == writable)
        return;

    impl->agentConnected = connected;
    impl->agentWritable = writable;
    impl->refreshNow();
}

bool KomitesPlayerEditorView::isFollowChordsToggleOnForTesting() const
{
    return impl->followChordsToggle.getToggleState();
}

juce::String KomitesPlayerEditorView::getFollowChordsTooltipForTesting() const
{
    return impl->followChordsToggle.getTooltip();
}

void KomitesPlayerEditorView::clickFollowChordsForTesting()
{
    auto& button = impl->followChordsToggle;
    button.setToggleState (! button.getToggleState(), juce::dontSendNotification);

    if (button.onClick != nullptr)
        button.onClick();
}

bool KomitesPlayerEditorView::isAskAurisEnabledForTesting() const
{
    return impl->askButton.isEnabled();
}

juce::String KomitesPlayerEditorView::getAskAurisTooltipForTesting() const
{
    return impl->askButton.getTooltip();
}

void KomitesPlayerEditorView::clickAskAurisForTesting()
{
    impl->clickAskAuris();
}

bool KomitesPlayerEditorView::dropClipFileForTesting (const juce::File& file, juce::String& error)
{
    return impl->acceptClipFile (file, error);
}

float KomitesPlayerEditorView::getClipWeightForTesting() const
{
    return impl->getClipWeight();
}

void KomitesPlayerEditorView::setClipWeightForTesting (float weight)
{
    impl->setClipWeight (weight);
}

void KomitesPlayerEditorView::removeClipForTesting()
{
    impl->removeClip();
}

bool KomitesPlayerEditorView::isConvertEnabledForTesting() const
{
    return impl->convertButton.isEnabled();
}

juce::String KomitesPlayerEditorView::getConvertTooltipForTesting() const
{
    return impl->convertButton.getTooltip();
}

bool KomitesPlayerEditorView::clickConvertForTesting (juce::String& error)
{
    impl->convertToMidiNow (&error);
    return error.isEmpty();
}

bool KomitesPlayerEditorView::isLiveEnabledForTesting() const
{
    return impl->liveToggle.isEnabled();
}

juce::String KomitesPlayerEditorView::getLiveTooltipForTesting() const
{
    return impl->liveToggle.getTooltip();
}

} // namespace kantus::komites
