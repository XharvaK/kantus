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

    enum class Tab { perform, sections, magenta };
    Tab activeTab = Tab::perform;
    Tab builtTab = Tab::perform;
    Tab lastLayoutTab = Tab::perform;
    std::array<juce::TextButton, 3> tabButtons;
    juce::Rectangle<int> tabGroupBounds;
    juce::Rectangle<int> sectionsCardBounds;
    juce::Rectangle<int> magentaLeftBounds;
    juce::Rectangle<int> magentaRightBounds;
    bool destroying = false;

    bool isDetailsOpen() const { return activeTab == Tab::magenta; }
    void setActiveTab (Tab next);
    void applyTabVisibility();
    void paintCard (juce::Graphics& g, const juce::Rectangle<int>& bounds);
    void paintSectionsTab (juce::Graphics& g);
    void paintMagentaTab (juce::Graphics& g);
    void layoutSectionsTab (juce::Rectangle<int> inner);
    void layoutMagentaTab (juce::Rectangle<int> inner);
    void layoutControlCell (ControlRow& row, int x, int y, int width);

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

    const std::array<const char*, 3> tabNames { "Perform", "Sections", "Magenta" };
    const std::array<Tab, 3> tabs { Tab::perform, Tab::sections, Tab::magenta };
    for (size_t i = 0; i < tabButtons.size(); ++i)
    {
        auto& btn = tabButtons[i];
        btn.setButtonText (tabNames[i]);
        btn.setClickingTogglesState (false);
        btn.setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                               | (i + 1 < tabButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.setWantsKeyboardFocus (true);
        const Tab target = tabs[i];
        btn.onClick = [this, target] { setActiveTab (target); };
        view.addAndMakeVisible (btn);
    }

    view.addAndMakeVisible (viewport);
    viewport.setViewedComponent (&body, false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (px (norma::core::space::s6));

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
        row.slider.setTooltip (ui::specFor (controls[i]).description);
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
    current.facts.takeHeard = false;

    if (service != nullptr)
        if (auto core = service->coreForTrack (trackIdString()))
            current.facts.takeHeard = core->isOwnPartHeard();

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
    builtDetailsOpen = isDetailsOpen();
    builtTab = activeTab;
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
                              || activeTab != lastLayoutTab
                              || playsSignature != lastPlaysSignature
                              || listensSignature != lastListensSignature
                              || feelSignature != lastFeelSignature
                              || takesSignature != lastTakesSignature;
    if (body.getWidth() > 0 && layoutNeeded) {
        lastLayoutWidth = visibleWidth;
        lastLayoutActive = active;
        lastLayoutTab = activeTab;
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
        body.repaint (activeTab == Tab::perform ? playsRegion : body.getLocalBounds());
    }

    if (listensSignature != lastListensSignature)
    {
        lastListensSignature = listensSignature;
        if (activeTab == Tab::perform)
            body.repaint (listensRegion);
        lastPeaks = current.listenPeaks;
    }
    else if (activeTab == Tab::perform
             && lastPeaks.size() == current.listenPeaks.size()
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
        if (activeTab == Tab::perform)
            body.repaint (listensRegion);
    }

    if (feelSignature != lastFeelSignature)
    {
        lastFeelSignature = feelSignature;
        body.repaint (activeTab == Tab::perform ? feelRegion : body.getLocalBounds());
    }

    if (takesSignature != lastTakesSignature)
    {
        lastTakesSignature = takesSignature;
        if (activeTab == Tab::perform)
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
           && activeTab == builtTab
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

    const juce::String secTabLabel = sections.empty()
                                         ? juce::String ("Sections")
                                         : ("Sections (" + juce::String (static_cast<int> (sections.size())) + ")");
    if (tabButtons[1].getButtonText() != secTabLabel)
        tabButtons[1].setButtonText (secTabLabel);

    const std::array<Tab, 3> tabs { Tab::perform, Tab::sections, Tab::magenta };
    for (size_t i = 0; i < tabButtons.size(); ++i)
        styleSegment (tabButtons[i], activeTab == tabs[i]);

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
    applyTabVisibility();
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
    setActiveTab (open ? Tab::magenta : Tab::perform);
}

void KomitesPlayerEditorView::Impl::setActiveTab (Tab next)
{
    if (activeTab == next)
        return;

    activeTab = next;
    hasLayoutKey = false;
    applyTabVisibility();
    refreshNow();
    viewport.setViewPosition (0, 0);
    view.repaint (headerBounds);
    body.repaint();
    notifyChanged();
}

void KomitesPlayerEditorView::Impl::applyTabVisibility()
{
    const bool active = current.active;
    const bool isPerform = active && activeTab == Tab::perform;
    const bool isSections = active && activeTab == Tab::sections;
    const bool isMagenta = active && activeTab == Tab::magenta;
    const bool hasClip = current.state.styleClip.isNotEmpty();

    for (auto& b : roleButtons)
        b.setVisible (isPerform);
    styleEditor.setVisible (isPerform);
    const auto chips = ui::styleChips (current.state.role);
    for (size_t i = 0; i < chipButtons.size(); ++i)
        chipButtons[i].setVisible (isPerform && static_cast<int> (i) < chips.size());
    clipDrop.setVisible (isPerform);
    removeClipButton.setVisible (isPerform && hasClip);
    clipWeightSlider.setVisible (isPerform && hasClip);

    listenPresetButton.setVisible (isPerform);
    followChordsToggle.setVisible (isPerform);
    for (int i = 0; i < listenChecks.size(); ++i)
        listenChecks[i]->setVisible (isPerform && i < current.listenRows.size());

    keepLastButton.setVisible (isPerform);
    convertButton.setVisible (isPerform);
    freezeButton.setVisible (isPerform);

    for (auto& row : sectionRows) {
        row->editor.setVisible (isSections);
        row->energyButton.setVisible (isSections);
        row->tacetButton.setVisible (isSections);
    }

    for (size_t i = 0; i < 3; ++i) {
        nudgeMinus[i].setVisible (isMagenta);
        nudgePlus[i].setVisible (isMagenta);
        wanderButtons[i].setVisible (isMagenta);
    }
    nudgeRoll.setVisible (isMagenta);
    savePresetButton.setVisible (isMagenta);
    tighterToggle.setVisible (isMagenta);
    for (auto& b : listenFirstButtons)
        b.setVisible (isMagenta);
    linkToggle.setVisible (isMagenta);
    fineSlider.setVisible (isMagenta && ! current.state.styleLink);
    cutoffMinus.setVisible (isMagenta);
    cutoffPlus.setVisible (isMagenta);
    for (auto& b : mirrorModeButtons)
        b.setVisible (isMagenta);
    timingMinus.setVisible (isMagenta);
    timingPlus.setVisible (isMagenta);
    resetFeelButton.setVisible (isMagenta);
    detailsButton.setVisible (false);

    for (auto& row : controlRows) {
        const bool isPerformSlider = row.control == ui::Control::follow
                                     || row.control == ui::Control::style
                                     || row.control == ui::Control::variation
                                     || row.control == ui::Control::interact;
        row.slider.setVisible (isPerformSlider ? isPerform : isMagenta);
    }

    for (auto& area : stripAreas)
        area.setVisible (isPerform || isMagenta);
}

//==================================================================================================
// Layout
//==================================================================================================
void KomitesPlayerEditorView::Impl::layoutHeader()
{
    const int barHeight = px (norma::core::size::bar + norma::core::space::s4);
    const int buttonHeight = px (norma::core::size::controlSm);
    const int pad = px (norma::core::space::s12);
    const int gap = px (norma::core::space::s8);

    headerBounds = view.getLocalBounds().removeFromTop (barHeight);
    headerRuleBounds = { 0, juce::jmax (0, barHeight - px (norma::core::border::width)),
                         view.getWidth(), px (norma::core::border::width) };

    auto area = headerBounds.reduced (pad, 0);
    auto place = [buttonHeight] (juce::Rectangle<int> r)
    {
        return r.withSizeKeepingCentre (r.getWidth(), juce::jmin (buttonHeight, r.getHeight()));
    };

    // Amber player stripe on the leading edge.
    area.removeFromLeft (px (norma::core::space::s4 + norma::core::space::s8));

    liveToggle.setBounds (place (area.removeFromRight (px (norma::core::space::s16 * 4.5f))));
    area.removeFromRight (gap);
    freshButton.setBounds (place (area.removeFromRight (px (norma::core::space::s16 * 5.0f))));
    area.removeFromRight (gap);
    const int askW = view.getWidth() >= px (norma::core::space::s48 * 27.0f)
                         ? px (norma::core::space::s16 * 9.5f)
                         : px (norma::core::space::s16 * 6.0f);
    askButton.setButtonText (view.getWidth() >= px (norma::core::space::s48 * 27.0f)
                                 ? "Ask Auris for 2 takes" : "Ask Auris");
    askButton.setBounds (place (area.removeFromRight (askW)));
    area.removeFromRight (gap);

    const int tabW = px (norma::core::space::s48 * 4.8f);
    tabGroupBounds = place (area.removeFromRight (tabW));
    const int t0 = tabW / 3;
    const int t1 = (tabW * 4) / 10;
    const int t2 = tabW - t0 - t1;
    tabButtons[0].setBounds (tabGroupBounds.getX(), tabGroupBounds.getY(), t0, buttonHeight);
    tabButtons[1].setBounds (tabGroupBounds.getX() + t0, tabGroupBounds.getY(), t1, buttonHeight);
    tabButtons[2].setBounds (tabGroupBounds.getX() + t0 + t1, tabGroupBounds.getY(), t2, buttonHeight);
    area.removeFromRight (px (norma::core::space::s12));

    auto textWidth = [] (const juce::Font& font, const juce::String& text)
    {
        return static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, text)));
    };
    const int sepW = px (norma::core::space::s12);
    const int badgePad = px (norma::core::space::s6);
    const int maxName = juce::jmax (px (norma::core::space::s48), area.getWidth() / 3);

    nameBounds = place (area.removeFromLeft (juce::jmin (maxName, textWidth (headingFont, current.name) + 2)));
    headerSeparatorBounds[0] = place (area.removeFromLeft (sepW));
    const int maxStyle = juce::jmax (0, area.getWidth() / 3);
    styleBounds = place (area.removeFromLeft (juce::jmin (maxStyle, textWidth (labelFont, current.styleLine) + 2)));
    headerSeparatorBounds[1] = place (area.removeFromLeft (sepW));
    badgeBounds = place (area.removeFromLeft (juce::jmin (area.getWidth(),
                                                          textWidth (labelFont, current.badgeFull) + 2 * badgePad + 2)));
    headerSeparatorBounds[2] = place (area.removeFromLeft (sepW));
    headroomBounds = place (area);
    badgeArea.setBounds (badgeBounds);
}

void KomitesPlayerEditorView::Impl::layoutBody()
{
    ++counters.layoutBodyCalls;
    const int pad = px (norma::core::space::s12);
    const int gap = px (norma::core::space::s12);
    const int gapSm = px (norma::core::space::s8);
    const int minWidth = px (norma::core::space::s48 * 19.0f); // 912 px
    const int width = juce::jmax (minWidth, viewport.getMaximumVisibleWidth());
    const int availH = juce::jmax (px (norma::core::space::s48 * 5.2f), viewport.getHeight() - 2 * pad);

    if (activeTab == Tab::sections)
    {
        playsRegion = {};
        listensRegion = {};
        feelRegion = {};
        takesRegion = {};
        magentaLeftBounds = {};
        magentaRightBounds = {};
        sectionsCardBounds = { pad, pad, width - 2 * pad, availH };
        layoutSectionsTab (sectionsCardBounds.reduced (pad));
        const int targetH = juce::jmax (viewport.getHeight(), sectionsCardBounds.getBottom() + pad);
        if (body.getWidth() != width || body.getHeight() != targetH)
            body.setSize (width, targetH);
        return;
    }

    if (activeTab == Tab::magenta)
    {
        playsRegion = {};
        listensRegion = {};
        feelRegion = {};
        takesRegion = {};
        sectionsCardBounds = {};
        const int colW = std::max (1, (width - 2 * pad - gap) / 2);
        magentaLeftBounds = { pad, pad, colW, availH };
        magentaRightBounds = { pad + colW + gap, pad, width - 2 * pad - colW - gap, availH };
        layoutMagentaTab ({});
        const int targetH = juce::jmax (viewport.getHeight(),
                                        juce::jmax (magentaLeftBounds.getBottom(), magentaRightBounds.getBottom()) + pad);
        if (body.getWidth() != width || body.getHeight() != targetH)
            body.setSize (width, targetH);
        return;
    }

    // Tab 1: Zero-scroll Perform cockpit — 3 rounded columns (center stacked into two disjoint cards).
    sectionsCardBounds = {};
    magentaLeftBounds = {};
    magentaRightBounds = {};

    const int innerW = width - 2 * pad - 2 * gap;
    const int playsW = innerW * 38 / 100;
    const int listensW = innerW * 36 / 100;
    const int takesW = innerW - playsW - listensW;

    const int listensH = (availH - gapSm) * 47 / 100;
    const int feelH = availH - gapSm - listensH;

    playsRegion = { pad, pad, playsW, availH };
    const int centerX = playsRegion.getRight() + gap;
    listensRegion = { centerX, pad, listensW, listensH };
    feelRegion = { centerX, listensRegion.getBottom() + gapSm, listensW, feelH };
    takesRegion = { listensRegion.getRight() + gap, pad, takesW, availH };

    layoutPlays();
    layoutListens();
    layoutFeel();
    layoutTakes();

    const int targetHeight = juce::jmax (availH + 2 * pad, viewport.getHeight());
    if (body.getWidth() != width || body.getHeight() != targetHeight)
        body.setSize (width, targetHeight);
}

void KomitesPlayerEditorView::Impl::layoutControlCell (ControlRow& row, int x, int y, int width)
{
    const int labelH = px (norma::core::text::meta.lineHeight);
    row.labelBounds = { x, y, width / 2 + px (norma::core::space::s8), labelH };
    row.valueBounds = { x + width / 2, y, width - width / 2, labelH };
    row.descriptionBounds = {};
    row.sliderBounds = { x, y + labelH + px (norma::core::space::s2), width, px (norma::core::size::controlSm) };
    row.slider.setBounds (row.sliderBounds);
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
    row.descriptionBounds = {};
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
    auto inner = playsRegion.reduced (px (norma::core::space::s12), px (norma::core::space::s8));
    const int x = inner.getX();
    const int width = inner.getWidth();
    const int labelH = px (norma::core::text::meta.lineHeight);
    const int ctrlSm = px (norma::core::size::controlSm);
    const int ctrlMd = px (norma::core::size::controlMd);
    const int gap4 = px (norma::core::space::s4);
    const int gap6 = px (norma::core::space::s6);

    int y = inner.getY();
    playsLabelBounds = { x, y, width, labelH };
    y += labelH + gap4;

    roleRowBounds = { x, y, width, ctrlSm };
    const int roleGap = gap4;
    const int roleW = juce::jmax (px (norma::core::space::s32), (width - 3 * roleGap) / 4);
    for (size_t i = 0; i < roleButtons.size(); ++i) {
        const int rw = (i + 1 == roleButtons.size()) ? (width - 3 * (roleW + roleGap)) : roleW;
        roleBounds[i] = { x + static_cast<int> (i) * (roleW + roleGap), y, rw, ctrlSm };
        roleButtons[i].setBounds (roleBounds[i]);
    }
    y += ctrlSm + gap6;

    styleLabelBounds = { x, y, width, labelH };
    y += labelH + px (norma::core::space::s2);
    styleEditorBounds = { x, y, width, ctrlMd };
    styleEditor.setBounds (styleEditorBounds);
    y += ctrlMd + gap4;

    chipsRowBounds = { x, y, width, ctrlSm };
    const int chipGap = gap4;
    const int chipW = juce::jmax (px (norma::core::space::s32), (width - 4 * chipGap) / 5);
    for (size_t i = 0; i < chipButtons.size(); ++i) {
        const int cw = (i + 1 == chipButtons.size()) ? (width - 4 * (chipW + chipGap)) : chipW;
        chipBounds[i] = { x + static_cast<int> (i) * (chipW + chipGap), y, cw, ctrlSm };
        chipButtons[i].setBounds (chipBounds[i]);
    }
    y += ctrlSm + gap6;

    dropBounds = { x, y, width, ctrlMd };
    clipDrop.setBounds (dropBounds);
    if (dropBounds != dropDashedPathBounds)
        rebuildDropDashedPath();
    auto wellInner = dropBounds.reduced (gap4, 0);
    clipRemoveBounds = wellInner.removeFromRight (px (norma::core::space::s20));
    removeClipButton.setBounds (clipRemoveBounds);
    y += ctrlMd + px (norma::core::space::s2);

    if (current.state.styleClip.isNotEmpty()) {
        clipWeightLabelBounds = { x, y, width / 2, labelH };
        clipWeightSliderBounds = { x + width / 2, y, width - width / 2, ctrlSm };
        clipWeightSlider.setBounds (clipWeightSliderBounds);
    } else {
        clipWeightLabelBounds = {};
        clipWeightSliderBounds = {};
        clipWeightSlider.setBounds ({});
    }

    // Bottom-pinned 12-cell style strip so everything stays visible without scrolling.
    const int stripH = px (norma::core::size::iconLg);
    stripBounds = { x, inner.getBottom() - stripH, width, stripH };
    stripLabelBounds = { x, stripBounds.getY() - labelH - px (norma::core::space::s2), width, labelH };

    const int cellGap = px (norma::core::space::s2);
    const int cellWidth = juce::jmax (px (norma::core::space::s6), (width - 11 * cellGap) / 12);
    for (size_t i = 0; i < stripCellBounds.size(); ++i) {
        const int cw = (i + 1 == stripCellBounds.size()) ? (width - 11 * (cellWidth + cellGap)) : cellWidth;
        stripCellBounds[i] = { x + static_cast<int> (i) * (cellWidth + cellGap), stripBounds.getY(), cw, stripH };
        stripAreas[i].setBounds (stripCellBounds[i]);
    }
}

void KomitesPlayerEditorView::Impl::layoutListens()
{
    auto inner = listensRegion.reduced (px (norma::core::space::s12), px (norma::core::space::s8));
    const int x = inner.getX();
    const int width = inner.getWidth();
    int y = inner.getY();
    const int labelH = px (norma::core::text::meta.lineHeight);
    const int ctrlSm = px (norma::core::size::controlSm);

    const int presetW = px (norma::core::space::s48 * 2.5f);
    const int followW = px (norma::core::space::s48 * 2.2f);
    listensPresetBounds = { inner.getRight() - presetW, y, presetW, ctrlSm };
    listenPresetButton.setBounds (listensPresetBounds);
    followChordsBounds = { listensPresetBounds.getX() - px (norma::core::space::s8) - followW, y, followW, ctrlSm };
    followChordsToggle.setBounds (followChordsBounds);
    listensLabelBounds = { x, y, juce::jmax (0, followChordsBounds.getX() - x - px (norma::core::space::s8)), ctrlSm };
    y += ctrlSm + px (norma::core::space::s4);

    const int rowHeight = px (norma::core::size::iconLg + norma::core::space::s2); // 22 px
    const int meterWidth = px (norma::core::space::s48 + norma::core::space::s12); // 60 px
    const int noteWidth = px (norma::core::space::s48);
    const int rowGap = px (norma::core::space::s6);

    listenRowBounds.clear();
    listenNoteBounds.clear();
    listenMeterBounds.clear();

    const int maxRowsY = inner.getBottom() - labelH;
    for (int i = 0; i < current.listenRows.size(); ++i)
    {
        if (y + rowHeight > maxRowsY && i > 0)
            break;

        auto row = juce::Rectangle<int> (x, y, width, rowHeight);
        auto checkArea = row;
        if (checkArea.getWidth() > meterWidth + noteWidth + 2 * rowGap)
            checkArea.setWidth (checkArea.getWidth() - meterWidth - noteWidth - 2 * rowGap);

        if (i < listenChecks.size())
            listenChecks[i]->setBounds (checkArea.withHeight (rowHeight));

        listenRowBounds.push_back (row);
        listenNoteBounds.push_back ({ checkArea.getRight() + rowGap, y, noteWidth, rowHeight });
        listenMeterBounds.push_back ({ row.getRight() - meterWidth, y + (rowHeight - px (norma::core::space::s6)) / 2,
                                       meterWidth, px (norma::core::space::s6) });
        y += rowHeight;
    }

    listenFootnoteBounds = { x, inner.getBottom() - labelH, width, labelH };
    listenCapNoteBounds = {};
}

int KomitesPlayerEditorView::Impl::layoutFeel()
{
    auto inner = feelRegion.reduced (px (norma::core::space::s12), px (norma::core::space::s8));
    const int x = inner.getX();
    const int width = inner.getWidth();
    const int labelH = px (norma::core::text::meta.lineHeight);
    const int gapX = px (norma::core::space::s12);
    const int gapY = px (norma::core::space::s6);

    feelLabelBounds = { x, inner.getY(), width, labelH };
    const int gridTop = inner.getY() + labelH + gapY;
    const int cellW = std::max (1, (width - gapX) / 2);
    const int rowStride = labelH + px (norma::core::size::controlSm) + gapY;

    const std::array<ui::Control, 4> coreControls { ui::Control::follow, ui::Control::style,
                                                    ui::Control::variation, ui::Control::interact };
    for (size_t i = 0; i < coreControls.size(); ++i) {
        const int col = static_cast<int> (i % 2);
        const int r = static_cast<int> (i / 2);
        for (auto& row : controlRows) {
            if (row.control == coreControls[i])
                layoutControlCell (row, x + col * (cellW + gapX), gridTop + r * rowStride, cellW);
        }
    }

    return feelRegion.getBottom();
}

void KomitesPlayerEditorView::Impl::layoutTakes()
{
    auto inner = takesRegion.reduced (px (norma::core::space::s12), px (norma::core::space::s8));
    const int x = inner.getX();
    const int width = inner.getWidth();
    const int labelH = px (norma::core::text::meta.lineHeight);
    const int ctrlMd = px (norma::core::size::controlMd);
    const int gap6 = px (norma::core::space::s6);

    takesLabelBounds = {};
    takesTitleBounds = { x, inner.getY(), width, labelH };

    // Pinned footer: full-width Keep Last Pass + two-up Convert / Freeze.
    auto footerBottom = inner.getBottom();
    const int actionGap = px (norma::core::space::s6);
    const int convertW = juce::jmax (1, (width - actionGap) * 62 / 100);
    const int freezeW = juce::jmax (1, width - actionGap - convertW);
    convertBounds = { x, footerBottom - ctrlMd, convertW, ctrlMd };
    freezeBounds = { x + convertW + actionGap, footerBottom - ctrlMd, freezeW, ctrlMd };
    convertButton.setBounds (convertBounds);
    freezeButton.setBounds (freezeBounds);

    keepLastBounds = { x, convertBounds.getY() - gap6 - ctrlMd, width, ctrlMd };
    keepLastButton.setBounds (keepLastBounds);

    takeRowBounds.clear();
    const int rowHeight = px (norma::core::size::controlSm);
    int y = inner.getY() + labelH + gap6;
    const int maxY = keepLastBounds.getY() - gap6;
    const int count = juce::jmax (1, current.takeRows.size());
    for (int i = 0; i < count && (y + rowHeight <= maxY || i == 0); ++i) {
        takeRowBounds.push_back ({ x, y, width, rowHeight });
        y += rowHeight + px (norma::core::space::s2);
    }
}

void KomitesPlayerEditorView::Impl::layoutSectionsTab (juce::Rectangle<int> inner)
{
    const int x = inner.getX();
    const int width = inner.getWidth();
    const int labelH = px (norma::core::text::meta.lineHeight);
    const int ctrlMd = px (norma::core::size::controlMd);
    const int gap = px (norma::core::space::s6);
    int y = inner.getY();

    sectionsLabelBounds = { x, y, width, labelH };
    y += labelH + px (norma::core::space::s8);

    const int tacetW = px (norma::core::space::s48 * 1.4f);
    const int energyW = px (norma::core::space::s48 * 2.5f);
    const int nameColW = px (norma::core::space::s48 * 3.2f);

    for (size_t i = 0; i < sectionRows.size() && i < sections.size(); ++i) {
        auto& row = *sectionRows[i];
        row.rowBounds = { x, y, width, ctrlMd };
        auto r = row.rowBounds.reduced (px (norma::core::space::s4), 0);
        row.tacetBounds = r.removeFromRight (tacetW);
        r.removeFromRight (gap);
        row.energyBounds = r.removeFromRight (energyW);
        r.removeFromRight (gap);
        row.nameBounds = r.removeFromLeft (juce::jmin (nameColW, r.getWidth() / 3));
        row.editorBounds = r.withTrimmedLeft (gap);
        row.editor.setBounds (row.editorBounds);
        row.energyButton.setBounds (row.energyBounds);
        row.tacetButton.setBounds (row.tacetBounds);
        y += ctrlMd + gap;
    }

    sectionsCardBounds.setBottom (juce::jmax (sectionsCardBounds.getBottom(), y + px (norma::core::space::s8)));
}

void KomitesPlayerEditorView::Impl::layoutMagentaTab (juce::Rectangle<int>)
{
    const int pad = px (norma::core::space::s12);
    const int gap = px (norma::core::space::s8);
    const int labelH = px (norma::core::text::meta.lineHeight);
    const int ctrlSm = px (norma::core::size::controlSm);

    // Left card: Style Exploration.
    {
        auto left = magentaLeftBounds.reduced (pad, gap);
        const int x = left.getX();
        const int w = left.getWidth();
        int y = left.getY() + labelH + gap;

        nudgeLabelBounds = { x, y, w, labelH };
        y += labelH + px (norma::core::space::s2);
        nudgeRowBounds = { x, y, w, ctrlSm };
        const int diceW = px (norma::core::space::s48);
        const int groupGap = px (norma::core::space::s6);
        const int groupW = juce::jmax (px (norma::core::space::s48 * 1.5f), (w - 2 * groupGap - diceW - groupGap) / 3);
        for (size_t i = 0; i < 3; ++i) {
            auto group = juce::Rectangle<int> (x + static_cast<int> (i) * (groupW + groupGap), y, groupW, ctrlSm);
            nudgeNameBounds[i] = group.removeFromLeft (px (norma::core::space::s32 + norma::core::space::s8));
            nudgeMinus[i].setBounds (group.removeFromLeft (px (norma::core::space::s20)));
            nudgePlus[i].setBounds (group.removeFromRight (px (norma::core::space::s20)));
            nudgeValueBounds[i] = group;
        }
        diceBounds = { x + w - diceW, y, diceW, ctrlSm };
        nudgeRoll.setBounds (diceBounds);
        y += ctrlSm + gap;

        wanderLabelBounds = { x, y, w, labelH };
        y += labelH + px (norma::core::space::s2);
        const int chipGap = px (norma::core::space::s4);
        const int wanderW = juce::jmax (px (norma::core::space::s32), (w - 2 * chipGap) / 3);
        for (size_t i = 0; i < wanderButtons.size(); ++i)
            wanderButtons[i].setBounds (x + static_cast<int> (i) * (wanderW + chipGap), y, wanderW, ctrlSm);
        y += ctrlSm + gap;

        for (auto& row : controlRows)
            if (row.control == ui::Control::styleDetail)
                layoutControlRow (row, x, w, y);

        y += px (norma::core::space::s4);
        stripLabelBounds = { x, y, w, labelH };
        y += labelH + px (norma::core::space::s2);
        const int cellH = px (norma::core::size::controlSm);
        stripBounds = { x, y, w, cellH };
        const int cellGap = px (norma::core::space::s2);
        const int cellW = juce::jmax (px (norma::core::space::s6), (w - 11 * cellGap) / 12);
        for (size_t i = 0; i < stripCellBounds.size(); ++i) {
            stripCellBounds[i] = { x + static_cast<int> (i) * (cellW + cellGap), y, cellW, cellH };
            stripAreas[i].setBounds (stripCellBounds[i]);
        }
        y += cellH + gap;

        saveBounds = { x, y, px (norma::core::space::s48 * 3.0f), ctrlSm };
        savePresetButton.setBounds (saveBounds);
        y += ctrlSm + gap;
        magentaLeftBounds.setBottom (juce::jmax (magentaLeftBounds.getBottom(), y));
    }

    // Right card: Guidance & Timing (2 compact columns).
    {
        auto right = magentaRightBounds.reduced (pad, gap);
        const int rx = right.getX();
        const int rw = right.getWidth();
        const int colGap = pad;
        const int colW = std::max (1, (rw - colGap) / 2);
        int y0 = right.getY() + labelH + gap;
        int y1 = y0;

        auto placeControl = [&] (ui::Control ctrl, int cx, int& cy) {
            for (auto& row : controlRows) {
                if (row.control == ctrl) {
                    layoutControlRow (row, cx, colW, cy);
                    cy += px (norma::core::space::s4);
                }
            }
        };

        placeControl (ui::Control::mirror, rx, y0);
        mirrorLabelBounds = { rx, y0, colW / 3, ctrlSm };
        const int modeW = juce::jmax (px (norma::core::space::s32), (colW - mirrorLabelBounds.getWidth() - px (norma::core::space::s4)) / 2);
        mirrorModeBounds[0] = { rx + colW - 2 * modeW - px (norma::core::space::s4), y0, modeW, ctrlSm };
        mirrorModeBounds[1] = { rx + colW - modeW, y0, modeW, ctrlSm };
        mirrorModeButtons[0].setBounds (mirrorModeBounds[0]);
        mirrorModeButtons[1].setBounds (mirrorModeBounds[1]);
        y0 += ctrlSm + gap;

        const int linkW = px (norma::core::space::s48 * 1.6f);
        tighterBounds = { rx, y0, std::max (1, colW - linkW - gap), ctrlSm };
        linkToggleBounds = { rx + colW - linkW, y0, linkW, ctrlSm };
        tighterToggle.setBounds (tighterBounds);
        linkToggle.setBounds (linkToggleBounds);
        y0 += ctrlSm + gap;
        placeControl (ui::Control::tightness, rx, y0);
        if (! current.state.styleLink) {
            fineLabelBounds = { rx, y0, colW / 2, labelH };
            fineValueBounds = { rx + colW / 2, y0, colW / 2, labelH };
            y0 += labelH + px (norma::core::space::s2);
            fineSliderBounds = { rx, y0, colW, ctrlSm };
            fineSlider.setBounds (fineSliderBounds);
            y0 += ctrlSm + gap;
        } else {
            fineLabelBounds = {};
            fineValueBounds = {};
            fineSliderBounds = {};
            fineSlider.setBounds ({});
        }

        const int cx1 = rx + colW + colGap;
        placeControl (ui::Control::roleStrength, cx1, y1);
        placeControl (ui::Control::range, cx1, y1);
        placeControl (ui::Control::memory, cx1, y1);

        listenFirstLabelBounds = { cx1, y1, colW, labelH };
        y1 += labelH + px (norma::core::space::s2);
        const int lfGap = px (norma::core::space::s4);
        const int lfW = juce::jmax (px (norma::core::space::s24), (colW - 3 * lfGap) / 4);
        for (size_t i = 0; i < listenFirstButtons.size(); ++i) {
            listenFirstBounds[i] = { cx1 + static_cast<int> (i) * (lfW + lfGap), y1, lfW, ctrlSm };
            listenFirstButtons[i].setBounds (listenFirstBounds[i]);
        }
        y1 += ctrlSm + gap;

        // Bottom row across right card: Split + Timing + Reset feel.
        int by = juce::jmax (y0, y1);
        cutoffLabelBounds = { rx, by, px (norma::core::space::s32), ctrlSm };
        cutoffMinusBounds = { cutoffLabelBounds.getRight(), by, px (norma::core::space::s20), ctrlSm };
        cutoffValueBounds = { cutoffMinusBounds.getRight(), by, px (norma::core::space::s24), ctrlSm };
        cutoffPlusBounds = { cutoffValueBounds.getRight(), by, px (norma::core::space::s20), ctrlSm };
        cutoffMinus.setBounds (cutoffMinusBounds);
        cutoffPlus.setBounds (cutoffPlusBounds);

        timingLabelBounds = { cutoffPlusBounds.getRight() + gap, by, px (norma::core::space::s48), ctrlSm };
        timingMinusBounds = { timingLabelBounds.getRight(), by, px (norma::core::space::s20), ctrlSm };
        timingValueBounds = { timingMinusBounds.getRight(), by, px (norma::core::space::s48), ctrlSm };
        timingPlusBounds = { timingValueBounds.getRight(), by, px (norma::core::space::s20), ctrlSm };
        timingMinus.setBounds (timingMinusBounds);
        timingPlus.setBounds (timingPlusBounds);

        resetFeelBounds = { rx + rw - px (norma::core::space::s48 * 2.0f), by, px (norma::core::space::s48 * 2.0f), ctrlSm };
        resetFeelButton.setBounds (resetFeelBounds);
        by += ctrlSm + px (norma::core::space::s4);
        detailsHeadroomBounds = { rx, by, rw, labelH };
        by += labelH + gap;
        magentaRightBounds.setBottom (juce::jmax (magentaRightBounds.getBottom(), by));
    }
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
    const auto& daw = laf.daw();
    g.fillAll (NormaLookAndFeel::colour (theme.surface_chrome));
    g.setColour (NormaLookAndFeel::colour (theme.line_divider));
    g.fillRect (headerRuleBounds);

    if (! current.active)
    {
        g.setFont (headingFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText ("This player was removed.", headerBounds.reduced (px (norma::core::space::s16), 0),
                    juce::Justification::centredLeft, true);
        return;
    }

    const int stripeH = px (norma::core::size::iconLg);
    g.setColour (NormaLookAndFeel::colour (daw.track_player));
    g.fillRoundedRectangle (static_cast<float> (px (norma::core::space::s12)),
                            static_cast<float> (headerBounds.getCentreY() - stripeH / 2),
                            norma::core::space::s4,
                            static_cast<float> (stripeH),
                            norma::core::radius::xs);

    g.setFont (headingFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_primary));
    g.drawText (current.name, nameBounds, juce::Justification::centredLeft, true);

    g.setFont (labelFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));

    for (const auto& separatorBounds : headerSeparatorBounds)
        g.drawText (current.separatorText, separatorBounds, juce::Justification::centred, false);

    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText (current.styleLine, styleBounds, juce::Justification::centredLeft, true);

    const auto tone = toneColour (current.badge.tone, theme, daw);
    auto badge = badgeBounds.toFloat().reduced (0.0f,
                                                static_cast<float> (px (norma::core::space::s6)));
    g.setColour (tone.withAlpha (0.14f));
    g.fillRoundedRectangle (badge, norma::core::radius::sm);
    g.setColour (tone.withAlpha (0.45f));
    g.drawRoundedRectangle (badge, norma::core::radius::sm, norma::core::border::width);
    g.setFont (labelFont);
    g.setColour (tone);
    g.drawText (current.badgeFull, badgeBounds.reduced (px (norma::core::space::s6), 0),
                juce::Justification::centredLeft, true);

    g.setFont (metaFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText (current.headroom, headroomBounds, juce::Justification::centredLeft, true);
}

void KomitesPlayerEditorView::Impl::paintCard (juce::Graphics& g, const juce::Rectangle<int>& bounds)
{
    if (bounds.isEmpty())
        return;
    const auto& theme = laf.theme();
    const auto f = bounds.toFloat().reduced (norma::core::border::width * 0.5f);
    g.setColour (NormaLookAndFeel::colour (theme.surface_base));
    g.fillRoundedRectangle (f, norma::core::radius::md);
    g.setColour (NormaLookAndFeel::colour (theme.line_divider));
    g.drawRoundedRectangle (f, norma::core::radius::md, norma::core::border::width);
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

    // A meter or header repaint only touches one card: skip the others (U4-13).
    const auto clip = g.getClipBounds();

    if (activeTab == Tab::sections) {
        paintSectionsTab (g);
        return;
    }

    if (activeTab == Tab::magenta) {
        paintMagentaTab (g);
        return;
    }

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

    paintCard (g, playsRegion);
    paintColumnLabel (g, playsLabelBounds, "SOUND & PROMPT");

    g.setFont (metaFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Magenta style prompt", styleLabelBounds, juce::Justification::centredLeft, true);

    auto well = dropBounds.toFloat();
    g.setColour (NormaLookAndFeel::colour (theme.surface_sunken));
    g.fillRoundedRectangle (well, norma::core::radius::sm);

    g.setColour (NormaLookAndFeel::colour (theme.line_edge));
    g.fillPath (dropDashedPath);

    if (current.state.styleClip.isEmpty())
    {
        g.setFont (metaFont);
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

        g.setFont (labelFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
        g.drawText (middleTruncate (labelFont, juce::File (current.state.styleClip).getFileName(),
                                    nameArea.getWidth()),
                    nameArea, juce::Justification::centredLeft, false);

        g.setFont (metaFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText ("Words " + juce::String::fromUTF8 ("\xe2\x86\x94") + " Clip",
                    clipWeightLabelBounds, juce::Justification::centredLeft, true);
    }

    g.setFont (metaFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Style strip", stripLabelBounds, juce::Justification::centredLeft, true);

    for (size_t i = 0; i < stripCellBounds.size(); ++i)
    {
        const auto& cell = stripCells[i];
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

    paintCard (g, listensRegion);
    paintColumnLabel (g, listensLabelBounds, "LISTENS TO");

    for (size_t i = 0; i < current.listenRows.size() && i < listenNoteBounds.size(); ++i)
    {
        const auto& row = current.listenRows[static_cast<int> (i)];
        g.setFont (metaFont);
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

    g.setFont (metaFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawFittedText (current.footnote, listenFootnoteBounds, juce::Justification::centredLeft, 1);
}

void KomitesPlayerEditorView::Impl::paintFeel (juce::Graphics& g)
{
    ++counters.feelPaints;
    paintCard (g, feelRegion);
    paintColumnLabel (g, feelLabelBounds, "FEEL");

    for (const auto& row : controlRows) {
        if (row.control == ui::Control::follow || row.control == ui::Control::style
            || row.control == ui::Control::variation || row.control == ui::Control::interact)
            paintControlRow (g, row);
    }
}

void KomitesPlayerEditorView::Impl::paintSectionsTab (juce::Graphics& g)
{
    const auto& theme = laf.theme();
    paintCard (g, sectionsCardBounds);
    paintColumnLabel (g, sectionsLabelBounds, "SECTIONS");

    if (sections.empty()) {
        g.setFont (labelFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText ("Add arrangement sections (markers) above to steer style, energy, and silence per section.",
                    sectionsCardBounds.reduced (px (norma::core::space::s16)),
                    juce::Justification::centred, true);
        return;
    }

    for (size_t i = 0; i < sectionRows.size() && i < sections.size(); ++i) {
        const auto& row = *sectionRows[i];
        const auto& info = sections[i];
        if (row.rowBounds.isEmpty())
            continue;

        if (info.currentSection) {
            g.setColour (NormaLookAndFeel::colour (theme.accent_fill));
            g.fillRect (row.rowBounds.getX(), row.rowBounds.getY() + px (norma::core::space::s4),
                        px (norma::core::focus::width),
                        row.rowBounds.getHeight() - 2 * px (norma::core::space::s4));
        }

        auto nameArea = row.nameBounds;
        const int rangeWidth = static_cast<int> (
            std::ceil (juce::GlyphArrangement::getStringWidth (metaFont, info.rangeText))) + 2;
        auto rangeArea = nameArea.removeFromRight (juce::jmin (rangeWidth, nameArea.getWidth()));

        g.setFont (labelFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_primary));
        g.drawText (middleTruncate (labelFont, info.name, nameArea.getWidth()), nameArea,
                    juce::Justification::centredLeft, false);

        g.setFont (metaFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText (info.rangeText, rangeArea, juce::Justification::centredRight, true);
    }
}

void KomitesPlayerEditorView::Impl::paintMagentaTab (juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const auto& daw = laf.daw();
    const int pad = px (norma::core::space::s12);
    const int gap = px (norma::core::space::s8);
    const int labelH = px (norma::core::text::meta.lineHeight);

    paintCard (g, magentaLeftBounds);
    paintCard (g, magentaRightBounds);

    paintColumnLabel (g, { magentaLeftBounds.getX() + pad, magentaLeftBounds.getY() + gap,
                           magentaLeftBounds.getWidth() - 2 * pad, labelH },
                      "STYLE EXPLORATION");
    paintColumnLabel (g, { magentaRightBounds.getX() + pad, magentaRightBounds.getY() + gap,
                           magentaRightBounds.getWidth() - 2 * pad, labelH },
                      "GUIDANCE & TIMING");

    g.setFont (metaFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Nudge style", nudgeLabelBounds, juce::Justification::centredLeft, true);

    static const std::array<juce::String, 3> nudgeNames { "broad", "medium", "fine" };
    for (size_t i = 0; i < nudgeNames.size(); ++i) {
        g.setFont (metaFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
        g.drawText (nudgeNames[i], nudgeNameBounds[i], juce::Justification::centredLeft, true);
        g.setFont (laf.makeFont (norma::core::text::meta, true));
        g.setColour (NormaLookAndFeel::colour (theme.text_primary));
        g.drawText (juce::String (current.state.nudge[i]), nudgeValueBounds[i],
                    juce::Justification::centred, false);
    }

    g.setFont (metaFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Wander", wanderLabelBounds, juce::Justification::centredLeft, true);
    g.drawText ("Style strip", stripLabelBounds, juce::Justification::centredLeft, true);

    for (size_t i = 0; i < stripCellBounds.size(); ++i) {
        const auto& cell = stripCells[i];
        const auto rect = stripCellBounds[i].toFloat();
        g.setColour (NormaLookAndFeel::colour (cell.active ? daw.track_player : theme.surface_raised));
        g.fillRoundedRectangle (rect, norma::core::radius::xs);
        g.setColour (NormaLookAndFeel::colour (cell.active ? theme.surface_sunken : theme.text_tertiary));
        g.setFont (laf.makeFont (norma::core::text::meta, true));
        g.drawText (cell.token >= 0 ? juce::String (cell.token) : juce::String(),
                    stripCellBounds[i], juce::Justification::centred, false);
    }

    for (const auto& row : controlRows) {
        if (row.control == ui::Control::styleDetail || row.control == ui::Control::mirror
            || row.control == ui::Control::tightness || row.control == ui::Control::roleStrength
            || row.control == ui::Control::range || row.control == ui::Control::memory)
            paintControlRow (g, row);
    }

    g.setFont (metaFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Listen first", listenFirstLabelBounds, juce::Justification::centredLeft, true);

    if (fineLabelBounds.getWidth() > 0) {
        g.setFont (metaFont);
        g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
        g.drawText ("Fine", fineLabelBounds, juce::Justification::centredLeft, true);
        g.setFont (laf.makeFont (norma::core::text::meta, true));
        g.setColour (NormaLookAndFeel::colour (theme.text_primary));
        g.drawText (ui::formatValue (ui::Control::tightness, current.state.fineStyle), fineValueBounds,
                    juce::Justification::centredRight, true);
    }

    g.setFont (metaFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText ("Split", cutoffLabelBounds, juce::Justification::centredLeft, true);
    g.setFont (laf.makeFont (norma::core::text::meta, true));
    g.setColour (NormaLookAndFeel::colour (theme.text_primary));
    g.drawText (juce::String (current.state.cutoff), cutoffValueBounds, juce::Justification::centred, false);

    g.setFont (metaFont);
    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText ("Mirror mode", mirrorLabelBounds, juce::Justification::centredLeft, true);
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

    paintCard (g, takesRegion);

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
    const int barHeight = px (norma::core::size::bar + norma::core::space::s4);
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
    impl->setActiveTab (Impl::Tab::sections);
    resized();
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
