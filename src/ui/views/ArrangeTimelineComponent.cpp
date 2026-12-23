#include "ui/views/ArrangeTimelineComponent.h"

#include "engine/PatternKit.h"
#include "engine/PerfUiCounters.h"

#include "engine/Profiling.h"
#include "ui/views/ChannelStripComponent.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/TrimProcessor.h"
#include "engine/ArrangementController.h"
#include "engine/VolumeShape.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/ChordLine.h"
#include "engine/AutomationController.h"
#include "engine/CommentStore.h"
#include "engine/CycleController.h"
#include "engine/DrumMachineKitController.h"
#include "engine/ExportController.h"
#include "engine/MidiSongImport.h"
#include "engine/FlexController.h"
#include "engine/FreezeController.h"
#include "engine/KomitesPlugins.h"
#include "engine/PatchLibrary.h"
#include "engine/MarkerController.h"
#include "engine/PunchController.h"
#include "engine/SongSketch.h"
#include "engine/TempoGrid.h"
#include "engine/RegionController.h"
#include "engine/TempoMapController.h"
#include "engine/TrackStacks.h"
#include "engine/UndoScope.h"
#include "ui/AutomationModeMenu.h"
#include "ui/LeadInMenu.h"
#include "ui/TextFit.h"
#include "ui/TrackColours.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <limits>

namespace kantus {

namespace {

int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
}

KantusIcon iconForArrangeTool(ArrangeTool tool) noexcept
{
    switch (tool) {
        case ArrangeTool::pointer: return KantusIcon::pointer;
        case ArrangeTool::pencil: return KantusIcon::pencil;
        case ArrangeTool::eraser: return KantusIcon::eraser;
        case ArrangeTool::scissors: return KantusIcon::scissors;
        case ArrangeTool::join: return KantusIcon::join;
        case ArrangeTool::mute: return KantusIcon::muteTool;
        case ArrangeTool::solo: return KantusIcon::soloTool;
        case ArrangeTool::marquee: return KantusIcon::marquee;
        case ArrangeTool::fade: return KantusIcon::fadeTool;
    }

    return KantusIcon::pointer;
}

// All UI geometry derived strictly from norma::core tokens (NRM-LAY-001).
constexpr float kSpace2 = norma::core::space::s2;
constexpr float kSpace4 = norma::core::space::s4;
constexpr float kSpace6 = norma::core::space::s6;
constexpr float kSpace8 = norma::core::space::s8;
constexpr float kSpace12 = norma::core::space::s12;
constexpr float kSpace16 = norma::core::space::s16;
constexpr float kSpace20 = norma::core::space::s20;
constexpr float kSpace24 = norma::core::space::s24;
constexpr float kSpace32 = norma::core::space::s32;
constexpr float kSpace48 = norma::core::space::s48;

constexpr float kControlSm = norma::core::size::controlSm;
constexpr float kIconSm = norma::core::size::iconSm;
constexpr float kIconLg = norma::core::size::iconLg;

constexpr float kRadiusXs = norma::core::radius::xs;
constexpr float kRadiusSm = norma::core::radius::sm;
constexpr float kBorderW = norma::core::border::width;
constexpr float kFocusW = norma::core::focus::width;

// Live clip drag writes the model at most 15 times a second; mouse up always writes the
// final position (plan 22 item E-09).
constexpr double kClipDragWriteIntervalMs = 1000.0 / 15.0;

constexpr float kHeaderColW = kSpace48 * 6.0f + kSpace8;
// Minimum hit target (Norma: 24 px). Drawn sizes stay smaller where the design calls for them.
constexpr float kHitTargetMin = kSpace24;
constexpr float kCycleStripH = kSpace20;                   // 20 px upper Cycle strip (smallest token that clears 20 px)
constexpr float kPunchStripH = kSpace20;                   // 20 px lower Autopunch strip
constexpr float kTempoLaneH = kSpace20;                    // 20 px Tempo change lane
constexpr float kSignatureLaneH = kSpace20;                // 20 px Signature change lane
constexpr float kRulerBarH = kSpace20 + kSpace2;           // 22 px bar numbers band between the strips
constexpr float kRulerBaseH = kRulerBarH + kCycleStripH;    // Cycle is always shown; the rest is optional
constexpr float kCycleBarH = kIconSm - kSpace4;            // 10 px Cycle pill inside upper strip
constexpr float kLaneChipH = kSpace16;                     // 16 px change chip inside a lane
constexpr float kLaneChipPad = kSpace6;
constexpr float kLaneChipMinW = kSpace32;
constexpr float kLaneChipMaxW = kSpace48 + kSpace20;
constexpr float kLaneLabelGap = kSpace48;
// Two header rows: the name line and the volume fader, with token padding above and between.
constexpr float kTrackHeaderRowsH = kControlSm * 2.0f + kSpace2 + kSpace8;
constexpr float kDefaultTrackH = kTrackHeaderRowsH;
constexpr float kMinTrackH = kControlSm + kSpace8;   // one row: the name line only
constexpr float kMaxTrackH = kSpace48 * 4.0f;
constexpr float kFolderTrackH = kTrackHeaderRowsH;
constexpr float kTakeLaneH = kSpace32 + kSpace8;
constexpr float kArrangementLaneH = kSpace32;               // the section blocks
constexpr float kMarkerFlagStripH = kSpace20;              // the flags above them, when the song has any
constexpr float kMarkerFlagMaxW = kSpace48 * 2.5f;
constexpr float kChordLaneH = kSpace32;
constexpr float kScrollbarW = kSpace12;
constexpr float kClipHeaderH = kIconLg;
constexpr float kHandleZone = kSpace8;
constexpr float kAutoNodeRadius = kSpace4;
constexpr float kAutoNodeActiveRadius = kSpace6;
constexpr float kMinPxPerBeat = kSpace8;
constexpr float kDefaultPxPerBeat = kSpace24;
constexpr float kMaxPxPerBeat = kSpace48 * 4.0f;
constexpr float kTickBarH = kSpace8;
constexpr float kTickBeatH = kSpace4;
constexpr float kBadgeW = kSpace32 + kSpace4;

/** Menu entries of addRecordingItems(), away from the numbers each menu uses itself. */
enum RecordingItem { kPlayOnAnother = 300, kNotesFromHum, kNotesFromBass, kNotesFromChords, kNotesFromDrums, kMakeSong };
constexpr float kMinClipPx = kSpace4;
constexpr float kPlayheadCapHalfW = kSpace4;
constexpr float kPlayheadCapH = kSpace8;
constexpr float kAutoBadgeW = kSpace32;
constexpr float kAutoDbPillW = kSpace48 + kSpace12;
constexpr float kHorizontalWheelPanPx = kSpace48 * 2.0f;   // 96 px per wheel step

// Opacity & signal ratios (not colors or pixel literals).
constexpr float kAlphaBarGrid = 0.24f;
constexpr float kAlphaRegionFill = 0.36f;         // one flat ink for the whole region, name row included
constexpr float kAlphaMutedFill = 0.55f;
constexpr float kAlphaMutedWave = 0.40f;
const char* const kSilentWord = "Silent";        // in the lane of a player, where it rests
constexpr float kAlphaSilentTrackVeil = 0.62f;   // over the regions of a track that makes no sound now
constexpr float kAlphaLeadIn = 0.24f;            // the wedge of a lead-in on the section before
constexpr float kAlphaWaveform = 0.88f;
constexpr float kAlphaFadeVeil = 0.35f;
constexpr float kAlphaTakeDim = 0.14f;
constexpr float kAlphaTakeActive = 0.30f;
constexpr float kAlphaAutoVeil = 0.28f;
constexpr float kAlphaMarqueeFill = 0.22f;
constexpr float kAlphaCycleInactive = 0.26f;
constexpr float kAlphaHoverBar = 0.45f;          // hovered Cycle or Autopunch bar
constexpr float kAlphaUnpoweredVeil = 0.55f;     // track header over an unpowered track
constexpr float kAlphaTakeLaneRecess = 0.55f;    // take lane background behind its takes
constexpr float kAlphaBarTick = 0.6f;            // bar-start tick in the ruler
constexpr float kAlphaEdgeLine = 0.5f;           // loop boundary line drawn across a region body
constexpr float kAlphaWaveCentreLine = 0.45f;    // centre line of a waveform
constexpr float kAlphaFadeCurve = 0.8f;          // fade curve drawn over a fade veil
constexpr float kAlphaCompSplit = 0.6f;          // comp segment boundary inside a take folder
constexpr float kAlphaTakeMidi = 0.8f;           // MIDI notes inside a take folder body
constexpr float kAlphaTakeWaveform = 0.75f;      // audio take waveform inside a take folder
constexpr float kAlphaTakeCentreLine = 0.4f;     // flat centre line of an empty take waveform
constexpr float kAlphaRecordBlock = 0.32f;       // recording block on a track lane
constexpr float kAlphaCurveLine = 0.75f;         // single automation value line
constexpr float kAlphaSelectedLift = 0.06f;      // extra fill on a selected clip
constexpr float kAlphaTakeHighlightScale = 1.6f; // comp swipe preview, relative to the marquee fill
constexpr float kPeakDecayFactor = 0.82f;
constexpr float kMinVisiblePeak = 0.005f;
constexpr float kDefaultThumbVerticalZoom = 0.92f;
constexpr double kZoomKeyStep = 1.25;           // Cmd+Right zooms in by this factor, Cmd+Left by its inverse
constexpr double kZoomWheelBase = 1.22;         // Alt+scroll zoom base per wheel step
constexpr double kZoomSelectionPad = 1.15;      // Zoom to Selection leaves this much room around the span

constexpr double kMinTimelineBeats = 128.0;
constexpr double kBeatsPerBarSnap = 4.0;   // snap division 4.0 means Bar (map aware)
constexpr double kMinClipBeats = 0.25;
constexpr double kBeatEpsilon = 1.0e-4;
constexpr double kSplitEdgeMarginSec = 1.0e-3;
constexpr int kThumbnailResolutionSamples = 512;
constexpr int kMaxLoopDrawIterations = 512;

juce::String middotSep()
{
    return juce::String::fromUTF8(" \xc2\xb7 ");
}

juce::String formatVolumeDb(float sliderPos)
{
    if (sliderPos <= 0.001f)
        return juce::String::fromUTF8("-\xe2\x88\x9e dB");
    const float db = te::volumeFaderPositionToDB(sliderPos);
    if (db <= -95.0f)
        return juce::String::fromUTF8("-\xe2\x88\x9e dB");
    if (std::abs(db) < 0.05f)
        return "0.0 dB";
    return (db > 0.0f ? "+" : "") + juce::String(db, 1) + " dB";
}

float dbToMeterNormalized(float db) noexcept
{
    if (db <= -60.0f)
        return 0.0f;
    return std::clamp((db + 60.0f) / 66.0f, 0.0f, 1.0f);
}

/** An input peak (0 to 1) on the same scale as the track's own level. */
float peakToMeterNormalized(float peak) noexcept
{
    return dbToMeterNormalized(juce::Decibels::gainToDecibels(peak));
}

juce::Path makeTopRoundedRect(juce::Rectangle<float> r, float radius)
{
    juce::Path p;
    p.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight(),
                          radius, radius, true, true, false, false);
    return p;
}

juce::String trackTypeBadge(const te::Track& track)
{
    if (track.isFolderTrack()) {
        if (const auto kind = TrackStacks::kindOf(&track)) {
            switch (*kind) {
                case TrackStacks::Kind::folder: return "Folder";
                case TrackStacks::Kind::audioSumming: return "Stack";
                case TrackStacks::Kind::midiSumming: return "MIDI stack";
            }
        }

        return "Folder";
    }

    if (const auto* audioTrack = dynamic_cast<const te::AudioTrack*>(&track)) {
        if (ProjectController::isAuxBusTrack(*audioTrack))
            return "Bus";
        if (komites::KomitesController::isPlayerTrack(*audioTrack))
            return "Magenta";
        if (ProjectController::isMidiTrack(*audioTrack))
            return "MIDI";
    }

    if (track.isChordTrack())
        return "Chords";

    return "Audio";
}

juce::String trackTypeBadgeTooltip(const te::Track& track)
{
    const auto badge = trackTypeBadge(track);

    if (badge == "Folder")
        return "A folder of tracks. Each one keeps its own way to the Stereo Out.";
    if (badge == "Stack")
        return "A group of tracks that share one fader and its effects.";
    if (badge == "MIDI stack")
        return "Several instruments that play the same notes.";
    if (badge == "Bus")
        return "A bus: several tracks share its effects.";
    if (badge == "Magenta")
        return "A Magenta player: it plays live with you, and what it plays becomes takes.";
    if (badge == "MIDI")
        return "A software instrument.";
    if (badge == "Chords")
        return "The chords that the players follow.";

    return "A voice or an instrument you recorded.";
}

/** Every global track header label uses one text token and weight, in title case. */
void paintGlobalLaneLabel(juce::Graphics& g, const NormaLookAndFeel& laf,
                          const juce::String& text, juce::Rectangle<int> area)
{
    g.setColour(NormaLookAndFeel::colour(laf.theme().text_secondary));
    g.setFont(laf.makeFont(norma::core::text::strong));
    g.drawFittedText(text, area, juce::Justification::centredLeft, 1);
}

juce::String automationModeName(AutomationController::Mode mode)
{
    switch (mode) {
        case AutomationController::Mode::off: return "Off";
        case AutomationController::Mode::read: return "Read";
        case AutomationController::Mode::touch: return "Touch";
        case AutomationController::Mode::latch: return "Latch";
        case AutomationController::Mode::write: return "Write";
    }

    return "Off";
}

/** The mode name when the pill has room for it, otherwise its first letter (the tooltip names the mode). */
juce::String automationModePillLabel(AutomationController::Mode mode, const juce::Font& font, int availableWidth)
{
    const auto name = automationModeName(mode);

    if (juce::GlyphArrangement::getStringWidth(font, name) <= static_cast<float>(availableWidth))
        return name;

    return name.substring(0, 1);
}

juce::String automationModeTooltip(AutomationController::Mode mode)
{
    return "Automation mode: " + automationModeName(mode) + ". Click to change.";
}

juce::String automationScopeName(bool regionScope)
{
    return regionScope ? "Region" : "Track";
}

juce::String automationScopeTooltip(bool regionScope)
{
    return "Automation belongs to: " + automationScopeName(regionScope) + ". Click to change.";
}

/** Plugins the automation menu lists: the insert chain, without the built-in utility plugins. */
bool isAutomationInsertPlugin(const te::Plugin* plugin) noexcept
{
    if (plugin == nullptr)
        return false;

    return dynamic_cast<const te::VolumeAndPanPlugin*>(plugin) == nullptr
           && dynamic_cast<const te::LevelMeterPlugin*>(plugin) == nullptr
           && dynamic_cast<const te::AuxSendPlugin*>(plugin) == nullptr
           && dynamic_cast<const te::AuxReturnPlugin*>(plugin) == nullptr
           && dynamic_cast<const TrimPlugin*>(plugin) == nullptr
           && !komites::isListenerPlugin(plugin);
}

constexpr int kSlotNameLetters = 14;

/** What the mixer slot calls a plugin: "EQ", and an instrument by its sound. */
juce::String automationPluginName(const te::Plugin& plugin)
{
    auto& shown = const_cast<te::Plugin&>(plugin);

    if (dynamic_cast<const StarterInstrumentPlugin*>(&plugin) != nullptr) {
        if (auto* track = dynamic_cast<te::AudioTrack*>(shown.getOwnerTrack()))
            if (const auto* sound = PatchLibrary::shared().findPatch(PatchLibrary::soundOnTrack(*track)))
                return sound->name;
        return "Sound";
    }

    return dynamic_cast<const te::ExternalPlugin*>(&plugin) != nullptr ? plugin.getName() : shown.getShortName(kSlotNameLetters);
}

/** That name, numbered "1", "2" in insert order when several plugins on its track share it. */
juce::String automationPluginTitle(const te::Plugin& plugin)
{
    const auto name = automationPluginName(plugin);
    auto* track = plugin.getOwnerTrack();

    if (track == nullptr)
        return name;

    int sameName = 0;
    int ordinal = 0;

    for (auto* candidate : track->pluginList.getPlugins()) {
        if (! isAutomationInsertPlugin(candidate) || automationPluginName(*candidate) != name)
            continue;

        ++sameName;

        if (candidate == &plugin)
            ordinal = sameName;
    }

    if (ordinal == 0 || sameName < 2)
        return name;

    return name + " " + juce::String(ordinal);
}

/** Track parameters keep their own name; plugin parameters read "Plugin name N / Parameter". */
juce::String automationParameterTitle(const AutomationController::ParameterRef& ref)
{
    if (! ref.isPluginParameter || ref.parameter == nullptr)
        return ref.name;

    const auto* plugin = ref.parameter->getPlugin();
    return (plugin != nullptr ? automationPluginTitle(*plugin) : ref.ownerName) + " / " + ref.name;
}

// Edge zones for trims and fades. A region narrower than three edge zones shrinks them to a third of its
// width, so its middle third stays a body zone that can still be moved.
int clipEdgeZonePx(int clipWidth) noexcept
{
    return std::min(px(kHandleZone), clipWidth / 3);
}

const juce::Identifier kStackCollapsedProp("kantusStackCollapsed");

} // namespace

//==============================================================================
int MenuComboButton::widthFor(const NormaLookAndFeel& lookAndFeel, const juce::String& text)
{
    const float textW = text_fit::widthOf(lookAndFeel.makeFont(norma::core::text::label), text);
    return px(std::ceil(textW) + kSpace6 * 2.0f + kSpace16);
}

void MenuComboButton::paintButton(juce::Graphics& g,
                                  bool shouldDrawButtonAsHighlighted,
                                  bool shouldDrawButtonAsDown)
{
    const auto& t = laf.theme();
    const auto bounds = getLocalBounds().toFloat().reduced(kBorderW * 0.5f);
    const bool enabled = isEnabled();

    g.setColour(NormaLookAndFeel::colour(enabled ? t.surface_raised : t.surface_chrome));
    g.fillRoundedRectangle(bounds, kRadiusSm);

    if (enabled) {
        if (shouldDrawButtonAsDown) {
            g.setColour(NormaLookAndFeel::colour(t.state_selected));
            g.fillRoundedRectangle(bounds, kRadiusSm);
        } else if (shouldDrawButtonAsHighlighted) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(bounds, kRadiusSm);
        }
    }

    if (hasKeyboardFocus(true)) {
        g.setColour(NormaLookAndFeel::colour(t.line_ring));
        g.drawRoundedRectangle(bounds, kRadiusSm, kFocusW);
    } else {
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(bounds, kRadiusSm, kBorderW);
    }

    // Label on the left, chevron in its own zone on the right, as a combo box does.
    auto textArea = getLocalBounds().reduced(px(kSpace6), 0)
                        .withTrimmedRight(px(kSpace16));
    g.setColour(NormaLookAndFeel::colour(enabled ? t.text_primary : t.text_disabled));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawText(getButtonText(), textArea, juce::Justification::centredLeft, false);

    const auto arrowZone = juce::Rectangle<int>(getWidth() - px(kSpace16), 0,
                                               px(kSpace16), getHeight())
                               .toFloat()
                               .reduced(kSpace6);
    const float halfW = std::min(kSpace4, arrowZone.getWidth() * 0.35f);
    const float halfH = std::min(kSpace2, arrowZone.getHeight() * 0.25f);
    const float cx = arrowZone.getCentreX();
    const float cy = arrowZone.getCentreY();

    juce::Path chevron;
    chevron.startNewSubPath(cx - halfW, cy - halfH);
    chevron.lineTo(cx, cy + halfH);
    chevron.lineTo(cx + halfW, cy - halfH);
    g.setColour(NormaLookAndFeel::colour(enabled ? t.text_secondary : t.text_disabled));
    g.strokePath(chevron,
                 juce::PathStrokeType(kBorderW + norma::core::focus::offset * 0.5f,
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));
}

//==============================================================================
class ArrangeTimelineComponent::DisclosureButton final : public juce::Button {
public:
    explicit DisclosureButton(ArrangeTimelineComponent& ownerRef)
        : juce::Button("Disclose"), owner(ownerRef)
    {
        setWantsKeyboardFocus(true);
    }

    void setExpanded(bool shouldBeExpanded)
    {
        if (expanded != shouldBeExpanded) {
            expanded = shouldBeExpanded;
            repaint();
        }
    }

    bool isExpanded() const noexcept { return expanded; }

    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override
    {
        const auto& t = owner.laf.theme();
        const auto bounds = getLocalBounds().toFloat().reduced(kBorderW * 0.5f);

        if (shouldDrawButtonAsDown) {
            g.setColour(NormaLookAndFeel::colour(t.state_selected));
            g.fillRoundedRectangle(bounds, kRadiusXs);
        } else if (shouldDrawButtonAsHighlighted) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(bounds, kRadiusXs);
        }

        const auto glyphBox = bounds.withSizeKeepingCentre(kSpace8, kSpace8);
        const auto col = NormaLookAndFeel::colour(shouldDrawButtonAsHighlighted ? t.text_primary : t.text_secondary);
        owner.paintDisclosureGlyph(g, glyphBox, expanded, col);
    }

private:
    ArrangeTimelineComponent& owner;
    bool expanded = false;
};

//==============================================================================
void ArrangeTimelineComponent::HeaderHostComponent::paint(juce::Graphics& g)
{
    owner.paintTrackHeaders(g);
}

void ArrangeTimelineComponent::HeaderHostComponent::mouseDown(const juce::MouseEvent& event)
{
    owner.handleHeaderMouseDown(event);
}

void ArrangeTimelineComponent::HeaderHostComponent::mouseDoubleClick(const juce::MouseEvent& event)
{
    owner.handleHeaderMouseDoubleClick(event);
}

juce::String ArrangeTimelineComponent::HeaderHostComponent::getTooltip()
{
    return owner.headerTooltipAt(getMouseXYRelative());
}

//==============================================================================
ArrangeTimelineComponent::ArrangeTimelineComponent(te::Edit& editRef,
                                                   ProjectController& controllerRef,
                                                   NormaLookAndFeel& lookAndFeel)
    : edit(&editRef),
      controller(&controllerRef),
      laf(lookAndFeel),
      pixelsPerBeat(static_cast<double>(kDefaultPxPerBeat)),
      trackRowHeight(px(kDefaultTrackH))
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    // paint() fills every pixel with the surface colour.
    setOpaque(true);

    formatManager.registerBasicFormats();

    addTrackBtn.setTooltip("New track (Ctrl+Alt+N)");
    addTrackBtn.setWantsKeyboardFocus(true);
    addTrackBtn.onClick = [this] {
        if (onNewTracksRequested)
            onNewTracksRequested();
        else
            showAddTrackMenu();
    };
    addAndMakeVisible(addTrackBtn);

    duplicateTrackBtn.setTooltip("New track with the same settings (Ctrl+D)");
    duplicateTrackBtn.setWantsKeyboardFocus(true);
    duplicateTrackBtn.onClick = [this] { duplicateSelectedTrackSettings(); };
    addAndMakeVisible(duplicateTrackBtn);

    globalTracksBtn.setTooltip("Sections, chords and tempo (G)");
    globalTracksBtn.setWantsKeyboardFocus(true);
    globalTracksBtn.setActiveColorSources([](const NormaLookAndFeel& look) { return look.theme().accent_fill; },
                                          [](const NormaLookAndFeel& look) { return look.theme().accent_onFill; });
    globalTracksBtn.setClickingTogglesState(true);
    globalTracksBtn.setToggleState(areGlobalTracksVisible(), juce::dontSendNotification);
    globalTracksBtn.onClick = [this] { toggleGlobalTracks(); };
    addAndMakeVisible(globalTracksBtn);

    automationBtn.setClickingTogglesState(true);
    automationBtn.setActiveColorSources([](const NormaLookAndFeel& look) { return look.theme().accent_fill; },
                                        [](const NormaLookAndFeel& look) { return look.theme().accent_onFill; });
    automationBtn.setWantsKeyboardFocus(true);
    automationBtn.onClick = [this] { setAutomationVisible(automationBtn.getToggleState()); };
    addAndMakeVisible(automationBtn);

    snapBtn.setTooltip("What regions snap to");
    snapBtn.setWantsKeyboardFocus(true);
    snapBtn.onClick = [this] { showSnapMenu(); };
    addAndMakeVisible(snapBtn);

    // Drag mode lives in the Edit menu and the arrange.setDragMode command. The old toolbar
    // button stays constructed (its menu and label are still the command's readback) but is
    // never laid out or shown.
    dragModeBtn.setWantsKeyboardFocus(true);
    dragModeBtn.onClick = [this] { showDragModeMenu(); };
    addChildComponent(dragModeBtn);
    dragModeBtn.setVisible(false);
    updateDragModeButtonLabel();

    catchBtn.setClickingTogglesState(true);
    catchBtn.setToggleState(catchPlayhead, juce::dontSendNotification);
    updateCatchButtonTooltip();
    catchBtn.setWantsKeyboardFocus(true);
    catchBtn.onClick = [this] { setCatchPlayhead(catchBtn.getToggleState()); };
    addAndMakeVisible(catchBtn);
    applyThemeColours();

    const auto savedTools = loadToolSettings(editRef);
    primaryTool = savedTools.primary;
    secondaryTool = savedTools.secondary;

    const auto savedPreferences = loadArrangePreferences(editRef);
    snapDivision = savedPreferences.snapDivision;
    snapRelative = savedPreferences.snapRelative;
    snapDivisionBeats = snapDivisionBeatLength(snapDivision, pixelsPerBeat);

    primaryToolBtn = std::make_unique<VectorIconButton>("Left-click tool", iconForArrangeTool(primaryTool), laf);
    primaryToolBtn->setWantsKeyboardFocus(true);
    primaryToolBtn->onClick = [this] { showToolMenu(false); };
    addAndMakeVisible(*primaryToolBtn);

    secondaryToolBtn = std::make_unique<VectorIconButton>("Ctrl-click tool", iconForArrangeTool(secondaryTool), laf);
    secondaryToolBtn->setWantsKeyboardFocus(true);
    secondaryToolBtn->onClick = [this] { showToolMenu(true); };
    addAndMakeVisible(*secondaryToolBtn);
    updateSnapButtonLabel();
    updateShortcutTooltips();

    addAndMakeVisible(headerHost);

    hScrollBar.setAutoHide(false);
    hScrollBar.addListener(this);
    addAndMakeVisible(hScrollBar);

    vScrollBar.setAutoHide(false);
    vScrollBar.addListener(this);
    addAndMakeVisible(vScrollBar);

    startScreen.onStart = [this](StartAction action, juce::Component& source) {
        if (onStart)
            onStart(action, source);
    };
    addChildComponent(startScreen);

    refreshFromEdit();
    startTimerHz(30);
}

ArrangeTimelineComponent::~ArrangeTimelineComponent()
{
    // An open file window lets messages through while it closes, so it goes while everything is there.
    activeFileChooser.reset();
    stopTimer();
    cancelActiveDrag();
    commitInlineRename(false);
    detachAllTrackMeters();
    hScrollBar.removeListener(this);
    vScrollBar.removeListener(this);

    for (auto& entry : thumbnails) {
        if (entry.second != nullptr)
            entry.second->removeChangeListener(this);
    }
    thumbnails.clear();
    setLookAndFeel(nullptr);
}

//==============================================================================
void ArrangeTimelineComponent::setSelectedTrackIndex(int index)
{
    if (edit == nullptr)
        return;

    const auto audioTracks = te::getAudioTracks(*edit);
    if (audioTracks.isEmpty()) {
        selectedTrackIndex = -1;
        repaint();
        return;
    }

    const int clamped = std::clamp(index, 0, audioTracks.size() - 1);
    if (selectedTrackIndex != clamped) {
        selectedTrackIndex = clamped;
        headerHost.repaint();
        repaint();
    }
}

void ArrangeTimelineComponent::showTrack(int audioTrackIndex)
{
    setSelectedTrackIndex(audioTrackIndex);
    scrollToTrack(audioTrackIndex);

    const auto* track = edit != nullptr ? te::getAudioTracks(*edit)[audioTrackIndex] : nullptr;
    const auto selected = getSelectedClips();
    if (! selected.isEmpty() && std::none_of(selected.begin(), selected.end(), [track](const te::Clip* clip) { return clip->getTrack() == track; })) {
        clearClipSelection();
        repaint();
    }
}

void ArrangeTimelineComponent::scrollToTrack(int audioTrackIndex)
{
    for (const auto& row : displayRows) {
        if (row.kind == RowKind::audioTrack && row.audioTrackIndex == audioTrackIndex) {
            verticalScrollPx = juce::jmax(0.0, static_cast<double>(row.yTop - trackRowHeight));
            updateScrollBars();
            repaint();
            return;
        }
    }
}

void ArrangeTimelineComponent::keepSelectedTrackInView(int heightBefore)
{
    // A pane that opens below takes the room of the lower tracks. The one that is worked on stays in sight.
    const int height = timelineBounds.getHeight();
    if (height <= 0 || height >= heightBefore)
        return;

    for (const auto& row : displayRows) {
        if (row.kind != RowKind::audioTrack || row.audioTrackIndex != selectedTrackIndex)
            continue;
        const double top = row.yTop, bottom = row.yTop + row.height;
        const bool wasInView = bottom > verticalScrollPx && top < verticalScrollPx + heightBefore;
        if (wasInView && bottom > verticalScrollPx + height)
            verticalScrollPx = juce::jmin(top, bottom - height);
        return;
    }
}

bool ArrangeTimelineComponent::isSupportedAudioDropExtension(const juce::String& ext)
{
    const auto lower = ext.toLowerCase();
    return lower == ".wav" || lower == ".aiff" || lower == ".aif" || lower == ".flac"
           || lower == ".mp3" || lower == ".ogg" || lower == ".oga"
           || lower == ".caf" || lower == ".w64" || lower == ".m4a" || lower == ".aac";
}

bool ArrangeTimelineComponent::isSupportedMidiDropExtension(const juce::String& ext)
{
    const auto lower = ext.toLowerCase();
    return lower == ".mid" || lower == ".midi";
}

bool ArrangeTimelineComponent::isSupportedDropExtension(const juce::String& ext)
{
    return isSupportedAudioDropExtension(ext) || isSupportedMidiDropExtension(ext);
}

te::Track* ArrangeTimelineComponent::getTrackAt(juce::Point<int> positionInThis) const
{
    const auto* row = edit != nullptr ? findRowAtTimelineY(positionInThis.y) : nullptr;
    return row != nullptr && row->trackId.isValid() ? te::findTrackForID(*edit, row->trackId) : nullptr;
}

int ArrangeTimelineComponent::handleFileDrop(const juce::StringArray& files, juce::Point<int> positionInThis)
{
    juce::StringArray failedFiles;
    return handleFileDrop(files, positionInThis, failedFiles);
}

int ArrangeTimelineComponent::handleFileDrop(const juce::StringArray& files,
                                             juce::Point<int> positionInThis,
                                             juce::StringArray& failedFiles)
{
    lastDroppedClipIds.clear();

    if (edit == nullptr || controller == nullptr || files.isEmpty()) {
        failedFiles.addArray(files);
        return 0;
    }

    te::Track* rowTrack = getTrackAt(positionInThis);
    const double dropBeat = juce::jmax(0.0, snapBeat(xToBeat(static_cast<float>(positionInThis.x))));
    return importFiles(files, rowTrack, dropBeat, failedFiles);
}

int ArrangeTimelineComponent::importFiles(const juce::StringArray& files,
                                          te::Track* rowTrack,
                                          double dropBeat,
                                          juce::StringArray& failedFiles)
{
    lastDroppedClipIds.clear();
    lastImportMessages.clear();

    if (edit == nullptr || controller == nullptr || files.isEmpty()) {
        failedFiles.addArray(files);
        return 0;
    }

    auto isAudio = [](const juce::File& file) {
        return isSupportedAudioDropExtension(file.getFileExtension());
    };
    auto isMidi = [](const juce::File& file) {
        return isSupportedMidiDropExtension(file.getFileExtension());
    };

    int accepted = 0;
    bool firstFile = true;
    juce::String lastTransaction;

    for (const auto& path : files) {
        const juce::File file(path);
        if (!file.existsAsFile()) {
            failedFiles.add(file.getFullPathName());
            continue;
        }

        bool imported = false;

        te::AudioTrack* audioTarget = nullptr;
        te::Track* candidate = firstFile ? rowTrack : nullptr;
        if (auto* audio = dynamic_cast<te::AudioTrack*>(candidate))
            audioTarget = audio;

        if (isAudio(file)) {
            juce::File importFile = file;
            const auto extension = file.getFileExtension().toLowerCase();
            if ((extension == ".m4a" || extension == ".aac") && audioSession != nullptr) {
                juce::String convertError;
                importFile = SongSketch::convertForImport(*audioSession, file, &convertError);
                if (importFile == juce::File {} || ! importFile.existsAsFile()) {
                    failedFiles.add(file.getFullPathName());
                    firstFile = false;
                    continue;
                }
            }

            if (audioTarget == nullptr || ProjectController::isMidiTrack(*audioTarget)) {
                audioTarget = controller->addAudioTrack(file.getFileNameWithoutExtension());
                lastTransaction = "Import Audio";
            }

            if (audioTarget != nullptr) {
                if (auto* clip = controller->importAudioFile(*audioTarget, importFile, dropBeat)) {
                    ++accepted;
                    imported = true;
                    lastDroppedClipIds.push_back(clip->itemID);
                }
            }
        } else if (isMidi(file)) {
            const auto result = MidiSongImport::import(*controller, file, audioTarget, dropBeat);
            if (result.ok) {
                ++accepted;
                imported = true;
                lastDroppedClipIds.insert(lastDroppedClipIds.end(), result.clips.begin(), result.clips.end());
                if (result.message.isNotEmpty())
                    lastImportMessages.add(result.message);
            }
        }

        if (!imported)
            failedFiles.add(file.getFullPathName());

        firstFile = false;
    }

    if (accepted > 0) {
        rebuildRows();
        refreshFromEdit();
        if (onEditChanged)
            onEditChanged();
        if (onTrackSelected && rowTrack != nullptr) {
            const auto tracks = te::getAudioTracks(*edit);
            if (tracks.indexOf(dynamic_cast<te::AudioTrack*>(rowTrack)) >= 0)
                onTrackSelected(tracks.indexOf(dynamic_cast<te::AudioTrack*>(rowTrack)));
        }
        repaint();
    }

    juce::ignoreUnused(lastTransaction);
    return accepted;
}

void ArrangeTimelineComponent::setAutomationVisible(bool visible)
{
    automationVisible = visible;
    automationBtn.setToggleState(visible, juce::dontSendNotification);
    layoutHeaderWidgets(); // the faders make room for the two buttons
    if (mouseInside)
        updateHoverAndCursor(lastMousePos, juce::ModifierKeys::getCurrentModifiers());
    repaint();
}

void ArrangeTimelineComponent::setAutomationScope(AutomationScope scope)
{
    automationScope = scope;
    repaint();
}

void ArrangeTimelineComponent::setActiveAutomationParameterForTrack(te::Track& track,
                                                                    const juce::String& paramId)
{
    if (edit == nullptr)
        return;

    AutomationController(*edit).setActiveAutomationParameter(track, paramId);
    repaint();
}

juce::String ArrangeTimelineComponent::getActiveAutomationParameterIdForTrack(te::Track& track) const
{
    if (edit == nullptr)
        return {};

    const auto ref = AutomationController(*edit).getActiveAutomationParameter(track);
    return ref.parameter != nullptr ? ref.key : juce::String();
}

void ArrangeTimelineComponent::setUiHighlightOverlay(bool active, const juce::String& trackId,
                                                     double startBeat, double endBeat,
                                                     const juce::String& label)
{
    uiHighlightActive = active;
    uiHighlightTrackId = trackId;
    uiHighlightStartBeat = std::min(startBeat, endBeat);
    uiHighlightEndBeat = std::max(startBeat, endBeat);
    uiHighlightLabel = label;
    repaint();
}

void ArrangeTimelineComponent::setPrimaryTool(PrimaryTool tool)
{
    if (primaryTool == tool)
        return;

    primaryTool = tool;

    if (primaryToolBtn != nullptr) {
        primaryToolBtn->setIcon(iconForArrangeTool(tool));
        primaryToolBtn->setTooltip(primaryToolTooltip());
        resized();
    }

    if (edit != nullptr) {
        auto settings = loadToolSettings(*edit);
        settings.primary = tool;
        saveToolSettings(*edit, settings);
    }

    if (mouseInside)
        updateHoverAndCursor(lastMousePos, juce::ModifierKeys::getCurrentModifiers());

    repaint();
}

void ArrangeTimelineComponent::setSecondaryTool(SecondaryTool tool)
{
    if (secondaryTool == tool)
        return;

    secondaryTool = tool;

    if (secondaryToolBtn != nullptr) {
        secondaryToolBtn->setIcon(iconForArrangeTool(tool));
        secondaryToolBtn->setTooltip(secondaryToolTooltip());
    }

    if (edit != nullptr) {
        auto settings = loadToolSettings(*edit);
        settings.secondary = tool;
        saveToolSettings(*edit, settings);
    }

    if (mouseInside)
        updateHoverAndCursor(lastMousePos, juce::ModifierKeys::getCurrentModifiers());

    repaint();
}

void ArrangeTimelineComponent::showToolMenu(bool secondary)
{
    auto* target = secondary ? secondaryToolBtn.get() : primaryToolBtn.get();

    if (target == nullptr)
        return;

    const auto current = secondary ? secondaryTool : primaryTool;
    const auto names = arrangeToolNames();
    juce::PopupMenu menu;

    for (int i = 0; i < names.size(); ++i) {
        const auto tool = arrangeToolFromString(names[i]);
        const juce::String label = tool.has_value() ? toolDisplayName(*tool) : names[i];
        menu.addItem(i + 1, juce::String(i + 1) + "  " + label, true,
                     names[i] == arrangeToolToString(current));
    }

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    auto options = juce::PopupMenu::Options();

    if (isMouseOver(true)) {
        const auto screen = juce::Desktop::getInstance().getMainMouseSource().getScreenPosition();
        options = options.withTargetScreenArea({ juce::roundToInt(screen.x),
                                                 juce::roundToInt(screen.y), 1, 1 });
    } else {
        options = options.withTargetComponent(target);
    }

    menu.showMenuAsync(options, [safeThis, secondary](int result) {
        if (safeThis != nullptr && result > 0)
            safeThis->selectToolForMenuTest(secondary, result);
    });
}

bool ArrangeTimelineComponent::selectToolForMenuTest(bool secondary, int menuId)
{
    const auto names = arrangeToolNames();

    if (menuId < 1 || menuId > names.size())
        return false;

    auto tool = arrangeToolFromString(names[menuId - 1]);

    if (! tool.has_value())
        return false;

    if (secondary)
        setSecondaryTool(*tool);
    else
        setPrimaryTool(*tool);

    return true;
}

bool ArrangeTimelineComponent::applyToolAtForTest(ArrangeTool tool, juce::Point<int> pos, bool ignoreSnap)
{
    return applyToolAt(tool, pos, ignoreSnap);
}

bool ArrangeTimelineComponent::applyToolAt(ArrangeTool tool, juce::Point<int> pos, bool ignoreSnap)
{
    if (edit == nullptr || ! timelineBounds.contains(pos))
        return false;

    const auto* row = findRowAtTimelineY(pos.y);

    if (row == nullptr || ! rowHasClips(*row))
        return false;

    auto* track = te::findAudioTrackForID(*edit, row->trackId);

    if (track == nullptr)
        return false;

    juce::Rectangle<int> clipRect;
    auto* clip = findClipAt(pos, *row, clipRect);
    const double beat = snapBeat(xToBeat(static_cast<float>(pos.x)), ignoreSnap);
    const auto takes = clip == nullptr ? findTakeFolderAt(pos, *row) : std::nullopt;

    if (takes.has_value() && (tool == ArrangeTool::eraser || tool == ArrangeTool::scissors)) {
        if (! (tool == ArrangeTool::eraser ? controller->deleteTakeFolder(*track, takes->id)
                                           : controller->splitTakeFolder(*track, takes->id, beat)))
            return false;

        if (onEditChanged)
            onEditChanged();

        refreshFromEdit();
        return true;
    }

    switch (tool) {
        case ArrangeTool::pencil:
            if (clip != nullptr || takes.has_value())
                return false;

            insertBlankMidiRegionOnTrack(*track, beat);
            return true;

        case ArrangeTool::eraser: {
            if (clip == nullptr)
                return false;

            edit->getUndoManager().beginNewTransaction("Erase Region");
            clip->removeFromParent();

            if (onEditChanged)
                onEditChanged();

            refreshFromEdit();
            return true;
        }

        case ArrangeTool::scissors: {
            if (clip == nullptr)
                return false;

            const auto splitTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(beat));
            auto* clipTrack = clip->getClipTrack();

            if (clipTrack == nullptr)
                return false;

            const auto clipPos = clip->getPosition();
            const auto edge = te::TimeDuration::fromSeconds(kSplitEdgeMarginSec);

            if (splitTime <= clipPos.getStart() + edge || splitTime >= clipPos.getEnd() - edge)
                return false;

            edit->getUndoManager().beginNewTransaction("Split Region");

            clipTrack->splitClip(*clip, splitTime);

            if (onEditChanged)
                onEditChanged();

            refreshFromEdit();
            return true;
        }

        case ArrangeTool::join: {
            if (clip == nullptr)
                return false;

            te::Clip* partner = nullptr;

            for (auto* other : track->getClips()) {
                if (other == nullptr || other == clip)
                    continue;

                if (other->getPosition().getStart() >= clip->getPosition().getEnd()
                                                          - te::TimeDuration::fromSeconds(1.0e-6)) {
                    if (partner == nullptr
                        || other->getPosition().getStart() < partner->getPosition().getStart())
                        partner = other;
                }
            }

            if (partner == nullptr) {
                for (auto* other : track->getClips()) {
                    if (other == nullptr || other == clip)
                        continue;

                    if (other->getPosition().getEnd() <= clip->getPosition().getStart()
                                                        + te::TimeDuration::fromSeconds(1.0e-6)) {
                        if (partner == nullptr
                            || other->getPosition().getEnd() > partner->getPosition().getEnd())
                            partner = other;
                    }
                }
            }

            if (partner == nullptr)
                return false;

            selectedClipIds.clear();
            clearMarkerSelection();
            selectedClipIds.push_back(partner->itemID);
            selectedClipIds.push_back(clip->itemID);
            joinSelection();
            return true;
        }

        case ArrangeTool::mute: {
            if (clip == nullptr)
                return false;

            edit->getUndoManager().beginNewTransaction("Mute Region");
            clip->setMuted(! clip->isMuted());

            if (onEditChanged)
                onEditChanged();

            refreshFromEdit();
            return true;
        }

        case ArrangeTool::solo:
            controller->setTrackSoloed(*track, ! controller->isTrackSoloed(*track));

            if (onEditChanged)
                onEditChanged();

            refreshFromEdit();
            return true;

        case ArrangeTool::fade:
            if (clip == nullptr)
                return false;

            if (auto* audio = dynamic_cast<te::AudioClipBase*>(clip)) {
                InitialClipDragState state;
                state.clipId = clip->itemID;
                state.startBeat = clip->getStartBeat().inBeats();
                state.lengthBeats = clip->getLengthInBeats().inBeats();
                state.offsetSeconds = clip->getPosition().getOffset().inSeconds();
                state.audioTrackIndex = row->audioTrackIndex;
                state.wasLooping = clip->isLooping();
                state.loopStartBeats = clip->getLoopStartBeats().inBeats();
                state.loopLengthBeats = clip->getLoopLengthBeats().inBeats();
                state.loopStartSeconds = clip->getLoopStart().inSeconds();
                state.loopLengthSeconds = clip->getLoopLength().inSeconds();
                state.fadeInSeconds = audio->getFadeIn().inSeconds();
                state.fadeOutSeconds = audio->getFadeOut().inSeconds();
                initialClipStates.clear();
                initialClipStates.push_back(state);
                dragMode = pos.x < clipRect.getCentreX() ? DragMode::fadeIn : DragMode::fadeOut;
                dragTransactionOpened = false;
                repaint();
                return true;
            }

            return false;

        case ArrangeTool::marquee:
        case ArrangeTool::pointer:
            return false;
    }

    return false;
}

void ArrangeTimelineComponent::applyFadeDrag(te::Clip& clip, bool fadeIn, double seconds)
{
    auto* audio = dynamic_cast<te::AudioClipBase*>(&clip);

    if (audio == nullptr)
        return;

    const auto duration = te::TimeDuration::fromSeconds(juce::jmax(0.0, seconds));

    if (fadeIn)
        audio->setFadeIn(duration);
    else
        audio->setFadeOut(duration);
}

bool ArrangeTimelineComponent::dragFadeForTest(te::Clip& clip,
                                               bool fadeIn,
                                               double startBeat,
                                               double endBeat)
{
    if (edit == nullptr || dynamic_cast<te::AudioClipBase*>(&clip) == nullptr)
        return false;

    // Both ends snap to the grid, as the fade drag does.
    const double from = snapBeat(juce::jmax(0.0, juce::jmin(startBeat, endBeat)), false);
    const double to = snapBeat(juce::jmax(0.0, juce::jmax(startBeat, endBeat)), false);
    const auto fromTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(from));
    const auto toTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(to));
    const double seconds = (toTime - fromTime).inSeconds();

    edit->getUndoManager().beginNewTransaction(fadeIn ? "Fade In" : "Fade Out");
    applyFadeDrag(clip, fadeIn, seconds);

    if (onEditChanged)
        onEditChanged();

    repaint();
    return true;
}

bool ArrangeTimelineComponent::dragClipForTest(te::Clip& clip, double newStartBeat)
{
    auto* track = clip.getClipTrack();

    if (edit == nullptr || track == nullptr)
        return false;

    edit->getUndoManager().beginNewTransaction("Move Regions");
    RegionController::moveTo(clip, newStartBeat);
    applyDragModeAfterMove(clip.itemID, track);

    if (onEditChanged)
        onEditChanged();

    repaint();
    return true;
}

bool ArrangeTimelineComponent::removeAutomationPointAtForTest(te::Track& track, double beat, float normalizedValue)
{
    if (edit == nullptr)
        return false;

    const auto activeRef = AutomationController(*edit).getActiveAutomationParameter(track);

    if (activeRef.parameter == nullptr)
        return false;

    for (const auto& row : displayRows) {
        if (row.trackId != track.itemID || row.kind == RowKind::takeLane)
            continue;

        const int scrollY = px(static_cast<float>(verticalScrollPx));
        const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                                   timelineBounds.getY() + row.yTop - scrollY,
                                                   timelineBounds.getWidth(),
                                                   row.height);
        const juce::Point<int> pos(juce::roundToInt(beatToX(beat)),
                                   juce::roundToInt(normalizedAutomationToY(normalizedValue, laneRect)));

        if (!removeAutomationPointAt(track, *activeRef.parameter, laneRect, pos))
            return false;

        if (onEditChanged)
            onEditChanged();

        repaint();
        return true;
    }

    return false;
}

void ArrangeTimelineComponent::removeTempoPointForTest(int index)
{
    removeTempoPointAt(index);
}

bool ArrangeTimelineComponent::isScissorsLineShowingForTest(juce::Point<int> pos, const juce::ModifierKeys& mods)
{
    updateHoverAndCursor(pos, mods);
    return dragMode == DragMode::none && hoverTarget == HoverTarget::scissorsTool && hoverClipId.isValid();
}

juce::Point<int> ArrangeTimelineComponent::getTrackNameCentreInHeaderForTest(int audioTrackIndex) const
{
    for (const auto& row : displayRows) {
        if (row.kind == RowKind::audioTrack && row.audioTrackIndex == audioTrackIndex)
            return getTrackTitleRect(row).getCentre();
    }

    return {};
}

juce::Rectangle<int> ArrangeTimelineComponent::getTakeLaneBoundsForTest(int audioTrackIndex, int takeIndex) const
{
    const int scrollY = px(static_cast<float>(verticalScrollPx));
    for (const auto& row : displayRows) {
        if (row.kind == RowKind::takeLane && row.audioTrackIndex == audioTrackIndex && row.takeIndex == takeIndex)
            return { timelineBounds.getX(), timelineBounds.getY() + row.yTop - scrollY, timelineBounds.getWidth(), row.height };
    }

    return {};
}

juce::Rectangle<int> ArrangeTimelineComponent::getTakeFolderHeaderHitBoundsForTest(juce::Rectangle<int> folderRect) const
{
    return getTakeFolderHeaderHitRect(folderRect);
}

juce::Rectangle<int> ArrangeTimelineComponent::getTakeFolderChooserHitBoundsForTest(juce::Rectangle<int> folderRect) const
{
    // The chooser's geometry does not depend on the folder's contents, so an empty folder stands in.
    return getTakeFolderChooserHitRect(folderRect, ProjectController::TakeFolderInfo{});
}

juce::Rectangle<int> ArrangeTimelineComponent::getAutomationBadgeHitBoundsForTest(juce::Rectangle<int> laneRect) const
{
    return getAutomationBadgeHitBounds(laneRect);
}

void ArrangeTimelineComponent::clearMarqueeRange() noexcept
{
    hasMarqueeRange = false;
    marqueeTrackId = {};
    marqueeAnchorTrackIdx = -1;
    marqueeTopTrackIdx = -1;
    marqueeBottomTrackIdx = -1;
}

bool ArrangeTimelineComponent::isTrackInMarquee(int audioTrackIdx, te::EditItemID trackId) const noexcept
{
    if (!hasMarqueeRange)
        return false;
    if (marqueeTopTrackIdx >= 0 && marqueeBottomTrackIdx >= marqueeTopTrackIdx && audioTrackIdx >= 0)
        return audioTrackIdx >= marqueeTopTrackIdx && audioTrackIdx <= marqueeBottomTrackIdx;
    return marqueeTrackId.isValid() && trackId == marqueeTrackId;
}

std::vector<te::AudioTrack*> ArrangeTimelineComponent::getMarqueeTracks() const
{
    std::vector<te::AudioTrack*> result;
    if (edit == nullptr || !hasMarqueeRange)
        return result;

    const auto audioTracks = te::getAudioTracks(*edit);
    if (marqueeTopTrackIdx >= 0 && marqueeBottomTrackIdx >= marqueeTopTrackIdx && !audioTracks.isEmpty()) {
        const int top = std::clamp(marqueeTopTrackIdx, 0, audioTracks.size() - 1);
        const int bottom = std::clamp(marqueeBottomTrackIdx, top, audioTracks.size() - 1);
        for (int idx = top; idx <= bottom; ++idx) {
            if (auto* tr = audioTracks.getUnchecked(idx))
                result.push_back(tr);
        }
    }
    if (result.empty() && marqueeTrackId.isValid()) {
        if (auto* tr = te::findAudioTrackForID(*edit, marqueeTrackId))
            result.push_back(tr);
    }
    return result;
}

void ArrangeTimelineComponent::setMarqueeRangeForTest(te::EditItemID trackId, double startBeat, double endBeat)
{
    hasMarqueeRange = true;
    marqueeTrackId = trackId;
    marqueeAnchorTrackIdx = -1;
    marqueeTopTrackIdx = -1;
    marqueeBottomTrackIdx = -1;
    if (edit != nullptr && trackId.isValid()) {
        const auto audioTracks = te::getAudioTracks(*edit);
        for (int i = 0; i < audioTracks.size(); ++i) {
            if (audioTracks.getUnchecked(i) != nullptr && audioTracks.getUnchecked(i)->itemID == trackId) {
                marqueeAnchorTrackIdx = i;
                marqueeTopTrackIdx = i;
                marqueeBottomTrackIdx = i;
                break;
            }
        }
    }
    marqueeStartBeat = std::min(startBeat, endBeat);
    marqueeEndBeat = std::max(startBeat, endBeat);
    repaint();
}

void ArrangeTimelineComponent::setMarqueeRangeMultiTrackForTest(int topTrackIdx,
                                                               int bottomTrackIdx,
                                                               double startBeat,
                                                               double endBeat)
{
    if (edit == nullptr)
        return;
    const auto audioTracks = te::getAudioTracks(*edit);
    if (audioTracks.isEmpty())
        return;
    const int top = std::clamp(std::min(topTrackIdx, bottomTrackIdx), 0, audioTracks.size() - 1);
    const int bottom = std::clamp(std::max(topTrackIdx, bottomTrackIdx), top, audioTracks.size() - 1);
    hasMarqueeRange = true;
    marqueeAnchorTrackIdx = top;
    marqueeTopTrackIdx = top;
    marqueeBottomTrackIdx = bottom;
    if (auto* tr = audioTracks.getUnchecked(top))
        marqueeTrackId = tr->itemID;
    marqueeStartBeat = std::min(startBeat, endBeat);
    marqueeEndBeat = std::max(startBeat, endBeat);
    repaint();
}

void ArrangeTimelineComponent::applyDragModeAfterMove(te::EditItemID clipId, te::Track* originalTrack)
{
    if (edit == nullptr || controller == nullptr
        || controller->getDragModePolicy() == DragModePolicy::overlap)
        return;

    auto* clip = te::findClipForID(*edit, clipId);

    // Policy edits only fit a region that stayed on its track.
    if (clip == nullptr || originalTrack == nullptr || clip->getClipTrack() != originalTrack)
        return;

    const double startBeat = edit->tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();

    // moveClipByPolicy opens its own transaction unless a batch is active, so this keeps the move's step.
    undo::BatchScope batch;
    controller->moveClipByPolicy(*clip, startBeat);
}

bool ArrangeTimelineComponent::findRegionAutomationPointAt(te::Track& track,
                                                           const te::AutomatableParameter& parameter,
                                                           juce::Rectangle<int> laneRect,
                                                           juce::Point<int> pos,
                                                           te::Clip*& clipOut,
                                                           int& indexOut) const
{
    auto* clipOwner = dynamic_cast<te::ClipOwner*>(&track);

    if (edit == nullptr || clipOwner == nullptr)
        return false;

    const float hitR = kHandleZone + kSpace2;

    for (auto* clip : clipOwner->getClips()) {
        if (clip == nullptr)
            continue;

        const auto points = AutomationController::getRegionPoints(*clip, parameter.paramID);
        const double clipStart = te::toBeats(clip->getPosition().getStart(), edit->tempoSequence).inBeats();
        int index = 0;

        for (const auto& point : points) {
            const float dx = static_cast<float>(pos.x) - beatToX(clipStart + point.beat);
            const float dy = static_cast<float>(pos.y) - normalizedAutomationToY(point.value, laneRect);

            if (dx * dx + dy * dy <= hitR * hitR) {
                clipOut = clip;
                indexOut = index;
                return true;
            }

            ++index;
        }
    }

    return false;
}

bool ArrangeTimelineComponent::isRegionNameAt(const DisplayRow& row,
                                              juce::Rectangle<int> laneRect,
                                              juce::Point<int> pos) const
{
    if (row.kind == RowKind::audioTrack && controller != nullptr && edit != nullptr)
        if (auto* track = te::findAudioTrackForID(*edit, row.trackId))
            for (const auto& folder : controller->getTakeFolders(*track)) {
                const auto folderRect = getTakeFolderRect(folder, laneRect);
                if (getTakeFolderHeaderHitRect(folderRect).contains(pos)
                    || getTakeFolderChooserHitRect(folderRect, folder).contains(pos))
                    return true;
            }

    juce::Rectangle<int> clipRect;
    return findClipAt(pos, row, clipRect) != nullptr && pos.y - clipRect.getY() <= px(kClipHeaderH);
}

bool ArrangeTimelineComponent::isAutomationPointAt(te::Track& track,
                                                   te::AutomatableParameter& parameter,
                                                   juce::Rectangle<int> laneRect,
                                                   juce::Point<int> pos) const
{
    if (automationScope == AutomationScope::region) {
        te::Clip* clip = nullptr;
        int index = -1;
        return findRegionAutomationPointAt(track, parameter, laneRect, pos, clip, index);
    }

    return hitTestAutomationPoint(parameter.getCurve(), parameter, laneRect, pos) >= 0;
}

bool ArrangeTimelineComponent::removeAutomationPointAt(te::Track& track,
                                                       te::AutomatableParameter& parameter,
                                                       juce::Rectangle<int> laneRect,
                                                       juce::Point<int> pos)
{
    if (edit == nullptr)
        return false;

    if (automationScope == AutomationScope::region) {
        te::Clip* clip = nullptr;
        int index = -1;

        if (!findRegionAutomationPointAt(track, parameter, laneRect, pos, clip, index))
            return false;

        auto points = AutomationController::getRegionPoints(*clip, parameter.paramID);
        points.erase(points.begin() + index);
        return AutomationController::setRegionPoints(*clip, parameter.paramID, points,
                                                     "Delete Automation Point");
    }

    auto& curve = parameter.getCurve();
    const int hitPt = hitTestAutomationPoint(curve, parameter, laneRect, pos);

    if (hitPt < 0)
        return false;

    edit->getUndoManager().beginNewTransaction("Delete Automation Point");
    curve.removePoint(hitPt, &edit->getUndoManager());
    parameter.curveHasChanged();
    return true;
}

void ArrangeTimelineComponent::addRegionAutomationPoint(te::Clip& clip,
                                                        te::AutomatableParameter& parameter,
                                                        double absoluteBeat,
                                                        float normalizedValue)
{
    const double clipStart = te::toBeats(clip.getPosition().getStart(), edit->tempoSequence).inBeats();
    const double relativeBeat = std::clamp(absoluteBeat - clipStart, 0.0, clip.getLengthInBeats().inBeats());

    auto points = AutomationController::getRegionPoints(clip, parameter.paramID);

    AutomationController::RegionPoint point;
    point.beat = relativeBeat;
    point.value = normalizedValue;
    point.curve = 0.0f;

    const auto insertAt = std::find_if(points.begin(), points.end(),
                                       [relativeBeat](const AutomationController::RegionPoint& existing) {
                                           return existing.beat > relativeBeat;
                                       });
    points.insert(insertAt, point);
    AutomationController::setRegionPoints(clip, parameter.paramID, points, "Add Automation Point");
}

void ArrangeTimelineComponent::setSnapDivisionBeats(double beats)
{
    snapDivisionBeats = std::max(0.0, beats);

    if (snapDivisionBeats <= kBeatEpsilon)
        snapDivision = SnapDivision::off;
    else if (snapDivisionBeats >= 3.5)
        snapDivision = SnapDivision::bar;
    else if (snapDivisionBeats >= 0.9)
        snapDivision = SnapDivision::beat;
    else if (snapDivisionBeats >= 0.49)
        snapDivision = SnapDivision::eighth;
    else if (snapDivisionBeats >= 0.24)
        snapDivision = SnapDivision::sixteenth;
    else if (snapDivisionBeats >= 0.1)
        snapDivision = SnapDivision::thirtySecond;

    if (edit != nullptr) {
        auto preferences = loadArrangePreferences(*edit);
        preferences.snapDivision = snapDivision;
        saveArrangePreferences(*edit, preferences);
    }

    updateSnapButtonLabel();
    repaint();
}

void ArrangeTimelineComponent::setSnapDivision(SnapDivision division, bool relative)
{
    snapDivision = division;
    snapRelative = relative;
    snapDivisionBeats = snapDivisionBeatLength(division, pixelsPerBeat);

    if (edit != nullptr) {
        auto preferences = loadArrangePreferences(*edit);
        preferences.snapDivision = division;
        preferences.snapRelative = relative;
        saveArrangePreferences(*edit, preferences);
    }

    updateSnapButtonLabel();
    repaint();
}

void ArrangeTimelineComponent::setCatchPlayhead(bool enabled)
{
    catchPlayhead = enabled;
    catchBtn.setToggleState(enabled, juce::dontSendNotification);
    updateCatchButtonTooltip();
}

void ArrangeTimelineComponent::setViewState(double newPixelsPerBeat, double newScrollBeats)
{
    pixelsPerBeat = std::max(2.0, newPixelsPerBeat);
    scrollBeats = std::max(0.0, newScrollBeats);
    updateScrollBars();
    repaint();
}

void ArrangeTimelineComponent::setScrollBeats(double newScrollBeats)
{
    scrollBeats = std::max(0.0, newScrollBeats);
    updateScrollBars();
    repaint();
}

void ArrangeTimelineComponent::setDragModePolicy(DragModePolicy policy)
{
    if (controller != nullptr)
        controller->setDragModePolicy(policy);

    updateDragModeButtonLabel();
    repaint();
}

DragModePolicy ArrangeTimelineComponent::getDragModePolicy() const
{
    return controller != nullptr ? controller->getDragModePolicy() : DragModePolicy::overlap;
}

void ArrangeTimelineComponent::showDragModeMenu()
{
    const auto policy = getDragModePolicy();
    juce::PopupMenu menu;
    menu.addItem(1, "Overlap", true, policy == DragModePolicy::overlap);
    menu.addItem(2, "No Overlap", true, policy == DragModePolicy::noOverlap);
    menu.addItem(3, "Crossfade", true, policy == DragModePolicy::xFade);
    menu.addItem(4, "Shuffle Left", true, policy == DragModePolicy::shuffleLeft);
    menu.addItem(5, "Shuffle Right", true, policy == DragModePolicy::shuffleRight);

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [safeThis](int result) {
        if (safeThis == nullptr || result < 1 || result > 5)
            return;

        switch (result) {
            case 1: safeThis->setDragModePolicy(DragModePolicy::overlap); break;
            case 2: safeThis->setDragModePolicy(DragModePolicy::noOverlap); break;
            case 3: safeThis->setDragModePolicy(DragModePolicy::xFade); break;
            case 4: safeThis->setDragModePolicy(DragModePolicy::shuffleLeft); break;
            case 5: safeThis->setDragModePolicy(DragModePolicy::shuffleRight); break;
            default: break;
        }
    });
}

void ArrangeTimelineComponent::updateDragModeButtonLabel()
{
    juce::String stateName;

    switch (getDragModePolicy()) {
        case DragModePolicy::overlap: dragModeBtn.setButtonText("Drag: Overlap"); stateName = "Overlap"; break;
        case DragModePolicy::noOverlap: dragModeBtn.setButtonText("Drag: No Overlap"); stateName = "No Overlap"; break;
        case DragModePolicy::xFade: dragModeBtn.setButtonText("Drag: Crossfade"); stateName = "Crossfade"; break;
        case DragModePolicy::shuffleLeft: dragModeBtn.setButtonText("Drag: Shuffle Left"); stateName = "Shuffle Left"; break;
        case DragModePolicy::shuffleRight: dragModeBtn.setButtonText("Drag: Shuffle Right"); stateName = "Shuffle Right"; break;
    }

    dragModeBtn.setTooltip("When regions meet: " + stateName + ". Click to change.");
}



double ArrangeTimelineComponent::getEffectiveSnapBeats() const noexcept
{
    if (snapDivision == SnapDivision::smart)
        return snapDivisionBeatLength(SnapDivision::smart, pixelsPerBeat);

    return snapDivisionBeats;
}

void ArrangeTimelineComponent::cancelActiveDrag()
{
    bool reverted = false;
    const bool cycleDrag = dragMode == DragMode::cycleCreate
                           || dragMode == DragMode::cycleMove
                           || dragMode == DragMode::cycleResizeLeft
                           || dragMode == DragMode::cycleResizeRight;

    if (edit != nullptr && dragTransactionOpened) {
        auto& undoManager = edit->getUndoManager();

        if (undoManager.getNumActionsInCurrentTransaction() > 0
            && undoManager.undoCurrentTransactionOnly()) {
            reverted = true;
        }
    }

    if (edit != nullptr && cycleDrag) {
        const auto current = currentCycleState();
        const bool changed = current.enabled != initialCycleState.enabled
                             || std::abs(current.startBeat - initialCycleState.startBeat) > kBeatEpsilon
                             || std::abs(current.endBeat - initialCycleState.endBeat) > kBeatEpsilon;

        if (changed) {
            if (initialCycleState.hasRange()) {
                applyCycleRangeBeats(initialCycleState.startBeat, initialCycleState.endBeat,
                                     initialCycleState.enabled);
            } else {
                auto& transport = edit->getTransport();
                transport.setLoopRange({});
                transport.looping = initialCycleState.enabled;
            }

            reverted = true;
        }
    }

    clipDragWritePending = false;
    lastClipDragWriteMs = 0.0;
    pendingClipDragPos = {};
    pendingClipDragMods = {};

    if (reverted && onEditChanged)
        onEditChanged();

    dragMode = DragMode::none;
    dragDidMove = false;
    dragTransactionOpened = false;
    dragIsAltDuplicate = false;
    altDuplicateCreated = false;
    initialClipStates.clear();
    activeClipId = {};
    activeTrackId = {};
    activeTakeIndex = -1;
    activeAutomationPointIndex = -1;
    activeFlexClipId = {};
    activeFlexMarkerIndex = -1;
    flexMarkerDragRect = {};
    if (mouseInside)
        updateHoverAndCursor(lastMousePos, juce::ModifierKeys::getCurrentModifiers());
    else
        setMouseCursor(juce::MouseCursor::NormalCursor);
    repaint();
}

void ArrangeTimelineComponent::zoomToSelection()
{
    if (edit == nullptr || timelineBounds.getWidth() <= px(kSpace24))
        return;

    // Two-way toggle: pressing Z again restores previous zoom & scroll
    if (hasSavedZoom
        && std::abs(pixelsPerBeat - lastZoomedPixelsPerBeat) < 0.5
        && std::abs(scrollBeats - lastZoomedScrollBeats) < 0.25) {
        pixelsPerBeat = std::clamp(savedPixelsPerBeat, static_cast<double>(kMinPxPerBeat), static_cast<double>(kMaxPxPerBeat));
        scrollBeats = std::max(0.0, savedScrollBeats);
        hasSavedZoom = false;
        updateScrollBars();
        repaint();
        return;
    }

    double minBeat = std::numeric_limits<double>::max();
    double maxBeat = 0.0;

    if (hasMarqueeRange && marqueeEndBeat > marqueeStartBeat + kBeatEpsilon) {
        minBeat = marqueeStartBeat;
        maxBeat = marqueeEndBeat;
    } else {
        const auto selected = getSelectedClips();
        for (auto* clip : selected) {
            if (clip == nullptr)
                continue;
            const auto bRange = clip->getEditBeatRange();
            minBeat = std::min(minBeat, bRange.getStart().inBeats());
            maxBeat = std::max(maxBeat, bRange.getEnd().inBeats());
        }
    }

    if (minBeat >= maxBeat) {
        showWholeSong();
        return;
    }

    showBeats(minBeat, maxBeat);
}

void ArrangeTimelineComponent::showWholeSong()
{
    if (edit == nullptr || timelineBounds.getWidth() <= px(kSpace24))
        return;

    double minBeat = std::numeric_limits<double>::max();
    double maxBeat = 0.0;

    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;
        for (auto* clip : track->getClips()) {
            if (clip == nullptr)
                continue;
            const auto bRange = clip->getEditBeatRange();
            minBeat = std::min(minBeat, bRange.getStart().inBeats());
            maxBeat = std::max(maxBeat, bRange.getEnd().inBeats());
        }
    }

    if (minBeat >= maxBeat) {
        const auto loopRange = edit->getTransport().getLoopRange();
        if (loopRange.getLength() > te::TimeDuration::fromSeconds(0.0)) {
            const auto bRange = edit->tempoSequence.toBeats(loopRange);
            minBeat = bRange.getStart().inBeats();
            maxBeat = bRange.getEnd().inBeats();
        } else {
            minBeat = 0.0;
            maxBeat = 32.0;
        }
    }

    showBeats(minBeat, maxBeat);
}

void ArrangeTimelineComponent::showBeats(double minBeat, double maxBeat)
{
    savedPixelsPerBeat = pixelsPerBeat;
    savedScrollBeats = scrollBeats;
    hasSavedZoom = true;

    const double span = std::max(4.0, maxBeat - minBeat);
    const double paddedSpan = span * kZoomSelectionPad;
    const double marginBeats = (paddedSpan - span) * 0.5;
    const double targetPxPerBeat = static_cast<double>(timelineBounds.getWidth()) / paddedSpan;

    pixelsPerBeat = std::clamp(targetPxPerBeat, static_cast<double>(kMinPxPerBeat), static_cast<double>(kMaxPxPerBeat));
    scrollBeats = std::max(0.0, minBeat - marginBeats);
    updateScrollBars();
    lastZoomedPixelsPerBeat = pixelsPerBeat;
    lastZoomedScrollBeats = scrollBeats;
    repaint();
}

void ArrangeTimelineComponent::splitAtPlayhead()
{
    if (edit == nullptr || controller == nullptr)
        return;

    juce::Array<te::Clip*> targets = getSelectedClips();
    if (targets.isEmpty()) {
        const auto audioTracks = te::getAudioTracks(*edit);
        if (selectedTrackIndex >= 0 && selectedTrackIndex < audioTracks.size()) {
            if (auto* track = audioTracks.getUnchecked(selectedTrackIndex)) {
                for (auto* clip : track->getClips())
                    targets.add(clip);
            }
        }
    }

    if (targets.isEmpty()) {
        for (auto* track : te::getAudioTracks(*edit)) {
            if (track == nullptr)
                continue;
            for (auto* clip : track->getClips())
                targets.add(clip);
        }
    }

    controller->splitClipsAtPlayhead(targets);
    if (onEditChanged)
        onEditChanged();
    repaint();
}

void ArrangeTimelineComponent::refreshFromEdit()
{
    if (edit == nullptr)
        return;

    const auto audioTracks = te::getAudioTracks(*edit);
    if (audioTracks.isEmpty())
        selectedTrackIndex = -1;
    else
        selectedTrackIndex = std::clamp(selectedTrackIndex, 0, audioTracks.size() - 1);

    if (static_cast<int>(trackPeaks.size()) < audioTracks.size())
        trackPeaks.resize(static_cast<std::size_t>(audioTracks.size()), 0.0f);

    // Prune any selected clip IDs that no longer exist in the Edit.
    selectedClipIds.erase(
        std::remove_if(selectedClipIds.begin(), selectedClipIds.end(), [this](te::EditItemID id) {
            return te::findClipForID(*edit, id) == nullptr;
        }),
        selectedClipIds.end());

    // Validate marquee selection against current Edit.
    if (hasMarqueeRange && getMarqueeTracks().empty())
        clearMarqueeRange();

    globalTracksBtn.setToggleState(areGlobalTracksVisible(), juce::dontSendNotification);
    refreshKomitesFacts(true);
    rebuildRows();
    rebuildHeaderWidgets();
    rebuildTrackMeterBindings();

    // The sections and tempo lanes come and go with the song (a new song, an undo), and the ruler
    // makes room for them.
    if (! rulerBounds.isEmpty() && rulerBounds.getHeight() != getRulerHeightForTest())
        resized();

    layoutHeaderWidgets();
    syncHeaderControlStates(true);
    updateScrollBars();
    headerHost.repaint();
    refreshComments();
    placeStartScreen();
    repaint();
}

void ArrangeTimelineComponent::placeStartScreen()
{
    // A song can have chords, sections or markers before it has a track; those lanes stay in sight.
    const int lanesBottom = displayRows.empty() ? 0 : displayRows.back().yTop + displayRows.back().height;
    const auto free = timelineBounds.withTrimmedTop(juce::jmin(lanesBottom, timelineBounds.getHeight()));
    startScreen.setBounds(free);
    startScreen.setVisible(edit != nullptr && te::getAudioTracks(*edit).isEmpty() && ! free.isEmpty());
}

void ArrangeTimelineComponent::syncTrackControlsFromEdit()
{
    syncHeaderControlStates(true);
    headerHost.repaint();
}

void ArrangeTimelineComponent::setTrackInputPeak(int trackIndex, float peak)
{
    if (trackIndex < 0)
        return;

    if (trackIndex >= static_cast<int>(trackPeaks.size()))
        trackPeaks.resize(static_cast<std::size_t>(trackIndex + 1), 0.0f);

    const float clamped = std::clamp(peak, 0.0f, 1.0f);
    trackPeaks[static_cast<std::size_t>(trackIndex)] =
        std::max(clamped, trackPeaks[static_cast<std::size_t>(trackIndex)] * kPeakDecayFactor);

    if (edit != nullptr) {
        const auto audioTracks = te::getAudioTracks(*edit);
        if (trackIndex < audioTracks.size()) {
            if (auto* at = audioTracks.getUnchecked(trackIndex)) {
                for (auto& binding : meterBindings) {
                    if (binding.trackId == at->itemID) {
                        binding.inputPeak = std::max(clamped, binding.inputPeak * kPeakDecayFactor);
                        break;
                    }
                }
            }
        }
    }
}

void ArrangeTimelineComponent::updateTrackInputPeaks(const AudioSession& session,
                                                     const std::array<float, 32>& hwInPeaks,
                                                     const std::array<bool, 32>& hwInClipped)
{
    static_assert(AudioSession::kMaxInputMeterChannels == 32,
                  "updateTrackInputPeaks array size must match AudioSession::kMaxInputMeterChannels");
    if (edit == nullptr)
        return;

    const auto audioTracks = te::getAudioTracks(*edit);
    if (static_cast<int>(trackPeaks.size()) < audioTracks.size())
        trackPeaks.resize(static_cast<std::size_t>(audioTracks.size()), 0.0f);

    std::unordered_map<te::EditItemID, TrackMeterBinding*> bindingsById;
    bindingsById.reserve(meterBindings.size());
    for (auto& binding : meterBindings)
        bindingsById.emplace(binding.trackId, &binding);

    for (int i = 0; i < audioTracks.size(); ++i) {
        auto* track = audioTracks.getUnchecked(i);
        if (track == nullptr)
            continue;

        auto bindingIt = bindingsById.find(track->itemID);
        TrackMeterBinding* binding = (bindingIt != bindingsById.end()) ? bindingIt->second : nullptr;
        const bool settled = trackPeaks[static_cast<std::size_t>(i)] == 0.0f
                             && (binding == nullptr || binding->inputPeak == 0.0f);
        if (settled && ! isTrackArmed(*track) && ! isTrackMonitoring(*track))
            continue;

        const auto reading = session.readTrackInputLevel(*track, hwInPeaks, hwInClipped);
        const float clamped = std::clamp(reading.active ? std::max(reading.peakL, reading.peakR) : 0.0f, 0.0f, 1.0f);
        auto& slot = trackPeaks[static_cast<std::size_t>(i)];
        slot = std::max(clamped, slot * kPeakDecayFactor);
        if (binding != nullptr)
            binding->inputPeak = std::max(clamped, binding->inputPeak * kPeakDecayFactor);
        if (wasRecording)
            addLiveTakeLevel(track->itemID, clamped);
    }
}

void ArrangeTimelineComponent::addLiveTakeLevel(te::EditItemID trackId, float level)
{
    const double beat = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
    auto& levels = liveTakeLevels[trackId.getRawID()];

    // Back at the start of the cycle: this is the next take.
    if (! levels.empty() && beat < levels.back().beat)
        levels.clear();

    levels.push_back({ beat, level });
}

void ArrangeTimelineComponent::setEdit(te::Edit& newEdit)
{
    cancelActiveDrag();
    commitInlineRename(false);
    detachAllTrackMeters();

    for (auto& entry : thumbnails) {
        if (entry.second != nullptr)
            entry.second->removeChangeListener(this);
    }
    thumbnails.clear();
    thumbnailFileExists.clear();

    edit = &newEdit;
    const auto savedTools = loadToolSettings(newEdit);
    primaryTool = savedTools.primary;
    secondaryTool = savedTools.secondary;

    const auto savedPreferences = loadArrangePreferences(newEdit);
    snapDivision = savedPreferences.snapDivision;
    snapRelative = savedPreferences.snapRelative;
    snapDivisionBeats = snapDivisionBeatLength(snapDivision, pixelsPerBeat);

    if (primaryToolBtn != nullptr)
        primaryToolBtn->setIcon(iconForArrangeTool(primaryTool));
    if (secondaryToolBtn != nullptr)
        secondaryToolBtn->setIcon(iconForArrangeTool(secondaryTool));

    leaveChords();
    chordLaneAsked = false;
    selectedClipIds.clear();
    trackPeaks.clear();
    hasMarqueeRange = false;
    marqueeTrackId = {};
    hasSavedZoom = false;
    scrollBeats = 0.0;
    verticalScrollPx = 0.0;
    selectedTrackIndex = 0;
    lastPlayheadBeat = 0.0;
    wasRecording = false;
    refreshFromEdit();
}

//==============================================================================
// Logic Pro Editing & Menu Commands
//==============================================================================
juce::Array<te::Clip*> ArrangeTimelineComponent::sliceMarqueeRangeClips(const juce::String& transactionName, bool splitTakes)
{
    juce::Array<te::Clip*> result;
    if (edit == nullptr || !hasMarqueeRange)
        return result;
    if (marqueeEndBeat <= marqueeStartBeat + kBeatEpsilon)
        return result;

    const auto tracks = getMarqueeTracks();
    if (tracks.empty())
        return result;

    const auto t1 = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(marqueeStartBeat));
    const auto t2 = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(marqueeEndBeat));
    const auto margin = te::TimeDuration::fromSeconds(kSplitEdgeMarginSec);

    juce::Array<te::Clip::Ptr> overlapping;
    for (auto* track : tracks) {
        if (track == nullptr)
            continue;
        for (auto* c : track->getClips()) {
            if (c == nullptr)
                continue;
            const auto pos = c->getPosition();
            if (pos.getEnd() > t1 + margin && pos.getStart() < t2 - margin)
                overlapping.add(te::Clip::Ptr(c));
        }
    }

    if (overlapping.isEmpty())
        return result;

    edit->getUndoManager().beginNewTransaction(transactionName);
    if (splitTakes && controller != nullptr) {
        undo::BatchScope batch;
        for (auto* track : tracks)
            if (track != nullptr)
                for (const double edge : { marqueeStartBeat, marqueeEndBeat })
                    for (const auto& folder : controller->getTakeFolders(*track))
                        controller->splitTakeFolder(*track, folder.id, edge);
    }

    for (auto& clipPtr : overlapping) {
        te::Clip* target = clipPtr.get();
        if (target == nullptr || (splitTakes && ProjectController::isTakeCompClip(*target)))
            continue;
        auto* track = dynamic_cast<te::AudioTrack*>(target->getTrack());
        if (track == nullptr)
            continue;

        te::Clip* leftClip = target;
        te::Clip* rightClip1 = nullptr;
        te::Clip* rightClip2 = nullptr;

        const auto pos1 = target->getPosition();
        if (t1 > pos1.getStart() + margin && t1 < pos1.getEnd() - margin) {
            if (auto* rightHalf = track->splitClip(*target, t1)) {
                rightClip1 = rightHalf;
                target = rightHalf;
            }
        }

        const auto pos2 = target->getPosition();
        if (t2 > pos2.getStart() + margin && t2 < pos2.getEnd() - margin)
            rightClip2 = track->splitClip(*target, t2);


        result.add(target);
    }

    return result;
}

void ArrangeTimelineComponent::copySelection()
{
    if (edit == nullptr || controller == nullptr)
        return;

    if (hasMarqueeRange && marqueeEndBeat > marqueeStartBeat + kBeatEpsilon) {
        // The range is sliced so the clipboard holds exactly that audio, then the slice is reverted
        // and discarded. Copy must not change the project or leave an undo or redo step, and the
        // selection stays as it was.
        const auto sliced = sliceMarqueeRangeClips("Slice Marquee for Copy");
        if (!sliced.isEmpty()) {
            controller->copyClips(sliced);

            auto& undoManager = edit->getUndoManager();
            if (undoManager.getUndoDescription() == "Slice Marquee for Copy")
                undoManager.undoCurrentTransactionOnly();

            repaint();
        }
        return;
    }

    const auto clips = getSelectedClips();
    if (!clips.isEmpty())
        controller->copyClips(clips);
}

void ArrangeTimelineComponent::cutSelection()
{
    if (edit == nullptr || controller == nullptr)
        return;

    if (hasMarqueeRange && marqueeEndBeat > marqueeStartBeat + kBeatEpsilon) {
        const auto sliced = sliceMarqueeRangeClips("Cut Marquee Range");
        if (!sliced.isEmpty()) {
            // The clipboard gets what is heard there. Takes that reach further stay, silent in these bars.
            controller->copyClips(sliced);
            {
                undo::BatchScope batch;
                for (auto* clip : sliced)
                    if (! ProjectController::isTakeCompClip(*clip))
                        clip->removeFromParent();
                for (auto* track : getMarqueeTracks())
                    if (track != nullptr)
                        controller->clearTakes(*track, marqueeStartBeat, marqueeEndBeat);
            }
            clearMarqueeRange();
            clearClipSelection();
            if (onEditChanged)
                onEditChanged();
            repaint();
        }
        return;
    }

    const auto clips = getSelectedClips();
    if (!clips.isEmpty() && controller->cutClips(clips)) {
        clearClipSelection();
        if (onEditChanged)
            onEditChanged();
        repaint();
    }
}

void ArrangeTimelineComponent::pasteAtPlayhead()
{
    if (edit == nullptr || controller == nullptr || !controller->hasClipClipboard())
        return;

    const auto audioTracks = te::getAudioTracks(*edit);
    if (audioTracks.isEmpty())
        return;

    const int targetIdx = std::clamp(selectedTrackIndex, 0, audioTracks.size() - 1);
    auto* targetTrack = audioTracks.getUnchecked(targetIdx);
    if (targetTrack == nullptr)
        return;

    const double playheadBeat = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
    auto pastedIds = controller->pasteClipsAtPlayhead(*targetTrack, playheadBeat);
    if (!pastedIds.empty()) {
        selectedClipIds = std::move(pastedIds);
        clearMarkerSelection();
        clearMarqueeRange();
        if (onEditChanged)
            onEditChanged();
        updateScrollBars();
        repaint();
    }
}

void ArrangeTimelineComponent::duplicateSelection()
{
    if (edit == nullptr || controller == nullptr)
        return;

    const auto clips = getSelectedClips();
    if (clips.isEmpty())
        return;

    auto newIds = controller->repeatClips(clips, "Duplicate Regions");

    if (!newIds.empty()) {
        selectedClipIds = std::move(newIds);
        clearMarkerSelection();
        clearMarqueeRange();
        if (onEditChanged)
            onEditChanged();
        updateScrollBars();
        repaint();
    }
}

void ArrangeTimelineComponent::repeatSelection()
{
    if (edit == nullptr || controller == nullptr)
        return;

    if (hasMarqueeRange && marqueeEndBeat > marqueeStartBeat + kBeatEpsilon) {
        const double spanBeats = marqueeEndBeat - marqueeStartBeat;
        // Takes are repeated as takes: the copy has only these bars of every take.
        std::vector<te::EditItemID> newIds;
        const auto sliced = sliceMarqueeRangeClips("Repeat Marquee Section");
        juce::Array<te::Clip::Ptr> regions; // without what the takes play: copying a take makes that anew
        for (auto* c : sliced)
            if (c != nullptr && ! ProjectController::isTakeCompClip(*c))
                regions.add(c);
        if (! sliced.isEmpty()) {
            undo::BatchScope batch;
            for (auto* track : getMarqueeTracks())
                if (track != nullptr)
                    for (const auto& folder : controller->getTakeFolders(*track))
                        if (folder.startBeat < marqueeEndBeat - kBeatEpsilon && folder.endBeat > marqueeStartBeat + kBeatEpsilon) {
                            controller->copyTakeFolder(*track, folder.id, spanBeats, marqueeStartBeat, marqueeEndBeat);
                            controller->shiftTakeFolder(*track, folder.id, 0.0); // whole again
                        }
        }
        newIds.reserve(static_cast<std::size_t>(regions.size()));
        for (const auto& c : regions) {
            const double origStartB = c->getStartBeat().inBeats();
            const double newStartB = marqueeEndBeat + std::max(0.0, origStartB - marqueeStartBeat);
            if (auto dup = te::duplicateClip(*c)) {
                RegionController::moveTo(*dup, newStartB);
                newIds.push_back(dup->itemID);
            }
        }
        if (!sliced.isEmpty()) {
            selectedClipIds = std::move(newIds);
            marqueeStartBeat += spanBeats;
            marqueeEndBeat += spanBeats;
        }
        clearMarkerSelection();
        if (onEditChanged)
            onEditChanged();
        updateScrollBars();
        repaint();
        return;
    }

    const auto clips = getSelectedClips();
    if (clips.isEmpty())
        return;

    auto newIds = controller->repeatClips(clips);
    if (!newIds.empty()) {
        selectedClipIds = std::move(newIds);
        clearMarkerSelection();
        clearMarqueeRange();
        if (onEditChanged)
            onEditChanged();
        updateScrollBars();
        repaint();
    }
}

void ArrangeTimelineComponent::deleteSelection()
{
    if (edit == nullptr)
        return;

    if (hasMarqueeRange && marqueeEndBeat > marqueeStartBeat + kBeatEpsilon) {
        const auto tracks = getMarqueeTracks();
        if (!tracks.empty()) {
            const auto t1 = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(marqueeStartBeat));
            const auto t2 = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(marqueeEndBeat));
            edit->getUndoManager().beginNewTransaction("Delete Marquee Region");
            {
                undo::BatchScope batch;
                for (auto* tr : tracks) {
                    if (tr == nullptr)
                        continue;
                    if (controller != nullptr)
                        controller->clearTakes(*tr, marqueeStartBeat, marqueeEndBeat);
                    tr->deleteRegion({ t1, t2 }, nullptr);
                }
            }
            clearMarqueeRange();
            if (onEditChanged)
                onEditChanged();
            repaint();
            return;
        }
    }

    const auto clips = getSelectedClips();

    // A selected take folder or take lane (its clips are drawn as the folder, never selected
    // as regions, which is why Delete did nothing until the folder was flattened).
    if (clips.isEmpty() && deleteSelectedTakeOrFolder())
        return;

    if (!clips.isEmpty()) {
        edit->getUndoManager().beginNewTransaction("Delete Regions");
        {
            // One undo step for the whole delete, including any shuffle that closes the gap.
            undo::BatchScope batch;
            juce::Array<te::Clip::Ptr> held;
            for (auto* c : clips)
                held.add(c);
            for (auto& c : held) {
                // Several clips can play one folder's takes, and go together with the first.
                if (c == nullptr || c->getClipTrack() == nullptr)
                    continue;

                if (controller != nullptr) {
                    controller->deleteClipByPolicy(*c);
                } else {
                    c->removeFromParent();
                }
            }
        }
        clearClipSelection();
        if (onEditChanged)
            onEditChanged();
        repaint();
    }
}

void ArrangeTimelineComponent::selectSingleClip(te::EditItemID clipId)
{
    setSingleClipSelection(clipId);
    repaint();
}

void ArrangeTimelineComponent::selectAllClips()
{
    if (edit == nullptr)
        return;

    clearMarkerSelection();
    selectedClipIds.clear();
    for (auto* tr : te::getAudioTracks(*edit)) {
        if (tr == nullptr)
            continue;
        for (auto* c : tr->getClips()) {
            if (c != nullptr)
                selectedClipIds.push_back(c->itemID);
        }
    }
    clearMarqueeRange();
    repaint();
}

void ArrangeTimelineComponent::toggleLoopSelection()
{
    if (edit == nullptr || controller == nullptr)
        return;

    const auto clips = getSelectedClips();
    if (clips.isEmpty())
        return;

    std::vector<te::Clip*> loopable;
    bool anyUnlooped = false;
    for (auto* clip : clips)
        if (clip->canLoop()) {
            loopable.push_back(clip);
            anyUnlooped = anyUnlooped || ! clip->isLooping();
        }

    const auto result = RegionController::setLoop(loopable, anyUnlooped);
    if (result.message.isNotEmpty() && onNotice)
        onNotice(result.message);
    if (onEditChanged)
        onEditChanged();
    repaint();
}

void ArrangeTimelineComponent::toggleMuteSelection()
{
    if (edit == nullptr || controller == nullptr)
        return;

    const auto clips = getSelectedClips();
    if (clips.isEmpty())
        return;

    controller->toggleClipMute(clips);
    if (onEditChanged)
        onEditChanged();
    repaint();
}

void ArrangeTimelineComponent::joinSelection()
{
    if (edit == nullptr || controller == nullptr)
        return;

    const auto result = controller->joinClips(getSelectedClips());
    if (result.problem.isNotEmpty() && onNotice)
        onNotice(result.problem);

    if (! result.regions.empty()) {
        setSingleClipSelection(result.regions.front());
        selectedClipIds = result.regions;
        clearMarqueeRange();
        if (onEditChanged)
            onEditChanged();
        repaint();
    }
}

void ArrangeTimelineComponent::setCycleToSelection()
{
    if (edit == nullptr)
        return;

    double minBeat = std::numeric_limits<double>::max();
    double maxBeat = 0.0;

    if (hasMarqueeRange && marqueeEndBeat > marqueeStartBeat + kBeatEpsilon) {
        minBeat = marqueeStartBeat;
        maxBeat = marqueeEndBeat;
    } else {
        for (auto* clip : getSelectedClips()) {
            if (clip == nullptr)
                continue;
            const auto r = clip->getEditBeatRange();
            minBeat = std::min(minBeat, r.getStart().inBeats());
            maxBeat = std::max(maxBeat, r.getEnd().inBeats());
        }
    }

    if (maxBeat > minBeat + kBeatEpsilon) {
        applyCycleRangeBeats(minBeat, std::max(minBeat + CycleStripModel::kMinRangeBeats, maxBeat), true);
        repaint();
    }
}

void ArrangeTimelineComponent::nudgeSelection(double beats)
{
    if (edit == nullptr || controller == nullptr || std::abs(beats) <= kBeatEpsilon)
        return;

    const auto clips = getSelectedClips();
    if (clips.isEmpty())
        return;

    controller->nudgeClips(clips, beats);
    if (onEditChanged)
        onEditChanged();
    updateScrollBars();
    repaint();
}

bool ArrangeTimelineComponent::movePlayhead(double beat)
{
    return controller != nullptr && controller->movePlayheadToBeat(beat);
}

void ArrangeTimelineComponent::stepPlayheadByBars(int barDelta)
{
    if (edit == nullptr || barDelta == 0)
        return;

    const auto& sequence = edit->tempoSequence;
    const double curBeat = sequence.toBeats(edit->getTransport().getPosition()).inBeats();
    const int currentBar = tempoGrid::barNumberForBeat(sequence, curBeat);
    const double newBeat = std::max(0.0, tempoGrid::beatForBarNumber(sequence, currentBar + barDelta));
    if (! movePlayhead(newBeat))
        return;

    // Keep stepped playhead visible in viewport
    const double visibleBeats = std::max(1.0, static_cast<double>(timelineBounds.getWidth()) / std::max(1.0, pixelsPerBeat));
    if (newBeat < scrollBeats || newBeat > scrollBeats + visibleBeats) {
        scrollBeats = std::max(0.0, newBeat - visibleBeats * 0.25);
        updateScrollBars();
    }
    repaint();
}

void ArrangeTimelineComponent::zoomHorizontal(double factor)
{
    if (factor <= 0.0 || timelineBounds.getWidth() <= px(kSpace24))
        return;

    double anchorX = static_cast<double>(timelineBounds.getCentreX());
    if (edit != nullptr) {
        const double posBeats = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
        const float pxPos = beatToX(posBeats);
        if (pxPos >= static_cast<float>(timelineBounds.getX()) && pxPos <= static_cast<float>(timelineBounds.getRight()))
            anchorX = static_cast<double>(pxPos);
    }

    const double anchorBeat = xToBeat(static_cast<float>(anchorX));
    pixelsPerBeat = std::clamp(pixelsPerBeat * factor,
                               static_cast<double>(kMinPxPerBeat),
                               static_cast<double>(kMaxPxPerBeat));
    const double relPx = anchorX - static_cast<double>(timelineBounds.getX());
    scrollBeats = std::max(0.0, anchorBeat - relPx / std::max(1.0, pixelsPerBeat));
    updateScrollBars();
    repaint();
}

void ArrangeTimelineComponent::zoomVertical(int pxDelta)
{
    if (pxDelta == 0)
        return;

    const int newHeight = std::clamp(trackRowHeight + pxDelta, px(kMinTrackH), px(kMaxTrackH));
    if (newHeight == trackRowHeight)
        return;

    trackRowHeight = newHeight;
    rebuildRows();
    layoutHeaderWidgets();
    updateScrollBars();
    headerHost.repaint();
    repaint();
}

void ArrangeTimelineComponent::toggleSelectedTrackMute()
{
    if (edit == nullptr)
        return;

    const auto audioTracks = te::getAudioTracks(*edit);
    if (selectedTrackIndex < 0 || selectedTrackIndex >= audioTracks.size())
        return;

    if (auto* tr = audioTracks.getUnchecked(selectedTrackIndex)) {
        controller->setTrackMuted(*tr, !controller->isTrackMuted(*tr));
        syncHeaderControlStates(true);
        notifyTrackValueChanged();
        headerHost.repaint();
        repaint();
    }
}

void ArrangeTimelineComponent::toggleSelectedTrackSolo()
{
    if (edit == nullptr)
        return;

    const auto audioTracks = te::getAudioTracks(*edit);
    if (selectedTrackIndex < 0 || selectedTrackIndex >= audioTracks.size())
        return;

    if (auto* tr = audioTracks.getUnchecked(selectedTrackIndex)) {
        controller->setTrackSoloed(*tr, !controller->isTrackSoloed(*tr));
        syncHeaderControlStates(true);
        notifyTrackValueChanged();
        headerHost.repaint();
        repaint();
    }
}

//==============================================================================
float ArrangeTimelineComponent::beatToX(double beat) const noexcept
{
    return static_cast<float>(timelineBounds.getX()) + static_cast<float>((beat - scrollBeats) * pixelsPerBeat);
}

double ArrangeTimelineComponent::xToBeat(float x) const noexcept
{
    const double rel = static_cast<double>(x - static_cast<float>(timelineBounds.getX()));
    return std::max(0.0, scrollBeats + rel / std::max(1.0, pixelsPerBeat));
}

double ArrangeTimelineComponent::snapBeat(double beat, bool ignoreSnap) const noexcept
{
    const double clamped = std::max(0.0, beat);
    const double division = getEffectiveSnapBeats();

    if (ignoreSnap || division <= kBeatEpsilon)
        return clamped;

    if (edit != nullptr && division >= (kBeatsPerBarSnap - kBeatEpsilon))
        return tempoGrid::snapToBar(edit->tempoSequence, clamped);

    return tempoGrid::snapToDivision(clamped, division);
}

double ArrangeTimelineComponent::snapDeltaBeats(double delta,
                                                 bool ignoreSnap,
                                                 double anchorBeat) const noexcept
{
    const double division = getEffectiveSnapBeats();

    if (ignoreSnap || division <= kBeatEpsilon)
        return delta;

    if (edit != nullptr && division >= (kBeatsPerBarSnap - kBeatEpsilon)) {
        const auto& sequence = edit->tempoSequence;
        auto snappedBarBeat = [&sequence](double beat) {
            return beat >= 0.0 ? tempoGrid::snapToBar(sequence, beat)
                               : -tempoGrid::snapToBar(sequence, -beat);
        };
        const double snappedAnchor = snappedBarBeat(std::max(0.0, anchorBeat));
        const double snappedTarget = snappedBarBeat(anchorBeat + delta);
        return snappedTarget - snappedAnchor;
    }

    return std::round(delta / division) * division;
}

double ArrangeTimelineComponent::getTotalTimelineBeats() const
{
    double maxBeat = kMinTimelineBeats;
    if (edit != nullptr) {
        const auto len = edit->getLength();
        if (len > te::TimeDuration::fromSeconds(0.0)) {
            const double editBeats = edit->tempoSequence.toBeats(te::TimePosition::fromSeconds(len.inSeconds())).inBeats();
            maxBeat = std::max(maxBeat, editBeats + 32.0);
        }
        const auto loopEnd = edit->tempoSequence.toBeats(edit->getTransport().getLoopRange().getEnd()).inBeats();
        maxBeat = std::max(maxBeat, loopEnd + 32.0);
    }
    return maxBeat;
}

int ArrangeTimelineComponent::getTotalContentHeight() const noexcept
{
    if (displayRows.empty())
        return 0;
    const auto& last = displayRows.back();
    return last.yTop + last.height + px(kSpace24);
}

double ArrangeTimelineComponent::getTimeSigBeatsPerBar() const
{
    if (edit == nullptr)
        return 4.0;
    const auto& ts = edit->tempoSequence.getTimeSigAt(te::TimePosition::fromSeconds(0.0));
    return std::max(1.0, static_cast<double>(ts.numerator.get()));
}

void ArrangeTimelineComponent::notifyTrackValueChanged()
{
    if (onTrackValueChanged)
        onTrackValueChanged();
    else if (onEditChanged)
        onEditChanged();
}

//==============================================================================
juce::Rectangle<int> ArrangeTimelineComponent::getMarkerFlagStripBounds() const noexcept
{
    auto lane = getArrangementLaneBounds();
    return lane.removeFromTop(std::max(0, lane.getHeight() - px(kArrangementLaneH)));
}

juce::Rectangle<int> ArrangeTimelineComponent::getSectionBlocksBounds() const noexcept
{
    auto lane = getArrangementLaneBounds();
    return lane.removeFromBottom(std::min(lane.getHeight(), px(kArrangementLaneH)));
}

juce::Rectangle<int> ArrangeTimelineComponent::getMarkerChipRect(te::MarkerClip& marker) const
{
    if (edit == nullptr)
        return {};

    const int markerId = marker.getMarkerID();

    if (MarkerController::kindOf(marker) == MarkerController::Kind::section)
        return getArrangementSectionBoundsForTest(markerId);

    const auto strip = getMarkerFlagStripBounds();
    if (strip.isEmpty())
        return {};

    const auto flags = MarkerController::getFlags(*edit);
    for (std::size_t i = 0; i < flags.size(); ++i) {
        if (flags[i].markerId != markerId)
            continue;

        const int x = px(beatToX(flags[i].startBeat));
        const float textW = text_fit::widthOf(laf.makeFont(norma::core::text::label), flags[i].name);
        int width = std::clamp(px(textW + kLaneChipPad * 2.0f), px(kLaneChipMinW), px(kMarkerFlagMaxW));

        // Two flags close together both stay readable: the first gives way.
        if (i + 1 < flags.size())
            width = std::clamp(px(beatToX(flags[i + 1].startBeat)) - x - px(kSpace2), px(kSpace12), width);

        return { x, strip.getCentreY() - px(kLaneChipH) / 2, width, px(kLaneChipH) };
    }

    return {};
}

juce::Rectangle<int> ArrangeTimelineComponent::getArrangementLaneBounds() const noexcept
{
    const int scrollY = px(static_cast<float>(verticalScrollPx));
    for (const auto& row : displayRows) {
        if (row.kind != RowKind::arrangementLane)
            continue;
        return { timelineBounds.getX(), timelineBounds.getY() + row.yTop - scrollY,
                 timelineBounds.getWidth(), row.height };
    }
    return {};
}

juce::Rectangle<int> ArrangeTimelineComponent::getArrangementHeaderBounds() const noexcept
{
    const int scrollY = px(static_cast<float>(verticalScrollPx));
    for (const auto& row : displayRows) {
        if (row.kind != RowKind::arrangementLane)
            continue;
        return { 0, timelineBounds.getY() + row.yTop - scrollY, timelineBounds.getX(), row.height };
    }
    return {};
}

juce::Rectangle<int> ArrangeTimelineComponent::getArrangementAddBounds() const noexcept
{
    auto header = getArrangementHeaderBounds();
    if (header.isEmpty())
        return {};
    const int ctrl = px(norma::core::size::controlSm);
    header.removeFromRight(px(norma::core::space::s8));
    return header.removeFromRight(ctrl).withSizeKeepingCentre(ctrl, ctrl);
}

juce::Rectangle<int> ArrangeTimelineComponent::getArrangementSectionRect(double startBeat, double endBeat) const
{
    const auto lane = getSectionBlocksBounds();
    if (lane.isEmpty())
        return {};

    const int x1 = px(beatToX(startBeat));
    const int x2 = px(beatToX(endBeat));
    if (x2 <= x1)
        return {};

    const int y = lane.getY() + px(kSpace2);
    const int height = lane.getHeight() - px(kSpace4);
    return { x1, y, x2 - x1, height };
}

bool ArrangeTimelineComponent::isOnSectionBlocks(int y) const noexcept
{
    const auto blocks = getSectionBlocksBounds();
    return y >= blocks.getY() && y < blocks.getBottom();
}

int ArrangeTimelineComponent::findArrangementSectionAt(juce::Point<int> pos) const
{
    if (edit == nullptr || ! isOnSectionBlocks(pos.y))
        return 0;

    for (const auto& section : ArrangementController::getSections(*edit))
        if (getArrangementSectionRect(section.startBeat, section.endBeat).contains(pos))
            return section.markerId;

    return 0;
}

int ArrangeTimelineComponent::findArrangementBoundaryNear(juce::Point<int> pos) const
{
    if (edit == nullptr || ! isOnSectionBlocks(pos.y))
        return 0;

    for (const auto& section : ArrangementController::getSections(*edit))
        if (std::abs(pos.x - px(beatToX(section.startBeat))) <= px(kSpace4))
            return section.markerId;

    return 0;
}

int ArrangeTimelineComponent::findLastSectionEndNear(juce::Point<int> pos) const
{
    if (edit == nullptr || ! isOnSectionBlocks(pos.y))
        return 0;

    const auto sections = ArrangementController::getSections(*edit);
    return ! sections.empty() && std::abs(pos.x - px(beatToX(sections.back().endBeat))) <= px(kSpace4)
               ? sections.back().markerId
               : 0;
}

juce::Rectangle<int> ArrangeTimelineComponent::getArrangementSectionBoundsForTest(int markerId) const
{
    if (edit == nullptr || markerId <= 0)
        return {};

    for (const auto& section : ArrangementController::getSections(*edit))
        if (section.markerId == markerId)
            return getArrangementSectionRect(section.startBeat, section.endBeat);

    return {};
}

juce::PopupMenu ArrangeTimelineComponent::buildArrangementSectionMenu(int markerId) const
{
    juce::PopupMenu menu;
    if (edit == nullptr || markerId <= 0)
        return menu;

    const auto sections = ArrangementController::getSections(*edit);
    const ArrangementController::Section* section = nullptr;

    for (const auto& candidate : sections) {
        if (candidate.markerId == markerId) {
            section = &candidate;
            break;
        }
    }

    if (section == nullptr)
        return menu;

    const double playheadBeat =
        edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
    const bool canSplit = playheadBeat > section->startBeat && playheadBeat < section->endBeat;

    menu.addItem(1, "New Section Before");
    menu.addItem(2, "Repeat Section");
    menu.addItem(3, "Split at Playhead", canSplit);
    if (onRehearseSection != nullptr)
        menu.addItem(5, "Rehearse Section");
    if (komitesController != nullptr)
    {
        juce::PopupMenu energyMenu;
        energyMenu.addItem(10, "Auto");
        energyMenu.addItem(11, "Low");
        energyMenu.addItem(12, "Medium");
        energyMenu.addItem(13, "High");
        menu.addSubMenu("Energy", energyMenu);
    }
    if (onShowBandForSection != nullptr)
        menu.addItem(14, "How the Players Play Here");
    menu.addSubMenu("Lead-In", LeadInMenu::build(*edit, markerId), LeadIns::whyNot(*edit, markerId).isEmpty(), juce::Image(),
                    ! LeadIns::get(*edit, markerId).isEmpty());
    menu.addSeparator();
    menu.addItem(15, "Go to Section");
    menu.addItem(16, "Cycle Section");
    menu.addItem(17, "Add Marker Here");
    if (VolumeShape::isDrawn(*edit, nullptr))
        menu.addItem(18, "Remove the Song's Fades");
    menu.addSeparator();
    menu.addItem(4, ArrangementController::sectionHasRegions(*edit, markerId)
                         ? "Clear Section"
                         : "Delete Section");
    return menu;
}

void ArrangeTimelineComponent::deleteArrangementSection(int markerId)
{
    if (edit == nullptr || controller == nullptr || markerId <= 0)
        return;

    juce::String name;
    if (auto* marker = MarkerController::findMarker(*edit, markerId))
        name = marker->getName();

    const auto result = ArrangementController::deleteSection(*edit, *controller, markerId);

    if (! result.ok) {
        if (onNotice)
            onNotice(result.message);
        repaint();
        return;
    }

    if (result.cleared) {
        selectedSectionId = markerId;
        if (onNotice)
            onNotice("Cleared " + name + ". Press Delete again to delete the section too.");
    } else if (result.removed) {
        selectedSectionId = 0;
    }

    if (onEditChanged)
        onEditChanged();
    repaint();
}

void ArrangeTimelineComponent::selectSection(int markerId)
{
    if (selectedSectionId == markerId)
        return;

    selectedSectionId = markerId;
    repaint(getArrangementLaneBounds());
    repaint();
}

void ArrangeTimelineComponent::setEnergyForAllPlayers(int markerId, int energy)
{
    if (edit == nullptr || komitesController == nullptr || markerId <= 0)
        return;

    const int value = energy < 0 ? -1 : juce::jlimit(0, 2, energy);
    bool changed = false;

    {
        undo::beginTransaction(*edit, "Section Energy, Everyone");
        undo::BatchScope batch;

        for (auto* track : komitesController->getPlayerTracks())
        {
            if (track == nullptr)
                continue;

            auto state = komitesController->getState(*track);

            if (! state.has_value())
                continue;

            komites::KomitesController::SectionStyle* found = nullptr;

            for (int i = 0; i < state->sections.size(); ++i)
                if (state->sections.getReference(i).markerId == markerId)
                {
                    found = &state->sections.getReference(i);
                    break;
                }

            if (found != nullptr)
            {
                if (found->energy == value)
                    continue;

                found->energy = value;
            }
            else
            {
                komites::KomitesController::SectionStyle section;
                section.markerId = markerId;
                section.energy = value;
                state->sections.add(section);
            }

            komitesController->setState(*track, *state, komites::KomitesController::Undo::newStep,
                                       "Section Energy, Everyone");
            changed = true;
        }
    }

    undo::sealOpenTransaction(*edit);

    if (! changed)
        return;

    if (onEditChanged)
        onEditChanged();

    repaint();
}

void ArrangeTimelineComponent::handleArrangementSectionMenuResult(int markerId, int itemId)
{
    if (edit == nullptr || controller == nullptr || markerId <= 0)
        return;

    if (itemId == 5) {
        if (onRehearseSection)
            onRehearseSection(markerId);
        return;
    }

    if (itemId == LeadInMenu::kHearId) {
        if (const double beat = LeadInMenu::hearFrom(*edit, markerId); beat >= 0.0 && onPlayFrom)
            onPlayFrom(beat);
        return;
    }

    if (LeadInMenu::isItem(itemId)) {
        if (const auto done = LeadInMenu::choose(*edit, markerId, itemId); ! done.ok) {
            if (onNotice)
                onNotice(done.message);
        } else if (onEditChanged) {
            onEditChanged();
        }
        repaint();
        return;
    }

    if (itemId >= 10 && itemId <= 13) {
        setEnergyForAllPlayers(markerId, itemId - 11);
        return;
    }

    if (itemId == 14) {
        if (onShowBandForSection)
            onShowBandForSection(markerId);
        return;
    }

    if (itemId == 4) {
        deleteArrangementSection(markerId);
        return;
    }

    if (itemId == 15) {
        goToMarker(markerId);
        return;
    }

    if (itemId == 16) {
        cycleMarker(markerId);
        return;
    }

    if (itemId == 18) {
        removeSongVolumeCurve();
        return;
    }

    if (itemId == 17) {
        const auto* marker = MarkerController::findMarker(*edit, markerId);
        addMarkerFlagAt(sectionMenuBeat >= 0.0 || marker == nullptr
                            ? std::max(0.0, sectionMenuBeat)
                            : edit->tempoSequence.toBeats(marker->getPosition().getStart()).inBeats());
        return;
    }

    ArrangementController::Result result;

    switch (itemId) {
        case 1:
            result = ArrangementController::insertSection(*edit, *controller, markerId, 0.0);
            break;
        case 2:
            result = ArrangementController::doubleSection(*edit, *controller, markerId);
            break;
        case 3: {
            const double playheadBeat =
                edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
            result = ArrangementController::splitSection(*edit, *controller, markerId, playheadBeat);
            break;
        }
        default:
            return;
    }

    if (! result.ok) {
        if (onNotice)
            onNotice(result.message);
        repaint();
        return;
    }

    selectedSectionId = result.markerId > 0 ? result.markerId : markerId;
    if (onEditChanged)
        onEditChanged();
    repaint();
}

juce::PopupMenu ArrangeTimelineComponent::buildArrangementSectionMenuForTest(int markerId) const
{
    return buildArrangementSectionMenu(markerId);
}

void ArrangeTimelineComponent::handleArrangementSectionMenuResultForTest(int markerId, int itemId)
{
    handleArrangementSectionMenuResult(markerId, itemId);
}

void ArrangeTimelineComponent::updateArrangementSectionDropTarget(int pointerX)
{
    if (edit == nullptr)
        return;

    const auto sections = ArrangementController::getSections(*edit);
    if (sections.empty())
        return;

    struct Boundary {
        double beat = 0.0;
        int beforeId = 0;
    };

    std::vector<Boundary> boundaries;
    boundaries.reserve(sections.size() + 1);

    for (const auto& section : sections)
        boundaries.push_back({ section.startBeat, section.markerId });

    boundaries.push_back({ sections.back().endBeat, 0 });

    const Boundary* nearest = nullptr;
    float nearestDistance = std::numeric_limits<float>::max();

    for (const auto& boundary : boundaries) {
        const float distance = std::abs(static_cast<float>(pointerX) - beatToX(boundary.beat));
        if (distance < nearestDistance) {
            nearestDistance = distance;
            nearest = &boundary;
        }
    }

    if (nearest != nullptr) {
        arrangementSectionDropBeat = nearest->beat;
        arrangementSectionDropBeforeId = nearest->beforeId;
    }
}

void ArrangeTimelineComponent::refreshComments()
{
    commentPins.clear();

    if (! commentPinsShown || edit == nullptr)
        return;

    auto file = commentsFile;

    if (file == juce::File{})
        file = CommentStore::pathForEdit(*edit);

    if (file == juce::File{} || ! file.existsAsFile()) {
        cachedCommentStore.reset();
        cachedCommentEdit = nullptr;
        cachedCommentsPath = {};
        cachedCommentsSize = -1;
        return;
    }

    const auto mtime = file.getLastModificationTime();
    const auto fileSize = file.getSize();
    if (cachedCommentStore == nullptr
        || cachedCommentEdit != edit
        || cachedCommentsPath != file
        || cachedCommentsMtime != mtime
        || cachedCommentsSize != fileSize) {
        cachedCommentStore = std::make_unique<CommentStore>(*edit, file);
        cachedCommentEdit = edit;
        cachedCommentsPath = file;
        cachedCommentsMtime = mtime;
        cachedCommentsSize = fileSize;
    } else {
        cachedCommentStore->resolveAnchors();
    }

    for (const auto& comment : cachedCommentStore->getAll()) {
        CommentPin pin;
        pin.id = comment.id;
        pin.startBeat = comment.anchor.startBeat;
        pin.endBeat = comment.anchor.endBeat;
        pin.state = comment.anchorState;
        pin.status = comment.status;
        pin.clipId = comment.anchor.clipId;
        commentPins.push_back(std::move(pin));
    }
}

void ArrangeTimelineComponent::setCommentsFile(const juce::File& file)
{
    commentsFile = file;
    cachedCommentsSize = -1;
    refreshComments();
    repaint();
}

void ArrangeTimelineComponent::setCommentPinsShown(bool shown)
{
    if (commentPinsShown == shown)
        return;

    commentPinsShown = shown;
    if (! shown) {
        commentPins.clear();
    } else {
        refreshComments();
    }
    repaint();
}

juce::Rectangle<int> ArrangeTimelineComponent::getCommentPinRect(const juce::String& commentId) const
{
    if (timelineBounds.isEmpty())
        return {};

    for (const auto& pin : commentPins) {
        if (pin.id != commentId)
            continue;

        const int size = px(norma::core::size::iconSm);
        const int x = px(beatToX(pin.startBeat)) - size / 2;
        const int y = timelineBounds.getY() + px(norma::core::space::s2);
        // A pin at bar 1.1 must not be half hidden under the track headers.
        const int clampedX = std::clamp(x,
                                        timelineBounds.getX() + px(norma::core::space::s2),
                                        timelineBounds.getRight() - size
                                            - px(norma::core::space::s2));
        return { clampedX, y, size, size };
    }

    return {};
}

juce::String ArrangeTimelineComponent::findCommentPinAt(juce::Point<int> pos) const
{
    for (auto it = commentPins.rbegin(); it != commentPins.rend(); ++it)
        if (getCommentPinRect(it->id).contains(pos))
            return it->id;

    return {};
}

bool ArrangeTimelineComponent::activateCommentPinForTest(const juce::String& commentId)
{
    for (const auto& pin : commentPins) {
        if (pin.id != commentId)
            continue;

        if (onCommentPinClicked)
            onCommentPinClicked(pin.id);

        return true;
    }

    return false;
}

void ArrangeTimelineComponent::revealCommentAnchor(double startBeat, const juce::String& clipId)
{
    if (edit == nullptr)
        return;

    const double beat = std::max(0.0, startBeat);

    if (clipId.isNotEmpty()) {
        if (auto* clip = te::findClipForID(*edit, te::EditItemID::fromString(clipId))) {
            setSingleClipSelection(clip->itemID);

            if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(clip->getTrack())) {
                const auto tracks = te::getAudioTracks(*edit);
                const int index = tracks.indexOf(audioTrack);

                if (index >= 0)
                    selectedTrackIndex = index;
            }
        }
    }

    movePlayhead(beat);

    if (pixelsPerBeat > 0.0 && ! timelineBounds.isEmpty()) {
        const double visibleBeats = static_cast<double>(timelineBounds.getWidth()) / pixelsPerBeat;
        const double leftEdge = scrollBeats;
        const double rightEdge = scrollBeats + visibleBeats;

        if (beat < leftEdge || beat > rightEdge - visibleBeats * 0.1)
            scrollBeats = std::max(0.0, beat - visibleBeats * 0.25);

        updateScrollBars();
    }

    repaint();
}

juce::Rectangle<int> ArrangeTimelineComponent::getCycleStripBounds() const noexcept
{
    if (rulerBounds.isEmpty())
        return {};

    return { rulerBounds.getX(), rulerBounds.getY(), rulerBounds.getWidth(), px(kCycleStripH) };
}

juce::Rectangle<int> ArrangeTimelineComponent::getPunchStripBounds() const noexcept
{
    if (rulerBounds.isEmpty() || ! isAutopunchStripVisible())
        return {};

    return { rulerBounds.getX(), rulerBounds.getY() + px(kCycleStripH),
             rulerBounds.getWidth(), px(kPunchStripH) };
}

bool ArrangeTimelineComponent::areGlobalTracksVisible() const noexcept
{
    return edit != nullptr && MarkerController::areGlobalTracksVisible(*edit);
}

void ArrangeTimelineComponent::toggleGlobalTracks()
{
    if (edit == nullptr)
        return;

    const bool visible = ! MarkerController::areGlobalTracksVisible(*edit);
    MarkerController::setGlobalTracksVisible(*edit, visible);
    globalTracksBtn.setToggleState(visible, juce::dontSendNotification);
    refreshFromEdit();

    if (onEditChanged)
        onEditChanged();
}

void ArrangeTimelineComponent::requestNewTracks()
{
    if (onNewTracksRequested)
        onNewTracksRequested();
    else
        showAddTrackMenu();
}

void ArrangeTimelineComponent::highlightTargetForAgent(const juce::String& target)
{
    if (edit == nullptr)
        return;

    const auto text = target.trim();
    auto barStartTime = [this](int oneBasedBar) {
        const int bars = juce::jmax(0, oneBasedBar - 1);
        return edit->tempoSequence.toTime(te::tempo::BarsAndBeats { .bars = bars });
    };

    if (text.startsWithIgnoreCase("Track ")) {
        const int oneBased = text.fromFirstOccurrenceOf("Track ", false, false)
                                 .getIntValue();
        if (oneBased > 0)
            setSelectedTrackIndex(oneBased - 1);
        return;
    }

    if (text.startsWithIgnoreCase("Bars ")) {
        const auto range = text.fromFirstOccurrenceOf("Bars ", false, false)
                               .retainCharacters("0123456789-");
        const int first = range.upToFirstOccurrenceOf("-", false, false).getIntValue();
        const int last = range.fromFirstOccurrenceOf("-", false, false).getIntValue();

        if (first > 0) {
            const auto start = barStartTime(first);
            const auto end = last > first ? barStartTime(last + 1) : start + te::TimeDuration::fromSeconds(2.0);
            edit->getTransport().setPosition(start);
            CycleController::setRange(*edit, nullptr,
                                      edit->tempoSequence.toBeats(start).inBeats(),
                                      edit->tempoSequence.toBeats(end).inBeats(), true);
            repaint();
        }
        return;
    }

    if (text.startsWithIgnoreCase("Bar ")) {
        const int oneBased = text.fromFirstOccurrenceOf("Bar ", false, false).getIntValue();
        if (oneBased > 0) {
            edit->getTransport().setPosition(barStartTime(oneBased));
            repaint();
        }
    }
}

void ArrangeTimelineComponent::duplicateSelectedTrackSettings()
{
    if (edit == nullptr || controller == nullptr)
        return;

    const auto audioTracks = te::getAudioTracks(*edit);

    if (selectedTrackIndex < 0 || selectedTrackIndex >= audioTracks.size()) {
        if (onNotice)
            onNotice("Select a track first.");
        return;
    }

    auto* source = audioTracks.getUnchecked(selectedTrackIndex);

    if (source == nullptr || controller->duplicateTrack(*source, false, "New Track, Same Settings") == nullptr) {
        if (onNotice)
            onNotice("This track cannot be copied.");
        return;
    }

    refreshFromEdit();
    setSelectedTrackIndex(selectedTrackIndex + 1);

    if (onEditChanged)
        onEditChanged();
}

bool ArrangeTimelineComponent::isAutopunchStripVisible() const noexcept
{
    return edit != nullptr && PunchController::getSettings(*edit).enabled;
}

int ArrangeTimelineComponent::getRulerHeightForTest() const noexcept
{
    return px(kRulerBaseH
              + (isAutopunchStripVisible() ? kPunchStripH : 0.0f)
              + (areGlobalTracksVisible() ? kTempoLaneH + kSignatureLaneH : 0.0f));
}

juce::Rectangle<int> ArrangeTimelineComponent::getPunchRangeRect() const
{
    const auto strip = getPunchStripBounds();

    if (strip.isEmpty() || edit == nullptr)
        return {};

    const auto settings = PunchController::getSettings(*edit);
    const float x1 = beatToX(settings.startBeat);
    const float x2 = beatToX(settings.endBeat);
    return { px(x1), strip.getY() + px(kSpace2),
             std::max(px(kMinClipPx), px(x2 - x1)), px(kCycleBarH) };
}

ArrangeTimelineComponent::PunchHit
ArrangeTimelineComponent::hitTestPunchStrip(juce::Point<int> pos) const
{
    const auto strip = getPunchStripBounds();

    if (strip.isEmpty() || ! strip.contains(pos) || edit == nullptr)
        return PunchHit::none;

    const auto settings = PunchController::getSettings(*edit);
    const float x1 = beatToX(settings.startBeat);
    const float x2 = beatToX(settings.endBeat);
    const float width = std::max(0.0f, x2 - x1);
    const float handle = std::min(static_cast<float>(px(kHandleZone)), width / 3.0f);
    const float x = static_cast<float>(pos.x);

    if (std::abs(x - x1) <= handle)
        return PunchHit::leftEdge;
    if (std::abs(x - x2) <= handle)
        return PunchHit::rightEdge;
    if (x > x1 && x < x2)
        return PunchHit::body;

    return PunchHit::empty;
}

void ArrangeTimelineComponent::applyPunchRangeBeats(double startBeat,
                                                    double endBeat,
                                                    std::optional<bool> enabled)
{
    if (edit == nullptr)
        return;

    PunchController::setRange(*edit, nullptr, startBeat, endBeat);

    if (enabled.has_value())
        PunchController::setEnabled(*edit, nullptr, *enabled);

    if (onPunchRangeChanged)
        onPunchRangeChanged(startBeat, endBeat, enabled);

    repaint(rulerBounds);
    repaint();
}

void ArrangeTimelineComponent::setPunchToSelection()
{
    if (edit == nullptr)
        return;

    double minBeat = std::numeric_limits<double>::max();
    double maxBeat = 0.0;

    if (hasMarqueeRange && marqueeEndBeat > marqueeStartBeat + kBeatEpsilon) {
        minBeat = marqueeStartBeat;
        maxBeat = marqueeEndBeat;
    } else {
        for (auto* clip : getSelectedClips()) {
            if (clip == nullptr)
                continue;

            const auto range = clip->getEditBeatRange();
            minBeat = std::min(minBeat, range.getStart().inBeats());
            maxBeat = std::max(maxBeat, range.getEnd().inBeats());
        }
    }

    if (maxBeat > minBeat + kBeatEpsilon)
        applyPunchRangeBeats(minBeat,
                             std::max(minBeat + PunchController::kMinRangeBeats, maxBeat),
                             true);
}

void ArrangeTimelineComponent::beginPunchDrag(PunchHit hit, double atBeat)
{
    if (edit == nullptr || hit == PunchHit::none)
        return;

    const auto settings = PunchController::getSettings(*edit);
    activePunchHit = hit;
    initialPunchStart = settings.startBeat;
    initialPunchEnd = settings.endBeat;
    initialPunchEnabled = settings.enabled;
    dragStartBeat = std::max(0.0, atBeat);
    dragCurrentBeat = dragStartBeat;

    switch (hit) {
        case PunchHit::body: dragMode = DragMode::punchMove; break;
        case PunchHit::leftEdge: dragMode = DragMode::punchResizeLeft; break;
        case PunchHit::rightEdge: dragMode = DragMode::punchResizeRight; break;
        case PunchHit::empty: dragMode = DragMode::punchCreate; break;
        case PunchHit::none: break;
    }
}

void ArrangeTimelineComponent::finishPunchDrag()
{
    const PunchHit hit = activePunchHit;
    activePunchHit = PunchHit::none;
    dragMode = DragMode::none;

    if (edit == nullptr || hit == PunchHit::none)
        return;

    constexpr double kMin = PunchController::kMinRangeBeats;

    if (hit == PunchHit::empty) {
        const double start = std::max(0.0, std::min(dragStartBeat, dragCurrentBeat));
        const double end = std::max(dragStartBeat, dragCurrentBeat);

        if (end - start >= kMin - kBeatEpsilon)
            applyPunchRangeBeats(start, end, true);

        return;
    }

    if (hit == PunchHit::body) {
        const double length = std::max(kMin, initialPunchEnd - initialPunchStart);
        const double delta = dragCurrentBeat - dragStartBeat;
        const double start = std::max(0.0, initialPunchStart + delta);
        applyPunchRangeBeats(start, start + length, std::nullopt);
        return;
    }

    if (hit == PunchHit::leftEdge) {
        const double start = std::clamp(dragCurrentBeat, 0.0, initialPunchEnd - kMin);
        applyPunchRangeBeats(start, std::max(start + kMin, initialPunchEnd), std::nullopt);
        return;
    }

    if (hit == PunchHit::rightEdge) {
        const double start = std::max(0.0, initialPunchStart);
        const double end = std::max(start + kMin, dragCurrentBeat);
        applyPunchRangeBeats(start, end, std::nullopt);
    }
}

bool ArrangeTimelineComponent::dragPunchLocatorsForTest(PunchHit hit,
                                                        double fromBeat,
                                                        double toBeat)
{
    if (edit == nullptr || hit == PunchHit::none)
        return false;

    beginPunchDrag(hit, fromBeat);
    dragCurrentBeat = std::max(0.0, toBeat);
    finishPunchDrag();
    return true;
}

juce::Rectangle<int> ArrangeTimelineComponent::getChordLaneBounds() const noexcept
{
    const int scrollY = px(static_cast<float>(verticalScrollPx));
    for (const auto& row : displayRows) {
        if (row.kind != RowKind::chordLane)
            continue;
        return { timelineBounds.getX(), timelineBounds.getY() + row.yTop - scrollY,
                 timelineBounds.getWidth(), row.height };
    }
    return {};
}

juce::Rectangle<int> ArrangeTimelineComponent::getTrackLaneBounds(int audioTrackIndex) const noexcept
{
    const int scrollY = px(static_cast<float>(verticalScrollPx));
    for (const auto& row : displayRows) {
        if ((row.kind != RowKind::audioTrack && row.kind != RowKind::midiConductor)
            || row.audioTrackIndex != audioTrackIndex)
            continue;
        return { timelineBounds.getX(), timelineBounds.getY() + row.yTop - scrollY,
                 timelineBounds.getWidth(), row.height };
    }
    return {};
}

juce::Rectangle<int> ArrangeTimelineComponent::getClipBoundsInCanvas(const te::Clip& clip,
                                                                    int audioTrackIndex) const
{
    const auto lane = getTrackLaneBounds(audioTrackIndex);
    if (lane.isEmpty())
        return {};

    return getClipRect(clip, lane);
}

juce::Rectangle<int> ArrangeTimelineComponent::getEmptyCanvasBounds() const noexcept
{
    const int scrollY = px(static_cast<float>(verticalScrollPx));
    int rowsBottom = timelineBounds.getY();
    for (const auto& row : displayRows)
        rowsBottom = std::max(rowsBottom, timelineBounds.getY() + row.yTop - scrollY + row.height);

    if (rowsBottom >= timelineBounds.getBottom())
        return {};
    return { timelineBounds.getX(), rowsBottom, timelineBounds.getWidth(),
             timelineBounds.getBottom() - rowsBottom };
}

bool ArrangeTimelineComponent::isStackCollapsed(const te::Track& track) const
{
    return static_cast<bool>(track.state.getProperty(kStackCollapsedProp, false));
}

void ArrangeTimelineComponent::setStackCollapsed(te::Track& track, bool collapsed)
{
    track.state.setProperty(kStackCollapsedProp, collapsed, nullptr);
}

void ArrangeTimelineComponent::rebuildRows()
{
    displayRows.clear();
    if (edit == nullptr)
        return;

    const auto audioTracks = te::getAudioTracks(*edit);
    std::unordered_map<std::uint64_t, int> audioIndexMap;
    for (int i = 0; i < audioTracks.size(); ++i) {
        if (auto* at = audioTracks.getUnchecked(i))
            audioIndexMap[at->itemID.getRawID()] = i;
    }

    int cursorY = 0;
    const bool globalTracks = MarkerController::areGlobalTracksVisible(*edit);

    // Logic-style global lanes above the audio tracks; all of them hidden until G shows them.
    if (globalTracks) {
        {
            DisplayRow row;
            row.kind = RowKind::arrangementLane;
            if (auto* markerTrack = edit->getMarkerTrack())
                row.trackId = markerTrack->itemID;
            row.yTop = cursorY;
            row.height = px(kArrangementLaneH);
            if (MarkerController::isLaneVisible(*edit) && ! MarkerController::getFlags(*edit).empty())
                row.height += px(kMarkerFlagStripH);
            displayRows.push_back(row);
            cursorY += row.height;
        }

        // Chord lane. Tracktion always creates a chord track, so only show the lane when it carries
        // chords or someone is about to type some; an empty fixed track is just clutter.
        if (auto* chordTrack = edit->getChordTrack();
            chordTrack != nullptr && (chordLaneAsked || !ChordController::getChords(*edit).empty())) {
            DisplayRow row;
            row.kind = RowKind::chordLane;
            row.trackId = chordTrack->itemID;
            row.yTop = cursorY;
            row.height = px(kChordLaneH);
            displayRows.push_back(row);
            cursorY += row.height;
        }
    }

    std::function<void(te::Track&, int)> appendTrack = [&](te::Track& track, int depth) {
        if (te::TrackList::isFixedTrack(track.state) || track.isHidden())
            return;

        if (controller != nullptr && controller->isTrackHidden(track)
            && ! controller->areHiddenTracksShown())
            return;

        if (auto* folder = dynamic_cast<te::FolderTrack*>(&track)) {
            DisplayRow row;
            row.kind = RowKind::folderStack;
            row.trackId = folder->itemID;
            row.depth = depth;
            row.yTop = cursorY;
            row.height = px(kFolderTrackH);
            displayRows.push_back(row);
            cursorY += row.height;

            const bool collapsed = isStackCollapsed(*folder);
            if (!collapsed) {
                auto* conductor = TrackStacks::findConductor(*folder);

                if (conductor != nullptr)
                    appendTrack(*conductor, depth + 1);

                for (auto* sub : folder->getAllSubTracks(false)) {
                    if (sub != nullptr && sub != conductor)
                        appendTrack(*sub, depth + 1);
                }
            }
            return;
        }

        if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(&track)) {
            DisplayRow row;
            row.kind = TrackStacks::isConductorTrack(audioTrack) ? RowKind::midiConductor
                                                                 : RowKind::audioTrack;
            row.trackId = audioTrack->itemID;
            if (auto it = audioIndexMap.find(audioTrack->itemID.getRawID()); it != audioIndexMap.end())
                row.audioTrackIndex = it->second;
            row.depth = depth;
            row.yTop = cursorY;
            row.height = row.kind == RowKind::midiConductor ? px(kTakeLaneH) : trackRowHeight;
            displayRows.push_back(row);
            cursorY += row.height;

            if (row.kind == RowKind::audioTrack && controller != nullptr && controller->hasTakeFolders(*audioTrack)) {
                for (const auto& folder : controller->getTakeFolders(*audioTrack)) {
                    if (!folder.expanded)
                        continue;
                    const int takeCount = static_cast<int>(folder.takes.size());
                    for (int tIdx = 0; tIdx < takeCount; ++tIdx) {
                        DisplayRow takeRow;
                        takeRow.kind = RowKind::takeLane;
                        takeRow.trackId = audioTrack->itemID;
                        takeRow.takeFolderId = folder.id;
                        takeRow.audioTrackIndex = row.audioTrackIndex;
                        takeRow.takeIndex = tIdx;
                        takeRow.depth = depth + 1;
                        takeRow.yTop = cursorY;
                        takeRow.height = px(kTakeLaneH);
                        displayRows.push_back(takeRow);
                        cursorY += takeRow.height;
                    }
                }
            }
        }
    };

    for (auto* topTrack : te::getTopLevelTracks(*edit)) {
        if (topTrack != nullptr)
            appendTrack(*topTrack, 0);
    }
}

void ArrangeTimelineComponent::rebuildHeaderWidgets()
{
    auto& perf = perf_ui::arrangeCounters();
    if (perf.enabled)
        ++perf.headerRebuilds;

    if (edit == nullptr) {
        headerWidgets.clear();
        return;
    }

    const double unityPos = static_cast<double>(te::decibelsToVolumeFaderPosition(0.0f));

    // Diff by track id: keep the widget a track already has, create only for a new track
    // and delete only for a track that went away (plan 22 item E-08).
    std::unordered_map<std::uint64_t, HeaderWidgets*> reusable;
    for (auto* existing : headerWidgets) {
        if (existing != nullptr)
            reusable[existing->trackId.getRawID()] = existing;
    }

    juce::Array<HeaderWidgets*> nextWidgets;

    for (const auto& row : displayRows) {
        if (row.kind == RowKind::takeLane || row.kind == RowKind::arrangementLane
            || row.kind == RowKind::chordLane)
            continue;

        auto* track = te::findTrackForID(*edit, row.trackId);
        if (track == nullptr)
            continue;

        const bool isFolder = (row.kind == RowKind::folderStack);
        HeaderWidgets* w = nullptr;

        if (const auto it = reusable.find(row.trackId.getRawID());
            it != reusable.end() && it->second->isFolder == isFolder) {
            w = it->second;
            reusable.erase(it);
        }

        const bool created = (w == nullptr);

        if (created) {
            w = new HeaderWidgets();
            if (perf.enabled)
                ++perf.headerWidgetsCreated;
            w->trackId = row.trackId;
            w->isFolder = isFolder;
            w->discloseBtn = std::make_unique<DisclosureButton>(*this);

            const te::EditItemID tid = row.trackId;

        auto setupToggle = [this](juce::TextButton& btn, const juce::String& tip) {
            btn.setClickingTogglesState(true);
            btn.setTooltip(tip);
            btn.setWantsKeyboardFocus(true);
            headerHost.addAndMakeVisible(btn);
        };

        setupToggle(w->muteBtn, withShortcutHint("Mute Track", "kantus.track.toggleMute"));
        setupToggle(w->soloBtn, withShortcutHint("Solo Track", "kantus.track.toggleSolo"));

        w->muteBtn.onClick = [this, tid, w] {
            if (edit == nullptr || controller == nullptr)
                return;
            if (auto* tr = te::findTrackForID(*edit, tid))
                controller->setTrackMuted(*tr, w->muteBtn.getToggleState());
            syncHeaderControlStates(true);
            notifyTrackValueChanged();
        };

        w->soloBtn.onClick = [this, tid, w] {
            if (edit == nullptr || controller == nullptr)
                return;
            if (auto* tr = te::findTrackForID(*edit, tid))
                controller->setTrackSoloed(*tr, w->soloBtn.getToggleState());
            syncHeaderControlStates(true);
            notifyTrackValueChanged();
        };

        headerHost.addChildComponent(*w->discloseBtn);

        if (w->isFolder) {
            w->discloseBtn->setVisible(true);
            w->discloseBtn->setTooltip("Open or close this group");
            w->discloseBtn->onClick = [this, tid] {
                if (edit != nullptr) {
                    if (auto* stack = te::findTrackForID(*edit, tid))
                        setStackCollapsed(*stack, !isStackCollapsed(*stack));
                }
                refreshFromEdit();
            };

            w->volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
            w->volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            w->volumeSlider.setRange(0.0, 1.0, 0.005);
            w->volumeSlider.setScrollWheelEnabled(false);
            w->volumeSlider.setDoubleClickReturnValue(true, unityPos);
            w->volumeSlider.setWantsKeyboardFocus(true);
            w->volumeSlider.setTooltip("Volume of the group (double-click for 0.0 dB)");
            w->volumeSlider.onDragStart = [this] {
                if (edit != nullptr)
                    undo::beginTransaction(*edit, "Adjust Volume");
            };
            w->volumeSlider.onValueChange = [this, tid, w] {
                if (edit == nullptr)
                    return;
                const float posVal = static_cast<float>(w->volumeSlider.getValue());
                w->volumeSlider.setTooltip("Volume: " + formatVolumeDb(posVal) + " (double-click for 0.0 dB)");
                if (auto* tr = te::findTrackForID(*edit, tid))
                    setTrackVolumeSliderPos(*tr, posVal);
                w->cachedVolumePos = posVal;
                notifyTrackValueChanged();
                repaint();
            };
            headerHost.addAndMakeVisible(w->volumeSlider);
        } else {
            auto* audioTrack = dynamic_cast<te::AudioTrack*>(track);
            const bool isBus = audioTrack != nullptr && ProjectController::isAuxBusTrack(*audioTrack);

            setupToggle(w->recordBtn,
                        isBus ? "A bus gets its sound from other tracks, so it cannot record" : "Ready to record");
            setupToggle(w->monitorBtn,
                        isBus ? "A bus gets its sound from other tracks, so it has no input" : "Hear the input");
            w->recordBtn.setEnabled(!isBus);
            w->monitorBtn.setEnabled(!isBus);

            w->recordBtn.onClick = [this, tid, w] {
                if (edit == nullptr)
                    return;
                if (auto* at = te::findAudioTrackForID(*edit, tid)) {
                    setTrackArmed(*at, w->recordBtn.getToggleState());
                    const int trackIdx = te::getAudioTracks(*edit).indexOf(at);
                    if (trackIdx >= 0 && selectedTrackIndex != trackIdx) {
                        selectedTrackIndex = trackIdx;
                        if (onTrackSelected)
                            onTrackSelected(trackIdx);
                    }
                }
                syncHeaderControlStates(true);
                notifyTrackValueChanged();
            };

            w->monitorBtn.onClick = [this, tid, w] {
                if (edit == nullptr)
                    return;
                if (auto* at = te::findAudioTrackForID(*edit, tid)) {
                    setTrackMonitoring(*at, w->monitorBtn.getToggleState());
                    const int trackIdx = te::getAudioTracks(*edit).indexOf(at);
                    if (trackIdx >= 0 && selectedTrackIndex != trackIdx) {
                        selectedTrackIndex = trackIdx;
                        if (onTrackSelected)
                            onTrackSelected(trackIdx);
                    }
                }
                syncHeaderControlStates(true);
                notifyTrackValueChanged();
            };

            w->volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
            w->volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            w->volumeSlider.setRange(0.0, 1.0, 0.005);
            w->volumeSlider.setScrollWheelEnabled(false);
            w->volumeSlider.setDoubleClickReturnValue(true, unityPos);
            w->volumeSlider.setWantsKeyboardFocus(true);
            w->volumeSlider.setTooltip("Volume (double-click for 0.0 dB)");
            w->volumeSlider.onDragStart = [this, tid, w] {
                if (edit == nullptr)
                    return;
                auto* at = te::findAudioTrackForID(*edit, tid);
                auto* vol = at != nullptr ? at->getVolumePlugin() : nullptr;
                if (vol == nullptr || ! w->automationDrag.begin(*at, vol->volParam.get()))
                    undo::beginTransaction(*edit, "Adjust Volume");
            };
            w->volumeSlider.onDragEnd = [w] { w->automationDrag.end(); };
            w->volumeSlider.onValueChange = [this, tid, w] {
                if (edit == nullptr)
                    return;
                const float posVal = static_cast<float>(w->volumeSlider.getValue());
                w->volumeSlider.setTooltip("Volume: " + formatVolumeDb(posVal) + " (double-click for 0.0 dB)");
                if (auto* at = te::findAudioTrackForID(*edit, tid)) {
                    if (auto* vol = at->getVolumePlugin())
                        vol->setSliderPos(posVal);
                }
                w->automationDrag.moved();
                w->cachedVolumePos = posVal;
                notifyTrackValueChanged();
                repaint();
            };
            headerHost.addAndMakeVisible(w->volumeSlider);

            w->discloseBtn->setTooltip("Show or hide the takes");
            w->discloseBtn->onClick = [this, tid] {
                if (edit == nullptr || controller == nullptr)
                    return;
                if (auto* at = te::findAudioTrackForID(*edit, tid)) {
                    const juce::String folderId = resolveTargetFolderIdForTrack(*at);
                    if (folderId.isEmpty())
                        return;
                    selectedTakeFolderTrackId = tid;
                    selectedTakeFolderId = folderId;
                    selectedTakeIndex = -1;
                    const bool expanded = controller->isTakeFolderExpanded(*at, folderId);
                    const int tIdx = te::getAudioTracks(*edit).indexOf(at);
                    if (onTakeFolderExpandRequested && tIdx >= 0) {
                        onTakeFolderExpandRequested(tIdx, folderId, !expanded);
                    } else {
                        controller->setTakeFolderExpanded(*at, folderId, !expanded);
                        refreshFromEdit();
                    }
                }
            };

        }
        }

        nextWidgets.add(w);
    }

    for (auto& entry : reusable)
        delete entry.second;

    headerWidgets.clearQuick(false);
    for (auto* w2 : nextWidgets)
        headerWidgets.add(w2);

    for (auto* w2 : headerWidgets)
        updateHeaderWidgetFromTrack(*w2);

    applyThemeColours();
}

void ArrangeTimelineComponent::layoutHeaderWidgets()
{
    if (edit == nullptr)
        return;

    const int gap2 = px(kSpace2);
    const int gap4 = px(kSpace4);
    const int gap8 = px(kSpace8);
    const int ctrlSm = px(kControlSm);
    const int hostW = headerHost.getWidth();
    const int scrollY = px(static_cast<float>(verticalScrollPx));

    int widgetIdx = 0;
    for (const auto& row : displayRows) {
        if (row.kind == RowKind::takeLane || row.kind == RowKind::arrangementLane
            || row.kind == RowKind::chordLane)
            continue;
        if (widgetIdx >= headerWidgets.size())
            break;

        auto* w = headerWidgets.getUnchecked(widgetIdx++);
        const int yLocal = row.yTop - scrollY;
        const int indent = row.depth * gap8;
        auto rowRect = juce::Rectangle<int>(indent, yLocal, std::max(0, hostW - indent), row.height);
        auto* rowAudioTrack = te::findAudioTrackForID(*edit, row.trackId);
        const bool rowIsKomitesPlayer = rowAudioTrack != nullptr
                                        && komites::KomitesController::isPlayerTrack(*rowAudioTrack);

        // Row 1: name line, with R I M S right-aligned. Row 2: the volume fader with its
        // built-in meter. A row shorter than the two-row height keeps only row 1.
        const bool twoRows = row.height >= px(kTrackHeaderRowsH);
        auto inner = rowRect.withTrimmedLeft(gap4).reduced(gap8, gap4);
        auto topLine = inner.removeFromTop(ctrlSm);

        // The automation pills sit on the fader row when there is one; on a one-row header
        // they share the name line.
        const int automationBandW = automationVisible && row.kind != RowKind::folderStack
                                        ? getAutomationModePillWidth() + gap4 + getAutomationScopePillWidth() + gap4
                                        : 0;
        if (!twoRows && automationBandW > 0)
            topLine.removeFromRight(automationBandW);

        bool hasTakes = false;
        if (row.kind == RowKind::folderStack) {
            w->discloseBtn->setBounds(topLine.removeFromLeft(ctrlSm));
            topLine.removeFromLeft(gap4);
            w->soloBtn.setBounds(topLine.removeFromRight(ctrlSm));
            topLine.removeFromRight(gap4);
            w->muteBtn.setBounds(topLine.removeFromRight(ctrlSm));
        } else {
            auto* audioTrack = te::findAudioTrackForID(*edit, row.trackId);
            hasTakes = (audioTrack != nullptr && controller != nullptr && controller->hasTakeFolders(*audioTrack));

            w->soloBtn.setBounds(topLine.removeFromRight(ctrlSm));
            topLine.removeFromRight(gap4);
            w->muteBtn.setBounds(topLine.removeFromRight(ctrlSm));
            topLine.removeFromRight(gap4);
            if (w->liveSwitch == nullptr) {
                w->monitorBtn.setBounds(topLine.removeFromRight(ctrlSm));
                topLine.removeFromRight(gap4);
            }
            w->recordBtn.setBounds(topLine.removeFromRight(ctrlSm));

            w->discloseBtn->setVisible(hasTakes);
            if (!twoRows)
                layoutTakeControls(*w, topLine, hasTakes);
        }

        if (twoRows) {
            inner.removeFromTop(gap2);
            auto faderLine = inner.removeFromTop(ctrlSm);
            if (automationBandW > 0)
                faderLine.removeFromRight(automationBandW);
            if (row.kind != RowKind::folderStack)
                layoutTakeControls(*w, faderLine, hasTakes);
            // A Komites player's second line carries its roles and style, so the fader
            // gives that line up; every other audio track keeps it.
            if (rowIsKomitesPlayer)
                w->volumeSlider.setBounds({});
            else
                w->volumeSlider.setBounds(faderLine);
        } else {
            w->volumeSlider.setBounds({});
        }

        // A row that scrolls past the host edge keeps only the controls the host can show.
        // Leaving them laid out would push them outside their parent, where they are clipped
        // anyway; hiding them keeps every visible control fully inside.
        auto fitToHost = [this](juce::Component& control, bool intended) {
            const auto b = control.getBounds();
            const bool inside = ! b.isEmpty()
                                && b.getX() >= 0 && b.getY() >= 0
                                && b.getRight() <= headerHost.getWidth()
                                && b.getBottom() <= headerHost.getHeight();
            control.setVisible(intended && inside);
        };

        const bool folder = (row.kind == RowKind::folderStack);
        fitToHost(w->muteBtn, true);
        fitToHost(w->soloBtn, true);
        fitToHost(w->volumeSlider, twoRows);
        if (folder) {
            fitToHost(*w->discloseBtn, true);
        } else {
            fitToHost(w->recordBtn, true);
            fitToHost(w->monitorBtn, w->liveSwitch == nullptr);
            fitToHost(*w->discloseBtn, hasTakes);
            if (w->liveSwitch != nullptr)
                fitToHost(*w->liveSwitch, true);
        }
    }
}

/** The right end of a header line: Live or Takes on a Magenta track, then the arrow that shows the
    takes. A Magenta track keeps the arrow's place free, so the switches stand in one column. */
int ArrangeTimelineComponent::takeControlsWidth(const te::AudioTrack& track, bool hasTakes) const
{
    const int arrow = px(kSpace4) + px(kControlSm);
    return komites::KomitesController::isPlayerTrack(track) ? arrow + px(kSpace4) + liveSwitchWidth : hasTakes ? arrow : 0;
}

void ArrangeTimelineComponent::layoutTakeControls(HeaderWidgets& w, juce::Rectangle<int>& line, bool hasTakes)
{
    if (! hasTakes && w.liveSwitch == nullptr)
        return;

    line.removeFromRight(px(kSpace4));
    w.discloseBtn->setBounds(line.removeFromRight(px(kControlSm)));

    if (w.liveSwitch != nullptr) {
        line.removeFromRight(px(kSpace4));
        w.liveSwitch->setBounds(line.removeFromRight(liveSwitchWidth));
    }
}

void ArrangeTimelineComponent::syncHeaderControlState(HeaderWidgets& widget, bool force)
{
    if (edit == nullptr)
        return;

    syncHeaderControlState(widget, te::findTrackForID(*edit, widget.trackId), force);
}

void ArrangeTimelineComponent::syncHeaderControlState(HeaderWidgets& widget, te::Track* track, bool force)
{
    auto& w = widget;
    if (track == nullptr)
        return;
        const bool firstSync = force || !w.syncedOnce;

        const bool muted = controller != nullptr ? controller->isTrackMuted(*track)
                                                 : track->isMuted(false);
        if (firstSync || muted != w.cachedMuted) {
            w.muteBtn.setToggleState(muted, juce::dontSendNotification);
            w.cachedMuted = muted;
        }

        const bool solo = controller != nullptr ? controller->isTrackSoloed(*track)
                                                : track->isSolo(false);
        if (firstSync || solo != w.cachedSolo) {
            w.soloBtn.setToggleState(solo, juce::dontSendNotification);
            w.cachedSolo = solo;
        }

        if (!w.volumeSlider.isMouseButtonDown()) {
            auto* folderTrack = dynamic_cast<te::FolderTrack*>(track);
            const bool hasGainControl = getTrackVolumePlugin(*track) != nullptr
                                        || (folderTrack != nullptr && folderTrack->getVCAPlugin() != nullptr);
            if (hasGainControl) {
                const float posVal = getTrackVolumeSliderPos(*track);
                if (firstSync || std::abs(posVal - w.cachedVolumePos) > 0.001f) {
                    w.volumeSlider.setValue(static_cast<double>(posVal), juce::dontSendNotification);
                    w.volumeSlider.setTooltip("Volume: " + formatVolumeDb(posVal) + " (double-click for 0.0 dB)");
                    w.cachedVolumePos = posVal;
                }
            }
        }

        if (w.isFolder) {
            const bool expanded = !isStackCollapsed(*track);
            if (firstSync || expanded != w.cachedExpanded) {
                w.discloseBtn->setExpanded(expanded);
                w.cachedExpanded = expanded;
            }
        } else if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(track)) {
            const bool armed = isTrackArmed(*audioTrack);
            if (firstSync || armed != w.cachedArmed) {
                w.recordBtn.setToggleState(armed, juce::dontSendNotification);
                w.cachedArmed = armed;
            }

            const bool monitoring = isTrackMonitoring(*audioTrack);
            if (firstSync || monitoring != w.cachedMonitoring) {
                w.monitorBtn.setToggleState(monitoring, juce::dontSendNotification);
                w.cachedMonitoring = monitoring;
                if (w.liveSwitch != nullptr)
                    w.liveSwitch->show(monitoring);
            }

            if (w.liveSwitch != nullptr) {
                const bool frozen = FreezeController::isFrozen(*audioTrack);
                if (firstSync || frozen != w.cachedFrozen) {
                    w.liveSwitch->setBlocked(frozen ? "Frozen. Unfreeze it to play live" : "");
                    w.cachedFrozen = frozen;
                }
            }

            const bool hasTakes = controller != nullptr && controller->hasTakeFolders(*audioTrack);
            const juce::String targetId = hasTakes ? resolveTargetFolderIdForTrack(*audioTrack) : juce::String{};
            const bool expanded = hasTakes && targetId.isNotEmpty()
                                  && controller->isTakeFolderExpanded(*audioTrack, targetId);
            if (firstSync || hasTakes != w.cachedHasTakes || expanded != w.cachedExpanded) {
                if (hasTakes) {
                    w.discloseBtn->setExpanded(expanded);
                }
                w.cachedHasTakes = hasTakes;
                w.cachedExpanded = expanded;
            }
        }

        w.syncedOnce = true;
}

void ArrangeTimelineComponent::syncHeaderControlStates(bool force)
{
    if (edit == nullptr)
        return;

    const auto allTracks = te::getAllTracks(*edit);
    std::unordered_map<te::EditItemID, te::Track*> tracksById;
    tracksById.reserve(static_cast<std::size_t>(allTracks.size()));
    for (auto* track : allTracks) {
        if (track != nullptr)
            tracksById.emplace(track->itemID, track);
    }

    for (auto* w : headerWidgets) {
        if (w == nullptr)
            continue;
        auto it = tracksById.find(w->trackId);
        if (it != tracksById.end())
            syncHeaderControlState(*w, it->second, force);
    }
}

void ArrangeTimelineComponent::updateHeaderWidgetFromTrack(HeaderWidgets& w)
{
    // Reset every displayed field, then write all of them from the track, so a reused
    // widget can never keep a stale toggle, value or visibility (plan 22 item E-08).
    w.syncedOnce = false;
    w.cachedMuted = false;
    w.cachedSolo = false;
    w.cachedArmed = false;
    w.cachedMonitoring = false;
    w.cachedFrozen = false;
    w.cachedExpanded = false;
    w.cachedHasTakes = false;
    w.cachedVolumePos = -1.0f;

    // A track becomes a Magenta player after its header exists.
    if (auto* audioTrack = edit != nullptr ? te::findAudioTrackForID(*edit, w.trackId) : nullptr;
        audioTrack != nullptr && ! w.isFolder
        && komites::KomitesController::isPlayerTrack(*audioTrack) != (w.liveSwitch != nullptr)) {
        w.liveSwitch.reset();

        if (komites::KomitesController::isPlayerTrack(*audioTrack)) {
            w.liveSwitch = std::make_unique<LiveSwitch>(laf);
            w.liveSwitch->onChange = [this, button = &w.monitorBtn](bool live) {
                button->setToggleState(live, juce::dontSendNotification);
                button->onClick();
            };
            liveSwitchWidth = w.liveSwitch->getPreferredWidth();
            headerHost.addAndMakeVisible(*w.liveSwitch);
        }
    }

    syncHeaderControlState(w, true);

    if (w.isFolder) {
        w.discloseBtn->setTooltip("Open or close this group");
    } else {
        w.discloseBtn->setTooltip("Show or hide the takes");

        // A track can become an aux bus after its header exists (an AuxReturn plugin is the
        // marker), so the record and input state follows the track on every rebuild
        // (plan 22 item 2H-B08).
        bool isBus = false;
        if (edit != nullptr) {
            if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(te::findTrackForID(*edit, w.trackId)))
                isBus = ProjectController::isAuxBusTrack(*audioTrack);
        }

        w.recordBtn.setEnabled(! isBus);
        w.monitorBtn.setEnabled(! isBus);
        w.recordBtn.setTooltip(isBus ? "A bus gets its sound from other tracks, so it cannot record"
                                     : "Ready to record");
        w.monitorBtn.setTooltip(isBus ? "A bus gets its sound from other tracks, so it has no input"
                                      : "Hear the input");
    }
}

void ArrangeTimelineComponent::rebuildTrackMeterBindings()
{
    if (edit == nullptr) {
        detachAllTrackMeters();
        return;
    }

    const auto audioTracks = te::getAudioTracks(*edit);
    bool unchanged = true;
    std::size_t expectedCount = 0;
    for (auto* at : audioTracks) {
        if (at == nullptr)
            continue;
        auto* meterPlugin = at->getLevelMeterPlugin();
        te::LevelMeasurer* targetMeasurer = meterPlugin != nullptr ? &meterPlugin->measurer : nullptr;
        if (expectedCount >= meterBindings.size()
            || meterBindings[expectedCount].trackId != at->itemID
            || meterBindings[expectedCount].measurer.get() != targetMeasurer) {
            unchanged = false;
            break;
        }
        ++expectedCount;
    }
    if (unchanged && expectedCount == meterBindings.size())
        return;

    struct SavedMeterState {
        float peakL = 0.0f;
        float peakR = 0.0f;
        float inputPeak = 0.0f;
    };
    std::unordered_map<std::uint64_t, SavedMeterState> prevPeaks;
    for (const auto& b : meterBindings)
        prevPeaks[b.trackId.getRawID()] = { b.peakL, b.peakR, b.inputPeak };

    detachAllTrackMeters();
    meterBindings.reserve(static_cast<std::size_t>(audioTracks.size()));

    for (auto* at : audioTracks) {
        if (at == nullptr)
            continue;
        TrackMeterBinding binding;
        binding.trackId = at->itemID;
        binding.client = std::make_unique<te::LevelMeasurer::Client>();

        if (auto it = prevPeaks.find(at->itemID.getRawID()); it != prevPeaks.end()) {
            binding.peakL = it->second.peakL;
            binding.peakR = it->second.peakR;
            binding.inputPeak = it->second.inputPeak;
        }

        if (auto* meterPlugin = at->getLevelMeterPlugin()) {
            binding.measurer = &meterPlugin->measurer;
            if (binding.measurer != nullptr) {
                binding.client->reset();
                binding.measurer->addClient(*binding.client);
            }
        }

        meterBindings.push_back(std::move(binding));
    }
}

void ArrangeTimelineComponent::detachAllTrackMeters()
{
    for (auto& b : meterBindings) {
        if (b.measurer != nullptr && b.client != nullptr)
            b.measurer->removeClient(*b.client);
        if (b.client != nullptr)
            b.client->reset();
        b.measurer = nullptr;
    }
    meterBindings.clear();
}

void ArrangeTimelineComponent::updateScrollBars()
{
    const double totalBeats = getTotalTimelineBeats();
    const double visibleBeats = std::max(1.0, static_cast<double>(timelineBounds.getWidth()) / std::max(1.0, pixelsPerBeat));
    const double maxScrollBeat = std::max(0.0, totalBeats - visibleBeats);
    scrollBeats = std::clamp(scrollBeats, 0.0, maxScrollBeat);

    hScrollBar.setRangeLimits(0.0, totalBeats, juce::dontSendNotification);
    hScrollBar.setCurrentRange(scrollBeats, visibleBeats, juce::dontSendNotification);

    const double totalH = static_cast<double>(std::max(1, getTotalContentHeight()));
    const double visibleH = static_cast<double>(std::max(1, timelineBounds.getHeight()));
    const double maxScrollY = std::max(0.0, totalH - visibleH);
    verticalScrollPx = std::clamp(verticalScrollPx, 0.0, maxScrollY);

    vScrollBar.setRangeLimits(0.0, std::max(totalH, visibleH), juce::dontSendNotification);
    vScrollBar.setCurrentRange(verticalScrollPx, visibleH, juce::dontSendNotification);
    layoutChordField();
}

void ArrangeTimelineComponent::lookAndFeelChanged()
{
    // Fonts and gradient colours are cached in the Komites facts; a new look invalidates them.
    ++komitesStyleGeneration;
    liveRecordHeaderPathValid = false;
    applyThemeColours();
    repaint();
}

void ArrangeTimelineComponent::applyThemeColours()
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    // Its text says whether it is on.
    catchBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.surface_raised));
    catchBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.text_primary));

    for (auto* w : headerWidgets) {
        if (w == nullptr)
            continue;

        w->muteBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.mute));
        w->muteBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));
        w->soloBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.solo));
        w->soloBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));
        w->recordBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.record));
        w->recordBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));
        w->monitorBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.monitor));
        w->monitorBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));
    }

    if (mapValueEditor != nullptr) {
        mapValueEditor->setColour(juce::TextEditor::backgroundColourId,
                                  NormaLookAndFeel::colour(t.surface_raised));
        mapValueEditor->setColour(juce::TextEditor::textColourId,
                                  NormaLookAndFeel::colour(t.text_primary));
        mapValueEditor->setColour(juce::TextEditor::outlineColourId,
                                  NormaLookAndFeel::colour(t.line_edge));
        mapValueEditor->setColour(juce::TextEditor::focusedOutlineColourId,
                                  NormaLookAndFeel::colour(t.accent_fill));
    }
}

void ArrangeTimelineComponent::updateCatchButtonTooltip()
{
    catchBtn.setButtonText(catchPlayhead ? "Follow playhead: on" : "Follow playhead: off");
    catchBtn.setTooltip(catchPlayhead ? "The view follows the playhead."
                                      : "The view stays where you scroll. Click to follow the playhead.");
}

void ArrangeTimelineComponent::updateSnapButtonLabel()
{
    const juce::String prefix = snapLabelCompact ? juce::String() : juce::String("Snap: ");

    switch (snapDivision) {
        case SnapDivision::smart: snapBtn.setButtonText(prefix + "Smart"); break;
        case SnapDivision::bar: snapBtn.setButtonText(prefix + "Bar"); break;
        case SnapDivision::beat: snapBtn.setButtonText(prefix + "Beat"); break;
        case SnapDivision::eighth: snapBtn.setButtonText(prefix + "1/8"); break;
        case SnapDivision::sixteenth: snapBtn.setButtonText(prefix + "1/16"); break;
        case SnapDivision::thirtySecond: snapBtn.setButtonText(prefix + "1/32"); break;
        case SnapDivision::eighthTriplet: snapBtn.setButtonText(prefix + "1/8T"); break;
        case SnapDivision::sixteenthTriplet: snapBtn.setButtonText(prefix + "1/16T"); break;
        case SnapDivision::ticks: snapBtn.setButtonText(prefix + "Ticks"); break;
        case SnapDivision::off: snapBtn.setButtonText(prefix + "Off"); break;
    }
}

//==============================================================================
// Menus & Clip Insertion
//==============================================================================
void ArrangeTimelineComponent::insertBlankMidiRegionOnTrack(te::AudioTrack& track, double startBeat)
{
    if (edit == nullptr)
        return;

    const double clampedBeat = std::max(0.0, startBeat);
    const int startBar = tempoGrid::barNumberForBeat(edit->tempoSequence, clampedBeat);
    double regionBeats = tempoGrid::beatForBarNumber(edit->tempoSequence, startBar + 4) - clampedBeat;
    // A new region ends where the next one starts.
    for (auto* other : track.getClips())
        if (other != nullptr && other->getStartBeat().inBeats() > clampedBeat + kBeatEpsilon)
            regionBeats = std::min(regionBeats, other->getStartBeat().inBeats() - clampedBeat);
    const auto startTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(clampedBeat));
    const auto endTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(clampedBeat + regionBeats));
    edit->getUndoManager().beginNewTransaction("Insert MIDI Region");
    if (auto clip = track.insertMIDIClip("MIDI Region", { startTime, endTime }, nullptr))
        setSingleClipSelection(clip->itemID);
    refreshFromEdit();
    if (onEditChanged)
        onEditChanged();
}

void ArrangeTimelineComponent::launchImportAudioChooser(te::EditItemID targetTrackId, double insertBeat)
{
    activeFileChooser = std::make_unique<juce::FileChooser>(
        "Import audio",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        "*.wav;*.aiff;*.aif;*.flac;*.ogg;*.mp3");
    const int chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    activeFileChooser->launchAsync(chooserFlags, [safeThis, targetTrackId, insertBeat](const juce::FileChooser& chooser) {
        if (safeThis == nullptr || safeThis->edit == nullptr)
            return;
        const juce::File file = chooser.getResult();
        if (!file.existsAsFile())
            return;

        te::AudioTrack* track = targetTrackId.isValid()
                                    ? te::findAudioTrackForID(*safeThis->edit, targetTrackId)
                                    : nullptr;
        if (track == nullptr) {
            const auto audioTracks = te::getAudioTracks(*safeThis->edit);
            if (safeThis->selectedTrackIndex >= 0 && safeThis->selectedTrackIndex < audioTracks.size())
                track = audioTracks.getUnchecked(safeThis->selectedTrackIndex);
        }
        if (track == nullptr)
            return;

        const double lenSec = te::AudioFile(safeThis->edit->engine, file).getLength();
        const auto startPos = safeThis->edit->tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, insertBeat)));
        const auto duration = te::TimeDuration::fromSeconds(lenSec > 0.0 ? lenSec : 4.0);
        safeThis->edit->getUndoManager().beginNewTransaction("Import Audio Region");
        if (auto clip = track->insertWaveClip(file.getFileNameWithoutExtension(),
                                              file,
                                              te::ClipPosition{ { startPos, startPos + duration }, {} },
                                              false)) {
            safeThis->setSingleClipSelection(clip->itemID);
        }
        safeThis->refreshFromEdit();
        if (safeThis->onEditChanged)
            safeThis->onEditChanged();
    });
}

void ArrangeTimelineComponent::showAddTrackMenu()
{
    if (edit == nullptr || controller == nullptr)
        return;

    juce::PopupMenu menu;
    menu.addItem(1, "New Audio Track");
    menu.addItem(2, "New Instrument Track");
    const bool auxBusesFull = ChannelStripComponent::countAuxBusesInUse(*edit) >= ChannelStripComponent::kMaxAuxBusCount;
    menu.addItem(3, auxBusesFull ? "New Bus (all 32 are in use)" : "New Bus", !auxBusesFull);
    menu.addSeparator();
    menu.addItem(4, "Group with One Fader");
    menu.addItem(5, "Group in a Folder");
    menu.addSeparator();
    menu.addItem(6, "New Empty MIDI Region (4 Bars)");
    menu.addItem(7, "Import Audio to This Track...");

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&addTrackBtn), [safeThis](int result) {
        if (safeThis == nullptr || safeThis->edit == nullptr || safeThis->controller == nullptr || result == 0)
            return;

        auto& self = *safeThis;
        if (result == 1) {
            self.controller->addAudioTrack({});
            self.refreshFromEdit();
            if (self.onEditChanged)
                self.onEditChanged();
        } else if (result == 2) {
            self.controller->addMidiTrack({});
            self.refreshFromEdit();
            if (self.onEditChanged)
                self.onEditChanged();
        } else if (result == 3) {
            if (ChannelStripComponent::countAuxBusesInUse(*self.edit) >= ChannelStripComponent::kMaxAuxBusCount)
                return;
            const int nextBus = self.controller->allocateNextAuxBusNumber();
            self.controller->addAuxBusTrack("Bus " + juce::String(nextBus + 1), nextBus);
            self.refreshFromEdit();
            if (self.onEditChanged)
                self.onEditChanged();
        } else if (result == 4 || result == 5) {
            const auto audioTracks = te::getAudioTracks(*self.edit);
            juce::Array<te::Track*> toStack;
            if (self.selectedTrackIndex >= 0 && self.selectedTrackIndex < audioTracks.size())
                toStack.add(audioTracks.getUnchecked(self.selectedTrackIndex));
            self.controller->createTrackStack(toStack, result == 4, {});
            self.refreshFromEdit();
            if (self.onEditChanged)
                self.onEditChanged();
        } else if (result == 6) {
            const auto audioTracks = te::getAudioTracks(*self.edit);
            if (self.selectedTrackIndex >= 0 && self.selectedTrackIndex < audioTracks.size()) {
                if (auto* track = audioTracks.getUnchecked(self.selectedTrackIndex)) {
                    const double startBeat = self.edit->tempoSequence.toBeats(self.edit->getTransport().getPosition()).inBeats();
                    self.insertBlankMidiRegionOnTrack(*track, startBeat);
                }
            }
        } else if (result == 7) {
            const auto audioTracks = te::getAudioTracks(*self.edit);
            te::EditItemID tid;
            if (self.selectedTrackIndex >= 0 && self.selectedTrackIndex < audioTracks.size()) {
                if (auto* tr = audioTracks.getUnchecked(self.selectedTrackIndex))
                    tid = tr->itemID;
            }
            const double startBeat = self.edit->tempoSequence.toBeats(self.edit->getTransport().getPosition()).inBeats();
            self.launchImportAudioChooser(tid, startBeat);
        }
    });
}

void ArrangeTimelineComponent::showSnapMenu()
{
    static const std::array<SnapDivision, 10> kDivisions {
        SnapDivision::smart, SnapDivision::bar, SnapDivision::beat, SnapDivision::eighth,
        SnapDivision::sixteenth, SnapDivision::thirtySecond, SnapDivision::eighthTriplet,
        SnapDivision::sixteenthTriplet, SnapDivision::ticks, SnapDivision::off
    };
    static const std::array<const char*, 10> kLabels {
        "Smart (follows the zoom)", "Bar", "Beat", "1/8 Note", "1/16 Note",
        "1/32 Note", "1/8 Triplet", "1/16 Triplet", "Ticks", "Off"
    };
    juce::PopupMenu menu;

    for (std::size_t i = 0; i < kDivisions.size(); ++i)
        menu.addItem(static_cast<int>(i) + 1, kLabels[i], true, kDivisions[i] == snapDivision);

    menu.addSeparator();
    menu.addItem(20, "Keep the Distance to the Grid", true, snapRelative);

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&snapBtn), [safeThis](int result) {
        if (safeThis == nullptr || result == 0)
            return;

        if (result == 20) {
            safeThis->setSnapDivision(safeThis->snapDivision, ! safeThis->snapRelative);
            return;
        }

        if (result >= 1 && result <= static_cast<int>(kDivisions.size()))
            safeThis->setSnapDivision(kDivisions[static_cast<std::size_t>(result - 1)],
                                      safeThis->snapRelative);
    });
}

te::WaveAudioClip* ArrangeTimelineComponent::findPrimaryWaveClipOnTrack(const te::AudioTrack& track) const
{
    te::WaveAudioClip* atPlayhead = nullptr;
    te::WaveAudioClip* latestPlayable = nullptr;
    te::WaveAudioClip* latestAny = nullptr;
    const auto playheadPos = edit != nullptr ? edit->getTransport().getPosition() : te::TimePosition{};

    for (auto* clip : track.getClips()) {
        auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
        if (wave == nullptr)
            continue;

        if (isClipSelected(wave->itemID))
            return wave;

        const bool isComp = static_cast<bool>(wave->state.getProperty("kantusTakeCompClip", false));
        const auto pos = wave->getPosition();

        if (!isComp) {
            if (edit != nullptr && playheadPos >= pos.getStart() && playheadPos < pos.getEnd()
                && atPlayhead == nullptr) {
                atPlayhead = wave;
            }
            if (latestPlayable == nullptr || pos.getEnd() > latestPlayable->getPosition().getEnd())
                latestPlayable = wave;
        }

        if (latestAny == nullptr || pos.getEnd() > latestAny->getPosition().getEnd())
            latestAny = wave;
    }

    if (atPlayhead != nullptr)
        return atPlayhead;

    if (controller != nullptr) {
        for (const auto& folder : controller->getTakeFolders(track)) {
            if (folder.activeTakeIndex < 0
                || folder.activeTakeIndex >= static_cast<int>(folder.takes.size())) {
                continue;
            }
            const auto& activeFile = folder.takes[static_cast<std::size_t>(folder.activeTakeIndex)].audioFile;
            if (!activeFile.existsAsFile())
                continue;
            for (auto* clip : track.getClips()) {
                auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
                if (wave != nullptr && wave->getSourceFileReference().getFile() == activeFile)
                    return wave;
            }
        }
    }

    return latestPlayable != nullptr ? latestPlayable : latestAny;
}

void ArrangeTimelineComponent::showTrackContextMenu(te::Track& track, juce::Point<int> screenPos)
{
    if (edit == nullptr || controller == nullptr)
        return;

    const te::EditItemID tid = track.itemID;
    const auto* audioTrack = dynamic_cast<const te::AudioTrack*>(&track);
    const bool isAudioTrack = (audioTrack != nullptr);
    const bool isStackFolder = TrackStacks::isStackFolder(&track);
    const bool isBus = (audioTrack != nullptr && ProjectController::isAuxBusTrack(*audioTrack));
    const bool hasTakes = (audioTrack != nullptr && controller != nullptr && controller->hasTakeFolders(*audioTrack));
    const bool deletable = ! te::TrackList::isFixedTrack(track.state);
    const bool hasWaveClip = (audioTrack != nullptr && !isBus
                              && findPrimaryWaveClipOnTrack(*audioTrack) != nullptr);

    // Determine if creating a MIDI Summing Stack is valid for the target track(s).
    bool allMidiTargets = false;
    if (isAudioTrack && !isBus) {
        auto selected = getMarqueeTracks();
        const bool includesClicked = std::find(selected.begin(), selected.end(), audioTrack) != selected.end();
        if (includesClicked && !selected.empty()) {
            allMidiTargets = true;
            for (auto* t : selected) {
                if (t == nullptr || !ProjectController::isMidiTrack(*t)) {
                    allMidiTargets = false;
                    break;
                }
            }
        } else {
            allMidiTargets = ProjectController::isMidiTrack(*audioTrack);
        }
    }

    juce::PopupMenu menu;
    if (isAudioTrack)
        menu.addItem(1, "New Track, Same Settings", true);
    menu.addItem(2, "New Audio Track");
    menu.addItem(3, "New Instrument Track");
    const bool isPlayer = isAudioTrack && komites::KomitesController::isPlayerTrack(*audioTrack);
    const bool isFrozen = isAudioTrack && FreezeController::isFrozen(*audioTrack);
    static constexpr int kFirstPlaceItem = 100;
    static constexpr int kUpdateItem = 99;
    const auto places = isPlayer ? komites::PartWriter::placesFor(*edit)
                                 : std::vector<komites::PartWriter::Place>{};
    if (isPlayer) {
        juce::PopupMenu writeMenu;
        for (std::size_t i = 0; i < places.size(); ++i) {
            if (i > 0 && places[i].markerId == 0 && places[i - 1].markerId != 0)
                writeMenu.addSeparator();
            writeMenu.addItem(kFirstPlaceItem + static_cast<int>(i), places[i].name);
        }
        menu.addSeparator();
        if (const auto update = getUpdateLabel != nullptr ? getUpdateLabel(audioTrack->itemID.toString()) : juce::String();
            update.isNotEmpty())
            // "Update Bars 5 to 8": menus are in title case.
            menu.addItem(kUpdateItem, update.replace(" bar", " Bar").replace(" places", " Places"), !isFrozen);
        menu.addSubMenu("Write a Part", writeMenu, !isFrozen && !places.empty());
    }
    if (isAudioTrack && !isBus && (hasWaveClip || ! ProjectController::isMidiTrack(*audioTrack))) {
        menu.addSeparator();
        addRecordingItems(menu, hasWaveClip);
    }
    menu.addSeparator();
    if (isStackFolder) {
        menu.addItem(12, "Ungroup");
    } else if (isAudioTrack && !isBus) {
        menu.addItem(4, "Group with One Fader");
        menu.addItem(5, "Group in a Folder");
        if (allMidiTargets)
            menu.addItem(13, "Layer These Instruments");
    }
    if (hasTakes)
        menu.addItem(6, "Flatten Takes into Regions");
    if (isAudioTrack && !isBus)
        menu.addItem(14, isFrozen ? "Unfreeze" : "Freeze");
    menu.addSeparator();
    menu.addItem(7, "Rename");
    menu.addSeparator();
    menu.addItem(8, withShortcutHint("Mute", "kantus.track.toggleMute"), true,
                 controller != nullptr ? controller->isTrackMuted(track) : track.isMuted(false));
    menu.addItem(9, withShortcutHint("Solo", "kantus.track.toggleSolo"), true, track.isSolo(false));
    if (isAudioTrack && !isBus)
        menu.addItem(10, "Ready to Record", true, isTrackArmed(*audioTrack));
    menu.addSeparator();
    menu.addItem(11, "Delete Track", deletable);

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, px(kBorderW), px(kBorderW) }),
                       [safeThis, tid, places](int result) {
        if (safeThis == nullptr || safeThis->edit == nullptr || safeThis->controller == nullptr || result == 0)
            return;

        auto& self = *safeThis;
        auto* tr = te::findTrackForID(*self.edit, tid);
        if (tr == nullptr)
            return;

        if (result == kUpdateItem) {
            if (self.onUpdateParts != nullptr)
                self.onUpdateParts(tid.toString());
        } else if (result >= kFirstPlaceItem) {
            const auto index = static_cast<std::size_t>(result - kFirstPlaceItem);
            if (auto* at = dynamic_cast<te::AudioTrack*>(tr);
                at != nullptr && index < places.size() && self.onWritePartRequested)
                self.onWritePartRequested(*at, places[index]);
        } else if (result == 14) {
            if (auto* at = dynamic_cast<te::AudioTrack*>(tr); at != nullptr && self.onFreezeRequested)
                self.onFreezeRequested(*at, !FreezeController::isFrozen(*at));
        } else if (result == 1) {
            if (auto* at = dynamic_cast<te::AudioTrack*>(tr)) {
                if (self.controller->duplicateTrack(*at) != nullptr) {
                    self.refreshFromEdit();
                    if (self.onEditChanged)
                        self.onEditChanged();
                }
            }
        } else if (result == 2) {
            self.controller->addAudioTrack({});
            self.refreshFromEdit();
            if (self.onEditChanged)
                self.onEditChanged();
        } else if (result == 3) {
            self.controller->addMidiTrack({});
            self.refreshFromEdit();
            if (self.onEditChanged)
                self.onEditChanged();
        } else if (result >= kPlayOnAnother && result <= kMakeSong) {
            if (auto* at = dynamic_cast<te::AudioTrack*>(tr))
                self.useRecording(result, self.findPrimaryWaveClipOnTrack(*at));
        } else if (result == 4 || result == 5 || result == 13) {
            juce::Array<te::Track*> list;
            const auto selected = self.getMarqueeTracks();
            if (auto* at = dynamic_cast<te::AudioTrack*>(tr)) {
                if (std::find(selected.begin(), selected.end(), at) != selected.end() && !selected.empty()) {
                    for (auto* m : selected)
                        if (m != nullptr)
                            list.add(m);
                }
            }
            if (list.isEmpty())
                list.add(tr);

            if (result == 13) {
                TrackStacks::createStack(*self.edit, list, TrackStacks::Kind::midiSumming,
                                         tr->getName() + " Stack");
            } else {
                const juce::String suffix = (result == 4) ? " Stack" : " Folder";
                self.controller->createTrackStack(list, result == 4, tr->getName() + suffix);
            }
            self.refreshFromEdit();
            if (self.onEditChanged)
                self.onEditChanged();
        } else if (result == 12) {
            if (auto* folder = dynamic_cast<te::FolderTrack*>(tr)) {
                if (TrackStacks::flattenStack(*self.edit, *folder)) {
                    self.refreshFromEdit();
                    if (self.onEditChanged)
                        self.onEditChanged();
                }
            }
        } else if (result == 6) {
            if (auto* at = dynamic_cast<te::AudioTrack*>(tr)) {
                const juce::String folderId = self.resolveTargetFolderIdForTrack(*at);
                if (folderId.isNotEmpty() && self.controller->flattenTakeFolder(*at, folderId)) {
                    self.refreshFromEdit();
                    if (self.onEditChanged)
                        self.onEditChanged();
                }
            }
        } else if (result == 7) {
            for (const auto& r : self.displayRows) {
                if (r.trackId == tid && r.kind != RowKind::takeLane) {
                    self.beginInlineRename(*tr, self.getTrackTitleRect(r));
                    break;
                }
            }
        } else if (result == 8) {
            self.controller->setTrackMuted(*tr, !self.controller->isTrackMuted(*tr));
            self.syncHeaderControlStates(true);
            self.notifyTrackValueChanged();
            self.headerHost.repaint();
            self.repaint();
        } else if (result == 9) {
            self.controller->setTrackSoloed(*tr, !self.controller->isTrackSoloed(*tr));
            self.syncHeaderControlStates(true);
            self.notifyTrackValueChanged();
            self.headerHost.repaint();
            self.repaint();
        } else if (result == 10) {
            if (auto* at = dynamic_cast<te::AudioTrack*>(tr)) {
                self.setTrackArmed(*at, !self.isTrackArmed(*at));
                self.syncHeaderControlStates(true);
                self.notifyTrackValueChanged();
                self.headerHost.repaint();
            }
        } else if (result == 11) {
            if (self.controller->deleteTrack(*tr)) {
                self.refreshFromEdit();
                if (self.onEditChanged)
                    self.onEditChanged();
            }
        }
    });
}

te::WaveAudioClip* ArrangeTimelineComponent::findPlayingTake(const te::AudioTrack& track,
                                                             const ProjectController::TakeFolderInfo& folder) const
{
    const auto inUse = folder.activeTakeIndex >= 0 && folder.activeTakeIndex < static_cast<int>(folder.takes.size())
                           ? folder.takes[static_cast<std::size_t>(folder.activeTakeIndex)].audioFile
                           : juce::File();
    te::WaveAudioClip* any = nullptr;
    for (auto* clip : track.getClips()) {
        auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
        if (wave == nullptr || wave->getStartBeat().inBeats() >= folder.endBeat - kBeatEpsilon
            || wave->getEndBeat().inBeats() <= folder.startBeat + kBeatEpsilon)
            continue;
        if (wave->getSourceFileReference().getFile() == inUse)
            return wave;
        if (any == nullptr)
            any = wave;
    }
    return any;
}

void ArrangeTimelineComponent::addRecordingItems(juce::PopupMenu& menu, bool hasRecording)
{
    menu.addItem(kPlayOnAnother, "Play It on Another Instrument...", hasRecording);
    menu.addItem(kMakeSong, "Make a Song from This...", hasRecording);
    juce::PopupMenu notes;
    notes.addItem(kNotesFromHum, "Hum or Voice...");
    notes.addItem(kNotesFromBass, "Bass...");
    notes.addItem(kNotesFromChords, "Chords...");
    notes.addItem(kNotesFromDrums, "Drums or Beatbox...");
    menu.addSubMenu("Turn into Notes", notes, hasRecording);
}

bool ArrangeTimelineComponent::useRecording(int menuResult, te::WaveAudioClip* recording)
{
    if (menuResult < kPlayOnAnother || menuResult > kMakeSong)
        return false;
    if (recording == nullptr)
        return true;

    if (menuResult == kPlayOnAnother) {
        if (onGeneratedAudioRequested)
            onGeneratedAudioRequested(recording);
    } else if (menuResult == kMakeSong) {
        if (onSongSketchRequested)
            onSongSketchRequested(recording);
    } else if (onAudioToMidiRequested) {
        onAudioToMidiRequested(recording, menuResult == kNotesFromBass     ? AudioToMidiMode::bassMonophonic
                                          : menuResult == kNotesFromChords ? AudioToMidiMode::polyphonic
                                          : menuResult == kNotesFromDrums  ? AudioToMidiMode::drumsPercussion
                                                                           : AudioToMidiMode::melodyMonophonic);
    }
    return true;
}

void ArrangeTimelineComponent::showClipContextMenu(te::Clip& clip, juce::Point<int> screenPos)
{
    if (edit == nullptr || controller == nullptr)
        return;

    const te::EditItemID cid = clip.itemID;
    const bool isMidi = (dynamic_cast<te::MidiClip*>(&clip) != nullptr);
    const bool isLooping = clip.isLooping();
    const bool isMuted = clip.isMuted();


    auto* waveClip = dynamic_cast<te::WaveAudioClip*>(&clip);
    const auto flexMode = waveClip != nullptr ? FlexController::getMode(*waveClip)
                                              : FlexController::Mode::off;

    const auto selection = getSelectedClips();
    const auto onThisTrack = std::count_if(selection.begin(), selection.end(),
                                           [&clip](const te::Clip* other) { return other->getTrack() == clip.getTrack(); });

    juce::PopupMenu menu;
    menu.addItem(1, withShortcutHint("Cut", "kantus.edit.cut"));
    menu.addItem(2, withShortcutHint("Copy", "kantus.edit.copy"));
    menu.addItem(3, withShortcutHint("Paste at Playhead", "kantus.edit.paste"), controller->hasClipClipboard());
    menu.addSeparator();
    menu.addItem(4, withShortcutHint("Duplicate", "kantus.edit.duplicate"));
    menu.addItem(5, withShortcutHint("Repeat...", "kantus.edit.repeatRegions"));
    menu.addItem(6, withShortcutHint("Split at Playhead", "kantus.edit.splitAtPlayhead"));
    menu.addSeparator();
    menu.addItem(7, withShortcutHint("Loop", "kantus.edit.toggleLoopRegions"), clip.canLoop(), isLooping);
    menu.addItem(8, withShortcutHint("Mute", "kantus.edit.toggleMuteRegions"), true, isMuted);
    menu.addItem(9, withShortcutHint("Join Regions", "kantus.edit.joinRegions"), onThisTrack >= 2);
    menu.addItem(10, withShortcutHint("Cycle the Selection", "kantus.edit.cycleToSelection"));
    if (isMidi) {
        menu.addItem(11, "Open in Piano Roll");
        menu.addItem(13, "Make a Linked Copy");
        if (ProjectController::isAliasClip(clip))
            menu.addItem(14, "Unlink This Copy");
        menu.addItem(15, "Play It with Magenta...", static_cast<te::MidiClip&>(clip).getSequence().getNumNotes() > 0);
    }

    if (waveClip != nullptr) {
        juce::PopupMenu flexMenu;
        flexMenu.addItem(20, "Off", true, flexMode == FlexController::Mode::off);
        flexMenu.addItem(21, "Monophonic", true, flexMode == FlexController::Mode::monophonic);
        flexMenu.addItem(22, "Polyphonic", true, flexMode == FlexController::Mode::polyphonic);
        flexMenu.addItem(23, "Slicing", true, flexMode == FlexController::Mode::slicing);
        flexMenu.addItem(24, "Speed", true, flexMode == FlexController::Mode::speed);
        flexMenu.addSeparator();
        flexMenu.addItem(25, "Clear Flex Markers");
        menu.addSubMenu("Flex Time", flexMenu);
        menu.addSeparator();
        addRecordingItems(menu, true);
    }

    menu.addSeparator();
    menu.addItem(12, withShortcutHint("Delete", "kantus.edit.delete"));

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, px(kBorderW), px(kBorderW) }),
                       [safeThis, cid](int result) {
        if (safeThis == nullptr || safeThis->edit == nullptr || result == 0)
            return;

        auto& self = *safeThis;
        switch (result) {
            case 1: self.cutSelection(); break;
            case 2: self.copySelection(); break;
            case 3: self.pasteAtPlayhead(); break;
            case 4: self.duplicateSelection(); break;
            case 5: self.repeatSelection(); break;
            case 6: self.splitAtPlayhead(); break;
            case 7: self.toggleLoopSelection(); break;
            case 8: self.toggleMuteSelection(); break;
            case 9: self.joinSelection(); break;
            case 10: self.setCycleToSelection(); break;
            case 11: {
                if (auto* targetClip = te::findClipForID(*self.edit, cid)) {
                    if (self.onClipDoubleClicked)
                        self.onClipDoubleClicked(targetClip);
                }
                break;
            }
            case 12: self.deleteSelection(); break;
            case 13: {
                if (auto* targetClip = dynamic_cast<te::MidiClip*>(te::findClipForID(*self.edit, cid))) {
                    self.controller->createAliasClip(*targetClip,
                                                     targetClip->getStartBeat().inBeats()
                                                         + targetClip->getLengthInBeats().inBeats());
                    self.refreshFromEdit();
                    self.repaint();
                }
                break;
            }
            case 14: {
                if (auto* targetClip = dynamic_cast<te::MidiClip*>(te::findClipForID(*self.edit, cid))) {
                    self.controller->convertAliasToReal(*targetClip);
                    self.refreshFromEdit();
                    self.repaint();
                }
                break;
            }
            case 15:
                if (self.onGeneratedAudioRequested)
                    self.onGeneratedAudioRequested(te::findClipForID(*self.edit, cid));
                break;
            case 20:
            case 21:
            case 22:
            case 23:
            case 24: {
                if (auto* targetClip = te::findClipForID(*self.edit, cid)) {
                    if (auto* targetWave = dynamic_cast<te::WaveAudioClip*>(targetClip)) {
                        FlexController::setMode(*targetWave,
                                                static_cast<FlexController::Mode>(result - 20));
                        self.refreshFromEdit();
                        self.repaint();
                    }
                }
                break;
            }
            case 25: {
                if (auto* targetClip = te::findClipForID(*self.edit, cid)) {
                    if (auto* targetWave = dynamic_cast<te::WaveAudioClip*>(targetClip)) {
                        const auto markers = FlexController::getMarkers(*targetWave);
                        for (int i = static_cast<int>(markers.size()) - 1; i >= 0; --i)
                            FlexController::removeMarker(*targetWave, i);
                        self.refreshFromEdit();
                        self.repaint();
                    }
                }
                break;
            }
            default:
                self.useRecording(result, dynamic_cast<te::WaveAudioClip*>(te::findClipForID(*self.edit, cid)));
                break;
        }
    });
}

void ArrangeTimelineComponent::showEmptyTimelineContextMenu(te::AudioTrack* track,
                                                            double clickBeat,
                                                            juce::Point<int> screenPos)
{
    if (edit == nullptr || controller == nullptr)
        return;

    const te::EditItemID tid = (track != nullptr) ? track->itemID : te::EditItemID{};
    const bool hasTargetTrack = (track != nullptr && !ProjectController::isAuxBusTrack(*track));
    const bool hasWaveClip = (hasTargetTrack && findPrimaryWaveClipOnTrack(*track) != nullptr);

    juce::PopupMenu menu;
    menu.addItem(1, withShortcutHint("Paste at Playhead", "kantus.edit.paste"), controller->hasClipClipboard());
    const bool isInstrument = hasTargetTrack && ProjectController::isMidiTrack(*track) && ! komites::KomitesController::isPlayerTrack(*track);
    if (isInstrument)
        menu.addItem(6, "New Pattern");
    const bool isRecordingTrack = hasTargetTrack && ! ProjectController::isMidiTrack(*track) && ! komites::KomitesController::isPlayerTrack(*track);
    if (! isRecordingTrack) // notes on an audio track have nothing to play them
        menu.addItem(2, "New Empty MIDI Region (4 Bars)", hasTargetTrack);
    menu.addItem(3, "Import Audio...", hasTargetTrack);
    if (hasWaveClip) {
        menu.addSeparator();
        addRecordingItems(menu, true);
    }
    menu.addSeparator();
    menu.addItem(4, "New Audio Track");
    menu.addItem(5, "New Instrument Track");

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, px(kBorderW), px(kBorderW) }),
                       [safeThis, tid, clickBeat](int result) {
        if (safeThis == nullptr || safeThis->edit == nullptr || safeThis->controller == nullptr || result == 0)
            return;

        auto& self = *safeThis;
        if (result == 1) {
            self.pasteAtPlayhead();
        } else if (result == 2) {
            if (auto* at = te::findAudioTrackForID(*self.edit, tid))
                self.insertBlankMidiRegionOnTrack(*at, clickBeat);
        } else if (result == 6) {
            if (auto* at = te::findAudioTrackForID(*self.edit, tid); at != nullptr && self.onNewPatternRequested)
                self.onNewPatternRequested(*at, clickBeat);
        } else if (result == 3) {
            self.launchImportAudioChooser(tid, clickBeat);
        } else if (result >= kPlayOnAnother && result <= kMakeSong) {
            if (auto* at = te::findAudioTrackForID(*self.edit, tid))
                self.useRecording(result, self.findPrimaryWaveClipOnTrack(*at));
        } else if (result == 4) {
            self.controller->addAudioTrack({});
            self.refreshFromEdit();
            if (self.onEditChanged)
                self.onEditChanged();
        } else if (result == 5) {
            self.controller->addMidiTrack({});
            self.refreshFromEdit();
            if (self.onEditChanged)
                self.onEditChanged();
        }
    });
}

void ArrangeTimelineComponent::showRulerContextMenu(juce::Point<int> screenPos)
{
    if (edit == nullptr)
        return;

    const bool cycleOn = edit->getTransport().looping.get();
    const bool punchOn = PunchController::getSettings(*edit).enabled;
    juce::PopupMenu menu;
    menu.addItem(1, withShortcutHint("Cycle", "kantus.transport.toggleCycle"), true, cycleOn);
    menu.addItem(2, withShortcutHint("Cycle the Selection", "kantus.edit.cycleToSelection"));
    menu.addSeparator();
    menu.addItem(3, "Autopunch", true, punchOn);
    menu.addItem(4, "Autopunch the Selection");

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, px(kBorderW), px(kBorderW) }),
                       [safeThis](int result) {
        if (safeThis == nullptr || safeThis->edit == nullptr || result == 0)
            return;
        if (result == 1) {
            safeThis->requestCycleToggle();
            safeThis->repaint();
        } else if (result == 2) {
            safeThis->setCycleToSelection();
        } else if (result == 3) {
            const auto settings = PunchController::getSettings(*safeThis->edit);
            safeThis->applyPunchRangeBeats(settings.startBeat,
                                           settings.endBeat,
                                           ! settings.enabled);
        } else if (result == 4) {
            safeThis->setPunchToSelection();
        }
    });
}

//==============================================================================
// Track State & Safety Helpers (delegated to ProjectController)
//==============================================================================
bool ArrangeTimelineComponent::isTrackArmed(const te::AudioTrack& track) const
{
    return controller != nullptr && controller->isTrackArmed(track);
}

void ArrangeTimelineComponent::setTrackArmed(te::AudioTrack& track, bool armed)
{
    if (controller != nullptr)
        controller->clickTrackArmed(track, armed);
}

bool ArrangeTimelineComponent::isTrackMonitoring(const te::AudioTrack& track) const
{
    return controller != nullptr && controller->isTrackMonitoring(track);
}

void ArrangeTimelineComponent::setTrackMonitoring(te::AudioTrack& track, bool monitoring)
{
    if (controller != nullptr)
        controller->clickTrackMonitoring(track, monitoring);
}

bool ArrangeTimelineComponent::canClipMoveToTrack(const te::Clip& clip, const te::AudioTrack& dstTrack) const
{
    if (ProjectController::isAuxBusTrack(dstTrack))
        return false;

    const bool clipIsMidi = (dynamic_cast<const te::MidiClip*>(&clip) != nullptr);
    const bool trackIsMidi = ProjectController::isMidiTrack(dstTrack);
    return clipIsMidi == trackIsMidi;
}

juce::Rectangle<int> ArrangeTimelineComponent::getTrackTitleRect(const DisplayRow& row) const
{
    const int scrollY = px(static_cast<float>(verticalScrollPx));
    const int gap4 = px(kSpace4);
    const int gap8 = px(kSpace8);
    const int ctrlSm = px(kControlSm);
    const int indent = row.depth * gap8;
    const int yLocal = row.yTop - scrollY;

    auto rowRect = juce::Rectangle<int>(indent, yLocal, std::max(0, headerHost.getWidth() - indent), row.height);
    auto inner = rowRect.withTrimmedLeft(gap4).reduced(gap8, gap4);
    auto topLine = inner.removeFromTop(ctrlSm);

    if (row.kind == RowKind::folderStack) {
        topLine.removeFromLeft(ctrlSm + gap4);
        topLine.removeFromRight(px(kBadgeW) + gap4);
    } else if (edit != nullptr) {
        auto* audioTrack = te::findAudioTrackForID(*edit, row.trackId);
        const bool hasTakes = (audioTrack != nullptr && controller != nullptr && controller->hasTakeFolders(*audioTrack));
        topLine.removeFromRight(std::max(px(kBadgeW) + gap4, audioTrack != nullptr ? takeControlsWidth(*audioTrack, hasTakes) : 0));
    }

    if (topLine.getWidth() < px(kSpace48))
        topLine.setWidth(px(kSpace48));
    return topLine;
}

//==============================================================================
void ArrangeTimelineComponent::beginInlineRename(te::Track& track, juce::Rectangle<int> titleRectInHeaderHost)
{
    commitInlineRename(false);
    renamingTrackId = track.itemID;

    renameEditor = std::make_unique<juce::TextEditor>();
    renameEditor->setFont(laf.makeFont(norma::core::text::strong));
    renameEditor->setText(track.getName(), juce::dontSendNotification);
    renameEditor->selectAll();
    renameEditor->setBounds(titleRectInHeaderHost);
    renameEditor->onReturnKey = [this] { commitInlineRename(true); };
    renameEditor->onEscapeKey = [this] { commitInlineRename(false); };
    renameEditor->onFocusLost = [this] { commitInlineRename(true); };
    headerHost.addAndMakeVisible(*renameEditor);
    renameEditor->grabKeyboardFocus();
}

void ArrangeTimelineComponent::commitInlineRename(bool apply)
{
    if (renameEditor == nullptr)
        return;

    auto editorToClose = std::move(renameEditor);
    const te::EditItemID targetId = renamingTrackId;
    renamingTrackId = {};

    const juce::String newName = editorToClose->getText().trim();
    headerHost.removeChildComponent(editorToClose.get());
    editorToClose.reset();

    if (apply && newName.isNotEmpty() && edit != nullptr && controller != nullptr && targetId.isValid()) {
        if (auto* tr = te::findTrackForID(*edit, targetId)) {
            controller->renameTrack(*tr, newName);
            if (onEditChanged)
                onEditChanged();
        }
    }

    grabKeyboardFocus();
    headerHost.repaint();
}

//==============================================================================
// Chords are typed where they are heard: in their lane.

namespace {

/** Return writes and is done, Tab writes and goes on with what comes next, Escape leaves it. */
struct ChordField final : juce::TextEditor {
    std::function<void()> onTab;

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::tabKey) {
            if (onTab)
                onTab();
            return true;
        }
        return juce::TextEditor::keyPressed(key);
    }

    /** The example stays while the field has the keyboard, until something is typed. */
    void paintOverChildren(juce::Graphics& g) override
    {
        juce::TextEditor::paintOverChildren(g);
        if (! isEmpty())
            return;
        g.setColour(findColour(juce::TextEditor::textColourId).withMultipliedAlpha(0.6f));
        g.setFont(getFont());
        g.drawText("Am Dm7 F G", getLocalBounds().withTrimmedLeft(getLeftIndent() + getBorder().getLeft() + 2),
                   juce::Justification::centredLeft, true);
    }
};

} // namespace

std::optional<ChordController::ChordInfo> ArrangeTimelineComponent::chordAt(double beat) const
{
    if (edit != nullptr)
        for (const auto& chord : ChordController::getChords(*edit))
            if (beat >= chord.startBeat - 1.0e-6 && beat < chord.startBeat + chord.lengthBeats - 1.0e-6)
                return chord;
    return {};
}

void ArrangeTimelineComponent::beginTypingChords(double beat)
{
    if (edit == nullptr)
        return;

    leaveChords();

    if (! chordLaneAsked || getChordLaneBounds().isEmpty()) {
        chordLaneAsked = true;
        if (! MarkerController::areGlobalTracksVisible(*edit))
            MarkerController::setGlobalTracksVisible(*edit, true);
        refreshFromEdit();
    }

    const auto chord = chordAt(beat);
    chordFieldId = chord.has_value() ? chord->clipId : te::EditItemID();
    chordFieldBeat = chord.has_value() ? chord->startBeat
                                       : tempoGrid::beatForBarNumber(edit->tempoSequence,
                                                                     tempoGrid::barNumberForBeat(edit->tempoSequence, beat + 1.0e-6));

    const double visible = timelineBounds.getWidth() / std::max(1.0, pixelsPerBeat);
    if (chordFieldBeat < scrollBeats || chordFieldBeat > scrollBeats + visible * 0.9) {
        scrollBeats = std::max(0.0, chordFieldBeat - visible * 0.25);
        updateScrollBars();
    }

    auto field = std::make_unique<ChordField>();
    field->setFont(laf.makeFont(norma::core::text::label));
    field->setTitle("Chords");
    field->setTooltip("One chord a bar, such as Am Dm7 F G, or C | Am F | G. Tab goes on to the next bar.");
    field->setText(chord.has_value() ? chord->name : juce::String(), juce::dontSendNotification);
    field->selectAll();
    field->onReturnKey = [this] { commitChords(false); };
    field->onTab = [this] { commitChords(true); };
    field->onEscapeKey = [this] { leaveChords(); grabKeyboardFocus(); };
    field->onFocusLost = [this] {
        // Someone clicked elsewhere, so the keyboard stays there.
        if (chordField != nullptr && ! commitChords(false, false))
            leaveChords();
    };
    chordField = std::move(field);
    addAndMakeVisible(*chordField);
    layoutChordField();
    chordField->grabKeyboardFocus();
    repaint();
}

void ArrangeTimelineComponent::layoutChordField()
{
    if (chordField == nullptr)
        return;

    const auto lane = getChordLaneBounds();
    const auto chord = chordAt(chordFieldBeat);
    const int x = px(beatToX(chordFieldBeat));
    // Room for a row of chords; one chord keeps its own width when that is enough.
    const int wanted = px(chordFieldId.isValid() ? kSpace48 * 2.0f : kSpace48 * 5.0f);
    const int own = chord.has_value() && chordFieldId.isValid() ? px(static_cast<float>(chord->lengthBeats * pixelsPerBeat)) : 0;
    chordField->setBounds(juce::Rectangle<int>(x, lane.getY(), std::max(wanted, own), lane.getHeight())
                              .reduced(0, px(kSpace2))
                              .constrainedWithin(timelineBounds.withHeight(std::max(timelineBounds.getHeight(), lane.getBottom()))));
}

void ArrangeTimelineComponent::leaveChords()
{
    if (chordField == nullptr)
        return;

    auto field = std::move(chordField);
    field->onFocusLost = nullptr;
    removeChildComponent(field.get());
    // It may be the one that called.
    juce::MessageManager::callAsync([gone = std::shared_ptr<juce::TextEditor>(std::move(field))] {});
    chordFieldId = {};
    repaint();
}

bool ArrangeTimelineComponent::commitChords(bool goOn, bool takeKeyboard)
{
    if (chordField == nullptr || edit == nullptr)
        return true;

    const auto text = chordField->getText().trim();
    const auto line = ChordLine::read(text);

    if (text.isNotEmpty() && ! line.has_value()) {
        if (onNotice)
            onNotice("\"" + text + "\" is not a row of chords. Try Am7, F#m or C/G.");
        return false;
    }

    const auto before = chordAt(chordFieldBeat);
    const bool changesOne = chordFieldId.isValid() && before.has_value() && before->clipId == chordFieldId;
    double next = chordFieldBeat;
    bool changed = false;

    if (text.isEmpty()) {
        changed = changesOne && ChordController::removeChord(*edit, chordFieldId);
        next = tempoGrid::beatForBarNumber(edit->tempoSequence, tempoGrid::barNumberForBeat(edit->tempoSequence, chordFieldBeat + 1.0e-6) + 1);
    } else if (changesOne && line->getNumChords() == 1) {
        changed = before->name != line->bars[0][0] && ChordController::setChord(*edit, chordFieldId, line->bars[0][0]);
        next = before->startBeat + before->lengthBeats;
    } else {
        const int bar = tempoGrid::barNumberForBeat(edit->tempoSequence, chordFieldBeat + 1.0e-6);
        changed = line->write(*edit, bar);
        next = tempoGrid::beatForBarNumber(edit->tempoSequence, bar + line->getNumBars());
    }

    leaveChords();

    if (changed && onEditChanged)
        onEditChanged();

    if (goOn)
        beginTypingChords(next);
    else if (takeKeyboard)
        grabKeyboardFocus();
    return true;
}

void ArrangeTimelineComponent::setChordEnd(te::EditItemID chordId, double endBeat)
{
    if (edit == nullptr)
        return;

    const auto chords = ChordController::getChords(*edit);
    for (const auto& chord : chords) {
        if (chord.clipId != chordId)
            continue;

        for (const auto& other : chords)
            if (other.startBeat > chord.startBeat + 1.0e-6)
                endBeat = std::min(endBeat, other.startBeat);

        const double length = std::max(std::min(1.0, chord.lengthBeats), endBeat - chord.startBeat);
        if (std::abs(length - chord.lengthBeats) > 1.0e-6 && ChordController::setChord(*edit, chordId, chord.name, length) && onEditChanged)
            onEditChanged();
        break;
    }

    repaint();
}

te::EditItemID ArrangeTimelineComponent::findChordEndNear(juce::Point<int> pos) const
{
    if (edit != nullptr && getChordLaneBounds().contains(pos))
        for (const auto& chord : ChordController::getChords(*edit))
            if (const int x = px(beatToX(chord.startBeat + chord.lengthBeats)); pos.x <= x && pos.x >= x - px(kSpace4) - px(kSpace2))
                return chord.clipId;
    return {};
}

void ArrangeTimelineComponent::showChordMenu(double beat, juce::Point<int> screenPosition)
{
    juce::PopupMenu menu;
    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    const auto chord = chordAt(beat);

    menu.addItem(chord.has_value() ? "Change This Chord" : "Type Chords Here", [safeThis, beat] {
        if (safeThis != nullptr)
            safeThis->beginTypingChords(beat);
    });

    if (chord.has_value()) {
        menu.addItem("Delete This Chord", [safeThis, id = chord->clipId] {
            if (safeThis != nullptr && ChordController::removeChord(*safeThis->edit, id) && safeThis->onEditChanged)
                safeThis->onEditChanged();
        });
        menu.addSeparator();
        menu.addItem("Delete All Chords", [safeThis] {
            if (safeThis == nullptr)
                return;

            double end = 0.0;
            for (const auto& one : ChordController::getChords(*safeThis->edit))
                end = std::max(end, one.startBeat + one.lengthBeats);
            if (ChordController::replaceChordsInRange(*safeThis->edit, {}, 0.0, end, "Delete All Chords") && safeThis->onEditChanged)
                safeThis->onEditChanged();
        });
    }

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPosition.x, screenPosition.y, 1, 1 }));
}

juce::Rectangle<int> ArrangeTimelineComponent::getChordAddBounds() const noexcept
{
    const auto lane = getChordLaneBounds();
    if (lane.isEmpty())
        return {};
    const int ctrl = px(norma::core::size::controlSm);
    return juce::Rectangle<int>(headerHost.getX(), lane.getY(), headerHost.getWidth(), lane.getHeight())
        .withTrimmedRight(px(norma::core::space::s8))
        .removeFromRight(ctrl)
        .withSizeKeepingCentre(ctrl, ctrl);
}

void ArrangeTimelineComponent::beginMarkerRenameForTest(int markerId)
{
    if (edit == nullptr)
        return;

    auto* marker = MarkerController::findMarker(*edit, markerId);
    if (marker == nullptr)
        return;

    beginMarkerRenameAt(markerId, getMarkerChipRect(*marker));
}

void ArrangeTimelineComponent::beginMarkerRenameAt(int markerId, juce::Rectangle<int> bounds)
{
    if (edit == nullptr)
        return;

    auto* marker = MarkerController::findMarker(*edit, markerId);
    if (marker == nullptr)
        return;

    // Room to type, however narrow the flag or the section.
    bounds.setWidth(std::max(bounds.getWidth(), px(kMarkerFlagMaxW)));
    commitMarkerRenameForTest({});
    renamingMarkerId = markerId;
    markerRenameEditor = std::make_unique<juce::TextEditor>();
    markerRenameEditor->setFont(laf.makeFont(norma::core::text::strong));
    markerRenameEditor->setText(marker->getName(), juce::dontSendNotification);
    markerRenameEditor->selectAll();
    markerRenameEditor->setBounds(bounds.expanded(px(kSpace2)));
    markerRenameEditor->onReturnKey = [this] {
        commitMarkerRenameForTest(markerRenameEditor != nullptr ? markerRenameEditor->getText()
                                                                : juce::String());
    };
    markerRenameEditor->onEscapeKey = [this] { commitMarkerRenameForTest({}); };
    markerRenameEditor->onFocusLost = [this] {
        if (markerRenameEditor != nullptr)
            commitMarkerRenameForTest(markerRenameEditor->getText());
    };
    addAndMakeVisible(*markerRenameEditor);
    markerRenameEditor->grabKeyboardFocus();
}

void ArrangeTimelineComponent::commitMarkerRenameForTest(const juce::String& name)
{
    if (markerRenameEditor == nullptr)
        return;

    auto editor = std::move(markerRenameEditor);
    markerRenameEditor.reset();
    const int markerId = renamingMarkerId;
    renamingMarkerId = -1;
    removeChildComponent(editor.get());
    editor.reset();

    if (edit != nullptr && markerId >= 0 && name.trim().isNotEmpty()) {
        if (MarkerController::rename(*edit, markerId, name.trim()).ok) {
            if (onEditChanged)
                onEditChanged();
        }
    }

    grabKeyboardFocus();
    repaint();
}

void ArrangeTimelineComponent::deleteSelectedMarkerForTest()
{
    if (edit == nullptr || selectedMarkerId < 0)
        return;

    if (MarkerController::remove(*edit, selectedMarkerId).ok) {
        selectedMarkerId = -1;

        if (onEditChanged)
            onEditChanged();

        repaint();
    }
}

//==============================================================================
void ArrangeTimelineComponent::resized()
{
    const int heightBefore = timelineBounds.getHeight();
    auto area = getLocalBounds();
    const int headerW = px(kHeaderColW);
    const int rulerH = getRulerHeightForTest();
    const int scrollW = px(kScrollbarW);
    const int gap4 = px(kSpace4);
    const int gap8 = px(kSpace8);
    const int ctrlSm = px(kControlSm);

    const int toolbarH = px(kSpace32 + kSpace4);
    auto toolbarRow = area.removeFromTop(toolbarH);
    headerToolbarBounds = toolbarRow.withWidth(headerW);

    auto topStrip = area.removeFromTop(rulerH);
    rulerBounds = topStrip.withTrimmedRight(scrollW);

    // The 34 px track toolbar is split at the header divider, as in Logic: track creation and
    // the global-lane controls sit above the track headers, transport tools and Snap above the
    // ruler.
    auto toolbarLeft = toolbarRow.removeFromLeft(headerW).reduced(gap8, px(kSpace4));
    auto toolbarRight = toolbarRow.reduced(gap8, px(kSpace4));

    auto placeLeft = [&](juce::Component& control, int width) {
        control.setBounds(toolbarLeft.removeFromLeft(width).withSizeKeepingCentre(width, ctrlSm));
        toolbarLeft.removeFromLeft(gap4);
    };
    auto placeLeftRightAligned = [&](juce::Component& control, int width) {
        control.setBounds(toolbarLeft.removeFromRight(width).withSizeKeepingCentre(width, ctrlSm));
        toolbarLeft.removeFromRight(gap4);
    };

    placeLeft(addTrackBtn, laf.fittedWidth(addTrackBtn));
    placeLeft(duplicateTrackBtn, ctrlSm);
    placeLeftRightAligned(automationBtn, ctrlSm);
    placeLeftRightAligned(globalTracksBtn, ctrlSm);

    auto placeRight = [&](juce::Component& control, int width) {
        control.setBounds(toolbarRight.removeFromLeft(width).withSizeKeepingCentre(width, ctrlSm));
        toolbarRight.removeFromLeft(gap4);
    };

    // The snap menu and the Cmd/Ctrl tool pair must keep at least their compact sizes at
    // every pane width; when the right side is tight the optional catch toggle steps aside
    // (plan 22 item 2H-B09).
    juce::TextButton followProbe("Follow playhead: off");
    const int catchW = laf.fittedWidth(followProbe);
    const int fullToolW = primaryToolWidth();
    const int compactSnapW = juce::jmax(px(kSpace24 + kSpace6),
                                        MenuComboButton::widthFor(laf, "1/16T"));
    // The tool names itself while there is room; then its icon does.
    const int widestSnapW = juce::jmax(px(112.0f), MenuComboButton::widthFor(laf, "Snap: 1/16T"));
    const bool toolNamed = toolbarRight.getWidth() >= widestSnapW + fullToolW + ctrlSm + 2 * gap4;
    const int primaryW = toolNamed ? fullToolW : ctrlSm;
    const int toolW = primaryW + ctrlSm + gap4;

    if (primaryToolBtn != nullptr)
        primaryToolBtn->setLabelText(toolNamed ? toolDisplayName(primaryTool) : juce::String());

    const bool tightToolbar = toolbarRight.getWidth() < widestSnapW + gap4 + toolW + catchW + gap4;
    catchBtn.setVisible(! tightToolbar);

    // Reserve the tool pair from the right first; the snap menu then takes what is left,
    // with a compact label when the pane is narrow.
    const int preferredSnapW = juce::jmax(px(112.0f), MenuComboButton::widthFor(laf, "Snap: 1/16T"));
    const bool compactSnap = toolbarRight.getWidth() - gap4 - toolW < preferredSnapW;

    if (snapLabelCompact != compactSnap) {
        snapLabelCompact = compactSnap;
        updateSnapButtonLabel();
    }

    const int snapAvailable = juce::jmax(0, toolbarRight.getWidth() - gap4 - toolW);
    const int snapPreferred = compactSnap ? compactSnapW : preferredSnapW;
    const int snapW = juce::jlimit(ctrlSm, preferredSnapW,
                                   juce::jmin(snapPreferred, juce::jmax(ctrlSm, snapAvailable)));

    auto snapArea = toolbarRight.removeFromRight(juce::jmin(snapW, juce::jmax(0, toolbarRight.getWidth())));
    snapBtn.setBounds(snapArea.withSizeKeepingCentre(snapArea.getWidth(), ctrlSm));
    toolbarRight.removeFromRight(gap4);

    auto toolSlot = toolbarRight.removeFromRight(juce::jmin(toolW, juce::jmax(0, toolbarRight.getWidth())));
    const int pairW = juce::jmin(toolW, toolSlot.getWidth());
    const int singleW = juce::jmax(1, juce::jmin(ctrlSm, (pairW - gap4) / 2));
    const int namedW = juce::jmax(1, pairW - gap4 - singleW);
    auto toolArea = toolSlot.withWidth(pairW)
                        .withX(toolSlot.getX() + (toolSlot.getWidth() - pairW) / 2)
                        .withSizeKeepingCentre(pairW, ctrlSm);

    if (primaryToolBtn != nullptr)
        primaryToolBtn->setBounds(toolArea.removeFromLeft(juce::jmin(namedW, toolArea.getWidth())));
    toolArea.removeFromLeft(juce::jmin(gap4, toolArea.getWidth()));
    if (secondaryToolBtn != nullptr)
        secondaryToolBtn->setBounds(toolArea.removeFromLeft(juce::jmin(singleW, toolArea.getWidth())));

    if (! tightToolbar) {
        toolbarRight.removeFromRight(gap4);
        catchBtn.setBounds(toolbarRight.removeFromRight(catchW).withSizeKeepingCentre(catchW, ctrlSm));
    }

    dragModeBtn.setBounds({});

    auto bottomStrip = area.removeFromBottom(scrollW);
    trackHeaderColumnBounds = area.removeFromLeft(headerW);
    headerHost.setBounds(trackHeaderColumnBounds);

    auto rightScrollArea = area.removeFromRight(scrollW);
    timelineBounds = area;

    hScrollBar.setBounds(bottomStrip.withTrimmedLeft(headerW).withTrimmedRight(scrollW));
    vScrollBar.setBounds(rightScrollArea);

    keepSelectedTrackInView(heightBefore);
    updateScrollBars();
    layoutHeaderWidgets();
    placeStartScreen();
}

//==============================================================================
void ArrangeTimelineComponent::paint(juce::Graphics& g)
{
    KANTUS_ZONE("Arrange paint");
    auto& perf = perf_ui::arrangeCounters();
    if (perf.enabled)
        ++perf.paintCalls;

    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_base));

    paintTopToolbarAndRuler(g);
    paintTimelineCanvas(g);

    if (edit != nullptr) {
        paintCommentPins(g);

    }
}

void ArrangeTimelineComponent::paintOverChildren(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const int divW = px(kBorderW);

    // Subtle structural dividers
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(headerToolbarBounds.getRight() - divW,
               headerToolbarBounds.getBottom(),
               divW,
               getHeight() - headerToolbarBounds.getBottom());
    g.fillRect(0, headerToolbarBounds.getBottom() - divW, getWidth(), divW);
    if (!trackHeaderColumnBounds.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(trackHeaderColumnBounds.getRight() - divW,
                   headerToolbarBounds.getBottom(),
                   divW,
                   getHeight() - headerToolbarBounds.getBottom());
    }

    if (edit == nullptr || timelineBounds.isEmpty())
        return;

    // Playhead spanning lower ruler band + timeline canvas (never overlaps upper Cycle Strip)
    const double posBeats = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
    const float playheadX = beatToX(posBeats);
    const float leftEdge = static_cast<float>(timelineBounds.getX());
    const float rightEdge = static_cast<float>(timelineBounds.getRight());
    const float lowerBandTop = static_cast<float>(rulerBounds.getY())
                               + kCycleStripH
                               + (isAutopunchStripVisible() ? kPunchStripH : 0.0f);

    if (playheadX >= leftEdge && playheadX <= rightEdge) {
        // The cap is wider than the line, so clip it to the timeline canvas; otherwise the
        // playhead at beat 0 paints a ghost cap into the header column (plan 22 item 2H-B08).
        juce::Graphics::ScopedSaveState playheadState(g);
        g.reduceClipRegion(juce::Rectangle<int>(timelineBounds.getX(),
                                                juce::roundToInt(lowerBandTop),
                                                timelineBounds.getWidth(),
                                                timelineBounds.getBottom() - juce::roundToInt(lowerBandTop)));

        g.setColour(NormaLookAndFeel::colour(d.playhead));
        const int lineBottom = startScreen.isVisible() ? rulerBounds.getBottom() : timelineBounds.getBottom(); // not across its cards
        g.fillRect(playheadX - kFocusW * 0.5f,
                   lowerBandTop,
                   kFocusW,
                   static_cast<float>(lineBottom) - lowerBandTop);

        juce::Path cap;
        cap.addTriangle(playheadX - kPlayheadCapHalfW, lowerBandTop,
                        playheadX + kPlayheadCapHalfW, lowerBandTop,
                        playheadX, lowerBandTop + kPlayheadCapH);
        g.fillPath(cap);
    }

    // Remember where this paint left the playhead, so the next timer tick can repaint
    // exactly the pixels it is leaving (plan 22 item E-02).
    lastPaintedPlayheadX = playheadX;
    lastRequestedPlayheadX = playheadX;
    hasPaintedPlayhead = true;
    hasRequestedPlayhead = true;

    // Static take folder dropdown chooser preview overlay (--view takes-menu)
    if (previewMenuTrackId.isValid() && previewMenuFolderId.isNotEmpty() && controller != nullptr) {
        if (auto* menuTrack = te::findAudioTrackForID(*edit, previewMenuTrackId)) {
            if (const auto folderOpt = controller->getTakeFolder(*menuTrack, previewMenuFolderId)) {
                const int scrollY = px(static_cast<float>(verticalScrollPx));
                for (const auto& row : displayRows) {
                    if (row.kind != RowKind::audioTrack || row.trackId != previewMenuTrackId)
                        continue;

                    const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                                               timelineBounds.getY() + row.yTop - scrollY,
                                                               timelineBounds.getWidth(),
                                                               row.height);
                    const auto folderRect = getTakeFolderRect(*folderOpt, laneRect);
                    const auto headerRect = getTakeFolderHeaderRect(folderRect);
                    const auto chooserRect = getTakeFolderChooserRect(headerRect, *folderOpt);

                    struct PreviewMenuRow {
                        juce::String label;
                        bool isSelected = false;
                        bool isDivider = false;
                    };
                    std::vector<PreviewMenuRow> items;
                    for (int i = 0; i < static_cast<int>(folderOpt->takes.size()); ++i) {
                        const auto& tk = folderOpt->takes[static_cast<std::size_t>(i)];
                        const juce::String name = tk.name.isNotEmpty() ? tk.name : ("Take " + juce::String(i + 1));
                        items.push_back({ name, folderOpt->activeTakeIndex == i, false });
                    }
                    items.push_back({ {}, false, true });
                    items.push_back({ folderOpt->expanded ? "Hide the Takes" : "Show the Takes", false, false });
                    items.push_back({ "Flatten Takes into Regions", false, false });
                    items.push_back({ "Rename This Comp...", false, false });
                    items.push_back({ {}, false, true });
                    items.push_back({ folderOpt->activeTakeIndex >= 0
                                          ? "Delete Take " + juce::String(folderOpt->activeTakeIndex + 1)
                                          : juce::String("Delete Take"),
                                      false, false });
                    items.push_back({ "Delete the Takes You Don't Use", false, false });
                    items.push_back({ "Delete All Takes", false, false });

                    const int rowH = px(kSpace24);
                    const int divH = px(kSpace8);
                    const int padV = px(kSpace4);
                    const int padH = px(kSpace8);
                    const int menuW = px(kSpace48 * 3.0f + kSpace24);
                    int menuH = padV * 2;
                    for (const auto& item : items)
                        menuH += item.isDivider ? divH : rowH;

                    int menuX = std::clamp(chooserRect.getX(),
                                           timelineBounds.getX() + px(kSpace4),
                                           std::max(timelineBounds.getX() + px(kSpace4),
                                                    timelineBounds.getRight() - menuW - px(kSpace4)));
                    int menuY = std::min(chooserRect.getBottom() + px(kSpace2),
                                         getHeight() - menuH - px(kSpace4));
                    const auto menuBounds = juce::Rectangle<int>(menuX, menuY, menuW, menuH);

                    g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
                    g.fillRoundedRectangle(menuBounds.toFloat(), kRadiusSm);
                    g.setColour(NormaLookAndFeel::colour(t.line_edge));
                    g.drawRoundedRectangle(menuBounds.toFloat().reduced(kBorderW * 0.5f), kRadiusSm, kBorderW);

                    int itemY = menuBounds.getY() + padV;
                    g.setFont(laf.makeFont(norma::core::text::label));
                    for (const auto& item : items) {
                        if (item.isDivider) {
                            const int lineY = itemY + divH / 2;
                            g.setColour(NormaLookAndFeel::colour(t.line_divider));
                            g.fillRect(menuBounds.getX() + padH, lineY, menuBounds.getWidth() - padH * 2, px(kBorderW));
                            itemY += divH;
                            continue;
                        }

                        const auto itemRect = juce::Rectangle<int>(menuBounds.getX() + px(kSpace4),
                                                                   itemY,
                                                                   menuBounds.getWidth() - px(kSpace8),
                                                                   rowH);
                        if (item.isSelected) {
                            g.setColour(NormaLookAndFeel::colour(t.accent_fill));
                            g.fillRoundedRectangle(itemRect.toFloat(), kRadiusXs);
                        }

                        g.setColour(NormaLookAndFeel::colour(item.isSelected ? t.accent_onFill : t.text_primary));
                        if (item.isSelected) {
                            const float cx = static_cast<float>(itemRect.getX() + padH);
                            const float cy = static_cast<float>(itemRect.getCentreY());
                            juce::Path checkMark;
                            checkMark.startNewSubPath(cx, cy);
                            checkMark.lineTo(cx + kSpace2 + 1.0f, cy + kSpace4 - 1.0f);
                            checkMark.lineTo(cx + kSpace8, cy - kSpace4 + 1.0f);
                            g.strokePath(checkMark, juce::PathStrokeType(kFocusW * 0.75f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                        }
                        g.drawFittedText(item.label,
                                         itemRect.withTrimmedLeft(padH + px(kSpace12)).withTrimmedRight(padH),
                                         juce::Justification::centredLeft,
                                         1);
                        itemY += rowH;
                    }
                    break;
                }
            }
        }
    }
}

void ArrangeTimelineComponent::paintTopToolbarAndRuler(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    // Full top bar chrome: the Tracks toolbar row and the ruler below it.
    auto fullTop = juce::Rectangle<int>(0, 0, getWidth(), rulerBounds.getBottom());
    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(fullTop);

    // Horizontal chrome separator only; the toolbar hosts the tools now.
    if (rulerBounds.isEmpty())
        return;

    const int cycleStripH = px(kCycleStripH);
    const bool globalTracks = areGlobalTracksVisible();
    const bool autopunch = isAutopunchStripVisible();
    const int signatureLaneH = globalTracks ? px(kSignatureLaneH) : 0;
    const int tempoLaneH = globalTracks ? px(kTempoLaneH) : 0;
    auto laneArea = rulerBounds;
    juce::Rectangle<int> sigLaneRect;
    juce::Rectangle<int> tempoLaneRect;

    if (signatureLaneH > 0)
        sigLaneRect = laneArea.removeFromBottom(signatureLaneH);
    if (tempoLaneH > 0)
        tempoLaneRect = laneArea.removeFromBottom(tempoLaneH);

    juce::Graphics::ScopedSaveState rulerClip(g);
    g.reduceClipRegion(rulerBounds);

    const auto cycleStripRect = laneArea.removeFromTop(cycleStripH);
    const auto punchStripRect = autopunch ? laneArea.removeFromTop(px(kPunchStripH))
                                          : juce::Rectangle<int>{};
    const auto barStripRect = laneArea;

    // Upper band: dedicated Cycle Strip background + separator
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRect(cycleStripRect);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(cycleStripRect.getX(), cycleStripRect.getBottom() - px(kBorderW), cycleStripRect.getWidth(), px(kBorderW));

    // Cycle range bar inside upper Cycle Strip (hidden cleanly when Cycle is inactive)
    const bool cycleDragging = (dragMode == DragMode::cycleCreate
                                || dragMode == DragMode::cycleMove
                                || dragMode == DragMode::cycleResizeLeft
                                || dragMode == DragMode::cycleResizeRight);
    if (edit != nullptr) {
        const auto loopRange = edit->getTransport().getLoopRange();
        const bool cycleOn = edit->getTransport().looping.get();
        if ((cycleOn || cycleDragging) && loopRange.getLength() > te::TimeDuration::fromSeconds(0.0)) {
            const double startB = edit->tempoSequence.toBeats(loopRange.getStart()).inBeats();
            const double endB = edit->tempoSequence.toBeats(loopRange.getEnd()).inBeats();
            const float x1 = beatToX(startB);
            const float x2 = beatToX(endB);
            if (x2 > static_cast<float>(cycleStripRect.getX()) && x1 < static_cast<float>(cycleStripRect.getRight())) {
                const auto cycleRect = juce::Rectangle<float>(
                    x1,
                    static_cast<float>(cycleStripRect.getY()) + kSpace2,
                    std::max(kMinClipPx, x2 - x1),
                    kCycleBarH);
                const bool hoveredCycle = (hoverTarget == HoverTarget::rulerCycleBody
                                           || hoverTarget == HoverTarget::rulerCycleLeft
                                           || hoverTarget == HoverTarget::rulerCycleRight);
                g.setColour(NormaLookAndFeel::colour(d.cycle).withAlpha(cycleOn ? 1.0f : kAlphaHoverBar));
                g.fillRoundedRectangle(cycleRect, kRadiusXs);
                g.setColour(NormaLookAndFeel::colour(hoveredCycle ? t.solid_fill : d.cycle));
                g.drawRoundedRectangle(cycleRect, kRadiusXs, kBorderW);

                // Subtle edge grip highlights when hovering left/right Cycle handles
                if (hoverTarget == HoverTarget::rulerCycleLeft) {
                    g.setColour(NormaLookAndFeel::colour(t.solid_fill));
                    g.fillRect(cycleRect.getX(), cycleRect.getY(), kFocusW, cycleRect.getHeight());
                } else if (hoverTarget == HoverTarget::rulerCycleRight) {
                    g.setColour(NormaLookAndFeel::colour(t.solid_fill));
                    g.fillRect(cycleRect.getRight() - kFocusW, cycleRect.getY(), kFocusW, cycleRect.getHeight());
                }
            }
        }
    }

    // Lower Autopunch strip: independent range in the Record colour. Only takes height while
    // Autopunch is on.
    if (! punchStripRect.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRect(punchStripRect);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(punchStripRect.getX(), punchStripRect.getBottom() - px(kBorderW),
                   punchStripRect.getWidth(), px(kBorderW));

        if (edit != nullptr) {
            const auto punchSettings = PunchController::getSettings(*edit);

            if (punchSettings.isValid()) {
                const float x1 = beatToX(punchSettings.startBeat);
                const float x2 = beatToX(punchSettings.endBeat);

                if (x2 > static_cast<float>(punchStripRect.getX())
                    && x1 < static_cast<float>(punchStripRect.getRight())) {
                    const auto punchRect = juce::Rectangle<float>(
                        x1,
                        static_cast<float>(punchStripRect.getY()) + kSpace2,
                        std::max(kMinClipPx, x2 - x1),
                        kCycleBarH);
                    const bool hoveredPunch = (hoverTarget == HoverTarget::rulerPunchBody
                                               || hoverTarget == HoverTarget::rulerPunchLeft
                                               || hoverTarget == HoverTarget::rulerPunchRight);
                    g.setColour(NormaLookAndFeel::colour(d.record)
                                    .withAlpha(punchSettings.enabled
                                                   ? 1.0f
                                                   : (hoveredPunch ? kAlphaHoverBar : kAlphaCycleInactive)));
                    g.fillRoundedRectangle(punchRect, kRadiusXs);
                    g.setColour(NormaLookAndFeel::colour(hoveredPunch ? t.solid_fill : d.record));
                    g.drawRoundedRectangle(punchRect, kRadiusXs, kBorderW);

                    if (hoverTarget == HoverTarget::rulerPunchLeft) {
                        g.setColour(NormaLookAndFeel::colour(t.solid_fill));
                        g.fillRect(punchRect.getX(), punchRect.getY(), kFocusW, punchRect.getHeight());
                    } else if (hoverTarget == HoverTarget::rulerPunchRight) {
                        g.setColour(NormaLookAndFeel::colour(t.solid_fill));
                        g.fillRect(punchRect.getRight() - kFocusW, punchRect.getY(),
                                   kFocusW, punchRect.getHeight());
                    }
                }
            }
        }
    }

    // Lower band: adaptive bar / beat ticks & tabular bar numbers, driven by the
    // tempo and signature map so mixed meters and tempo changes never drift.
    const auto barClip = g.getClipBounds().getIntersection(barStripRect);
    if (! barClip.isEmpty()) {
        const auto& sequence = edit->tempoSequence;
        const double startBeat = xToBeat(static_cast<float>(barClip.getX()) - kSpace32 - kSpace16);
        const double endBeat = std::max(startBeat, xToBeat(static_cast<float>(barClip.getRight()) + kBorderW));
        const auto ticks = tempoGrid::buildTicks(sequence, startBeat, endBeat + 1.0, 1.0);
        const double summaryBeatsPerBar = getTimeSigBeatsPerBar();
        const int barLabelStep = (pixelsPerBeat * summaryBeatsPerBar < static_cast<double>(kSpace32))
                                     ? 4
                                     : (pixelsPerBeat * summaryBeatsPerBar < static_cast<double>(kSpace48) ? 2 : 1);

        g.setFont(laf.makeFont(norma::core::text::label, true));
        for (const auto& tick : ticks) {
            const float x = beatToX(tick.beat);
            if (x < static_cast<float>(barClip.getX()) - kSpace32 - kSpace16
                || x > static_cast<float>(barClip.getRight()) + kBorderW)
                continue;

            if (tick.isBarStart) {
                g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(kAlphaBarTick));
                g.fillRect(x, static_cast<float>(barStripRect.getBottom()) - kTickBarH, kBorderW, kTickBarH);

                if (((tick.barNumber - 1) % barLabelStep) == 0) {
                    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
                    g.drawText(juce::String(tick.barNumber),
                               juce::Rectangle<int>(px(x + kSpace4),
                                                    barStripRect.getY() + px(kSpace2),
                                                    px(kSpace32),
                                                    px(kIconSm)),
                               juce::Justification::centredLeft);
                }
            } else if (pixelsPerBeat >= static_cast<double>(kSpace16)) {
                g.setColour(NormaLookAndFeel::colour(t.line_divider));
                g.fillRect(x, static_cast<float>(barStripRect.getBottom()) - kTickBeatH, kBorderW, kTickBeatH);
            }
        }
    }

    paintTempoAndSignatureLanes(g, tempoLaneRect, sigLaneRect);
}

void ArrangeTimelineComponent::paintTempoAndSignatureLanes(juce::Graphics& g,
                                                           juce::Rectangle<int> tempoLane,
                                                           juce::Rectangle<int> signatureLane)
{
    if (edit == nullptr || tempoLane.isEmpty() || signatureLane.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto& sequence = edit->tempoSequence;
    TempoMapController map(*edit);

    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRect(tempoLane);
    g.fillRect(signatureLane);

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(tempoLane.getX(), tempoLane.getY(), tempoLane.getWidth(), px(kBorderW));
    g.fillRect(signatureLane.getX(), signatureLane.getY(), signatureLane.getWidth(), px(kBorderW));

    // The lanes run under the track headers too: the names stand there, in line with the names of
    // the lanes below, and the chips stay in the timeline.
    const auto nameArea = [this](juce::Rectangle<int> lane) {
        return lane.withRight(timelineBounds.getX() - px(kSpace8)).withTrimmedLeft(px(kSpace12));
    };
    paintGlobalLaneLabel(g, laf, "Tempo", nameArea(tempoLane));
    paintGlobalLaneLabel(g, laf, "Time signature", nameArea(signatureLane));

    juce::Graphics::ScopedSaveState chipClip(g);
    g.reduceClipRegion(tempoLane.getUnion(signatureLane).withLeft(timelineBounds.getX()));

    g.setFont(laf.makeFont(norma::core::text::label, true));

    const double startBeat = std::max(0.0, scrollBeats);
    const double endBeat = scrollBeats + static_cast<double>(tempoLane.getWidth()) / std::max(1.0, pixelsPerBeat);

    auto drawChip = [&](double beat, const juce::String& text, bool isTempo, bool selected) {
        const float x = beatToX(beat);
        if (x < static_cast<float>(tempoLane.getX()) - kLaneChipMaxW
            || x > static_cast<float>(tempoLane.getRight()) + kLaneChipMaxW)
            return;

        auto lane = isTempo ? tempoLane : signatureLane;
        const float textW = juce::GlyphArrangement::getStringWidth(laf.makeFont(norma::core::text::label, true), text);
        const float chipW = std::min(kLaneChipMaxW,
                                     std::max(kLaneChipMinW, textW + kLaneChipPad * 2.0f));
        auto chip = juce::Rectangle<float>(x,
                                           static_cast<float>(lane.getY()) + (static_cast<float>(lane.getHeight()) - kLaneChipH) * 0.5f,
                                           chipW,
                                           kLaneChipH);

        g.setColour(NormaLookAndFeel::colour(selected ? t.accent_fill
                                                      : d.cycle));
        g.fillRoundedRectangle(chip, kRadiusXs);

        // Tempo and time signature are both time, so both wear the yellow.
        g.setColour(NormaLookAndFeel::colour(selected ? t.accent_onFill : t.solid_onFill));
        g.drawFittedText(text, chip.toNearestInt().reduced(px(kSpace2), 0),
                         juce::Justification::centredLeft, 1);

        // Bar-line flag so a change is readable at a glance.
        g.setColour(NormaLookAndFeel::colour(selected ? t.accent_text : t.text_tertiary));
        g.fillRect(x - kFocusW * 0.5f, static_cast<float>(lane.getY()),
                   kFocusW, static_cast<float>(lane.getHeight()));
    };

    const auto tempoPoints = map.getTempoPoints();
    for (const auto& point : tempoPoints) {
        if (point.startBeat < startBeat - kLaneLabelGap || point.startBeat > endBeat + kLaneLabelGap)
            continue;
        drawChip(point.startBeat,
                 juce::String(point.bpm, (std::abs(point.bpm - std::round(point.bpm)) < 0.05 ? 0 : 1)),
                 true,
                 dragMode == DragMode::tempoLaneMove && dragMapPointIndex == point.index);
    }

    const auto signaturePoints = map.getSignaturePoints();
    for (const auto& point : signaturePoints) {
        if (point.startBeat < startBeat - kLaneLabelGap || point.startBeat > endBeat + kLaneLabelGap)
            continue;
        drawChip(point.startBeat,
                 juce::String(point.numerator) + "/" + juce::String(point.denominator),
                 false,
                 dragMode == DragMode::signatureLaneMove && dragMapPointIndex == point.index);
    }

    // Drag ghost: where the change will land when the mouse is released.
    if ((dragMode == DragMode::tempoLaneMove || dragMode == DragMode::signatureLaneMove)
        && dragMapPointIndex >= 0) {
        const float gx = beatToX(snapBeat(dragCurrentBeat, false));
        const auto lane = (dragMode == DragMode::tempoLaneMove) ? tempoLane : signatureLane;
        g.setColour(NormaLookAndFeel::colour(t.accent_text));
        g.fillRect(gx - kFocusW * 0.5f, static_cast<float>(lane.getY()), kFocusW,
                   static_cast<float>(lane.getHeight()));

        const juce::String label = "Bar " + juce::String(tempoGrid::barNumberForBeat(sequence, dragCurrentBeat));
        g.setFont(laf.makeFont(norma::core::text::label, true));
        g.drawText(label,
                   juce::Rectangle<int>(px(gx + kSpace4), lane.getY(), px(kSpace48), lane.getHeight()),
                   juce::Justification::centredLeft);
    }
}

void ArrangeTimelineComponent::paintTrackHeaders(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const int divW = px(kBorderW);
    const int gap2 = px(kSpace2);
    const int gap4 = px(kSpace4);
    const int gap8 = px(kSpace8);
    const int ctrlSm = px(kControlSm);
    const int scrollY = px(static_cast<float>(verticalScrollPx));

    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    if (edit == nullptr)
        return;

    const auto headerClip = g.getClipBounds();
    const std::size_t rowCount = displayRows.size();
    for (std::size_t idx = 0; idx < rowCount; ++idx) {
        const auto& row = displayRows[idx];
        const int yLocal = row.yTop - scrollY;
        if (yLocal + row.height <= headerClip.getY() || yLocal >= headerClip.getBottom())
            continue;

        const int indent = row.depth * gap8;
        auto rowRect = juce::Rectangle<int>(0, yLocal, headerHost.getWidth(), row.height);

        if (row.kind == RowKind::arrangementLane) {
            g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
            g.fillRect(rowRect);
            g.setColour(NormaLookAndFeel::colour(d.cycle));
            g.fillRect(rowRect.getX(), rowRect.getY(), gap4, rowRect.getHeight());

            auto inner = rowRect.withTrimmedLeft(gap4).reduced(gap8, gap4);
            paintGlobalLaneLabel(g, laf, "Sections", inner.withTrimmedRight(ctrlSm + gap8));

            const auto addRect = getArrangementAddBounds().translated(0, -timelineBounds.getY());
            g.setColour(NormaLookAndFeel::colour(t.surface_raised));
            g.fillRoundedRectangle(addRect.toFloat(), kRadiusXs);
            g.setColour(NormaLookAndFeel::colour(t.text_secondary));
            g.setFont(laf.makeFont(norma::core::text::strong));
            g.drawFittedText("+", addRect, juce::Justification::centred, 1);
            continue;
        }

        auto* track = te::findTrackForID(*edit, row.trackId);
        if (track == nullptr)
            continue;

        const bool nextIsSelected = (idx + 1 < rowCount
                                     && displayRows[idx + 1].kind == RowKind::audioTrack
                                     && displayRows[idx + 1].audioTrackIndex == selectedTrackIndex);

        if (row.kind == RowKind::takeLane) {
            g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
            g.fillRect(rowRect);

            auto* audioTrack = dynamic_cast<te::AudioTrack*>(track);
            const auto folderOpt = (audioTrack != nullptr && controller != nullptr)
                                       ? controller->getTakeFolder(*audioTrack, row.takeFolderId)
                                       : std::nullopt;
            const auto takes = folderOpt.has_value()
                                   ? folderOpt->takes
                                   : std::vector<ProjectController::TakeInfo>{};
            const auto segs = folderOpt.has_value()
                                  ? folderOpt->compSegments
                                  : std::vector<ProjectController::CompSegment>{};

            bool isActiveInComp = (folderOpt.has_value() && folderOpt->activeTakeIndex == row.takeIndex);
            if (!isActiveInComp) {
                for (const auto& seg : segs) {
                    if (seg.takeIndex == row.takeIndex) {
                        isActiveInComp = true;
                        break;
                    }
                }
            }

            const std::uint32_t laneAccent = (folderOpt.has_value() && folderOpt->kind == ProjectController::TakeFolderKind::midi)
                                                 ? d.track_midi
                                                 : recordingColour(*audioTrack, d);
            g.setColour(NormaLookAndFeel::colour(isActiveInComp ? laneAccent : t.line_edge));
            g.fillRect(indent, yLocal, gap2, row.height);

            auto inner = rowRect.withTrimmedLeft(indent + gap8).reduced(gap4, gap4);
            auto badgeRect = inner.removeFromRight(px(kBadgeW + kSpace8)).withSizeKeepingCentre(px(kBadgeW + kSpace8), px(kIconLg));
            g.setColour(NormaLookAndFeel::colour(isActiveInComp ? t.accent_fill : t.surface_raised));
            g.fillRoundedRectangle(badgeRect.toFloat(), kRadiusXs);
            g.setColour(NormaLookAndFeel::colour(isActiveInComp ? t.accent_onFill : t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::label));
            g.drawFittedText(isActiveInComp ? "In use" : "Use", badgeRect, juce::Justification::centred, 1);

            const juce::String takeLabel = (row.takeIndex >= 0 && row.takeIndex < static_cast<int>(takes.size()))
                                               ? takes[static_cast<std::size_t>(row.takeIndex)].name
                                               : ("Take " + juce::String(row.takeIndex + 1));
            g.setColour(NormaLookAndFeel::colour(isActiveInComp ? t.text_primary : t.text_secondary));
            g.setFont(laf.makeFont(norma::core::text::label));
            text_fit::drawSingleLine(g, takeLabel, inner, juce::Justification::centredLeft, true);

            if (!nextIsSelected) {
                g.setColour(NormaLookAndFeel::colour(t.line_divider));
                g.fillRect(rowRect.getX(), rowRect.getBottom() - divW, rowRect.getWidth(), divW);
            }
            continue;
        }

        const bool isSelected = (row.kind == RowKind::audioTrack && row.audioTrackIndex == selectedTrackIndex);
        if (isSelected) {
            g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
            g.fillRect(rowRect);
            g.setColour(NormaLookAndFeel::colour(t.accent_fill));
            g.fillRect(rowRect.getX(), rowRect.getY(), px(norma::core::focus::width), rowRect.getHeight());
        }

        if (controller != nullptr && ! controller->isTrackPowered(*track)) {
            g.setColour(NormaLookAndFeel::colour(t.surface_sunken).withAlpha(kAlphaUnpoweredVeil));
            g.fillRect(rowRect);
        }

        const auto customColour = controller != nullptr ? controller->getTrackColour(*track, 0) : 0;
        const std::uint32_t stripeColor = customColour != 0 ? customColour : trackAccentColour(*track, d);
        g.setColour(NormaLookAndFeel::colour(stripeColor));
        g.fillRect(indent, yLocal, gap4, row.height);

        auto inner = rowRect.withTrimmedLeft(indent + gap4).reduced(gap8, gap4);

        if (row.kind == RowKind::audioTrack) {
            auto numberArea = inner.removeFromLeft(px(kSpace16));
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::label));
            g.drawFittedText(juce::String(row.audioTrackIndex + 1),
                             numberArea.withHeight(ctrlSm), juce::Justification::centred, 1);
        }
        auto topLine = inner.removeFromTop(ctrlSm);

        // The automation pills sit on the fader row when there is one; on a one-row header
        // they share the name line.
        const bool twoRows = row.height >= px(kTrackHeaderRowsH);
        auto* audioTrackForRow = dynamic_cast<te::AudioTrack*>(track);
        const bool playerTrack = audioTrackForRow != nullptr
                                 && komites::KomitesController::isPlayerTrack(*audioTrackForRow);
        auto* komitesHeader = playerTrack ? findKomitesFacts(*track) : nullptr;
        if (!twoRows && automationVisible && row.kind != RowKind::folderStack)
            topLine.removeFromRight(getAutomationModePillWidth() + gap4 + getAutomationScopePillWidth() + gap4);

        // The R I M S buttons and take buttons are components; reserve their bands so the
        // name and the quiet type text end where they begin.
        if (row.kind == RowKind::folderStack) {
            topLine.removeFromLeft(ctrlSm + gap4);
            topLine.removeFromRight(ctrlSm * 2 + gap4);
        } else {
            const int buttons = playerTrack ? 3 : 4; // a Magenta track has no I
            topLine.removeFromRight(ctrlSm * buttons + gap4 * (buttons - 1));
            auto* audioTrack = dynamic_cast<te::AudioTrack*>(track);
            const bool hasTakes = (audioTrack != nullptr && controller != nullptr && controller->hasTakeFolders(*audioTrack));
            if (audioTrack != nullptr && !twoRows)
                topLine.removeFromRight(takeControlsWidth(*audioTrack, hasTakes));
        }

        // Quiet type text: no box and no fill, just a small tertiary label before the buttons.
        // The chord lane is already called that.
        if (row.kind != RowKind::chordLane) {
            auto badge = trackTypeBadge(*track);
            const auto metaFont = laf.makeFont(norma::core::text::label);
            // The name comes first: the colour on the left already tells a recording from an instrument.
            if ((badge == "MIDI" || badge == "Audio")
                && text_fit::widthOf(laf.makeFont(norma::core::text::strong), track->getName())
                       > static_cast<float>(topLine.getWidth() - px(norma::core::space::s6) - gap4 * 2) - text_fit::widthOf(metaFont, badge))
                badge = {};
            const int badgeW = static_cast<int>(std::ceil(text_fit::widthOf(metaFont, badge)));
            topLine.removeFromRight(px(norma::core::space::s6));
            auto badgeArea = topLine.removeFromRight(badgeW + gap4);
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.setFont(metaFont);

            if (controller != nullptr && controller->isTrackProtected(*track)) {
                auto lockArea = badgeArea.removeFromLeft(px(kSpace16))
                                    .withSizeKeepingCentre(px(kIconSm), px(kIconSm));
                g.strokePath(makeKantusIconPath(KantusIcon::lock, lockArea.toFloat()),
                             juce::PathStrokeType(norma::core::border::width));
                badgeArea.removeFromLeft(gap2);
            }

            text_fit::drawSingleLine(g, badge, badgeArea, juce::Justification::centredRight, false);
        }

        // Clean track naming without redundant "1 � Audio 1" double-numbers.
        // The state word sits before the type badge and the R I M S buttons; on a narrow
        // header it moves to the meta row instead of crowding the name.
        juce::Rectangle<int> komitesBadgeArea;
        bool komitesBadgeOnMetaRow = false;
        juce::String komitesBadgeLabel;
        int komitesBadgeTextW = 0;

        // A look change can land between facts refreshes; rebuild once here so the header
        // never draws the old theme's font or widths.
        if (komitesHeader != nullptr
            && komitesHeader->badgeFontGeneration != komitesStyleGeneration) {
            komitesHeader->badgeFont = laf.makeFont(norma::core::text::label);
            komitesHeader->badgeLabelFull = komitesHeader->badge.full();
            komitesHeader->badgeLabelCompact = komitesHeader->badge.glyph;
            komitesHeader->badgeTextWidthFull = static_cast<int>(std::ceil(
                text_fit::widthOf(komitesHeader->badgeFont, komitesHeader->badgeLabelFull)));
            komitesHeader->badgeTextWidthCompact = static_cast<int>(std::ceil(
                text_fit::widthOf(komitesHeader->badgeFont, komitesHeader->badgeLabelCompact)));
            komitesHeader->badgeFontGeneration = komitesStyleGeneration;

            auto& p4 = arrangeP4Counters();
            if (p4.enabled)
                p4.komitesBadgeWidthMeasures += 2;
        }

        const auto komitesBadgeFont = komitesHeader != nullptr
                                          ? komitesHeader->badgeFont
                                          : laf.makeFont(norma::core::text::label);

        // Live or not is on the switch; only what it can't say has a word of its own.
        if (komitesHeader != nullptr && ! komitesHeader->badge.plain) {
            const bool wideBadge = headerHost.getWidth() >= px(kSpace48 * 4.5f);
            komitesBadgeLabel = wideBadge ? komitesHeader->badgeLabelFull
                                          : komitesHeader->badgeLabelCompact;
            komitesBadgeTextW = wideBadge ? komitesHeader->badgeTextWidthFull
                                          : komitesHeader->badgeTextWidthCompact;
            const int badgeW = komitesBadgeTextW + gap4;
            // The name keeps the top line whole: the state word moves to the meta row
            // whenever sharing the line would cut the name.
            const int nameW = static_cast<int>(std::ceil(text_fit::widthOf(
                                  laf.makeFont(norma::core::text::strong), track->getName()))) + gap4;
            const bool nameFitsBeside = topLine.getWidth() >= nameW + gap2 + badgeW;
            if (twoRows && ! nameFitsBeside) {
                komitesBadgeOnMetaRow = true;
            } else if (topLine.getWidth() >= badgeW + px(kSpace24)) {
                topLine.removeFromRight(gap2);
                komitesBadgeArea = topLine.removeFromRight(badgeW);
            } else if (twoRows) {
                komitesBadgeOnMetaRow = true;
            }
        }

        g.setColour(NormaLookAndFeel::colour(isSelected ? t.text_primary : t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::strong));

        if (row.kind == RowKind::chordLane) {
            paintGlobalLaneLabel(g, laf, "Chords", topLine.withTrimmedRight(gap4 + ctrlSm));
            const auto addRect = getChordAddBounds().translated(0, -timelineBounds.getY());
            g.setColour(NormaLookAndFeel::colour(t.surface_raised));
            g.fillRoundedRectangle(addRect.toFloat(), kRadiusXs);
            g.setColour(NormaLookAndFeel::colour(t.text_secondary));
            g.setFont(laf.makeFont(norma::core::text::strong));
            g.drawFittedText("+", addRect, juce::Justification::centred, 1);
        } else
            text_fit::drawSingleLine(g, track->getName(), topLine.withTrimmedRight(gap4),
                                     juce::Justification::centredLeft, true);

        if (komitesHeader != nullptr && twoRows) {
            inner.removeFromTop(gap2);
            auto metaLine = inner.removeFromTop(ctrlSm);

            if (automationVisible)
                metaLine.removeFromRight(getAutomationModePillWidth() + gap4 + getAutomationScopePillWidth() + gap4);

            const bool rowHasTakes = controller != nullptr && audioTrackForRow != nullptr
                                     && controller->hasTakeFolders(*audioTrackForRow);
            if (audioTrackForRow != nullptr)
                metaLine.removeFromRight(takeControlsWidth(*audioTrackForRow, rowHasTakes) + gap4);

            if (komitesBadgeOnMetaRow) {
                const int badgeW = komitesBadgeTextW + gap4;
                komitesBadgeArea = metaLine.removeFromRight(juce::jmin(badgeW, metaLine.getWidth()));
                metaLine.removeFromRight(gap4);
            }

            const auto glyphs = komitesHeader->roleGlyphs;
            const int roleBox = px(kControlSm * 0.75f);
            const auto glyphFont = laf.makeFont(norma::core::text::label);
            bool drewGlyph = false;

            for (int i = 0; i < glyphs.size(); ++i) {
                if (metaLine.getWidth() < roleBox)
                    break;

                if (drewGlyph)
                    metaLine.removeFromLeft(gap2);

                drewGlyph = true;
                auto box = metaLine.removeFromLeft(roleBox).withSizeKeepingCentre(roleBox, roleBox);
                const auto playerColour = NormaLookAndFeel::colour(d.track_player);
                g.setColour(playerColour.withAlpha(0.16f));
                g.fillRoundedRectangle(box.toFloat(), kRadiusSm);
                g.setColour(playerColour.withAlpha(0.65f));
                g.drawRoundedRectangle(box.toFloat(), kRadiusSm, kBorderW);
                g.setColour(playerColour);
                g.setFont(glyphFont);
                g.drawFittedText(glyphs[i], box, juce::Justification::centred, 1);
            }

            if (drewGlyph)
                metaLine.removeFromLeft(px(kSpace6));

            g.setColour(NormaLookAndFeel::colour(t.text_secondary));
            g.setFont(laf.makeFont(norma::core::text::label));
            if (! komitesHeader->styleLine.equalsIgnoreCase(track->getName())) // a new player is named after it
                text_fit::drawSingleLine(g, komitesHeader->styleLine, metaLine,
                                         juce::Justification::centredLeft, true);
        }

        if (komitesHeader != nullptr && !komitesBadgeArea.isEmpty()) {
            const auto toneColour = komitesToneColour(komitesHeader->badge.tone);
            const int pillH = juce::jmin(komitesBadgeArea.getHeight(),
                                         juce::jmax(px(kControlSm * 0.72f),
                                                    static_cast<int>(std::ceil(komitesBadgeFont.getHeight())) + px(kSpace2)));
            const auto pillRect = komitesBadgeArea.withSizeKeepingCentre(komitesBadgeArea.getWidth(), pillH).toFloat();
            g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
            g.fillRoundedRectangle(pillRect, norma::core::radius::xs);
            g.setColour(komitesHeader->badge.tone == komites::ui::Tone::neutral
                            ? NormaLookAndFeel::colour(t.line_divider)
                            : toneColour.withAlpha(0.35f));
            g.drawRoundedRectangle(pillRect, norma::core::radius::xs, kBorderW);
            g.setColour(toneColour);
            g.setFont(komitesBadgeFont);
            g.drawFittedText(komitesBadgeLabel, komitesBadgeArea, juce::Justification::centred, 1);
            komitesHeader->badgeBounds = komitesBadgeArea;
        }

        if (row.kind == RowKind::audioTrack) {
            // The level now rides inside the volume fader, so a stopped transport shows
            // only the fader track and there is no separate meter row.
            float peakL = 0.0f;
            float peakR = 0.0f;
            bool foundBinding = false;
            for (const auto& b : meterBindings) {
                if (b.trackId == row.trackId) {
                    peakL = std::max(b.peakL, peakToMeterNormalized(b.inputPeak));
                    peakR = std::max(b.peakR, peakToMeterNormalized(b.inputPeak));
                    foundBinding = true;
                    break;
                }
            }
            if (!foundBinding && row.audioTrackIndex >= 0 && row.audioTrackIndex < static_cast<int>(trackPeaks.size())) {
                peakL = peakR = peakToMeterNormalized(trackPeaks[static_cast<std::size_t>(row.audioTrackIndex)]);
            }

            for (auto* hw : headerWidgets) {
                if (hw != nullptr && hw->trackId == row.trackId) {
                    hw->volumeSlider.setMeterLevel(std::max(peakL, peakR));
                    break;
                }
            }

            if (automationVisible) {
                AutomationController automation(*edit);
                const auto mode = automation.getTrackMode(*track);
                const auto modeRect = getAutomationModePillBounds(rowRect);
                const auto scopeRect = getAutomationScopePillBounds(rowRect);

                const std::uint32_t modeAccent = mode == AutomationController::Mode::off ? t.text_tertiary
                                                   : mode == AutomationController::Mode::read ? d.track_audio
                                                   : d.record; // Touch, Latch and Write all record moves
                const auto pillFont = laf.makeFont(norma::core::text::label);
                const juce::String modeText = automationModePillLabel(mode, pillFont, modeRect.getWidth() - px(kSpace4));

                g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
                g.fillRoundedRectangle(modeRect.toFloat(), kRadiusXs);
                g.setColour(NormaLookAndFeel::colour(modeAccent));
                g.setFont(pillFont);
                g.drawFittedText(modeText, modeRect, juce::Justification::centred, 1);

                g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
                g.fillRoundedRectangle(scopeRect.toFloat(), kRadiusXs);
                g.setColour(NormaLookAndFeel::colour(automationScope == AutomationScope::region ? t.accent_text
                                                                                               : t.text_secondary));
                g.setFont(pillFont);
                g.drawFittedText(automationScopeName(automationScope == AutomationScope::region),
                                 scopeRect, juce::Justification::centred, 1);
            }
        }

        // Bottom row divider (suppressed around selected row, NRM-LAY-011)
        if (!isSelected && !nextIsSelected) {
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.fillRect(rowRect.getX(), rowRect.getBottom() - divW, rowRect.getWidth(), divW);
        }
    }
}

void ArrangeTimelineComponent::paintTimelineCanvas(juce::Graphics& g)
{
    if (timelineBounds.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();

    juce::Graphics::ScopedSaveState canvasClip(g);
    g.reduceClipRegion(timelineBounds);

    if (edit == nullptr)
        return;

    const int scrollY = px(static_cast<float>(verticalScrollPx));
    const std::size_t rowCount = displayRows.size();

    auto laneRectForRow = [&](const DisplayRow& row) {
        return juce::Rectangle<int>(timelineBounds.getX(),
                                    timelineBounds.getY() + row.yTop - scrollY,
                                    timelineBounds.getWidth(),
                                    row.height);
    };
    auto rowIsVisible = [&](const DisplayRow& row) {
        const int yScreen = timelineBounds.getY() + row.yTop - scrollY;
        return !(yScreen + row.height < timelineBounds.getY() || yScreen > timelineBounds.getBottom());
    };

    // Lane bases first. Every row shares the same surface_base, so the bar
    // shading below reads identically on the marker lane, every track lane and
    // the empty canvas under the tracks.
    for (const auto& row : displayRows) {
        if (rowIsVisible(row))
            paintTrackLaneBackground(g, row, laneRectForRow(row));
    }

    // Subtle alternating bar shading + vertical bar/beat gridlines driven by the
    // tempo and signature map (mixed meters keep correct bar widths). The zebra
    // is painted over every lane base so no row can swallow it.
    const auto gridClip = g.getClipBounds().getIntersection(timelineBounds);
    if (! gridClip.isEmpty()) {
        const auto& sequence = edit->tempoSequence;
        const double firstVisibleBeat = xToBeat(static_cast<float>(gridClip.getX()) - kBorderW - 1.0f);
        const double lastVisibleBeat = std::max(firstVisibleBeat,
                                                xToBeat(static_cast<float>(gridClip.getRight()) + kBorderW + 1.0f));

        for (const auto& span : tempoGrid::shadedBarSpans(sequence, firstVisibleBeat, lastVisibleBeat + 1.0)) {
            const float x1 = beatToX(span.startBeat);
            const float x2 = beatToX(span.endBeat);
            g.setColour(NormaLookAndFeel::colour(d.barShade));
            g.fillRect(x1, static_cast<float>(gridClip.getY()), x2 - x1,
                       static_cast<float>(gridClip.getHeight()));
        }

        const auto ticks = tempoGrid::buildTicks(sequence, firstVisibleBeat, lastVisibleBeat + 1.0, 1.0);

        // Bars carry the structure in line_divider; beats are a half-step toward the lane
        // surface and appear only when they are at least s12 apart.
        const auto barGridColour = NormaLookAndFeel::colour(t.line_divider);
        const auto beatGridColour = barGridColour.interpolatedWith(
            NormaLookAndFeel::colour(t.surface_base), 0.5f);

        for (const auto& tick : ticks) {
            const float x = beatToX(tick.beat);
            if (x < static_cast<float>(gridClip.getX()) - kBorderW - 1.0f
                || x > static_cast<float>(gridClip.getRight()) + kBorderW)
                continue;
            if (!tick.isBarStart && pixelsPerBeat < static_cast<double>(kSpace12))
                continue;
            g.setColour(tick.isBarStart ? barGridColour : beatGridColour);
            g.fillRect(x, static_cast<float>(gridClip.getY()), kBorderW,
                       static_cast<float>(gridClip.getHeight()));
        }
    }

    const auto leadIns = LeadIns::places(*edit); // once for all the rows

    // Row content and dividers sit above the zebra, so clips and marker chips
    // stay crisp while the lane backgrounds keep alternating.
    for (std::size_t idx = 0; idx < rowCount; ++idx) {
        const auto& row = displayRows[idx];
        if (!rowIsVisible(row))
            continue;

        const auto laneRect = laneRectForRow(row);

        if (row.kind == RowKind::arrangementLane) {
            paintTrackLaneDivider(g, laneRect);
            paintArrangementLane(g, laneRect);
            paintMarkerFlags(g, laneRect);
            continue;
        }

        auto* track = te::findTrackForID(*edit, row.trackId);
        if (track == nullptr)
            continue;

        const bool isSelected = (row.kind == RowKind::audioTrack && row.audioTrackIndex == selectedTrackIndex);
        const bool nextIsSelected = (idx + 1 < rowCount
                                     && displayRows[idx + 1].kind == RowKind::audioTrack
                                     && displayRows[idx + 1].audioTrackIndex == selectedTrackIndex);

        if (!isSelected && !nextIsSelected)
            paintTrackLaneDivider(g, laneRect);

        if (row.kind == RowKind::chordLane) {
            if (dynamic_cast<te::ChordTrack*>(track) != nullptr)
                paintChordLane(g, laneRect);
            continue;
        }

        if (row.kind == RowKind::takeLane) {
            if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(track))
                paintTakeLane(g, *audioTrack, row.takeFolderId, row.takeIndex, laneRect);
            continue;
        }

        if (row.kind == RowKind::folderStack) {
            if (automationVisible)
                paintAutomationOverlay(g, *track, laneRect);
            continue;
        }

        if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(track)) {
            const std::uint32_t col = trackAccentColour(*audioTrack, d);
            for (auto* clip : audioTrack->getClips()) {
                if (clip == nullptr || static_cast<bool>(clip->state.getProperty("kantusTakeCompClip", false)))
                    continue;
                const bool sel = isClipSelected(clip->itemID);
                if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip))
                    paintAudioClip(g, *waveClip, laneRect, col, sel);
                else if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip))
                    paintMidiClip(g, *midiClip, laneRect, col, sel);
            }

            if (controller != nullptr && controller->hasTakeFolders(*audioTrack))
                paintTakeFolderComposite(g, *audioTrack, laneRect);

            paintSilentSections(g, *audioTrack, laneRect);

            // Regions that make no sound now lose their ink: by M, by another track's S, or because
            // a live player records over its takes. Otherwise a live player's takes are heard.
            const bool playsOverTakes = edit->getTransport().isRecording() && controller != nullptr
                                        && controller->isTrackArmed(*audioTrack)
                                        && komites::KomitesController::isPlayerTrack(*audioTrack) && isTrackMonitoring(*audioTrack);
            if (audioTrack->isMuted(true) || playsOverTakes
                || (edit->areAnyTracksSolo() && ! audioTrack->isSolo(true) && ! audioTrack->isSoloIsolate(true))) {
                g.setColour(NormaLookAndFeel::colour(t.surface_base).withAlpha(kAlphaSilentTrackVeil));
                g.fillRect(laneRect);
            }
            paintLeadInStops(g, leadIns, *audioTrack, laneRect);

            paintLaneNotes(g, *audioTrack, laneRect);
            paintLiveRecordingClip(g, *audioTrack, laneRect);
            paintKomitesCapturingPass(g, *audioTrack, laneRect);

            if (automationVisible)
                paintAutomationOverlay(g, *audioTrack, laneRect);
        }
    }

    // Marquee range or single-click vertical hairline overlay (single or multi-track)
    if (hasMarqueeRange) {
        int firstY = -1;
        int lastBottom = -1;
        for (const auto& row : displayRows) {
            if (rowHasClips(row) && isTrackInMarquee(row.audioTrackIndex, row.trackId)) {
                const int yScreen = timelineBounds.getY() + row.yTop - scrollY;
                if (firstY < 0)
                    firstY = yScreen;
                lastBottom = yScreen + row.height;
            }
        }
        if (firstY >= 0 && lastBottom > firstY) {
            const float spanH = static_cast<float>(lastBottom - firstY);
            if (marqueeEndBeat > marqueeStartBeat + kBeatEpsilon) {
                const float x1 = beatToX(marqueeStartBeat);
                const float x2 = beatToX(marqueeEndBeat);
                const auto mRect = juce::Rectangle<float>(x1,
                                                          static_cast<float>(firstY),
                                                          std::max(kMinClipPx, x2 - x1),
                                                          spanH);
                g.setColour(NormaLookAndFeel::colour(t.accent_fill).withAlpha(kAlphaMarqueeFill));
                g.fillRect(mRect);
                g.setColour(NormaLookAndFeel::colour(t.accent_text));
                g.drawRect(mRect, kBorderW);
            } else {
                const float hx = beatToX(marqueeStartBeat);
                g.setColour(NormaLookAndFeel::colour(t.accent_text));
                g.fillRect(hx - kFocusW * 0.5f,
                           static_cast<float>(firstY),
                           kFocusW,
                           spanH);
            }
        }
    }

    // Scissors hover vertical split preview line
    if (dragMode == DragMode::none && hoverTarget == HoverTarget::scissorsTool && hoverClipId.isValid()) {
        if (auto* clip = te::findClipForID(*edit, hoverClipId)) {
            if (auto* tr = clip->getTrack()) {
                for (const auto& row : displayRows) {
                    if (rowHasClips(row) && row.trackId == tr->itemID) {
                        const int yScreen = timelineBounds.getY() + row.yTop - scrollY;
                        const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(), yScreen, timelineBounds.getWidth(), row.height);
                        const auto clipRect = getClipRect(*clip, laneRect);
                        const float sx = beatToX(hoverSnapBeat);
                        if (sx > static_cast<float>(clipRect.getX()) && sx < static_cast<float>(clipRect.getRight())) {
                            g.setColour(NormaLookAndFeel::colour(t.line_ring));
                            g.fillRect(sx - kFocusW * 0.5f,
                                       static_cast<float>(clipRect.getY()),
                                       kFocusW,
                                       static_cast<float>(clipRect.getHeight()));
                        }
                        break;
                    }
                }
            }
        }
    }

    // Rubber-band multi-clip selection box
    if (dragMode == DragMode::rubberBandSelect) {
        const auto box = juce::Rectangle<int>::leftTopRightBottom(
            std::min(dragStartPos.x, dragCurrentPos.x),
            std::min(dragStartPos.y, dragCurrentPos.y),
            std::max(dragStartPos.x, dragCurrentPos.x),
            std::max(dragStartPos.y, dragCurrentPos.y));
        g.setColour(NormaLookAndFeel::colour(t.accent_fill).withAlpha(kAlphaMarqueeFill));
        g.fillRoundedRectangle(box.toFloat(), kRadiusXs);
        g.setColour(NormaLookAndFeel::colour(t.accent_text));
        g.drawRoundedRectangle(box.toFloat(), kRadiusXs, kBorderW);
    }

    paintUiHighlight(g);
}

void ArrangeTimelineComponent::paintUiHighlight(juce::Graphics& g)
{
    if (! uiHighlightActive || uiHighlightEndBeat <= uiHighlightStartBeat || edit == nullptr)
        return;

    const auto& t = laf.theme();
    const int scrollY = px(static_cast<float>(verticalScrollPx));
    juce::Rectangle<float> highlight;

    for (const auto& row : displayRows) {
        if (row.kind != RowKind::audioTrack)
            continue;

        if (uiHighlightTrackId.isNotEmpty() && row.trackId.toString() != uiHighlightTrackId)
            continue;

        const int yScreen = timelineBounds.getY() + row.yTop - scrollY;
        highlight = { beatToX(uiHighlightStartBeat), static_cast<float>(yScreen),
                      std::max(kMinClipPx, beatToX(uiHighlightEndBeat) - beatToX(uiHighlightStartBeat)),
                      static_cast<float>(row.height) };
        break;
    }

    if (highlight.isEmpty())
        return;

    highlight = highlight.getIntersection(timelineBounds.toFloat());

    if (highlight.isEmpty())
        return;

    g.setColour(NormaLookAndFeel::colour(t.line_ring).withAlpha(kAlphaMarqueeFill));
    g.fillRoundedRectangle(highlight, kRadiusSm);
    g.setColour(NormaLookAndFeel::colour(t.accent_text));
    g.drawRoundedRectangle(highlight.reduced(kBorderW * 0.5f), kRadiusSm, kFocusW);

    if (uiHighlightLabel.isNotEmpty()) {
        auto pill = juce::Rectangle<float>(highlight.getX() + kSpace4,
                                           highlight.getY() + kSpace4,
                                           std::min(highlight.getWidth() - kSpace8,
                                                    static_cast<float>(px(kAutoDbPillW * 2))),
                                           static_cast<float>(px(kIconLg)));
        g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
        g.fillRoundedRectangle(pill, kRadiusSm);
        g.setColour(NormaLookAndFeel::colour(t.accent_text));
        g.setFont(laf.makeFont(norma::core::text::label, true));
        g.drawFittedText(uiHighlightLabel, pill.toNearestInt().reduced(px(kSpace4), 0),
                         juce::Justification::centredLeft, 1);
    }
}

void ArrangeTimelineComponent::paintTrackLaneBackground(juce::Graphics& g,
                                                        const DisplayRow& row,
                                                        juce::Rectangle<int> laneRect)
{
    const auto& t = laf.theme();

    // Track lanes and the marker lane share the surface_base behind the canvas,
    // so the bar zebra reads the same on all of them. Take lanes keep a
    // translucent recess because the zebra still shows through it.
    if (row.kind == RowKind::takeLane) {
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken).withAlpha(kAlphaTakeLaneRecess));
        g.fillRect(laneRect);
    } else if (row.kind == RowKind::audioTrack && row.audioTrackIndex == selectedTrackIndex) {
        g.setColour(NormaLookAndFeel::colour(t.state_hover));
        g.fillRect(laneRect);
    }
}

void ArrangeTimelineComponent::paintTrackLaneDivider(juce::Graphics& g, juce::Rectangle<int> laneRect)
{
    const auto& t = laf.theme();
    const int divW = px(kBorderW);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(laneRect.getX(), laneRect.getBottom() - divW, laneRect.getWidth(), divW);
}

void ArrangeTimelineComponent::setAurisMarks(std::map<juce::String, RegionMark> marks)
{
    if (marks == aurisMarks)
        return;

    aurisMarks = std::move(marks);
    repaint();
}

void ArrangeTimelineComponent::setLaneNotes(std::vector<LaneNote> notes)
{
    if (notes == laneNotes)
        return;

    laneNotes = std::move(notes);
    repaint(timelineBounds);
}

juce::Rectangle<int> ArrangeTimelineComponent::laneNoteBars(const LaneNote& note, juce::Rectangle<int> laneRect) const
{
    const int left = px(beatToX(note.startBeat)), right = px(beatToX(note.endBeat));
    return juce::Rectangle<int>::leftTopRightBottom(left, laneRect.getY() + px(kSpace4), std::max(left + px(kSpace12), right),
                                                    laneRect.getBottom() - px(kSpace4));
}

/** At the lower left of the bars, as far as they are on screen: the name of a region is above. */
juce::Rectangle<int> ArrangeTimelineComponent::laneNoteLabel(const LaneNote& note, juce::Rectangle<int> laneRect) const
{
    const auto visible = laneNoteBars(note, laneRect).getIntersection(timelineBounds);
    const int width = juce::GlyphArrangement::getStringWidthInt(laf.makeFont(norma::core::text::label), note.text) + px(kSpace12);
    const int height = std::min(px(kSpace20), visible.getHeight());

    if (visible.getWidth() < px(kSpace24))
        return {};

    return { visible.getX() + px(kSpace4), visible.getBottom() - height - px(kSpace4), std::min(width, visible.getWidth() - px(kSpace8)), height };
}

juce::Rectangle<int> ArrangeTimelineComponent::getLaneNoteLabelBounds(const LaneNote& note) const
{
    if (edit != nullptr) {
        const auto tracks = te::getAudioTracks(*edit);

        for (int i = 0; i < tracks.size(); ++i)
            if (tracks[i]->itemID.toString() == note.trackId)
                if (const auto lane = getTrackLaneBounds(i); ! lane.isEmpty())
                    return laneNoteLabel(note, lane);
    }

    return {};
}

const LaneNote* ArrangeTimelineComponent::findLaneNoteAt(juce::Point<int> pos) const
{
    if (! timelineBounds.contains(pos))
        return nullptr;

    for (const auto& note : laneNotes)
        if (getLaneNoteLabelBounds(note).contains(pos))
            return &note;

    return nullptr;
}

void ArrangeTimelineComponent::paintLaneNotes(juce::Graphics& g, te::AudioTrack& track, juce::Rectangle<int> laneRect)
{
    const auto trackId = track.itemID.toString();
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto ink = NormaLookAndFeel::colour(d.track_player);

    for (const auto& note : laneNotes) {
        if (note.trackId != trackId)
            continue;

        const auto bars = laneNoteBars(note, laneRect);

        if (! bars.intersects(timelineBounds))
            continue;

        const auto barsF = bars.toFloat();

        if (note.kind == LaneNote::Kind::writing) {
            // The part fills up from the left while it is written.
            g.setColour(ink.withAlpha(kAlphaTakeDim));
            g.fillRoundedRectangle(barsF, kRadiusSm);

            if (note.progress > 0.0) {
                juce::Graphics::ScopedSaveState done(g);
                g.reduceClipRegion(bars.withWidth(juce::roundToInt(bars.getWidth() * juce::jlimit(0.0, 1.0, note.progress))));
                g.setColour(ink.withAlpha(kAlphaTakeActive));
                g.fillRoundedRectangle(barsF, kRadiusSm);
            }

            juce::Path border, dashed;
            border.addRoundedRectangle(barsF.reduced(kBorderW * 0.5f), kRadiusSm);
            const float dashes[2] = { kSpace4, kSpace4 };
            juce::PathStrokeType(kBorderW).createDashedStroke(dashed, border, dashes, 2);
            g.setColour(ink);
            g.fillPath(dashed);
        } else {
            // Slanted lines over a dimmed region: still there, no longer right.
            juce::Graphics::ScopedSaveState clip(g);
            g.reduceClipRegion(bars.getIntersection(timelineBounds));
            g.setColour(NormaLookAndFeel::colour(t.surface_base).withAlpha(kAlphaMutedFill));
            g.fillRect(bars);
            g.setColour(ink.withAlpha(kAlphaBarGrid));

            const int height = bars.getHeight(), step = px(kSpace12);
            const int first = std::max(bars.getX() - height, timelineBounds.getX() - height);
            for (int x = first - (first - bars.getX()) % step; x < std::min(bars.getRight(), timelineBounds.getRight()); x += step)
                g.drawLine(static_cast<float>(x), barsF.getBottom(), static_cast<float>(x + height), barsF.getY(), kFocusW);

            g.setColour(ink);
            g.drawRoundedRectangle(barsF.reduced(kBorderW * 0.5f), kRadiusSm, kBorderW);
        }

        const auto label = laneNoteLabel(note, laneRect);
        if (label.isEmpty())
            continue;

        g.setColour(NormaLookAndFeel::colour(note.kind == LaneNote::Kind::writing ? t.surface_overlay : d.ai_fill));
        g.fillRoundedRectangle(label.toFloat(), kRadiusXs);
        g.setColour(NormaLookAndFeel::colour(note.kind == LaneNote::Kind::writing ? t.text_primary : d.ai_onFill));
        g.setFont(laf.makeFont(norma::core::text::label));
        text_fit::drawSingleLine(g, note.text, label.reduced(px(kSpace6), 0), juce::Justification::centredLeft, true);
    }
}

std::vector<juce::Rectangle<int>> ArrangeTimelineComponent::getSilentLabelBounds(te::AudioTrack& track, juce::Rectangle<int> laneRect) const
{
    std::vector<juce::Rectangle<int>> labels;
    const auto* facts = findKomitesFacts(track);
    if (facts == nullptr || facts->silentSections.empty())
        return labels;

    const int width = static_cast<int>(std::ceil(text_fit::widthOf(laf.makeFont(norma::core::text::label), kSilentWord)));

    for (const auto& [startBeat, endBeat] : facts->silentSections) {
        // The word stays in sight while its section does.
        const int left = std::max(juce::roundToInt(beatToX(startBeat)), timelineBounds.getX()) + px(kSpace8);
        const int right = std::min(juce::roundToInt(beatToX(endBeat)), timelineBounds.getRight()) - px(kSpace8);
        const juce::Rectangle<int> label(left, laneRect.getY(), width, laneRect.getHeight());

        if (label.getRight() > right)
            continue;

        const double labelStart = xToBeat(static_cast<float>(label.getX())), labelEnd = xToBeat(static_cast<float>(label.getRight()));
        const auto& clips = track.getClips();
        if (std::none_of(clips.begin(), clips.end(), [&](const te::Clip* clip) {
                const auto span = clip->getEditTimeRange();
                const auto& sequence = track.edit.tempoSequence;
                return sequence.toBeats(span.getStart()).inBeats() < labelEnd && sequence.toBeats(span.getEnd()).inBeats() > labelStart;
            }))
            labels.push_back(label);
    }

    return labels;
}

void ArrangeTimelineComponent::paintSilentSections(juce::Graphics& g, te::AudioTrack& track, juce::Rectangle<int> laneRect)
{
    const auto labels = getSilentLabelBounds(track, laneRect);
    if (labels.empty())
        return;

    g.setColour(NormaLookAndFeel::colour(laf.theme().text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    for (const auto& label : labels)
        g.drawText(kSilentWord, label, juce::Justification::centredLeft, false);
}

void ArrangeTimelineComponent::setCycleRange(double startBeat, double endBeat)
{
    applyCycleRangeBeats(startBeat, endBeat, true);
    repaint();
}

void ArrangeTimelineComponent::paintAurisMark(juce::Graphics& g, const juce::String& regionId,
                                              juce::Rectangle<int> regionRect) const
{
    const auto mark = aurisMarks.find(regionId);

    if (mark == aurisMarks.end() || mark->second == RegionMark::none)
        return;

    const auto& d = laf.daw();
    g.setColour(NormaLookAndFeel::colour(d.track_player));
    g.drawRoundedRectangle(regionRect.toFloat().reduced(kFocusW * 0.5f), kRadiusSm, kFocusW);

    const auto font = laf.makeFont(norma::core::text::label);
    const juce::String word = mark->second == RegionMark::isNew     ? "New"
                              : mark->second == RegionMark::newTake ? "New take"
                                                                    : "Changed";
    const int width = juce::GlyphArrangement::getStringWidthInt(font, word) + px(kSpace12);

    // In the corner that is on screen, and not at all when the region is too short for it.
    const auto visible = regionRect.getIntersection(timelineBounds);
    if (visible.getWidth() < width + px(kSpace8))
        return;

    const auto badge = juce::Rectangle<int>(visible.getRight() - width - px(kSpace4), regionRect.getY() + px(kSpace2),
                                            width, px(kClipHeaderH) - px(kSpace2));
    g.setColour(NormaLookAndFeel::colour(d.ai_fill));
    g.fillRoundedRectangle(badge.toFloat(), kRadiusXs);
    g.setColour(NormaLookAndFeel::colour(d.ai_onFill));
    g.setFont(font);
    g.drawText(word, badge, juce::Justification::centred, false);
}

void ArrangeTimelineComponent::paintAudioClip(juce::Graphics& g,
                                              te::WaveAudioClip& clip,
                                              juce::Rectangle<int> laneRect,
                                              std::uint32_t trackColor,
                                              bool selected)
{
    const auto clipRect = getClipRect(clip, laneRect);
    if (clipRect.getRight() < timelineBounds.getX() || clipRect.getX() > timelineBounds.getRight())
        return;

    // Cull to the region being repainted, so a playhead strip never walks every clip
    // (plan 22 item E-02).
    if (!clipRect.intersects(g.getClipBounds()))
        return;

    const auto& t = laf.theme();
    const auto clipF = clipRect.toFloat();
    const bool muted = clip.isMuted();
    const auto baseCol = muted ? NormaLookAndFeel::colour(t.surface_raised) : NormaLookAndFeel::colour(trackColor);
    const auto waveCol = muted ? NormaLookAndFeel::colour(t.text_tertiary).withAlpha(kAlphaMutedWave)
                               : baseCol.withAlpha(kAlphaWaveform);

    g.setColour(baseCol.withAlpha(muted ? kAlphaMutedFill
                                        : kAlphaRegionFill + (selected ? kAlphaSelectedLift : 0.0f)));
    g.fillRoundedRectangle(clipF, kRadiusSm);

    // The name sits on the region's own ink; only a muted region gets a separate name row.
    const auto headerF = clipF.withHeight(std::min(kClipHeaderH, clipF.getHeight()));
    if (muted) {
        g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
        g.fillPath(makeTopRoundedRect(headerF, kRadiusSm));
    }

    g.setColour(NormaLookAndFeel::colour(muted ? t.text_tertiary : t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::label));
    juce::String title = clip.getName();
    if (clip.isLooping())
        title += middotSep() + "Loop";
    if (muted)
        title += " (muted)";
    text_fit::drawSingleLine(g, title,
                             headerF.toNearestInt().reduced(px(kSpace6), 0),
                             juce::Justification::centredLeft, true);

    // Real AudioThumbnail waveform rendering inside clip body
    auto body = clipRect.withTrimmedTop(px(kClipHeaderH)).reduced(px(kSpace2), px(kSpace4));
    if (!body.isEmpty()) {
        juce::Graphics::ScopedSaveState bodyClip(g);
        g.reduceClipRegion(body);

        const juce::File srcFile = clip.getOriginalFile();
        auto* thumb = getOrCreateThumbnail(srcFile);
        const auto pos = clip.getPosition();
        const double clipLenSec = std::max(0.0, pos.getLength().inSeconds());

        if (thumb != nullptr && thumb->getTotalLength() > 0.0 && clipLenSec > 0.0) {
            g.setColour(waveCol);
            if (clip.isLooping() && clip.getLoopLength().inSeconds() > 0.0) {
                const double loopStartSec = clip.getLoopStart().inSeconds();
                const double loopLenSec = clip.getLoopLength().inSeconds();
                double elapsed = 0.0;
                int iterations = 0;
                const auto clipBounds = g.getClipBounds();
                const int divW = px(kBorderW);
                while (elapsed < clipLenSec && iterations < kMaxLoopDrawIterations) {
                    const double segLen = std::min(loopLenSec, clipLenSec - elapsed);
                    const int x0 = body.getX() + px(static_cast<float>((elapsed / clipLenSec) * body.getWidth()));
                    const int x1 = body.getX() + px(static_cast<float>(((elapsed + segLen) / clipLenSec) * body.getWidth()));
                    auto segRect = juce::Rectangle<int>(x0, body.getY(), std::max(1, x1 - x0), body.getHeight());
                    if (clipBounds.intersects(segRect.expanded(divW, 0))) {
                        thumb->drawChannels(g, segRect, loopStartSec, loopStartSec + segLen, kDefaultThumbVerticalZoom);
                        if (elapsed > 0.0) {
                            g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(kAlphaEdgeLine));
                            g.fillRect(x0, body.getY(), divW, body.getHeight());
                            g.setColour(waveCol);
                        }
                    }
                    elapsed += loopLenSec;
                    ++iterations;
                }
            } else {
                const double srcStart = std::max(0.0, pos.getOffset().inSeconds());
                const double srcEnd = srcStart + clipLenSec * std::max(0.01, clip.getSpeedRatio());
                thumb->drawChannels(g, body, srcStart, srcEnd, kDefaultThumbVerticalZoom);
            }
        } else {
            paintWithoutWaveform(g, body, srcFile, waveCol.withAlpha(kAlphaWaveCentreLine));
        }

        // Fade-in / fade-out visual ramps
        const double fadeInSec = clip.getFadeIn().inSeconds();
        const double fadeOutSec = clip.getFadeOut().inSeconds();
        if (clipLenSec > 0.0) {
            if (fadeInSec > 0.001) {
                const float fadeW = std::min(static_cast<float>(body.getWidth()),
                                             static_cast<float>((fadeInSec / clipLenSec) * body.getWidth()));
                juce::Path tri;
                tri.startNewSubPath(static_cast<float>(body.getX()), static_cast<float>(body.getY()));
                tri.lineTo(static_cast<float>(body.getX()) + fadeW, static_cast<float>(body.getY()));
                tri.lineTo(static_cast<float>(body.getX()), static_cast<float>(body.getBottom()));
                tri.closeSubPath();
                g.setColour(NormaLookAndFeel::colour(t.surface_sunken).withAlpha(kAlphaFadeVeil));
                g.fillPath(tri);
                g.setColour(NormaLookAndFeel::colour(t.text_primary).withAlpha(kAlphaFadeCurve));
                g.drawLine(static_cast<float>(body.getX()), static_cast<float>(body.getBottom()),
                           static_cast<float>(body.getX()) + fadeW, static_cast<float>(body.getY()), kBorderW);
            }
            if (fadeOutSec > 0.001) {
                const float fadeW = std::min(static_cast<float>(body.getWidth()),
                                             static_cast<float>((fadeOutSec / clipLenSec) * body.getWidth()));
                const float xStart = static_cast<float>(body.getRight()) - fadeW;
                juce::Path tri;
                tri.startNewSubPath(xStart, static_cast<float>(body.getY()));
                tri.lineTo(static_cast<float>(body.getRight()), static_cast<float>(body.getY()));
                tri.lineTo(static_cast<float>(body.getRight()), static_cast<float>(body.getBottom()));
                tri.closeSubPath();
                g.setColour(NormaLookAndFeel::colour(t.surface_sunken).withAlpha(kAlphaFadeVeil));
                g.fillPath(tri);
                g.setColour(NormaLookAndFeel::colour(t.text_primary).withAlpha(kAlphaFadeCurve));
                g.drawLine(xStart, static_cast<float>(body.getY()),
                           static_cast<float>(body.getRight()), static_cast<float>(body.getBottom()), kBorderW);
            }
        }
    }

    // Border: dashed hollow border for muted clips (NRM-COL-002), solid otherwise
    paintAurisMark(g, clip.itemID.toString(), clipRect);
    const auto borderRect = clipF.reduced(kBorderW * 0.5f);
    if (muted) {
        juce::Path borderPath;
        borderPath.addRoundedRectangle(borderRect, kRadiusSm);
        juce::Path dashedPath;
        const float dashes[2] = { kSpace4, kSpace4 };
        juce::PathStrokeType stroke(selected ? kFocusW : kBorderW);
        stroke.createDashedStroke(dashedPath, borderPath, dashes, 2);
        g.setColour(NormaLookAndFeel::colour(selected ? t.line_ring : t.line_edge));
        g.fillPath(dashedPath);
    } else if (selected) {
        // Near-white, so the selection shows on every ink, the user's own cyan included.
        g.setColour(NormaLookAndFeel::colour(t.solid_fill));
        g.drawRoundedRectangle(borderRect, kRadiusSm, kFocusW);
    }

    // Subtle interactive handle highlights on hover
    if (hoverClipId == clip.itemID && dragMode == DragMode::none) {
        g.setColour(NormaLookAndFeel::colour(t.solid_fill));
        if (hoverTarget == HoverTarget::clipFadeIn) {
            g.fillEllipse(clipF.getX() + kSpace2, clipF.getY() + kClipHeaderH, kSpace6, kSpace6);
        } else if (hoverTarget == HoverTarget::clipFadeOut) {
            g.fillEllipse(clipF.getRight() - kSpace8, clipF.getY() + kClipHeaderH, kSpace6, kSpace6);
        } else if (hoverTarget == HoverTarget::clipLoop) {
            g.drawRoundedRectangle(clipF.getRight() - kSpace12, clipF.getY() + kSpace4, kSpace8, kSpace8, kRadiusXs, kBorderW);
        } else if (hoverTarget == HoverTarget::clipTrimLeft) {
            g.fillRect(clipF.getX(), clipF.getY() + kClipHeaderH, kFocusW, clipF.getHeight() - kClipHeaderH);
        } else if (hoverTarget == HoverTarget::clipTrimRight) {
            g.fillRect(clipF.getRight() - kFocusW, clipF.getY() + kClipHeaderH, kFocusW, clipF.getHeight() - kClipHeaderH);
        }
    }

    // Flex warp markers sit on the waveform body. Position them in source time
    // so they line up with the waveform even when the clip is trimmed or sped up.
    if (FlexController::getMode(clip) != FlexController::Mode::off) {
        const auto markers = FlexController::getMarkers(clip);
        const auto markerBounds = clipRect.withTrimmedTop(px(kClipHeaderH)).reduced(0, 1);

        if (! markers.empty() && ! markerBounds.isEmpty()) {
            const bool clipHovered = hoverClipId == clip.itemID;
            const bool dragActive = dragMode == DragMode::flexMarker
                                    && activeFlexClipId == clip.itemID;

            for (const auto& marker : markers) {
                const bool highlighted =
                    (clipHovered && hoverTarget == HoverTarget::flexMarker
                     && hoverFlexMarkerIndex == marker.index)
                    || (dragActive && activeFlexMarkerIndex == marker.index);

                const float x = getFlexMarkerX(clip, clipRect, marker.sourceSeconds);
                const float width = static_cast<float>(highlighted ? px(kFocusW) : px(kBorderW));
                g.setColour(NormaLookAndFeel::colour(highlighted ? t.line_ring : t.accent_fill));
                g.fillRect(x - width * 0.5f,
                           static_cast<float>(markerBounds.getY()),
                           width,
                           static_cast<float>(markerBounds.getHeight()));
                const float markerDotSize = norma::core::space::s6;
                const float markerDotHalf = markerDotSize * 0.5f;
                g.fillEllipse(x - markerDotHalf,
                              static_cast<float>(markerBounds.getY()) - norma::core::border::width,
                              markerDotSize, markerDotSize);
            }
        }
    }
}

void ArrangeTimelineComponent::paintMidiClip(juce::Graphics& g,
                                             te::MidiClip& clip,
                                             juce::Rectangle<int> laneRect,
                                             std::uint32_t trackColor,
                                             bool selected)
{
    const auto clipRect = getClipRect(clip, laneRect);
    if (clipRect.getRight() < timelineBounds.getX() || clipRect.getX() > timelineBounds.getRight())
        return;

    // Cull to the region being repainted, so a playhead strip never walks every clip
    // (plan 22 item E-02).
    const auto paintClipBounds = g.getClipBounds();
    if (!clipRect.intersects(paintClipBounds))
        return;

    auto& midiPaintPerf = arrangeMidiPaintCounters();
    if (midiPaintPerf.enabled)
        ++midiPaintPerf.clipPaints;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto clipF = clipRect.toFloat();
    const bool muted = clip.isMuted();
    const std::uint32_t effectiveColor = trackColor;
    const auto baseCol = muted ? NormaLookAndFeel::colour(t.surface_raised) : NormaLookAndFeel::colour(effectiveColor);
    const auto noteCol = muted ? NormaLookAndFeel::colour(t.text_tertiary).withAlpha(kAlphaMutedWave)
                               : baseCol.withAlpha(kAlphaWaveform);

    g.setColour(baseCol.withAlpha(muted ? kAlphaMutedFill
                                        : kAlphaRegionFill + (selected ? kAlphaSelectedLift : 0.0f)));
    g.fillRoundedRectangle(clipF, kRadiusSm);

    // The name sits on the region's own ink; only a muted region gets a separate name row.
    const auto headerF = clipF.withHeight(std::min(kClipHeaderH, clipF.getHeight()));
    if (muted) {
        g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
        g.fillPath(makeTopRoundedRect(headerF, kRadiusSm));
    }

    g.setColour(NormaLookAndFeel::colour(muted ? t.text_tertiary : t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::label));
    juce::String title = clip.getName();

    if (clip.isLooping())
        title += middotSep() + "Loop";
    if (muted)
        title += " (muted)";

    auto titleArea = headerF.toNearestInt().reduced(px(kSpace6), 0);

    if (ProjectController::isAliasClip(clip)) {
        const int iconSize = px(kSpace12);
        auto iconArea = titleArea.removeFromRight(iconSize).toFloat().reduced(1.0f);
        g.setColour(NormaLookAndFeel::colour(t.accent_text));
        g.strokePath(makeKantusIconPath(KantusIcon::paperclip, iconArea),
                     juce::PathStrokeType(norma::core::border::width * 1.4f));
    }

    text_fit::drawSingleLine(g, title, titleArea, juce::Justification::centredLeft, true);

    // Real MIDI note preview blocks from MidiList (using clip.getOffsetInBeats() when unlooped)
    auto body = clipRect.withTrimmedTop(px(kClipHeaderH)).reduced(px(kSpace2), px(kSpace4));
    if (!body.isEmpty()) {
        juce::Graphics::ScopedSaveState bodyClip(g);
        g.reduceClipRegion(body);

        const auto& notes = clip.getSequence().getNotes();
        if (!notes.isEmpty()) {
            int minNote = 127;
            int maxNote = 0;
            for (const auto* n : notes) {
                if (n == nullptr)
                    continue;
                minNote = std::min(minNote, n->getNoteNumber());
                maxNote = std::max(maxNote, n->getNoteNumber());
            }
            if (maxNote - minNote < 12) {
                const int mid = (minNote + maxNote) / 2;
                minNote = std::max(0, mid - 6);
                maxNote = std::min(127, mid + 6);
            }

            const double clipStartB = clip.getStartBeat().inBeats();
            const double clipLenB = std::max(kBeatEpsilon, clip.getLengthInBeats().inBeats());
            const double loopLenB = clip.isLooping() ? std::max(kBeatEpsilon, clip.getLoopLengthBeats().inBeats()) : clipLenB;
            const double loopStartB = clip.isLooping()
                                          ? clip.getLoopStartBeats().inBeats()
                                          : clip.getOffsetInBeats().inBeats();
            const float noteH = std::max(kSpace2, std::min(kSpace6, static_cast<float>(body.getHeight()) / static_cast<float>(maxNote - minNote + 2)));
            const double visibleStartB = xToBeat(static_cast<float>(paintClipBounds.getX()));
            const double visibleEndB = xToBeat(static_cast<float>(paintClipBounds.getRight()));

            g.setColour(noteCol);
            int iterations = 0;
            for (double repOffset = 0.0; repOffset < clipLenB && iterations < kMaxLoopDrawIterations; repOffset += loopLenB, ++iterations) {
                const double repStartB = clipStartB + repOffset;
                const double repEndB = std::min(clipStartB + clipLenB, repStartB + loopLenB);
                if (repEndB < visibleStartB - kBeatEpsilon || repStartB > visibleEndB + kBeatEpsilon)
                    continue;

                if (midiPaintPerf.enabled)
                    ++midiPaintPerf.repetitionIterations;

                if (repOffset > 0.0) {
                    const float divX = beatToX(repStartB);
                    g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(kAlphaEdgeLine));
                    g.fillRect(divX, static_cast<float>(body.getY()), kBorderW, static_cast<float>(body.getHeight()));
                    g.setColour(noteCol);
                }

                for (const auto* n : notes) {
                    if (n == nullptr || n->isMute())
                        continue;
                    const double relStart = n->getStartBeat().inBeats() - loopStartB;
                    const double relEnd = relStart + std::max(0.0, n->getLengthBeats().inBeats());
                    if (relEnd <= 0.0 || relStart >= loopLenB)
                        continue;

                    const double visStart = std::max(0.0, relStart);
                    const double visEnd = std::min(loopLenB, relEnd);
                    const double absStart = repStartB + visStart;
                    const double absEnd = std::min(clipStartB + clipLenB, repStartB + visEnd);
                    if (absEnd <= absStart)
                        continue;
                    if (absEnd < visibleStartB - kBeatEpsilon || absStart > visibleEndB + kBeatEpsilon)
                        continue;

                    const float nx1 = beatToX(absStart);
                    const float nx2 = std::max(nx1 + kSpace2, beatToX(absEnd));
                    const float pitchNorm = static_cast<float>(n->getNoteNumber() - minNote) / static_cast<float>(std::max(1, maxNote - minNote));
                    const float ny = static_cast<float>(body.getBottom()) - noteH - pitchNorm * (static_cast<float>(body.getHeight()) - noteH);
                    if (midiPaintPerf.enabled)
                        ++midiPaintPerf.noteRects;
                    g.fillRect(nx1, ny, nx2 - nx1, noteH);
                }
            }
        }
    }

    paintAurisMark(g, clip.itemID.toString(), clipRect);
    const auto borderRect = clipF.reduced(kBorderW * 0.5f);
    if (muted) {
        juce::Path borderPath;
        borderPath.addRoundedRectangle(borderRect, kRadiusSm);
        juce::Path dashedPath;
        const float dashes[2] = { kSpace4, kSpace4 };
        juce::PathStrokeType stroke(selected ? kFocusW : kBorderW);
        stroke.createDashedStroke(dashedPath, borderPath, dashes, 2);
        g.setColour(NormaLookAndFeel::colour(selected ? t.line_ring : t.line_edge));
        g.fillPath(dashedPath);
    } else if (selected) {
        // Near-white, so the selection shows on every ink, the user's own cyan included.
        g.setColour(NormaLookAndFeel::colour(t.solid_fill));
        g.drawRoundedRectangle(borderRect, kRadiusSm, kFocusW);
    }

    if (hoverClipId == clip.itemID && dragMode == DragMode::none) {
        g.setColour(NormaLookAndFeel::colour(t.solid_fill));
        if (hoverTarget == HoverTarget::clipLoop) {
            g.drawRoundedRectangle(clipF.getRight() - kSpace12, clipF.getY() + kSpace4, kSpace8, kSpace8, kRadiusXs, kBorderW);
        } else if (hoverTarget == HoverTarget::clipTrimLeft) {
            g.fillRect(clipF.getX(), clipF.getY() + kClipHeaderH, kFocusW, clipF.getHeight() - kClipHeaderH);
        } else if (hoverTarget == HoverTarget::clipTrimRight) {
            g.fillRect(clipF.getRight() - kFocusW, clipF.getY() + kClipHeaderH, kFocusW, clipF.getHeight() - kClipHeaderH);
        }
    }
}

void ArrangeTimelineComponent::setSelectedTakeFolderId(te::EditItemID trackId, const juce::String& folderId)
{
    selectedTakeFolderTrackId = trackId;
    selectedTakeFolderId = folderId;
    selectedTakeIndex = -1;
    repaint();
    headerHost.repaint();
}

void ArrangeTimelineComponent::setTakeMenuPreviewFolderId(te::EditItemID trackId, const juce::String& folderId)
{
    previewMenuTrackId = trackId;
    previewMenuFolderId = folderId;
    if (folderId.isNotEmpty()) {
        selectedTakeFolderTrackId = trackId;
        selectedTakeFolderId = folderId;
        selectedTakeIndex = -1;
    }
    repaint();
}

void ArrangeTimelineComponent::prewarmClipThumbnailSync(const juce::File& file)
{
    // No async load here: a screenshot captures the frame immediately after this fill, so
    // a background job could reset the thumbnail and show a partial waveform. If an earlier
    // paint created the thumbnail, clear its source so no job can overwrite the fill
    // (plan 22 item 2H-M01).
    auto* thumb = getOrCreateThumbnail(file, false);
    if (thumb == nullptr)
        return;

    thumb->setSource(nullptr);

    // Only a thumbnail that has a length and finished loading skips the read;
    // a reset-but-empty thumbnail must be filled (plan 22 items 2H-B09 and 2H-M01).
    if (thumb->getTotalLength() > 0.0 && thumb->isFullyLoaded())
        return;

    if (auto reader = std::unique_ptr<juce::AudioFormatReader>(
            formatManager.createReaderFor(file))) {
        const auto numChannels = static_cast<int>(reader->numChannels);
        const auto totalSamples = reader->lengthInSamples;
        thumb->reset(numChannels, reader->sampleRate, totalSamples);
        constexpr int kChunk = 8192;
        juce::AudioBuffer<float> buf(std::max(1, numChannels), kChunk);
        for (juce::int64 pos = 0; pos < totalSamples; pos += kChunk) {
            const int toRead = static_cast<int>(std::min<juce::int64>(kChunk, totalSamples - pos));
            buf.clear();
            reader->read(&buf, 0, toRead, pos, true, true);
            thumb->addBlock(pos, buf, 0, toRead);
        }
    }

}

void ArrangeTimelineComponent::prewarmTakeThumbnailsSync()
{
    if (edit == nullptr || controller == nullptr)
        return;

    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr || ! controller->hasTakeFolders(*track))
            continue;
        for (const auto& folder : controller->getTakeFolders(*track)) {
            if (folder.kind != ProjectController::TakeFolderKind::audio)
                continue;
            for (const auto& tk : folder.takes)
                prewarmClipThumbnailSync(tk.audioFile);
        }
    }
    repaint();
}

juce::String ArrangeTimelineComponent::resolveTargetFolderIdForTrack(const te::AudioTrack& track) const
{
    if (controller == nullptr || ! controller->hasTakeFolders(track))
        return {};

    const auto folders = controller->getTakeFolders(track);
    if (folders.empty())
        return {};

    if (selectedTakeFolderTrackId == track.itemID && selectedTakeFolderId.isNotEmpty()) {
        for (const auto& folder : folders) {
            if (folder.id == selectedTakeFolderId)
                return folder.id;
        }
    }
    return folders.front().id;
}

juce::Rectangle<int> ArrangeTimelineComponent::getTakeFolderRect(const ProjectController::TakeFolderInfo& folder,
                                                                 juce::Rectangle<int> laneRect) const
{
    const float x1 = beatToX(folder.startBeat);
    const float x2 = beatToX(folder.endBeat);
    return juce::Rectangle<int>(px(x1),
                                laneRect.getY() + px(kSpace4),
                                std::max(px(kMinClipPx), px(x2 - x1)),
                                std::max(px(kSpace24), laneRect.getHeight() - px(kSpace8)));
}

juce::Rectangle<int> ArrangeTimelineComponent::getTakeFolderHeaderRect(juce::Rectangle<int> folderRect) const
{
    return folderRect.withHeight(std::min(px(kClipHeaderH), folderRect.getHeight()));
}

juce::Rectangle<int> ArrangeTimelineComponent::getTakeFolderHeaderHitRect(juce::Rectangle<int> folderRect) const
{
    // The header's hit zone reaches the 24 px minimum. It ends where the folder body starts, so it does not overlap the body.
    return folderRect.withHeight(std::min(px(kHitTargetMin), folderRect.getHeight()));
}

juce::Rectangle<int> ArrangeTimelineComponent::getTakeFolderChooserHitRect(juce::Rectangle<int> folderRect,
                                                                           const ProjectController::TakeFolderInfo& folder) const
{
    // The chooser keeps its drawn size; its hit zone spans the full header hit height.
    const auto chooser = getTakeFolderChooserRect(getTakeFolderHeaderRect(folderRect), folder);
    if (chooser.isEmpty())
        return {};

    const auto headerHit = getTakeFolderHeaderHitRect(folderRect);
    return chooser.withY(headerHit.getY()).withHeight(headerHit.getHeight());
}

juce::Rectangle<int> ArrangeTimelineComponent::getTakeFolderDisclosureRect(juce::Rectangle<int> headerRect) const
{
    return juce::Rectangle<int>(headerRect.getX(),
                                headerRect.getY(),
                                std::min(headerRect.getWidth(), px(kSpace20)),
                                headerRect.getHeight());
}

juce::Rectangle<int> ArrangeTimelineComponent::getTakeFolderChooserRect(juce::Rectangle<int> headerRect,
                                                                        const ProjectController::TakeFolderInfo& folder) const
{
    const int availW = headerRect.getWidth() - px(kSpace24);
    if (availW < px(kSpace24))
        return {};

    const auto nameW = text_fit::widthOf(laf.makeFont(norma::core::text::label), takeFolderChooserText(folder));
    const int wanted = static_cast<int>(std::ceil(nameW + kSpace4 + kSpace12 + kSpace4));
    const int pillW = std::min(availW, juce::jlimit(px(kSpace48 + kSpace24), px(kSpace48 * 5.0f), wanted));
    return juce::Rectangle<int>(headerRect.getX() + px(kSpace20),
                                headerRect.getY() + px(kSpace2),
                                pillW,
                                std::max(1, headerRect.getHeight() - px(kSpace4)));
}

juce::String ArrangeTimelineComponent::takeFolderChooserText(const ProjectController::TakeFolderInfo& folder)
{
    if (folder.activeTakeIndex < 0 || folder.activeTakeIndex >= static_cast<int>(folder.takes.size()))
        return "Comp";

    const auto& take = folder.takes[static_cast<std::size_t>(folder.activeTakeIndex)];
    return take.name.isNotEmpty() ? take.name : "Take " + juce::String(folder.activeTakeIndex + 1);
}

juce::PopupMenu ArrangeTimelineComponent::buildTakeFolderMenu(const ProjectController::TakeFolderInfo& folder) const
{
    juce::PopupMenu menu;
    for (int i = 0; i < static_cast<int>(folder.takes.size()); ++i) {
        const auto& tk = folder.takes[static_cast<std::size_t>(i)];
        const juce::String label = tk.name.isNotEmpty() ? tk.name : ("Take " + juce::String(i + 1));
        menu.addItem(i + 1, label, true, folder.activeTakeIndex == i);
    }
    menu.addSeparator();
    menu.addItem(1001, folder.expanded ? "Hide the Takes" : "Show the Takes");
    menu.addItem(1002, "Flatten Takes into Regions");
    menu.addItem(1003, "Rename This Comp...", !folder.compSegments.empty());
    menu.addSeparator();
    if (folder.kind == ProjectController::TakeFolderKind::audio) {
        addRecordingItems(menu, folder.activeTakeIndex >= 0);
        menu.addSeparator();
    }
    const bool hasActive = folder.activeTakeIndex >= 0
                           && folder.activeTakeIndex < static_cast<int>(folder.takes.size());
    menu.addItem(1004, hasActive ? "Delete Take " + juce::String(folder.activeTakeIndex + 1) : juce::String("Delete Take"),
                 hasActive);
    bool anyUnused = false;
    for (int i = 0; i < static_cast<int>(folder.takes.size()) && !anyUnused; ++i) {
        bool used = false;
        for (const auto& seg : folder.compSegments)
            used = used || seg.takeIndex == i;
        anyUnused = !used;
    }
    menu.addItem(1005, "Delete the Takes You Don't Use", anyUnused && !folder.compSegments.empty());
    menu.addItem(1006, "Delete All Takes");
    return menu;
}

juce::PopupMenu ArrangeTimelineComponent::buildTakeLaneMenuForTest(te::AudioTrack& track,
                                                                   const juce::String& folderId) const
{
    if (controller == nullptr)
        return {};

    if (const auto folder = controller->getTakeFolder(track, folderId))
        return buildTakeFolderMenu(*folder);

    return {};
}

void ArrangeTimelineComponent::showTakeFolderChooserMenu(te::AudioTrack& track,
                                                           const ProjectController::TakeFolderInfo& folder,
                                                           juce::Point<int> screenPos)
{
    if (edit == nullptr || controller == nullptr)
        return;

    const te::EditItemID tid = track.itemID;
    const juce::String fid = folder.id;
    auto menu = buildTakeFolderMenu(folder);

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, px(kBorderW), px(kBorderW) }),
                       [safeThis, tid, fid, screenPos](int result) {
        if (safeThis == nullptr || safeThis->edit == nullptr || safeThis->controller == nullptr || result == 0)
            return;

        auto& self = *safeThis;
        auto* at = te::findAudioTrackForID(*self.edit, tid);
        if (at == nullptr)
            return;

        const int tIdx = te::getAudioTracks(*self.edit).indexOf(at);
        if (result >= 1 && result < kPlayOnAnother) {
            const int takeIdx = result - 1;
            if (self.onTakeSelectRequested && tIdx >= 0) {
                self.onTakeSelectRequested(tIdx, fid, takeIdx);
            } else if (self.controller->selectActiveTake(*at, fid, takeIdx)) {
                self.refreshFromEdit();
                if (self.onEditChanged)
                    self.onEditChanged();
            }
        } else if (result == 1001) {
            const bool nextExp = !self.controller->isTakeFolderExpanded(*at, fid);
            if (self.onTakeFolderExpandRequested && tIdx >= 0) {
                self.onTakeFolderExpandRequested(tIdx, fid, nextExp);
            } else {
                self.controller->setTakeFolderExpanded(*at, fid, nextExp);
                self.refreshFromEdit();
            }
        } else if (result == 1002) {
            if (self.onTakeFolderFlattenRequested && tIdx >= 0) {
                self.onTakeFolderFlattenRequested(tIdx, fid);
            } else if (self.controller->flattenTakeFolder(*at, fid)) {
                self.refreshFromEdit();
                if (self.onEditChanged)
                    self.onEditChanged();
            }
        } else if (result == 1003) {
            if (const auto folderNow = self.controller->getTakeFolder(*at, fid)) {
                int activeSeg = 0;
                const double beat = self.edit->tempoSequence.toBeats(self.edit->getTransport().getPosition()).inBeats();
                for (std::size_t i = 0; i < folderNow->compSegments.size(); ++i) {
                    const auto& seg = folderNow->compSegments[i];
                    if (beat >= seg.startBeat && beat < seg.endBeat) {
                        activeSeg = static_cast<int>(i);
                        break;
                    }
                }
                self.beginCompRename(*at, *folderNow, activeSeg, screenPos);
            }
        } else if (result >= kPlayOnAnother && result <= kMakeSong) {
            if (const auto folderNow = self.controller->getTakeFolder(*at, fid))
                self.useRecording(result, self.findPlayingTake(*at, *folderNow));
        } else if (result == 1004 || result == 1005 || result == 1006) {
            bool changed = false;
            if (result == 1004) {
                if (const auto folderNow = self.controller->getTakeFolder(*at, fid))
                    changed = self.controller->deleteTake(*at, fid, folderNow->activeTakeIndex);
            } else if (result == 1005) {
                changed = self.controller->deleteUnusedTakes(*at, fid) > 0;
            } else {
                changed = self.controller->deleteTakeFolder(*at, fid);
            }
            if (changed) {
                if (! self.controller->getTakeFolder(*at, fid).has_value())
                    self.clearTakeFolderSelection();
                self.refreshFromEdit();
                if (self.onEditChanged)
                    self.onEditChanged();
            }
        }
    });
}

bool ArrangeTimelineComponent::hasSelectedTakeFolder() const
{
    if (edit == nullptr || controller == nullptr || selectedTakeFolderId.isEmpty())
        return false;
    auto* track = te::findAudioTrackForID(*edit, selectedTakeFolderTrackId);
    return track != nullptr && controller->getTakeFolder(*track, selectedTakeFolderId).has_value();
}

void ArrangeTimelineComponent::clearTakeFolderSelection()
{
    selectedTakeFolderTrackId = {};
    selectedTakeFolderId.clear();
    selectedTakeIndex = -1;
}

bool ArrangeTimelineComponent::deleteSelectedTakeOrFolder()
{
    if (! hasSelectedTakeFolder())
        return false;

    auto* track = te::findAudioTrackForID(*edit, selectedTakeFolderTrackId);
    const auto folderId = selectedTakeFolderId;

    // Like Logic: a selected take lane deletes that take, a selected folder deletes the folder.
    const bool deleted = selectedTakeIndex >= 0
                             ? controller->deleteTake(*track, folderId, selectedTakeIndex)
                             : controller->deleteTakeFolder(*track, folderId);
    if (! deleted)
        return false;

    if (selectedTakeIndex >= 0 && controller->getTakeFolder(*track, folderId).has_value())
        selectedTakeIndex = -1;  // the folder stays selected
    else
        clearTakeFolderSelection();

    refreshFromEdit();
    if (onEditChanged)
        onEditChanged();
    headerHost.repaint();
    repaint();
    return true;
}

void ArrangeTimelineComponent::beginCompRename(te::AudioTrack& track,
                                               const ProjectController::TakeFolderInfo& folder,
                                               int segmentIndex,
                                               juce::Point<int> screenPos)
{
    commitCompRename(false);
    compRenameTrackId = track.itemID;
    compRenameFolderId = folder.id;
    compRenameSegmentIndex = segmentIndex;

    const auto localAnchor = getLocalPoint(nullptr, screenPos);
    const int editorW = px(kSpace48 * 3.0f);
    const int editorH = px(kControlSm);
    const int x = std::clamp(localAnchor.x, timelineBounds.getX(),
                             std::max(timelineBounds.getX(), timelineBounds.getRight() - editorW - px(kSpace4)));
    const int y = std::clamp(localAnchor.y, 0,
                             std::max(0, getHeight() - editorH - px(kSpace2)));

    compRenameEditor = std::make_unique<juce::TextEditor>();
    compRenameEditor->setFont(laf.makeFont(norma::core::text::label));
    compRenameEditor->setText(storedCompName(track, folder.id, segmentIndex), juce::dontSendNotification);
    compRenameEditor->selectAll();
    compRenameEditor->setBounds(x, y, editorW, editorH);
    compRenameEditor->setColour(juce::TextEditor::backgroundColourId,
                                NormaLookAndFeel::colour(laf.theme().surface_raised));
    compRenameEditor->setColour(juce::TextEditor::textColourId,
                                NormaLookAndFeel::colour(laf.theme().text_primary));
    compRenameEditor->setColour(juce::TextEditor::outlineColourId,
                                NormaLookAndFeel::colour(laf.theme().line_edge));
    compRenameEditor->setColour(juce::TextEditor::focusedOutlineColourId,
                                NormaLookAndFeel::colour(laf.theme().accent_fill));

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    compRenameEditor->onReturnKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitCompRename(true);
    };
    compRenameEditor->onEscapeKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitCompRename(false);
    };
    compRenameEditor->onFocusLost = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitCompRename(true);
    };

    addAndMakeVisible(*compRenameEditor);
    compRenameEditor->grabKeyboardFocus();
}

void ArrangeTimelineComponent::commitCompRename(bool apply)
{
    if (compRenameEditor == nullptr)
        return;

    auto editor = std::move(compRenameEditor);
    const auto tid = compRenameTrackId;
    const auto fid = compRenameFolderId;
    const int segIdx = compRenameSegmentIndex;
    compRenameTrackId = {};
    compRenameFolderId.clear();
    compRenameSegmentIndex = -1;

    const auto newName = editor->getText().trim();
    removeChildComponent(editor.get());
    editor.reset();

    if (apply && newName.isNotEmpty() && edit != nullptr && tid.isValid() && fid.isNotEmpty() && segIdx >= 0) {
        if (auto* at = te::findAudioTrackForID(*edit, tid)) {
            edit->getUndoManager().beginNewTransaction("Rename Comp");
            if (setTakeFolderCompName(*at, fid, segIdx, newName)) {
                refreshFromEdit();
                if (onEditChanged)
                    onEditChanged();
            }
        }
    }

    grabKeyboardFocus();
    repaint();
}

void ArrangeTimelineComponent::paintMidiSequenceBars(juce::Graphics& g,
                                                     const te::MidiList& list,
                                                     double seqOriginBeat,
                                                     double visibleStartBeat,
                                                     double visibleEndBeat,
                                                     juce::Rectangle<int> body,
                                                     juce::Colour noteCol) const
{
    if (body.isEmpty() || visibleEndBeat <= visibleStartBeat + kBeatEpsilon)
        return;

    const auto& notes = list.getNotes();
    if (notes.isEmpty())
        return;

    int minNote = 127;
    int maxNote = 0;
    for (const auto* n : notes) {
        if (n == nullptr)
            continue;
        minNote = std::min(minNote, n->getNoteNumber());
        maxNote = std::max(maxNote, n->getNoteNumber());
    }
    if (maxNote - minNote < 12) {
        const int mid = (minNote + maxNote) / 2;
        minNote = std::max(0, mid - 6);
        maxNote = std::min(127, mid + 6);
    }

    const float noteH = std::max(kSpace2, std::min(kSpace6,
        static_cast<float>(body.getHeight()) / static_cast<float>(maxNote - minNote + 2)));

    juce::Graphics::ScopedSaveState bodyClip(g);
    g.reduceClipRegion(body);
    g.setColour(noteCol);

    for (const auto* n : notes) {
        if (n == nullptr || n->isMute())
            continue;

        const double absStart = seqOriginBeat + n->getStartBeat().inBeats();
        const double absEnd = absStart + std::max(0.05, n->getLengthBeats().inBeats());
        if (absEnd <= visibleStartBeat + kBeatEpsilon || absStart >= visibleEndBeat - kBeatEpsilon)
            continue;

        const double visStart = std::max(visibleStartBeat, absStart);
        const double visEnd = std::min(visibleEndBeat, absEnd);
        const float nx1 = beatToX(visStart);
        const float nx2 = std::max(nx1 + kSpace2, beatToX(visEnd));
        const float pitchNorm = static_cast<float>(n->getNoteNumber() - minNote)
                                / static_cast<float>(std::max(1, maxNote - minNote));
        const float ny = static_cast<float>(body.getBottom()) - noteH
                         - pitchNorm * (static_cast<float>(body.getHeight()) - noteH);
        g.fillRect(nx1, ny, nx2 - nx1, noteH);
    }
}

std::uint64_t ArrangeTimelineComponent::midiSequenceFingerprint(const juce::ValueTree& sequence)
{
    std::uint64_t hash = 1469598103934665603ull; // FNV-1a 64 offset basis
    if (! sequence.isValid())
        return hash;

    auto mix = [&hash](std::uint64_t value) {
        hash ^= value;
        hash *= 1099511628211ull;
    };

    for (int i = 0; i < sequence.getNumChildren(); ++i) {
        const auto child = sequence.getChild(i);
        if (! child.hasType(te::IDs::NOTE))
            continue;

        mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(
            static_cast<int>(child.getProperty(te::IDs::p, 0)))));
        mix(std::bit_cast<std::uint64_t>(
            static_cast<double>(child.getProperty(te::IDs::b, 0.0))));
        mix(std::bit_cast<std::uint64_t>(
            static_cast<double>(child.getProperty(te::IDs::l, 0.0))));
        mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(
            static_cast<int>(child.getProperty(te::IDs::v, 0)))));
        mix(static_cast<std::uint64_t>((bool) child.getProperty(te::IDs::m, false) ? 1u : 0u));
    }

    return hash;
}

te::MidiList* ArrangeTimelineComponent::takeMidiListForPaint(const te::AudioTrack& track,
                                                             const juce::String& folderId,
                                                             int takeIndex,
                                                             const juce::ValueTree& sequence)
{
    if (! sequence.isValid())
        return nullptr;

    const auto fingerprint = midiSequenceFingerprint(sequence);
    const auto key = juce::String(static_cast<juce::int64>(track.itemID.getRawID()))
                         + "|" + folderId + "|" + juce::String(takeIndex);
    auto& entry = takeMidiLists[key.toStdString()];
    auto& p4 = arrangeP4Counters();

    if (entry.list == nullptr || entry.fingerprint != fingerprint) {
        entry.list = std::make_unique<te::MidiList>(sequence, nullptr);
        entry.fingerprint = fingerprint;

        if (p4.enabled)
            ++p4.takeMidiListBuilds;
    } else if (p4.enabled) {
        ++p4.takeMidiListCacheHits;
    }

    return entry.list.get();
}

void ArrangeTimelineComponent::paintTakeFolderComposite(juce::Graphics& g,
                                                        te::AudioTrack& track,
                                                        juce::Rectangle<int> laneRect)
{
    if (controller == nullptr)
        return;

    const auto& t = laf.theme();
    if (! controller->hasTakeFolders(track))
        return;

    const auto& d = laf.daw();

    for (const auto& folder : controller->getTakeFolders(track)) {
        if (folder.takes.empty() || folder.endBeat <= folder.startBeat + kBeatEpsilon)
            continue;

        const auto folderRect = getTakeFolderRect(folder, laneRect);
        if (folderRect.getRight() < timelineBounds.getX() || folderRect.getX() > timelineBounds.getRight())
            continue;

        const auto col = NormaLookAndFeel::colour(
            folder.kind == ProjectController::TakeFolderKind::midi ? d.track_midi : recordingColour(track, d));
        const auto folderF = folderRect.toFloat();

        const bool isFolderSelected = (selectedTakeFolderTrackId == track.itemID && selectedTakeFolderId == folder.id);
        g.setColour(col.withAlpha(kAlphaRegionFill + (isFolderSelected ? kAlphaSelectedLift : 0.0f)));
        g.fillRoundedRectangle(folderF, kRadiusSm);

        // The folder is one flat ink like every region; its name row only shows under the mouse.
        const auto headerRect = getTakeFolderHeaderRect(folderRect);
        const auto headerF = headerRect.toFloat();
        const bool hoveredHeader = ((hoverTarget == HoverTarget::takeFolderHeader || hoverTarget == HoverTarget::takeFolderChooser)
                                    && hoverTrackId == track.itemID
                                    && hoverTakeFolderId == folder.id);
        if (hoveredHeader) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillPath(makeTopRoundedRect(headerF, kRadiusSm));
        }

        const auto discRect = getTakeFolderDisclosureRect(headerRect).toFloat().withSizeKeepingCentre(kSpace8, kSpace8);
        paintDisclosureGlyph(g, discRect, folder.expanded, NormaLookAndFeel::colour(t.text_primary));

        const auto chooserRect = getTakeFolderChooserRect(headerRect, folder);
        int textLeft = headerRect.getX() + px(kSpace24);
        if (!chooserRect.isEmpty()) {
            const bool chooserHovered = (hoverTarget == HoverTarget::takeFolderChooser
                                         && hoverTrackId == track.itemID
                                         && hoverTakeFolderId == folder.id)
                                        || (previewMenuTrackId == track.itemID && previewMenuFolderId == folder.id);
            g.setColour(NormaLookAndFeel::colour(chooserHovered ? t.surface_overlay : t.surface_raised));
            g.fillRoundedRectangle(chooserRect.toFloat(), kRadiusXs);

            const auto dropBox = juce::Rectangle<float>(static_cast<float>(chooserRect.getRight()) - kSpace12,
                                                        static_cast<float>(chooserRect.getCentreY()) - kSpace2,
                                                        kSpace6,
                                                        kSpace4);
            juce::Path dropTri;
            dropTri.addTriangle(dropBox.getX(), dropBox.getY(),
                                dropBox.getRight(), dropBox.getY(),
                                dropBox.getCentreX(), dropBox.getBottom());
            g.setColour(NormaLookAndFeel::colour(t.text_secondary));
            g.fillPath(dropTri);

            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.setFont(laf.makeFont(norma::core::text::label));
            text_fit::drawSingleLine(g, takeFolderChooserText(folder),
                                     chooserRect.withTrimmedLeft(px(kSpace4)).withTrimmedRight(px(kSpace12)),
                                     juce::Justification::centredLeft, true);
            textLeft = chooserRect.getRight() + px(kSpace6);
        }

        const int remainW = headerRect.getRight() - textLeft - px(kSpace4);
        if (remainW >= px(kSpace32)) {
            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.setFont(laf.makeFont(norma::core::text::label));
            auto metaLabel = takeFolderCompLabel(track, folder);
            if (metaLabel.isEmpty() && chooserRect.isEmpty())
                metaLabel = takeFolderChooserText(folder);
            g.drawFittedText(metaLabel,
                             juce::Rectangle<int>(textLeft, headerRect.getY(), remainW, headerRect.getHeight()),
                             juce::Justification::centredLeft,
                             1);
        }

        auto body = folderRect.withTrimmedTop(px(kClipHeaderH)).reduced(px(kSpace2), px(kSpace4));
        if (!body.isEmpty() && edit != nullptr) {
            juce::Graphics::ScopedSaveState bodyClip(g);
            g.reduceClipRegion(body);

            for (const auto& seg : folder.compSegments) {
                if (seg.takeIndex < 0 || seg.takeIndex >= static_cast<int>(folder.takes.size()))
                    continue;
                const auto& take = folder.takes[static_cast<std::size_t>(seg.takeIndex)];
                const int sx1 = px(beatToX(seg.startBeat));
                const int sx2 = px(beatToX(seg.endBeat));
                auto segRect = juce::Rectangle<int>(sx1, body.getY(), std::max(1, sx2 - sx1), body.getHeight());

                if (folder.kind == ProjectController::TakeFolderKind::midi) {
                    if (auto* ml = takeMidiListForPaint(track, folder.id, seg.takeIndex, take.midiSequence))
                        paintMidiSequenceBars(g, *ml, take.startBeat, seg.startBeat, seg.endBeat,
                                              segRect, col.withAlpha(kAlphaWaveform));
                } else if (auto* thumb = getOrCreateThumbnail(take.audioFile);
                           thumb != nullptr && thumb->isFullyLoaded() && thumb->getTotalLength() > 0.0) {
                    const auto originT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(take.startBeat));
                    const auto segStartT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(seg.startBeat));
                    const auto segEndT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(seg.endBeat));
                    const double srcStart = take.sourceOffsetSeconds + std::max(0.0, (segStartT - originT).inSeconds());
                    const double srcEnd = std::max(srcStart + 0.001, take.sourceOffsetSeconds + (segEndT - originT).inSeconds());
                    g.setColour(col.withAlpha(kAlphaWaveform));
                    thumb->drawChannels(g, segRect, srcStart, srcEnd, kDefaultThumbVerticalZoom);
                } else {
                    paintWithoutWaveform(g, segRect, take.audioFile, col.withAlpha(kAlphaTakeCentreLine));
                }

                g.setColour(NormaLookAndFeel::colour(t.text_primary).withAlpha(kAlphaCompSplit));
                g.fillRect(sx1, body.getY(), px(kBorderW), body.getHeight());
            }
        }

        paintAurisMark(g, SongPicture::folderKey(track.itemID.toString(), folder.id), folderRect);

        if (isFolderSelected) {
            g.setColour(NormaLookAndFeel::colour(t.solid_fill));
            g.drawRoundedRectangle(folderF.reduced(kBorderW * 0.5f), kRadiusSm, kBorderW);
        }
    }
}

void ArrangeTimelineComponent::paintTakeLane(juce::Graphics& g,
                                             te::AudioTrack& track,
                                             const juce::String& folderId,
                                             int takeIndex,
                                             juce::Rectangle<int> laneRect)
{
    if (controller == nullptr || edit == nullptr)
        return;

    const auto folderOpt = controller->getTakeFolder(track, folderId);
    if (!folderOpt.has_value())
        return;

    const auto& takes = folderOpt->takes;
    if (takeIndex < 0 || takeIndex >= static_cast<int>(takes.size()))
        return;

    const auto& take = takes[static_cast<std::size_t>(takeIndex)];
    const auto& segments = folderOpt->compSegments;
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto col = NormaLookAndFeel::colour(
        folderOpt->kind == ProjectController::TakeFolderKind::midi ? d.track_midi : recordingColour(track, d));

    const int tx1 = px(beatToX(take.startBeat));
    const int tx2 = px(beatToX(take.startBeat + take.lengthBeats));
    auto takeRect = juce::Rectangle<int>(tx1,
                                         laneRect.getY() + px(kSpace2),
                                         std::max(px(kMinClipPx), tx2 - tx1),
                                         std::max(px(kSpace16), laneRect.getHeight() - px(kSpace4)));
    if (takeRect.getRight() < timelineBounds.getX() || takeRect.getX() > timelineBounds.getRight())
        return;

    g.setColour(col.withAlpha(kAlphaTakeDim));
    g.fillRoundedRectangle(takeRect.toFloat(), kRadiusXs);

    for (const auto& seg : segments) {
        if (seg.takeIndex != takeIndex)
            continue;
        const int sx1 = px(beatToX(seg.startBeat));
        const int sx2 = px(beatToX(seg.endBeat));
        auto activeRect = juce::Rectangle<int>(sx1, takeRect.getY(), std::max(1, sx2 - sx1), takeRect.getHeight());
        g.setColour(col.withAlpha(kAlphaTakeActive));
        g.fillRoundedRectangle(activeRect.toFloat(), kRadiusXs);
        g.setColour(NormaLookAndFeel::colour(t.accent_text));
        g.drawRoundedRectangle(activeRect.toFloat().reduced(kBorderW * 0.5f), kRadiusXs, kBorderW);
    }

    if (dragMode == DragMode::quickSwipeComp
        && activeTrackId == track.itemID
        && activeTakeFolderId == folderOpt->id
        && activeTakeIndex == takeIndex) {
        const double swStart = std::min(dragStartBeat, dragCurrentBeat);
        const double swEnd = std::max(dragStartBeat, dragCurrentBeat);
        if (swEnd > swStart + kBeatEpsilon) {
            const int sx1 = px(beatToX(swStart));
            const int sx2 = px(beatToX(swEnd));
            auto previewRect = juce::Rectangle<int>(sx1, takeRect.getY(), std::max(1, sx2 - sx1), takeRect.getHeight());
            g.setColour(NormaLookAndFeel::colour(t.accent_fill).withAlpha(kAlphaMarqueeFill * kAlphaTakeHighlightScale));
            g.fillRoundedRectangle(previewRect.toFloat(), kRadiusXs);
            g.setColour(NormaLookAndFeel::colour(t.line_ring));
            g.drawRoundedRectangle(previewRect.toFloat(), kRadiusXs, kFocusW);
        }
    }

    auto waveBox = takeRect.reduced(px(kSpace2), px(kSpace4));
    if (folderOpt->kind == ProjectController::TakeFolderKind::midi) {
        if (auto* ml = takeMidiListForPaint(track, folderOpt->id, takeIndex, take.midiSequence))
            paintMidiSequenceBars(g, *ml, take.startBeat, take.startBeat, take.startBeat + take.lengthBeats,
                                  waveBox, col.withAlpha(kAlphaTakeMidi));
    } else if (auto* thumb = getOrCreateThumbnail(take.audioFile);
               thumb != nullptr && thumb->isFullyLoaded() && thumb->getTotalLength() > 0.0) {
        const auto startT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(take.startBeat));
        const auto endT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(take.startBeat + take.lengthBeats));
        g.setColour(col.withAlpha(kAlphaTakeWaveform));
        thumb->drawChannels(g, waveBox, take.sourceOffsetSeconds,
                            take.sourceOffsetSeconds + std::max(0.01, (endT - startT).inSeconds()), kDefaultThumbVerticalZoom);
    } else {
        paintWithoutWaveform(g, waveBox, take.audioFile, col.withAlpha(kAlphaTakeCentreLine));
    }

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(takeRect.toFloat().reduced(kBorderW * 0.5f), kRadiusXs, kBorderW);
}

void ArrangeTimelineComponent::paintCommentPins(juce::Graphics& g)
{
    if (! commentPinsShown || commentPins.empty() || timelineBounds.isEmpty())
        return;

    const auto& t = laf.theme();

    for (const auto& pin : commentPins) {
        const auto rect = getCommentPinRect(pin.id);

        if (rect.isEmpty() || ! rect.intersects(timelineBounds))
            continue;

        juce::uint32 colour = t.status_working;

        if (pin.status == "resolved")
            colour = t.status_done;
        else if (pin.state == "lost")
            colour = t.status_failed;

        g.setColour(NormaLookAndFeel::colour(colour));
        g.fillRoundedRectangle(rect.toFloat(), norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.surface_base));
        g.drawRoundedRectangle(rect.toFloat().reduced(kBorderW * 0.5f),
                               norma::core::radius::xs,
                               norma::core::border::width);

        auto glyph = rect.reduced(px(norma::core::space::s4));
        g.setColour(NormaLookAndFeel::colour(t.solid_onFill));
        g.fillRect(glyph.getX(), glyph.getY() + glyph.getHeight() / 3,
                   glyph.getWidth(), px(norma::core::border::width));
        g.fillRect(glyph.getX(), glyph.getY() + (glyph.getHeight() * 2) / 3,
                   glyph.getWidth(), px(norma::core::border::width));
    }
}

void ArrangeTimelineComponent::paintMarkerFlags(juce::Graphics& g, juce::Rectangle<int> laneRect)
{
    if (edit == nullptr || getMarkerFlagStripBounds().isEmpty())
        return;

    const auto& t = laf.theme();
    const auto font = laf.makeFont(norma::core::text::label);

    for (const auto& flag : MarkerController::getFlags(*edit)) {
        auto* marker = MarkerController::findMarker(*edit, flag.markerId);
        if (marker == nullptr)
            continue;

        auto chip = getMarkerChipRect(*marker);
        if (dragMode == DragMode::markerMove && dragDidMove && flag.markerId == activeMarkerId)
            chip.setX(px(beatToX(markerDragTargetBeat())));

        if (chip.isEmpty() || chip.getRight() < timelineBounds.getX() || chip.getX() > timelineBounds.getRight())
            continue;

        // The same yellow chip as a tempo or time signature change: a place in time. Its pole runs
        // down through the section, so the bar it stands on is plain.
        g.setColour(flag.colorArgb != 0 ? juce::Colour(flag.colorArgb)
                                        : NormaLookAndFeel::colour(laf.daw().cycle));
        g.fillRect(chip.getX(), chip.getY(), px(kFocusW), laneRect.getBottom() - chip.getY());
        g.fillRoundedRectangle(chip.toFloat(), kRadiusXs);

        if (flag.markerId == selectedMarkerId) {
            g.setColour(NormaLookAndFeel::colour(t.solid_fill));
            g.drawRoundedRectangle(chip.toFloat().expanded(kBorderW), kRadiusXs, kFocusW);
        }

        const auto textArea = chip.reduced(px(kLaneChipPad), 0);
        g.setColour(NormaLookAndFeel::colour(t.solid_onFill));
        g.setFont(font);
        g.drawText(text_fit::endEllipsis(flag.name, font, static_cast<float>(textArea.getWidth()) + kBorderW),
                   textArea.withTrimmedRight(-px(kSpace2)), juce::Justification::centredLeft, false);
    }
}

void ArrangeTimelineComponent::removeSongVolumeCurve()
{
    if (edit == nullptr || ! VolumeShape::flatten(*edit, nullptr).ok)
        return;

    if (onNotice)
        onNotice("The song has one volume all along now.");
    if (onEditChanged)
        onEditChanged();
    repaint();
}

/** A fade of the whole song has no track of its own, so it is drawn over the sections, the way a
    region shows its fades: darker where the song gets quieter. */
void ArrangeTimelineComponent::paintSongVolume(juce::Graphics& g, juce::Rectangle<int> laneRect)
{
    const auto points = VolumeShape::songLine(*edit);
    if (points.empty())
        return;

    const auto area = laneRect.reduced(0, px(kSpace2)).toFloat();
    const auto heightAt = [&](float height) { return area.getBottom() - height * area.getHeight(); };
    const float left = std::min(static_cast<float>(timelineBounds.getX()), beatToX(points.front().beat));

    juce::Path line;
    line.startNewSubPath(left, heightAt(points.front().height));
    for (const auto& point : points)
        line.lineTo(beatToX(point.beat), heightAt(point.height));

    auto veil = line;
    veil.lineTo(beatToX(points.back().beat), area.getY());
    veil.lineTo(left, area.getY());
    veil.closeSubPath();

    const juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area.getSmallestIntegerContainer().getIntersection(timelineBounds.withY(laneRect.getY()).withHeight(laneRect.getHeight())));
    g.setColour(NormaLookAndFeel::colour(laf.theme().surface_sunken).withAlpha(kAlphaUnpoweredVeil));
    g.fillPath(veil);
    g.setColour(NormaLookAndFeel::colour(laf.theme().text_primary).withAlpha(kAlphaFadeCurve));
    g.strokePath(line, juce::PathStrokeType(kBorderW));
}

void ArrangeTimelineComponent::paintArrangementLane(juce::Graphics& g,
                                                    juce::Rectangle<int> laneRect)
{
    if (edit == nullptr)
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto defaultCol = NormaLookAndFeel::colour(d.cycle);
    const auto markers = MarkerController::getSectionMarkers(*edit);
    const auto sections = ArrangementController::getSections(*edit);
    const auto font = laf.makeFont(norma::core::text::label);

    for (std::size_t i = 0; i < markers.size() && i < sections.size(); ++i) {
        const auto& marker = markers[i];
        const auto rect = getArrangementSectionRect(sections[i].startBeat, sections[i].endBeat);
        const auto block = rect.getIntersection(laneRect.reduced(0, px(kSpace2)));

        if (block.isEmpty() || !block.intersects(timelineBounds))
            continue;

        // Each section in its own colour, so neighbours read apart.
        const auto sectionCol = marker.colorArgb != 0 ? juce::Colour(marker.colorArgb) : defaultCol;
        // One quiet block with a hairline gap to the next, like the regions below it.
        g.setColour(sectionCol.withAlpha(kAlphaRegionFill));
        g.fillRoundedRectangle(block.toFloat().withTrimmedRight(kBorderW), kRadiusXs);

        if (marker.markerId == selectedSectionId) {
            g.setColour(NormaLookAndFeel::colour(t.solid_fill));
            g.drawRoundedRectangle(block.toFloat().reduced(kBorderW), kRadiusXs, kFocusW);
        }
    }

    paintLeadIns(g, laneRect);
    paintSongVolume(g, laneRect);

    // The names last, so a fade never dims them.
    for (std::size_t i = 0; i < markers.size() && i < sections.size(); ++i) {
        const auto& marker = markers[i];
        const auto block = getArrangementSectionRect(sections[i].startBeat, sections[i].endBeat)
                               .getIntersection(laneRect.reduced(0, px(kSpace2)));

        if (block.isEmpty() || !block.intersects(timelineBounds))
            continue;

        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(font);
        const auto textArea = block.reduced(px(kSpace4), 0);
        g.drawText(text_fit::endEllipsis(marker.name, font, static_cast<float>(textArea.getWidth())),
                   textArea, juce::Justification::centredLeft, false);
    }

    if (dragMode == DragMode::arrangementBoundary && activeArrangementBoundaryId > 0) {
        const float x = beatToX(dragCurrentBeat);
        g.setColour(NormaLookAndFeel::colour(t.accent_text));
        g.fillRect(x - kBorderW * 0.5f, static_cast<float>(laneRect.getY()),
                   kBorderW, static_cast<float>(laneRect.getHeight()));
    }

    if (dragMode == DragMode::arrangementSection && dragDidMove) {
        const float x = beatToX(arrangementSectionDropBeat);
        g.setColour(NormaLookAndFeel::colour(t.accent_text));
        g.fillRect(x - kBorderW, static_cast<float>(laneRect.getY()),
                   kBorderW * 2.0f, static_cast<float>(laneRect.getHeight()));
    }

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(laneRect.getX(), laneRect.getBottom() - px(kBorderW),
               laneRect.getWidth(), px(kBorderW));
}

juce::Rectangle<int> ArrangeTimelineComponent::getLeadInBounds(int markerId) const
{
    if (edit != nullptr)
        for (const auto& place : LeadIns::places(*edit))
            if (place.markerId == markerId)
                return getArrangementSectionRect(place.from(), place.target);
    return {};
}

juce::String ArrangeTimelineComponent::getTooltip()
{
    return getTooltipAt(getMouseXYRelative());
}

juce::String ArrangeTimelineComponent::getTooltipAt(juce::Point<int> position) const
{
    if (edit == nullptr || ! timelineBounds.contains(position) || ! isOnSectionBlocks(position.y))
        return {};
    for (const auto& place : LeadIns::places(*edit))
        if (getArrangementSectionRect(place.from(), place.target).contains(position))
            if (const auto* section = MarkerController::findMarker(*edit, place.markerId))
                return "Into " + section->getName() + ": " + LeadIns::describe(*edit, place.markerId);
    return {};
}

void ArrangeTimelineComponent::paintLeadIns(juce::Graphics& g, juce::Rectangle<int> laneRect)
{
    const auto& t = laf.theme();
    const auto clip = laneRect.reduced(0, px(kSpace2)).getIntersection(timelineBounds.withY(laneRect.getY()).withHeight(laneRect.getHeight()));
    const auto font = laf.makeFont(norma::core::text::label);

    for (const auto& place : LeadIns::places(*edit)) {
        const auto whole = getArrangementSectionRect(place.from(), place.target);
        if (! whole.intersects(clip))
            continue;

        const juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(clip);
        const auto top = static_cast<float>(whole.getY()), bottom = static_cast<float>(whole.getBottom());
        const float end = beatToX(place.end()), target = beatToX(place.target) - kBorderW;

        // A build up opens like a crescendo, a tape stop closes.
        double build = -1.0;
        for (const double start : { place.roll, place.sweep, place.swell })
            if (start >= 0.0)
                build = build < 0.0 ? start : std::min(build, start);
        g.setColour(NormaLookAndFeel::colour(t.text_primary).withAlpha(kAlphaLeadIn));
        if (build >= 0.0) {
            juce::Path wedge;
            wedge.addTriangle(beatToX(build), bottom, end, top, end, bottom);
            g.fillPath(wedge);
        }
        if (place.tape >= 0.0) {
            juce::Path wedge;
            wedge.addTriangle(beatToX(place.tape), top, beatToX(place.tape), bottom, end, bottom);
            g.fillPath(wedge);
        }
        if (place.stop >= 0.0) {
            g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
            g.fillRect(juce::Rectangle<float>::leftTopRightBottom(end, top, target, bottom));
        }

        // Its name, at the end of it and only where it leaves the section's own name alone.
        const auto word = LeadInMenu::shortName(place.leadIn);
        const float width = std::ceil(text_fit::widthOf(font, word));
        const float right = (place.from() < place.end() ? end : target) - kSpace4;
        const auto label = juce::Rectangle<float>(right - width, top, width, bottom - top).getSmallestIntegerContainer();
        const auto blocks = ArrangementController::getSections(*edit);
        const auto before = std::find_if(blocks.begin(), blocks.end(), [&place](const auto& section) {
            return section.startBeat < place.target - kBeatEpsilon && section.endBeat > place.target - kBeatEpsilon * 2.0;
        });
        const float nameEnd = before != blocks.end() ? std::max(beatToX(before->startBeat), static_cast<float>(clip.getX())) + kSpace4
                                                           + text_fit::widthOf(font, before->name)
                                                     : static_cast<float>(clip.getX());
        if (static_cast<float>(label.getX()) >= std::max(nameEnd + kSpace8, beatToX(place.from()))) {
            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.setFont(font);
            g.drawText(word, label, juce::Justification::centredRight, false);
        }
    }
}

void ArrangeTimelineComponent::paintLeadInStops(juce::Graphics& g, const std::vector<LeadIns::Place>& places, const te::AudioTrack& track,
                                                juce::Rectangle<int> laneRect)
{
    if (ProjectController::isAuxBusTrack(track))
        return;
    for (const auto& place : places) {
        const auto& through = place.leadIn.playsThrough;
        if (place.stop < 0.0 || std::find(through.begin(), through.end(), track.itemID) != through.end())
            continue;
        g.setColour(NormaLookAndFeel::colour(laf.theme().surface_base).withAlpha(kAlphaSilentTrackVeil));
        g.fillRect(juce::Rectangle<float>::leftTopRightBottom(beatToX(place.stop), static_cast<float>(laneRect.getY()), beatToX(place.target),
                                                              static_cast<float>(laneRect.getBottom()))
                       .getIntersection(timelineBounds.toFloat()));
    }
}

void ArrangeTimelineComponent::paintChordLane(juce::Graphics& g,
                                              juce::Rectangle<int> laneRect)
{
    if (edit == nullptr)
        return;

    const auto& t = laf.theme();
    const int blockH = std::max(px(kSpace16), laneRect.getHeight() - px(kSpace8));
    const int blockY = laneRect.getY() + (laneRect.getHeight() - blockH) / 2;
    const int radius = px(kRadiusXs);

    // The chord name lives in the clip's pattern generator, so read it through the controller.
    const auto chords = ChordController::getChords(*edit);

    if (chords.empty() && chordField == nullptr) {
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText("Double-click a bar and type chords, such as Am Dm7 F G", laneRect.withTrimmedLeft(px(kSpace8)),
                   juce::Justification::centredLeft, true);
    }

    for (const auto& chord : chords) {
        const bool dragged = dragMode == DragMode::chordEnd && chord.clipId == draggedChordId;
        const int x1 = px(beatToX(chord.startBeat));
        const int x2 = px(beatToX(dragged ? std::max(chord.startBeat + 1.0, dragCurrentBeat) : chord.startBeat + chord.lengthBeats));

        if (x2 < timelineBounds.getX() || x1 > timelineBounds.getRight())
            continue;

        // A gap after each block, so neighbouring chords read as two.
        const auto block = juce::Rectangle<int>(x1, blockY,
                                                std::max(px(kSpace16), x2 - x1 - px(kSpace2)),
                                                blockH)
                               .getIntersection(laneRect.reduced(0, px(kSpace2)));
        if (block.isEmpty())
            continue;

        // Neutral: chords are a map to read, and the three inks mark who made what.
        // The second layer sets the block off from the lane in the light version too.
        for (const auto layer : { t.surface_raised, t.state_selected }) {
            g.setColour(NormaLookAndFeel::colour(layer));
            g.fillRoundedRectangle(block.toFloat(), static_cast<float>(radius));
        }

        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawFittedText(chord.name.isNotEmpty() ? chord.name : juce::String("Chord"),
                         block.reduced(px(kSpace4), 0),
                         juce::Justification::centredLeft,
                         1);
    }

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(laneRect.getX(), laneRect.getBottom() - px(kBorderW), laneRect.getWidth(), px(kBorderW));
}

void ArrangeTimelineComponent::paintLiveRecordingClip(juce::Graphics& g,
                                                      te::AudioTrack& track,
                                                      juce::Rectangle<int> laneRect)
{
    if (edit == nullptr || !edit->getTransport().isRecording())
        return;

    bool recordingThisTrack = false;
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0)
            && (instance->isRecording(track.itemID) || instance->isRecordingActive(track.itemID))) {
            recordingThisTrack = true;
            break;
        }
    }
    if (!recordingThisTrack)
        return;

    const double nowBeat = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
    paintLiveRecordingClipBlock(g, track, laneRect, recordStartBeat, nowBeat);
}

void ArrangeTimelineComponent::paintLiveRecordingClipForTest(juce::Graphics& g,
                                                             te::AudioTrack& track,
                                                             juce::Rectangle<int> laneRect,
                                                             double startBeat,
                                                             double nowBeat)
{
    paintLiveRecordingClipBlock(g, track, laneRect, startBeat, nowBeat);
}

void ArrangeTimelineComponent::paintLiveRecordingClipBlock(juce::Graphics& g,
                                                           te::AudioTrack& track,
                                                           juce::Rectangle<int> laneRect,
                                                           double startBeat,
                                                           double nowBeat)
{
    const double startB = std::min(startBeat, nowBeat);
    const float x1 = beatToX(startB);
    const float x2 = std::max(x1 + kSpace12, beatToX(nowBeat));

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto recCol = NormaLookAndFeel::colour(d.record);
    const auto rect = juce::Rectangle<float>(x1,
                                             static_cast<float>(laneRect.getY()) + kSpace4,
                                             x2 - x1,
                                             std::max(kSpace24, static_cast<float>(laneRect.getHeight()) - kSpace8));

    g.setColour(recCol.withAlpha(kAlphaRecordBlock));
    g.fillRoundedRectangle(rect, kRadiusSm);
    const auto headerF = rect.withHeight(std::min(kClipHeaderH, rect.getHeight()));
    g.setColour(recCol);
    if (!liveRecordHeaderPathValid || liveRecordHeaderPathBounds != headerF) {
        liveRecordHeaderPath = makeTopRoundedRect(headerF, kRadiusSm);
        liveRecordHeaderPathBounds = headerF;
        liveRecordHeaderPathValid = true;

        auto& p4 = arrangeP4Counters();
        if (p4.enabled)
            ++p4.recordHeaderPathBuilds;
    }
    g.fillPath(liveRecordHeaderPath);
    g.drawRoundedRectangle(rect.reduced(kBorderW * 0.5f), kRadiusSm, kFocusW);

    const auto trackName = track.getName();
    if (!liveRecordLabelValid || liveRecordLabelTrackId != track.itemID
        || liveRecordLabelTrackName != trackName) {
        liveRecordLabel = "Recording" + middotSep() + trackName;
        liveRecordLabelTrackId = track.itemID;
        liveRecordLabelTrackName = trackName;
        liveRecordLabelValid = true;

        auto& p4 = arrangeP4Counters();
        if (p4.enabled)
            ++p4.recordLabelBuilds;
    }

    const auto found = liveTakeLevels.find(track.itemID.getRawID());
    if (found != liveTakeLevels.end()) {
        const auto body = rect.withTrimmedTop(headerF.getHeight()).reduced(0.0f, kSpace2);
        const auto seen = g.getClipBounds().toFloat();
        const auto& levels = found->second;
        const auto beatBefore = [](const LiveTakeLevel& entry, double beat) { return entry.beat < beat; };
        auto entry = std::lower_bound(levels.begin(), levels.end(), xToBeat(seen.getX()), beatBefore);
        if (entry != levels.begin())
            --entry;

        g.setColour(recCol.withAlpha(kAlphaWaveform));
        for (; entry != levels.end(); ++entry) {
            // Each reading covers the time since the one before it.
            const float right = beatToX(entry->beat);
            const float left = entry == levels.begin() ? right - kBorderW : beatToX(std::prev(entry)->beat);
            if (left > seen.getRight())
                break;
            const float height = std::max(kBorderW, entry->level * body.getHeight());
            g.fillRect(juce::Rectangle<float>(std::max(x1, left), body.getCentreY() - height * 0.5f,
                                              std::max(kBorderW, right - std::max(x1, left)), height));
        }
    }

    g.setColour(NormaLookAndFeel::colour(t.solid_onFill));
    g.setFont(laf.makeFont(norma::core::text::label));
    text_fit::drawSingleLine(g, liveRecordLabel,
                             headerF.toNearestInt().reduced(px(kSpace6), 0),
                             juce::Justification::centredLeft, true);
}

//==============================================================================
void ArrangeTimelineComponent::setKomitesController(komites::KomitesController* newController)
{
    komitesController = newController;
    komitesFacts.clear();
    refreshKomitesFacts(true);
    headerHost.repaint();
    repaint();
}

komites::KomitesEngineService* ArrangeTimelineComponent::findKomitesService() const
{
    return edit != nullptr ? komites::KomitesEngineService::forEngine(edit->engine) : nullptr;
}

ArrangeTimelineComponent::KomitesHeaderFacts* ArrangeTimelineComponent::findKomitesFacts(
    const te::Track& track)
{
    const auto it = komitesFacts.find(track.itemID.getRawID());
    return it != komitesFacts.end() ? &it->second : nullptr;
}

const ArrangeTimelineComponent::KomitesHeaderFacts* ArrangeTimelineComponent::findKomitesFacts(
    const te::Track& track) const
{
    const auto it = komitesFacts.find(track.itemID.getRawID());
    return it != komitesFacts.end() ? &it->second : nullptr;
}

juce::Colour ArrangeTimelineComponent::komitesToneColour(komites::ui::Tone tone) const
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    switch (tone) {
        case komites::ui::Tone::live:      return NormaLookAndFeel::colour(d.ai_text);
        case komites::ui::Tone::waiting:   return NormaLookAndFeel::colour(t.status_working);
        case komites::ui::Tone::warning:   return NormaLookAndFeel::colour(t.status_blocked);
        case komites::ui::Tone::failed:    return NormaLookAndFeel::colour(t.status_failed);
        case komites::ui::Tone::recording: return NormaLookAndFeel::colour(d.record);
        case komites::ui::Tone::neutral:   break;
    }

    return NormaLookAndFeel::colour(t.text_secondary);
}

bool ArrangeTimelineComponent::refreshKomitesFacts(bool force)
{
    if (edit == nullptr) {
        komitesFacts.clear();
        return false;
    }

    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    bool badgeChanged = false;
    std::unordered_set<std::uint64_t> present;
    auto* service = findKomitesService();

    for (auto* audioTrack : te::getAudioTracks(*edit)) {
        if (audioTrack == nullptr || ! komites::KomitesController::isPlayerTrack(*audioTrack))
            continue;

        const auto key = audioTrack->itemID.getRawID();
        present.insert(key);

        auto& cached = komitesFacts[key];

        // The header word changes at human speed; four reads a second keep paint cheap.
        if (! force && cached.lastRefreshSeconds > 0.0 && now - cached.lastRefreshSeconds < 0.25)
            continue;

        cached.lastRefreshSeconds = now;

        komites::ui::TrackFacts facts;

        if (service != nullptr) {
            const auto trackId = audioTrack->itemID.toString();
            facts.live = service->getLiveState(trackId);

            // The service makes a core on first ask; players are the only tracks it should
            // ever make one for.
            if (auto core = service->coreForTrack(trackId)) {
                const auto late = core->getCounters().lateFrames.load(std::memory_order_relaxed);

                if (late > cached.lastLateFrames) {
                    cached.lastLateFrames = late;
                    cached.lastLateFrameSeconds = now;
                }

                facts.fallingBehind = now - cached.lastLateFrameSeconds <= 3.0;
                facts.takeHeard = core->isOwnPartHeard();
            }
        }

        if (controller != nullptr) {
            int takeCount = 0;
            bool comped = false;

            for (const auto& folder : controller->getTakeFolders(*audioTrack)) {
                takeCount += static_cast<int>(folder.takes.size());

                std::vector<int> compTakes;

                for (const auto& segment : folder.compSegments)
                    if (std::find(compTakes.begin(), compTakes.end(), segment.takeIndex) == compTakes.end())
                        compTakes.push_back(segment.takeIndex);

                if (compTakes.size() > 1)
                    comped = true;
            }

            facts.takeCount = takeCount;
            facts.comped = comped;
        }

        cached.hasCapturingPass = false;

        if (komitesController != nullptr) {
            if (auto pass = komitesController->getCapturingPass(*audioTrack)) {
                facts.capturing = true;
                facts.capturingTake = pass->takeNumber;
                cached.hasCapturingPass = true;
                cached.capturingStartSeconds = pass->startSeconds;
            }
        }

        const auto state = komites::KomitesController::PlayerState::fromValueTree(
            audioTrack->state.getChildWithName(komites::KomitesController::kStateNode));
        facts.listensToNothing = state.listensTo.size() == 1
                                 && state.listensTo[0] == komites::ui::kListenNothing;
        facts.frozen = FreezeController::isFrozen(*audioTrack);

        cached.roleGlyphs = komites::ui::roleGlyphs(state.role);

        std::vector<std::pair<double, double>> silent;
        if (std::any_of(state.sections.begin(), state.sections.end(), [](const auto& style) { return style.tacet; }))
            for (const auto& section : ArrangementController::getSections(*edit))
                if (std::any_of(state.sections.begin(), state.sections.end(), [&section](const auto& style) {
                        return style.tacet && style.markerId == section.markerId;
                    }))
                    silent.emplace_back(section.startBeat, section.endBeat);
        if (silent != cached.silentSections) {
            cached.silentSections = std::move(silent);
            repaint(timelineBounds);
        }

        auto styleLine = komites::ui::styleLine(state);
        const auto komitesPrefix = juce::String("Magenta") + middotSep();
        if (styleLine.startsWith(komitesPrefix))
            styleLine = styleLine.substring(komitesPrefix.length());
        cached.styleLine = styleLine;

        const auto badge = komites::ui::trackStateFor(facts);

        const bool badgeChangedThis = badge.glyph != cached.badge.glyph
                                      || badge.text != cached.badge.text
                                      || badge.tone != cached.badge.tone;
        if (badgeChangedThis)
            badgeChanged = true;

        // Cache the badge labels and their text widths; paint only picks one and adds the gap.
        if (badgeChangedThis || cached.badgeFontGeneration != komitesStyleGeneration) {
            if (cached.badgeFontGeneration != komitesStyleGeneration) {
                cached.badgeFont = laf.makeFont(norma::core::text::label);
                cached.badgeFontGeneration = komitesStyleGeneration;
            }

            cached.badgeLabelFull = badge.full();
            cached.badgeLabelCompact = badge.glyph;
            cached.badgeTextWidthFull = static_cast<int>(
                std::ceil(text_fit::widthOf(cached.badgeFont, cached.badgeLabelFull)));
            cached.badgeTextWidthCompact = static_cast<int>(
                std::ceil(text_fit::widthOf(cached.badgeFont, cached.badgeLabelCompact)));

            auto& p4 = arrangeP4Counters();
            if (p4.enabled)
                p4.komitesBadgeWidthMeasures += 2;
        }

        cached.facts = facts;
        cached.badge = badge;
    }

    for (auto it = komitesFacts.begin(); it != komitesFacts.end();) {
        if (present.count(it->first) == 0)
            it = komitesFacts.erase(it);
        else
            ++it;
    }

    return badgeChanged;
}

void ArrangeTimelineComponent::paintKomitesCapturingPass(juce::Graphics& g,
                                                         te::AudioTrack& track,
                                                         juce::Rectangle<int> laneRect)
{
    auto* facts = findKomitesFacts(track);
    if (edit == nullptr || facts == nullptr || ! facts->hasCapturingPass)
        return;

    const double startBeat = edit->tempoSequence
                                 .toBeats(te::TimePosition::fromSeconds(facts->capturingStartSeconds))
                                 .inBeats();
    const double nowBeat = edit->tempoSequence
                               .toBeats(edit->getTransport().getPosition())
                               .inBeats();
    paintKomitesCapturingPassBlock(g, track, laneRect, startBeat, nowBeat);
}

void ArrangeTimelineComponent::setKomitesCapturingPassForTest(te::AudioTrack& track,
                                                              bool active,
                                                              double startSeconds,
                                                              int takeNumber)
{
    refreshKomitesFacts(true);

    if (auto* facts = findKomitesFacts(track)) {
        facts->hasCapturingPass = active;
        facts->capturingStartSeconds = startSeconds;
        facts->facts.capturing = active;
        facts->facts.capturingTake = takeNumber;
    }
}

void ArrangeTimelineComponent::paintKomitesCapturingPassForTest(juce::Graphics& g,
                                                                te::AudioTrack& track,
                                                                juce::Rectangle<int> laneRect,
                                                                double startBeat,
                                                                double nowBeat)
{
    paintKomitesCapturingPassBlock(g, track, laneRect, startBeat, nowBeat);
}

void ArrangeTimelineComponent::paintKomitesCapturingPassBlock(juce::Graphics& g,
                                                              te::AudioTrack& track,
                                                              juce::Rectangle<int> laneRect,
                                                              double startBeat,
                                                              double nowBeat)
{
    auto* facts = findKomitesFacts(track);
    if (facts == nullptr || ! facts->hasCapturingPass)
        return;

    const float x1 = beatToX(std::min(startBeat, nowBeat));
    const float x2 = std::max(x1 + kSpace12, beatToX(nowBeat));

    if (x2 < static_cast<float>(timelineBounds.getX())
        || x1 > static_cast<float>(timelineBounds.getRight()))
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto rect = juce::Rectangle<float>(x1,
                                             static_cast<float>(laneRect.getY()) + kSpace4,
                                             x2 - x1,
                                             std::max(kSpace24, static_cast<float>(laneRect.getHeight()) - kSpace8));

    auto& p4 = arrangeP4Counters();

    // The gradient colours and the label font change with the look, not with the pass.
    if (! facts->passGradientReady || facts->passFontGeneration != komitesStyleGeneration) {
        const auto fillCol = NormaLookAndFeel::colour(d.track_player);
        facts->passGradient = juce::ColourGradient(fillCol.withAlpha(kAlphaRegionFill), 0.0f, 0.0f,
                                                   fillCol.withAlpha(kAlphaRegionFill), 0.0f, 1.0f,
                                                   false);
        facts->passGradient.point1 = { rect.getX(), rect.getY() };
        facts->passGradient.point2 = { rect.getX(), rect.getBottom() };
        facts->passFont = laf.makeFont(norma::core::text::label);
        facts->passGradientReady = true;
        facts->passFontGeneration = komitesStyleGeneration;

        if (p4.enabled) {
            ++p4.passGradientBuilds;
            ++p4.passFontBuilds;
        }
    } else {
        facts->passGradient.point1 = { rect.getX(), rect.getY() };
        facts->passGradient.point2 = { rect.getX(), rect.getBottom() };
    }

    g.setGradientFill(facts->passGradient);
    g.fillRoundedRectangle(rect, kRadiusSm);
    g.setColour(NormaLookAndFeel::colour(d.record));
    g.drawRoundedRectangle(rect.reduced(kBorderW * 0.5f), kRadiusSm, kFocusW);

    const int take = facts->facts.capturingTake > 0 ? facts->facts.capturingTake
                                                    : facts->facts.takeCount + 1;
    if (facts->passLabelTake != take) {
        facts->passLabel = "Take " + juce::String(take);
        facts->passLabelTake = take;

        if (p4.enabled)
            ++p4.passLabelBuilds;
    }

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(facts->passFont);
    text_fit::drawSingleLine(g, facts->passLabel,
                             rect.toNearestInt().reduced(px(kSpace6), 0),
                             juce::Justification::centredLeft, true);
}

std::uint32_t ArrangeTimelineComponent::getTrackAccentColorForTest(const te::Track& track) const
{
    return trackAccentColour(track, laf.daw());
}

juce::StringArray ArrangeTimelineComponent::getTrackRoleGlyphsForTest(const te::Track& track)
{
    refreshKomitesFacts(true);

    if (const auto* facts = findKomitesFacts(track))
        return facts->roleGlyphs;

    const auto state = komites::KomitesController::PlayerState::fromValueTree(
        track.state.getChildWithName(komites::KomitesController::kStateNode));
    return komites::ui::roleGlyphs(state.role);
}

juce::String ArrangeTimelineComponent::getTrackStyleLineForTest(const te::Track& track)
{
    refreshKomitesFacts(true);

    if (const auto* facts = findKomitesFacts(track))
        return facts->styleLine;

    const auto state = komites::KomitesController::PlayerState::fromValueTree(
        track.state.getChildWithName(komites::KomitesController::kStateNode));
    auto line = komites::ui::styleLine(state);
    const auto prefix = juce::String("Magenta") + middotSep();

    if (line.startsWith(prefix))
        line = line.substring(prefix.length());

    return line;
}

LiveSwitch* ArrangeTimelineComponent::getLiveSwitchForTest(const te::Track& track) const
{
    for (auto* w : headerWidgets)
        if (w != nullptr && w->trackId == track.itemID)
            return w->liveSwitch.get();

    return nullptr;
}

komites::ui::Badge ArrangeTimelineComponent::getTrackStateBadgeForTest(const te::Track& track)
{
    refreshKomitesFacts(true);

    if (auto* facts = findKomitesFacts(track))
        return facts->badge;

    return komites::ui::trackStateFor({});
}

bool ArrangeTimelineComponent::wouldDrawCapturingPassForTest(const te::Track& track)
{
    refreshKomitesFacts(true);

    if (auto* facts = findKomitesFacts(track))
        return facts->hasCapturingPass;

    return false;
}

void ArrangeTimelineComponent::refreshKomitesFactsForTest()
{
    refreshKomitesFacts(true);
    headerHost.repaint();
}

void ArrangeTimelineComponent::paintAutomationOverlay(juce::Graphics& g,
                                                      te::Track& track,
                                                      juce::Rectangle<int> laneRect)
{
    if (edit == nullptr)
        return;

    AutomationController automation(*edit);
    const auto ref = automation.getActiveAutomationParameter(track);

    if (ref.parameter == nullptr)
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto& curve = ref.parameter->getCurve();

    g.setColour(NormaLookAndFeel::colour(t.surface_sunken).withAlpha(kAlphaAutoVeil));
    g.fillRect(laneRect);

    const juce::String badgeText = ref.isVolume ? "Vol"
                                   : ref.isPan ? "Pan"
                                   : ref.isTrim ? "Trim"
                                   : ref.name.substring(0, 4);
    const auto badgeCol = d.track_audio; // the user's own moves; the text says which control

    auto badgeRect = getAutomationBadgeBounds(laneRect);
    g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
    g.fillRoundedRectangle(badgeRect.toFloat(), kRadiusXs);
    g.setColour(NormaLookAndFeel::colour(badgeCol));
    g.drawRoundedRectangle(badgeRect.toFloat(), kRadiusXs, kBorderW);
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawFittedText(badgeText, badgeRect, juce::Justification::centred, 1);

    // Plugin parameters also show "Plugin name N / Parameter" in a pill beside the badge, so two
    // instances of one plugin can be told apart. Volume, Pan and Trim are clear from the badge.
    if (ref.isPluginParameter) {
        const auto title = automationParameterTitle(ref);
        const auto titleFont = laf.makeFont(norma::core::text::label);
        const int maxTitleW = std::max(0, (badgeRect.getX() - px(kSpace4) - laneRect.getX()) / 2);
        const int titleW = std::min(maxTitleW,
                                    static_cast<int>(std::ceil(juce::GlyphArrangement::getStringWidth(titleFont, title)))
                                        + px(kSpace6) * 2);
        if (titleW > px(kSpace6) * 2) {
            const auto titleRect = juce::Rectangle<int>(badgeRect.getX() - px(kSpace4) - titleW,
                                                        badgeRect.getY(),
                                                        titleW,
                                                        badgeRect.getHeight());
            g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
            g.fillRoundedRectangle(titleRect.toFloat(), kRadiusXs);
            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.setFont(titleFont);
            g.drawFittedText(title, titleRect.reduced(px(kSpace6), 0), juce::Justification::centredRight, 1);
        }
    }

    const auto curveCol = NormaLookAndFeel::colour(badgeCol);

    if (automationScope == AutomationScope::region) {
        auto* clipOwner = dynamic_cast<te::ClipOwner*>(&track);

        if (clipOwner == nullptr)
            return;

        for (auto* clip : clipOwner->getClips()) {
            if (clip == nullptr)
                continue;

            const auto points = AutomationController::getRegionPoints(*clip, ref.parameter->paramID);

            if (points.empty())
                continue;

            const auto clipRect = getClipRect(*clip, laneRect);
            const double clipStart = te::toBeats(clip->getPosition().getStart(),
                                                 edit->tempoSequence).inBeats();
            juce::Graphics::ScopedSaveState clipClip(g);
            g.reduceClipRegion(clipRect);
            juce::Path regionPath;
            bool started = false;

            for (const auto& point : points) {
                const float pxX = beatToX(clipStart + point.beat);
                const float pxY = normalizedAutomationToY(point.value, laneRect);

                if (! started) {
                    regionPath.startNewSubPath(pxX, pxY);
                    started = true;
                } else {
                    regionPath.lineTo(pxX, pxY);
                }
            }

            if (started) {
                g.setColour(curveCol);
                g.strokePath(regionPath, juce::PathStrokeType(kFocusW));

                for (const auto& point : points) {
                    const float pxX = beatToX(clipStart + point.beat);
                    const float pxY = normalizedAutomationToY(point.value, laneRect);
                    g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
                    g.fillEllipse(pxX - kAutoNodeRadius, pxY - kAutoNodeRadius,
                                  kAutoNodeRadius * 2.0f, kAutoNodeRadius * 2.0f);
                    g.setColour(curveCol);
                    g.drawEllipse(pxX - kAutoNodeRadius, pxY - kAutoNodeRadius,
                                  kAutoNodeRadius * 2.0f, kAutoNodeRadius * 2.0f, kFocusW);
                }
            }
        }

        return;
    }

    const int totalPts = curve.getNumPoints();

    const auto pointValue = [&](int index) {
        return AutomationController::toNormalizedValue(*ref.parameter,
                                                       curve.getPointValue(index));
    };

    if (totalPts == 0) {
        const float y = normalizedAutomationToY(ref.parameter->getCurrentNormalisedValue(), laneRect);
        g.setColour(curveCol.withAlpha(kAlphaCurveLine));
        g.drawLine(static_cast<float>(laneRect.getX()), y,
                   static_cast<float>(laneRect.getRight()), y, kBorderW);
        return;
    }

    const auto clipLane = g.getClipBounds().getIntersection(laneRect);
    const double invPpb = 1.0 / std::max(1.0, pixelsPerBeat);
    const double viewLeftPx = static_cast<double>((clipLane.isEmpty() ? laneRect.getX() : clipLane.getX()) - timelineBounds.getX());
    const double viewRightPx = static_cast<double>((clipLane.isEmpty() ? laneRect.getRight() : clipLane.getRight()) - timelineBounds.getX());
    const double leftBeat = scrollBeats + (viewLeftPx - kSpace12) * invPpb;
    const double rightBeat = scrollBeats + (viewRightPx + kSpace12) * invPpb;

    auto pointBeat = [&](int idx) {
        return te::toBeats(curve.getPointPosition(idx), edit->tempoSequence).inBeats();
    };

    int lo = 0;
    int hi = totalPts;
    while (lo < hi) {
        const int mid = lo + (hi - lo) / 2;
        if (pointBeat(mid) < leftBeat)
            lo = mid + 1;
        else
            hi = mid;
    }
    const int firstIdx = std::max(0, lo - 1);

    lo = firstIdx;
    hi = totalPts;
    while (lo < hi) {
        const int mid = lo + (hi - lo) / 2;
        if (pointBeat(mid) <= rightBeat)
            lo = mid + 1;
        else
            hi = mid;
    }
    const int lastIdx = std::min(totalPts - 1, lo);

    struct AutoScreenPt {
        int index;
        float x;
        float y;
        float val;
    };
    std::vector<AutoScreenPt> screenPts;
    screenPts.reserve(static_cast<std::size_t>(lastIdx - firstIdx + 1));

    for (int index = firstIdx; index <= lastIdx; ++index) {
        const float val = pointValue(index);
        screenPts.push_back({ index, beatToX(pointBeat(index)),
                              normalizedAutomationToY(val, laneRect), val });
    }

    juce::Path path;
    const float startY = screenPts.front().y;
    const float startX = (firstIdx == 0) ? static_cast<float>(laneRect.getX()) : screenPts.front().x;
    path.startNewSubPath(startX, startY);

    for (const auto& pt : screenPts)
        path.lineTo(pt.x, pt.y);

    if (lastIdx == totalPts - 1)
        path.lineTo(static_cast<float>(laneRect.getRight()), screenPts.back().y);

    g.setColour(curveCol);
    g.strokePath(path, juce::PathStrokeType(kFocusW));

    const float minNodeX = static_cast<float>(laneRect.getX()) - kSpace12;
    const float maxNodeX = static_cast<float>(laneRect.getRight()) + kSpace12;
    for (const auto& pt : screenPts) {
        if (pt.x < minNodeX || pt.x > maxNodeX)
            continue;

        const bool isDraggingNode = (dragMode == DragMode::automationPoint
                                     && activeTrackId == track.itemID
                                     && activeAutomationPointIndex == pt.index);
        const bool isHoveredNode = (dragMode == DragMode::none
                                    && hoverTarget == HoverTarget::automationNode
                                    && hoverTrackId == track.itemID
                                    && hoverAutoPointIndex == pt.index);
        // Exact Norma scale radii (kSpace6 = 6 px active/hovered, kSpace4 = 4 px rest)
        const float r = (isDraggingNode || isHoveredNode) ? kAutoNodeActiveRadius : kAutoNodeRadius;
        g.setColour(NormaLookAndFeel::colour((isDraggingNode || isHoveredNode) ? t.solid_fill : t.surface_overlay));
        g.fillEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);
        g.setColour(curveCol);
        g.drawEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f, kFocusW);

        if (isDraggingNode) {
            auto pill = juce::Rectangle<int>(px(pt.x + kSpace8), px(pt.y - kIconLg * 0.5f), px(kAutoDbPillW), px(kIconLg));
            pill.setPosition(std::min(pill.getX(), laneRect.getRight() - pill.getWidth() - px(kSpace4)),
                             std::clamp(pill.getY(), laneRect.getY() + px(kSpace2), laneRect.getBottom() - pill.getHeight() - px(kSpace2)));
            g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
            g.fillRoundedRectangle(pill.toFloat(), kRadiusXs);
            g.setColour(NormaLookAndFeel::colour(t.line_edge));
            g.drawRoundedRectangle(pill.toFloat(), kRadiusXs, kBorderW);
            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.setFont(laf.makeFont(norma::core::text::label, true));
            g.drawFittedText(AutomationController::formatParameterValue(ref, pt.val),
                             pill, juce::Justification::centred, 1);
        }
    }
}

void ArrangeTimelineComponent::paintDisclosureGlyph(juce::Graphics& g,
                                                    juce::Rectangle<float> area,
                                                    bool expanded,
                                                    juce::Colour col) const
{
    juce::Path p;
    if (expanded) {
        p.addTriangle(area.getX(), area.getY() + area.getHeight() * 0.25f,
                      area.getRight(), area.getY() + area.getHeight() * 0.25f,
                      area.getCentreX(), area.getBottom() - area.getHeight() * 0.15f);
    } else {
        p.addTriangle(area.getX() + area.getWidth() * 0.25f, area.getY(),
                      area.getRight() - area.getWidth() * 0.15f, area.getCentreY(),
                      area.getX() + area.getWidth() * 0.25f, area.getBottom());
    }
    g.setColour(col);
    g.fillPath(p);
}

//==============================================================================
const ArrangeTimelineComponent::DisplayRow* ArrangeTimelineComponent::findRowAtTimelineY(int yInTimelineComponent) const noexcept
{
    const int contentY = yInTimelineComponent - timelineBounds.getY() + px(static_cast<float>(verticalScrollPx));
    for (const auto& row : displayRows) {
        if (contentY >= row.yTop && contentY < row.yTop + row.height)
            return &row;
    }
    return nullptr;
}

const ArrangeTimelineComponent::DisplayRow* ArrangeTimelineComponent::findRowAtHeaderY(int yInHeaderHost) const noexcept
{
    const int contentY = yInHeaderHost + px(static_cast<float>(verticalScrollPx));
    for (const auto& row : displayRows) {
        if (contentY >= row.yTop && contentY < row.yTop + row.height)
            return &row;
    }
    return nullptr;
}

juce::Rectangle<int> ArrangeTimelineComponent::getClipRect(const te::Clip& clip,
                                                           juce::Rectangle<int> laneRect) const
{
    const auto bRange = clip.getEditBeatRange();
    const float x1 = beatToX(bRange.getStart().inBeats());
    const float x2 = beatToX(bRange.getEnd().inBeats());
    return {
        px(x1),
        laneRect.getY() + px(kSpace4),
        std::max(px(kMinClipPx), px(x2 - x1)),
        std::max(px(kSpace24), laneRect.getHeight() - px(kSpace8))
    };
}

float ArrangeTimelineComponent::getFlexMarkerX(const te::WaveAudioClip& clip,
                                               juce::Rectangle<int> clipRect,
                                               double sourceSeconds) const
{
    const auto clipPos = clip.getPosition();
    const double clipLenSec = std::max(0.0001, clipPos.getLength().inSeconds());
    const double offsetSec = std::max(0.0, clipPos.getOffset().inSeconds());
    const double speed = std::max(0.01, clip.getSpeedRatio());

    double proportion = 0.0;

    if (clip.isLooping() && clip.getLoopLength().inSeconds() > 0.001) {
        // The waveform draws the loop repeated; a warp marker belongs to the
        // first repetition only.
        const double loopStart = std::max(0.0, clip.getLoopStart().inSeconds());
        const double loopEnd = loopStart + clip.getLoopLength().inSeconds();
        const double clamped = juce::jlimit(loopStart, loopEnd, sourceSeconds);
        proportion = (clamped - loopStart) / clipLenSec;
    } else {
        proportion = (sourceSeconds - offsetSec) / (clipLenSec * speed);
    }

    proportion = juce::jlimit(0.0, 1.0, proportion);
    return static_cast<float>(clipRect.getX())
           + static_cast<float>(proportion) * static_cast<float>(clipRect.getWidth());
}

double ArrangeTimelineComponent::getFlexMarkerSourceSecondsAt(const te::WaveAudioClip& clip,
                                                             juce::Rectangle<int> clipRect,
                                                             int x) const
{
    if (clipRect.getWidth() <= 0)
        return 0.0;

    const auto clipPos = clip.getPosition();
    const double clipLenSec = std::max(0.0001, clipPos.getLength().inSeconds());
    const double offsetSec = std::max(0.0, clipPos.getOffset().inSeconds());
    const double speed = std::max(0.01, clip.getSpeedRatio());
    const double proportion = juce::jlimit(
        0.0, 1.0,
        static_cast<double>(x - clipRect.getX()) / static_cast<double>(clipRect.getWidth()));

    if (clip.isLooping() && clip.getLoopLength().inSeconds() > 0.001) {
        const double loopStart = std::max(0.0, clip.getLoopStart().inSeconds());
        return loopStart + proportion * clipLenSec;
    }

    return offsetSec + proportion * clipLenSec * speed;
}

int ArrangeTimelineComponent::findFlexMarkerAt(const te::WaveAudioClip& clip,
                                               juce::Rectangle<int> clipRect,
                                               juce::Point<int> pos) const
{
    if (FlexController::getMode(clip) == FlexController::Mode::off)
        return -1;

    if (pos.y <= clipRect.getY() + px(kClipHeaderH) || pos.y > clipRect.getBottom())
        return -1;

    if (pos.x < clipRect.getX() - px(kHandleZone) || pos.x > clipRect.getRight() + px(kHandleZone))
        return -1;

    int bestIndex = -1;
    float bestDistance = static_cast<float>(px(kHandleZone));

    for (const auto& marker : FlexController::getMarkers(clip)) {
        const float markerX = getFlexMarkerX(clip, clipRect, marker.sourceSeconds);
        const float distance = std::abs(markerX - static_cast<float>(pos.x));

        if (distance <= bestDistance) {
            bestDistance = distance;
            bestIndex = marker.index;
        }
    }

    return bestIndex;
}

bool ArrangeTimelineComponent::moveFlexMarkerTo(te::WaveAudioClip& clip,
                                                juce::Rectangle<int> clipRect,
                                                int markerIndex,
                                                int x,
                                                bool beginTransaction)
{
    if (markerIndex < 0)
        return false;

    const double targetSeconds = getFlexMarkerSourceSecondsAt(clip, clipRect, x);
    return FlexController::moveMarker(clip, markerIndex, targetSeconds, beginTransaction);
}

int ArrangeTimelineComponent::addFlexMarkerAt(te::WaveAudioClip& clip,
                                              juce::Rectangle<int> clipRect,
                                              int x)
{
    const double sourceSeconds = getFlexMarkerSourceSecondsAt(clip, clipRect, x);
    return FlexController::addMarker(clip, sourceSeconds, sourceSeconds);
}

bool ArrangeTimelineComponent::removeFlexMarker(te::WaveAudioClip& clip, int markerIndex)
{
    if (markerIndex < 0)
        return false;

    return FlexController::removeMarker(clip, markerIndex);
}

std::optional<ProjectController::TakeFolderInfo> ArrangeTimelineComponent::findTakeFolderAt(juce::Point<int> pos, const DisplayRow& row) const
{
    if (edit == nullptr || controller == nullptr || ! rowHasClips(row))
        return {};

    const auto* track = te::findAudioTrackForID(*edit, row.trackId);
    if (track == nullptr || ! controller->hasTakeFolders(*track))
        return {};

    const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                               timelineBounds.getY() + row.yTop - px(static_cast<float>(verticalScrollPx)),
                                               timelineBounds.getWidth(),
                                               row.height);
    for (const auto& folder : controller->getTakeFolders(*track))
        if (getTakeFolderRect(folder, laneRect).contains(pos))
            return folder;
    return {};
}

te::Clip* ArrangeTimelineComponent::findClipAt(juce::Point<int> pos,
                                               const DisplayRow& row,
                                               juce::Rectangle<int>& outClipRect) const
{
    if (edit == nullptr || ! rowHasClips(row))
        return nullptr;

    auto* track = te::findAudioTrackForID(*edit, row.trackId);
    if (track == nullptr)
        return nullptr;

    const int scrollY = px(static_cast<float>(verticalScrollPx));
    const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                               timelineBounds.getY() + row.yTop - scrollY,
                                               timelineBounds.getWidth(),
                                               row.height);

    const auto& clips = track->getClips();
    for (int i = clips.size(); --i >= 0;) {
        auto* clip = clips.getUnchecked(i);
        if (clip == nullptr || static_cast<bool>(clip->state.getProperty("kantusTakeCompClip", false)))
            continue;
        const auto rect = getClipRect(*clip, laneRect);
        if (rect.contains(pos)) {
            outClipRect = rect;
            return clip;
        }
    }
    return nullptr;
}

te::EditItemID ArrangeTimelineComponent::findTakeClipAt(juce::Point<int> pos, const DisplayRow& row) const
{
    if (const auto folder = findTakeFolderAt(pos, row); folder.has_value())
        for (auto* clip : te::findAudioTrackForID(*edit, row.trackId)->getClips())
            if (controller->takesPlayedBy(*clip).second == folder->id
                && clip->getEditBeatRange().contains(te::BeatPosition::fromBeats(xToBeat(static_cast<float>(pos.x)))))
                return clip->itemID;
    return {};
}

bool ArrangeTimelineComponent::isClipSelected(te::EditItemID id) const noexcept
{
    return std::find(selectedClipIds.begin(), selectedClipIds.end(), id) != selectedClipIds.end();
}

void ArrangeTimelineComponent::setSingleClipSelection(te::EditItemID id)
{
    clearMarkerSelection();
    selectedClipIds.clear();
    if (id.isValid())
        selectedClipIds.push_back(id);
}

void ArrangeTimelineComponent::clearClipSelection()
{
    clearMarkerSelection();
    selectedClipIds.clear();
}

void ArrangeTimelineComponent::clearMarkerSelection()
{
    if (selectedMarkerId < 0 && selectedSectionId == 0)
        return;

    selectedMarkerId = -1;
    selectedSectionId = 0;
    repaint();
}

juce::String ArrangeTimelineComponent::toolDisplayName(ArrangeTool tool)
{
    switch (tool) {
        case ArrangeTool::pointer: return "Pointer";
        case ArrangeTool::pencil: return "Pencil";
        case ArrangeTool::eraser: return "Eraser";
        case ArrangeTool::scissors: return "Scissors";
        case ArrangeTool::join: return "Glue";
        case ArrangeTool::mute: return "Mute";
        case ArrangeTool::solo: return "Solo";
        case ArrangeTool::marquee: return "Marquee";
        case ArrangeTool::fade: return "Fade";
    }

    return "Pointer";
}

juce::Array<te::Clip*> ArrangeTimelineComponent::getSelectedClips() const
{
    juce::Array<te::Clip*> out;
    if (edit == nullptr)
        return out;

    for (auto id : selectedClipIds) {
        if (auto* clip = te::findClipForID(*edit, id))
            out.add(clip);
    }
    return out;
}

void ArrangeTimelineComponent::paintWithoutWaveform(juce::Graphics& g, juce::Rectangle<int> area,
                                                    const juce::File& file, juce::Colour line)
{
    const auto known = thumbnailFileExists.find(file.getFullPathName().toStdString());
    const bool gone = file != juce::File {} && known != thumbnailFileExists.end() && ! known->second;
    const auto font = laf.makeFont(norma::core::text::label);
    const juce::String word = "File missing";
    const int wordWidth = juce::GlyphArrangement::getStringWidthInt(font, word) + px(kSpace8);

    if (gone && area.getWidth() >= wordWidth) {
        auto place = area.removeFromLeft(wordWidth);
        g.setColour(NormaLookAndFeel::colour(laf.theme().text_primary));
        g.setFont(font);
        text_fit::drawSingleLine(g, word, place.withTrimmedLeft(px(kSpace4)), juce::Justification::centredLeft, true);
    }

    g.setColour(line);
    g.fillRect(area.getX(), area.getCentreY(), area.getWidth(), px(kBorderW));
}

juce::AudioThumbnail* ArrangeTimelineComponent::getOrCreateThumbnail(const juce::File& file,
                                                                    bool startAsyncLoad)
{
    const std::string key = file.getFullPathName().toStdString();

    // Each clip's file existence is checked once per edit state, not on every paint
    // (plan 22 item E-06).
    const auto existsIt = thumbnailFileExists.find(key);
    if (existsIt == thumbnailFileExists.end()) {
        auto& perf = perf_ui::arrangeCounters();
        if (perf.enabled)
            ++perf.thumbnailExistsChecks;

        const bool exists = file.existsAsFile();
        thumbnailFileExists.emplace(key, exists);

        if (!exists)
            return nullptr;
    } else if (!existsIt->second) {
        return nullptr;
    }

    if (auto it = thumbnails.find(key); it != thumbnails.end())
        return it->second.get();

    auto thumb = std::make_unique<juce::AudioThumbnail>(kThumbnailResolutionSamples, formatManager, thumbnailCache);
    thumb->addChangeListener(this);

    // A screenshot prewarm fills the thumbnail itself and must not race the cache thread.
    if (startAsyncLoad)
        thumb->setSource(new juce::FileInputSource(file));

    auto* raw = thumb.get();
    thumbnails.emplace(key, std::move(thumb));
    return raw;
}

te::VolumeAndPanPlugin* ArrangeTimelineComponent::getTrackVolumePlugin(te::Track& track) const
{
    if (auto* at = dynamic_cast<te::AudioTrack*>(&track))
        return at->getVolumePlugin();
    if (auto* ft = dynamic_cast<te::FolderTrack*>(&track))
        return ft->getVolumePlugin();
    return nullptr;
}

//==============================================================================
int ArrangeTimelineComponent::hitTestAutomationPoint(te::AutomationCurve& curve,
                                                     const te::AutomatableParameter& parameter,
                                                     juce::Rectangle<int> laneRect,
                                                     juce::Point<int> pos) const
{
    if (edit == nullptr)
        return -1;

    const float hitR = kHandleZone + kSpace2;
    for (int i = 0; i < curve.getNumPoints(); ++i) {
        const double beat = te::toBeats(curve.getPointPosition(i), edit->tempoSequence).inBeats();
        const float pxX = beatToX(beat);
        const float pxY = normalizedAutomationToY(
            AutomationController::toNormalizedValue(parameter, curve.getPointValue(i)), laneRect);
        const float dx = static_cast<float>(pos.x) - pxX;
        const float dy = static_cast<float>(pos.y) - pxY;
        if (dx * dx + dy * dy <= hitR * hitR)
            return i;
    }
    return -1;
}

float ArrangeTimelineComponent::evaluateAutomationYAt(const te::AutomationCurve& curve,
                                                      te::AutomatableParameter& parameter,
                                                      double beat,
                                                      juce::Rectangle<int> laneRect) const
{
    if (edit == nullptr || curve.getNumPoints() == 0)
        return normalizedAutomationToY(parameter.getCurrentNormalisedValue(), laneRect);

    const auto editPos = (curve.timeBase == te::AutomationCurve::TimeBase::beats)
                             ? te::EditPosition(te::BeatPosition::fromBeats(beat))
                             : te::EditPosition(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(beat)));
    const float value = curve.getValueAt(editPos, parameter.getCurrentValue());
    return normalizedAutomationToY(
        AutomationController::toNormalizedValue(parameter, value), laneRect);
}

float ArrangeTimelineComponent::yToNormalizedAutomation(float y, juce::Rectangle<int> laneRect) const noexcept
{
    const float top = static_cast<float>(laneRect.getY()) + kSpace6;
    const float bottom = static_cast<float>(laneRect.getBottom()) - kSpace6;
    const float span = std::max(kSpace4, bottom - top);
    return std::clamp(1.0f - (y - top) / span, 0.0f, 1.0f);
}

float ArrangeTimelineComponent::normalizedAutomationToY(float value, juce::Rectangle<int> laneRect) const noexcept
{
    const float top = static_cast<float>(laneRect.getY()) + kSpace6;
    const float bottom = static_cast<float>(laneRect.getBottom()) - kSpace6;
    const float clamped = std::clamp(value, 0.0f, 1.0f);
    return bottom - clamped * (bottom - top);
}

int ArrangeTimelineComponent::getAutomationModePillWidth() const
{
    // Wide enough for the longest mode name in the pill font, with padding either side; never below 24 px.
    const auto font = laf.makeFont(norma::core::text::label);
    float longest = 0.0f;
    for (const auto mode : { AutomationController::Mode::off, AutomationController::Mode::read,
                             AutomationController::Mode::touch, AutomationController::Mode::latch,
                             AutomationController::Mode::write })
        longest = std::max(longest, juce::GlyphArrangement::getStringWidth(font, automationModeName(mode)));

    return std::max(px(kSpace24), px(longest) + px(kSpace8));
}

int ArrangeTimelineComponent::getAutomationScopePillWidth() const
{
    const auto font = laf.makeFont(norma::core::text::label);
    return px(std::max(text_fit::widthOf(font, automationScopeName(true)), text_fit::widthOf(font, automationScopeName(false))))
           + px(kSpace8);
}

juce::Rectangle<int> ArrangeTimelineComponent::getAutomationModePillBounds(juce::Rectangle<int> rowRect) const
{
    const int h = px(kControlSm);
    const int w = getAutomationModePillWidth();
    // Two-row headers keep the name line clear: the pills ride the fader row instead.
    const bool twoRows = rowRect.getHeight() >= px(kTrackHeaderRowsH);
    const int y = rowRect.getY() + px(kSpace4)
                  + (twoRows ? px(kControlSm + kSpace2) : 0);
    return { rowRect.getRight() - px(kSpace8) - w, y, w, h };
}

juce::Rectangle<int> ArrangeTimelineComponent::getAutomationBadgeBounds(juce::Rectangle<int> laneRect) const
{
    return { laneRect.getRight() - px(kSpace6) - px(kAutoBadgeW),
             laneRect.getY() + px(kSpace4), px(kAutoBadgeW), px(kIconSm + kSpace4) };
}

juce::Rectangle<int> ArrangeTimelineComponent::getAutomationBadgeHitBounds(juce::Rectangle<int> laneRect) const
{
    // Drawn 18 px tall; the hit zone grows to the 24 px minimum, centred on the badge.
    const auto badge = getAutomationBadgeBounds(laneRect);
    return badge.withSizeKeepingCentre(badge.getWidth(), std::max(badge.getHeight(), px(kHitTargetMin)));
}

juce::Rectangle<int> ArrangeTimelineComponent::getAutomationScopePillBounds(juce::Rectangle<int> rowRect) const
{
    const auto mode = getAutomationModePillBounds(rowRect);
    const int w = getAutomationScopePillWidth();
    return mode.withX(mode.getX() - px(kSpace4) - w).withWidth(w);
}

juce::Rectangle<int> ArrangeTimelineComponent::getTrackBadgeBounds(juce::Rectangle<int> rowRect) const
{
    // Same box the header paints: the top line of the row, inset by the row gutters, badge on the right.
    const int gap4 = px(kSpace4);
    const int gap8 = px(kSpace8);
    auto topLine = juce::Rectangle<int>(rowRect.getX(), rowRect.getY() + gap4, rowRect.getWidth(), px(kControlSm))
                       .reduced(gap8, 0);
    return topLine.removeFromRight(px(kBadgeW)).withSizeKeepingCentre(px(kBadgeW), px(kIconLg));
}

juce::String ArrangeTimelineComponent::headerTooltipAt(juce::Point<int> pos)
{
    if (edit == nullptr)
        return {};

    const auto* row = findRowAtHeaderY(pos.y);
    if (row == nullptr)
        return {};

    const int scrollY = px(static_cast<float>(verticalScrollPx));
    const auto rowRect = juce::Rectangle<int>(0, row->yTop - scrollY, headerHost.getWidth(), row->height);

    // A Komites player's state word carries its own tooltip.
    if (auto* track = te::findTrackForID(*edit, row->trackId)) {
        if (komites::KomitesController::isPlayerTrack(*track)) {
            if (auto* facts = findKomitesFacts(*track)) {
                if (!facts->badgeBounds.isEmpty() && facts->badgeBounds.contains(pos)
                    && facts->badge.tooltip.isNotEmpty())
                    return facts->badge.tooltip;
            }
        }
    }

    if (row->kind == RowKind::audioTrack && automationVisible) {
        auto* track = te::findTrackForID(*edit, row->trackId);
        if (track == nullptr)
            return {};

        if (getAutomationModePillBounds(rowRect).contains(pos)) {
            AutomationController automation(*edit);
            return automationModeTooltip(automation.getTrackMode(*track));
        }

        if (getAutomationScopePillBounds(rowRect).contains(pos))
            return automationScopeTooltip(automationScope == AutomationScope::region);

        // Elsewhere on the row the badge and name tooltips below still apply.
    }

    const bool hasBadge = row->kind == RowKind::folderStack || row->kind == RowKind::audioTrack
                          || row->kind == RowKind::midiConductor;
    if (hasBadge && getTrackBadgeBounds(rowRect).contains(pos)) {
        if (auto* track = te::findTrackForID(*edit, row->trackId))
            return trackTypeBadgeTooltip(*track);
    }

    // A track name that does not fit in its header shows the full name.
    if (hasBadge && getTrackTitleRect(*row).contains(pos)) {
        if (auto* track = te::findTrackForID(*edit, row->trackId)) {
            auto nameWidth = getTrackTitleRect(*row).getWidth() - px(kSpace4);
            if (row->kind == RowKind::audioTrack)
                nameWidth -= px(kSpace16);
            if (automationVisible && row->kind == RowKind::audioTrack)
                nameWidth -= getAutomationScopePillWidth() + px(kSpace4) + getAutomationModePillWidth() + px(kSpace4);

            const auto name = track->getName();
            const auto nameFont = laf.makeFont(norma::core::text::strong);
            if (juce::GlyphArrangement::getStringWidth(nameFont, name) > static_cast<float>(nameWidth))
                return name;
        }
    }

    return {};
}

void ArrangeTimelineComponent::setShortcutTextProvider(ShortcutTextProvider provider)
{
    shortcutTextProvider = std::move(provider);
    updateShortcutTooltips();
}

juce::String ArrangeTimelineComponent::shortcutHint(const juce::String& commandId) const
{
    return shortcutTextProvider ? shortcutTextProvider(commandId) : juce::String();
}

juce::String ArrangeTimelineComponent::withShortcutHint(const juce::String& text, const juce::String& commandId) const
{
    const auto hint = shortcutHint(commandId);
    return hint.isEmpty() ? text : text + " (" + hint + ")";
}

int ArrangeTimelineComponent::primaryToolWidth() const
{
    const auto text = text_fit::widthOf(laf.makeFont(norma::core::text::label), toolDisplayName(primaryTool));
    return px(std::ceil(text) + norma::core::size::iconSm + kSpace4 + kSpace8 * 2.0f);
}

juce::String ArrangeTimelineComponent::primaryToolTooltip() const
{
    const auto hint = shortcutHint("kantus.tool.menu");
    return "Left click: " + toolDisplayName(primaryTool)
           + (hint.isEmpty() ? juce::String() : " (" + hint + " to choose)");
}

juce::String ArrangeTimelineComponent::secondaryToolTooltip() const
{
    return "Ctrl click: " + toolDisplayName(secondaryTool) + "";
}

void ArrangeTimelineComponent::updateShortcutTooltips()
{
    automationBtn.setTooltip(withShortcutHint("Automation: click in a lane to add a point, double-click a point to remove it",
                                              "kantus.view.automation"));
    addTrackBtn.setTooltip(withShortcutHint("New track", "kantus.track.new"));
    duplicateTrackBtn.setTooltip(withShortcutHint("New track with the same settings", "kantus.track.duplicate"));
    globalTracksBtn.setTooltip("Sections, chords and tempo (G)");

    if (primaryToolBtn != nullptr)
        primaryToolBtn->setTooltip(primaryToolTooltip());
    if (secondaryToolBtn != nullptr)
        secondaryToolBtn->setTooltip(secondaryToolTooltip());

    for (auto* w : headerWidgets) {
        if (w == nullptr)
            continue;

        w->muteBtn.setTooltip(withShortcutHint("Mute Track", "kantus.track.toggleMute"));
        w->soloBtn.setTooltip(withShortcutHint("Solo Track", "kantus.track.toggleSolo"));
    }
}

juce::String ArrangeTimelineComponent::getTrackMuteTooltipForTest(te::EditItemID trackId)
{
    for (auto* w : headerWidgets) {
        if (w != nullptr && w->trackId == trackId)
            return w->muteBtn.getTooltip();
    }

    return {};
}

juce::String ArrangeTimelineComponent::getTrackTypeBadgeForTest(const te::Track& track) const
{
    return trackTypeBadge(track);
}

void ArrangeTimelineComponent::setTrackRowHeightForTest(int height)
{
    trackRowHeight = std::clamp(height, px(kMinTrackH), px(kMaxTrackH));
    refreshFromEdit();
    resized();
}

juce::Rectangle<int> ArrangeTimelineComponent::getTrackHeaderFaderBoundsForTest(int widgetIndex) const
{
    if (widgetIndex < 0 || widgetIndex >= headerWidgets.size())
        return {};

    return headerWidgets.getUnchecked(widgetIndex)->volumeSlider.getBounds();
}

bool ArrangeTimelineComponent::isTrackHeaderFaderVisibleForTest(int widgetIndex) const
{
    if (widgetIndex < 0 || widgetIndex >= headerWidgets.size())
        return false;

    return headerWidgets.getUnchecked(widgetIndex)->volumeSlider.isVisible();
}

juce::String ArrangeTimelineComponent::getAutomationModePillTextForTest(te::Track& track) const
{
    if (edit == nullptr)
        return {};

    AutomationController automation(*edit);
    const int pillInnerWidth = getAutomationModePillBounds({}).getWidth() - px(kSpace4);
    return automationModePillLabel(automation.getTrackMode(track),
                                   laf.makeFont(norma::core::text::label), pillInnerWidth);
}

juce::String ArrangeTimelineComponent::getAutomationModeTooltipForTest(te::Track& track) const
{
    if (edit == nullptr)
        return {};

    AutomationController automation(*edit);
    return automationModeTooltip(automation.getTrackMode(track));
}

juce::String ArrangeTimelineComponent::getTrackTypeBadgeTooltipForTest(const te::Track& track) const
{
    return trackTypeBadgeTooltip(track);
}

juce::Point<int> ArrangeTimelineComponent::getAutomationPillCentreForTest(bool scopePill) const
{
    for (const auto& row : displayRows) {
        if (row.kind != RowKind::audioTrack)
            continue;

        const int scrollY = px(static_cast<float>(verticalScrollPx));
        const auto rowRect = juce::Rectangle<int>(0, row.yTop - scrollY, headerHost.getWidth(), row.height);
        return (scopePill ? getAutomationScopePillBounds(rowRect) : getAutomationModePillBounds(rowRect)).getCentre();
    }

    return {};
}

juce::String ArrangeTimelineComponent::getAutomationScopePillTextForTest() const
{
    return automationScopeName(automationScope == AutomationScope::region);
}

juce::String ArrangeTimelineComponent::getAutomationScopeTooltipForTest() const
{
    return automationScopeTooltip(automationScope == AutomationScope::region);
}

juce::PopupMenu ArrangeTimelineComponent::buildAutomationParameterMenu(te::Track& track) const
{
    juce::PopupMenu menu;

    if (edit == nullptr)
        return menu;

    // Item ids are indices into collectParameters(track) plus one, so the callback can map them back.
    const auto parameters = AutomationController::collectParameters(track);
    const auto active = getActiveAutomationParameterIdForTrack(track);
    const int disabledId = static_cast<int>(parameters.size()) + 1;

    bool hasTrackItems = false;

    for (std::size_t i = 0; i < parameters.size(); ++i) {
        const auto& ref = parameters[i];

        if (ref.parameter == nullptr || ref.isPluginParameter)
            continue;

        menu.addItem(static_cast<int>(i) + 1, ref.name, true, ref.key == active);
        hasTrackItems = true;
    }

    std::vector<const te::Plugin*> plugins;

    for (auto* plugin : track.pluginList.getPlugins()) {
        if (isAutomationInsertPlugin(plugin))
            plugins.push_back(plugin);
    }

    if (hasTrackItems && ! plugins.empty())
        menu.addSeparator();

    for (const auto* plugin : plugins) {
        juce::PopupMenu pluginMenu;
        bool hasParameters = false;
        bool containsActive = false;

        for (std::size_t i = 0; i < parameters.size(); ++i) {
            const auto& ref = parameters[i];

            if (ref.parameter == nullptr || ref.parameter->getPlugin() != plugin)
                continue;

            const bool ticked = ref.key == active;
            pluginMenu.addItem(static_cast<int>(i) + 1, ref.name, true, ticked);
            hasParameters = true;
            containsActive = containsActive || ticked;
        }

        if (! hasParameters)
            pluginMenu.addItem(disabledId, "Nothing to automate", false);

        menu.addSubMenu(automationPluginTitle(*plugin), pluginMenu, true, juce::Image(), containsActive);
    }

    return menu;
}

void ArrangeTimelineComponent::showAutomationParameterMenu(te::Track& track, juce::Point<int> screenPos)
{
    if (edit == nullptr)
        return;

    const auto parameters = AutomationController::collectParameters(track);
    auto menu = buildAutomationParameterMenu(track);

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    const te::EditItemID trackId = track.itemID;
    menu.showMenuAsync(
        juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, 1, 1 }),
        [safeThis, trackId, parameters](int result) {
            if (safeThis == nullptr || result <= 0
                || result > static_cast<int>(parameters.size()))
                return;

            auto* target = te::findTrackForID(*safeThis->edit, trackId);

            if (target == nullptr)
                return;

            const auto& ref = parameters[static_cast<std::size_t>(result - 1)];

            if (ref.parameter != nullptr)
                safeThis->setActiveAutomationParameterForTrack(*target, ref.key);

            safeThis->repaint();
        });
}

//==============================================================================
void ArrangeTimelineComponent::selectHeaderRow(const DisplayRow& row)
{
    if ((row.kind == RowKind::audioTrack || row.kind == RowKind::midiConductor)
        && row.audioTrackIndex >= 0) {
        selectedTrackIndex = row.audioTrackIndex;

        if (row.kind == RowKind::midiConductor && controller != nullptr && edit != nullptr) {
            if (auto* conductor = dynamic_cast<te::AudioTrack*>(
                    te::findTrackForID(*edit, row.trackId))) {
                controller->prepareLiveMidiForTrack(*conductor);
                lastLiveMidiTargetId = conductor->itemID;
            }
        }

        if (onTrackSelected)
            onTrackSelected(selectedTrackIndex);
    } else if (row.kind == RowKind::folderStack && edit != nullptr) {
        // A kit folder behaves like Logic's Drum Machine Designer stack: selecting the
        // folder aims the live keyboard at its conductor. A MIDI summing stack aims the
        // keyboard at the stack conductor that carries its MIDI clips.
        if (auto* folder = dynamic_cast<te::FolderTrack*>(te::findTrackForID(*edit, row.trackId))) {
            te::AudioTrack* targetConductor = nullptr;
            if (TrackStacks::kindOf(folder) == TrackStacks::Kind::midiSumming) {
                if (auto* conductor = TrackStacks::findConductor(*folder)) {
                    if (controller != nullptr) {
                        controller->prepareLiveMidiForStack(*folder);
                        lastLiveMidiTargetId = conductor->itemID;
                    }
                    targetConductor = conductor;
                }
            } else if (auto* conductor = DrumMachineKitController::resolveDrummerTarget(*folder)) {
                if (controller != nullptr) {
                    controller->prepareLiveMidiForTrack(*conductor);
                    lastLiveMidiTargetId = conductor->itemID;
                }
                targetConductor = conductor;
            }

            if (targetConductor != nullptr) {
                const int conductorIdx = te::getAudioTracks(*edit).indexOf(targetConductor);
                if (conductorIdx >= 0) {
                    selectedTrackIndex = conductorIdx;
                    if (onTrackSelected)
                        onTrackSelected(selectedTrackIndex);
                }
            }
        }
    }

    headerHost.repaint();
    repaint();
}

bool ArrangeTimelineComponent::selectHeaderRowForTest(te::Track& track)
{
    for (const auto& row : displayRows) {
        if (row.trackId == track.itemID) {
            selectHeaderRow(row);
            return true;
        }
    }

    return false;
}

void ArrangeTimelineComponent::handleHeaderMouseDown(const juce::MouseEvent& event)
{
    grabKeyboardFocus();
    commitInlineRename(true);
    clearMarkerSelection();
    if (edit == nullptr)
        return;

    const auto* row = findRowAtHeaderY(event.getPosition().y);
    if (row == nullptr)
        return;

    if (row->kind == RowKind::arrangementLane) {
        const auto addRect = getArrangementAddBounds().translated(0, -timelineBounds.getY());

        if (addRect.contains(event.getPosition()) && MarkerController::appendSection(*edit).ok) {
            if (onEditChanged)
                onEditChanged();

            headerHost.repaint();
            repaint();
        }

        return;
    }

    if (automationVisible && row->kind == RowKind::audioTrack) {
        if (auto* track = te::findTrackForID(*edit, row->trackId)) {
            const int scrollY = px(static_cast<float>(verticalScrollPx));
            const auto rowRect = juce::Rectangle<int>(0, row->yTop - scrollY,
                                                      headerHost.getWidth(), row->height);
            const auto pos = event.getPosition();

            if (getAutomationModePillBounds(rowRect).contains(pos)) {
                showAutomationModeMenu(*edit, *track, headerHost.localAreaToGlobal(getAutomationModePillBounds(rowRect)),
                                       [safeThis = juce::Component::SafePointer<ArrangeTimelineComponent>(this)] {
                                           if (safeThis == nullptr)
                                               return;
                                           if (safeThis->onEditChanged)
                                               safeThis->onEditChanged();
                                           safeThis->repaint();
                                       });
                return;
            }

            if (getAutomationScopePillBounds(rowRect).contains(pos)) {
                automationScope = automationScope == AutomationScope::track
                                      ? AutomationScope::region
                                      : AutomationScope::track;
                repaint();
                return;
            }
        }
    }

    if (row->kind == RowKind::chordLane) {
        if (getChordAddBounds().translated(0, -timelineBounds.getY()).contains(event.getPosition()))
            beginTypingChords(edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats());
        return;
    }

    if (row->kind == RowKind::takeLane) {
        if (event.mods.isPopupMenu()) {
            if (auto* at = te::findAudioTrackForID(*edit, row->trackId); at != nullptr && controller != nullptr)
                if (const auto folder = controller->getTakeFolder(*at, row->takeFolderId))
                    showTakeFolderChooserMenu(*at, *folder, event.getScreenPosition());
            return;
        }
        if (auto* audioTrack = te::findAudioTrackForID(*edit, row->trackId); audioTrack != nullptr && controller != nullptr) {
            selectedTakeFolderTrackId = row->trackId;
            selectedTakeFolderId = row->takeFolderId;
            selectedTakeIndex = row->takeIndex;
            const int tIdx = te::getAudioTracks(*edit).indexOf(audioTrack);
            if (onTakeSelectRequested && tIdx >= 0) {
                onTakeSelectRequested(tIdx, row->takeFolderId, row->takeIndex);
            } else if (controller->selectActiveTake(*audioTrack, row->takeFolderId, row->takeIndex)) {
                if (onEditChanged)
                    onEditChanged();
                headerHost.repaint();
                repaint();
            }
        }
        return;
    }

    if (row->kind == RowKind::audioTrack || row->kind == RowKind::folderStack)
        selectHeaderRow(*row);

    if (event.mods.isPopupMenu()) {
        if (auto* tr = te::findTrackForID(*edit, row->trackId))
            showTrackContextMenu(*tr, event.getScreenPosition());
    }
}

void ArrangeTimelineComponent::handleHeaderMouseDoubleClick(const juce::MouseEvent& event)
{
    if (edit == nullptr)
        return;

    const auto* row = findRowAtHeaderY(event.getPosition().y);
    if (row == nullptr || row->kind == RowKind::takeLane || row->kind == RowKind::arrangementLane)
        return;

    if (row->kind == RowKind::chordLane)
        return;

    auto* tr = te::findTrackForID(*edit, row->trackId);
    if (tr == nullptr)
        return;

    const auto titleRect = getTrackTitleRect(*row);
    if (titleRect.contains(event.getPosition())) {
        beginInlineRename(*tr, titleRect);
        return;
    }

    if (auto* audio = dynamic_cast<te::AudioTrack*>(tr);
        audio != nullptr && komites::KomitesController::isPlayerTrack(*audio)
        && onKomitesPlayerHeaderDoubleClicked)
        onKomitesPlayerHeaderDoubleClicked(*audio);
}

//==============================================================================
bool ArrangeTimelineComponent::keyPressed(const juce::KeyPress& key)
{
    // Single-key shortcuts never fire while editing text (NRM-ACC-012).
    if (dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) != nullptr)
        return false;

    const auto mods = key.getModifiers();
    const int code = key.getKeyCode();
    const int lowerCode = (code >= 'A' && code <= 'Z') ? (code - 'A' + 'a') : code;

    if (lowerCode == 't' && ! mods.isAnyModifierKeyDown()) {
        showToolMenu(false);
        return true;
    }

    if (selectedSectionId > 0
        && (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
        && ! mods.isAnyModifierKeyDown()) {
        deleteArrangementSection(selectedSectionId);
        return true;
    }

    if (selectedMarkerId >= 0
        && (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
        && ! mods.isAnyModifierKeyDown()) {
        deleteSelectedMarkerForTest();
        return true;
    }

    // Ctrl+<Key> commands: ALWAYS inspect key.getKeyCode() (never getTextCharacter() on Windows!)
    if (mods.isCommandDown() && !mods.isShiftDown() && !mods.isAltDown()) {
        if (lowerCode == 'c') { copySelection(); return true; }
        if (lowerCode == 'x') { cutSelection(); return true; }
        if (lowerCode == 'v') { pasteAtPlayhead(); return true; }
        if (lowerCode == 'd') { duplicateSelection(); return true; }
        if (lowerCode == 'r') { repeatSelection(); return true; }
        if (lowerCode == 't') { splitAtPlayhead(); return true; }
        if (lowerCode == 'a') { selectAllClips(); return true; }
        if (lowerCode == 'm') { toggleMuteSelection(); return true; }
        if (lowerCode == 'j') { joinSelection(); return true; }
        if (lowerCode == 'u') { setCycleToSelection(); return true; }
        if (code == juce::KeyPress::rightKey) { zoomHorizontal(kZoomKeyStep); return true; }
        if (code == juce::KeyPress::leftKey) { zoomHorizontal(1.0 / kZoomKeyStep); return true; }
        if (code == juce::KeyPress::upKey) { zoomVertical(px(kSpace8)); return true; }
        if (code == juce::KeyPress::downKey) { zoomVertical(-px(kSpace8)); return true; }
    }

    // Alt+Left / Alt+Right -> Nudge selected clips by active snap division
    if (mods.isAltDown() && !mods.isCommandDown() && !mods.isShiftDown()) {
        if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey) {
            const bool right = code == juce::KeyPress::rightKey;
            double step = (snapDivisionBeats > kBeatEpsilon) ? snapDivisionBeats : 0.25;
            const double effectiveDivision = getEffectiveSnapBeats();

            if (edit != nullptr && effectiveDivision >= (kBeatsPerBarSnap - kBeatEpsilon)) {
                double anchorBeat = -1.0;

                for (auto* clip : getSelectedClips()) {
                    if (clip == nullptr)
                        continue;
                    const double startBeat = clip->getStartBeat().inBeats();
                    if (anchorBeat < 0.0 || startBeat < anchorBeat)
                        anchorBeat = startBeat;
                }

                if (anchorBeat >= 0.0) {
                    const auto& sequence = edit->tempoSequence;
                    const int bar = tempoGrid::barNumberForBeat(sequence, anchorBeat);
                    const double currentBarStart = tempoGrid::beatForBarNumber(sequence, bar);
                    const double nextBarStart = tempoGrid::beatForBarNumber(sequence, bar + 1);
                    const double thisBarLength = nextBarStart - currentBarStart;

                    if (right)
                        step = thisBarLength;
                    else if (bar > 1)
                        step = currentBarStart - tempoGrid::beatForBarNumber(sequence, bar - 1);
                    else
                        step = thisBarLength;
                } else {
                    step = 0.0;
                }
            }

            if (right)
                nudgeSelection(step);
            else
                nudgeSelection(-step);
            return true;
        }
    }

    // Unmodified single-key shortcuts
    if (!mods.isAnyModifierKeyDown()) {
        if (lowerCode == 'a') { setAutomationVisible(!automationVisible); return true; }
        if (lowerCode == 'z') { zoomToSelection(); return true; }
        if (lowerCode == 'l') { toggleLoopSelection(); return true; }
        if (lowerCode == 'u') { setCycleToSelection(); return true; }
        if (lowerCode == 'm') { toggleSelectedTrackMute(); return true; }
        if (lowerCode == 's') { toggleSelectedTrackSolo(); return true; }
        if (code == ',' || key.getTextCharacter() == ',') { stepPlayheadByBars(-1); return true; }
        if (code == '.' || key.getTextCharacter() == '.') { stepPlayheadByBars(1); return true; }
        if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey) {
            deleteSelection();
            return true;
        }
        if (code == juce::KeyPress::escapeKey) {
            if (dragMode != DragMode::none) {
                cancelActiveDrag();
                return true;
            }
            if (hasMarqueeRange) {
                clearMarqueeRange();
                repaint();
                return true;
            }
        }
    }

    return false;
}

void ArrangeTimelineComponent::mouseDown(const juce::MouseEvent& event)
{
    grabKeyboardFocus();
    commitInlineRename(true);
    if (mapValueEditor != nullptr)
        commitMapValueEdit(true);

    if (edit == nullptr)
        return;

    const auto pos = event.getPosition();
    clearMarkerSelection();
    dragMode = DragMode::none;
    firstClickAddedPoint = firstClickAddedPoint && event.getNumberOfClicks() > 1;
    dragStartPos = pos;
    dragCurrentPos = pos;
    dragStartBeat = xToBeat(static_cast<float>(pos.x));
    dragCurrentBeat = dragStartBeat;
    dragDidMove = false;
    dragTransactionOpened = false;
    dragIsAltDuplicate = false;
    altDuplicateCreated = false;
    lastClipDragWriteMs = 0.0;
    clipDragWritePending = false;
    initialClipStates.clear();
    activeClipId = {};
    activeTrackId = {};
    activeArrangementBoundaryId = -1;
    arrangementSectionDropBeforeId = 0;
    arrangementSectionDropBeat = 0.0;
    activeTakeIndex = -1;
    activeAutomationPointIndex = -1;
    activeFlexClipId = {};
    activeFlexMarkerIndex = -1;
    flexMarkerDragRect = {};

    if (const auto* note = findLaneNoteAt(pos); note != nullptr && onLaneNoteClicked) {
        const auto clicked = *note;
        onLaneNoteClicked(clicked, event.getScreenPosition());
        return;
    }

    // 0. Right-click isolation FIRST across ruler, take lanes, automation, clips & empty timeline
    if (event.mods.isPopupMenu()) {
        if (getTempoLaneBounds().contains(pos)) {
            const int index = hitTestTempoPoint(pos);
            if (index >= 0)
                showTempoPointMenu(index, event.getScreenPosition());
            else
                showMapLaneMenu(true, snapBeat(xToBeat(static_cast<float>(pos.x)), false),
                                event.getScreenPosition());
            return;
        }
        if (getSignatureLaneBounds().contains(pos)) {
            const int index = hitTestSignaturePoint(pos);
            if (index >= 0)
                showSignaturePointMenu(index, event.getScreenPosition());
            else
                showMapLaneMenu(false, snapBeat(xToBeat(static_cast<float>(pos.x)), false),
                                event.getScreenPosition());
            return;
        }
        if (rulerBounds.contains(pos)) {
            showRulerContextMenu(event.getScreenPosition());
            return;
        }
        if (!timelineBounds.contains(pos))
            return;

        const auto* row = findRowAtTimelineY(pos.y);
        if (row != nullptr && row->kind == RowKind::takeLane) {
            if (auto* at = te::findAudioTrackForID(*edit, row->trackId); at != nullptr && controller != nullptr) {
                if (const auto folder = controller->getTakeFolder(*at, row->takeFolderId))
                    showTakeFolderChooserMenu(*at, *folder, event.getScreenPosition());
            }
            return;
        }

        if (row != nullptr && row->kind == RowKind::chordLane) {
            showChordMenu(xToBeat(static_cast<float>(pos.x)), event.getScreenPosition());
            return;
        }

        if (row != nullptr && row->kind == RowKind::arrangementLane) {
            const double clickBeat = juce::jmax(0.0, snapBeat(xToBeat(static_cast<float>(pos.x)), false));
            const int sectionId = findArrangementSectionAt(pos);

            if (auto* flag = findMarkerFlagAt(pos)) {
                selectedMarkerId = flag->getMarkerID();
                repaint(getArrangementLaneBounds());
                showMarkerMenu(selectedMarkerId, clickBeat, event.getScreenPosition());
            } else if (sectionId == 0) {
                showMarkerMenu(0, clickBeat, event.getScreenPosition());
            } else {
                sectionMenuBeat = clickBeat;
                selectedSectionId = sectionId;
                if (onSectionSelected)
                    onSectionSelected(sectionId);
                repaint(getArrangementLaneBounds());

                auto menu = buildArrangementSectionMenu(sectionId);
                juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
                const auto screenPos = event.getScreenPosition();
                menu.showMenuAsync(
                    juce::PopupMenu::Options().withTargetScreenArea(
                        { screenPos.x, screenPos.y, px(kBorderW), px(kBorderW) }),
                    [safeThis, sectionId](int result) {
                        if (safeThis == nullptr || result == 0)
                            return;

                        safeThis->handleArrangementSectionMenuResult(sectionId, result);
                    });
            }

            return;
        }

        if (row != nullptr && automationVisible) {
            if (auto* track = te::findTrackForID(*edit, row->trackId)) {
                const auto activeRef = AutomationController(*edit).getActiveAutomationParameter(*track);
                if (activeRef.parameter != nullptr) {
                    const int scrollY = px(static_cast<float>(verticalScrollPx));
                    const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                                               timelineBounds.getY() + row->yTop - scrollY,
                                                               timelineBounds.getWidth(),
                                                               row->height);
                    if (removeAutomationPointAt(*track, *activeRef.parameter, laneRect, pos)) {
                        if (onEditChanged)
                            onEditChanged();
                        repaint();
                        return;
                    }
                }
            }
        }

        if (row != nullptr && rowHasClips(*row)) {
            if (row->kind == RowKind::audioTrack && row->audioTrackIndex >= 0
                && selectedTrackIndex != row->audioTrackIndex) {
                selectedTrackIndex = row->audioTrackIndex;
                if (onTrackSelected)
                    onTrackSelected(selectedTrackIndex);
                headerHost.repaint();
            }

            // A recording with takes is drawn over its regions, so it comes before them.
            if (auto* at = te::findAudioTrackForID(*edit, row->trackId); at != nullptr && controller != nullptr) {
                const juce::Rectangle<int> laneRect(timelineBounds.getX(),
                                                    timelineBounds.getY() + row->yTop - px(static_cast<float>(verticalScrollPx)),
                                                    timelineBounds.getWidth(), row->height);
                for (const auto& folder : controller->getTakeFolders(*at))
                    if (getTakeFolderRect(folder, laneRect).contains(pos)) {
                        selectedTakeFolderTrackId = row->trackId;
                        selectedTakeFolderId = folder.id;
                        selectedTakeIndex = -1;
                        showTakeFolderChooserMenu(*at, folder, event.getScreenPosition());
                        repaint();
                        return;
                    }
            }

            juce::Rectangle<int> clipRect;
            if (auto* clip = findClipAt(pos, *row, clipRect)) {
                if (!isClipSelected(clip->itemID)) {
                    setSingleClipSelection(clip->itemID);
                    repaint();
                }

                if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip)) {
                    const int flexIndex = findFlexMarkerAt(*wave, clipRect, pos);
                    if (flexIndex >= 0) {
                        juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
                        const te::EditItemID clipId = clip->itemID;
                        juce::PopupMenu markerMenu;
                        markerMenu.addItem(1, "Delete Flex Marker");

                        const auto screenPos = event.getScreenPosition();
                        markerMenu.showMenuAsync(
                            juce::PopupMenu::Options().withTargetScreenArea(
                                { screenPos.x, screenPos.y, px(kBorderW), px(kBorderW) }),
                            [safeThis, clipId, flexIndex](int result) {
                                if (safeThis == nullptr || result != 1 || safeThis->edit == nullptr)
                                    return;

                                auto* target = dynamic_cast<te::WaveAudioClip*>(
                                    te::findClipForID(*safeThis->edit, clipId));
                                if (target == nullptr)
                                    return;

                                if (safeThis->removeFlexMarker(*target, flexIndex)) {
                                    if (safeThis->onEditChanged)
                                        safeThis->onEditChanged();
                                    safeThis->repaint();
                                }
                            });
                        return;
                    }
                }

                showClipContextMenu(*clip, event.getScreenPosition());
                return;
            }

            showEmptyTimelineContextMenu(te::findAudioTrackForID(*edit, row->trackId),
                                         snapBeat(dragStartBeat, false),
                                         event.getScreenPosition());
            return;
        }

        const auto audioTracks = te::getAudioTracks(*edit);
        te::AudioTrack* fallbackTrack = (selectedTrackIndex >= 0 && selectedTrackIndex < audioTracks.size())
                                            ? audioTracks.getUnchecked(selectedTrackIndex)
                                            : nullptr;
        showEmptyTimelineContextMenu(fallbackTrack, snapBeat(dragStartBeat, false), event.getScreenPosition());
        return;
    }

    const bool ignoreSnap = event.mods.isShiftDown();

    // 0. Comment pins sit on the top edge of the canvas, above clip hit tests.
    if (const auto commentId = findCommentPinAt(pos); commentId.isNotEmpty()) {
        if (onCommentPinClicked)
            onCommentPinClicked(commentId);

        return;
    }

    // 0b. Primary and secondary tools act on a single click inside the canvas.
    const auto activeTool = event.mods.isCommandDown() ? secondaryTool : primaryTool;

    if (timelineBounds.contains(pos) && activeTool != ArrangeTool::pointer
        && activeTool != ArrangeTool::marquee) {
        if (applyToolAt(activeTool, pos, ignoreSnap))
            return;
    }

    // The Chords lane: drag the end of a chord; double-click types.
    if (getChordLaneBounds().contains(pos)) {
        draggedChordId = findChordEndNear(pos);
        dragMode = draggedChordId.isValid() ? DragMode::chordEnd : DragMode::none;
        dragCurrentBeat = xToBeat(static_cast<float>(pos.x));
        return;
    }

    // 0a. The Sections lane. Flags: click selects, drag moves, double-click renames. Sections: drag an
    // edge; click a body to select, drag it to move or Alt-drag to copy; double-click renames.
    if (const auto* arrangementRow = findRowAtTimelineY(pos.y);
        arrangementRow != nullptr && arrangementRow->kind == RowKind::arrangementLane) {
        const int startId = findArrangementBoundaryNear(pos);
        const int boundaryId = startId > 0 ? startId : findLastSectionEndNear(pos);

        if (auto* flag = findMarkerFlagAt(pos)) {
            selectedMarkerId = flag->getMarkerID();
            activeMarkerId = selectedMarkerId;
            markerDragInitialStart = edit->tempoSequence.toBeats(flag->getPosition().getStart()).inBeats();
            dragMode = DragMode::markerMove;
            repaint(getArrangementLaneBounds());
        } else if (boundaryId > 0) {
            activeArrangementBoundaryId = boundaryId;
            draggingLastSectionEnd = startId == 0;
            dragCurrentBeat = juce::jmax(0.0, xToBeat(static_cast<float>(pos.x)));
            dragMode = DragMode::arrangementBoundary;
            repaint(getArrangementLaneBounds());
        } else if (const int sectionId = findArrangementSectionAt(pos); sectionId > 0) {
            selectedSectionId = sectionId;
            if (onSectionSelected)
                onSectionSelected(sectionId);
            dragMode = DragMode::arrangementSection;
            repaint(getArrangementLaneBounds());
        }

        return;
    }

    // 0b. Tempo / signature lanes: select and drag a change, or scrub on empty lane.
    if (getTempoLaneBounds().contains(pos) || getSignatureLaneBounds().contains(pos)) {
        if (handleTempoLaneMouseDown(event))
            return;

        const double targetBeat = snapBeat(dragStartBeat, ignoreSnap);
        if (movePlayhead(targetBeat))
            dragMode = DragMode::scrubPlayhead;
        repaint();
        return;
    }

    // 0c. Lower Autopunch strip: create, move or trim the punch range.
    if (getPunchStripBounds().contains(pos)) {
        const auto hit = hitTestPunchStrip(pos);
        const double beat = snapBeat(dragStartBeat, ignoreSnap);
        beginPunchDrag(hit, beat);
        dragCurrentBeat = beat;

        if (hit != PunchHit::none)
            return;
    }

    // 1. Two-Band Ruler interactions: upper Cycle Strip vs lower Bar/Beat Scrub Strip
    if (rulerBounds.contains(pos)) {
        const auto cycleState = currentCycleState();
        const auto hit = CycleStripModel::hitTest(
            static_cast<float>(pos.x), static_cast<float>(pos.y), makeCycleStripGeometry(), cycleState);
        const auto action = CycleStripModel::actionForPointerDown(hit);

        if (action == CycleStripModel::Action::resizeLeft) {
            initialCycleState = cycleState;
            dragMode = DragMode::cycleResizeLeft;
            return;
        }
        if (action == CycleStripModel::Action::resizeRight) {
            initialCycleState = cycleState;
            dragMode = DragMode::cycleResizeRight;
            return;
        }
        if (action == CycleStripModel::Action::move) {
            initialCycleState = cycleState;
            dragMode = DragMode::cycleMove;
            return;
        }
        if (action == CycleStripModel::Action::create) {
            initialCycleState = cycleState;
            dragCurrentBeat = snapBeat(dragStartBeat, ignoreSnap);
            dragMode = DragMode::cycleCreate;
            return;
        }

        // Lower Bar/Beat Strip: playhead scrub (never hijacked by Cycle strip)
        const double targetBeat = snapBeat(dragStartBeat, ignoreSnap);
        if (movePlayhead(targetBeat))
            dragMode = DragMode::scrubPlayhead;
        repaint();
        return;
    }

    if (!timelineBounds.contains(pos))
        return;

    const auto* row = findRowAtTimelineY(pos.y);
    if (row == nullptr) {
        clearClipSelection();
        clearMarqueeRange();
        dragMode = DragMode::rubberBandSelect;
        repaint();
        return;
    }

    if (row->kind == RowKind::audioTrack && row->audioTrackIndex >= 0 && selectedTrackIndex != row->audioTrackIndex) {
        selectedTrackIndex = row->audioTrackIndex;
        if (onTrackSelected)
            onTrackSelected(selectedTrackIndex);
        headerHost.repaint();
    }

    const int scrollY = px(static_cast<float>(verticalScrollPx));
    const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                               timelineBounds.getY() + row->yTop - scrollY,
                                               timelineBounds.getWidth(),
                                               row->height);

    // 2. Expanded Take Lane -> Interactive Quick Swipe Comping (a drag comps; a click only selects)
    if (row->kind == RowKind::takeLane) {
        dragMode = DragMode::quickSwipeComp;
        activeTrackId = row->trackId;
        activeTakeFolderId = row->takeFolderId;
        selectedTakeFolderTrackId = row->trackId;
        selectedTakeFolderId = row->takeFolderId;
        selectedTakeIndex = row->takeIndex;
        activeTakeIndex = row->takeIndex;
        dragStartBeat = snapBeat(dragStartBeat, ignoreSnap);
        dragCurrentBeat = dragStartBeat;
        repaint();
        return;
    }

    // 3. Timeline Automation Overlay editing (guards double-click on MIDI clips!)
    if (automationVisible && !event.mods.isCommandDown() && activeTool != ArrangeTool::marquee) {
        if (auto* track = te::findTrackForID(*edit, row->trackId)) {
            const auto activeRef = AutomationController(*edit).getActiveAutomationParameter(*track);
            if (activeRef.parameter != nullptr) {
                if (getAutomationBadgeHitBounds(laneRect).contains(pos)) {
                    showAutomationParameterMenu(*track, event.getScreenPosition());
                    return;
                }

                if (automationScope == AutomationScope::region) {
                    // Region scope edits the clip curve that paintAutomationOverlay draws.
                    // Region points are not dragged, so a press on one selects nothing;
                    // double-click removes it.
                    te::Clip* regionClip = nullptr;
                    int regionIndex = -1;

                    if (findRegionAutomationPointAt(*track, *activeRef.parameter, laneRect, pos,
                                                    regionClip, regionIndex))
                        return;

                    juce::Rectangle<int> regionClipRect;
                    auto* regionClipUnder = findClipAt(pos, *row, regionClipRect);

                    // A single click on a clip body adds a clip-local point at the snapped beat.
                    if (event.getNumberOfClicks() == 1 && regionClipUnder != nullptr
                        && !isRegionNameAt(*row, laneRect, pos)) {
                        firstClickAddedPoint = true;
                        const double b = snapBeat(dragStartBeat, ignoreSnap);
                        const float normVal = yToNormalizedAutomation(static_cast<float>(pos.y), laneRect);
                        addRegionAutomationPoint(*regionClipUnder, *activeRef.parameter, b, normVal);
                        if (onEditChanged)
                            onEditChanged();
                        repaint();
                        return;
                    }
                } else {
                    auto& curve = activeRef.parameter->getCurve();
                    const int hitPt = hitTestAutomationPoint(curve, *activeRef.parameter, laneRect, pos);

                    if (hitPt >= 0) {
                        // On second click of double-click, let mouseDoubleClick remove the node cleanly
                        if (event.getNumberOfClicks() >= 2)
                            return;

                        activeTrackId = row->trackId;
                        activeAutomationPointIndex = hitPt;
                        activeAutomationValue = AutomationController::toNormalizedValue(
                            *activeRef.parameter, curve.getPointValue(hitPt));
                        dragMode = DragMode::automationPoint;
                        repaint();
                        return;
                    }

                    // A click anywhere below the regions' names puts a point there. The names still select,
                    // move and open their regions.
                    if (event.getNumberOfClicks() == 1 && !isRegionNameAt(*row, laneRect, pos)) {
                        firstClickAddedPoint = true;
                        const double b = snapBeat(dragStartBeat, ignoreSnap);
                        const float normVal = yToNormalizedAutomation(static_cast<float>(pos.y), laneRect);
                        const auto editPos = (curve.timeBase == te::AutomationCurve::TimeBase::beats)
                                                 ? te::EditPosition(te::BeatPosition::fromBeats(b))
                                                 : te::EditPosition(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(b)));
                        edit->getUndoManager().beginNewTransaction("Add Automation Point");
                        dragTransactionOpened = true;
                        const int addedIdx = curve.addPoint(
                            editPos,
                            AutomationController::toParameterValue(*activeRef.parameter, normVal),
                            0.0f, &edit->getUndoManager());
                        activeRef.parameter->curveHasChanged();
                        if (addedIdx >= 0) {
                            activeTrackId = row->trackId;
                            activeAutomationPointIndex = addedIdx;
                            activeAutomationValue = normVal;
                            dragMode = DragMode::automationPoint;
                        }
                        if (onEditChanged)
                            onEditChanged();
                        repaint();
                        return;
                    }
                }
            }
        }
    }

    // 4. Take folder composite disclosure toggle or Logic-style chooser pill click
    if (row->kind == RowKind::audioTrack && controller != nullptr) {
        if (auto* at = te::findAudioTrackForID(*edit, row->trackId);
            at != nullptr && controller->hasTakeFolders(*at)) {
            const auto folders = controller->getTakeFolders(*at);
            for (int fIdx = static_cast<int>(folders.size()) - 1; fIdx >= 0; --fIdx) {
                const auto& folder = folders[static_cast<std::size_t>(fIdx)];
                const auto folderRect = getTakeFolderRect(folder, laneRect);
                const auto headerBox = getTakeFolderHeaderHitRect(folderRect);
                const auto chooserBox = getTakeFolderChooserHitRect(folderRect, folder);

                if (!chooserBox.isEmpty() && chooserBox.contains(pos)) {
                    selectedTakeFolderTrackId = row->trackId;
                    selectedTakeFolderId = folder.id;
                    selectedTakeIndex = -1;
                    showTakeFolderChooserMenu(*at, folder, event.getScreenPosition());
                    repaint();
                    return;
                }

                if (headerBox.contains(pos)) {
                    selectedTakeFolderTrackId = row->trackId;
                    selectedTakeFolderId = folder.id;
                    selectedTakeIndex = -1;
                    const int tIdx = te::getAudioTracks(*edit).indexOf(at);
                    if (onTakeFolderExpandRequested && tIdx >= 0) {
                        onTakeFolderExpandRequested(tIdx, folder.id, !folder.expanded);
                    } else {
                        controller->setTakeFolderExpanded(*at, folder.id, !folder.expanded);
                        refreshFromEdit();
                    }
                    return;
                }

                if (folderRect.contains(pos)) {
                    selectedTakeFolderTrackId = row->trackId;
                    selectedTakeFolderId = folder.id;
                    selectedTakeIndex = -1;
                    break;
                }
            }
        }
    }

    // 4b. The Marquee primary tool starts a range on a plain left drag.
    if (! event.mods.isCommandDown() && primaryTool == ArrangeTool::marquee
        && row != nullptr && rowHasClips(*row)) {
        hasMarqueeRange = true;
        marqueeTrackId = row->trackId;
        marqueeAnchorTrackIdx = row->audioTrackIndex;
        marqueeTopTrackIdx = row->audioTrackIndex;
        marqueeBottomTrackIdx = row->audioTrackIndex;
        const double b = snapBeat(dragStartBeat, ignoreSnap);
        marqueeStartBeat = b;
        marqueeEndBeat = b;
        dragStartBeat = b;
        dragMode = DragMode::marqueeRange;
        repaint();
        return;
    }

    // 5. Ctrl+Click activates Secondary Tool (Marquee range or Scissors split)
    if (event.mods.isCommandDown() && secondaryTool != SecondaryTool::pointer) {
        if (secondaryTool == SecondaryTool::scissors) {
            applyToolAt(ArrangeTool::scissors, pos, ignoreSnap);
            return;
        }

        // SecondaryTool::marquee
        if (rowHasClips(*row)) {
            hasMarqueeRange = true;
            marqueeTrackId = row->trackId;
            marqueeAnchorTrackIdx = row->audioTrackIndex;
            marqueeTopTrackIdx = row->audioTrackIndex;
            marqueeBottomTrackIdx = row->audioTrackIndex;
            const double b = snapBeat(dragStartBeat, ignoreSnap);
            marqueeStartBeat = b;
            marqueeEndBeat = b;
            dragStartBeat = b;
            dragMode = DragMode::marqueeRange;
            repaint();
        }
        return;
    }

    // 6. Clicking inside an active Marquee range (or on its hairline) slices cleanly across spanned tracks
    if (hasMarqueeRange && rowHasClips(*row) && isTrackInMarquee(row->audioTrackIndex, row->trackId)) {
        if (marqueeEndBeat > marqueeStartBeat + kBeatEpsilon
            && dragStartBeat >= marqueeStartBeat && dragStartBeat <= marqueeEndBeat) {
            const auto sliced = sliceMarqueeRangeClips("Slice Marquee Region", true);
            clearMarqueeRange();
            if (!sliced.isEmpty()) {
                selectedClipIds.clear();
                for (auto* c : sliced) {
                    if (c != nullptr)
                        selectedClipIds.push_back(c->itemID);
                }
                if (onEditChanged)
                    onEditChanged();
            }
            repaint();
            return;
        }
        if (std::abs(marqueeEndBeat - marqueeStartBeat) <= kBeatEpsilon
            && std::abs(static_cast<float>(pos.x) - beatToX(marqueeStartBeat)) <= kHandleZone) {
            juce::Array<te::Clip*> targets;
            for (auto* at : getMarqueeTracks())
                if (at != nullptr)
                    targets.addArray(at->getClips());
            if (controller != nullptr && controller->splitClipsAt(targets, marqueeStartBeat, "Split at Marquee") && onEditChanged)
                onEditChanged();
            clearMarqueeRange();
            repaint();
            return;
        }
    }

    // 7. Primary Pointer Tool on Clip (Trim / Fade / Loop / Move / Alt+Drag Duplicate / Select)
    clearMarqueeRange();
    juce::Rectangle<int> clipRect;
    if (auto* clip = findClipAt(pos, *row, clipRect)) {
        if (event.mods.isShiftDown()) {
            if (isClipSelected(clip->itemID)) {
                selectedClipIds.erase(std::remove(selectedClipIds.begin(), selectedClipIds.end(), clip->itemID),
                                      selectedClipIds.end());
            } else {
                selectedClipIds.push_back(clip->itemID);
            }
        } else if (!isClipSelected(clip->itemID)) {
            setSingleClipSelection(clip->itemID);
        }

        activeClipId = clip->itemID;
        activeTrackId = row->trackId;
        const auto* audioClip = dynamic_cast<te::AudioClipBase*>(clip);
        const int edgeZone = clipEdgeZonePx(clipRect.getWidth());
        const bool nearLeft = (pos.x - clipRect.getX()) <= edgeZone;
        const bool nearRight = (clipRect.getRight() - pos.x) <= edgeZone;
        const bool inHeader = (pos.y - clipRect.getY()) <= px(kClipHeaderH);
        const bool inTopHalf = (pos.y - clipRect.getY()) <= (clipRect.getHeight() / 2);

        // A warp marker under the pointer wins over trim/fade/move, so Flex
        // markers can be dragged even near the clip edges.
        if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip)) {
            const int flexIndex = findFlexMarkerAt(*wave, clipRect, pos);
            if (flexIndex >= 0) {
                activeFlexClipId = clip->itemID;
                activeFlexMarkerIndex = flexIndex;
                flexMarkerDragRect = clipRect;
                dragMode = DragMode::flexMarker;
                repaint();
                return;
            }
        }

        auto captureState = [this](const te::Clip& c, int trackIdx) {
            InitialClipDragState st;
            st.clipId = c.itemID;
            st.startBeat = c.getStartBeat().inBeats();
            st.lengthBeats = c.getLengthInBeats().inBeats();
            st.offsetSeconds = c.getPosition().getOffset().inSeconds();
            st.audioTrackIndex = trackIdx;
            st.wasLooping = c.isLooping();
            st.loopStartBeats = c.getLoopStartBeats().inBeats();
            st.loopLengthBeats = c.getLoopLengthBeats().inBeats();
            st.loopStartSeconds = c.getLoopStart().inSeconds();
            st.loopLengthSeconds = c.getLoopLength().inSeconds();
            if (const auto* ac = dynamic_cast<const te::AudioClipBase*>(&c)) {
                st.fadeInSeconds = ac->getFadeIn().inSeconds();
                st.fadeOutSeconds = ac->getFadeOut().inSeconds();
            }
            return st;
        };

        const InitialClipDragState init = captureState(*clip, row->audioTrackIndex);

        if (audioClip != nullptr && nearLeft && inTopHalf) {
            dragMode = DragMode::fadeIn;
            initialClipStates.push_back(init);
        } else if (nearRight && inHeader && clip->canLoop()) {
            dragMode = DragMode::loopClip;
            initialClipStates.push_back(init);
        } else if (audioClip != nullptr && nearRight && inTopHalf) {
            dragMode = DragMode::fadeOut;
            initialClipStates.push_back(init);
        } else if (nearLeft) {
            dragMode = DragMode::trimLeft;
            initialClipStates.push_back(init);
        } else if (nearRight) {
            dragMode = DragMode::trimRight;
            initialClipStates.push_back(init);
        } else {
            dragMode = DragMode::moveClips;
            dragIsAltDuplicate = event.mods.isAltDown();
            const auto audioTracks = te::getAudioTracks(*edit);
            for (auto* selClip : getSelectedClips()) {
                if (selClip == nullptr)
                    continue;
                int trIdx = -1;
                if (auto* at = dynamic_cast<te::AudioTrack*>(selClip->getTrack()))
                    trIdx = audioTracks.indexOf(at);
                initialClipStates.push_back(captureState(*selClip, trIdx));
            }
        }

        repaint();
        return;
    }

    // Empty timeline click -> rubber-band clip selection
    if (!event.mods.isShiftDown())
        clearClipSelection();
    dragMode = DragMode::rubberBandSelect;
    repaint();
}


void ArrangeTimelineComponent::applyClipMoveDrag(juce::Point<int> pos,
                                                const juce::ModifierKeys& mods,
                                                bool force)
{
    if (!dragDidMove || initialClipStates.empty())
        return;

    // Alt+Drag duplicates selected clips in place under one undo transaction on first movement
    if (dragIsAltDuplicate && !altDuplicateCreated) {
        edit->getUndoManager().beginNewTransaction("Duplicate Regions");
        dragTransactionOpened = true;
        altDuplicateCreated = true;

        std::vector<te::EditItemID> newSelection;
        newSelection.reserve(initialClipStates.size());
        for (auto& st : initialClipStates) {
            if (auto* orig = te::findClipForID(*edit, st.clipId)) {
                if (auto dup = te::duplicateClip(*orig)) {
                    if (st.clipId == activeClipId)
                        activeClipId = dup->itemID;
                    st.clipId = dup->itemID;
                    newSelection.push_back(dup->itemID);
                }
            }
        }
        if (!newSelection.empty())
            selectedClipIds = std::move(newSelection);
    } else if (!dragTransactionOpened) {
        edit->getUndoManager().beginNewTransaction("Move Regions");
        dragTransactionOpened = true;
        auto& dragPerf = perf_ui::arrangeCounters();
        if (dragPerf.enabled)
            ++dragPerf.dragUndoSteps;
    }

    // Live drag writes the model at most 15 times a second; mouse up forces the final
    // position into the same undo transaction (plan 22 item E-09).
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    if (!force && (nowMs - lastClipDragWriteMs) < kClipDragWriteIntervalMs) {
        clipDragWritePending = true;
        pendingClipDragPos = pos;
        pendingClipDragMods = mods;
        repaint();
        return;
    }

    lastClipDragWriteMs = nowMs;
    clipDragWritePending = false;

    // Signed delta snapper: allows dragging freely left AND right!
    double minInitStartB = std::numeric_limits<double>::max();
    int anchorTrackIdx = -1;
    const InitialClipDragState* anchorState = &initialClipStates.front();
    for (const auto& st : initialClipStates) {
        minInitStartB = std::min(minInitStartB, st.startBeat);
        if (st.clipId == activeClipId) {
            anchorTrackIdx = st.audioTrackIndex;
            anchorState = &st;
        }
    }
    if (anchorTrackIdx < 0)
        anchorTrackIdx = initialClipStates.front().audioTrackIndex;

    const bool ignoreSnap = mods.isShiftDown();
    const double rawBeat = xToBeat(static_cast<float>(pos.x));
    double rawDeltaB = rawBeat - dragStartBeat;
    const double effectiveDivision = getEffectiveSnapBeats();
    const bool snapActive = ! ignoreSnap && effectiveDivision > kBeatEpsilon;

    if (snapActive) {
        if (snapRelative) {
            rawDeltaB = snapDeltaBeats(rawDeltaB, false, dragStartBeat);
        } else {
            // Absolute snapping: the anchor clip's new start lands on the grid.
            const double desiredStartB = anchorState->startBeat + rawDeltaB;
            const bool barSnap = edit != nullptr
                                 && effectiveDivision >= (kBeatsPerBarSnap - kBeatEpsilon);
            double snappedStartB = 0.0;

            if (barSnap) {
                const auto& sequence = edit->tempoSequence;
                snappedStartB = desiredStartB >= 0.0 ? tempoGrid::snapToBar(sequence, desiredStartB)
                                                     : -tempoGrid::snapToBar(sequence, -desiredStartB);
            } else {
                snappedStartB = desiredStartB >= 0.0
                                    ? tempoGrid::snapToDivision(desiredStartB, effectiveDivision)
                                    : -tempoGrid::snapToDivision(-desiredStartB, effectiveDivision);
            }

            rawDeltaB = snappedStartB - anchorState->startBeat;
        }
    }

    const double clampedDeltaB = std::max(rawDeltaB, -minInitStartB);

    const auto* hoverRow = findRowAtTimelineY(pos.y);
    const int hoverAudioIdx = (hoverRow != nullptr && rowHasClips(*hoverRow))
                                  ? hoverRow->audioTrackIndex
                                  : -1;
    const auto audioTracks = te::getAudioTracks(*edit);
    const bool hasValidTrackMove = (hoverAudioIdx >= 0 && anchorTrackIdx >= 0 && !audioTracks.isEmpty());
    int trackDelta = hasValidTrackMove ? (hoverAudioIdx - anchorTrackIdx) : 0;

    if (trackDelta != 0) {
        int firstIdx = initialClipStates.front().audioTrackIndex;
        bool multiTrack = false;
        bool sawMidi = false;
        bool sawAudio = false;
        for (const auto& st : initialClipStates) {
            if (st.audioTrackIndex != firstIdx)
                multiTrack = true;
            if (auto* c = te::findClipForID(*edit, st.clipId)) {
                if (dynamic_cast<te::MidiClip*>(c) != nullptr)
                    sawMidi = true;
                else
                    sawAudio = true;
            }
        }
        const int kindsPresent = (sawAudio ? 1 : 0) + (sawMidi ? 1 : 0);
        if (multiTrack && (kindsPresent > 1 || std::abs(pos.y - dragStartPos.y) < px(norma::core::space::s12 + norma::core::space::s2)))
            trackDelta = 0;
    }

    for (const auto& st : initialClipStates) {
        auto* clip = te::findClipForID(*edit, st.clipId);
        if (clip == nullptr)
            continue;

        const double targetStartB = std::max(0.0, st.startBeat + clampedDeltaB);
        RegionController::moveTo(*clip, targetStartB);
        {
            auto& dragPerf = perf_ui::arrangeCounters();
            if (dragPerf.enabled)
                ++dragPerf.dragModelWrites;
        }

        if (hasValidTrackMove && st.audioTrackIndex >= 0) {
            const int dstIdx = std::clamp(st.audioTrackIndex + trackDelta, 0, audioTracks.size() - 1);
            if (auto* dstTrack = audioTracks.getUnchecked(dstIdx)) {
                if (clip->getTrack() != dstTrack && canClipMoveToTrack(*clip, *dstTrack))
                    clip->moveTo(*dstTrack);
            }
        }
    }

    repaint();
}

bool ArrangeTimelineComponent::isClipEditDragMode(DragMode mode) const noexcept
{
    return mode == DragMode::trimLeft || mode == DragMode::trimRight
           || mode == DragMode::fadeIn || mode == DragMode::fadeOut
           || mode == DragMode::automationPoint;
}

juce::Rectangle<int> ArrangeTimelineComponent::laneRectForTrackId(te::EditItemID trackId) const
{
    const int scrollY = px(static_cast<float>(verticalScrollPx));
    for (const auto& row : displayRows) {
        if (row.trackId == trackId && row.kind != RowKind::takeLane)
            return { timelineBounds.getX(), timelineBounds.getY() + row.yTop - scrollY,
                     timelineBounds.getWidth(), row.height };
    }

    return {};
}

void ArrangeTimelineComponent::repaintActiveClipLane()
{
    const auto lane = laneRectForTrackId(activeTrackId);
    if (! lane.isEmpty())
        repaint(lane);
    else
        repaint();
}

void ArrangeTimelineComponent::applyClipEditDrag(DragMode mode, juce::Point<int> pos,
                                                 const juce::ModifierKeys& mods, bool force)
{
    if (edit == nullptr || ! isClipEditDragMode(mode))
        return;

    // The trim, fade and automation drags write at most every 66 ms, like moveClips, and the
    // timer or mouse up flushes the last position inside the same undo transaction.
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    if (! force && (nowMs - lastClipDragWriteMs) < kClipDragWriteIntervalMs) {
        clipDragWritePending = true;
        pendingClipDragPos = pos;
        pendingClipDragMods = mods;
        repaintActiveClipLane();
        return;
    }

    const bool ignoreSnap = mods.isShiftDown();
    const double snappedBeat = snapBeat(xToBeat(static_cast<float>(pos.x)), ignoreSnap);
    const char* transactionName = mode == DragMode::trimLeft   ? "Trim Region Start"
                                  : mode == DragMode::trimRight ? "Trim Region End"
                                  : mode == DragMode::fadeIn    ? "Adjust Fade In"
                                  : mode == DragMode::fadeOut   ? "Adjust Fade Out"
                                                                : "Move Automation Point";

    if (! dragTransactionOpened) {
        edit->getUndoManager().beginNewTransaction(transactionName);
        dragTransactionOpened = true;

        auto& dragPerf = perf_ui::arrangeCounters();
        if (dragPerf.enabled)
            ++dragPerf.dragUndoSteps;
    }

    lastClipDragWriteMs = nowMs;
    clipDragWritePending = false;

    bool wrote = false;

    if (mode == DragMode::trimLeft || mode == DragMode::trimRight) {
        if (! initialClipStates.empty()) {
            const auto& st = initialClipStates.front();
            if (auto* clip = te::findClipForID(*edit, st.clipId)) {
                if (mode == DragMode::trimLeft) {
                    const double endB = st.startBeat + st.lengthBeats;
                    const double newStartB = std::clamp(snappedBeat, 0.0,
                                                        std::max(0.0, endB - kMinClipBeats));
                    const auto origStartT = edit->tempoSequence.toTime(
                        te::BeatPosition::fromBeats(st.startBeat));
                    const auto origEndT = edit->tempoSequence.toTime(
                        te::BeatPosition::fromBeats(endB));
                    // Clamp newStartT >= origStartT - offsetSeconds so source content never slips off the grid
                    const auto minStartT = te::TimePosition::fromSeconds(
                        std::max(0.0, origStartT.inSeconds() - st.offsetSeconds));
                    auto newStartT = edit->tempoSequence.toTime(
                        te::BeatPosition::fromBeats(newStartB));
                    if (newStartT < minStartT)
                        newStartT = minStartT;
                    const double deltaSec = (newStartT - origStartT).inSeconds();
                    const auto newOffset = te::TimeDuration::fromSeconds(
                        std::max(0.0, st.offsetSeconds + deltaSec));
                    clip->setPosition(te::ClipPosition{ { newStartT, origEndT }, newOffset });
                } else {
                    const double newEndB = std::max(st.startBeat + kMinClipBeats, snappedBeat);
                    const auto newEndT = edit->tempoSequence.toTime(
                        te::BeatPosition::fromBeats(newEndB));
                    clip->setEnd(newEndT, true);
                }

                wrote = true;
            }
        }
    } else if (mode == DragMode::fadeIn || mode == DragMode::fadeOut) {
        if (! initialClipStates.empty()) {
            const auto& st = initialClipStates.front();
            if (auto* audioClip = dynamic_cast<te::AudioClipBase*>(
                    te::findClipForID(*edit, st.clipId))) {
                const auto startT = audioClip->getPosition().getStart();
                const auto endT = audioClip->getPosition().getEnd();
                const auto cursorT = edit->tempoSequence.toTime(
                    te::BeatPosition::fromBeats(snappedBeat));
                const double maxLen = std::max(0.0, audioClip->getPosition().getLength().inSeconds());
                double newIn = mode == DragMode::fadeIn
                                   ? std::clamp((cursorT - startT).inSeconds(), 0.0, maxLen)
                                   : std::clamp(st.fadeInSeconds, 0.0, maxLen);
                double newOut = mode == DragMode::fadeOut
                                    ? std::clamp((endT - cursorT).inSeconds(), 0.0, maxLen)
                                    : std::clamp(st.fadeOutSeconds, 0.0, maxLen);
                if (newIn + newOut > maxLen && (newIn + newOut) > 0.0) {
                    const double scale = maxLen / (newIn + newOut);
                    newIn *= scale;
                    newOut *= scale;
                }
                audioClip->setFadeIn(te::TimeDuration::fromSeconds(newIn));
                audioClip->setFadeOut(te::TimeDuration::fromSeconds(newOut));

                wrote = true;
            }
        }
    } else if (mode == DragMode::automationPoint) {
        if (activeAutomationPointIndex >= 0) {
            if (auto* track = te::findTrackForID(*edit, activeTrackId)) {
                const auto activeRef = AutomationController(*edit).getActiveAutomationParameter(*track);
                if (activeRef.parameter != nullptr) {
                    auto& curve = activeRef.parameter->getCurve();
                    if (activeAutomationPointIndex < curve.getNumPoints()) {
                        const auto laneRect = laneRectForTrackId(activeTrackId);
                        const float normVal = yToNormalizedAutomation(
                            static_cast<float>(pos.y), laneRect);
                        const float curveValue = AutomationController::toParameterValue(
                            *activeRef.parameter, normVal);
                        const auto editPos = (curve.timeBase == te::AutomationCurve::TimeBase::beats)
                                                 ? te::EditPosition(te::BeatPosition::fromBeats(snappedBeat))
                                                 : te::EditPosition(edit->tempoSequence.toTime(
                                                       te::BeatPosition::fromBeats(snappedBeat)));
                        activeAutomationPointIndex = curve.movePoint(
                            activeAutomationPointIndex,
                            editPos,
                            curveValue,
                            juce::Range<float>(activeRef.parameter->valueRange.start,
                                               activeRef.parameter->valueRange.end),
                            false,
                            &edit->getUndoManager());
                        activeAutomationValue = normVal;
                        activeRef.parameter->curveHasChanged();

                        wrote = true;
                    }
                }
            }
        }
    }

    if (wrote) {
        auto& dragPerf = perf_ui::arrangeCounters();
        if (dragPerf.enabled)
            ++dragPerf.dragModelWrites;
    }

    repaintActiveClipLane();
}

void ArrangeTimelineComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (edit == nullptr || dragMode == DragMode::none)
        return;

    const auto pos = event.getPosition();
    dragCurrentPos = pos;

    // Tempo / signature change drag: preview only, commit on mouse up.
    if (dragMode == DragMode::tempoLaneMove || dragMode == DragMode::signatureLaneMove) {
        dragCurrentBeat = std::max(0.0, xToBeat(static_cast<float>(pos.x)));
        dragDidMove = std::abs(pos.x - dragStartPos.x) > px(kSpace2);
        repaint(rulerBounds);
        return;
    }
    if (event.getDistanceFromDragStart() >= px(kSpace2))
        dragDidMove = true;

    // Shift temporarily bypasses grid snap during drag (Alt is reserved for Alt+Drag duplicate!)
    const bool ignoreSnap = event.mods.isShiftDown();
    const double rawBeat = xToBeat(static_cast<float>(pos.x));
    const double snappedBeat = snapBeat(rawBeat, ignoreSnap);

    switch (dragMode) {
        case DragMode::scrubPlayhead: {
            movePlayhead(snappedBeat);
            repaint();
            break;
        }
        case DragMode::cycleCreate: {
            dragCurrentBeat = snappedBeat;
            const double startSnapped = snapBeat(dragStartBeat, ignoreSnap);
            const auto update = CycleStripModel::resolveDrag(
                CycleStripModel::Action::create,
                static_cast<float>(dragStartPos.x),
                static_cast<float>(pos.x),
                startSnapped,
                snappedBeat,
                0.0,
                makeCycleStripGeometry(),
                initialCycleState);
            if (update.shouldApplyRange) {
                applyCycleRangeBeats(
                    update.startBeat,
                    update.endBeat,
                    update.shouldEnableCycle ? std::optional<bool>(true) : std::nullopt);
            }
            repaint();
            break;
        }
        case DragMode::cycleMove: {
            if (!dragDidMove)
                break;
            const double deltaB = snapDeltaBeats(rawBeat - dragStartBeat, ignoreSnap, dragStartBeat);
            const auto update = CycleStripModel::resolveDrag(
                CycleStripModel::Action::move,
                static_cast<float>(dragStartPos.x),
                static_cast<float>(pos.x),
                0.0,
                0.0,
                deltaB,
                makeCycleStripGeometry(),
                initialCycleState);
            if (update.shouldApplyRange)
                applyCycleRangeBeats(update.startBeat, update.endBeat, std::nullopt);
            repaint();
            break;
        }
        case DragMode::cycleResizeLeft: {
            const auto update = CycleStripModel::resolveDrag(
                CycleStripModel::Action::resizeLeft,
                static_cast<float>(dragStartPos.x),
                static_cast<float>(pos.x),
                0.0,
                snappedBeat,
                0.0,
                makeCycleStripGeometry(),
                initialCycleState);
            if (update.shouldApplyRange)
                applyCycleRangeBeats(update.startBeat, update.endBeat, std::nullopt);
            repaint();
            break;
        }
        case DragMode::cycleResizeRight: {
            const auto update = CycleStripModel::resolveDrag(
                CycleStripModel::Action::resizeRight,
                static_cast<float>(dragStartPos.x),
                static_cast<float>(pos.x),
                0.0,
                snappedBeat,
                0.0,
                makeCycleStripGeometry(),
                initialCycleState);
            if (update.shouldApplyRange)
                applyCycleRangeBeats(update.startBeat, update.endBeat, std::nullopt);
            repaint();
            break;
        }
        case DragMode::moveClips:
            applyClipMoveDrag(pos, event.mods, false);
            break;
        case DragMode::trimLeft:
        case DragMode::trimRight:
        case DragMode::fadeIn:
        case DragMode::fadeOut:
            applyClipEditDrag(dragMode, pos, event.mods, false);
            break;
        case DragMode::loopClip: {
            if (initialClipStates.empty())
                break;
            if (!dragTransactionOpened) {
                edit->getUndoManager().beginNewTransaction("Loop Region");
                dragTransactionOpened = true;
            }
            const auto& st = initialClipStates.front();
            if (auto* clip = te::findClipForID(*edit, st.clipId)) {
                double newEndB = std::max(st.startBeat + kMinClipBeats, snappedBeat);
                // A loop stops where the next region of the track begins.
                if (const auto* owner = clip->getClipTrack()) {
                    const double oneRound = st.startBeat + (st.wasLooping ? st.loopLengthBeats : st.lengthBeats);
                    for (const auto* other : owner->getClips())
                        if (const double next = other->getStartBeat().inBeats();
                            other != clip && next > oneRound - kBeatEpsilon)
                            newEndB = std::min(newEndB, next);
                }
                const auto startT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(st.startBeat));
                const auto endT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(newEndB));
                const auto newLen = endT - startT;

                if (st.wasLooping) {
                    // Preserve existing loop range while adjusting total looped length
                    if (!clip->isLooping()) {
                        if (auto* mc = dynamic_cast<te::MidiClip*>(clip)) {
                            if (st.loopLengthBeats > kBeatEpsilon)
                                mc->setLoopRangeBeats({ te::BeatPosition::fromBeats(st.loopStartBeats),
                                                        te::BeatPosition::fromBeats(st.loopStartBeats + st.loopLengthBeats) });
                        } else if (auto* ac = dynamic_cast<te::AudioClipBase*>(clip)) {
                            if (st.loopLengthSeconds > kSplitEdgeMarginSec)
                                ac->setLoopRange({ te::TimePosition::fromSeconds(st.loopStartSeconds),
                                                   te::TimePosition::fromSeconds(st.loopStartSeconds + st.loopLengthSeconds) });
                        }
                    }
                    if (newLen > te::Clip::minimumLength)
                        clip->setLength(newLen, true);
                } else {
                    const bool shouldLoop = (newEndB > st.startBeat + st.lengthBeats + kBeatEpsilon);
                    if (!shouldLoop) {
                        if (clip->isLooping())
                            clip->disableLooping();
                        if (newLen > te::Clip::minimumLength)
                            clip->setLength(newLen, true);
                    } else if (clip->canLoop()) {
                        if (!clip->isLooping()) {
                            if (auto* mc = dynamic_cast<te::MidiClip*>(clip)) {
                                const double startLoopB = mc->getOffsetInBeats().inBeats();
                                const double lenLoopB = std::max(kMinClipBeats, st.lengthBeats);
                                mc->setLoopRangeBeats({ te::BeatPosition::fromBeats(startLoopB),
                                                        te::BeatPosition::fromBeats(startLoopB + lenLoopB) });
                            } else if (auto* ac = dynamic_cast<te::AudioClipBase*>(clip)) {
                                const auto srcLen = ac->getSourceLength();
                                const double speed = std::max(0.01, ac->getSpeedRatio());
                                const auto origLenT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(st.startBeat + st.lengthBeats)) - startT;
                                const auto singleLen = (srcLen > te::TimeDuration::fromSeconds(0.0))
                                                           ? std::min(srcLen / speed, origLenT)
                                                           : origLenT;
                                if (singleLen > te::Clip::minimumLength) {
                                    const auto loopStart = te::TimePosition::fromSeconds(st.offsetSeconds);
                                    ac->setLoopRange({ loopStart, loopStart + singleLen });
                                }
                            }
                        }
                        if (newLen > te::Clip::minimumLength)
                            clip->setLength(newLen, true);
                    }
                }
            }
            repaint();
            break;
        }
        case DragMode::rubberBandSelect: {
            const auto selBox = juce::Rectangle<int>::leftTopRightBottom(
                std::min(dragStartPos.x, dragCurrentPos.x),
                std::min(dragStartPos.y, dragCurrentPos.y),
                std::max(dragStartPos.x, dragCurrentPos.x),
                std::max(dragStartPos.y, dragCurrentPos.y));
            const int scrollY = px(static_cast<float>(verticalScrollPx));
            selectedClipIds.clear();
            for (const auto& row : displayRows) {
                if (! rowHasClips(row))
                    continue;
                auto* at = te::findAudioTrackForID(*edit, row.trackId);
                if (at == nullptr)
                    continue;
                const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                                           timelineBounds.getY() + row.yTop - scrollY,
                                                           timelineBounds.getWidth(),
                                                           row.height);
                for (auto* c : at->getClips()) {
                    if (c != nullptr && getClipRect(*c, laneRect).intersects(selBox))
                        selectedClipIds.push_back(c->itemID);
                }
            }
            repaint();
            break;
        }
        case DragMode::marqueeRange: {
            marqueeStartBeat = std::min(dragStartBeat, snappedBeat);
            marqueeEndBeat = std::max(dragStartBeat, snappedBeat);
            if (marqueeAnchorTrackIdx >= 0) {
                if (const auto* hoverRow = findRowAtTimelineY(pos.y);
                    hoverRow != nullptr && rowHasClips(*hoverRow) && hoverRow->audioTrackIndex >= 0) {
                    marqueeTopTrackIdx = std::min(marqueeAnchorTrackIdx, hoverRow->audioTrackIndex);
                    marqueeBottomTrackIdx = std::max(marqueeAnchorTrackIdx, hoverRow->audioTrackIndex);
                }
            }
            repaint();
            break;
        }
        case DragMode::quickSwipeComp: {
            dragCurrentBeat = snappedBeat;
            repaint();
            break;
        }
        case DragMode::automationPoint:
            applyClipEditDrag(dragMode, pos, event.mods, false);
            break;
        case DragMode::flexMarker: {
            if (!dragDidMove || activeFlexMarkerIndex < 0)
                break;

            auto* wave = dynamic_cast<te::WaveAudioClip*>(
                te::findClipForID(*edit, activeFlexClipId));
            if (wave == nullptr)
                break;

            if (!dragTransactionOpened) {
                edit->getUndoManager().beginNewTransaction("Move Flex Marker");
                dragTransactionOpened = true;
            }

            moveFlexMarkerTo(*wave, flexMarkerDragRect, activeFlexMarkerIndex, pos.x, false);
            repaint();
            break;
        }
        case DragMode::chordEnd:
            dragCurrentBeat = std::round(rawBeat);
            repaint(getChordLaneBounds());
            break;
        case DragMode::arrangementBoundary:
            dragCurrentBeat = tempoGrid::snapToBar(edit->tempoSequence, rawBeat);
            repaint(getArrangementLaneBounds());
            break;
        case DragMode::arrangementSection:
            if (!dragDidMove)
                break;
            updateArrangementSectionDropTarget(pos.x);
            repaint(getArrangementLaneBounds());
            break;
        case DragMode::markerMove:
            dragCurrentBeat = rawBeat;
            repaint(getArrangementLaneBounds());
            break;
        case DragMode::punchCreate:
        case DragMode::punchMove:
        case DragMode::punchResizeLeft:
        case DragMode::punchResizeRight:
            dragCurrentBeat = snappedBeat;
            repaint(rulerBounds);
            break;
        case DragMode::none:
            break;
    }
}

void ArrangeTimelineComponent::mouseUp(const juce::MouseEvent& event)
{
    if (edit == nullptr) {
        dragMode = DragMode::none;
        return;
    }

    // The throttled live drag always writes its very last position on mouse up, inside the
    // same undo transaction (plan 22 item E-09).
    if (dragMode == DragMode::moveClips && dragDidMove)
        applyClipMoveDrag(event.getPosition(), event.mods, true);
    else if (dragDidMove && isClipEditDragMode(dragMode))
        applyClipEditDrag(dragMode, event.getPosition(), event.mods, true);

    const DragMode finishedMode = dragMode;
    const bool didMove = dragDidMove;
    const bool didMutate = dragTransactionOpened;
    dragMode = DragMode::none;
    dragDidMove = false;
    dragTransactionOpened = false;
    dragIsAltDuplicate = false;
    altDuplicateCreated = false;
    clipDragWritePending = false;
    lastClipDragWriteMs = 0.0;

    if (finishedMode == DragMode::tempoLaneMove || finishedMode == DragMode::signatureLaneMove) {
        const int pointIndex = dragMapPointIndex;
        dragMapPointIndex = -1;

        if (pointIndex >= 0 && didMove) {
            const double targetBeat = snapBeat(dragCurrentBeat, false);
            TempoMapController map(*edit);
            const auto result = (finishedMode == DragMode::tempoLaneMove)
                                    ? map.moveTempoPoint(pointIndex, targetBeat)
                                    : map.moveSignaturePoint(pointIndex, targetBeat);

            if (!result.ok) {
                if (onNotice)
                    onNotice(result.message);
            } else {
                if (onEditChanged)
                    onEditChanged();
            }
        }
        repaint();
        return;
    }

    if (finishedMode == DragMode::punchCreate
        || finishedMode == DragMode::punchMove
        || finishedMode == DragMode::punchResizeLeft
        || finishedMode == DragMode::punchResizeRight) {
        finishPunchDrag();
        return;
    }

    if (finishedMode == DragMode::chordEnd) {
        const auto chordId = std::exchange(draggedChordId, te::EditItemID());
        if (didMove)
            setChordEnd(chordId, dragCurrentBeat);
        return;
    }

    if (finishedMode == DragMode::arrangementBoundary) {
        const int boundaryId = activeArrangementBoundaryId;
        activeArrangementBoundaryId = -1;

        if (boundaryId > 0 && ! didMove) {
            // A click near an edge still means the section under the pointer.
            selectedSectionId = boundaryId;
            if (onSectionSelected)
                onSectionSelected(boundaryId);
        } else if (boundaryId > 0) {
            const auto result = draggingLastSectionEnd
                                    ? MarkerController::moveLastSectionEnd(*edit, dragCurrentBeat)
                                    : MarkerController::moveBoundary(*edit, boundaryId, dragCurrentBeat);

            if (! result.ok) {
                if (onNotice)
                    onNotice(result.message);
            } else if (onEditChanged) {
                onEditChanged();
            }
        }

        repaint();
        return;
    }

    if (finishedMode == DragMode::arrangementSection) {
        if (didMove && selectedSectionId > 0 && controller != nullptr) {
            updateArrangementSectionDropTarget(event.getPosition().x);

            const int sectionId = selectedSectionId;
            const bool copy = event.mods.isAltDown();
            const auto result = copy
                                    ? ArrangementController::copySection(*edit,
                                                                         *controller,
                                                                         sectionId,
                                                                         arrangementSectionDropBeforeId)
                                    : ArrangementController::moveSection(*edit,
                                                                         *controller,
                                                                         sectionId,
                                                                         arrangementSectionDropBeforeId);

            if (! result.ok) {
                if (onNotice)
                    onNotice(result.message);
            } else {
                selectedSectionId = copy && result.markerId > 0 ? result.markerId : sectionId;
                if (onEditChanged)
                    onEditChanged();
            }
        }

        repaint();
        return;
    }

    if (finishedMode == DragMode::markerMove) {
        if (activeMarkerId >= 0 && didMove) {
            const auto result = MarkerController::move(*edit, activeMarkerId, markerDragTargetBeat());
            if (result.ok && onEditChanged)
                onEditChanged();
        }

        activeMarkerId = -1;
        repaint();
        return;
    }

    if (finishedMode == DragMode::cycleMove || finishedMode == DragMode::cycleCreate) {
        const auto action = (finishedMode == DragMode::cycleMove)
                                ? CycleStripModel::Action::move
                                : CycleStripModel::Action::create;
        const auto clickRes = CycleStripModel::resolveClick(action, didMove, currentCycleState());
        if (clickRes.shouldToggle)
            requestCycleToggle();
    } else if (finishedMode == DragMode::quickSwipeComp && didMove && controller != nullptr) {
        if (auto* audioTrack = te::findAudioTrackForID(*edit, activeTrackId)) {
            double swStart = std::min(dragStartBeat, dragCurrentBeat);
            double swEnd = std::max(dragStartBeat, dragCurrentBeat);
            if (swEnd - swStart <= kBeatEpsilon) {
                const double slice = (snapDivisionBeats > kBeatEpsilon) ? snapDivisionBeats : 1.0;
                swEnd = swStart + slice;
            }
            controller->applyQuickSwipeComp(*audioTrack, activeTakeFolderId, activeTakeIndex, swStart, swEnd);
            if (onEditChanged)
                onEditChanged();
            headerHost.repaint();
        }
    } else if (didMutate
               && (finishedMode == DragMode::moveClips
                   || finishedMode == DragMode::trimLeft
                   || finishedMode == DragMode::trimRight
                   || finishedMode == DragMode::fadeIn
                   || finishedMode == DragMode::fadeOut
                   || finishedMode == DragMode::loopClip
                   || finishedMode == DragMode::flexMarker
                   || finishedMode == DragMode::automationPoint)) {
        // A single region moved on its own track gets the drag mode policy, in the move's transaction.
        // A pattern fills its region again after the region got longer or shorter.
        if (finishedMode == DragMode::trimLeft || finishedMode == DragMode::trimRight)
            for (const auto& state : initialClipStates)
                if (auto* clip = te::findClipForID(*edit, state.clipId))
                    PatternRegion::lengthChanged(*clip, state.lengthBeats);

        if (finishedMode == DragMode::moveClips && didMove && initialClipStates.size() == 1) {
            const auto audioTracks = te::getAudioTracks(*edit);
            const int originalIdx = initialClipStates.front().audioTrackIndex;
            te::Track* originalTrack = (originalIdx >= 0 && originalIdx < audioTracks.size())
                                           ? audioTracks.getUnchecked(originalIdx)
                                           : nullptr;
            applyDragModeAfterMove(initialClipStates.front().clipId, originalTrack);
        }


        if (onEditChanged)
            onEditChanged();
    }

    activeAutomationPointIndex = -1;
    activeFlexClipId = {};
    activeFlexMarkerIndex = -1;
    flexMarkerDragRect = {};
    initialClipStates.clear();
    updateScrollBars();
    if (mouseInside)
        updateHoverAndCursor(event.getPosition(), event.mods);
    repaint();
}

void ArrangeTimelineComponent::mouseDoubleClick(const juce::MouseEvent& event)
{
    if (edit == nullptr || event.mods.isPopupMenu())
        return;

    if (getTempoLaneBounds().contains(event.getPosition())
        || getSignatureLaneBounds().contains(event.getPosition())) {
        handleTempoLaneDoubleClick(event);
        return;
    }

    if (!timelineBounds.contains(event.getPosition()))
        return;

    const auto pos = event.getPosition();
    const auto* row = findRowAtTimelineY(pos.y);
    if (row == nullptr)
        return;

    if (row->kind == RowKind::arrangementLane) {
        auto* flag = findMarkerFlagAt(pos);
        const int markerId = flag != nullptr ? flag->getMarkerID() : findArrangementSectionAt(pos);

        if (markerId > 0)
            beginMarkerRenameForTest(markerId);

        return;
    }

    if (row->kind == RowKind::chordLane) {
        beginTypingChords(xToBeat(static_cast<float>(pos.x)));
        return;
    }

    if (row->kind == RowKind::takeLane && controller != nullptr) {
        if (auto* at = te::findAudioTrackForID(*edit, row->trackId)) {
            selectedTakeFolderTrackId = row->trackId;
            selectedTakeFolderId = row->takeFolderId;
            selectedTakeIndex = row->takeIndex;
            const int tIdx = te::getAudioTracks(*edit).indexOf(at);
            if (onTakeSelectRequested && tIdx >= 0) {
                onTakeSelectRequested(tIdx, row->takeFolderId, row->takeIndex);
            } else if (controller->selectActiveTake(*at, row->takeFolderId, row->takeIndex)) {
                if (onEditChanged)
                    onEditChanged();
                headerHost.repaint();
                repaint();
            }
        }
        return;
    }

    // Double-click existing automation node removes it cleanly
    if (automationVisible) {
        if (std::exchange(firstClickAddedPoint, false))
            return;

        if (auto* track = te::findTrackForID(*edit, row->trackId)) {
            const auto activeRef = AutomationController(*edit).getActiveAutomationParameter(*track);
            if (activeRef.parameter != nullptr) {
                const int scrollY = px(static_cast<float>(verticalScrollPx));
                const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                                           timelineBounds.getY() + row->yTop - scrollY,
                                                           timelineBounds.getWidth(),
                                                           row->height);
                if (removeAutomationPointAt(*track, *activeRef.parameter, laneRect, pos)) {
                    if (onEditChanged)
                        onEditChanged();
                    repaint();
                    return;
                }
            }
        }
    }

    juce::Rectangle<int> clipRect;
    if (auto* clip = findClipAt(pos, *row, clipRect)) {
        setSingleClipSelection(clip->itemID);

        // In Flex mode a double-click on the body adds a warp marker there.
        if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
            wave != nullptr && FlexController::getMode(*wave) != FlexController::Mode::off) {
            if (findFlexMarkerAt(*wave, clipRect, pos) < 0) {
                if (addFlexMarkerAt(*wave, clipRect, pos.x) >= 0) {
                    if (onEditChanged)
                        onEditChanged();
                    repaint();
                }
            }
            return;
        }

        if (onClipDoubleClicked)
            onClipDoubleClicked(clip);
        repaint();
        return;
    }

    // An empty place on an instrument track: write something there.
    if (automationVisible || ! rowHasClips(*row))
        return;
    auto* track = te::findAudioTrackForID(*edit, row->trackId);
    if (track == nullptr || ! ProjectController::isMidiTrack(*track) || komites::KomitesController::isPlayerTrack(*track))
        return;

    const double clicked = std::max(0.0, xToBeat(static_cast<float>(pos.x)));
    const double barStart = tempoGrid::beatForBarNumber(edit->tempoSequence, tempoGrid::barNumberForBeat(edit->tempoSequence, clicked));
    double start = barStart;
    for (auto* other : track->getClips())
        if (other != nullptr && other->getStartBeat().inBeats() <= clicked && other->getEndBeat().inBeats() > start)
            start = other->getEndBeat().inBeats();

    if (PatternKit::playsDrums(*track)) {
        if (onNewPatternRequested)
            onNewPatternRequested(*track, start);
        return;
    }

    insertBlankMidiRegionOnTrack(*track, start);
    if (const auto clips = getSelectedClipsSnapshot(); clips.size() == 1 && onClipDoubleClicked)
        onClipDoubleClicked(clips.getFirst());
}

void ArrangeTimelineComponent::updateHoverAndCursor(juce::Point<int> pos, const juce::ModifierKeys& mods)
{
    if (edit == nullptr)
        return;

    const HoverTarget prevTarget = hoverTarget;
    const te::EditItemID prevClipId = hoverClipId;
    const te::EditItemID prevTrackId = hoverTrackId;
    const int prevAutoPt = hoverAutoPointIndex;
    const int prevFlexMarker = hoverFlexMarkerIndex;
    const double prevSnapBeat = hoverSnapBeat;

    hoverTarget = HoverTarget::none;
    hoverClipId = {};
    hoverTrackId = {};
    hoverAutoPointIndex = -1;
    hoverFlexMarkerIndex = -1;

    if (findCommentPinAt(pos).isNotEmpty()) {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        return;
    }

    if (getChordLaneBounds().contains(pos)) {
        setMouseCursor(findChordEndNear(pos).isValid() ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
        return;
    }

    if (const auto* arrangementRow = findRowAtTimelineY(pos.y);
        arrangementRow != nullptr && arrangementRow->kind == RowKind::arrangementLane) {
        setMouseCursor(findMarkerFlagAt(pos) != nullptr ? juce::MouseCursor::DraggingHandCursor
                       : findArrangementBoundaryNear(pos) > 0 || findLastSectionEndNear(pos) > 0
                           ? juce::MouseCursor::LeftRightResizeCursor
                           : juce::MouseCursor::NormalCursor);
        return;
    }

    juce::MouseCursor::StandardCursorType standardCursor = juce::MouseCursor::NormalCursor;

    if (getPunchStripBounds().contains(pos)) {
        switch (hitTestPunchStrip(pos)) {
            case PunchHit::leftEdge:
                hoverTarget = HoverTarget::rulerPunchLeft;
                standardCursor = juce::MouseCursor::LeftRightResizeCursor;
                break;
            case PunchHit::rightEdge:
                hoverTarget = HoverTarget::rulerPunchRight;
                standardCursor = juce::MouseCursor::LeftRightResizeCursor;
                break;
            case PunchHit::body:
                hoverTarget = HoverTarget::rulerPunchBody;
                standardCursor = juce::MouseCursor::DraggingHandCursor;
                break;
            case PunchHit::empty:
                hoverTarget = HoverTarget::rulerPunchStripEmpty;
                standardCursor = juce::MouseCursor::CrosshairCursor;
                break;
            case PunchHit::none:
                break;
        }
    } else if (rulerBounds.contains(pos)) {
        const auto hit = CycleStripModel::hitTest(
            static_cast<float>(pos.x), static_cast<float>(pos.y), makeCycleStripGeometry(), currentCycleState());
        switch (hit) {
            case CycleStripModel::HitZone::pillLeftEdge:
                hoverTarget = HoverTarget::rulerCycleLeft;
                standardCursor = juce::MouseCursor::LeftRightResizeCursor;
                break;
            case CycleStripModel::HitZone::pillRightEdge:
                hoverTarget = HoverTarget::rulerCycleRight;
                standardCursor = juce::MouseCursor::LeftRightResizeCursor;
                break;
            case CycleStripModel::HitZone::pillBody:
                hoverTarget = HoverTarget::rulerCycleBody;
                standardCursor = juce::MouseCursor::DraggingHandCursor;
                break;
            case CycleStripModel::HitZone::emptyStrip:
                hoverTarget = HoverTarget::rulerCycleStripEmpty;
                standardCursor = juce::MouseCursor::CrosshairCursor;
                break;
            case CycleStripModel::HitZone::lowerScrub:
                hoverTarget = HoverTarget::rulerScrub;
                standardCursor = juce::MouseCursor::PointingHandCursor;
                break;
            case CycleStripModel::HitZone::none:
                break;
        }
    } else if (timelineBounds.contains(pos)) {
        const auto* row = findRowAtTimelineY(pos.y);
        if (mods.isCommandDown() && secondaryTool != SecondaryTool::pointer) {
            const double rawB = xToBeat(static_cast<float>(pos.x));
            hoverSnapBeat = snapBeat(rawB, mods.isShiftDown());
            if (secondaryTool == SecondaryTool::scissors) {
                hoverTarget = HoverTarget::scissorsTool;
                standardCursor = juce::MouseCursor::CrosshairCursor;
                if (row != nullptr) {
                    juce::Rectangle<int> clipRect;
                    if (auto* clip = findClipAt(pos, *row, clipRect))
                        hoverClipId = clip->itemID;
                    else
                        hoverClipId = findTakeClipAt(pos, *row);
                }
            } else {
                hoverTarget = HoverTarget::marqueeTool;
                standardCursor = juce::MouseCursor::CrosshairCursor;
            }
        } else if (row != nullptr && primaryTool != ArrangeTool::pointer) {
            hoverSnapBeat = snapBeat(xToBeat(static_cast<float>(pos.x)), mods.isShiftDown());
            // Only the Scissors tool previews a split line; the other tools show a crosshair alone.
            if (primaryTool == ArrangeTool::marquee)
                hoverTarget = HoverTarget::marqueeTool;
            else if (primaryTool == ArrangeTool::scissors)
                hoverTarget = HoverTarget::scissorsTool;
            standardCursor = juce::MouseCursor::CrosshairCursor;

            if (primaryTool == ArrangeTool::scissors && rowHasClips(*row)) {
                juce::Rectangle<int> clipRect;
                if (auto* clip = findClipAt(pos, *row, clipRect))
                    hoverClipId = clip->itemID;
                else
                    hoverClipId = findTakeClipAt(pos, *row);
            }
        } else if (row != nullptr) {
            if (row->kind == RowKind::takeLane) {
                hoverTarget = HoverTarget::takeLane;
                hoverTrackId = row->trackId;
                standardCursor = juce::MouseCursor::IBeamCursor;
            } else {
                bool handled = false;
                const int scrollY = px(static_cast<float>(verticalScrollPx));
                const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                                           timelineBounds.getY() + row->yTop - scrollY,
                                                           timelineBounds.getWidth(),
                                                           row->height);

                if (automationVisible && automationScope == AutomationScope::track) {
                    if (auto* track = te::findTrackForID(*edit, row->trackId)) {
                        const auto activeRef = AutomationController(*edit).getActiveAutomationParameter(*track);
                        if (activeRef.parameter != nullptr) {
                            auto& curve = activeRef.parameter->getCurve();
                            const int hitPt = hitTestAutomationPoint(curve, *activeRef.parameter, laneRect, pos);
                            if (hitPt >= 0) {
                                hoverTarget = HoverTarget::automationNode;
                                hoverTrackId = row->trackId;
                                hoverAutoPointIndex = hitPt;
                                standardCursor = juce::MouseCursor::DraggingHandCursor;
                                handled = true;
                            } else {
                                const float curveY = evaluateAutomationYAt(curve, *activeRef.parameter,
                                                                          xToBeat(static_cast<float>(pos.x)), laneRect);
                                if (std::abs(static_cast<float>(pos.y) - curveY) <= kHandleZone) {
                                    hoverTarget = HoverTarget::automationLine;
                                    hoverTrackId = row->trackId;
                                    standardCursor = juce::MouseCursor::CrosshairCursor;
                                    handled = true;
                                } else if (primaryTool != ArrangeTool::marquee && !isRegionNameAt(*row, laneRect, pos)) {
                                    standardCursor = juce::MouseCursor::CrosshairCursor;
                                    handled = true;
                                }
                            }
                        }
                    }
                }

                if (!handled && row->kind == RowKind::audioTrack && controller != nullptr) {
                    if (auto* at = te::findAudioTrackForID(*edit, row->trackId);
                        at != nullptr && controller->hasTakeFolders(*at)) {
                        const auto folders = controller->getTakeFolders(*at);
                        for (int fIdx = static_cast<int>(folders.size()) - 1; fIdx >= 0; --fIdx) {
                            const auto& folder = folders[static_cast<std::size_t>(fIdx)];
                            const auto folderRect = getTakeFolderRect(folder, laneRect);
                            const auto headerBox = getTakeFolderHeaderHitRect(folderRect);
                            const auto chooserBox = getTakeFolderChooserHitRect(folderRect, folder);

                            if (!chooserBox.isEmpty() && chooserBox.contains(pos)) {
                                hoverTarget = HoverTarget::takeFolderChooser;
                                hoverTrackId = row->trackId;
                                hoverTakeFolderId = folder.id;
                                standardCursor = juce::MouseCursor::PointingHandCursor;
                                handled = true;
                                break;
                            }

                            if (headerBox.contains(pos)) {
                                hoverTarget = HoverTarget::takeFolderHeader;
                                hoverTrackId = row->trackId;
                                hoverTakeFolderId = folder.id;
                                standardCursor = juce::MouseCursor::PointingHandCursor;
                                handled = true;
                                break;
                            }
                        }
                    }
                }

                if (!handled) {
                    juce::Rectangle<int> clipRect;
                    if (auto* clip = findClipAt(pos, *row, clipRect)) {
                        hoverClipId = clip->itemID;
                        const auto* audioClip = dynamic_cast<te::AudioClipBase*>(clip);
                        const int edgeZone = clipEdgeZonePx(clipRect.getWidth());
                        const bool nearLeft = (pos.x - clipRect.getX()) <= edgeZone;
                        const bool nearRight = (clipRect.getRight() - pos.x) <= edgeZone;
                        const bool inHeader = (pos.y - clipRect.getY()) <= px(kClipHeaderH);
                        const bool inTopHalf = (pos.y - clipRect.getY()) <= (clipRect.getHeight() / 2);

                        const auto* waveClip = dynamic_cast<const te::WaveAudioClip*>(clip);
                        const int flexIndex = (waveClip != nullptr)
                                                  ? findFlexMarkerAt(*waveClip, clipRect, pos)
                                                  : -1;

                        if (flexIndex >= 0) {
                            hoverTarget = HoverTarget::flexMarker;
                            hoverFlexMarkerIndex = flexIndex;
                            standardCursor = juce::MouseCursor::LeftRightResizeCursor;
                        } else if (audioClip != nullptr && nearLeft && inTopHalf) {
                            hoverTarget = HoverTarget::clipFadeIn;
                            standardCursor = juce::MouseCursor::LeftRightResizeCursor;
                        } else if (nearRight && inHeader && clip->canLoop()) {
                            hoverTarget = HoverTarget::clipLoop;
                            standardCursor = juce::MouseCursor::LeftRightResizeCursor;
                        } else if (audioClip != nullptr && nearRight && inTopHalf) {
                            hoverTarget = HoverTarget::clipFadeOut;
                            standardCursor = juce::MouseCursor::LeftRightResizeCursor;
                        } else if (nearLeft) {
                            hoverTarget = HoverTarget::clipTrimLeft;
                            standardCursor = juce::MouseCursor::LeftRightResizeCursor;
                        } else if (nearRight) {
                            hoverTarget = HoverTarget::clipTrimRight;
                            standardCursor = juce::MouseCursor::LeftRightResizeCursor;
                        } else {
                            hoverTarget = HoverTarget::clipBody;
                            standardCursor = mods.isAltDown()
                                                 ? juce::MouseCursor::CopyingCursor
                                                 : juce::MouseCursor::NormalCursor;
                        }
                    }
                }
            }
        }
    }

    setMouseCursor(standardCursor);

    if (hoverTarget != prevTarget
        || hoverClipId != prevClipId
        || hoverTrackId != prevTrackId
        || hoverAutoPointIndex != prevAutoPt
        || hoverFlexMarkerIndex != prevFlexMarker
        || (hoverTarget == HoverTarget::scissorsTool && std::abs(hoverSnapBeat - prevSnapBeat) > kBeatEpsilon)) {
        repaint();
    }
}

void ArrangeTimelineComponent::mouseMove(const juce::MouseEvent& event)
{
    mouseInside = true;
    lastMousePos = event.getPosition();
    updateHoverAndCursor(lastMousePos, event.mods);
}

void ArrangeTimelineComponent::mouseExit(const juce::MouseEvent&)
{
    mouseInside = false;
    if (hoverTarget != HoverTarget::none || hoverClipId.isValid() || hoverTrackId.isValid()
        || hoverFlexMarkerIndex >= 0) {
        hoverTarget = HoverTarget::none;
        hoverClipId = {};
        hoverTrackId = {};
        hoverAutoPointIndex = -1;
        hoverFlexMarkerIndex = -1;
        setMouseCursor(juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void ArrangeTimelineComponent::modifierKeysChanged(const juce::ModifierKeys& modifiers)
{
    if (mouseInside && dragMode == DragMode::none)
        updateHoverAndCursor(lastMousePos, modifiers);
}

void ArrangeTimelineComponent::mouseWheelMove(const juce::MouseEvent& event,
                                              const juce::MouseWheelDetails& wheel)
{
    const float delta = (std::abs(wheel.deltaY) >= std::abs(wheel.deltaX)) ? wheel.deltaY : wheel.deltaX;

    // Alt+Scroll -> Horizontal zoom anchored at mouse cursor (clamped to timelineBounds left edge)
    if (event.mods.isAltDown()) {
        const float clampedX = std::max(static_cast<float>(timelineBounds.getX()),
                                        static_cast<float>(event.getPosition().x));
        const double anchorBeat = xToBeat(clampedX);
        const double factor = std::pow(kZoomWheelBase, static_cast<double>(delta * 3.0f));
        pixelsPerBeat = std::clamp(pixelsPerBeat * factor,
                                   static_cast<double>(kMinPxPerBeat),
                                   static_cast<double>(kMaxPxPerBeat));
        const double relPx = static_cast<double>(clampedX - static_cast<float>(timelineBounds.getX()));
        scrollBeats = std::max(0.0, anchorBeat - relPx / std::max(1.0, pixelsPerBeat));
        updateScrollBars();
        repaint();
        return;
    }

    // Ctrl+Scroll -> Vertical track height zoom anchored around cursor Y
    if (event.mods.isCommandDown()) {
        const int oldTotalH = std::max(1, getTotalContentHeight());
        const double relY = static_cast<double>(std::clamp(event.getPosition().y - timelineBounds.getY(),
                                                           0,
                                                           std::max(1, timelineBounds.getHeight())));
        const double anchorRatio = (verticalScrollPx + relY) / static_cast<double>(oldTotalH);

        const int step = px(kSpace8) * (delta >= 0.0f ? 1 : -1);
        trackRowHeight = std::clamp(trackRowHeight + step, px(kMinTrackH), px(kMaxTrackH));
        rebuildRows();
        const int newTotalH = std::max(1, getTotalContentHeight());
        verticalScrollPx = std::max(0.0, anchorRatio * static_cast<double>(newTotalH) - relY);
        layoutHeaderWidgets();
        updateScrollBars();
        headerHost.repaint();
        repaint();
        return;
    }

    // Shift+Scroll (Windows-safe deltaX/deltaY fallback) or horizontal touchpad gesture -> Zoom-proportional pan
    if (event.mods.isShiftDown() || std::abs(wheel.deltaX) > std::abs(wheel.deltaY)) {
        const float rawDelta = (std::abs(wheel.deltaX) > 0.001f) ? -wheel.deltaX : -wheel.deltaY;
        const double panBeats = (static_cast<double>(rawDelta) * static_cast<double>(kHorizontalWheelPanPx))
                                / std::max(1.0, pixelsPerBeat);
        scrollBeats = std::max(0.0, scrollBeats + panBeats);
        updateScrollBars();
        repaint();
        return;
    }

    // Standard vertical scroll
    verticalScrollPx = std::max(0.0, verticalScrollPx - static_cast<double>(wheel.deltaY) * static_cast<double>(kSpace48));
    updateScrollBars();
    layoutHeaderWidgets();
    headerHost.repaint();
    repaint();
}

//==============================================================================
void ArrangeTimelineComponent::scrollBarMoved(juce::ScrollBar* bar, double newRangeStart)
{
    if (bar == &hScrollBar) {
        scrollBeats = std::max(0.0, newRangeStart);
        repaint();
    } else if (bar == &vScrollBar) {
        verticalScrollPx = std::max(0.0, newRangeStart);
        layoutHeaderWidgets();
        headerHost.repaint();
        repaint();
    }
}

void ArrangeTimelineComponent::changeListenerCallback(juce::ChangeBroadcaster*)
{
    repaint();
}

void ArrangeTimelineComponent::timerCallback()
{
    if (edit == nullptr)
        return;

    auto& perf = perf_ui::arrangeCounters();
    if (perf.enabled)
        ++perf.timerTicks;

    // A live drag that paused between moves writes its pending position once the throttle
    // interval elapsed, even when no further mouse event arrives (plan 22 item 2H-B08).
    if (clipDragWritePending && dragDidMove
        && juce::Time::getMillisecondCounterHiRes() - lastClipDragWriteMs >= kClipDragWriteIntervalMs) {
        clipDragWritePending = false;
        ++clipDragTimerFlushes;

        if (dragMode == DragMode::moveClips)
            applyClipMoveDrag(pendingClipDragPos, pendingClipDragMods, true);
        else if (isClipEditDragMode(dragMode))
            applyClipEditDrag(dragMode, pendingClipDragPos, pendingClipDragMods, true);
    }

    bool needsRepaint = false;
    bool needsFullRepaint = false;
    bool playheadMoved = false;
    bool autoScrolled = false;
    bool needsHeaderRepaint = false;

    // Poll real per-track stereo LevelMeasurer clients + decay fallback input peaks
    juce::Rectangle<int> dirtyMeterRect;
    const int scrollY = px(static_cast<float>(verticalScrollPx));
    auto markTrackMeterDirty = [&](te::EditItemID trackId, float level) {
        for (auto* hw : headerWidgets) {
            if (hw != nullptr && hw->trackId == trackId) {
                hw->volumeSlider.setMeterLevel(level);
                return;
            }
        }
        for (const auto& row : displayRows) {
            if (row.kind == RowKind::audioTrack && row.trackId == trackId) {
                const int yLocal = row.yTop - scrollY;
                dirtyMeterRect = dirtyMeterRect.getUnion({ 0, yLocal, headerHost.getWidth(), row.height });
                break;
            }
        }
    };

    for (auto& binding : meterBindings) {
        float liveL = binding.peakL * kPeakDecayFactor;
        float liveR = binding.peakR * kPeakDecayFactor;

        if (binding.measurer != nullptr && binding.client != nullptr) {
            const auto ch0 = binding.client->getAndClearAudioLevel(0);
            const auto ch1 = binding.client->getAndClearAudioLevel(1);
            const float mL = dbToMeterNormalized(ch0.dB);
            const float mR = (binding.client->getNumChannelsUsed() > 1)
                                 ? dbToMeterNormalized(ch1.dB)
                                 : mL;
            liveL = std::max(liveL, mL);
            liveR = std::max(liveR, mR);
        }

        if (liveL <= kMinVisiblePeak)
            liveL = 0.0f;
        if (liveR <= kMinVisiblePeak)
            liveR = 0.0f;

        bool bindingDirty = false;
        if (binding.inputPeak > kMinVisiblePeak) {
            binding.inputPeak *= kPeakDecayFactor;
            if (binding.inputPeak <= kMinVisiblePeak)
                binding.inputPeak = 0.0f;
            bindingDirty = true;
        }

        if (std::abs(liveL - binding.peakL) > 0.004f || std::abs(liveR - binding.peakR) > 0.004f) {
            binding.peakL = liveL;
            binding.peakR = liveR;
            bindingDirty = true;
        }

        if (bindingDirty)
            markTrackMeterDirty(binding.trackId,
                                std::max({ binding.peakL, binding.peakR, peakToMeterNormalized(binding.inputPeak) }));
    }

    for (std::size_t i = 0; i < trackPeaks.size(); ++i) {
        float& peak = trackPeaks[i];
        if (peak > kMinVisiblePeak) {
            peak *= kPeakDecayFactor;
            if (peak <= kMinVisiblePeak)
                peak = 0.0f;
            for (const auto& row : displayRows) {
                if (row.kind == RowKind::audioTrack && row.audioTrackIndex == static_cast<int>(i)) {
                    const bool hasBinding = std::any_of(meterBindings.begin(), meterBindings.end(),
                                                        [&](const TrackMeterBinding& b) { return b.trackId == row.trackId; });
                    if (! hasBinding)
                        markTrackMeterDirty(row.trackId, peakToMeterNormalized(peak));
                    break;
                }
            }
        }
    }

    const bool recordingNow = forceRecordRepaintForTest || edit->getTransport().isRecording();
    const bool playingNow = edit->getTransport().isPlaying();

    if (recordingNow && !wasRecording) {
        if (! forceRecordRepaintForTest)
            recordStartBeat = edit->tempoSequence.toBeats(edit->getTransport().getTimeWhenStarted()).inBeats();
        liveTakeLevels.clear();
        needsRepaint = true;
        needsFullRepaint = true;

        // The full repaint covers the start; later ticks grow from this point.
        const double startPosBeats = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
        hasRecordPaintSpan = true;
        lastRecordPaintStartX = beatToX(recordStartBeat);
        lastRecordPaintX = beatToX(std::max(recordStartBeat, startPosBeats));
    } else if (!recordingNow && wasRecording) {
        liveTakeLevels.clear();
        refreshFromEdit();
        if (onEditChanged)
            onEditChanged();

        // The view followed the playhead; bring the start of the take back in sight.
        if (recordStartBeat < scrollBeats) {
            scrollBeats = std::max(0.0, recordStartBeat);
            updateScrollBars();
        }
        needsRepaint = true;
        needsFullRepaint = true;
    }
    wasRecording = recordingNow;

    if (recordingNow && ! needsFullRepaint && ! timelineBounds.isEmpty()) {
        // While the transport records, repaint only the strip the take grew since the last
        // tick, even when the transport paused between moves (plan 22 item 2H-B08).
        const double posBeats = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
        const float x0 = beatToX(std::min(recordStartBeat, posBeats));
        const float x1 = beatToX(std::max(recordStartBeat, posBeats));
        const float recordStartX = beatToX(recordStartBeat);

        // Scroll and zoom move the record start, so the whole span is redrawn once.
        const bool spanReset = ! hasRecordPaintSpan
                               || std::abs(recordStartX - lastRecordPaintStartX) > 0.5f;
        const float stripX0 = spanReset ? x0 : std::min(lastRecordPaintX, x1);
        const float stripX1 = spanReset ? x1 : std::max(lastRecordPaintX, x1);

        if (spanReset || stripX1 - stripX0 >= 0.5f) {
            const int margin = std::max(1, juce::roundToInt(kFocusW));
            lastRecordStripRepaintArea = {
                juce::roundToInt(stripX0) - margin, timelineBounds.getY(),
                std::max(1, juce::roundToInt(stripX1 - stripX0) + margin * 2),
                timelineBounds.getHeight()
            };
            requestPlaybackRepaintArea(lastRecordStripRepaintArea);

            auto& p4 = arrangeP4Counters();
            if (p4.enabled)
                ++p4.recordStripPaints;
        }

        hasRecordPaintSpan = true;
        lastRecordPaintX = x1;
        lastRecordPaintStartX = recordStartX;
    } else if (! recordingNow) {
        hasRecordPaintSpan = false;
    }

    if (playingNow || recordingNow) {
        needsRepaint = true;
        playheadMoved = true;

        // Catch Playhead Auto-Scroll during playback/recording
        if (catchPlayhead && dragMode == DragMode::none && timelineBounds.getWidth() > px(kSpace48)) {
            const double posBeats = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
            const double visibleBeats = static_cast<double>(timelineBounds.getWidth()) / std::max(1.0, pixelsPerBeat);
            const double rightThreshold = scrollBeats + visibleBeats * 0.92;
            const bool crossedRight = (posBeats > rightThreshold && lastPlayheadBeat <= rightThreshold + 2.0);
            const bool wrappedLeft = (posBeats < lastPlayheadBeat && posBeats < scrollBeats);
            if (crossedRight || wrappedLeft) {
                scrollBeats = std::max(0.0, posBeats - visibleBeats * 0.12);
                updateScrollBars();
                autoScrolled = true;
            }
            lastPlayheadBeat = posBeats;
        }
    }

    // Sync header controls only during playback/recording or at low cadence when idle (mutates only on diff)
    if (playingNow || recordingNow || (++idleSyncCounter % 8u) == 0u)
        syncHeaderControlStates(false);

    // A Komites player's state word is read at about 4 Hz; only a changed word repaints.
    if (refreshKomitesFacts(false))
        needsHeaderRepaint = true;

    if (needsHeaderRepaint)
        headerHost.repaint();
    else if (! dirtyMeterRect.isEmpty())
        headerHost.repaint(dirtyMeterRect);
    if (needsRepaint) {
        // A page jump or a model change still repaints everything; a plain playhead step
        // repaints only the old and new strips (plan 22 item E-02).
        if (needsFullRepaint || autoScrolled)
            requestPlaybackRepaint();
        else if (playheadMoved)
            repaintPlayheadStrips();
    }
}

void ArrangeTimelineComponent::runPlaybackTimerTickForTest()
{
    timerCallback();
}

void ArrangeTimelineComponent::setRecordRepaintStateForTest(bool active, double startBeat)
{
    forceRecordRepaintForTest = active;
    recordStartBeat = startBeat;
    wasRecording = false;
    hasRecordPaintSpan = false;
    lastRecordStripRepaintArea = {};
}

juce::StringArray ArrangeTimelineComponent::getHeaderWidgetStatesForTest() const
{
    juce::StringArray states;

    for (auto* w : headerWidgets) {
        if (w == nullptr)
            continue;

        juce::String state;
        state << w->trackId.getRawID()
              << (w->isFolder ? "|folder" : "|track")
              << "|m" << (w->muteBtn.getToggleState() ? 1 : 0)
              << "|s" << (w->soloBtn.getToggleState() ? 1 : 0)
              << "|r" << (w->recordBtn.getToggleState() ? 1 : 0)
              << "|i" << (w->monitorBtn.getToggleState() ? 1 : 0)
              << "|v" << juce::String(w->volumeSlider.getValue(), 4)
              << "|e" << (w->discloseBtn != nullptr && w->discloseBtn->isExpanded() ? 1 : 0)
              << "|rv" << (w->recordBtn.isVisible() ? 1 : 0)
              << "|iv" << (w->monitorBtn.isVisible() ? 1 : 0)
              << "|re" << (w->recordBtn.isEnabled() ? 1 : 0)
              << "|ie" << (w->monitorBtn.isEnabled() ? 1 : 0)
              << "|lv" << (w->liveSwitch != nullptr && w->liveSwitch->isVisible() ? 1 : 0)
              << "|dv" << (w->discloseBtn != nullptr && w->discloseBtn->isVisible() ? 1 : 0);
        states.add(state);
    }

    return states;
}

void ArrangeTimelineComponent::requestPlaybackRepaintArea(juce::Rectangle<int> area)
{
    auto& perf = perf_ui::arrangeCounters();
    area = area.getIntersection(getLocalBounds());
    lastPlayheadRepaintArea = area;

    if (perf.enabled) {
        ++perf.partialRepaints;
        const std::int64_t areaPx = static_cast<std::int64_t>(area.getWidth())
                                    * static_cast<std::int64_t>(area.getHeight());
        perf.repaintAreaPx += areaPx;
        perf.componentAreaPx += static_cast<std::int64_t>(std::max(0, getWidth()))
                                * static_cast<std::int64_t>(std::max(0, getHeight()));
    }

    if (!area.isEmpty())
        repaint(area);
}

void ArrangeTimelineComponent::repaintPlayheadStrips()
{
    if (edit == nullptr || timelineBounds.isEmpty())
        return;

    const double posBeats = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
    const float newX = beatToX(posBeats);

    if (!hasPaintedPlayhead || !hasRequestedPlayhead) {
        // The first tick after a paint wrote no playhead x yet, so the safest repaint is full.
        requestPlaybackRepaint();
        return;
    }

    if (std::abs(newX - lastRequestedPlayheadX) < 0.5f)
        return;

    const auto area = playheadStripAtX(lastRequestedPlayheadX).getUnion(playheadStripAtX(newX));
    lastRequestedPlayheadX = newX;
    requestPlaybackRepaintArea(area);
}

juce::Rectangle<int> ArrangeTimelineComponent::playheadRepaintSpan() const
{
    if (timelineBounds.isEmpty())
        return {};

    const float lowerBandTop = static_cast<float>(rulerBounds.getY())
                               + kCycleStripH
                               + (isAutopunchStripVisible() ? kPunchStripH : 0.0f);
    // One pixel above the cap's top edge and below the canvas, so an antialiased edge never
    // sits on the clip boundary (the cap's coverage would differ from a full paint).
    const int top = juce::roundToInt(lowerBandTop) - 1;
    const int bottom = timelineBounds.getBottom() + 1;
    const juce::Rectangle<int> band(timelineBounds.getX(), top, timelineBounds.getWidth(),
                                    std::max(0, bottom - top));
    return band.getIntersection(getLocalBounds());
}

juce::Rectangle<int> ArrangeTimelineComponent::playheadStripAtX(float x) const
{
    const auto span = playheadRepaintSpan();
    if (span.isEmpty())
        return {};

    // The vertical line, the cap triangle and one antialias pixel on each side.
    const float halfW = std::max(kFocusW * 0.5f, kPlayheadCapHalfW) + kSpace2 + 1.0f;
    const int left = juce::roundToInt(x - halfW);
    const int width = juce::roundToInt(halfW * 2.0f);
    return juce::Rectangle<int>(left, span.getY(), width, span.getHeight()).getIntersection(span);
}

void ArrangeTimelineComponent::requestPlaybackRepaint()
{
    auto& perf = perf_ui::arrangeCounters();
    if (perf.enabled) {
        ++perf.fullRepaints;
        const std::int64_t area = static_cast<std::int64_t>(std::max(0, getWidth()))
                                  * static_cast<std::int64_t>(std::max(0, getHeight()));
        perf.repaintAreaPx += area;
        perf.componentAreaPx += area;
    }
    repaint();
}

CycleStripModel::Geometry ArrangeTimelineComponent::makeCycleStripGeometry() const noexcept
{
    CycleStripModel::Geometry geom;
    geom.rulerY = static_cast<float>(rulerBounds.getY());
    geom.cycleStripHeight = static_cast<float>(px(kCycleStripH));
    geom.rulerBottomY = static_cast<float>(rulerBounds.getBottom()
                                           - (areGlobalTracksVisible() ? px(kTempoLaneH) + px(kSignatureLaneH) : 0));
    geom.timelineOriginX = static_cast<float>(timelineBounds.getX());
    geom.scrollBeats = scrollBeats;
    geom.pixelsPerBeat = std::max(1.0, pixelsPerBeat);
    geom.handleZonePx = kHandleZone;
    geom.clickMoveThresholdPx = static_cast<float>(px(kSpace2));
    return geom;
}

CycleStripModel::CycleState ArrangeTimelineComponent::currentCycleState() const
{
    CycleStripModel::CycleState state;
    if (edit == nullptr)
        return state;

    const auto& transport = edit->getTransport();
    const auto loopRange = transport.getLoopRange();
    state.enabled = transport.looping.get();
    if (loopRange.getLength() > te::TimeDuration::fromSeconds(0.0)) {
        state.startBeat = edit->tempoSequence.toBeats(loopRange.getStart()).inBeats();
        state.endBeat = edit->tempoSequence.toBeats(loopRange.getEnd()).inBeats();
    }
    return state;
}

void ArrangeTimelineComponent::applyCycleRangeBeats(double startBeat,
                                                    double endBeat,
                                                    std::optional<bool> enabled)
{
    if (onCycleRangeChanged) {
        onCycleRangeChanged(startBeat, endBeat, enabled);
        return;
    }

    if (edit != nullptr)
        CycleController::setRange(*edit, nullptr, startBeat, endBeat, enabled);
}

void ArrangeTimelineComponent::requestCycleToggle()
{
    if (onCycleToggleRequested) {
        onCycleToggleRequested();
        return;
    }

    if (edit != nullptr) {
        auto& transport = edit->getTransport();
        transport.looping = !transport.looping.get();
    }
}

//==================================================================================================
// Tempo and time signature lanes
//==================================================================================================
juce::Rectangle<int> ArrangeTimelineComponent::getTempoLaneBounds() const
{
    if (rulerBounds.isEmpty() || ! areGlobalTracksVisible())
        return {};

    auto area = rulerBounds;
    area.removeFromBottom(px(kSignatureLaneH));
    return area.removeFromBottom(px(kTempoLaneH));
}

juce::Rectangle<int> ArrangeTimelineComponent::getSignatureLaneBounds() const
{
    if (rulerBounds.isEmpty() || ! areGlobalTracksVisible())
        return {};

    auto area = rulerBounds;
    return area.removeFromBottom(px(kSignatureLaneH));
}

int ArrangeTimelineComponent::hitTestTempoPoint(juce::Point<int> pos) const
{
    if (edit == nullptr || !getTempoLaneBounds().contains(pos))
        return -1;

    TempoMapController map(*edit);
    const auto font = laf.makeFont(norma::core::text::label, true);
    const auto points = map.getTempoPoints();
    for (int i = static_cast<int>(points.size()) - 1; i >= 0; --i) {
        const auto& point = points[static_cast<std::size_t>(i)];
        const juce::String text(point.bpm, (std::abs(point.bpm - std::round(point.bpm)) < 0.05 ? 0 : 1));
        const float textW = juce::GlyphArrangement::getStringWidth(font, text);
        const float chipW = std::min(kLaneChipMaxW, std::max(kLaneChipMinW, textW + kLaneChipPad * 2.0f));
        const float chipX = beatToX(point.startBeat);
        if (static_cast<float>(pos.x) >= chipX - kSpace2 && static_cast<float>(pos.x) <= chipX + chipW + kSpace2)
            return point.index;
    }

    return -1;
}

int ArrangeTimelineComponent::hitTestSignaturePoint(juce::Point<int> pos) const
{
    if (edit == nullptr || !getSignatureLaneBounds().contains(pos))
        return -1;

    TempoMapController map(*edit);
    const auto font = laf.makeFont(norma::core::text::label, true);
    const auto points = map.getSignaturePoints();
    for (int i = static_cast<int>(points.size()) - 1; i >= 0; --i) {
        const auto& point = points[static_cast<std::size_t>(i)];
        const juce::String text = juce::String(point.numerator) + "/" + juce::String(point.denominator);
        const float textW = juce::GlyphArrangement::getStringWidth(font, text);
        const float chipW = std::min(kLaneChipMaxW, std::max(kLaneChipMinW, textW + kLaneChipPad * 2.0f));
        const float chipX = beatToX(point.startBeat);
        if (static_cast<float>(pos.x) >= chipX - kSpace2 && static_cast<float>(pos.x) <= chipX + chipW + kSpace2)
            return point.index;
    }

    return -1;
}

bool ArrangeTimelineComponent::handleTempoLaneMouseDown(const juce::MouseEvent& event)
{
    const auto pos = event.getPosition();

    if (const int tempoIndex = hitTestTempoPoint(pos); tempoIndex >= 0) {
        dragMode = DragMode::tempoLaneMove;
        dragMapPointIndex = tempoIndex;
        dragDidMove = false;
        dragCurrentBeat = xToBeat(static_cast<float>(pos.x));
        repaint(rulerBounds);
        return true;
    }

    if (const int signatureIndex = hitTestSignaturePoint(pos); signatureIndex >= 0) {
        dragMode = DragMode::signatureLaneMove;
        dragMapPointIndex = signatureIndex;
        dragDidMove = false;
        dragCurrentBeat = xToBeat(static_cast<float>(pos.x));
        repaint(rulerBounds);
        return true;
    }

    return false;
}

void ArrangeTimelineComponent::handleTempoLaneDoubleClick(const juce::MouseEvent& event)
{
    if (edit == nullptr)
        return;

    const auto pos = event.getPosition();
    const double beat = snapBeat(xToBeat(static_cast<float>(pos.x)), false);

    if (getTempoLaneBounds().contains(pos)) {
        if (const int index = hitTestTempoPoint(pos); index >= 0)
            beginMapValueEdit(true, index, getTempoLaneBounds());
        else
            addTempoChangeAtBeat(beat);
        return;
    }

    if (getSignatureLaneBounds().contains(pos)) {
        if (const int index = hitTestSignaturePoint(pos); index >= 0)
            beginMapValueEdit(false, index, getSignatureLaneBounds());
        else
            addSignatureChangeAtBeat(beat);
    }
}

void ArrangeTimelineComponent::showTempoPointMenu(int index, juce::Point<int> screenPos)
{
    if (edit == nullptr || index < 0)
        return;

    TempoMapController map(*edit);
    const auto points = map.getTempoPoints();
    if (index >= static_cast<int>(points.size()))
        return;

    const auto& point = points[static_cast<std::size_t>(index)];
    const juce::String title = "Tempo " + juce::String(point.bpm, 2) + " at bar "
                               + juce::String(tempoGrid::barNumberForBeat(edit->tempoSequence, point.startBeat));

    juce::PopupMenu menu;
    menu.addSectionHeader(title);
    menu.addItem(1, "Change Tempo...");
    menu.addItem(2, "Delete Tempo Change", index > 0);

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, 1, 1 }),
                       [safeThis, index](int result) {
        if (safeThis == nullptr || safeThis->edit == nullptr || result == 0)
            return;

        if (result == 1) {
            safeThis->beginMapValueEdit(true, index, safeThis->getTempoLaneBounds());
            return;
        }

        if (result == 2)
            safeThis->removeTempoPointAt(index);
    });
}

void ArrangeTimelineComponent::removeTempoPointAt(int index)
{
    if (edit == nullptr)
        return;

    TempoMapController map(*edit);
    const auto outcome = map.removeTempoPoint(index);
    if (!outcome.ok) {
        if (onNotice)
            onNotice(outcome.message);
    } else if (onEditChanged) {
        onEditChanged();
    }
    repaint();
}

void ArrangeTimelineComponent::showSignaturePointMenu(int index, juce::Point<int> screenPos)
{
    if (edit == nullptr || index < 0)
        return;

    TempoMapController map(*edit);
    const auto points = map.getSignaturePoints();
    if (index >= static_cast<int>(points.size()))
        return;

    const auto& point = points[static_cast<std::size_t>(index)];
    const juce::String title = "Time signature " + juce::String(point.numerator) + "/"
                               + juce::String(point.denominator) + " at bar "
                               + juce::String(tempoGrid::barNumberForBeat(edit->tempoSequence, point.startBeat));

    juce::PopupMenu menu;
    menu.addSectionHeader(title);
    menu.addItem(1, "Change Time Signature...");
    menu.addItem(2, "Delete Time Signature Change", index > 0);

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, 1, 1 }),
                       [safeThis, index](int result) {
        if (safeThis == nullptr || safeThis->edit == nullptr || result == 0)
            return;

        if (result == 1) {
            safeThis->beginMapValueEdit(false, index, safeThis->getSignatureLaneBounds());
            return;
        }

        if (result == 2) {
            TempoMapController map(*safeThis->edit);
            const auto outcome = map.removeSignaturePoint(index);
            if (!outcome.ok) {
                if (safeThis->onNotice)
                    safeThis->onNotice(outcome.message);
            } else if (safeThis->onEditChanged) {
                safeThis->onEditChanged();
            }
            safeThis->repaint();
        }
    });
}

void ArrangeTimelineComponent::showMapLaneMenu(bool tempoLane, double beat, juce::Point<int> screenPos)
{
    if (edit == nullptr)
        return;

    const int barNumber = tempoGrid::barNumberForBeat(edit->tempoSequence, beat);

    juce::PopupMenu menu;
    menu.addSectionHeader("Bar " + juce::String(barNumber));
    menu.addItem(1, tempoLane ? "Add Tempo Change Here" : "Add Time Signature Change Here");

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, 1, 1 }),
                       [safeThis, tempoLane, beat](int result) {
        if (safeThis == nullptr || result != 1)
            return;

        if (tempoLane)
            safeThis->addTempoChangeAtBeat(beat);
        else
            safeThis->addSignatureChangeAtBeat(beat);
    });
}

void ArrangeTimelineComponent::addTempoChangeAtBeat(double beat)
{
    if (edit == nullptr)
        return;

    // The change is there once a value is typed: leaving the field takes nothing back and adds nothing.
    TempoMapController map(*edit);
    for (const auto& point : map.getTempoPoints())
        if (std::abs(point.startBeat - beat) < 1.0e-3) {
            beginMapValueEdit(true, point.index, getTempoLaneBounds());
            return;
        }
    openMapValueField(true, -1, beat, juce::String(map.getBpmAtBeat(beat), 2), getTempoLaneBounds());
}

void ArrangeTimelineComponent::addSignatureChangeAtBeat(double beat)
{
    if (edit == nullptr)
        return;

    TempoMapController map(*edit);
    for (const auto& point : map.getSignaturePoints())
        if (std::abs(point.startBeat - beat) < 1.0e-3) {
            beginMapValueEdit(false, point.index, getSignatureLaneBounds());
            return;
        }
    const auto current = map.getSignatureAtBeat(beat);
    openMapValueField(false, -1, beat, juce::String(current.numerator) + "/" + juce::String(current.denominator),
                      getSignatureLaneBounds());
}

void ArrangeTimelineComponent::addTempoChangeAtPlayhead()
{
    if (edit == nullptr)
        return;

    const double beat = snapBeat(edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats(), false);
    addTempoChangeAtBeat(beat);
}

void ArrangeTimelineComponent::addSignatureChangeAtPlayhead()
{
    if (edit == nullptr)
        return;

    const double beat = snapBeat(edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats(), false);
    addSignatureChangeAtBeat(beat);
}

void ArrangeTimelineComponent::beginMapValueEdit(bool tempo, int index, juce::Rectangle<int> laneBounds)
{
    if (edit == nullptr || index < 0)
        return;

    TempoMapController map(*edit);
    juce::String text;
    double pointBeat = 0.0;

    if (tempo) {
        const auto points = map.getTempoPoints();
        if (index >= static_cast<int>(points.size()))
            return;
        pointBeat = points[static_cast<std::size_t>(index)].startBeat;
        text = juce::String(points[static_cast<std::size_t>(index)].bpm, 2);
    } else {
        const auto points = map.getSignaturePoints();
        if (index >= static_cast<int>(points.size()))
            return;
        pointBeat = points[static_cast<std::size_t>(index)].startBeat;
        text = juce::String(points[static_cast<std::size_t>(index)].numerator) + "/"
               + juce::String(points[static_cast<std::size_t>(index)].denominator);
    }

    openMapValueField(tempo, index, pointBeat, text, laneBounds);
}

void ArrangeTimelineComponent::openMapValueField(bool tempo, int index, double beat, const juce::String& text,
                                                 juce::Rectangle<int> laneBounds)
{
    mapValueEditor = std::make_unique<juce::TextEditor>();
    mapValueEditor->setFont(laf.makeFont(norma::core::text::label));
    mapValueEditor->setJustification(juce::Justification::centredLeft);
    mapValueEditor->setText(text, false);
    mapValueEditor->selectAll();
    const int editorW = px(kSpace48 + kSpace24);
    const int editorH = px(kControlSm);
    const int anchorX = std::clamp(px(beatToX(beat)),
                                   timelineBounds.getX(),
                                   std::max(timelineBounds.getX(), timelineBounds.getRight() - editorW - px(kSpace4)));
    const int anchorY = std::clamp(laneBounds.getCentreY() - editorH / 2,
                                   0,
                                   std::max(0, getHeight() - editorH - px(kSpace2)));
    mapValueEditor->setBounds(anchorX, anchorY, editorW, editorH);
    mapValueEditor->setColour(juce::TextEditor::backgroundColourId,
                              NormaLookAndFeel::colour(laf.theme().surface_raised));
    mapValueEditor->setColour(juce::TextEditor::textColourId,
                              NormaLookAndFeel::colour(laf.theme().text_primary));
    mapValueEditor->setColour(juce::TextEditor::outlineColourId,
                              NormaLookAndFeel::colour(laf.theme().line_edge));
    mapValueEditor->setColour(juce::TextEditor::focusedOutlineColourId,
                              NormaLookAndFeel::colour(laf.theme().accent_fill));

    mapEditorIsTempo = tempo;
    mapEditorPointIndex = index;
    mapEditorBeat = beat;
    mapEditorOpenedWith = text;

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    mapValueEditor->onReturnKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitMapValueEdit(true, true);
    };
    mapValueEditor->onEscapeKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitMapValueEdit(false);
    };
    mapValueEditor->onFocusLost = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitMapValueEdit(true);
    };

    addAndMakeVisible(*mapValueEditor);
    mapValueEditor->grabKeyboardFocus();
}

void ArrangeTimelineComponent::commitMapValueEdit(bool apply, bool pressedReturn)
{
    if (mapValueEditor == nullptr)
        return;

    const juce::String text = mapValueEditor->getText().trim();
    const bool isTempo = mapEditorIsTempo;
    const int index = mapEditorPointIndex;
    const bool isNew = index < 0;
    mapValueEditor.reset();
    mapEditorPointIndex = -1;

    // Only Return adds a change that changes nothing yet, to be dragged later.
    if (!apply || edit == nullptr || text.isEmpty() || (!pressedReturn && text == mapEditorOpenedWith)) {
        repaint(rulerBounds);
        return;
    }

    TempoMapController map(*edit);
    TempoMapController::Result result;
    bool parsed = false;

    if (isTempo) {
        if (text.containsAnyOf("0123456789")) {
            const double bpm = text.replaceCharacter(',', '.').getDoubleValue();
            result = isNew ? map.setTempoAtBeat(mapEditorBeat, bpm) : map.setTempoAtIndex(index, bpm);
            parsed = true;
        }
    } else {
        const auto parts = juce::StringArray::fromTokens(text, "/ xX", "");
        if (parts.size() >= 2) {
            const int numerator = parts[0].getIntValue(), denominator = parts[1].getIntValue();
            result = isNew ? map.setSignatureAtBeat(mapEditorBeat, numerator, denominator)
                           : map.setSignatureAtIndex(index, numerator, denominator);
            parsed = true;
        }
    }

    if (onNotice && !parsed)
        onNotice(isTempo ? "Type a tempo such as 120." : "Type a time signature such as 3/4.");
    if (parsed && !result.ok && onNotice)
        onNotice(result.message);

    if (parsed && result.ok && onEditChanged)
        onEditChanged();

    repaint();
}

ArrangeTimelineComponent::RightClickTarget ArrangeTimelineComponent::classifyRightClickTarget(
    juce::Point<int> pos) const
{
    if (edit == nullptr)
        return RightClickTarget::none;
    if (getTempoLaneBounds().contains(pos))
        return RightClickTarget::tempoLane;
    if (getSignatureLaneBounds().contains(pos))
        return RightClickTarget::signatureLane;
    if (rulerBounds.contains(pos))
        return RightClickTarget::ruler;
    if (!timelineBounds.contains(pos))
        return RightClickTarget::none;

    const auto* row = findRowAtTimelineY(pos.y);
    if (row != nullptr && row->kind == RowKind::takeLane)
        return RightClickTarget::takeLane;
    if (row != nullptr && row->kind == RowKind::arrangementLane)
        return RightClickTarget::sectionsLane;

    if (row != nullptr && automationVisible) {
        if (auto* track = te::findTrackForID(*edit, row->trackId)) {
            const auto activeRef = AutomationController(*edit).getActiveAutomationParameter(*track);
            if (activeRef.parameter != nullptr) {
                const int scrollY = px(static_cast<float>(verticalScrollPx));
                const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                                           timelineBounds.getY() + row->yTop - scrollY,
                                                           timelineBounds.getWidth(),
                                                           row->height);
                if (isAutomationPointAt(*track, *activeRef.parameter, laneRect, pos))
                    return RightClickTarget::automationPoint;
            }
        }
    }

    if (row != nullptr && rowHasClips(*row)) {
        juce::Rectangle<int> clipRect;
        if (auto* clip = findClipAt(pos, *row, clipRect)) {
            if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip)) {
                if (findFlexMarkerAt(*wave, clipRect, pos) >= 0)
                    return RightClickTarget::flexMarker;
            }
            return RightClickTarget::clip;
        }
    }

    return RightClickTarget::emptyTimeline;
}

te::MarkerClip* ArrangeTimelineComponent::findMarkerFlagAt(juce::Point<int> pos) const
{
    if (edit == nullptr || ! getMarkerFlagStripBounds().contains(pos))
        return nullptr;

    // The chip is 16 px high, but the whole strip takes the click.
    for (const auto& flag : MarkerController::getFlags(*edit))
        if (auto* marker = MarkerController::findMarker(*edit, flag.markerId))
            if (const auto chip = getMarkerChipRect(*marker); pos.x >= chip.getX() && pos.x < chip.getRight())
                return marker;

    return nullptr;
}

double ArrangeTimelineComponent::markerDragTargetBeat() const
{
    return std::max(0.0, snapBeat(markerDragInitialStart + dragCurrentBeat - dragStartBeat, false));
}

void ArrangeTimelineComponent::goToMarker(int markerId)
{
    const auto* marker = edit != nullptr ? MarkerController::findMarker(*edit, markerId) : nullptr;
    if (marker == nullptr)
        return;

    movePlayhead(edit->tempoSequence.toBeats(marker->getPosition().getStart()).inBeats());
    repaint();
}

void ArrangeTimelineComponent::cycleMarker(int markerId)
{
    if (edit == nullptr)
        return;

    const auto result = MarkerController::cycleToMarker(*edit, nullptr, markerId);
    if (result.ok && onEditChanged)
        onEditChanged();
    else if (! result.ok && onNotice)
        onNotice(result.message);

    repaint();
}

void ArrangeTimelineComponent::addMarkerFlagAt(double beat)
{
    if (edit == nullptr)
        return;

    const auto result = MarkerController::add(*edit, {}, beat, 0.0, MarkerController::Kind::flag);
    if (! result.ok) {
        if (onNotice)
            onNotice(result.message);
        return;
    }

    clearMarkerSelection();
    selectedMarkerId = result.markerId;
    if (onEditChanged)
        onEditChanged();
    refreshFromEdit();
    repaint();
}

juce::PopupMenu ArrangeTimelineComponent::buildMarkerMenu(int markerId) const
{
    juce::PopupMenu menu;
    if (edit == nullptr)
        return menu;

    if (markerId > 0) {
        menu.addItem(2, "Go to Marker");
        menu.addItem(3, "Cycle From Here");
        menu.addItem(6, "Rename Marker");
        menu.addItem(5, "Turn into a Section");
        menu.addSeparator();
        menu.addItem(4, "Delete Marker");
        return menu;
    }

    menu.addItem(7, "New Section");
    menu.addItem(1, "Add Marker Here");

    if (! MarkerController::getFlags(*edit).empty()) {
        menu.addSeparator();
        menu.addItem(8, MarkerController::isLaneVisible(*edit) ? "Hide Markers" : "Show Markers");
    }

    if (VolumeShape::isDrawn(*edit, nullptr)) {
        menu.addSeparator();
        menu.addItem(9, "Remove the Song's Fades");
    }

    return menu;
}

void ArrangeTimelineComponent::handleMarkerMenuResult(int markerId, double clickBeat, int itemId)
{
    if (edit == nullptr)
        return;

    MarkerController::Result result;

    switch (itemId) {
        case 1: addMarkerFlagAt(clickBeat); return;
        case 2: goToMarker(markerId); return;
        case 3: cycleMarker(markerId); return;
        case 6: beginMarkerRenameForTest(markerId); return;
        case 4: result = MarkerController::remove(*edit, markerId); break;
        case 5: result = MarkerController::turnIntoSection(*edit, markerId); break;
        case 7: result = MarkerController::appendSection(*edit); break;
        case 8: result = MarkerController::setLaneVisible(*edit, ! MarkerController::isLaneVisible(*edit)); break;
        case 9: removeSongVolumeCurve(); return;
        default: return;
    }

    if (! result.ok) {
        if (onNotice)
            onNotice(result.message);
        return;
    }

    clearMarkerSelection();
    if (onEditChanged)
        onEditChanged();
    refreshFromEdit();
    repaint();
}

void ArrangeTimelineComponent::showMarkerMenu(int markerId, double clickBeat, juce::Point<int> screenPos)
{
    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    buildMarkerMenu(markerId).showMenuAsync(
        juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, px(kBorderW), px(kBorderW) }),
        [safeThis, markerId, clickBeat](int result) {
            if (safeThis != nullptr && result != 0)
                safeThis->handleMarkerMenuResult(markerId, clickBeat, result);
        });
}

float ArrangeTimelineComponent::getTrackVolumeSliderPos(te::Track& track) const
{
    if (auto* vol = getTrackVolumePlugin(track))
        return vol->getSliderPos();
    if (auto* folder = dynamic_cast<te::FolderTrack*>(&track)) {
        if (auto* vca = folder->getVCAPlugin())
            return vca->getSliderPos();
    }
    return 0.0f;
}

bool ArrangeTimelineComponent::setTrackVolumeSliderPos(te::Track& track, float sliderPos)
{
    const float clamped = juce::jlimit(0.0f, 1.0f, sliderPos);
    if (auto* vol = getTrackVolumePlugin(track)) {
        vol->setSliderPos(clamped);
        return true;
    }
    if (auto* folder = dynamic_cast<te::FolderTrack*>(&track)) {
        if (auto* vca = folder->getVCAPlugin()) {
            vca->setSliderPos(clamped);
            return true;
        }
    }
    return false;
}

bool ArrangeTimelineComponent::beginInlineRenameSelectedTrack()
{
    if (edit == nullptr)
        return false;

    const DisplayRow* targetRow = nullptr;
    for (const auto& row : displayRows) {
        if (row.kind == RowKind::audioTrack && row.audioTrackIndex == selectedTrackIndex) {
            targetRow = &row;
            break;
        }
    }

    if (targetRow == nullptr) {
        for (const auto& row : displayRows) {
            if (row.kind == RowKind::audioTrack || row.kind == RowKind::folderStack) {
                targetRow = &row;
                break;
            }
        }
    }

    if (targetRow == nullptr)
        return false;

    if (auto* tr = te::findTrackForID(*edit, targetRow->trackId)) {
        beginInlineRename(*tr, getTrackTitleRect(*targetRow));
        return renameEditor != nullptr;
    }
    return false;
}

//==============================================================================
juce::Rectangle<int> ArrangeTimelineComponent::getMidiConductorLaneBoundsForTest(
    te::FolderTrack& stack) const
{
    for (const auto& row : displayRows) {
        if (row.kind != RowKind::midiConductor)
            continue;

        auto* track = edit != nullptr ? te::findTrackForID(*edit, row.trackId) : nullptr;

        if (track == nullptr)
            continue;

        if (track->getParentFolderTrack() != &stack)
            continue;

        const int scrollY = px(static_cast<float>(verticalScrollPx));
        return { timelineBounds.getX(), timelineBounds.getY() + row.yTop - scrollY,
                 timelineBounds.getWidth(), row.height };
    }

    return {};
}

namespace {

juce::Identifier takeFoldersNodeId()
{
    return juce::Identifier("KANTUS_TAKE_FOLDERS");
}

juce::Identifier takeFolderNodeId()
{
    return juce::Identifier("KANTUS_TAKE_FOLDER");
}

juce::Identifier compNamesPropertyId()
{
    return juce::Identifier("kantusCompNames");
}

juce::Array<juce::var> readCompNames(const juce::ValueTree& state)
{
    const auto value = state.getProperty(compNamesPropertyId());

    if (auto* array = value.getArray())
        return *array;

    return {};
}

} // namespace

juce::ValueTree ArrangeTimelineComponent::findTakeFolderState(const te::AudioTrack& track,
                                                              const juce::String& folderId)
{
    const auto folders = track.state.getChildWithName(takeFoldersNodeId());

    for (const auto& folder : folders)
        if (folder.hasType(takeFolderNodeId())
            && folder.getProperty("id").toString() == folderId)
            return folder;

    return {};
}

juce::String ArrangeTimelineComponent::storedCompName(const te::AudioTrack& track,
                                                      const juce::String& folderId,
                                                      int segmentIndex)
{
    const auto fallback = "Comp " + juce::String(segmentIndex + 1);
    const auto state = findTakeFolderState(track, folderId);

    if (! state.isValid() || segmentIndex < 0)
        return fallback;

    const auto names = readCompNames(state);

    if (segmentIndex < names.size()) {
        const auto stored = names[segmentIndex].toString().trim();
        return stored.isNotEmpty() ? stored : fallback;
    }

    return fallback;
}

juce::String ArrangeTimelineComponent::takeFolderCompLabel(
    const te::AudioTrack& track, const ProjectController::TakeFolderInfo& folder) const
{
    int activeSegment = -1;

    if (edit != nullptr && ! folder.compSegments.empty()) {
        const double beat = edit->tempoSequence
                                .toBeats(edit->getTransport().getPosition())
                                .inBeats();

        for (std::size_t i = 0; i < folder.compSegments.size(); ++i) {
            const auto& segment = folder.compSegments[i];

            if (beat >= segment.startBeat && beat < segment.endBeat) {
                activeSegment = static_cast<int>(i);
                break;
            }
        }
    }

    if (activeSegment < 0 && ! folder.compSegments.empty())
        activeSegment = 0;

    const juce::String takes = juce::String(static_cast<int>(folder.takes.size()))
                               + " takes";

    // Beside "Take 1", "1 take" says nothing.
    if (folder.takes.size() < 2)
        return {};

    if (activeSegment < 0)
        return takes;

    // Only a name that someone gave it: "Comp 3" says nothing.
    const auto name = storedCompName(track, folder.id, activeSegment);
    if (name == "Comp " + juce::String(activeSegment + 1))
        return takes;

    return name + juce::String::fromUTF8(" \xc2\xb7 ") + takes;
}

juce::String ArrangeTimelineComponent::getTakeFolderCompLabelForTest(
    te::AudioTrack& track, const juce::String& folderId) const
{
    const auto folder = controller != nullptr ? controller->getTakeFolder(track, folderId)
                                              : std::nullopt;

    if (! folder.has_value())
        return {};

    return takeFolderCompLabel(track, *folder);
}

bool ArrangeTimelineComponent::setTakeFolderCompName(te::AudioTrack& track,
                                                     const juce::String& folderId,
                                                     int segmentIndex,
                                                     const juce::String& name)
{
    const auto cleaned = name.trim();
    auto state = findTakeFolderState(track, folderId);

    if (! state.isValid() || segmentIndex < 0 || cleaned.isEmpty())
        return false;

    auto names = readCompNames(state);

    while (names.size() <= segmentIndex)
        names.add("Comp " + juce::String(names.size() + 1));

    names.set(segmentIndex, cleaned);
    state.setProperty(compNamesPropertyId(), juce::var(names),
                      &track.edit.getUndoManager());
    return true;
}

} // namespace kantus
