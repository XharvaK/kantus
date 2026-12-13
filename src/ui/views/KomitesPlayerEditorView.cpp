#include "ui/views/KomitesPlayerEditorView.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesListenHub.h"
#include "engine/ProjectController.h"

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

juce::String separator()
{
    return juce::String::fromUTF8 (" \xc2\xb7 ");
}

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

    //==============================================================================
    // Body

    void layoutBody();
    void layoutPlays();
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
    void refreshNow();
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
                     KomitesController::Undo undo = KomitesController::Undo::newStep);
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
    void showListenPresetMenu();
    void keepLastNow (juce::String* errorOut);
    int beatsPerBar() const;
    double currentBpm() const;
    int listenFirstFramesForBars (int bars) const;

    void setDetailsOpen (bool open);
    void toggleListen (const juce::String& listenedTrackId);
    void setControlPercent (ui::Control control, float percent);
    void setStyleText (const juce::String& text);
    bool clickKeepLast (juce::String& error);

    //==============================================================================
    struct Current
    {
        bool active = false;
        juce::String name;
        KomitesController::PlayerState state;
        ui::Badge badge;
        juce::String styleLine, headroom, presetLabel, footnote, takesTitle;
        ui::TrackFacts facts;
        juce::Array<ui::ListenSource> sources;
        juce::Array<ui::ListenRow> listenRows;
        juce::Array<float> listenPeaks;
        juce::Array<ui::TakeRow> takeRows;
        juce::Array<int> takeNumbers;
        std::vector<TakeHit> takeHits;
        bool monitoring = false;
        bool liveSourceOn = false;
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
    juce::TextButton dropWell;
    std::array<juce::TextButton, 3> nudgeMinus;
    std::array<juce::TextButton, 3> nudgePlus;
    juce::TextButton nudgeRoll { "Roll" };
    std::array<juce::TextButton, 3> wanderButtons;
    juce::TextButton savePresetButton { "Save as preset..." };
    std::array<TooltipArea, 12> stripAreas;
    std::array<juce::Rectangle<int>, 12> stripCellBounds;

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
    juce::Rectangle<int> listenFootnoteBounds;

    // Feel
    std::array<ControlRow, 9> controlRows;
    juce::Slider fineSlider;
    bool fineDragging = false;
    bool fineGestureActive = false;
    double fineLastSentMs = 0.0;
    float fineLastSentValue = 0.0f;
    juce::ToggleButton tighterToggle { "Tighter style" };
    juce::ToggleButton linkToggle { "Link" };
    juce::TextButton detailsButton;
    std::array<juce::TextButton, 4> listenFirstButtons;
    std::array<juce::TextButton, 2> mirrorModeButtons;
    juce::TextButton cutoffMinus { "-" };
    juce::TextButton cutoffPlus { "+" };
    juce::TextButton timingMinus { "-" };
    juce::TextButton timingPlus { "+" };
    juce::TextButton resetFeelButton { "Reset feel" };

    juce::Rectangle<int> feelLabelBounds, tighterBounds, detailsToggleBounds;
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
    juce::Rectangle<int> takesLabelBounds, takesTitleBounds, takeRowsBounds;
    std::vector<juce::Rectangle<int>> takeRowBounds;
    juce::Rectangle<int> keepLastBounds, convertBounds;

    // Regions in body coordinates
    juce::Rectangle<int> playsRegion, listensRegion, feelRegion, takesRegion;

    juce::String headerSignature, playsSignature, listensSignature, feelSignature, takesSignature;
    juce::String lastHeaderSignature, lastPlaysSignature, lastListensSignature,
                 lastFeelSignature, lastTakesSignature;
    juce::Array<float> lastPeaks;
    std::vector<std::pair<double, std::uint64_t>> lateHistory;
    bool lastEnabled = true;
    bool coloursDirty = true;
    bool wasActive = false;
    bool refreshing = false;
    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Impl)
};

//==================================================================================================
KomitesPlayerEditorView::Impl::Impl (KomitesPlayerEditorView& owner, AudioSession& audioSession,
                                     NormaLookAndFeel& lookAndFeel)
    : view (owner), session (audioSession), laf (lookAndFeel), trackId (te::EditItemID())
{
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
    askButton.setTooltip ("Comes with section styles");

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

    dropWell.setButtonText (glyphDown() + "  Clip styles come with L4");
    dropWell.setEnabled (false);
    dropWell.setTooltip ("Clip styles come with L4");
    dropWell.setColour (juce::TextButton::buttonColourId,
                        NormaLookAndFeel::colour (laf.theme().surface_sunken).withAlpha (0.0f));
    dropWell.setColour (juce::TextButton::buttonOnColourId,
                        NormaLookAndFeel::colour (laf.theme().surface_sunken).withAlpha (0.0f));
    body.addAndMakeVisible (dropWell);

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

    const std::array<ui::Control, 9> controls { ui::Control::follow, ui::Control::style,
                                                ui::Control::variation, ui::Control::mirror,
                                                ui::Control::roleStrength, ui::Control::range,
                                                ui::Control::tightness, ui::Control::memory,
                                                ui::Control::styleDetail };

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
        juce::String ignored;
        keepLastNow (&ignored);
    };
    body.addAndMakeVisible (keepLastButton);

    convertButton.setEnabled (false);
    convertButton.setTooltip ("Comes with L5");
    body.addAndMakeVisible (convertButton);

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
                                                KomitesController::Undo undo)
{
    if (auto* track = findTrack())
        if (auto* controller = session.getKomitesController())
            controller->setState (*track, state, undo);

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
        source.isLive = project.isTrackMonitoring (*other);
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

    current.badge = ui::trackStateFor (current.facts);
    current.styleLine = ui::styleLine (*state);
    current.presetLabel = ui::listenPresetLabel (current.sources, state->listensTo) + " " + glyphChevronDown();
    current.footnote = ui::listenFootnote (current.liveSourceOn, roundTripMs);
    current.monitoring = project.isTrackMonitoring (*track);
    current.wander = ui::wanderFor (state->wanderSeconds);
    current.listenFirstBars = ui::listenFirstBars (state->listenFirstFrames, currentBpm(), beatsPerBar());

    const auto& transport = edit.getTransport();
    const bool cycling = transport.looping.get();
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

    current.takesTitle = ui::takesTitle (cycling, {}, firstBar, lastBar);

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

    headerSignature = current.name + "|" + current.styleLine + "|" + current.badge.full() + "|"
                      + current.badge.tooltip + "|" + current.headroom + "|"
                      + (current.monitoring ? "1" : "0") + "|" + (current.active ? "1" : "0");

    playsSignature = state->role + "|" + state->styleText + "|" + tokens + "|"
                     + juce::String (state->nudge[0]) + "," + juce::String (state->nudge[1]) + ","
                     + juce::String (state->nudge[2]) + "|" + juce::String (state->wanderSeconds)
                     + "|" + (state->tighterStyle ? "1" : "0") + "|"
                     + juce::String (state->styleLevels);

    listensSignature = current.presetLabel + "|" + current.footnote + "|" + listens;
    feelSignature = controls + "|" + juce::String (state->coarseStyle) + "|"
                    + juce::String (state->fineStyle) + "|" + (state->styleLink ? "1" : "0")
                    + "|" + (state->tighterStyle ? "1" : "0")
                    + "|" + (isDetailsOpen() ? "1" : "0") + "|" + state->mirrorMode + "|"
                    + juce::String (state->timingOffsetMs) + "|" + juce::String (state->cutoff) + "|"
                    + juce::String (current.listenFirstBars) + "|" + current.headroom;
    takesSignature = current.takesTitle + "|" + takes;

    return true;
}

void KomitesPlayerEditorView::Impl::refreshNow()
{
    if (refreshing)
        return;

    const juce::ScopedValueSetter<bool> guard (refreshing, true);

    const bool active = buildCurrent();
    updateComponents();
    updateEnabled();

    if (body.getWidth() > 0)
        layoutBody();

    if (! active)
    {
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
        return;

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

    const auto strip = ui::styleStrip (current.state.styleTokens, current.state.styleLevels);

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
}

void KomitesPlayerEditorView::Impl::updateEnabled()
{
    const bool active = current.active;

    if (active == lastEnabled)
        return;

    lastEnabled = active;
    body.setEnabled (active);
    liveToggle.setEnabled (active);
    freshButton.setEnabled (active);
    askButton.setEnabled (false);
    savePresetButton.setEnabled (false);
    dropWell.setEnabled (false);
    convertButton.setEnabled (false);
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
    const int pad = px (norma::core::space::s16);
    const int gap = px (norma::core::space::s16);
    const int minWidth = px (norma::core::space::s16 * 71.25f); // 1140 px
    int width = juce::jmax (minWidth, viewport.getMaximumVisibleWidth());
    const bool wide = width >= px (norma::core::space::s16 * 80.0f); // 1280 px

    if (wide)
        width = juce::jmax (width, px (norma::core::space::s16 * 81.25f)); // 1300 px

    const int playsWidth = px (norma::core::space::s16 * 25.0f);   // 400 px
    const int listensWidth = px (norma::core::space::s16 * 21.25f); // 340 px
    const int feelWidth = px (norma::core::space::s16 * 20.0f);     // 320 px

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
    dropWell.setBounds (dropBounds);
    y += dropBounds.getHeight() + px (norma::core::space::s12);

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

    const std::array<ui::Control, 4> mainControls { ui::Control::follow, ui::Control::style,
                                                     ui::Control::variation, ui::Control::mirror };

    for (auto control : mainControls)
        for (auto& row : controlRows)
            if (row.control == control)
                layoutControlRow (row, x, width, y);

    tighterBounds = { x, y, width, controlHeight };
    tighterToggle.setBounds (tighterBounds);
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

    keepLastBounds = { x, y, juce::jmin (width, px (norma::core::space::s16 * 10)), px (norma::core::size::controlMd) };
    keepLastButton.setBounds (keepLastBounds);
    y += keepLastBounds.getHeight() + px (norma::core::space::s8);

    convertBounds = { x, y, juce::jmin (width, px (norma::core::space::s16 * 9)), px (norma::core::size::controlMd) };
    convertButton.setBounds (convertBounds);
    y += convertBounds.getHeight();

    takesRegion.setBottom (y);
}

//==================================================================================================
// Paint
//==================================================================================================
void KomitesPlayerEditorView::Impl::paintHeader (juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll (NormaLookAndFeel::colour (theme.surface_chrome));
    g.setColour (NormaLookAndFeel::colour (theme.line_edge));
    g.fillRect (headerRuleBounds);

    if (! current.active)
    {
        g.setFont (laf.makeFont (norma::core::text::heading));
        g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
        g.drawText ("This player was removed.", headerBounds.reduced (px (norma::core::space::s16), 0),
                    juce::Justification::centredLeft, true);
        return;
    }

    g.setFont (laf.makeFont (norma::core::text::heading));
    g.setColour (NormaLookAndFeel::colour (theme.text_primary));
    g.drawText (current.name, nameBounds, juce::Justification::centredLeft, true);

    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));

    for (const auto& separatorBounds : headerSeparatorBounds)
        g.drawText (separator().trim(), separatorBounds, juce::Justification::centred, false);

    g.setColour (NormaLookAndFeel::colour (theme.text_secondary));
    g.drawText (current.styleLine, styleBounds, juce::Justification::centredLeft, true);

    const auto tone = toneColour (current.badge.tone, theme, laf.daw());
    auto badge = badgeBounds.toFloat().reduced (0.0f,
                                                static_cast<float> (px (norma::core::space::s6)));
    g.setColour (tone.withAlpha (0.14f));
    g.fillRoundedRectangle (badge, norma::core::radius::sm);
    g.setColour (NormaLookAndFeel::colour (theme.line_edge));
    g.drawRoundedRectangle (badge, norma::core::radius::sm, norma::core::border::width);
    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (tone);
    g.drawText (current.badge.full(), badgeBounds.reduced (px (norma::core::space::s6), 0),
                juce::Justification::centredLeft, true);

    g.setFont (laf.makeFont (norma::core::text::meta));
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

    paintPlays (g);
    paintListens (g);
    paintFeel (g);
    paintTakes (g);
}

void KomitesPlayerEditorView::Impl::paintPlays (juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const auto& daw = laf.daw();

    paintColumnLabel (g, playsLabelBounds, "PLAYS");

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (NormaLookAndFeel::colour (theme.text_tertiary));
    g.drawText ("Style", styleLabelBounds, juce::Justification::centredLeft, true);

    auto well = dropBounds.toFloat();
    g.setColour (NormaLookAndFeel::colour (theme.surface_sunken));
    g.fillRoundedRectangle (well, norma::core::radius::sm);

    juce::Path wellPath;
    wellPath.addRoundedRectangle (well, norma::core::radius::sm);
    juce::Path dashed;
    const float dashes[] { norma::core::space::s4, norma::core::space::s4 };
    juce::PathStrokeType (norma::core::border::width)
        .createDashedStroke (dashed, wellPath, dashes, 2);
    g.setColour (NormaLookAndFeel::colour (theme.line_edge));
    g.fillPath (dashed);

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

    const auto strip = ui::styleStrip (current.state.styleTokens, current.state.styleLevels);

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
}

void KomitesPlayerEditorView::Impl::paintFeel (juce::Graphics& g)
{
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
    repaint();
    resized();
    impl->refreshNow();
}

void KomitesPlayerEditorView::timerCallback()
{
    impl->refreshNow();
}

juce::String KomitesPlayerEditorView::getHeaderStateTextForTesting() const
{
    return impl->current.active ? impl->current.badge.full() : juce::String ("This player was removed.");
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

void KomitesPlayerEditorView::refreshForTesting()
{
    impl->refreshNow();
}

} // namespace kantus::komites
