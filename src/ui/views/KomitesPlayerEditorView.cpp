#include "ui/views/KomitesPlayerEditorView.h"

#include "engine/AudioSession.h"
#include "engine/FreezeController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesListenHub.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace kantus::komites {

namespace {

int px (float value) noexcept
{
    return static_cast<int> (std::lround (value));
}

juce::String glyphDown()
{
    return juce::String::fromUTF8 ("\xe2\xa4\x93");
}

juce::String glyphChevronRight()
{
    return juce::String::fromUTF8 ("\xe2\x96\xb8");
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

juce::String separator()
{
    return juce::String::fromUTF8 (" \xc2\xb7 ");
}

/** The text cut in the middle with an ellipsis when it does not fit `maxWidth`. */
juce::String middleTruncate (const juce::Font& font, const juce::String& text, int maxWidth)
{
    if (maxWidth <= 0 || text.isEmpty())
        return {};

    if (juce::GlyphArrangement::getStringWidth (font, text) <= (float) maxWidth)
        return text;

    for (int keep = text.length() - 1; keep > 2; --keep)
    {
        const int head = (keep + 1) / 2;
        const int tail = keep / 2;
        const auto candidate = text.substring (0, head) + ellipsis()
                               + text.substring (text.length() - tail);

        if (juce::GlyphArrangement::getStringWidth (font, candidate) <= (float) maxWidth)
            return candidate;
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

/** Invisible target over the drop well: a wav, aiff or flac dropped anywhere on it. */
class ClipDropArea final : public juce::Component,
                           public juce::FileDragAndDropTarget
{
public:
    std::function<void (const juce::StringArray&)> onFiles;

    bool isInterestedInFileDrag (const juce::StringArray& files) override
    {
        for (const auto& file : files)
            if (isAudioClip (file))
                return true;

        return false;
    }

    void filesDropped (const juce::StringArray& files, int, int) override
    {
        if (onFiles != nullptr)
            onFiles (files);
    }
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

/** The scrolled column area. It only forwards paint and take-row clicks to the view. */
class DockBody final : public juce::Component
{
public:
    std::function<void (juce::Graphics&)> onPaint;
    std::function<void (const juce::MouseEvent&)> onMouseUp;

    void paint (juce::Graphics& g) override
    {
        if (onPaint != nullptr)
            onPaint (g);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (onMouseUp != nullptr)
            onMouseUp (e);
    }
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

struct ControlRow
{
    ui::Control control = ui::Control::follow;
    juce::Slider slider;
    bool dragging = false;
    bool gestureActive = false;
    double lastSentMs = 0.0;
    float lastSentValue = 0.0f;
    juce::Rectangle<int> labelBounds, valueBounds, sliderBounds, descriptionBounds;
};

struct TakeHit
{
    int number = 0;
    juce::String folderId;
    int takeIndex = -1;
    bool inComp = false;
};

} // namespace

//==================================================================================================
struct KomitesPlayerEditorView::Impl final : private juce::ChangeListener
{
    Impl (KomitesPlayerEditorView& owner, AudioSession& audioSession, NormaLookAndFeel& lookAndFeel);
    ~Impl() override;

    //==============================================================================
    // Header

    void layoutHeader();
    void paintHeader (juce::Graphics& g);
    void rebuildFonts();

    //==============================================================================
    // Body

    void layoutBody();
    void layoutPlays();
    void rebuildDropDashedPath();
    void layoutListens();
    int layoutFeel();
    void layoutTakes();
    void layoutControlRow (ControlRow& row, int x, int width, int& y);

    void paintBody (juce::Graphics& g);
    void paintPlays (juce::Graphics& g);
    void paintListens (juce::Graphics& g);
    void paintFeel (juce::Graphics& g);
    void paintTakes (juce::Graphics& g);
    void paintControlRow (juce::Graphics& g, const ControlRow& row);
    void paintColumnLabel (juce::Graphics& g, const juce::Rectangle<int>& bounds, const juce::String& text);
    void paintValueRow (juce::Graphics& g, const juce::Rectangle<int>& labelBounds,
                        const juce::Rectangle<int>& valueBounds, const juce::String& label,
                        const juce::String& value, const juce::Rectangle<int>& descriptionBounds,
                        const juce::String& description);

    //==============================================================================
    void refreshNow (bool timerTick = false);
    void refreshListenPeaks();
    bool inputsUnchangedSinceBuild (const KomitesEngineService::Status& status,
                                    KomitesEngineService::PlayerLiveState live) const;
    int currentSectionIndex() const;
    bool buildCurrent();
    void updateComponents();
    void updateEnabled();
    void bodyMouseUp (const juce::MouseEvent& e);
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    te::AudioTrack* findTrack() const;
    std::optional<KomitesController::PlayerState> currentState() const;
    juce::String trackIdString() const { return trackId.toString(); }
    void notifyChanged();

    void applyRole (ui::RoleToggle which);
    void applyStyleText (const juce::String& text);
    void applyListenToggle (const juce::String& listenedTrackId);
    void applyListenPreset (ui::ListenPreset preset);
    void applyControlGesture (ui::Control control, float percent);
    void sliderChanged (ControlRow& row);
    void sliderGestureEnded (ControlRow& row);
    void fineSliderChanged();
    void fineSliderGestureEnded();
    void applyState (const KomitesController::PlayerState& state,
                     KomitesController::Undo undo = KomitesController::Undo::newStep,
                     const juce::String& transactionName = "Change Komites Player");
    void applyNudge (int index, int delta);
    void applyRollNudge();
    void applyTravel (ui::Wander wander);
    void applyTighterStyle (bool on);
    void applyStyleLink (bool on);
    void applyStyleDetailPercent (float percent);
    void applyCutoff (int delta);
    void applyTiming (int delta);
    void applyMirrorMode (const juce::String& mode);
    void applyListenFirst (int bars);
    void applyResetFeel();
    void applyDetailsOpen (bool open);
    void applySectionStyle (int markerId, const juce::String& text);
    void applySectionTacet (int markerId, bool tacet);
    void applySectionEnergy (int markerId, int energy);
    void showSectionEnergyMenu (int markerId, juce::Component& target);
    void applyFollowChords (bool on);
    void showListenPresetMenu();
    void keepLastNow (juce::String* errorOut);
    void convertToMidiNow (juce::String* errorOut);
    static juce::String convertErrorText (const juce::String& error);
    static juce::String keepLastErrorText (const juce::String& error);
    void freezeNow();
    te::WaveAudioClip* selectedTakeClip (int& takeNumber) const;
    int countMidiNotes (const juce::String& midiTrackId) const;
    int beatsPerBar() const;
    double currentBpm() const;
    int listenFirstFramesForBars (int bars) const;

    void setDetailsOpen (bool open);
    void toggleListen (const juce::String& listenedTrackId);
    void setControlPercent (ui::Control control, float percent);
    void setStyleText (const juce::String& text);
    bool clickKeepLast (juce::String& error);

    // Sections
    void updateSectionRows();
    void setSectionStyle (int index, const juce::String& text);
    void toggleSectionTacet (int index);

    // Ask Auris
    juce::String askBlockReason() const;
    void askAurisNow();
    void clickAskAuris();

    // Clip styles
    void updateClipWidgets();
    bool acceptClipFile (const juce::File& file, juce::String& error);
    void clipWeightSliderChanged();
    void clipWeightSliderGestureEnded();
    void setClipWeight (float weight);
    void removeClip();
    float getClipWeight() const;

    //==============================================================================
    struct SectionInfo
    {
        int markerId = 0;
        double startBeat = 0.0;
        double endBeat = 0.0;
        juce::String name, rangeText, styleText;
        juce::Array<int> tokens;
        bool tacet = false;
        int energy = -1;
        bool currentSection = false;
    };

    struct SectionRow
    {
        int markerId = 0;
        juce::TextEditor editor;
        juce::TextButton energyButton;
        juce::TextButton tacetButton { "Tacet" };
        juce::Rectangle<int> rowBounds, nameBounds, editorBounds, energyBounds, tacetBounds;
    };

    struct Current
    {
        bool active = false;
        juce::String name;
        KomitesController::PlayerState state;
        ui::Badge badge;
        juce::String badgeFull, separatorText;
        juce::String styleLine, headroom, presetLabel, footnote, listenCapNote, takesTitle;
        ui::TrackFacts facts;
        juce::Array<ui::ListenSource> sources;
        juce::Array<ui::ListenRow> listenRows;
        juce::Array<float> listenPeaks;
        juce::Array<ui::TakeRow> takeRows;
        juce::Array<int> takeNumbers;
        std::vector<TakeHit> takeHits;
        bool monitoring = false;
        bool liveSourceOn = false;
        bool frozen = false;
        bool canKeepPass = false;
        bool cycling = false;
        int cycleFirstBar = 1;
        int cycleLastBar = 1;
        ui::Wander wander = ui::Wander::off;
        int listenFirstBars = 0;
    } current;

    bool detailsOpen = false;
    bool destroying = false;

    bool isDetailsOpen() const { return detailsOpen; }

    KomitesPlayerEditorView& view;
    AudioSession& session;
    NormaLookAndFeel& laf;
    te::EditItemID trackId;

    DockBody body;
    juce::Viewport viewport;

    // Header
    juce::TextButton askButton { "Ask Auris for 2 takes" };
    juce::TextButton freshButton { "Fresh start" };
    juce::ToggleButton liveToggle { "Live off" };
    TooltipArea badgeArea;
    juce::Rectangle<int> headerBounds, headerRuleBounds, nameBounds, styleBounds, badgeBounds;
    juce::Rectangle<int> headroomBounds;
    std::array<juce::Rectangle<int>, 3> headerSeparatorBounds;

    // Plays
    std::array<juce::TextButton, 4> roleButtons;
    std::array<juce::Rectangle<int>, 4> roleBounds;
    juce::TextEditor styleEditor;
    std::array<juce::TextButton, 5> chipButtons;
    std::array<juce::String, 5> chipPrompts;
    std::array<juce::Rectangle<int>, 5> chipBounds;
    std::array<juce::TextButton, 3> nudgeMinus;
    std::array<juce::TextButton, 3> nudgePlus;
    juce::TextButton nudgeRoll { "Roll" };
    std::array<juce::TextButton, 3> wanderButtons;
    juce::TextButton savePresetButton { "Save as preset..." };
    std::array<TooltipArea, 12> stripAreas;
    std::array<juce::Rectangle<int>, 12> stripCellBounds;

    // Sections (under Wander)
    std::vector<SectionInfo> sections;
    std::vector<std::unique_ptr<SectionRow>> sectionRows;
    juce::String sectionsSignature;
    juce::Rectangle<int> sectionsLabelBounds;

    // Clip styles (the well)
    ClipDropArea clipDrop;
    juce::TextButton removeClipButton { glyphCross() };
    juce::Slider clipWeightSlider;
    bool clipWeightDragging = false;
    bool clipWeightGestureActive = false;
    double clipWeightLastSentMs = 0.0;
    float clipWeightLastSentValue = 0.0f;
    juce::Rectangle<int> clipWeightLabelBounds, clipWeightSliderBounds, clipRemoveBounds;

    bool agentConnected = false;
    bool agentWritable = false;

    juce::Rectangle<int> playsLabelBounds, roleRowBounds, styleLabelBounds, styleEditorBounds;
    juce::Rectangle<int> chipsRowBounds, dropBounds, nudgeLabelBounds, nudgeRowBounds;
    std::array<juce::Rectangle<int>, 3> nudgeNameBounds, nudgeValueBounds;
    juce::Rectangle<int> diceBounds, wanderLabelBounds, wanderRowBounds, saveBounds;
    juce::Rectangle<int> stripLabelBounds, stripBounds;

    // Listens
    juce::TextButton listenPresetButton;
    juce::OwnedArray<juce::ToggleButton> listenChecks;
    juce::Rectangle<int> listensLabelBounds, listensPresetBounds;
    std::vector<juce::Rectangle<int>> listenRowBounds, listenNoteBounds, listenMeterBounds;
    juce::Rectangle<int> listenCapNoteBounds;
    juce::Rectangle<int> listenFootnoteBounds;

    // Feel
    std::array<ControlRow, 10> controlRows;
    juce::Slider fineSlider;
    bool fineDragging = false;
    bool fineGestureActive = false;
    double fineLastSentMs = 0.0;
    float fineLastSentValue = 0.0f;
    juce::ToggleButton tighterToggle { "Tighter style" };
    juce::ToggleButton followChordsToggle { "Follow Chords" };
    juce::ToggleButton linkToggle { "Link" };
    juce::TextButton detailsButton;
    std::array<juce::TextButton, 4> listenFirstButtons;
    std::array<juce::TextButton, 2> mirrorModeButtons;
    juce::TextButton cutoffMinus { "-" };
    juce::TextButton cutoffPlus { "+" };
    juce::TextButton timingMinus { "-" };
    juce::TextButton timingPlus { "+" };
    juce::TextButton resetFeelButton { "Reset feel" };

    juce::Rectangle<int> feelLabelBounds, tighterBounds, followChordsBounds, detailsToggleBounds;
    std::array<juce::Rectangle<int>, 4> listenFirstBounds;
    juce::Rectangle<int> listenFirstLabelBounds, detailsRuleBounds, detailsTitleBounds;
    juce::Rectangle<int> linkToggleBounds, fineLabelBounds, fineValueBounds, fineSliderBounds;
    juce::Rectangle<int> cutoffLabelBounds, cutoffValueBounds, cutoffMinusBounds, cutoffPlusBounds;
    juce::Rectangle<int> mirrorLabelBounds, mirrorModeBounds[2];
    juce::Rectangle<int> timingLabelBounds, timingValueBounds, timingMinusBounds, timingPlusBounds;
    juce::Rectangle<int> detailsHeadroomBounds, resetFeelBounds;

    // Takes
    juce::TextButton keepLastButton { "Keep last pass" };
    juce::TextButton convertButton { "Convert to MIDI" };
    juce::TextButton freezeButton { "Freeze" };
    juce::Rectangle<int> takesLabelBounds, takesTitleBounds, takeRowsBounds;
    std::vector<juce::Rectangle<int>> takeRowBounds;
    juce::Rectangle<int> keepLastBounds, convertBounds, freezeBounds;

    // Regions in body coordinates
    juce::Rectangle<int> playsRegion, listensRegion, feelRegion, takesRegion;

    juce::String headerSignature, playsSignature, listensSignature, feelSignature, takesSignature;
    juce::String lastHeaderSignature, lastPlaysSignature, lastListensSignature,
                 lastFeelSignature, lastTakesSignature;
    juce::Array<float> lastPeaks;
    std::vector<std::pair<double, std::uint64_t>> lateHistory;
    int lastEnabledSignature = -1;
    bool coloursDirty = true;
    bool wasActive = false;
    bool hasLayoutKey = false;
    int lastLayoutWidth = -1;
    bool lastLayoutActive = false;
    bool refreshing = false;
    juce::Random random;

    // P4 caches and counters (U4-13 to U4-15).
    KomitesPlayerPaintCounters counters;
    juce::Font headingFont, labelFont, metaFont;
    juce::Path dropDashedPath;
    juce::Rectangle<int> dropDashedPathBounds;
    std::array<ui::StripCell, 12> stripCells {};
    juce::Array<int> stripCellTokens;
    int stripCellLevels = -1;
    std::uint64_t builtDocumentRevision = 0, builtStateRevision = 0;
    KomitesEngineService::Status builtStatus;
    KomitesEngineService::PlayerLiveState builtLiveState = KomitesEngineService::PlayerLiveState::off;
    bool builtKeyValid = false;
    bool builtDetailsOpen = false;
    bool builtAgentConnected = false;
    bool builtAgentWritable = false;
    int builtBodyWidth = 0;
    bool builtCapturing = false;
    int builtCapturingTake = 0;
    int builtCurrentSection = -1;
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
    listenPresetButton.setButtonText ("Everything else");

    const std::array<const char*, 4> roleNames { "Bass", "Drums", "Other", "Auto" };
    const std::array<const char*, 3> wanderNames { "Off", "Slow", "Fast" };
    const std::array<const char*, 4> listenFirstNames { "Off", "1 bar", "2 bars", "4 bars" };
    const std::array<const char*, 2> mirrorModeNames { "Guided", "Classic" };

    for (size_t i = 0; i < roleButtons.size(); ++i)
        roleButtons[i].setButtonText (roleNames[i]);

    for (size_t i = 0; i < nudgeMinus.size(); ++i)
    {
        nudgeMinus[i].setButtonText ("-");
        nudgePlus[i].setButtonText ("+");
        wanderButtons[i].setButtonText (wanderNames[i]);
    }

    for (size_t i = 0; i < listenFirstButtons.size(); ++i)
        listenFirstButtons[i].setButtonText (listenFirstNames[i]);

    for (size_t i = 0; i < mirrorModeButtons.size(); ++i)
        mirrorModeButtons[i].setButtonText (mirrorModeNames[i]);

    body.onPaint = [this] (juce::Graphics& g) { paintBody (g); };
    body.onMouseUp = [this] (const juce::MouseEvent& e) { bodyMouseUp (e); };

    view.addAndMakeVisible (askButton);
    view.addAndMakeVisible (freshButton);
    view.addAndMakeVisible (liveToggle);
    view.addAndMakeVisible (badgeArea);
    view.addAndMakeVisible (viewport);
    viewport.setViewedComponent (&body, false);
    viewport.setScrollBarsShown (true, true);
    viewport.setScrollBarThickness (px (norma::core::space::s8));

    askButton.setEnabled (false);
    askButton.setTooltip ("Auris is not connected");
    askButton.onClick = [this] { askAurisNow(); };

    freshButton.onClick = [this]
    {
        if (auto* service = session.getKomitesService())
            service->freshStart (trackIdString());

        refreshNow();
    };

    liveToggle.onClick = [this]
    {
        if (auto* track = findTrack())
        {
            session.getProjectController().setTrackMonitoring (*track, liveToggle.getToggleState());
            refreshNow();
            notifyChanged();
        }
    };

    roleButtons[0].onClick = [this] { applyRole (ui::RoleToggle::bass); };
    roleButtons[1].onClick = [this] { applyRole (ui::RoleToggle::drums); };
    roleButtons[2].onClick = [this] { applyRole (ui::RoleToggle::other); };
    roleButtons[3].onClick = [this] { applyRole (ui::RoleToggle::autoRole); };

    for (auto& button : roleButtons)
    {
        button.setClickingTogglesState (false);
        body.addAndMakeVisible (button);
    }

    styleEditor.setMultiLine (false);
    styleEditor.setReturnKeyStartsNewLine (false);
    styleEditor.setSelectAllWhenFocused (true);
    styleEditor.onReturnKey = [this] { applyStyleText (styleEditor.getText().trim()); };
    styleEditor.onFocusLost = [this] { applyStyleText (styleEditor.getText().trim()); };
    body.addAndMakeVisible (styleEditor);

    for (size_t i = 0; i < chipButtons.size(); ++i)
    {
        auto& chip = chipButtons[i];
        chip.onClick = [this, i]
        {
            if (chipPrompts[i].isNotEmpty())
            {
                styleEditor.setText (chipPrompts[i], false);
                applyStyleText (chipPrompts[i]);
            }
        };
        body.addAndMakeVisible (chip);
    }

    clipDrop.onFiles = [this] (const juce::StringArray& files)
    {
        for (const auto& path : files)
        {
            if (! isAudioClip (path))
                continue;

            juce::String ignored;
            acceptClipFile (juce::File (path), ignored);
            return;
        }
    };
    body.addAndMakeVisible (clipDrop);

    removeClipButton.setTooltip ("Use words only");
    removeClipButton.onClick = [this] { removeClip(); };
    removeClipButton.setVisible (false);
    body.addAndMakeVisible (removeClipButton);

    clipWeightSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    clipWeightSlider.setRange (0.0, 1.0, 0.001);
    clipWeightSlider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    clipWeightSlider.onValueChange = [this] { clipWeightSliderChanged(); };
    clipWeightSlider.onDragStart = [this] { clipWeightDragging = true; };
    clipWeightSlider.onDragEnd = [this] { clipWeightSliderGestureEnded(); };
    clipWeightSlider.setVisible (false);
    body.addAndMakeVisible (clipWeightSlider);

    for (size_t i = 0; i < 3; ++i)
    {
        nudgeMinus[i].onClick = [this, i] { applyNudge (static_cast<int> (i), -1); };
        nudgePlus[i].onClick = [this, i] { applyNudge (static_cast<int> (i), 1); };
        body.addAndMakeVisible (nudgeMinus[i]);
        body.addAndMakeVisible (nudgePlus[i]);
    }

    nudgeRoll.onClick = [this] { applyRollNudge(); };
    body.addAndMakeVisible (nudgeRoll);

    for (size_t i = 0; i < wanderButtons.size(); ++i)
    {
        wanderButtons[i].setClickingTogglesState (false);
        wanderButtons[i].onClick = [this, i]
        {
            applyTravel (static_cast<ui::Wander> (i));
        };
        body.addAndMakeVisible (wanderButtons[i]);
    }

    savePresetButton.setEnabled (false);
    savePresetButton.setTooltip ("Comes with L4");
    body.addAndMakeVisible (savePresetButton);

    for (auto& area : stripAreas)
        body.addAndMakeVisible (area);

    listenPresetButton.onClick = [this] { showListenPresetMenu(); };
    body.addAndMakeVisible (listenPresetButton);

    const std::array<ui::Control, 10> controls { ui::Control::follow, ui::Control::style,
                                                 ui::Control::variation, ui::Control::mirror,
                                                 ui::Control::interact, ui::Control::roleStrength,
                                                 ui::Control::range, ui::Control::tightness,
                                                 ui::Control::memory, ui::Control::styleDetail };

    for (size_t i = 0; i < controlRows.size(); ++i)
    {
        auto& row = controlRows[i];
        row.control = controls[i];
        row.slider.setSliderStyle (juce::Slider::LinearHorizontal);
        row.slider.setRange (0.0, 100.0, 0.01);
        row.slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        row.slider.onValueChange = [this, &row] { sliderChanged (row); };
        row.slider.onDragStart = [&row] { row.dragging = true; };
        row.slider.onDragEnd = [this, &row] { sliderGestureEnded (row); };
        body.addAndMakeVisible (row.slider);
    }

    fineSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    fineSlider.setRange (0.0, 100.0, 0.01);
    fineSlider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    fineSlider.onValueChange = [this] { fineSliderChanged(); };
    fineSlider.onDragStart = [this] { fineDragging = true; };
    fineSlider.onDragEnd = [this] { fineSliderGestureEnded(); };
    body.addAndMakeVisible (fineSlider);

    tighterToggle.onClick = [this] { applyTighterStyle (tighterToggle.getToggleState()); };
    body.addAndMakeVisible (tighterToggle);

    followChordsToggle.setTooltip ("The player hears a soft guide of the Chord Track a beat early, "
                                   "so it changes chord on time. Only the player hears it.");
    followChordsToggle.onClick = [this] { applyFollowChords (followChordsToggle.getToggleState()); };
    body.addAndMakeVisible (followChordsToggle);

    linkToggle.onClick = [this] { applyStyleLink (linkToggle.getToggleState()); };
    body.addAndMakeVisible (linkToggle);

    detailsButton.onClick = [this] { setDetailsOpen (! isDetailsOpen()); };
    body.addAndMakeVisible (detailsButton);

    for (size_t i = 0; i < listenFirstButtons.size(); ++i)
    {
        static constexpr int bars[] { 0, 1, 2, 4 };
        auto& button = listenFirstButtons[i];
        button.setClickingTogglesState (false);
        button.onClick = [this, i] { applyListenFirst (bars[i]); };
        body.addAndMakeVisible (button);
    }

    mirrorModeButtons[0].setClickingTogglesState (false);
    mirrorModeButtons[1].setClickingTogglesState (false);
    mirrorModeButtons[0].onClick = [this] { applyMirrorMode ("guided"); };
    mirrorModeButtons[1].onClick = [this] { applyMirrorMode ("classic"); };
    body.addAndMakeVisible (mirrorModeButtons[0]);
    body.addAndMakeVisible (mirrorModeButtons[1]);

    cutoffMinus.onClick = [this] { applyCutoff (-1); };
    cutoffPlus.onClick = [this] { applyCutoff (1); };
    timingMinus.onClick = [this] { applyTiming (-1); };
    timingPlus.onClick = [this] { applyTiming (1); };
    resetFeelButton.onClick = [this] { applyResetFeel(); };

    body.addAndMakeVisible (cutoffMinus);
    body.addAndMakeVisible (cutoffPlus);
    body.addAndMakeVisible (timingMinus);
    body.addAndMakeVisible (timingPlus);
    body.addAndMakeVisible (resetFeelButton);

    keepLastButton.setColour (juce::TextButton::buttonColourId,
                              NormaLookAndFeel::colour (laf.theme().accent_fill));
    keepLastButton.setColour (juce::TextButton::buttonOnColourId,
                              NormaLookAndFeel::colour (laf.theme().accent_fill));
    keepLastButton.setColour (juce::TextButton::textColourOffId,
                              NormaLookAndFeel::colour (laf.theme().accent_onFill));
    keepLastButton.setColour (juce::TextButton::textColourOnId,
                              NormaLookAndFeel::colour (laf.theme().accent_onFill));
    keepLastButton.onClick = [this]
    {
        juce::String error;
        keepLastNow (&error);

        if (error.isNotEmpty() && view.onNotice != nullptr)
            view.onNotice (keepLastErrorText (error));
    };
    body.addAndMakeVisible (keepLastButton);

    convertButton.setEnabled (false);
    convertButton.setTooltip ("Keep a take first");
    convertButton.onClick = [this]
    {
        juce::String error;
        convertToMidiNow (&error);

        if (error.isNotEmpty() && view.onNotice != nullptr)
            view.onNotice (convertErrorText (error));
    };
    body.addAndMakeVisible (convertButton);

    freezeButton.setClickingTogglesState (false);
    freezeButton.setTooltip ("Render this player to audio and stop it going live");
    freezeButton.onClick = [this] { freezeNow(); };
    body.addAndMakeVisible (freezeButton);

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
    menu.addItem (3, "Live inputs");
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

//==================================================================================================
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
void KomitesPlayerEditorView::Impl::applySectionStyle (int markerId, const juce::String& text)
{
    if (refreshing || destroying)
        return;

    auto state = currentState();

    if (! state.has_value())
        return;

    auto& list = state->sections;
    auto found = std::find_if (list.begin(), list.end(),
                               [markerId] (const KomitesController::SectionStyle& section)
                               {
                                   return section.markerId == markerId;
                               });

    if (found != list.end())
    {
        if (found->styleText == text)
            return;

        found->styleText = text;
        found->styleTokens.clear();
    }
    else
    {
        if (text.isEmpty())
            return;

        KomitesController::SectionStyle section;
        section.markerId = markerId;
        section.styleText = text;
        list.add (section);
    }

    applyState (*state, KomitesController::Undo::newStep, "Komites Section Style");
}

void KomitesPlayerEditorView::Impl::applySectionTacet (int markerId, bool tacet)
{
    if (refreshing || destroying)
        return;

    auto state = currentState();

    if (! state.has_value())
        return;

    auto& list = state->sections;
    auto found = std::find_if (list.begin(), list.end(),
                               [markerId] (const KomitesController::SectionStyle& section)
                               {
                                   return section.markerId == markerId;
                               });

    if (found != list.end())
    {
        if (found->tacet == tacet)
            return;

        found->tacet = tacet;
    }
    else
    {
        KomitesController::SectionStyle section;
        section.markerId = markerId;
        section.tacet = tacet;
        list.add (section);
    }

    applyState (*state, KomitesController::Undo::newStep, "Komites Section Style");
}

void KomitesPlayerEditorView::Impl::applySectionEnergy (int markerId, int energy)
{
    if (refreshing || destroying)
        return;

    auto state = currentState();

    if (! state.has_value())
        return;

    const int value = energy < 0 ? -1 : juce::jlimit (0, 2, energy);
    auto& list = state->sections;
    auto found = std::find_if (list.begin(), list.end(),
                               [markerId] (const KomitesController::SectionStyle& section)
                               {
                                   return section.markerId == markerId;
                               });

    if (found != list.end())
    {
        if (found->energy == value)
            return;

        found->energy = value;
    }
    else
    {
        KomitesController::SectionStyle section;
        section.markerId = markerId;
        section.energy = value;
        list.add (section);
    }

    applyState (*state, KomitesController::Undo::newStep, "Section Energy");
}

void KomitesPlayerEditorView::Impl::showSectionEnergyMenu (int markerId, juce::Component& target)
{
    int current = -1;

    for (const auto& section : sections)
        if (section.markerId == markerId)
        {
            current = section.energy;
            break;
        }

    juce::PopupMenu menu;
    menu.addItem (1, ui::energyChoiceLabel (-1), true, current < 0);
    menu.addItem (2, ui::energyChoiceLabel (0), true, current == 0);
    menu.addItem (3, ui::energyChoiceLabel (1), true, current == 1);
    menu.addItem (4, ui::energyChoiceLabel (2), true, current == 2);

    auto safeView = juce::Component::SafePointer<KomitesPlayerEditorView> (&view);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target),
                        [safeView, this, markerId] (int result) mutable
                        {
                            if (safeView == nullptr || result == 0)
                                return;

                            switch (result)
                            {
                                case 1: applySectionEnergy (markerId, -1); break;
                                case 2: applySectionEnergy (markerId, 0); break;
                                case 3: applySectionEnergy (markerId, 1); break;
                                case 4: applySectionEnergy (markerId, 2); break;
                                default: break;
                            }
                        });
}

void KomitesPlayerEditorView::Impl::setSectionStyle (int index, const juce::String& text)
{
    if (index >= 0 && index < static_cast<int> (sections.size()))
        applySectionStyle (sections[static_cast<size_t> (index)].markerId, text);
}

void KomitesPlayerEditorView::Impl::toggleSectionTacet (int index)
{
    if (index < 0 || index >= static_cast<int> (sections.size()))
        return;

    const auto& section = sections[static_cast<size_t> (index)];
    applySectionTacet (section.markerId, ! section.tacet);
}

//==================================================================================================
juce::String KomitesPlayerEditorView::Impl::askBlockReason() const
{
    if (! current.active)
        return "This player was removed.";

    if (! agentConnected)
        return "Auris is not connected";

    if (! agentWritable)
        return "Auris can only read: switch her to Read and Write";

    if (! current.cycling)
        return "Turn Cycle on over the bars for the takes";

    if (current.facts.live != KomitesEngineService::PlayerLiveState::live)
        return "Turn the player live first (I)";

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

//==================================================================================================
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
        error = "That file is not there";
        return false;
    }

    if (! file.hasFileExtension ("wav;aiff;aif;flac"))
    {
        error = "Drop a wav, aiff or flac file";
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
                error = "Could not make the Komites Clips folder";
                return false;
            }

            target = uniqueClipDestination (clipsDir, file.getFileName());

            if (target == juce::File{} || ! file.copyFileTo (target))
            {
                error = "Could not copy the clip into the project";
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
        applyState (*state, KomitesController::Undo::newStep, "Follow Chords");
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

void KomitesPlayerEditorView::Impl::applyStyleDetailPercent (float percent)
{
    if (auto state = currentState())
    {
        const auto value = ui::fromPercent (ui::Control::styleDetail, percent);
        state->styleLevels = juce::jlimit (1, 12, juce::roundToInt (value));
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

//==================================================================================================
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
    const auto* settingsService = session.getKomitesService();
    const auto komitesSettings = settingsService != nullptr ? settingsService->getSettings()
                                                            : KomitesEngineService::Settings {};

    for (auto* other : te::getAudioTracks (edit))
    {
        if (other == nullptr || other->itemID == track->itemID)
            continue;

        if (ProjectController::isAuxBusTrack (*other))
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
    }

    current.listenRows = ui::listenRows (current.sources, state->listensTo);

    for (const auto& row : current.listenRows)
    {
        if (! row.on)
            continue;

        for (const auto& source : current.sources)
        {
            if (source.trackId == row.trackId && source.isLive)
            {
                current.liveSourceOn = true;
                break;
            }
        }
    }

    auto* service = session.getKomitesService();
    KomitesEngineService::Status status;

    if (service != nullptr)
        status = service->getStatus();

    const double blockMs = edit.engine.getDeviceManager().getBlockSizeMs();
    double roundTripMs = 0.0;

    if (current.liveSourceOn)
    {
        if (auto* device = edit.engine.getDeviceManager().deviceManager.getCurrentAudioDevice())
        {
            const double rate = device->getCurrentSampleRate();

            if (rate > 0.0)
                roundTripMs = 1000.0 * static_cast<double> (device->getInputLatencyInSamples()
                                                            + device->getOutputLatencyInSamples())
                              / rate;
        }
    }

    current.headroom = ui::headroomLine (status.p95FrameMs, blockMs, roundTripMs, status.lateFrames);
    current.listenCapNote = current.sources.size() + 1 > KomitesListenHub::kMaxSources
                                ? "Players hear the first "
                                      + juce::String (KomitesListenHub::kMaxSources) + " tracks."
                                : juce::String();

    current.facts.live = service != nullptr
                             ? service->getLiveState (trackIdString())
                             : KomitesEngineService::PlayerLiveState::off;

    const auto capturingPass = controller->getCapturingPass (*track);
    current.facts.capturing = capturingPass.has_value();
    current.facts.capturingTake = capturingPass.has_value() ? capturingPass->takeNumber : 0;

    int takeNumber = 0;
    const auto folders = project.getTakeFolders (*track);
    juce::Array<ui::TakeFacts> takeFacts;

    for (const auto& folder : folders)
    {
        for (size_t i = 0; i < folder.takes.size(); ++i)
        {
            ui::TakeFacts take;
            take.number = ++takeNumber;
            take.capturing = capturingPass.has_value() && capturingPass->takeNumber == take.number;
            take.inComp = static_cast<int> (i) == folder.activeTakeIndex;

            for (const auto& segment : folder.compSegments)
                if (segment.takeIndex == static_cast<int> (i))
                    take.inComp = true;

            takeFacts.add (take);
            current.takeHits.push_back (TakeHit { take.number, folder.id, static_cast<int> (i), take.inComp });
        }

        if (folder.takes.size() > 1 && ! folder.compSegments.empty())
            current.facts.comped = true;
    }

    current.facts.takeCount = takeNumber;
    current.takeRows = ui::takeRows (takeFacts);
    std::sort (current.takeHits.begin(), current.takeHits.end(),
               [] (const TakeHit& a, const TakeHit& b) { return a.number > b.number; });
    current.takeNumbers.clear();

    for (const auto& hit : current.takeHits)
        current.takeNumbers.add (hit.number);

    current.facts.listensToNothing = state->listensTo.contains (ui::kListenNothing);
    current.facts.fallingBehind = false;
    current.frozen = FreezeController::isFrozen (*track);
    current.canKeepPass = controller->hasPassToKeep (*track);

    if (current.frozen)
        current.headroom.clear();

    if (current.facts.live == KomitesEngineService::PlayerLiveState::live)
    {
        const auto now = juce::Time::getMillisecondCounterHiRes() / 1000.0;
        lateHistory.push_back ({ now, status.lateFrames });

        while (! lateHistory.empty() && now - lateHistory.front().first > 2.0)
            lateHistory.erase (lateHistory.begin());

        if (! lateHistory.empty() && status.lateFrames > lateHistory.front().second)
            current.facts.fallingBehind = true;
    }
    else
    {
        lateHistory.clear();
    }

    current.facts.frozen = current.frozen;
    current.badge = ui::trackStateFor (current.facts);
    current.badgeFull = current.badge.full();
    current.separatorText = separator().trim();
    counters.headerStringBuilds += 2;

    current.styleLine = ui::styleLine (*state);
    current.presetLabel = ui::listenPresetLabel (current.sources, state->listensTo) + " " + glyphChevronDown();
    current.footnote = ui::listenFootnote (current.liveSourceOn, roundTripMs,
                                           komitesSettings.evenOutLevel);
    current.monitoring = project.isTrackMonitoring (*track);
    current.wander = ui::wanderFor (state->wanderSeconds);
    current.listenFirstBars = ui::listenFirstBars (state->listenFirstFrames, currentBpm(), beatsPerBar());

    const auto& transport = edit.getTransport();
    const bool cycling = transport.looping.get();
    current.cycling = cycling;
    int firstBar = 1;
    int lastBar = 1;

    if (cycling)
    {
        const auto loop = transport.getLoopRange();
        const double startBeat = edit.tempoSequence.toBeats (loop.getStart()).inBeats();
        const double endBeat = edit.tempoSequence.toBeats (loop.getEnd()).inBeats();
        const int perBar = beatsPerBar();
        firstBar = 1 + static_cast<int> (std::floor (juce::jmax (0.0, startBeat) / perBar));
        lastBar = 1 + static_cast<int> (std::floor (juce::jmax (0.0, endBeat - 0.001) / perBar));
        lastBar = juce::jmax (firstBar, lastBar);
    }

    current.cycleFirstBar = firstBar;
    current.cycleLastBar = lastBar;
    current.takesTitle = ui::takesTitle (cycling, {}, firstBar, lastBar);

    // Arrangement sections (markers with a length), in order, with the player's style for each.
    sections.clear();

    const double playheadBeat =
        edit.tempoSequence.toBeats (transport.getPosition()).inBeats();
    const bool live = current.facts.live == KomitesEngineService::PlayerLiveState::live;

    for (const auto& marker : MarkerController::getMarkers (edit))
    {
        if (marker.lengthBeats <= 0.0)
            continue;

        SectionInfo info;
        info.markerId = marker.markerId;
        info.startBeat = marker.startBeat;
        info.endBeat = marker.startBeat + marker.lengthBeats;
        info.name = marker.name;

        const int perBar = beatsPerBar();
        const int startBar = 1 + static_cast<int> (std::floor (juce::jmax (0.0, marker.startBeat) / perBar));
        const int endBar = 1 + static_cast<int> (
                                     std::floor (juce::jmax (0.0, marker.startBeat + marker.lengthBeats - 0.001)
                                                 / perBar));
        info.rangeText = "bars " + juce::String (startBar) + enDash()
                         + juce::String (juce::jmax (startBar, endBar));

        for (const auto& stored : state->sections)
        {
            if (stored.markerId != marker.markerId)
                continue;

            info.styleText = stored.styleText;
            info.tokens = stored.styleTokens;
            info.tacet = stored.tacet;
            info.energy = stored.energy;
            break;
        }

        info.currentSection = live && playheadBeat >= marker.startBeat
                              && playheadBeat < marker.startBeat + marker.lengthBeats;
        sections.push_back (std::move (info));
    }

    std::sort (sections.begin(), sections.end(),
               [] (const SectionInfo& a, const SectionInfo& b) { return a.startBeat < b.startBeat; });

    auto hub = service != nullptr ? service->getHub() : nullptr;

    for (const auto& row : current.listenRows)
    {
        float peak = 0.0f;

        if (hub != nullptr)
        {
            const auto source = hub->findSource (row.trackId);

            if (source >= 0)
                peak = hub->getPeak (source);
        }

        current.listenPeaks.add (peak);
    }

    // Signatures decide which painted regions need a repaint.
    juce::String tokens;

    for (int token : state->styleTokens)
        tokens += juce::String (token) + ",";

    juce::String listens;

    for (int i = 0; i < current.listenRows.size(); ++i)
    {
        const auto& row = current.listenRows[i];
        listens += row.trackId + ":" + row.name + ":" + row.note + ":"
                   + (row.on ? "1" : "0") + ";";
    }

    juce::String takes;

    for (int i = 0; i < current.takeRows.size(); ++i)
    {
        const auto& row = current.takeRows[i];
        takes += row.glyph + row.title + row.note + juce::String (static_cast<int> (row.tone)) + ";";
    }

    juce::String controls;

    for (const auto& spec : ui::allControls())
        controls += juce::String (ui::getValue (*state, spec.control)) + ",";

    headerSignature = current.name + "|" + current.styleLine + "|" + current.badgeFull + "|"
                      + current.badge.tooltip + "|" + current.headroom + "|"
                      + (current.monitoring ? "1" : "0") + "|" + (current.active ? "1" : "0")
                      + "|" + (current.frozen ? "1" : "0");

    sectionsSignature.clear();

    for (const auto& section : sections)
        sectionsSignature += juce::String (section.markerId) + ":" + section.name + ":"
                             + section.rangeText + ":" + section.styleText + ":"
                             + (section.tacet ? "1" : "0") + ":" + juce::String (section.energy) + ":"
                             + (section.currentSection ? "1" : "0") + ":"
                             + juce::String (section.tokens.size()) + ";";

    playsSignature = state->role + "|" + state->styleText + "|" + tokens + "|"
                     + juce::String (state->nudge[0]) + "," + juce::String (state->nudge[1]) + ","
                     + juce::String (state->nudge[2]) + "|" + juce::String (state->wanderSeconds)
                     + "|" + (state->tighterStyle ? "1" : "0") + "|"
                     + juce::String (state->styleLevels) + "|" + sectionsSignature + "|"
                     + state->styleClip + "|" + juce::String (state->clipWeight);

    listensSignature = current.presetLabel + "|" + current.footnote + "|" + current.listenCapNote
                       + "|" + listens;
    feelSignature = controls + "|" + juce::String (state->coarseStyle) + "|"
                    + juce::String (state->fineStyle) + "|" + (state->styleLink ? "1" : "0")
                    + "|" + (state->tighterStyle ? "1" : "0")
                    + "|" + (state->followChords ? "1" : "0")
                    + "|" + (isDetailsOpen() ? "1" : "0") + "|" + state->mirrorMode + "|"
                    + juce::String (state->timingOffsetMs) + "|" + juce::String (state->cutoff) + "|"
                    + juce::String (current.listenFirstBars) + "|" + current.headroom;
    takesSignature = current.takesTitle + "|" + takes;

    // The 12-cell strip changes with its two inputs only (U4-13).
    if (state->styleLevels != stripCellLevels || state->styleTokens != stripCellTokens)
    {
        stripCells = ui::styleStrip (state->styleTokens, state->styleLevels);
        stripCellTokens = state->styleTokens;
        stripCellLevels = state->styleLevels;
        ++counters.styleStripBuilds;
    }

    // The cheap timer guard compares these; buildCurrent is the one full read (U4-15).
    builtDocumentRevision = session.getDocumentRevision();
    builtStateRevision = session.getStateRevision();
    builtStatus = status;
    builtLiveState = current.facts.live;
    builtDetailsOpen = detailsOpen;
    builtAgentConnected = agentConnected;
    builtAgentWritable = agentWritable;
    builtBodyWidth = body.getWidth();
    builtCapturing = current.facts.capturing;
    builtCapturingTake = current.facts.capturingTake;
    builtCurrentSection = currentSectionIndex();
    builtKeyValid = true;

    return true;
}

void KomitesPlayerEditorView::Impl::refreshNow (bool timerTick)
{
    if (refreshing)
        return;

    const juce::ScopedValueSetter<bool> guard (refreshing, true);

    if (timerTick)
    {
        ++timerTicksSinceBuild;

        auto* service = session.getKomitesService();
        const auto status = service != nullptr ? service->getStatus()
                                               : KomitesEngineService::Status();
        const auto live = service != nullptr
                              ? service->getLiveState (trackIdString())
                              : KomitesEngineService::PlayerLiveState::off;

        if (timerTicksSinceBuild < kBackstopTicks && inputsUnchangedSinceBuild (status, live))
        {
            // Nothing the full rebuild reads has changed: only keep the listen meters live.
            refreshListenPeaks();
            return;
        }
    }

    timerTicksSinceBuild = 0;

    const bool active = buildCurrent();
    updateComponents();
    updateEnabled();

    const int visibleWidth = viewport.getMaximumVisibleWidth();
    const bool layoutNeeded = ! hasLayoutKey || visibleWidth != lastLayoutWidth
                              || active != lastLayoutActive
                              || playsSignature != lastPlaysSignature
                              || listensSignature != lastListensSignature
                              || feelSignature != lastFeelSignature
                              || takesSignature != lastTakesSignature;
    if (body.getWidth() > 0 && layoutNeeded) {
        lastLayoutWidth = visibleWidth;
        lastLayoutActive = active;
        hasLayoutKey = true;
        layoutBody();
    }

    if (! active)
    {
        builtKeyValid = false;

        if (wasActive || ! headerSignature.isEmpty())
        {
            body.repaint();
            view.repaint (headerBounds);
        }

        headerSignature.clear();
        wasActive = false;
        return;
    }

    wasActive = true;

    if (headerSignature != lastHeaderSignature)
    {
        lastHeaderSignature = headerSignature;
        layoutHeader();
        view.repaint (headerBounds);
    }

    if (playsSignature != lastPlaysSignature)
    {
        lastPlaysSignature = playsSignature;
        body.repaint (playsRegion);
    }

    if (listensSignature != lastListensSignature)
    {
        lastListensSignature = listensSignature;
        body.repaint (listensRegion);
        lastPeaks = current.listenPeaks;
    }
    else if (lastPeaks.size() == current.listenPeaks.size()
             && listenMeterBounds.size() == static_cast<size_t> (current.listenPeaks.size()))
    {
        for (int i = 0; i < current.listenPeaks.size(); ++i)
        {
            if (std::abs (current.listenPeaks[i] - lastPeaks[i]) > 0.002f)
            {
                body.repaint (listenMeterBounds[static_cast<size_t> (i)].expanded (px (norma::core::border::width)));
                lastPeaks.set (i, current.listenPeaks[i]);
            }
        }
    }
    else
    {
        lastPeaks = current.listenPeaks;
        body.repaint (listensRegion);
    }

    if (feelSignature != lastFeelSignature)
    {
        lastFeelSignature = feelSignature;
        body.repaint (feelRegion);
    }

    if (takesSignature != lastTakesSignature)
    {
        lastTakesSignature = takesSignature;
        body.repaint (takesRegion);
    }
}

bool KomitesPlayerEditorView::Impl::inputsUnchangedSinceBuild (
    const KomitesEngineService::Status& status,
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

    // The capture pass starts a moment after Record (the first drained block), and the
    // playhead crosses sections without any revision: both are read here too.
    if (auto* track = findTrack())
        if (auto* controller = session.getKomitesController())
        {
            const auto pass = controller->getCapturingPass (*track);

            if (pass.has_value() != builtCapturing
                || (pass.has_value() ? pass->takeNumber : 0) != builtCapturingTake)
                return false;
        }

    if (live == KomitesEngineService::PlayerLiveState::live
        && currentSectionIndex() != builtCurrentSection)
        return false;

    return live == builtLiveState
           && session.getDocumentRevision() == builtDocumentRevision
           && session.getStateRevision() == builtStateRevision
           && detailsOpen == builtDetailsOpen
           && agentConnected == builtAgentConnected
           && agentWritable == builtAgentWritable
           && body.getWidth() == builtBodyWidth;
}

int KomitesPlayerEditorView::Impl::currentSectionIndex() const
{
    if (sections.empty())
        return -1;

    auto& edit = session.getEdit();
    const double playheadBeat =
        edit.tempoSequence.toBeats (edit.getTransport().getPosition()).inBeats();

    for (size_t i = 0; i < sections.size(); ++i)
        if (playheadBeat >= sections[i].startBeat && playheadBeat < sections[i].endBeat)
            return static_cast<int> (i);

    return -1;
}

void KomitesPlayerEditorView::Impl::refreshListenPeaks()
{
    if (! current.active || current.listenRows.size() != current.listenPeaks.size())
        return;

    auto* service = session.getKomitesService();
    auto hub = service != nullptr ? service->getHub() : nullptr;

    for (int i = 0; i < current.listenRows.size(); ++i)
    {
        float peak = 0.0f;

        if (hub != nullptr)
        {
            const auto source = hub->findSource (current.listenRows[i].trackId);

            if (source >= 0)
                peak = hub->getPeak (source);
        }

        current.listenPeaks.set (i, peak);
    }

    if (lastPeaks.size() == current.listenPeaks.size()
        && listenMeterBounds.size() == static_cast<size_t> (current.listenPeaks.size()))
    {
        for (int i = 0; i < current.listenPeaks.size(); ++i)
        {
            if (std::abs (current.listenPeaks[i] - lastPeaks[i]) > 0.002f)
            {
                body.repaint (listenMeterBounds[static_cast<size_t> (i)].expanded (px (norma::core::border::width)));
                lastPeaks.set (i, current.listenPeaks[i]);
            }
        }
    }
    else
    {
        lastPeaks = current.listenPeaks;
        body.repaint (listensRegion);
    }
}

void KomitesPlayerEditorView::Impl::changeListenerCallback (juce::ChangeBroadcaster*)
{
    refreshNow();
}

//==================================================================================================
void KomitesPlayerEditorView::Impl::updateComponents()
{
    const bool active = current.active;
    const juce::String liveText = current.monitoring ? "Live on" : "Live off";

    if (liveToggle.getButtonText() != liveText)
        liveToggle.setButtonText (liveText);

    if (liveToggle.getToggleState() != current.monitoring)
        liveToggle.setToggleState (current.monitoring, juce::dontSendNotification);

    if (! active)
    {
        for (auto& row : sectionRows)
        {
            row->editor.setVisible (false);
            row->energyButton.setVisible (false);
            row->tacetButton.setVisible (false);
        }

        clipDrop.setVisible (false);
        removeClipButton.setVisible (false);
        clipWeightSlider.setVisible (false);
        askButton.setEnabled (false);
        askButton.setTooltip ("This player was removed.");
        return;
    }

    const auto& theme = laf.theme();

    auto styleSegment = [this, &theme] (juce::TextButton& button, bool on)
    {
        if (button.getToggleState() == on && ! coloursDirty)
            return;

        // Selected segments use the accent fill, as New Tracks and the settings page do.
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

    for (size_t i = 0; i < roleButtons.size(); ++i)
        styleSegment (roleButtons[i], ui::roleHas (current.state.role, static_cast<ui::RoleToggle> (i)));

    styleSegment (freezeButton, current.frozen);

    if (! styleEditor.hasKeyboardFocus (true) && styleEditor.getText() != current.state.styleText)
        styleEditor.setText (current.state.styleText, false);

    const auto chips = ui::styleChips (current.state.role);

    for (size_t i = 0; i < chipButtons.size(); ++i)
    {
        const bool shown = static_cast<int> (i) < chips.size();
        const auto label = shown ? chips[static_cast<int> (i)].label : juce::String();
        chipPrompts[i] = shown ? chips[static_cast<int> (i)].prompt : juce::String();

        if (chipButtons[i].isVisible() != shown)
            chipButtons[i].setVisible (shown);

        if (shown && chipButtons[i].getButtonText() != label)
            chipButtons[i].setButtonText (label);
    }

    const std::array<ui::Wander, 3> wanders { ui::Wander::off, ui::Wander::slow, ui::Wander::fast };

    for (size_t i = 0; i < wanderButtons.size(); ++i)
        styleSegment (wanderButtons[i], current.wander == wanders[i]);

    if (listenPresetButton.getButtonText() != current.presetLabel)
        listenPresetButton.setButtonText (current.presetLabel);

    while (listenChecks.size() < current.listenRows.size())
    {
        const int index = listenChecks.size();
        auto* check = listenChecks.add (new juce::ToggleButton());
        check->onClick = [this, index]
        {
            if (index >= 0 && index < current.listenRows.size())
                applyListenToggle (current.listenRows[index].trackId);
        };
        body.addAndMakeVisible (check);
    }

    for (int i = 0; i < listenChecks.size(); ++i)
    {
        auto* check = listenChecks[i];

        if (i >= current.listenRows.size())
        {
            if (check->isVisible())
                check->setVisible (false);

            continue;
        }

        const auto& row = current.listenRows[i];
        const auto tip = row.note.isNotEmpty() ? row.note : row.name;

        if (! check->isVisible())
            check->setVisible (true);

        if (check->getButtonText() != row.name)
            check->setButtonText (row.name);

        if (check->getToggleState() != row.on)
            check->setToggleState (row.on, juce::dontSendNotification);

        if (check->getTooltip() != tip)
            check->setTooltip (tip);
    }

    for (auto& row : controlRows)
    {
        if (row.dragging)
            continue;

        const auto percent = ui::toPercent (row.control, ui::getValue (current.state, row.control));

        if (std::abs (row.slider.getValue() - static_cast<double> (percent)) > 1.0e-6)
            row.slider.setValue (percent, juce::dontSendNotification);
    }

    if (! fineDragging)
    {
        const auto percent = ui::toPercent (ui::Control::tightness, current.state.fineStyle);

        if (std::abs (fineSlider.getValue() - static_cast<double> (percent)) > 1.0e-6)
            fineSlider.setValue (percent, juce::dontSendNotification);
    }

    if (tighterToggle.getToggleState() != current.state.tighterStyle)
        tighterToggle.setToggleState (current.state.tighterStyle, juce::dontSendNotification);

    if (followChordsToggle.getToggleState() != current.state.followChords)
        followChordsToggle.setToggleState (current.state.followChords, juce::dontSendNotification);

    if (linkToggle.getToggleState() != current.state.styleLink)
        linkToggle.setToggleState (current.state.styleLink, juce::dontSendNotification);

    const auto detailsText = isDetailsOpen() ? "Details " + glyphChevronDown()
                                             : "Details " + glyphChevronRight();

    if (detailsButton.getButtonText() != detailsText)
        detailsButton.setButtonText (detailsText);

    static constexpr int bars[] { 0, 1, 2, 4 };

    for (size_t i = 0; i < listenFirstButtons.size(); ++i)
        styleSegment (listenFirstButtons[i], current.listenFirstBars == bars[i]);

    for (size_t i = 0; i < mirrorModeButtons.size(); ++i)
        styleSegment (mirrorModeButtons[i],
                      (i == 0 && current.state.mirrorMode != "classic")
                          || (i == 1 && current.state.mirrorMode == "classic"));

    coloursDirty = false;

    const auto& strip = stripCells;

    for (size_t i = 0; i < stripAreas.size(); ++i)
    {
        const auto& cell = strip[i];
        juce::String tip = "Level " + juce::String (static_cast<int> (i) + 1) + separator();

        if (cell.token >= 0)
            tip += "token " + juce::String (cell.token);
        else
            tip += "not embedded";

        stripAreas[i].setTip (tip);
    }

    badgeArea.setTip (current.badge.tooltip);

    {
        const auto reason = askBlockReason();

        if (askButton.isEnabled() != reason.isEmpty())
            askButton.setEnabled (reason.isEmpty());

        if (askButton.getTooltip() != reason)
            askButton.setTooltip (reason);
    }

    updateSectionRows();
    updateClipWidgets();
}

void KomitesPlayerEditorView::Impl::updateSectionRows()
{
    const auto& theme = laf.theme();
    bool structureChanged = sectionRows.size() != sections.size();

    if (! structureChanged)
    {
        for (size_t i = 0; i < sections.size(); ++i)
        {
            if (sectionRows[i]->markerId != sections[i].markerId)
            {
                structureChanged = true;
                break;
            }
        }
    }

    if (structureChanged)
    {
        sectionRows.clear();

        for (const auto& info : sections)
        {
            auto row = std::make_unique<SectionRow>();
            row->markerId = info.markerId;

            row->editor.setMultiLine (false);
            row->editor.setReturnKeyStartsNewLine (false);
            row->editor.setSelectAllWhenFocused (true);
            // Rows are compact: the label face, not the large one of the player's own style field.
            row->editor.setFont (laf.makeFont (norma::core::text::label));
            row->editor.setJustification (juce::Justification::centredLeft);
            row->editor.setTextToShowWhenEmpty ("Player's style",
                                                NormaLookAndFeel::colour (theme.text_tertiary));
            row->editor.setTooltip ("This section's style");
            row->editor.onReturnKey = [this, raw = row.get()]
            {
                applySectionStyle (raw->markerId, raw->editor.getText().trim());
            };
            row->editor.onFocusLost = [this, raw = row.get()]
            {
                applySectionStyle (raw->markerId, raw->editor.getText().trim());
            };

            row->energyButton.setClickingTogglesState (false);
            row->energyButton.setTooltip ("Low plays sparser and softer, High busier and a little "
                                          "louder. Auto picks from the section's name.");
            row->energyButton.onClick = [this, raw = row.get()]
            {
                showSectionEnergyMenu (raw->markerId, raw->energyButton);
            };

            row->tacetButton.setClickingTogglesState (true);
            row->tacetButton.setTooltip ("Silent in this section");
            row->tacetButton.onClick = [this, raw = row.get()]
            {
                applySectionTacet (raw->markerId, raw->tacetButton.getToggleState());
            };

            body.addAndMakeVisible (row->editor);
            body.addAndMakeVisible (row->energyButton);
            body.addAndMakeVisible (row->tacetButton);
            sectionRows.push_back (std::move (row));
        }
    }

    for (size_t i = 0; i < sectionRows.size() && i < sections.size(); ++i)
    {
        auto& row = *sectionRows[i];
        const auto& info = sections[i];

        if (row.editor.isVisible() != true)
            row.editor.setVisible (true);

        if (row.energyButton.isVisible() != true)
            row.energyButton.setVisible (true);

        if (row.tacetButton.isVisible() != true)
            row.tacetButton.setVisible (true);

        if (! row.editor.hasKeyboardFocus (true) && row.editor.getText() != info.styleText)
        {
            row.editor.setText (info.styleText, false);
            row.editor.applyFontToAllText (laf.makeFont (norma::core::text::label));
            row.editor.moveCaretToTop (false);
        }

        const auto energyText = ui::energyButtonText (info.energy, info.name);

        if (row.energyButton.getButtonText() != energyText)
            row.energyButton.setButtonText (energyText);

        if (row.tacetButton.getToggleState() != info.tacet)
            row.tacetButton.setToggleState (info.tacet, juce::dontSendNotification);

        const bool on = info.tacet;
        row.tacetButton.setColour (juce::TextButton::buttonColourId,
                                   NormaLookAndFeel::colour (on ? theme.accent_fill : theme.surface_base));
        row.tacetButton.setColour (juce::TextButton::buttonOnColourId,
                                   NormaLookAndFeel::colour (theme.accent_fill));
        row.tacetButton.setColour (juce::TextButton::textColourOffId,
                                   NormaLookAndFeel::colour (on ? theme.accent_onFill : theme.text_secondary));
        row.tacetButton.setColour (juce::TextButton::textColourOnId,
                                   NormaLookAndFeel::colour (theme.accent_onFill));
    }
}

void KomitesPlayerEditorView::Impl::updateClipWidgets()
{
    const bool hasClip = current.state.styleClip.isNotEmpty();

    if (clipDrop.isVisible() != true)
        clipDrop.setVisible (true);

    if (removeClipButton.isVisible() != hasClip)
        removeClipButton.setVisible (hasClip);

    if (clipWeightSlider.isVisible() != hasClip)
        clipWeightSlider.setVisible (hasClip);

    if (! clipWeightDragging
        && std::abs (static_cast<float> (clipWeightSlider.getValue())
                     - current.state.clipWeight) > 1.0e-4f)
    {
        clipWeightSlider.setValue (current.state.clipWeight, juce::dontSendNotification);
    }
}

void KomitesPlayerEditorView::Impl::updateEnabled()
{
    const bool active = current.active;
    const bool hasTakes = current.facts.takeCount > 0;
    const bool canKeepPass = current.canKeepPass;
    const int enabledSignature = (active ? 1 : 0) | (current.frozen ? 2 : 0) | (hasTakes ? 4 : 0)
                                 | (canKeepPass ? 8 : 0);

    // refreshNow runs at 15 Hz: touch the buttons only when one of the inputs changed.
    if (enabledSignature == lastEnabledSignature)
        return;

    lastEnabledSignature = enabledSignature;
    body.setEnabled (active);
    liveToggle.setEnabled (active && ! current.frozen);
    freshButton.setEnabled (active);
    savePresetButton.setEnabled (false);

    convertButton.setEnabled (active && hasTakes);
    keepLastButton.setEnabled (active && canKeepPass);
    freezeButton.setEnabled (active);
    clipDrop.setEnabled (active);

    if (! active)
    {
        liveToggle.setTooltip ("This player was removed.");
        convertButton.setTooltip ("This player was removed.");
        keepLastButton.setTooltip ("This player was removed.");
        freezeButton.setTooltip ("This player was removed.");
        return;
    }

    liveToggle.setTooltip (current.frozen ? "Frozen: unfreeze to play live" : juce::String());
    convertButton.setTooltip (hasTakes ? "Make a MIDI track from the selected take"
                                       : "Keep a take first");
    keepLastButton.setTooltip (canKeepPass ? "Keep the last pass as a take"
                                          : "Nothing played yet");
    freezeButton.setTooltip (current.frozen ? "Unfreeze this player and let it play live"
                                            : "Render this player to audio and stop it going live");
}

//==================================================================================================
void KomitesPlayerEditorView::Impl::bodyMouseUp (const juce::MouseEvent& e)
{
    if (! current.active)
        return;

    for (size_t i = 0; i < takeRowBounds.size() && i < current.takeHits.size(); ++i)
    {
        if (! takeRowBounds[i].contains (e.getPosition()))
            continue;

        auto* track = findTrack();

        if (track == nullptr)
            return;

        const auto& hit = current.takeHits[i];

        if (hit.takeIndex >= 0)
            session.getProjectController().selectActiveTake (*track, hit.folderId, hit.takeIndex);

        refreshNow();
        notifyChanged();
        return;
    }
}

//==================================================================================================
void KomitesPlayerEditorView::Impl::keepLastNow (juce::String* errorOut)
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

    juce::String folderId;
    int takeIndex = -1;

    if (controller->keepLast (*track, error, &folderId, &takeIndex))
    {
        refreshNow();
        notifyChanged();

        if (view.onTakeKept != nullptr)
            view.onTakeKept (folderId, takeIndex);
    }
    else if (errorOut != nullptr)
    {
        *errorOut = error;
    }
}

bool KomitesPlayerEditorView::Impl::clickKeepLast (juce::String& error)
{
    const auto before = current.takeRows.size();
    juce::String localError;
    keepLastNow (&localError);

    if (localError.isNotEmpty() || current.takeRows.size() == before)
    {
        error = localError.isNotEmpty() ? localError : "No pass to keep";
        return false;
    }

    error.clear();
    return true;
}

//==================================================================================================
juce::String KomitesPlayerEditorView::Impl::convertErrorText (const juce::String& error)
{
    if (error == "no_takes")
        return "Keep a take first.";

    if (error == "not_a_player")
        return "This track is not a Komites player.";

    if (error == "not_ready")
        return "Open a project first.";

    if (error.isNotEmpty() && ! error.containsChar ('_') && ! error.startsWith ("This player"))
        return "The take could not be turned into MIDI: " + error;

    return error.startsWith ("This player") ? error : juce::String ("The take could not be turned into MIDI.");
}

juce::String KomitesPlayerEditorView::Impl::keepLastErrorText (const juce::String& error)
{
    if (error == "nothing_played")
        return "Nothing played yet.";

    if (error == "could_not_write")
        return "The pass could not be kept.";

    if (error == "not_ready")
        return "Open a project first.";

    return error;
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
            *errorOut = error.isNotEmpty() ? error : "The take could not be turned into MIDI.";

        return;
    }

    const auto count = countMidiNotes (midiTrackId);
    const auto notice = "Made " + current.name + " MIDI from take " + juce::String (takeNumber > 0 ? takeNumber : 1)
                        + ": " + juce::String (count) + (count == 1 ? " note" : " notes");

    refreshNow();
    notifyChanged();

    if (view.onNotice != nullptr)
        view.onNotice (notice);

    if (errorOut != nullptr)
        errorOut->clear();
}

void KomitesPlayerEditorView::Impl::freezeNow()
{
    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr || ! current.active)
        return;

    // The main window renders in the background; freezing here would hold the message thread
    // for the whole render. Unfreezing is quick, and tests without a window freeze in place.
    if (! current.frozen && view.onFreezeRequested != nullptr)
    {
        view.onFreezeRequested (trackId.toString());
        refreshNow();
        return;
    }

    auto args = juce::var (new juce::DynamicObject());
    args.getDynamicObject()->setProperty ("trackId", trackId.toString());
    args.getDynamicObject()->setProperty ("on", ! current.frozen);

    const auto reply = controller->applyCommand ("live.freeze", args);
    auto* object = reply.getDynamicObject();

    if (object == nullptr || ! (bool) object->getProperty ("ok"))
    {
        if (view.onNotice != nullptr)
            view.onNotice (object != nullptr && object->getProperty ("message").toString().isNotEmpty()
                               ? object->getProperty ("message").toString()
                               : juce::String ("The player could not be frozen."));
    }

    refreshNow();
    notifyChanged();
}

//==================================================================================================
void KomitesPlayerEditorView::Impl::setDetailsOpen (bool open)
{
    if (isDetailsOpen() == open)
        return;

    detailsOpen = open;
    refreshNow();
    body.repaint();
    notifyChanged();
}

//==================================================================================================
// Layout
//==================================================================================================
void KomitesPlayerEditorView::Impl::layoutHeader()
{
    const int barHeight = px (norma::core::size::bar);
    const int buttonHeight = px (norma::core::size::controlSm);
    const int pad = px (norma::core::space::s16);

    headerBounds = view.getLocalBounds().removeFromTop (barHeight);
    headerRuleBounds = { 0, juce::jmax (0, barHeight - px (norma::core::border::width)),
                         view.getWidth(), px (norma::core::border::width) };

    auto area = headerBounds.reduced (pad, 0);

    auto place = [buttonHeight] (juce::Rectangle<int> r)
    {
        return r.withSizeKeepingCentre (r.getWidth(), juce::jmin (buttonHeight, r.getHeight()));
    };

    liveToggle.setBounds (place (area.removeFromRight (px (norma::core::space::s16 * 4.75f))));
    area.removeFromRight (px (norma::core::space::s8));
    freshButton.setBounds (place (area.removeFromRight (px (norma::core::space::s16 * 5.5f))));
    area.removeFromRight (px (norma::core::space::s8));
    askButton.setBounds (place (area.removeFromRight (px (norma::core::space::s16 * 10.5f))));
    area.removeFromRight (pad);

    // Each part takes its text's width (the name and style line at most a third each), so the
    // separators sit between words and the badge hugs its word.
    auto textWidth = [] (const juce::Font& font, const juce::String& text)
    {
        return static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, text)));
    };
    const int sepW = px (norma::core::space::s16);
    const int badgePad = px (norma::core::space::s6);
    const int third = area.getWidth() / 3;

    nameBounds = place (area.removeFromLeft (juce::jmin (third, textWidth (laf.makeFont (norma::core::text::heading), current.name) + 1)));
    headerSeparatorBounds[0] = place (area.removeFromLeft (sepW));
    styleBounds = place (area.removeFromLeft (juce::jmin (third, textWidth (laf.makeFont (norma::core::text::label), current.styleLine) + 1)));
    headerSeparatorBounds[1] = place (area.removeFromLeft (sepW));
    badgeBounds = place (area.removeFromLeft (juce::jmin (area.getWidth(), textWidth (laf.makeFont (norma::core::text::label), current.badge.full()) + 2 * badgePad + 1)));
    headerSeparatorBounds[2] = place (area.removeFromLeft (sepW));
    headroomBounds = place (area);
    badgeArea.setBounds (badgeBounds);
}

void KomitesPlayerEditorView::Impl::layoutBody()
{
    ++counters.layoutBodyCalls;
    const int pad = px (norma::core::space::s16);
    const int gap = px (norma::core::space::s16);
    // The three columns shrink to 80% of their width before the pane scrolls sideways, so a
    // 1280 px window (about 1040 px of pane beside the Inspector) shows Feel whole.
    const int minWidth = px (norma::core::space::s16 * 59.0f); // 944 px
    int width = juce::jmax (minWidth, viewport.getMaximumVisibleWidth());
    const bool wide = width >= px (norma::core::space::s16 * 80.0f); // 1280 px

    if (wide)
        width = juce::jmax (width, px (norma::core::space::s16 * 81.25f)); // 1300 px

    const int naturalPlays = px (norma::core::space::s16 * 25.0f);   // 400 px
    const int naturalListens = px (norma::core::space::s16 * 21.25f); // 340 px
    const int naturalFeel = px (norma::core::space::s16 * 20.0f);     // 320 px
    const int columnRoom = width - 2 * pad - 2 * gap;
    const float columnScale = wide ? 1.0f
                                   : juce::jlimit (0.8f, 1.0f, (float) columnRoom
                                                                   / (float) (naturalPlays + naturalListens + naturalFeel));
    const int playsWidth = juce::roundToInt ((float) naturalPlays * columnScale);
    const int listensWidth = juce::roundToInt ((float) naturalListens * columnScale);
    const int feelWidth = juce::roundToInt ((float) naturalFeel * columnScale);

    int x = pad;
    const int top = pad;
    const int contentRight = width - pad;

    playsRegion = { x, top, playsWidth, 0 };
    x += playsWidth + gap;
    listensRegion = { x, top, listensWidth, 0 };
    x += listensWidth + gap;

    const int feelX = x;
    const int laidOutFeelWidth = wide ? feelWidth : juce::jmax (feelWidth, contentRight - feelX);
    feelRegion = { feelX, top, laidOutFeelWidth, 0 };

    layoutPlays();
    layoutListens();
    const int feelBottom = layoutFeel();

    if (wide)
        takesRegion = { feelX + laidOutFeelWidth + gap, top,
                        juce::jmax (px (norma::core::space::s16 * 10), contentRight - (feelX + laidOutFeelWidth + gap)), 0 };
    else
        takesRegion = { feelX, feelBottom + gap, laidOutFeelWidth, 0 };

    layoutTakes();

    const int bottom = juce::jmax (juce::jmax (playsRegion.getBottom(), listensRegion.getBottom()),
                                   juce::jmax (feelRegion.getBottom(), takesRegion.getBottom()));
    const int contentHeight = bottom + pad;
    const int targetHeight = juce::jmax (contentHeight, viewport.getHeight());

    if (body.getWidth() != width || body.getHeight() != targetHeight)
        body.setSize (width, targetHeight);
}

void KomitesPlayerEditorView::Impl::layoutControlRow (ControlRow& row, int x, int width, int& y)
{
    const int labelHeight = px (norma::core::text::meta.lineHeight);
    row.labelBounds = { x, y, width / 2, labelHeight };
    row.valueBounds = { x + width / 2, y, width / 2, labelHeight };
    y += labelHeight + px (norma::core::space::s2);
    row.sliderBounds = { x, y, width, px (norma::core::size::controlSm) };
    row.slider.setBounds (row.sliderBounds);
    y += row.sliderBounds.getHeight() + px (norma::core::space::s4);
    row.descriptionBounds = { x, y, width, labelHeight };
    y += labelHeight + px (norma::core::space::s8);
}

void KomitesPlayerEditorView::Impl::rebuildDropDashedPath()
{
    const auto well = dropBounds.toFloat();
    juce::Path wellPath;
    wellPath.addRoundedRectangle (well, norma::core::radius::sm);
    dropDashedPath.clear();
    const float dashes[] { norma::core::space::s4, norma::core::space::s4 };
    juce::PathStrokeType (norma::core::border::width)
        .createDashedStroke (dropDashedPath, wellPath, dashes, 2);
    dropDashedPathBounds = dropBounds;
    ++counters.dropPathBuilds;
}

void KomitesPlayerEditorView::Impl::layoutPlays()
{
    auto area = playsRegion;
    const int x = area.getX();
    const int width = area.getWidth();
    int y = area.getY();
    const int labelHeight = px (norma::core::text::meta.lineHeight);
    const int controlHeight = px (norma::core::size::controlSm);

    playsLabelBounds = { x, y, width, labelHeight };
    y += labelHeight + px (norma::core::space::s8);

    roleRowBounds = { x, y, width, controlHeight };
    const int roleGap = px (norma::core::space::s4);
    const int roleWidth = juce::jmax (px (norma::core::space::s16 * 2), (width - 3 * roleGap) / 4);

    for (size_t i = 0; i < roleButtons.size(); ++i)
    {
        roleBounds[i] = { x + static_cast<int> (i) * (roleWidth + roleGap), y, roleWidth, controlHeight };
        roleButtons[i].setBounds (roleBounds[i]);
    }

    y += controlHeight + px (norma::core::space::s12);

    styleLabelBounds = { x, y, width, labelHeight };
    y += labelHeight + px (norma::core::space::s4);
    styleEditorBounds = { x, y, width, px (norma::core::size::controlMd) };
    styleEditor.setBounds (styleEditorBounds);
    y += styleEditorBounds.getHeight() + px (norma::core::space::s6);

    chipsRowBounds = { x, y, width, controlHeight };
    const int chipGap = px (norma::core::space::s4);
    const int chipWidth = juce::jmax (px (norma::core::space::s16 * 2), (width - 4 * chipGap) / 5);

    for (size_t i = 0; i < chipButtons.size(); ++i)
    {
        chipBounds[i] = { x + static_cast<int> (i) * (chipWidth + chipGap), y, chipWidth, controlHeight };
        chipButtons[i].setBounds (chipBounds[i]);
    }

    y += controlHeight + px (norma::core::space::s8);

    dropBounds = { x, y, width, px (norma::core::size::controlMd) };
    clipDrop.setBounds (dropBounds);

    if (dropBounds != dropDashedPathBounds)
        rebuildDropDashedPath();
    auto wellInner = dropBounds.reduced (px (norma::core::space::s4), 0);
    clipRemoveBounds = wellInner.removeFromRight (px (norma::core::space::s20));
    removeClipButton.setBounds (clipRemoveBounds);
    y += dropBounds.getHeight() + px (norma::core::space::s4);

    if (current.state.styleClip.isNotEmpty())
    {
        clipWeightLabelBounds = { x, y, width, labelHeight };
        y += labelHeight + px (norma::core::space::s2);
        clipWeightSliderBounds = { x, y, width, controlHeight };
        clipWeightSlider.setBounds (clipWeightSliderBounds);
        y += clipWeightSliderBounds.getHeight() + px (norma::core::space::s8);
    }
    else
    {
        clipWeightLabelBounds = {};
        clipWeightSliderBounds = {};
        clipWeightSlider.setBounds ({});
        y += px (norma::core::space::s8);
    }

    nudgeLabelBounds = { x, y, width, labelHeight };
    y += labelHeight + px (norma::core::space::s4);
    nudgeRowBounds = { x, y, width, controlHeight };

    const int groupGap = px (norma::core::space::s8);
    const int diceWidth = px (norma::core::space::s16 * 2.5f);
    const int groupWidth = juce::jmax (px (norma::core::space::s16 * 5), (width - 2 * groupGap - diceWidth) / 3);

    for (size_t i = 0; i < 3; ++i)
    {
        auto group = juce::Rectangle<int> (x + static_cast<int> (i) * (groupWidth + groupGap), y,
                                           groupWidth, controlHeight);
        nudgeNameBounds[i] = group.removeFromLeft (px (norma::core::space::s16 * 2.5f));
        nudgeMinus[i].setBounds (group.removeFromLeft (px (norma::core::space::s20)));
        nudgePlus[i].setBounds (group.removeFromRight (px (norma::core::space::s20)));
        nudgeValueBounds[i] = group;
    }

    diceBounds = { x + width - diceWidth, y, diceWidth, controlHeight };
    nudgeRoll.setBounds (diceBounds);
    y += controlHeight + px (norma::core::space::s12);

    wanderLabelBounds = { x, y, width, labelHeight };
    y += labelHeight + px (norma::core::space::s4);
    wanderRowBounds = { x, y, width, controlHeight };
    const int wanderWidth = juce::jmax (px (norma::core::space::s16 * 2), (width - 2 * chipGap) / 3);

    for (size_t i = 0; i < wanderButtons.size(); ++i)
    {
        wanderButtons[i].setBounds (x + static_cast<int> (i) * (wanderWidth + chipGap), y,
                                    wanderWidth, controlHeight);
    }

    y += controlHeight + px (norma::core::space::s12);

    // Sections, under Wander; the list is absent when the project has none.
    sectionsLabelBounds = {};

    if (! sections.empty())
    {
        sectionsLabelBounds = { x, y, width, labelHeight };
        y += labelHeight + px (norma::core::space::s4);

        const int rowGap = px (norma::core::space::s4);
        const int tacetWidth = px (norma::core::space::s16 * 3.5f);
        const int energyWidth = px (norma::core::space::s16 * 6.5f);
        // Name and bar range share a fixed column; the style field takes the rest.
        const int nameColumnWidth = px (norma::core::space::s48 * 2.0f);

        for (size_t i = 0; i < sectionRows.size() && i < sections.size(); ++i)
        {
            auto& row = *sectionRows[i];
            row.rowBounds = { x, y, width, px (norma::core::size::controlMd) };
            auto inner = row.rowBounds.reduced (px (norma::core::space::s4), 0);
            row.tacetBounds = inner.removeFromRight (tacetWidth);
            inner.removeFromRight (rowGap);
            row.energyBounds = inner.removeFromRight (energyWidth);
            row.nameBounds = inner.removeFromLeft (juce::jmin (nameColumnWidth, inner.getWidth() / 2));
            row.editorBounds = inner.withTrimmedLeft (rowGap * 2).withTrimmedRight (rowGap);
            row.editor.setBounds (row.editorBounds);
            row.energyButton.setBounds (row.energyBounds);
            row.tacetButton.setBounds (row.tacetBounds);
            y += row.rowBounds.getHeight() + rowGap;
        }

        y += px (norma::core::space::s8);
    }
    else
    {
        for (auto& row : sectionRows)
        {
            row->rowBounds = {};
            row->nameBounds = {};
            row->editorBounds = {};
            row->energyBounds = {};
            row->tacetBounds = {};
            row->editor.setBounds ({});
            row->energyButton.setBounds ({});
            row->tacetButton.setBounds ({});
        }
    }

    saveBounds = { x, y, px (norma::core::space::s16 * 9), controlHeight };
    savePresetButton.setBounds (saveBounds);
    y += controlHeight + px (norma::core::space::s12);

    stripLabelBounds = { x, y, width, labelHeight };
    y += labelHeight + px (norma::core::space::s4);
    stripBounds = { x, y, width, controlHeight };

    const int cellGap = px (norma::core::space::s2);
    const int cellWidth = juce::jmax (px (norma::core::space::s6), (width - 11 * cellGap) / 12);

    for (size_t i = 0; i < stripCellBounds.size(); ++i)
    {
        stripCellBounds[i] = { x + static_cast<int> (i) * (cellWidth + cellGap), y, cellWidth, controlHeight };
        stripAreas[i].setBounds (stripCellBounds[i]);
    }

    y += controlHeight;
    playsRegion.setBottom (y);
}

void KomitesPlayerEditorView::Impl::layoutListens()
{
    auto area = listensRegion;
    const int x = area.getX();
    const int width = area.getWidth();
    int y = area.getY();
    const int labelHeight = px (norma::core::text::meta.lineHeight);
    const int controlHeight = px (norma::core::size::controlSm);

    listensLabelBounds = { x, y, width - px (norma::core::space::s16 * 8), labelHeight };

    listensPresetBounds = { x + width - px (norma::core::space::s16 * 8.5f), y,
                            px (norma::core::space::s16 * 8.5f), controlHeight };
    listenPresetButton.setBounds (listensPresetBounds);
    y += controlHeight + px (norma::core::space::s8);

    const int rowHeight = px (norma::core::space::s48 * 0.625f); // 30 px
    const int meterWidth = px (norma::core::space::s16 * 3.75f); // 60 px
    const int noteWidth = px (norma::core::space::s16 * 4.5f);   // 72 px
    const int rowGap = px (norma::core::space::s8);

    listenRowBounds.clear();
    listenNoteBounds.clear();
    listenMeterBounds.clear();

    for (int i = 0; i < current.listenRows.size(); ++i)
    {
        auto row = juce::Rectangle<int> (x, y, width, rowHeight);
        auto checkArea = row;

        if (checkArea.getWidth() > meterWidth + noteWidth + 2 * rowGap)
            checkArea.setWidth (checkArea.getWidth() - meterWidth - noteWidth - 2 * rowGap);

        if (i < listenChecks.size())
            listenChecks[i]->setBounds (checkArea.withHeight (rowHeight));

        listenRowBounds.push_back (row);
        listenNoteBounds.push_back ({ checkArea.getRight() + rowGap, y, noteWidth, rowHeight });
        listenMeterBounds.push_back ({ row.getRight() - meterWidth, y + (rowHeight - px (norma::core::space::s8)) / 2,
                                       meterWidth, px (norma::core::space::s8) });
        y += rowHeight;
    }

    y += px (norma::core::space::s8);
    listenFootnoteBounds = { x, y, width, labelHeight * 2 };
    y += listenFootnoteBounds.getHeight();

    if (current.listenCapNote.isNotEmpty())
    {
        listenCapNoteBounds = { x, y, width, labelHeight };
        y += listenCapNoteBounds.getHeight();
    }
    else
    {
        listenCapNoteBounds = {};
    }

    listensRegion.setBottom (y);
}

int KomitesPlayerEditorView::Impl::layoutFeel()
{
    auto area = feelRegion;
    const int x = area.getX();
    const int width = area.getWidth();
    int y = area.getY();
    const int labelHeight = px (norma::core::text::meta.lineHeight);
    const int controlHeight = px (norma::core::size::controlSm);

    feelLabelBounds = { x, y, width, labelHeight };
    y += labelHeight + px (norma::core::space::s8);

    const std::array<ui::Control, 5> mainControls { ui::Control::follow, ui::Control::style,
                                                     ui::Control::variation, ui::Control::mirror,
                                                     ui::Control::interact };

    for (auto control : mainControls)
        for (auto& row : controlRows)
            if (row.control == control)
                layoutControlRow (row, x, width, y);

    const int toggleGap = px (norma::core::space::s8);
    const int toggleWidth = juce::jmax (px (norma::core::space::s16 * 2),
                                        (width - toggleGap) / 2);
    tighterBounds = { x, y, toggleWidth, controlHeight };
    followChordsBounds = { x + width - toggleWidth, y, toggleWidth, controlHeight };
    tighterToggle.setBounds (tighterBounds);
    followChordsToggle.setBounds (followChordsBounds);
    y += controlHeight + px (norma::core::space::s8);

    for (auto& row : controlRows)
        if (row.control == ui::Control::styleDetail)
            layoutControlRow (row, x, width, y);

    listenFirstLabelBounds = { x, y, width, labelHeight };
    y += labelHeight + px (norma::core::space::s4);
    const int firstGap = px (norma::core::space::s4);
    const int firstWidth = juce::jmax (px (norma::core::space::s16 * 2), (width - 3 * firstGap) / 4);

    for (size_t i = 0; i < listenFirstButtons.size(); ++i)
    {
        listenFirstBounds[i] = { x + static_cast<int> (i) * (firstWidth + firstGap), y, firstWidth, controlHeight };
        listenFirstButtons[i].setBounds (listenFirstBounds[i]);
    }

    y += controlHeight + px (norma::core::space::s8);

    detailsToggleBounds = { x, y, width, controlHeight };
    detailsButton.setBounds (detailsToggleBounds);
    y += controlHeight;

    if (isDetailsOpen())
    {
        y += px (norma::core::space::s8);
        detailsRuleBounds = { x, y, width, px (norma::core::border::width) };
        y += px (norma::core::space::s8) + px (norma::core::border::width);
        detailsTitleBounds = { x, y, width, labelHeight };
        y += labelHeight + px (norma::core::space::s4);

        for (auto& row : controlRows)
        {
            if (row.control == ui::Control::roleStrength || row.control == ui::Control::range
                || row.control == ui::Control::tightness)
            {
                layoutControlRow (row, x, width, y);

                if (row.control == ui::Control::tightness)
                {
                    linkToggleBounds = { row.labelBounds.getRight(), row.labelBounds.getY(),
                                         px (norma::core::space::s16 * 3.5f), labelHeight };
                    linkToggle.setBounds (linkToggleBounds);
                }
            }
        }

        if (! current.state.styleLink)
        {
            fineLabelBounds = { x, y, width / 2, labelHeight };
            fineValueBounds = { x + width / 2, y, width / 2, labelHeight };
            y += labelHeight + px (norma::core::space::s2);
            fineSliderBounds = { x, y, width, px (norma::core::size::controlSm) };
            fineSlider.setBounds (fineSliderBounds);
            y += fineSliderBounds.getHeight() + px (norma::core::space::s8);
        }
        else
        {
            fineLabelBounds = {};
            fineValueBounds = {};
            fineSliderBounds = {};
            fineSlider.setBounds (fineSliderBounds);
        }

        const int splitHeight = controlHeight;
        cutoffLabelBounds = { x, y, px (norma::core::space::s16 * 5), labelHeight };
        cutoffMinusBounds = { x + px (norma::core::space::s16 * 5), y,
                              px (norma::core::space::s20), splitHeight };
        cutoffValueBounds = { cutoffMinusBounds.getRight(), y,
                              px (norma::core::space::s16 * 2), splitHeight };
        cutoffPlusBounds = { cutoffValueBounds.getRight(), y, px (norma::core::space::s20), splitHeight };
        cutoffMinus.setBounds (cutoffMinusBounds);
        cutoffPlus.setBounds (cutoffPlusBounds);
        y += splitHeight + px (norma::core::space::s4);

        for (auto& row : controlRows)
            if (row.control == ui::Control::memory)
                layoutControlRow (row, x, width, y);

        mirrorLabelBounds = { x, y, width / 3, labelHeight + px (norma::core::space::s4) };
        const int mirrorWidth = juce::jmax (px (norma::core::space::s16 * 2.5f),
                                            (width - mirrorLabelBounds.getWidth() - firstGap) / 2);
        mirrorModeBounds[0] = { x + width - 2 * mirrorWidth - firstGap, y, mirrorWidth, controlHeight };
        mirrorModeBounds[1] = { x + width - mirrorWidth, y, mirrorWidth, controlHeight };
        mirrorModeButtons[0].setBounds (mirrorModeBounds[0]);
        mirrorModeButtons[1].setBounds (mirrorModeBounds[1]);
        y += controlHeight + px (norma::core::space::s8);

        timingLabelBounds = { x, y, px (norma::core::space::s16 * 5), labelHeight };
        timingMinusBounds = { x + px (norma::core::space::s16 * 5), y,
                              px (norma::core::space::s20), controlHeight };
        timingValueBounds = { timingMinusBounds.getRight(), y,
                              px (norma::core::space::s16 * 3), controlHeight };
        timingPlusBounds = { timingValueBounds.getRight(), y, px (norma::core::space::s20), controlHeight };
        timingMinus.setBounds (timingMinusBounds);
        timingPlus.setBounds (timingPlusBounds);
        y += controlHeight + px (norma::core::space::s8);

        detailsHeadroomBounds = { x, y, width, labelHeight };
        y += labelHeight + px (norma::core::space::s8);

        resetFeelBounds = { x, y, px (norma::core::space::s16 * 6.5f), controlHeight };
        resetFeelButton.setBounds (resetFeelBounds);
        y += controlHeight;
    }
    else
    {
        detailsRuleBounds = {};
        detailsTitleBounds = {};
        linkToggleBounds = {};
        fineLabelBounds = {};
        fineValueBounds = {};
        fineSliderBounds = {};
        cutoffLabelBounds = {};
        cutoffValueBounds = {};
        cutoffMinusBounds = {};
        cutoffPlusBounds = {};
        mirrorLabelBounds = {};
        mirrorModeBounds[0] = {};
        mirrorModeBounds[1] = {};
        timingLabelBounds = {};
        timingValueBounds = {};
        timingMinusBounds = {};
        timingPlusBounds = {};
        detailsHeadroomBounds = {};
        resetFeelBounds = {};
        linkToggle.setBounds ({});
        fineSlider.setBounds ({});
        cutoffMinus.setBounds ({});
        cutoffPlus.setBounds ({});
        mirrorModeButtons[0].setBounds ({});
        mirrorModeButtons[1].setBounds ({});
        timingMinus.setBounds ({});
        timingPlus.setBounds ({});
        resetFeelButton.setBounds ({});
    }

    feelRegion.setBottom (y);

    // Detail rows that are not shown must not take slider bounds.
    for (auto& row : controlRows)
    {
        if (row.control == ui::Control::roleStrength || row.control == ui::Control::range
            || row.control == ui::Control::tightness || row.control == ui::Control::memory
            || row.control == ui::Control::styleDetail)
        {
            const bool main = row.control == ui::Control::styleDetail;

            if (! main && ! isDetailsOpen())
            {
                row.labelBounds = {};
                row.valueBounds = {};
                row.sliderBounds = {};
                row.descriptionBounds = {};
                row.slider.setBounds ({});
            }
        }
    }

    return y;
}

void KomitesPlayerEditorView::Impl::layoutTakes()
{
    auto area = takesRegion;
    const int x = area.getX();
    const int width = area.getWidth();
    int y = area.getY();
    const int labelHeight = px (norma::core::text::label.lineHeight);

    takesLabelBounds = {};
    takesTitleBounds = { x, y, width, labelHeight };
    y += labelHeight + px (norma::core::space::s8);

    takeRowBounds.clear();
    const int rowHeight = px (norma::core::size::controlMd); // 28 px

    // An empty list keeps one row for its "No takes yet" line.
    for (int i = 0; i < juce::jmax (1, current.takeRows.size()); ++i)
    {
        takeRowBounds.push_back ({ x, y, width, rowHeight });
        y += rowHeight;
    }

    y += px (norma::core::space::s8);

    keepLastBounds = { x, y, juce::jmin (width, px (norma::core::space::s16 * 9)), px (norma::core::size::controlMd) };
    keepLastButton.setBounds (keepLastBounds);
    y += keepLastBounds.getHeight() + px (norma::core::space::s8);

    const int actionGap = px (norma::core::space::s8);
    // Fixed widths beside each other, like Keep last pass above; a narrow column splits them.
    int convertWidth = px (norma::core::space::s16 * 9);
    int freezeWidth = px (norma::core::space::s16 * 5);

    if (convertWidth + actionGap + freezeWidth > width)
    {
        convertWidth = juce::jmax (1, (width - actionGap) * 9 / 14);
        freezeWidth = juce::jmax (1, width - actionGap - convertWidth);
    }

    convertBounds = { x, y, convertWidth, px (norma::core::size::controlMd) };
    convertButton.setBounds (convertBounds);

    freezeBounds = { x + convertWidth + actionGap, y, freezeWidth, px (norma::core::size::controlMd) };
    freezeButton.setBounds (freezeBounds);
    y += convertBounds.getHeight();

    takesRegion.setBottom (y);
}

//==================================================================================================
// Paint
//==================================================================================================
void KomitesPlayerEditorView::Impl::rebuildFonts()
{
    headingFont = laf.makeFont (norma::core::text::heading);
    labelFont = laf.makeFont (norma::core::text::label);
    metaFont = laf.makeFont (norma::core::text::meta);
}

void KomitesPlayerEditorView::Impl::paintHeader (juce::Graphics& g)
{
    ++counters.headerPaints;
    const auto& theme = laf.theme();
    g.fillAll (NormaLookAndFeel::colour (theme.surface_chrome));
    g.setColour (NormaLookAndFeel::colour (theme.line_edge));
    g.fillRect (headerRuleBounds);

    if (! current.active)
    {
        g.setFont (headingFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText ("This player was removed.", headerBounds.reduced (px (norma::core::space::s16), 0),
                    juce::Justification::centredLeft, true);
        return;
    }

    g.setFont (headingFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_primary));
    g.drawText (current.name, nameBounds, juce::Justification::centredLeft, true);

    g.setFont (labelFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));

    for (const auto& separatorBounds : headerSeparatorBounds)
        g.drawText (current.separatorText, separatorBounds, juce::Justification::centred, false);

    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText (current.styleLine, styleBounds, juce::Justification::centredLeft, true);

    const auto tone = toneColour (current.badge.tone, theme, laf.daw());
    auto badge = badgeBounds.toFloat().reduced (0.0f,
                                                static_cast<float> (px (norma::core::space::s6)));
    g.setColour (tone.withAlpha (0.14f));
    g.fillRoundedRectangle (badge, norma::core::radius::sm);
    g.setColour (NormaLookAndFeel::colour (theme.line_edge));
    g.drawRoundedRectangle (badge, norma::core::radius::sm, norma::core::border::width);
    g.setFont (labelFont);
    g.setColour (tone);
    g.drawText (current.badgeFull, badgeBounds.reduced (px (norma::core::space::s6), 0),
                juce::Justification::centredLeft, true);

    g.setFont (metaFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText (current.headroom, headroomBounds, juce::Justification::centredLeft, true);
}

void KomitesPlayerEditorView::Impl::paintColumnLabel (juce::Graphics& g,
                                                      const juce::Rectangle<int>& bounds,
                                                      const juce::String& text)
{
    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (laf.theme().text_tertiary));
    g.drawText (text, bounds, juce::Justification::centredLeft, true);
}

void KomitesPlayerEditorView::Impl::paintValueRow (juce::Graphics& g,
                                                   const juce::Rectangle<int>& labelBounds,
                                                   const juce::Rectangle<int>& valueBounds,
                                                   const juce::String& label,
                                                   const juce::String& value,
                                                   const juce::Rectangle<int>& descriptionBounds,
                                                   const juce::String& description)
{
    const auto& theme = laf.theme();
    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText (label, labelBounds, juce::Justification::centredLeft, true);

    g.setFont (laf.makeFont (norma::core::text::meta, true));
    g.setColour (NormaLookAndFeel::colour (theme.text_primary));
    g.drawText (value, valueBounds, juce::Justification::centredRight, true);

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText (description, descriptionBounds, juce::Justification::centredLeft, true);
}

void KomitesPlayerEditorView::Impl::paintControlRow (juce::Graphics& g, const ControlRow& row)
{
    if (row.labelBounds.isEmpty())
        return;

    const auto& spec = ui::specFor (row.control);
    paintValueRow (g, row.labelBounds, row.valueBounds, spec.label,
                   ui::formatValue (row.control, ui::getValue (current.state, row.control)),
                   row.descriptionBounds, spec.description);
}

void KomitesPlayerEditorView::Impl::paintBody (juce::Graphics& g)
{
    ++counters.bodyPaints;
    const auto& theme = laf.theme();
    const auto& daw = laf.daw();
    g.fillAll (NormaLookAndFeel::colour (daw.pane_dock));

    if (! current.active)
    {
        g.setFont (laf.makeFont (norma::core::text::body));
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText ("This player was removed.",
                    body.getLocalBounds().reduced (px (norma::core::space::s16)),
                    juce::Justification::topLeft, true);
        return;
    }

    // A meter or header repaint only touches one column: skip the others (U4-13).
    const auto clip = g.getClipBounds();

    if (clip.intersects (playsRegion))
        paintPlays (g);

    if (clip.intersects (listensRegion))
        paintListens (g);

    if (clip.intersects (feelRegion))
        paintFeel (g);

    if (clip.intersects (takesRegion))
        paintTakes (g);
}

void KomitesPlayerEditorView::Impl::paintPlays (juce::Graphics& g)
{
    ++counters.playsPaints;
    const auto& theme = laf.theme();
    const auto& daw = laf.daw();

    paintColumnLabel (g, playsLabelBounds, "PLAYS");

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Style", styleLabelBounds, juce::Justification::centredLeft, true);

    auto well = dropBounds.toFloat();
    g.setColour (NormaLookAndFeel::colour (theme.surface_sunken));
    g.fillRoundedRectangle (well, norma::core::radius::sm);

    // The dashed well is rebuilt only when its bounds change (U4-13), in layoutPlays().
    g.setColour (NormaLookAndFeel::colour (theme.line_edge));
    g.fillPath (dropDashedPath);

    if (current.state.styleClip.isEmpty())
    {
        g.setFont (laf.makeFont (norma::core::text::meta));
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText (glyphDown() + "  Drop audio here to sound like it",
                    dropBounds.reduced (px (norma::core::space::s8), 0),
                    juce::Justification::centredLeft, true);
    }
    else
    {
        auto nameArea = dropBounds.reduced (px (norma::core::space::s8), 0);

        if (removeClipButton.isVisible())
            nameArea.removeFromRight (clipRemoveBounds.getWidth());

        const auto font = laf.makeFont (norma::core::text::body);
        g.setFont (font);
        g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
        g.drawText (middleTruncate (font, juce::File (current.state.styleClip).getFileName(),
                                    nameArea.getWidth()),
                    nameArea, juce::Justification::centredLeft, false);

        g.setFont (laf.makeFont (norma::core::text::meta));
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText ("Words " + juce::String::fromUTF8 ("\xe2\x86\x94") + " Clip",
                    clipWeightLabelBounds, juce::Justification::centredLeft, true);
    }

    if (! sections.empty())
    {
        paintColumnLabel (g, sectionsLabelBounds, "SECTIONS");

        const auto nameFont = laf.makeFont (norma::core::text::body);
        const auto rangeFont = laf.makeFont (norma::core::text::meta);

        for (size_t i = 0; i < sectionRows.size() && i < sections.size(); ++i)
        {
            const auto& row = *sectionRows[i];
            const auto& info = sections[i];

            if (row.rowBounds.isEmpty())
                continue;

            if (info.currentSection)
            {
                g.setColour (NormaLookAndFeel::colour (theme.accent_fill));
                g.fillRect (row.rowBounds.getX(), row.rowBounds.getY() + px (norma::core::space::s4),
                            px (norma::core::focus::width),
                            row.rowBounds.getHeight() - 2 * px (norma::core::space::s4));
            }

            auto nameArea = row.nameBounds;
            const int rangeWidth = static_cast<int> (
                std::ceil (juce::GlyphArrangement::getStringWidth (rangeFont, info.rangeText))) + 1;
            auto rangeArea = nameArea.removeFromRight (juce::jmin (rangeWidth, nameArea.getWidth()));

            const auto& display = info.name;

            g.setFont (nameFont);
            g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
            g.drawText (middleTruncate (nameFont, display, nameArea.getWidth()), nameArea,
                        juce::Justification::centredLeft, false);

            g.setFont (rangeFont);
            g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
            g.drawText (info.rangeText, rangeArea, juce::Justification::centredRight, true);
        }
    }

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Nudge style", nudgeLabelBounds, juce::Justification::centredLeft, true);

    static const std::array<juce::String, 3> nudgeNames { "broad", "medium", "fine" };

    for (size_t i = 0; i < nudgeNames.size(); ++i)
    {
        g.setFont (laf.makeFont (norma::core::text::meta));
        g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
        g.drawText (nudgeNames[i], nudgeNameBounds[i], juce::Justification::centredLeft, true);

        g.setFont (laf.makeFont (norma::core::text::meta, true));
        g.setColour (NormaLookAndFeel::colour (theme.text_primary));
        g.drawText (juce::String (current.state.nudge[i]), nudgeValueBounds[i],
                    juce::Justification::centred, false);
    }

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Wander", wanderLabelBounds, juce::Justification::centredLeft, true);

    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Style strip", stripLabelBounds, juce::Justification::centredLeft, true);

    const auto& strip = stripCells;

    for (size_t i = 0; i < stripCellBounds.size(); ++i)
    {
        const auto& cell = strip[i];
        const auto rect = stripCellBounds[i].toFloat();
        g.setColour (NormaLookAndFeel::colour (cell.active ? daw.track_player : theme.surface_raised));
        g.fillRoundedRectangle (rect, norma::core::radius::xs);
        g.setColour (NormaLookAndFeel::colour (cell.active ? theme.surface_sunken : theme.text_tertiary));
        g.setFont (laf.makeFont (norma::core::text::meta, true));
        g.drawText (cell.token >= 0 ? juce::String (cell.token) : juce::String(),
                    stripCellBounds[i], juce::Justification::centred, false);
    }
}

void KomitesPlayerEditorView::Impl::paintListens (juce::Graphics& g)
{
    ++counters.listensPaints;
    const auto& theme = laf.theme();

    paintColumnLabel (g, listensLabelBounds, "LISTENS TO");

    for (size_t i = 0; i < current.listenRows.size() && i < listenNoteBounds.size(); ++i)
    {
        const auto& row = current.listenRows[static_cast<int> (i)];
        g.setFont (laf.makeFont (norma::core::text::meta));
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText (row.note, listenNoteBounds[i], juce::Justification::centredLeft, true);

        auto meter = listenMeterBounds[i].toFloat();
        g.setColour (NormaLookAndFeel::colour (theme.surface_sunken));
        g.fillRoundedRectangle (meter, norma::core::radius::xs);

        const float peak = i < static_cast<size_t> (current.listenPeaks.size())
                               ? juce::jlimit (0.0f, 1.0f, current.listenPeaks[static_cast<int> (i)])
                               : 0.0f;

        if (peak > 0.0f)
        {
            auto fill = meter.withWidth (juce::jmax (1.0f, meter.getWidth() * peak));
            g.setColour (NormaLookAndFeel::colour (theme.status_done));
            g.fillRoundedRectangle (fill, norma::core::radius::xs);
        }
    }

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawFittedText (current.footnote, listenFootnoteBounds, juce::Justification::topLeft, 2);

    if (current.listenCapNote.isNotEmpty())
    {
        g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
        g.drawText (current.listenCapNote, listenCapNoteBounds, juce::Justification::centredLeft, true);
    }
}

void KomitesPlayerEditorView::Impl::paintFeel (juce::Graphics& g)
{
    ++counters.feelPaints;
    const auto& theme = laf.theme();

    paintColumnLabel (g, feelLabelBounds, "FEEL");

    for (const auto& row : controlRows)
        paintControlRow (g, row);

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Listen first", listenFirstLabelBounds, juce::Justification::centredLeft, true);

    if (! isDetailsOpen())
        return;

    g.setColour (NormaLookAndFeel::colour (theme.line_divider));
    g.fillRect (detailsRuleBounds);

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("DETAILS", detailsTitleBounds, juce::Justification::centredLeft, true);

    if (fineLabelBounds.getWidth() > 0)
    {
        g.setFont (laf.makeFont (norma::core::text::meta));
        g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
        g.drawText ("Fine", fineLabelBounds, juce::Justification::centredLeft, true);

        g.setFont (laf.makeFont (norma::core::text::meta, true));
        g.setColour (NormaLookAndFeel::colour (theme.text_primary));
        g.drawText (ui::formatValue (ui::Control::tightness, current.state.fineStyle), fineValueBounds,
                    juce::Justification::centredRight, true);
    }

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText ("Split", cutoffLabelBounds, juce::Justification::centredLeft, true);
    g.setFont (laf.makeFont (norma::core::text::meta, true));
    g.setColour (NormaLookAndFeel::colour (theme.text_primary));
    g.drawText (juce::String (current.state.cutoff), cutoffValueBounds,
                juce::Justification::centred, false);

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText ("Mirror mode", mirrorLabelBounds, juce::Justification::centredLeft, true);

    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText ("Timing", timingLabelBounds, juce::Justification::centredLeft, true);
    g.setFont (laf.makeFont (norma::core::text::meta, true));
    g.setColour (NormaLookAndFeel::colour (theme.text_primary));
    g.drawText (juce::String (current.state.timingOffsetMs) + " ms", timingValueBounds,
                juce::Justification::centred, false);

    g.setFont (laf.makeFont (norma::core::text::meta, true));
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText (current.headroom, detailsHeadroomBounds, juce::Justification::centredLeft, true);
}

void KomitesPlayerEditorView::Impl::paintTakes (juce::Graphics& g)
{
    ++counters.takesPaints;
    const auto& theme = laf.theme();
    const auto& daw = laf.daw();

    // "TAKES" reads like the other column labels; a cycle's range follows it in quieter text.
    {
        const auto sep = separator();
        const int at = current.takesTitle.indexOf (sep);
        const auto head = (at < 0 ? current.takesTitle : current.takesTitle.substring (0, at)).toUpperCase();
        const auto font = laf.makeFont (norma::core::text::meta);
        paintColumnLabel (g, takesTitleBounds, head);

        if (at >= 0)
        {
            auto rest = takesTitleBounds.withTrimmedLeft (static_cast<int> (std::ceil (
                juce::GlyphArrangement::getStringWidth (font, head + " "))));
            g.setFont (font);
            g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
            g.drawText (current.takesTitle.substring (at).trimStart(), rest,
                        juce::Justification::centredLeft, true);
        }
    }

    if (current.takeRows.isEmpty() && ! takeRowBounds.empty())
    {
        g.setFont (laf.makeFont (norma::core::text::meta));
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText ("No takes yet",
                    takeRowBounds.front(), juce::Justification::centredLeft, true);
    }

    for (size_t i = 0; i < takeRowBounds.size() && i < static_cast<size_t> (current.takeRows.size()); ++i)
    {
        const auto& row = current.takeRows[static_cast<int> (i)];
        auto rect = takeRowBounds[i];

        if (row.tone == ui::Tone::recording)
        {
            g.setColour (NormaLookAndFeel::colour (daw.record).withAlpha (0.16f));
            g.fillRect (rect);
        }
        else if (i < current.takeHits.size() && current.takeHits[i].inComp)
        {
            g.setColour (NormaLookAndFeel::colour (theme.surface_raised));
            g.fillRect (rect);
        }

        g.setFont (laf.makeFont (norma::core::text::body));
        g.setColour (toneColour (row.tone, theme, daw));
        auto glyphArea = rect.removeFromLeft (px (norma::core::space::s16));
        g.drawText (row.glyph, glyphArea, juce::Justification::centredLeft, false);

        g.setColour (NormaLookAndFeel::colour (theme.text_primary));
        g.drawText (row.title, rect, juce::Justification::centredLeft, true);

        g.setFont (laf.makeFont (norma::core::text::meta));
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText (row.note, rect, juce::Justification::centredRight, true);
    }
}

//==================================================================================================
// Public surface and test seams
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
    const int barHeight = px (norma::core::size::bar);
    impl->layoutHeader();
    impl->viewport.setBounds (getLocalBounds().withTrimmedTop (barHeight));
    impl->layoutBody();

    if (impl->current.active)
        impl->body.repaint();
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

bool KomitesPlayerEditorView::isDetailsOpenForTesting() const
{
    return impl->isDetailsOpen();
}

void KomitesPlayerEditorView::setDetailsOpenForTesting (bool open)
{
    impl->setDetailsOpen (open);
}

void KomitesPlayerEditorView::scrollToSectionsForTesting()
{
    resized();

    if (! impl->sectionsLabelBounds.isEmpty())
        impl->viewport.setViewPosition (0, juce::jmax (0, impl->sectionsLabelBounds.getY()
                                                              - px (norma::core::space::s48 * 2.0f)));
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

bool KomitesPlayerEditorView::clickKeepLastForTesting (juce::String& error)
{
    return impl->clickKeepLast (error);
}

bool KomitesPlayerEditorView::isKeepLastEnabledForTesting() const
{
    return impl->keepLastButton.isEnabled();
}

void KomitesPlayerEditorView::clickKeepLastButtonForTesting()
{
    if (impl->keepLastButton.onClick != nullptr)
        impl->keepLastButton.onClick();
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

    return getLocalArea (&impl->body, impl->listenMeterBounds[static_cast<size_t> (index)]);
}

void KomitesPlayerEditorView::setAgentState (bool connected, bool writable)
{
    if (impl->agentConnected == connected && impl->agentWritable == writable)
        return;

    impl->agentConnected = connected;
    impl->agentWritable = writable;
    impl->refreshNow();
}

juce::StringArray KomitesPlayerEditorView::getSectionNamesForTesting() const
{
    juce::StringArray names;

    for (const auto& section : impl->sections)
        names.add (section.name);

    return names;
}

juce::StringArray KomitesPlayerEditorView::getSectionBarRangesForTesting() const
{
    juce::StringArray ranges;

    for (const auto& section : impl->sections)
        ranges.add (section.rangeText);

    return ranges;
}

bool KomitesPlayerEditorView::hasSectionListForTesting() const
{
    return impl->current.active && ! impl->sections.empty();
}

void KomitesPlayerEditorView::setSectionStyleForTesting (int index, const juce::String& text)
{
    impl->setSectionStyle (index, text);
}

void KomitesPlayerEditorView::toggleSectionTacetForTesting (int index)
{
    impl->toggleSectionTacet (index);
}

juce::String KomitesPlayerEditorView::getSectionEnergyButtonTextForTesting (int index) const
{
    if (index < 0 || index >= static_cast<int> (impl->sectionRows.size()))
        return {};

    return impl->sectionRows[static_cast<size_t> (index)]->energyButton.getButtonText();
}

int KomitesPlayerEditorView::getSectionEnergyForTesting (int index) const
{
    if (index < 0 || index >= static_cast<int> (impl->sections.size()))
        return -1;

    return impl->sections[static_cast<size_t> (index)].energy;
}

void KomitesPlayerEditorView::setSectionEnergyForTesting (int index, int energy)
{
    if (index >= 0 && index < static_cast<int> (impl->sections.size()))
        impl->applySectionEnergy (impl->sections[static_cast<size_t> (index)].markerId, energy);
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

bool KomitesPlayerEditorView::isFreezeOnForTesting() const
{
    if (auto* track = impl->findTrack())
        return FreezeController::isFrozen (*track);

    return false;
}

bool KomitesPlayerEditorView::clickFreezeForTesting()
{
    const auto before = isFreezeOnForTesting();
    impl->freezeNow();
    return isFreezeOnForTesting() != before;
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
