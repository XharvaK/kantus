#include "ui/views/ArrangeTimelineComponent.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace kantus {

namespace {

int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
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
constexpr float kControlMd = norma::core::size::controlMd;
constexpr float kIconSm = norma::core::size::iconSm;
constexpr float kIconLg = norma::core::size::iconLg;

constexpr float kRadiusXs = norma::core::radius::xs;
constexpr float kRadiusSm = norma::core::radius::sm;
constexpr float kBorderW = norma::core::border::width;
constexpr float kFocusW = norma::core::focus::width;

constexpr float kHeaderColW = kSpace48 * 5.0f + kSpace4;
constexpr float kRulerH = kControlMd;
constexpr float kDefaultTrackH = kSpace48 + kSpace32 + kSpace4;
constexpr float kMinTrackH = kSpace48 + kSpace20;
constexpr float kMaxTrackH = kSpace48 * 4.0f;
constexpr float kFolderTrackH = kSpace48 + kSpace8;
constexpr float kTakeLaneH = kSpace32 + kSpace8;
constexpr float kScrollbarW = kSpace12;
constexpr float kClipHeaderH = kIconLg;
constexpr float kHandleZone = kSpace8;
constexpr float kAutoNodeRadius = kSpace4;
constexpr float kMinPxPerBeat = kSpace8;
constexpr float kDefaultPxPerBeat = kSpace24;
constexpr float kMaxPxPerBeat = kSpace48 * 4.0f;
constexpr float kCycleBandH = kSpace6;
constexpr float kTickBarH = kSpace8;
constexpr float kTickBeatH = kSpace4;
constexpr float kFlattenBtnW = kSpace48 + kSpace8;
constexpr float kSnapBtnW = kSpace48;
constexpr float kBadgeW = kSpace32 + kSpace4;
constexpr float kMinClipPx = kSpace4;
constexpr float kPlayheadCapHalfW = kSpace4;
constexpr float kPlayheadCapH = kSpace8;
constexpr float kAutoBadgeW = kSpace32;
constexpr float kAutoDbPillW = kSpace48 + kSpace12;

// Opacity & signal ratios (not colors or pixel literals).
constexpr float kAlphaBarTint = 0.03f;
constexpr float kAlphaBeatGrid = 0.07f;
constexpr float kAlphaBarGrid = 0.22f;
constexpr float kAlphaClipFill = 0.22f;
constexpr float kAlphaClipHeader = 0.45f;
constexpr float kAlphaClipBorder = 0.78f;
constexpr float kAlphaWaveform = 0.88f;
constexpr float kAlphaFadeVeil = 0.35f;
constexpr float kAlphaTakeDim = 0.14f;
constexpr float kAlphaTakeActive = 0.30f;
constexpr float kAlphaAutoVeil = 0.28f;
constexpr float kAlphaMarqueeFill = 0.22f;
constexpr float kAlphaCycleInactive = 0.26f;
constexpr float kPeakDecayFactor = 0.82f;
constexpr float kMeterWarnThreshold = 0.65f;
constexpr float kMeterClipThreshold = 0.88f;
constexpr float kMinVisiblePeak = 0.005f;
constexpr float kDefaultThumbVerticalZoom = 0.92f;

constexpr double kMinTimelineBeats = 128.0;
constexpr double kMinClipBeats = 0.25;
constexpr double kBeatEpsilon = 1.0e-4;
constexpr int kThumbnailResolutionSamples = 512;

juce::String middotSep()
{
    return juce::String::fromUTF8(" \xc2\xb7 ");
}

juce::String formatVolumeDb(float sliderPos)
{
    if (sliderPos <= 0.001f)
        return "-inf dB";
    const float db = te::volumeFaderPositionToDB(sliderPos);
    if (db <= -95.0f)
        return "-inf dB";
    if (std::abs(db) < 0.05f)
        return "0.0 dB";
    return (db > 0.0f ? "+" : "") + juce::String(db, 1) + " dB";
}

std::uint32_t trackAccentColor(const te::Track& track, const norma::kantus::DawColors& daw)
{
    if (track.isFolderTrack())
        return daw.track_stack;

    if (const auto* audioTrack = dynamic_cast<const te::AudioTrack*>(&track)) {
        if (ProjectController::isAuxBusTrack(*audioTrack))
            return daw.track_bus;
        if (ProjectController::isMidiTrack(*audioTrack))
            return daw.track_midi;
    }

    return daw.track_audio;
}

juce::String trackTypeBadge(const te::Track& track)
{
    if (track.isFolderTrack())
        return "STK";

    if (const auto* audioTrack = dynamic_cast<const te::AudioTrack*>(&track)) {
        if (ProjectController::isAuxBusTrack(*audioTrack))
            return "BUS";
        if (ProjectController::isMidiTrack(*audioTrack))
            return "MIDI";
    }

    return "AUD";
}

} // namespace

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

    formatManager.registerBasicFormats();

    addTrackBtn.setTooltip("Add Track or Region (+)");
    addTrackBtn.setWantsKeyboardFocus(false);
    addTrackBtn.onClick = [this] { showAddTrackMenu(); };
    addAndMakeVisible(addTrackBtn);

    automationBtn.setClickingTogglesState(true);
    automationBtn.setTooltip("Toggle Timeline Automation (A)");
    automationBtn.setWantsKeyboardFocus(false);
    automationBtn.onClick = [this] { setAutomationVisible(automationBtn.getToggleState()); };
    addAndMakeVisible(automationBtn);

    snapBtn.setTooltip("Snap Grid Division");
    snapBtn.setWantsKeyboardFocus(false);
    snapBtn.onClick = [this] { showSnapMenu(); };
    addAndMakeVisible(snapBtn);
    updateSnapButtonLabel();

    addAndMakeVisible(headerHost);

    hScrollBar.setAutoHide(false);
    hScrollBar.addListener(this);
    addAndMakeVisible(hScrollBar);

    vScrollBar.setAutoHide(false);
    vScrollBar.addListener(this);
    addAndMakeVisible(vScrollBar);

    refreshFromEdit();
    startTimerHz(30);
}

ArrangeTimelineComponent::~ArrangeTimelineComponent()
{
    stopTimer();
    commitInlineRename(false);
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

void ArrangeTimelineComponent::setAutomationVisible(bool visible)
{
    automationVisible = visible;
    automationBtn.setToggleState(visible, juce::dontSendNotification);
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    automationBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.cycle));
    automationBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));
    repaint();
}

void ArrangeTimelineComponent::setSecondaryTool(SecondaryTool tool)
{
    secondaryTool = tool;
    repaint();
}

void ArrangeTimelineComponent::setSnapDivisionBeats(double beats)
{
    snapDivisionBeats = std::max(0.0, beats);
    updateSnapButtonLabel();
    repaint();
}

void ArrangeTimelineComponent::zoomToSelection()
{
    if (edit == nullptr || timelineBounds.getWidth() <= px(kSpace24))
        return;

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

    const double span = std::max(4.0, maxBeat - minBeat);
    const double paddedSpan = span * 1.15;
    const double marginBeats = (paddedSpan - span) * 0.5;
    const double targetPxPerBeat = static_cast<double>(timelineBounds.getWidth()) / paddedSpan;

    pixelsPerBeat = std::clamp(targetPxPerBeat, static_cast<double>(kMinPxPerBeat), static_cast<double>(kMaxPxPerBeat));
    scrollBeats = std::max(0.0, minBeat - marginBeats);
    updateScrollBars();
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

    rebuildRows();
    rebuildHeaderWidgets();
    layoutHeaderWidgets();
    syncHeaderControlStates();
    updateScrollBars();
    headerHost.repaint();
    repaint();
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
}

void ArrangeTimelineComponent::setEdit(te::Edit& newEdit)
{
    commitInlineRename(false);
    edit = &newEdit;
    selectedClipIds.clear();
    collapsedFolderIds.clear();
    hasMarqueeRange = false;
    dragMode = DragMode::none;
    scrollBeats = 0.0;
    verticalScrollPx = 0.0;
    selectedTrackIndex = 0;
    refreshFromEdit();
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
    if (ignoreSnap || snapDivisionBeats <= kBeatEpsilon)
        return clamped;
    return std::max(0.0, std::round(clamped / snapDivisionBeats) * snapDivisionBeats);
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

//==============================================================================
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
    std::function<void(te::Track&, int)> appendTrack = [&](te::Track& track, int depth) {
        if (te::TrackList::isFixedTrack(track.state) || track.isHidden())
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

            const bool collapsed = collapsedFolderIds.find(folder->itemID.getRawID()) != collapsedFolderIds.end();
            if (!collapsed) {
                for (auto* sub : folder->getAllSubTracks(false)) {
                    if (sub != nullptr)
                        appendTrack(*sub, depth + 1);
                }
            }
            return;
        }

        if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(&track)) {
            DisplayRow row;
            row.kind = RowKind::audioTrack;
            row.trackId = audioTrack->itemID;
            if (auto it = audioIndexMap.find(audioTrack->itemID.getRawID()); it != audioIndexMap.end())
                row.audioTrackIndex = it->second;
            row.depth = depth;
            row.yTop = cursorY;
            row.height = trackRowHeight;
            displayRows.push_back(row);
            cursorY += row.height;

            if (controller != nullptr && controller->isTakeFolderExpanded(*audioTrack)) {
                const int takeCount = controller->getTakeCount(*audioTrack);
                for (int tIdx = 0; tIdx < takeCount; ++tIdx) {
                    DisplayRow takeRow;
                    takeRow.kind = RowKind::takeLane;
                    takeRow.trackId = audioTrack->itemID;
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
    };

    for (auto* topTrack : te::getTopLevelTracks(*edit)) {
        if (topTrack != nullptr)
            appendTrack(*topTrack, 0);
    }
}

void ArrangeTimelineComponent::rebuildHeaderWidgets()
{
    headerWidgets.clear();
    if (edit == nullptr)
        return;

    for (const auto& row : displayRows) {
        if (row.kind == RowKind::takeLane)
            continue;

        auto* track = te::findTrackForID(*edit, row.trackId);
        if (track == nullptr)
            continue;

        auto* w = headerWidgets.add(new HeaderWidgets());
        w->trackId = row.trackId;
        w->isFolder = (row.kind == RowKind::folderStack);

        const te::EditItemID tid = row.trackId;
        const int aIdx = row.audioTrackIndex;

        auto setupToggle = [this](juce::TextButton& btn, const juce::String& tip) {
            btn.setClickingTogglesState(true);
            btn.setTooltip(tip);
            btn.setWantsKeyboardFocus(false);
            headerHost.addAndMakeVisible(btn);
        };

        setupToggle(w->muteBtn, "Mute Track");
        setupToggle(w->soloBtn, "Solo Track");

        w->muteBtn.onClick = [this, tid, w] {
            if (edit == nullptr)
                return;
            if (auto* tr = te::findTrackForID(*edit, tid))
                tr->setMute(w->muteBtn.getToggleState());
            syncHeaderControlStates();
            if (onEditChanged)
                onEditChanged();
        };

        w->soloBtn.onClick = [this, tid, w] {
            if (edit == nullptr)
                return;
            if (auto* tr = te::findTrackForID(*edit, tid))
                tr->setSolo(w->soloBtn.getToggleState());
            syncHeaderControlStates();
            if (onEditChanged)
                onEditChanged();
        };

        w->discloseBtn.setWantsKeyboardFocus(false);
        headerHost.addChildComponent(w->discloseBtn);

        if (w->isFolder) {
            w->discloseBtn.setVisible(true);
            w->discloseBtn.setTooltip("Expand / Collapse Track Stack");
            w->discloseBtn.onClick = [this, tid] {
                const auto raw = tid.getRawID();
                if (collapsedFolderIds.find(raw) != collapsedFolderIds.end())
                    collapsedFolderIds.erase(raw);
                else
                    collapsedFolderIds.insert(raw);
                refreshFromEdit();
            };

            w->volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
            w->volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            w->volumeSlider.setRange(0.0, 1.0, 0.005);
            w->volumeSlider.setWantsKeyboardFocus(false);
            w->volumeSlider.onValueChange = [this, tid, w] {
                if (edit == nullptr)
                    return;
                if (auto* tr = te::findTrackForID(*edit, tid)) {
                    if (auto* vol = getTrackVolumePlugin(*tr))
                        vol->setSliderPos(static_cast<float>(w->volumeSlider.getValue()));
                }
                if (onEditChanged)
                    onEditChanged();
                repaint();
            };
            headerHost.addAndMakeVisible(w->volumeSlider);
        } else {
            auto* audioTrack = dynamic_cast<te::AudioTrack*>(track);
            const bool isBus = audioTrack != nullptr && ProjectController::isAuxBusTrack(*audioTrack);

            setupToggle(w->recordBtn,
                        isBus ? "Aux Bus tracks receive audio via sends, not direct recording" : "Record Arm");
            setupToggle(w->monitorBtn,
                        isBus ? "Aux Bus tracks do not have direct input monitoring" : "Input Monitoring");
            w->recordBtn.setEnabled(!isBus);
            w->monitorBtn.setEnabled(!isBus);

            w->recordBtn.onClick = [this, tid, aIdx, w] {
                if (edit == nullptr)
                    return;
                if (auto* at = te::findAudioTrackForID(*edit, tid)) {
                    setTrackArmed(*at, w->recordBtn.getToggleState());
                    if (aIdx >= 0 && selectedTrackIndex != aIdx) {
                        selectedTrackIndex = aIdx;
                        if (onTrackSelected)
                            onTrackSelected(aIdx);
                    }
                }
                syncHeaderControlStates();
                if (onEditChanged)
                    onEditChanged();
            };

            w->monitorBtn.onClick = [this, tid, aIdx, w] {
                if (edit == nullptr)
                    return;
                if (auto* at = te::findAudioTrackForID(*edit, tid)) {
                    setTrackMonitoring(*at, w->monitorBtn.getToggleState());
                    if (aIdx >= 0 && selectedTrackIndex != aIdx) {
                        selectedTrackIndex = aIdx;
                        if (onTrackSelected)
                            onTrackSelected(aIdx);
                    }
                }
                syncHeaderControlStates();
                if (onEditChanged)
                    onEditChanged();
            };

            w->volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
            w->volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            w->volumeSlider.setRange(0.0, 1.0, 0.005);
            w->volumeSlider.setWantsKeyboardFocus(false);
            w->volumeSlider.onValueChange = [this, tid, w] {
                if (edit == nullptr)
                    return;
                if (auto* at = te::findAudioTrackForID(*edit, tid)) {
                    if (auto* vol = at->getVolumePlugin())
                        vol->setSliderPos(static_cast<float>(w->volumeSlider.getValue()));
                }
                if (onEditChanged)
                    onEditChanged();
                repaint();
            };
            headerHost.addAndMakeVisible(w->volumeSlider);

            w->discloseBtn.setTooltip("Expand / Collapse Vocal Take Folder");
            w->discloseBtn.onClick = [this, tid] {
                if (edit == nullptr || controller == nullptr)
                    return;
                if (auto* at = te::findAudioTrackForID(*edit, tid)) {
                    const bool expanded = controller->isTakeFolderExpanded(*at);
                    controller->setTakeFolderExpanded(*at, !expanded);
                    refreshFromEdit();
                }
            };

            w->flattenBtn.setTooltip("Flatten Vocal Take Folder into Crossfaded Audio Clips");
            w->flattenBtn.setWantsKeyboardFocus(false);
            w->flattenBtn.onClick = [this, tid] {
                if (edit == nullptr || controller == nullptr)
                    return;
                if (auto* at = te::findAudioTrackForID(*edit, tid)) {
                    if (controller->flattenTakeFolder(*at)) {
                        refreshFromEdit();
                        if (onEditChanged)
                            onEditChanged();
                    }
                }
            };
            headerHost.addChildComponent(w->flattenBtn);
        }
    }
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
        if (row.kind == RowKind::takeLane)
            continue;
        if (widgetIdx >= headerWidgets.size())
            break;

        auto* w = headerWidgets.getUnchecked(widgetIdx++);
        const int yLocal = row.yTop - scrollY;
        const int indent = row.depth * gap8;
        auto rowRect = juce::Rectangle<int>(indent, yLocal, std::max(0, hostW - indent), row.height);

        if (row.kind == RowKind::folderStack) {
            auto inner = rowRect.withTrimmedLeft(gap4).reduced(gap8, gap4);
            auto topLine = inner.removeFromTop(ctrlSm);
            w->discloseBtn.setBounds(topLine.removeFromLeft(ctrlSm));

            inner.removeFromTop(gap2);
            auto ctrlLine = inner.removeFromTop(ctrlSm);
            w->muteBtn.setBounds(ctrlLine.removeFromLeft(ctrlSm));
            ctrlLine.removeFromLeft(gap4);
            w->soloBtn.setBounds(ctrlLine.removeFromLeft(ctrlSm));
            ctrlLine.removeFromLeft(gap8);
            w->volumeSlider.setBounds(ctrlLine);
        } else {
            auto* audioTrack = te::findAudioTrackForID(*edit, row.trackId);
            const bool hasTakes = (audioTrack != nullptr && controller != nullptr && controller->getTakeCount(*audioTrack) > 0);

            auto inner = rowRect.withTrimmedLeft(gap4).reduced(gap8, gap4);
            auto topLine = inner.removeFromTop(ctrlSm);
            w->discloseBtn.setVisible(hasTakes);
            w->flattenBtn.setVisible(hasTakes);
            if (hasTakes) {
                w->flattenBtn.setBounds(topLine.removeFromRight(px(kFlattenBtnW)));
                topLine.removeFromRight(gap4);
                w->discloseBtn.setBounds(topLine.removeFromRight(ctrlSm));
            }

            inner.removeFromTop(gap2);
            auto ctrlLine = inner.removeFromTop(ctrlSm);
            w->recordBtn.setBounds(ctrlLine.removeFromLeft(ctrlSm));
            ctrlLine.removeFromLeft(gap4);
            w->monitorBtn.setBounds(ctrlLine.removeFromLeft(ctrlSm));
            ctrlLine.removeFromLeft(gap4);
            w->muteBtn.setBounds(ctrlLine.removeFromLeft(ctrlSm));
            ctrlLine.removeFromLeft(gap4);
            w->soloBtn.setBounds(ctrlLine.removeFromLeft(ctrlSm));
            ctrlLine.removeFromLeft(gap8);
            w->volumeSlider.setBounds(ctrlLine);
        }
    }
}

void ArrangeTimelineComponent::syncHeaderControlStates()
{
    if (edit == nullptr)
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();

    for (auto* w : headerWidgets) {
        if (w == nullptr)
            continue;

        auto* track = te::findTrackForID(*edit, w->trackId);
        if (track == nullptr)
            continue;

        w->muteBtn.setToggleState(track->isMuted(false), juce::dontSendNotification);
        w->muteBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.mute));
        w->muteBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));

        w->soloBtn.setToggleState(track->isSolo(false), juce::dontSendNotification);
        w->soloBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.solo));
        w->soloBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));

        if (!w->volumeSlider.isMouseButtonDown()) {
            if (auto* vol = getTrackVolumePlugin(*track))
                w->volumeSlider.setValue(static_cast<double>(vol->getSliderPos()), juce::dontSendNotification);
        }

        if (w->isFolder) {
            const bool collapsed = collapsedFolderIds.find(w->trackId.getRawID()) != collapsedFolderIds.end();
            w->discloseBtn.setButtonText(collapsed ? ">" : "v");
        } else if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(track)) {
            w->recordBtn.setToggleState(isTrackArmed(*audioTrack), juce::dontSendNotification);
            w->recordBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.record));
            w->recordBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));

            w->monitorBtn.setToggleState(isTrackMonitoring(*audioTrack), juce::dontSendNotification);
            w->monitorBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(d.monitor));
            w->monitorBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.solid_onFill));

            if (controller != nullptr && controller->getTakeCount(*audioTrack) > 0) {
                const bool expanded = controller->isTakeFolderExpanded(*audioTrack);
                w->discloseBtn.setButtonText(expanded ? "v" : ">");
                w->flattenBtn.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
            }
        }
    }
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
}

void ArrangeTimelineComponent::updateSnapButtonLabel()
{
    if (snapDivisionBeats <= kBeatEpsilon)
        snapBtn.setButtonText("Off");
    else if (snapDivisionBeats >= 3.5)
        snapBtn.setButtonText("Bar");
    else if (snapDivisionBeats >= 0.9)
        snapBtn.setButtonText("Beat");
    else
        snapBtn.setButtonText("1/16");
}

void ArrangeTimelineComponent::showAddTrackMenu()
{
    if (edit == nullptr || controller == nullptr)
        return;

    juce::PopupMenu menu;
    menu.addItem(1, "New Audio Track");
    menu.addItem(2, "New MIDI / Instrument Track");
    menu.addItem(3, "New Aux Bus Track");
    menu.addSeparator();
    menu.addItem(4, "Create Summing Track Stack (Selected)");
    menu.addItem(5, "Create Folder Track Stack (Selected)");
    menu.addSeparator();
    menu.addItem(6, "Insert Blank MIDI Region (4 Bars)");
    menu.addItem(7, "Import Audio File to Selected Track...");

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
            int nextBus = 0;
            for (auto* tr : te::getAudioTracks(*self.edit)) {
                if (tr != nullptr && ProjectController::isAuxBusTrack(*tr))
                    ++nextBus;
            }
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
                    const auto startTime = self.edit->getTransport().getPosition();
                    const auto startBeat = self.edit->tempoSequence.toBeats(startTime);
                    const auto endTime = self.edit->tempoSequence.toTime(startBeat + te::BeatDuration::fromBeats(16.0));
                    self.edit->getUndoManager().beginNewTransaction("Insert MIDI Region");
                    track->insertMIDIClip("MIDI Region", { startTime, endTime }, nullptr);
                    self.refreshFromEdit();
                    if (self.onEditChanged)
                        self.onEditChanged();
                }
            }
        } else if (result == 7) {
            self.activeFileChooser = std::make_unique<juce::FileChooser>(
                "Import Audio File",
                juce::File::getSpecialLocation(juce::File::userMusicDirectory),
                "*.wav;*.aiff;*.aif;*.flac;*.ogg;*.mp3");
            const int flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
            self.activeFileChooser->launchAsync(flags, [safeThis](const juce::FileChooser& chooser) {
                if (safeThis == nullptr || safeThis->edit == nullptr)
                    return;
                const juce::File file = chooser.getResult();
                if (!file.existsAsFile())
                    return;

                const auto audioTracks = te::getAudioTracks(*safeThis->edit);
                if (safeThis->selectedTrackIndex >= 0 && safeThis->selectedTrackIndex < audioTracks.size()) {
                    if (auto* track = audioTracks.getUnchecked(safeThis->selectedTrackIndex)) {
                        const double lenSec = te::AudioFile(safeThis->edit->engine, file).getLength();
                        const auto startPos = safeThis->edit->getTransport().getPosition();
                        const auto duration = te::TimeDuration::fromSeconds(lenSec > 0.0 ? lenSec : 4.0);
                        safeThis->edit->getUndoManager().beginNewTransaction("Import Audio Clip");
                        track->insertWaveClip(file.getFileNameWithoutExtension(),
                                              file,
                                              te::ClipPosition{ { startPos, startPos + duration }, {} },
                                              false);
                        safeThis->refreshFromEdit();
                        if (safeThis->onEditChanged)
                            safeThis->onEditChanged();
                    }
                }
            });
        }
    });
}

void ArrangeTimelineComponent::showSnapMenu()
{
    juce::PopupMenu menu;
    menu.addItem(1, "Snap: Bar", true, snapDivisionBeats >= 3.5);
    menu.addItem(2, "Snap: Beat", true, snapDivisionBeats >= 0.9 && snapDivisionBeats < 3.5);
    menu.addItem(3, "Snap: 1/16 Note", true, snapDivisionBeats > kBeatEpsilon && snapDivisionBeats < 0.9);
    menu.addItem(4, "Snap: Off", true, snapDivisionBeats <= kBeatEpsilon);

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&snapBtn), [safeThis](int result) {
        if (safeThis == nullptr || result == 0)
            return;
        if (result == 1)
            safeThis->setSnapDivisionBeats(4.0);
        else if (result == 2)
            safeThis->setSnapDivisionBeats(1.0);
        else if (result == 3)
            safeThis->setSnapDivisionBeats(0.25);
        else if (result == 4)
            safeThis->setSnapDivisionBeats(0.0);
    });
}

void ArrangeTimelineComponent::showTrackContextMenu(te::Track& track, juce::Point<int> screenPos)
{
    if (edit == nullptr || controller == nullptr)
        return;

    const te::EditItemID tid = track.itemID;
    const auto* audioTrack = dynamic_cast<const te::AudioTrack*>(&track);
    const bool hasTakes = audioTrack != nullptr && controller->getTakeCount(*audioTrack) > 0;

    juce::PopupMenu menu;
    menu.addItem(1, "Rename Track");
    menu.addItem(2, "Create Summing Stack from Track");
    if (hasTakes)
        menu.addItem(3, "Flatten Vocal Take Folder");
    menu.addSeparator();
    menu.addItem(4, "Delete Track", te::getAudioTracks(*edit).size() > 1 || track.isFolderTrack());

    juce::Component::SafePointer<ArrangeTimelineComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y, px(kBorderW), px(kBorderW) }),
                       [safeThis, tid](int result) {
        if (safeThis == nullptr || safeThis->edit == nullptr || safeThis->controller == nullptr || result == 0)
            return;

        auto* tr = te::findTrackForID(*safeThis->edit, tid);
        if (tr == nullptr)
            return;

        if (result == 1) {
            const int scrollY = px(static_cast<float>(safeThis->verticalScrollPx));
            for (const auto& r : safeThis->displayRows) {
                if (r.trackId == tid && r.kind != RowKind::takeLane) {
                    const int gap4 = px(kSpace4);
                    const int gap8 = px(kSpace8);
                    auto rect = juce::Rectangle<int>(r.depth * gap8 + gap4 + gap8,
                                                     r.yTop - scrollY + gap4,
                                                     std::max(px(kSpace48), safeThis->headerHost.getWidth() - r.depth * gap8 - gap8 * 3),
                                                     px(kControlSm));
                    safeThis->beginInlineRename(*tr, rect);
                    break;
                }
            }
        } else if (result == 2) {
            juce::Array<te::Track*> list;
            list.add(tr);
            safeThis->controller->createTrackStack(list, true, tr->getName() + " Stack");
            safeThis->refreshFromEdit();
            if (safeThis->onEditChanged)
                safeThis->onEditChanged();
        } else if (result == 3) {
            if (auto* at = dynamic_cast<te::AudioTrack*>(tr)) {
                if (safeThis->controller->flattenTakeFolder(*at)) {
                    safeThis->refreshFromEdit();
                    if (safeThis->onEditChanged)
                        safeThis->onEditChanged();
                }
            }
        } else if (result == 4) {
            if (safeThis->controller->deleteTrack(*tr)) {
                safeThis->refreshFromEdit();
                if (safeThis->onEditChanged)
                    safeThis->onEditChanged();
            }
        }
    });
}

//==============================================================================
bool ArrangeTimelineComponent::isTrackArmed(const te::AudioTrack& track) const
{
    if (edit == nullptr)
        return false;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0))
            return instance->isRecordingEnabled(track.itemID);
    }
    return false;
}

void ArrangeTimelineComponent::setTrackArmed(te::AudioTrack& track, bool armed)
{
    if (edit == nullptr)
        return;

    bool found = false;
    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0)) {
            instance->setRecordingEnabled(track.itemID, armed);
            found = true;
        }
    }

    if (!found && armed) {
        const auto desiredType = ProjectController::isMidiTrack(track)
                                     ? te::InputDevice::physicalMidiDevice
                                     : te::InputDevice::waveDevice;
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance != nullptr && instance->getInputDevice().getDeviceType() == desiredType) {
                [[maybe_unused]] auto res = instance->setTarget(track.itemID, false, &edit->getUndoManager(), 0);
                instance->setRecordingEnabled(track.itemID, true);
                break;
            }
        }
    }
}

bool ArrangeTimelineComponent::isTrackMonitoring(const te::AudioTrack& track) const
{
    if (edit == nullptr)
        return false;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0))
            return instance->isLivePlayEnabled(track);
    }
    return false;
}

void ArrangeTimelineComponent::setTrackMonitoring(te::AudioTrack& track, bool monitoring)
{
    if (edit == nullptr)
        return;

    for (auto* instance : edit->getAllInputDevices()) {
        if (instance != nullptr && te::isOnTargetTrack(*instance, track, 0)) {
            instance->getInputDevice().setMonitorMode(
                monitoring ? te::InputDevice::MonitorMode::on : te::InputDevice::MonitorMode::off);
        }
    }

    bool anyMonitoring = false;
    for (auto* tr : te::getAudioTracks(*edit)) {
        if (tr == nullptr)
            continue;
        for (auto* instance : edit->getAllInputDevices()) {
            if (instance != nullptr && te::isOnTargetTrack(*instance, *tr, 0) && instance->isLivePlayEnabled(*tr)) {
                anyMonitoring = true;
                break;
            }
        }
        if (anyMonitoring)
            break;
    }
    edit->playInStopEnabled = anyMonitoring;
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
void ArrangeTimelineComponent::resized()
{
    auto area = getLocalBounds();
    const int headerW = px(kHeaderColW);
    const int rulerH = px(kRulerH);
    const int scrollW = px(kScrollbarW);
    const int gap4 = px(kSpace4);
    const int gap8 = px(kSpace8);
    const int ctrlSm = px(kControlSm);

    auto topStrip = area.removeFromTop(rulerH);
    headerToolbarBounds = topStrip.removeFromLeft(headerW);
    rulerBounds = topStrip.withTrimmedRight(scrollW);

    // Top-left toolbar buttons (>= 24x24 px each)
    auto toolbarInner = headerToolbarBounds.reduced(gap8, px(kSpace2));
    addTrackBtn.setBounds(toolbarInner.removeFromRight(ctrlSm).withSizeKeepingCentre(ctrlSm, ctrlSm));
    toolbarInner.removeFromRight(gap4);
    automationBtn.setBounds(toolbarInner.removeFromRight(ctrlSm).withSizeKeepingCentre(ctrlSm, ctrlSm));
    toolbarInner.removeFromRight(gap4);
    snapBtn.setBounds(toolbarInner.removeFromRight(px(kSnapBtnW)).withSizeKeepingCentre(px(kSnapBtnW), ctrlSm));

    auto bottomStrip = area.removeFromBottom(scrollW);
    trackHeaderColumnBounds = area.removeFromLeft(headerW);
    headerHost.setBounds(trackHeaderColumnBounds);

    auto rightScrollArea = area.removeFromRight(scrollW);
    timelineBounds = area;

    hScrollBar.setBounds(bottomStrip.withTrimmedLeft(headerW).withTrimmedRight(scrollW));
    vScrollBar.setBounds(rightScrollArea);

    updateScrollBars();
    layoutHeaderWidgets();
}

//==============================================================================
void ArrangeTimelineComponent::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_base));

    paintTopToolbarAndRuler(g);
    paintTimelineCanvas(g);
}

void ArrangeTimelineComponent::paintOverChildren(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const int divW = px(kBorderW);

    // Subtle structural dividers
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(headerToolbarBounds.getRight() - divW, 0, divW, getHeight());
    g.fillRect(0, headerToolbarBounds.getBottom() - divW, getWidth(), divW);

    if (edit == nullptr || timelineBounds.isEmpty())
        return;

    // Playhead spanning ruler + timeline canvas
    const double posBeats = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
    const float playheadX = beatToX(posBeats);
    const float leftEdge = static_cast<float>(timelineBounds.getX());
    const float rightEdge = static_cast<float>(timelineBounds.getRight());

    if (playheadX >= leftEdge && playheadX <= rightEdge) {
        g.setColour(NormaLookAndFeel::colour(d.playhead));
        g.fillRect(playheadX - kBorderW * 0.5f,
                   static_cast<float>(rulerBounds.getY()),
                   kFocusW,
                   static_cast<float>(rulerBounds.getHeight() + timelineBounds.getHeight()));

        juce::Path cap;
        cap.addTriangle(playheadX - kPlayheadCapHalfW, static_cast<float>(rulerBounds.getY()) + kBorderW,
                        playheadX + kPlayheadCapHalfW, static_cast<float>(rulerBounds.getY()) + kBorderW,
                        playheadX, static_cast<float>(rulerBounds.getY()) + kPlayheadCapH);
        g.fillPath(cap);
    }
}

void ArrangeTimelineComponent::paintTopToolbarAndRuler(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    // Full top bar chrome
    auto fullTop = juce::Rectangle<int>(0, 0, getWidth(), rulerBounds.getHeight());
    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(fullTop);

    // Header toolbar label
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::label));
    auto titleBox = headerToolbarBounds.reduced(px(kSpace12), 0)
                        .withTrimmedRight(px(kControlSm * 2.0f + kSnapBtnW + kSpace16));
    g.drawFittedText("Tracks", titleBox, juce::Justification::centredLeft, 1);

    if (rulerBounds.isEmpty())
        return;

    juce::Graphics::ScopedSaveState rulerClip(g);
    g.reduceClipRegion(rulerBounds);

    // Cycle range band in upper ruler strip
    if (edit != nullptr) {
        const auto loopRange = edit->getTransport().getLoopRange();
        const bool cycleOn = edit->getTransport().looping.get();
        if (loopRange.getLength() > te::TimeDuration::fromSeconds(0.0)) {
            const double startB = edit->tempoSequence.toBeats(loopRange.getStart()).inBeats();
            const double endB = edit->tempoSequence.toBeats(loopRange.getEnd()).inBeats();
            const float x1 = beatToX(startB);
            const float x2 = beatToX(endB);
            if (x2 > static_cast<float>(rulerBounds.getX()) && x1 < static_cast<float>(rulerBounds.getRight())) {
                const auto cycleRect = juce::Rectangle<float>(
                    x1,
                    static_cast<float>(rulerBounds.getY()) + kSpace2,
                    std::max(kMinClipPx, x2 - x1),
                    kCycleBandH);
                g.setColour(NormaLookAndFeel::colour(d.cycle).withAlpha(cycleOn ? 1.0f : kAlphaCycleInactive));
                g.fillRoundedRectangle(cycleRect, kRadiusXs * 0.5f);
                g.setColour(NormaLookAndFeel::colour(d.cycle));
                g.drawRoundedRectangle(cycleRect, kRadiusXs * 0.5f, kBorderW);
            }
        }
    }

    // Adaptive bar / beat ticks & tabular bar numbers
    const double beatsPerBar = getTimeSigBeatsPerBar();
    const double startBeat = std::max(0.0, std::floor(scrollBeats));
    const double endBeat = scrollBeats + static_cast<double>(rulerBounds.getWidth()) / std::max(1.0, pixelsPerBeat) + beatsPerBar;
    const int barLabelStep = (pixelsPerBeat * beatsPerBar < static_cast<double>(kSpace32))
                                 ? 4
                                 : (pixelsPerBeat * beatsPerBar < static_cast<double>(kSpace48) ? 2 : 1);

    g.setFont(laf.makeFont(norma::core::text::meta, true));
    for (int beat = static_cast<int>(startBeat); beat <= static_cast<int>(std::ceil(endBeat)); ++beat) {
        const float x = beatToX(static_cast<double>(beat));
        if (x < static_cast<float>(rulerBounds.getX()) - kSpace16 || x > static_cast<float>(rulerBounds.getRight()))
            continue;

        const int barLen = std::max(1, static_cast<int>(std::round(beatsPerBar)));
        const bool isBar = (beat % barLen) == 0;
        const int barNumber = (beat / barLen) + 1;

        if (isBar) {
            g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(0.6f));
            g.fillRect(x, static_cast<float>(rulerBounds.getBottom()) - kTickBarH, kBorderW, kTickBarH);

            if (((barNumber - 1) % barLabelStep) == 0) {
                g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
                g.drawText(juce::String(barNumber),
                           juce::Rectangle<int>(px(x + kSpace4),
                                                rulerBounds.getY() + px(kSpace8),
                                                px(kSpace32),
                                                px(kIconLg)),
                           juce::Justification::centredLeft);
            }
        } else if (pixelsPerBeat >= static_cast<double>(kSpace16)) {
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.fillRect(x, static_cast<float>(rulerBounds.getBottom()) - kTickBeatH, kBorderW, kTickBeatH);
        }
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

    for (const auto& row : displayRows) {
        const int yLocal = row.yTop - scrollY;
        if (yLocal + row.height < 0 || yLocal > headerHost.getHeight())
            continue;

        auto* track = te::findTrackForID(*edit, row.trackId);
        if (track == nullptr)
            continue;

        const int indent = row.depth * gap8;
        auto rowRect = juce::Rectangle<int>(0, yLocal, headerHost.getWidth(), row.height);

        if (row.kind == RowKind::takeLane) {
            g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
            g.fillRect(rowRect);

            auto* audioTrack = dynamic_cast<te::AudioTrack*>(track);
            const auto takes = (audioTrack != nullptr && controller != nullptr)
                                   ? controller->getTakes(*audioTrack)
                                   : std::vector<ProjectController::TakeInfo>{};
            const auto segs = (audioTrack != nullptr && controller != nullptr)
                                  ? controller->getCompSegments(*audioTrack)
                                  : std::vector<ProjectController::CompSegment>{};

            bool isActiveInComp = false;
            for (const auto& seg : segs) {
                if (seg.takeIndex == row.takeIndex) {
                    isActiveInComp = true;
                    break;
                }
            }

            // Tree indent stripe
            g.setColour(NormaLookAndFeel::colour(isActiveInComp ? d.track_audio : t.line_edge));
            g.fillRect(indent, yLocal, gap2, row.height);

            auto inner = rowRect.withTrimmedLeft(indent + gap8).reduced(gap4, gap4);
            auto badgeRect = inner.removeFromRight(px(kBadgeW + kSpace8)).withSizeKeepingCentre(px(kBadgeW + kSpace8), px(kIconLg));
            g.setColour(NormaLookAndFeel::colour(isActiveInComp ? t.accent_fill : t.surface_raised));
            g.fillRoundedRectangle(badgeRect.toFloat(), kRadiusXs);
            g.setColour(NormaLookAndFeel::colour(isActiveInComp ? t.accent_onFill : t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::meta));
            g.drawFittedText(isActiveInComp ? "Comp" : "Take", badgeRect, juce::Justification::centred, 1);

            const juce::String takeLabel = (row.takeIndex >= 0 && row.takeIndex < static_cast<int>(takes.size()))
                                               ? takes[static_cast<std::size_t>(row.takeIndex)].name
                                               : ("Take " + juce::String(row.takeIndex + 1));
            g.setColour(NormaLookAndFeel::colour(isActiveInComp ? t.text_primary : t.text_secondary));
            g.setFont(laf.makeFont(norma::core::text::label));
            g.drawFittedText(takeLabel, inner, juce::Justification::centredLeft, 1);

            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.fillRect(rowRect.getX(), rowRect.getBottom() - divW, rowRect.getWidth(), divW);
            continue;
        }

        const bool isSelected = (row.kind == RowKind::audioTrack && row.audioTrackIndex == selectedTrackIndex);
        if (isSelected) {
            g.setColour(NormaLookAndFeel::colour(t.state_selected));
            g.fillRect(rowRect);
        }

        const std::uint32_t stripeColor = trackAccentColor(*track, d);
        g.setColour(NormaLookAndFeel::colour(stripeColor));
        g.fillRect(indent, yLocal, gap4, row.height);

        auto inner = rowRect.withTrimmedLeft(indent + gap4).reduced(gap8, gap4);
        auto topLine = inner.removeFromTop(ctrlSm);

        if (row.kind == RowKind::folderStack) {
            topLine.removeFromLeft(ctrlSm + gap4);
            auto badgeBox = topLine.removeFromRight(px(kBadgeW)).withSizeKeepingCentre(px(kBadgeW), px(kIconLg));
            g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
            g.fillRoundedRectangle(badgeBox.toFloat(), kRadiusXs);
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::meta));
            g.drawFittedText(trackTypeBadge(*track), badgeBox, juce::Justification::centred, 1);

            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.setFont(laf.makeFont(norma::core::text::strong));
            g.drawFittedText(track->getName(), topLine.withTrimmedRight(gap4), juce::Justification::centredLeft, 1);
        } else {
            auto* audioTrack = dynamic_cast<te::AudioTrack*>(track);
            const int takeCount = (audioTrack != nullptr && controller != nullptr)
                                      ? controller->getTakeCount(*audioTrack)
                                      : 0;
            if (takeCount > 0) {
                topLine.removeFromRight(px(kFlattenBtnW) + gap4 + ctrlSm + gap4);
            } else {
                auto badgeBox = topLine.removeFromRight(px(kBadgeW)).withSizeKeepingCentre(px(kBadgeW), px(kIconLg));
                g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
                g.fillRoundedRectangle(badgeBox.toFloat(), kRadiusXs);
                g.setColour(NormaLookAndFeel::colour(t.line_divider));
                g.drawRoundedRectangle(badgeBox.toFloat().reduced(kBorderW * 0.5f), kRadiusXs, kBorderW);
                g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
                g.setFont(laf.makeFont(norma::core::text::meta));
                g.drawFittedText(trackTypeBadge(*track), badgeBox, juce::Justification::centred, 1);
            }

            const juce::String prefix = (row.audioTrackIndex >= 0)
                                            ? (juce::String(row.audioTrackIndex + 1) + middotSep())
                                            : juce::String{};
            g.setColour(NormaLookAndFeel::colour(isSelected ? t.text_primary : t.text_secondary));
            g.setFont(laf.makeFont(norma::core::text::strong));
            g.drawFittedText(prefix + track->getName(), topLine.withTrimmedRight(gap4), juce::Justification::centredLeft, 1);

            // Meter well below controls line
            inner.removeFromTop(gap2 + ctrlSm + gap4);
            auto meterRect = inner.removeFromTop(px(kSpace6));
            const float peak = (row.audioTrackIndex >= 0 && row.audioTrackIndex < static_cast<int>(trackPeaks.size()))
                                   ? trackPeaks[static_cast<std::size_t>(row.audioTrackIndex)]
                                   : 0.0f;
            paintMeterWell(g, meterRect, peak);
        }

        // Bottom row divider (steps aside softly on selected item, NRM-LAY-011)
        if (!isSelected) {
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

    // Subtle alternating bar shading + vertical bar/beat gridlines
    const double beatsPerBar = getTimeSigBeatsPerBar();
    const int barLen = std::max(1, static_cast<int>(std::round(beatsPerBar)));
    const int firstBeat = std::max(0, static_cast<int>(std::floor(scrollBeats)));
    const int lastBeat = static_cast<int>(std::ceil(scrollBeats + static_cast<double>(timelineBounds.getWidth()) / std::max(1.0, pixelsPerBeat))) + barLen;

    for (int beat = (firstBeat / barLen) * barLen; beat <= lastBeat; beat += barLen) {
        const int barIdx = beat / barLen;
        if ((barIdx % 2) == 1) {
            const float x1 = beatToX(static_cast<double>(beat));
            const float x2 = beatToX(static_cast<double>(beat + barLen));
            g.setColour(NormaLookAndFeel::colour(t.solid_fill).withAlpha(kAlphaBarTint));
            g.fillRect(x1, static_cast<float>(timelineBounds.getY()), x2 - x1, static_cast<float>(timelineBounds.getHeight()));
        }
    }

    for (int beat = firstBeat; beat <= lastBeat; ++beat) {
        const float x = beatToX(static_cast<double>(beat));
        if (x < static_cast<float>(timelineBounds.getX()) || x > static_cast<float>(timelineBounds.getRight()))
            continue;
        const bool isBar = (beat % barLen) == 0;
        if (!isBar && pixelsPerBeat < static_cast<double>(kSpace16))
            continue;
        g.setColour(NormaLookAndFeel::colour(t.line_divider).withAlpha(isBar ? kAlphaBarGrid : kAlphaBeatGrid));
        g.fillRect(x, static_cast<float>(timelineBounds.getY()), kBorderW, static_cast<float>(timelineBounds.getHeight()));
    }

    if (edit == nullptr)
        return;

    const int scrollY = px(static_cast<float>(verticalScrollPx));

    for (const auto& row : displayRows) {
        const int yScreen = timelineBounds.getY() + row.yTop - scrollY;
        if (yScreen + row.height < timelineBounds.getY() || yScreen > timelineBounds.getBottom())
            continue;

        auto laneRect = juce::Rectangle<int>(timelineBounds.getX(), yScreen, timelineBounds.getWidth(), row.height);
        auto* track = te::findTrackForID(*edit, row.trackId);
        if (track == nullptr)
            continue;

        paintTrackLaneBackground(g, row, laneRect);

        if (row.kind == RowKind::takeLane) {
            if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(track))
                paintTakeLane(g, *audioTrack, row.takeIndex, laneRect);
            continue;
        }

        if (row.kind == RowKind::folderStack) {
            if (automationVisible)
                paintAutomationOverlay(g, *track, laneRect);
            continue;
        }

        if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(track)) {
            const std::uint32_t col = trackAccentColor(*audioTrack, d);
            for (auto* clip : audioTrack->getClips()) {
                if (clip == nullptr)
                    continue;
                const bool sel = isClipSelected(clip->itemID);
                if (auto* waveClip = dynamic_cast<te::WaveAudioClip*>(clip))
                    paintAudioClip(g, *waveClip, laneRect, col, sel);
                else if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip))
                    paintMidiClip(g, *midiClip, laneRect, col, sel);
            }

            if (controller != nullptr && controller->getTakeCount(*audioTrack) > 0)
                paintTakeFolderComposite(g, *audioTrack, laneRect);

            paintLiveRecordingClip(g, *audioTrack, laneRect);

            if (automationVisible)
                paintAutomationOverlay(g, *audioTrack, laneRect);
        }
    }

    // Marquee range overlay
    if (hasMarqueeRange && marqueeEndBeat > marqueeStartBeat + kBeatEpsilon) {
        for (const auto& row : displayRows) {
            if (row.kind == RowKind::audioTrack && row.audioTrackIndex == marqueeTrackIndex) {
                const int yScreen = timelineBounds.getY() + row.yTop - scrollY;
                const float x1 = beatToX(marqueeStartBeat);
                const float x2 = beatToX(marqueeEndBeat);
                const auto mRect = juce::Rectangle<float>(x1, static_cast<float>(yScreen), std::max(kMinClipPx, x2 - x1), static_cast<float>(row.height));
                g.setColour(NormaLookAndFeel::colour(t.accent_fill).withAlpha(kAlphaMarqueeFill));
                g.fillRect(mRect);
                g.setColour(NormaLookAndFeel::colour(t.accent_text));
                g.drawRect(mRect, kBorderW);
                break;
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
}

void ArrangeTimelineComponent::paintTrackLaneBackground(juce::Graphics& g,
                                                        const DisplayRow& row,
                                                        juce::Rectangle<int> laneRect)
{
    const auto& t = laf.theme();
    const int divW = px(kBorderW);

    if (row.kind == RowKind::takeLane) {
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken).withAlpha(0.55f));
        g.fillRect(laneRect);
    } else if (row.kind == RowKind::audioTrack && row.audioTrackIndex == selectedTrackIndex) {
        g.setColour(NormaLookAndFeel::colour(t.state_hover));
        g.fillRect(laneRect);
    }

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(laneRect.getX(), laneRect.getBottom() - divW, laneRect.getWidth(), divW);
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

    const auto& t = laf.theme();
    const auto clipF = clipRect.toFloat();
    const auto baseCol = NormaLookAndFeel::colour(trackColor);

    g.setColour(baseCol.withAlpha(selected ? kAlphaClipFill * 1.45f : kAlphaClipFill));
    g.fillRoundedRectangle(clipF, kRadiusSm);

    auto headerF = clipF.withHeight(std::min(kClipHeaderH, clipF.getHeight()));
    g.setColour(baseCol.withAlpha(selected ? kAlphaClipHeader * 1.35f : kAlphaClipHeader));
    g.fillRoundedRectangle(headerF, kRadiusSm);

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    const juce::String title = clip.isLooping()
                                   ? (clip.getName() + middotSep() + "Loop")
                                   : clip.getName();
    g.drawFittedText(title,
                     headerF.toNearestInt().reduced(px(kSpace6), 0),
                     juce::Justification::centredLeft,
                     1);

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
            g.setColour(baseCol.withAlpha(kAlphaWaveform));
            if (clip.isLooping() && clip.getLoopLength().inSeconds() > 0.0) {
                const double loopStartSec = clip.getLoopStart().inSeconds();
                const double loopLenSec = clip.getLoopLength().inSeconds();
                double elapsed = 0.0;
                while (elapsed < clipLenSec) {
                    const double segLen = std::min(loopLenSec, clipLenSec - elapsed);
                    const int x0 = body.getX() + px(static_cast<float>((elapsed / clipLenSec) * body.getWidth()));
                    const int x1 = body.getX() + px(static_cast<float>(((elapsed + segLen) / clipLenSec) * body.getWidth()));
                    auto segRect = juce::Rectangle<int>(x0, body.getY(), std::max(1, x1 - x0), body.getHeight());
                    thumb->drawChannels(g, segRect, loopStartSec, loopStartSec + segLen, kDefaultThumbVerticalZoom);
                    if (elapsed > 0.0) {
                        g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(0.5f));
                        g.fillRect(x0, body.getY(), px(kBorderW), body.getHeight());
                        g.setColour(baseCol.withAlpha(kAlphaWaveform));
                    }
                    elapsed += loopLenSec;
                }
            } else {
                const double srcStart = std::max(0.0, pos.getOffset().inSeconds());
                const double srcEnd = srcStart + clipLenSec * std::max(0.01, clip.getSpeedRatio());
                thumb->drawChannels(g, body, srcStart, srcEnd, kDefaultThumbVerticalZoom);
            }
        } else {
            g.setColour(baseCol.withAlpha(0.45f));
            g.fillRect(body.getX(), body.getCentreY(), body.getWidth(), px(kBorderW));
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
                g.setColour(NormaLookAndFeel::colour(t.text_primary).withAlpha(0.8f));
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
                g.setColour(NormaLookAndFeel::colour(t.text_primary).withAlpha(0.8f));
                g.drawLine(xStart, static_cast<float>(body.getY()),
                           static_cast<float>(body.getRight()), static_cast<float>(body.getBottom()), kBorderW);
            }
        }
    }

    g.setColour(selected ? NormaLookAndFeel::colour(t.line_ring) : baseCol.withAlpha(kAlphaClipBorder));
    g.drawRoundedRectangle(clipF.reduced(kBorderW * 0.5f), kRadiusSm, selected ? kFocusW : kBorderW);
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

    const auto& t = laf.theme();
    const auto clipF = clipRect.toFloat();
    const auto baseCol = NormaLookAndFeel::colour(trackColor);

    g.setColour(baseCol.withAlpha(selected ? kAlphaClipFill * 1.45f : kAlphaClipFill));
    g.fillRoundedRectangle(clipF, kRadiusSm);

    auto headerF = clipF.withHeight(std::min(kClipHeaderH, clipF.getHeight()));
    g.setColour(baseCol.withAlpha(selected ? kAlphaClipHeader * 1.35f : kAlphaClipHeader));
    g.fillRoundedRectangle(headerF, kRadiusSm);

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    const juce::String title = clip.isLooping()
                                   ? (clip.getName() + middotSep() + "Loop")
                                   : clip.getName();
    g.drawFittedText(title,
                     headerF.toNearestInt().reduced(px(kSpace6), 0),
                     juce::Justification::centredLeft,
                     1);

    // Real MIDI note preview blocks from MidiList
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
            const double loopStartB = clip.isLooping() ? clip.getLoopStartBeats().inBeats() : 0.0;
            const float noteH = std::max(kSpace2, std::min(kSpace6, static_cast<float>(body.getHeight()) / static_cast<float>(maxNote - minNote + 2)));

            g.setColour(baseCol.withAlpha(kAlphaWaveform));
            for (double repOffset = 0.0; repOffset < clipLenB; repOffset += loopLenB) {
                if (repOffset > 0.0) {
                    const float divX = beatToX(clipStartB + repOffset);
                    g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(0.5f));
                    g.fillRect(divX, static_cast<float>(body.getY()), kBorderW, static_cast<float>(body.getHeight()));
                    g.setColour(baseCol.withAlpha(kAlphaWaveform));
                }

                for (const auto* n : notes) {
                    if (n == nullptr || n->isMute())
                        continue;
                    const double relStart = n->getStartBeat().inBeats() - loopStartB;
                    if (relStart < 0.0 || relStart >= loopLenB)
                        continue;

                    const double absStart = clipStartB + repOffset + relStart;
                    const double absEnd = std::min(clipStartB + clipLenB,
                                                   absStart + std::min(n->getLengthBeats().inBeats(), loopLenB - relStart));
                    const float nx1 = beatToX(absStart);
                    const float nx2 = std::max(nx1 + kSpace2, beatToX(absEnd));
                    const float pitchNorm = static_cast<float>(n->getNoteNumber() - minNote) / static_cast<float>(std::max(1, maxNote - minNote));
                    const float ny = static_cast<float>(body.getBottom()) - noteH - pitchNorm * (static_cast<float>(body.getHeight()) - noteH);
                    g.fillRoundedRectangle(nx1, ny, nx2 - nx1, noteH, kBorderW);
                }
            }
        }
    }

    g.setColour(selected ? NormaLookAndFeel::colour(t.line_ring) : baseCol.withAlpha(kAlphaClipBorder));
    g.drawRoundedRectangle(clipF.reduced(kBorderW * 0.5f), kRadiusSm, selected ? kFocusW : kBorderW);
}

void ArrangeTimelineComponent::paintTakeFolderComposite(juce::Graphics& g,
                                                        te::AudioTrack& track,
                                                        juce::Rectangle<int> laneRect)
{
    if (controller == nullptr)
        return;

    const auto takes = controller->getTakes(track);
    const auto segments = controller->getCompSegments(track);
    if (takes.empty())
        return;

    double minBeat = std::numeric_limits<double>::max();
    double maxBeat = 0.0;
    for (const auto& tk : takes) {
        minBeat = std::min(minBeat, tk.startBeat);
        maxBeat = std::max(maxBeat, tk.startBeat + tk.lengthBeats);
    }
    if (maxBeat <= minBeat + kBeatEpsilon)
        return;

    const float x1 = beatToX(minBeat);
    const float x2 = beatToX(maxBeat);
    auto folderRect = juce::Rectangle<int>(px(x1),
                                           laneRect.getY() + px(kSpace4),
                                           std::max(px(kMinClipPx), px(x2 - x1)),
                                           std::max(px(kSpace24), laneRect.getHeight() - px(kSpace8)));
    if (folderRect.getRight() < timelineBounds.getX() || folderRect.getX() > timelineBounds.getRight())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto col = NormaLookAndFeel::colour(d.track_audio);
    const auto folderF = folderRect.toFloat();

    g.setColour(col.withAlpha(kAlphaClipFill));
    g.fillRoundedRectangle(folderF, kRadiusSm);

    auto headerF = folderF.withHeight(std::min(kClipHeaderH, folderF.getHeight()));
    g.setColour(col.withAlpha(kAlphaClipHeader * 1.2f));
    g.fillRoundedRectangle(headerF, kRadiusSm);

    const bool expanded = controller->isTakeFolderExpanded(track);
    const auto chevRect = juce::Rectangle<float>(headerF.getX() + kSpace6,
                                                 headerF.getCentreY() - kSpace4,
                                                 kSpace8,
                                                 kSpace8);
    paintDisclosureGlyph(g, chevRect, expanded, NormaLookAndFeel::colour(t.text_primary));

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    const juce::String label = "Take Folder" + middotSep() + juce::String(static_cast<int>(takes.size()))
                               + (takes.size() == 1 ? " Take" : " Takes");
    g.drawFittedText(label,
                     headerF.toNearestInt().withTrimmedLeft(px(kSpace20)).reduced(px(kSpace4), 0),
                     juce::Justification::centredLeft,
                     1);

    // Draw each comp segment slice inside composite folder body
    auto body = folderRect.withTrimmedTop(px(kClipHeaderH)).reduced(px(kSpace2), px(kSpace4));
    if (!body.isEmpty() && edit != nullptr) {
        juce::Graphics::ScopedSaveState bodyClip(g);
        g.reduceClipRegion(body);

        for (const auto& seg : segments) {
            if (seg.takeIndex < 0 || seg.takeIndex >= static_cast<int>(takes.size()))
                continue;
            const auto& take = takes[static_cast<std::size_t>(seg.takeIndex)];
            const int sx1 = px(beatToX(seg.startBeat));
            const int sx2 = px(beatToX(seg.endBeat));
            auto segRect = juce::Rectangle<int>(sx1, body.getY(), std::max(1, sx2 - sx1), body.getHeight());

            if (auto* thumb = getOrCreateThumbnail(take.audioFile); thumb != nullptr && thumb->getTotalLength() > 0.0) {
                const auto originT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(take.startBeat));
                const auto segStartT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(seg.startBeat));
                const auto segEndT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(seg.endBeat));
                const double srcStart = std::max(0.0, (segStartT - originT).inSeconds());
                const double srcEnd = std::max(srcStart + 0.001, (segEndT - originT).inSeconds());
                g.setColour(col.withAlpha(kAlphaWaveform));
                thumb->drawChannels(g, segRect, srcStart, srcEnd, kDefaultThumbVerticalZoom);
            } else {
                g.setColour(col.withAlpha(kAlphaWaveform));
                const float cy = static_cast<float>(segRect.getCentreY());
                const int stepPx = px(kSpace4);
                const float barW = kSpace2;
                for (int x = segRect.getX(); x < segRect.getRight(); x += stepPx) {
                    const float phase = static_cast<float>(x - folderRect.getX()) * 0.07f
                                        + static_cast<float>(seg.takeIndex) * 1.1f;
                    const float amp = (0.20f + 0.65f * std::abs(std::sin(phase) * std::cos(phase * 0.37f)))
                                      * (static_cast<float>(segRect.getHeight()) * 0.44f);
                    g.fillRect(static_cast<float>(x), cy - amp, barW, amp * 2.0f);
                }
            }

            // Crisp comp splice boundary
            g.setColour(NormaLookAndFeel::colour(t.text_primary).withAlpha(0.6f));
            g.fillRect(sx1, body.getY(), px(kBorderW), body.getHeight());
        }
    }

    g.setColour(col.withAlpha(kAlphaClipBorder));
    g.drawRoundedRectangle(folderF.reduced(kBorderW * 0.5f), kRadiusSm, kBorderW);
}

void ArrangeTimelineComponent::paintTakeLane(juce::Graphics& g,
                                             te::AudioTrack& track,
                                             int takeIndex,
                                             juce::Rectangle<int> laneRect)
{
    if (controller == nullptr || edit == nullptr)
        return;

    const auto takes = controller->getTakes(track);
    if (takeIndex < 0 || takeIndex >= static_cast<int>(takes.size()))
        return;

    const auto& take = takes[static_cast<std::size_t>(takeIndex)];
    const auto segments = controller->getCompSegments(track);
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto col = NormaLookAndFeel::colour(d.track_audio);

    const int tx1 = px(beatToX(take.startBeat));
    const int tx2 = px(beatToX(take.startBeat + take.lengthBeats));
    auto takeRect = juce::Rectangle<int>(tx1,
                                         laneRect.getY() + px(kSpace2),
                                         std::max(px(kMinClipPx), tx2 - tx1),
                                         std::max(px(kSpace16), laneRect.getHeight() - px(kSpace4)));
    if (takeRect.getRight() < timelineBounds.getX() || takeRect.getX() > timelineBounds.getRight())
        return;

    // Dim full take backing
    g.setColour(col.withAlpha(kAlphaTakeDim));
    g.fillRoundedRectangle(takeRect.toFloat(), kRadiusXs);

    // Highlight active comped spans on this take lane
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

    // Live Quick Swipe drag preview
    if (dragMode == DragMode::quickSwipeComp && activeTrackId == track.itemID && activeTakeIndex == takeIndex) {
        const double swStart = std::min(dragStartBeat, dragCurrentBeat);
        const double swEnd = std::max(dragStartBeat, dragCurrentBeat);
        if (swEnd > swStart + kBeatEpsilon) {
            const int sx1 = px(beatToX(swStart));
            const int sx2 = px(beatToX(swEnd));
            auto previewRect = juce::Rectangle<int>(sx1, takeRect.getY(), std::max(1, sx2 - sx1), takeRect.getHeight());
            g.setColour(NormaLookAndFeel::colour(t.accent_fill).withAlpha(kAlphaMarqueeFill * 1.6f));
            g.fillRoundedRectangle(previewRect.toFloat(), kRadiusXs);
            g.setColour(NormaLookAndFeel::colour(t.line_ring));
            g.drawRoundedRectangle(previewRect.toFloat(), kRadiusXs, kFocusW);
        }
    }

    // Waveform preview on take lane
    auto waveBox = takeRect.reduced(px(kSpace2), px(kSpace4));
    if (auto* thumb = getOrCreateThumbnail(take.audioFile); thumb != nullptr && thumb->getTotalLength() > 0.0) {
        const auto startT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(take.startBeat));
        const auto endT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(take.startBeat + take.lengthBeats));
        g.setColour(col.withAlpha(0.75f));
        thumb->drawChannels(g, waveBox, 0.0, std::max(0.01, (endT - startT).inSeconds()), kDefaultThumbVerticalZoom);
    } else {
        g.setColour(col.withAlpha(0.4f));
        g.fillRect(waveBox.getX(), waveBox.getCentreY(), waveBox.getWidth(), px(kBorderW));
    }

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(takeRect.toFloat().reduced(kBorderW * 0.5f), kRadiusXs, kBorderW);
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
    const double startB = std::min(recordStartBeat, nowBeat);
    const float x1 = beatToX(startB);
    const float x2 = std::max(x1 + kSpace12, beatToX(nowBeat));

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto recCol = NormaLookAndFeel::colour(d.record);
    const auto rect = juce::Rectangle<float>(x1,
                                             static_cast<float>(laneRect.getY()) + kSpace4,
                                             x2 - x1,
                                             std::max(kSpace24, static_cast<float>(laneRect.getHeight()) - kSpace8));

    g.setColour(recCol.withAlpha(0.32f));
    g.fillRoundedRectangle(rect, kRadiusSm);
    g.setColour(recCol);
    g.drawRoundedRectangle(rect.reduced(kBorderW * 0.5f), kRadiusSm, kFocusW);

    g.setColour(NormaLookAndFeel::colour(t.accent_onFill));
    g.setFont(laf.makeFont(norma::core::text::meta));
    g.drawFittedText("REC" + middotSep() + track.getName(),
                     rect.toNearestInt().withHeight(px(kClipHeaderH)).reduced(px(kSpace6), 0),
                     juce::Justification::centredLeft,
                     1);
}

void ArrangeTimelineComponent::paintAutomationOverlay(juce::Graphics& g,
                                                      te::Track& track,
                                                      juce::Rectangle<int> laneRect)
{
    auto* vol = getTrackVolumePlugin(track);
    if (vol == nullptr || vol->volParam == nullptr || edit == nullptr)
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto& curve = vol->volParam->getCurve();

    // Subtle veil over clips so volume automation line reads crisply
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken).withAlpha(kAlphaAutoVeil));
    g.fillRect(laneRect);

    // "Vol" badge in lane top-left (pairs semantic color with text, NRM-COL-002)
    auto badgeRect = juce::Rectangle<int>(laneRect.getX() + px(kSpace6),
                                          laneRect.getY() + px(kSpace4),
                                          px(kAutoBadgeW),
                                          px(kIconSm + kSpace4));
    g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
    g.fillRoundedRectangle(badgeRect.toFloat(), kRadiusXs);
    g.setColour(NormaLookAndFeel::colour(d.cycle));
    g.drawRoundedRectangle(badgeRect.toFloat(), kRadiusXs, kBorderW);
    g.setFont(laf.makeFont(norma::core::text::meta));
    g.drawFittedText("Vol", badgeRect, juce::Justification::centred, 1);

    const auto curveCol = NormaLookAndFeel::colour(d.cycle);
    const int numPts = curve.getNumPoints();

    if (numPts == 0) {
        const float y = normalizedAutomationToY(vol->getSliderPos(), laneRect);
        g.setColour(curveCol.withAlpha(0.75f));
        g.drawLine(static_cast<float>(laneRect.getX()), y,
                   static_cast<float>(laneRect.getRight()), y, kBorderW);
        return;
    }

    juce::Path path;
    const float firstVal = curve.getPointValue(0);
    const float firstY = normalizedAutomationToY(firstVal, laneRect);
    path.startNewSubPath(static_cast<float>(laneRect.getX()), firstY);

    for (int i = 0; i < numPts; ++i) {
        const double beat = te::toBeats(curve.getPointPosition(i), edit->tempoSequence).inBeats();
        const float pxX = beatToX(beat);
        const float pxY = normalizedAutomationToY(curve.getPointValue(i), laneRect);
        path.lineTo(pxX, pxY);
    }

    const float lastY = normalizedAutomationToY(curve.getPointValue(numPts - 1), laneRect);
    path.lineTo(static_cast<float>(laneRect.getRight()), lastY);

    g.setColour(curveCol);
    g.strokePath(path, juce::PathStrokeType(kFocusW));

    // Breakpoint handles
    for (int i = 0; i < numPts; ++i) {
        const double beat = te::toBeats(curve.getPointPosition(i), edit->tempoSequence).inBeats();
        const float pxX = beatToX(beat);
        const float pxY = normalizedAutomationToY(curve.getPointValue(i), laneRect);
        if (pxX < static_cast<float>(laneRect.getX()) - kSpace12 || pxX > static_cast<float>(laneRect.getRight()) + kSpace12)
            continue;

        const bool isDraggingNode = (dragMode == DragMode::automationPoint
                                     && activeTrackId == track.itemID
                                     && activeAutomationPointIndex == i);
        const float r = isDraggingNode ? (kAutoNodeRadius + kSpace2 * 0.5f) : kAutoNodeRadius;
        g.setColour(NormaLookAndFeel::colour(isDraggingNode ? t.solid_fill : t.surface_overlay));
        g.fillEllipse(pxX - r, pxY - r, r * 2.0f, r * 2.0f);
        g.setColour(curveCol);
        g.drawEllipse(pxX - r, pxY - r, r * 2.0f, r * 2.0f, kFocusW);

        if (isDraggingNode) {
            auto pill = juce::Rectangle<int>(px(pxX + kSpace8), px(pxY - kIconLg * 0.5f), px(kAutoDbPillW), px(kIconLg));
            pill.setPosition(std::min(pill.getX(), laneRect.getRight() - pill.getWidth() - px(kSpace4)),
                             std::clamp(pill.getY(), laneRect.getY() + px(kSpace2), laneRect.getBottom() - pill.getHeight() - px(kSpace2)));
            g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
            g.fillRoundedRectangle(pill.toFloat(), kRadiusXs);
            g.setColour(NormaLookAndFeel::colour(t.line_edge));
            g.drawRoundedRectangle(pill.toFloat(), kRadiusXs, kBorderW);
            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.setFont(laf.makeFont(norma::core::text::meta, true));
            g.drawFittedText(formatVolumeDb(curve.getPointValue(i)), pill, juce::Justification::centred, 1);
        }
    }
}

void ArrangeTimelineComponent::paintMeterWell(juce::Graphics& g,
                                              juce::Rectangle<int> area,
                                              float peakLevel) const
{
    if (area.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto rf = area.toFloat();

    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(rf, kRadiusXs);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(rf.reduced(kBorderW * 0.5f), kRadiusXs, kBorderW);

    const float clamped = std::clamp(peakLevel, 0.0f, 1.0f);
    if (clamped <= kMinVisiblePeak)
        return;

    const auto fillCol = clamped > kMeterClipThreshold
                             ? NormaLookAndFeel::colour(d.meterClip)
                             : (clamped > kMeterWarnThreshold
                                    ? NormaLookAndFeel::colour(d.meterWarn)
                                    : NormaLookAndFeel::colour(d.meterSafe));
    g.setColour(fillCol);
    g.fillRoundedRectangle(rf.withWidth(rf.getWidth() * clamped).reduced(kBorderW), kRadiusXs);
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

te::Clip* ArrangeTimelineComponent::findClipAt(juce::Point<int> pos,
                                               const DisplayRow& row,
                                               juce::Rectangle<int>& outClipRect) const
{
    if (edit == nullptr || row.kind != RowKind::audioTrack)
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
        if (clip == nullptr)
            continue;
        const auto rect = getClipRect(*clip, laneRect);
        if (rect.contains(pos)) {
            outClipRect = rect;
            return clip;
        }
    }
    return nullptr;
}

bool ArrangeTimelineComponent::isClipSelected(te::EditItemID id) const noexcept
{
    return std::find(selectedClipIds.begin(), selectedClipIds.end(), id) != selectedClipIds.end();
}

void ArrangeTimelineComponent::setSingleClipSelection(te::EditItemID id)
{
    selectedClipIds.clear();
    if (id.isValid())
        selectedClipIds.push_back(id);
}

void ArrangeTimelineComponent::clearClipSelection()
{
    selectedClipIds.clear();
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

juce::AudioThumbnail* ArrangeTimelineComponent::getOrCreateThumbnail(const juce::File& file)
{
    if (!file.existsAsFile())
        return nullptr;

    const std::string key = file.getFullPathName().toStdString();
    if (auto it = thumbnails.find(key); it != thumbnails.end())
        return it->second.get();

    auto thumb = std::make_unique<juce::AudioThumbnail>(kThumbnailResolutionSamples, formatManager, thumbnailCache);
    thumb->addChangeListener(this);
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
                                                     juce::Rectangle<int> laneRect,
                                                     juce::Point<int> pos) const
{
    if (edit == nullptr)
        return -1;

    const float hitR = kHandleZone + kSpace2;
    for (int i = 0; i < curve.getNumPoints(); ++i) {
        const double beat = te::toBeats(curve.getPointPosition(i), edit->tempoSequence).inBeats();
        const float pxX = beatToX(beat);
        const float pxY = normalizedAutomationToY(curve.getPointValue(i), laneRect);
        const float dx = static_cast<float>(pos.x) - pxX;
        const float dy = static_cast<float>(pos.y) - pxY;
        if (dx * dx + dy * dy <= hitR * hitR)
            return i;
    }
    return -1;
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

//==============================================================================
void ArrangeTimelineComponent::handleHeaderMouseDown(const juce::MouseEvent& event)
{
    commitInlineRename(true);
    if (edit == nullptr)
        return;

    const auto* row = findRowAtHeaderY(event.getPosition().y);
    if (row == nullptr)
        return;

    if (row->kind == RowKind::takeLane) {
        if (auto* audioTrack = te::findAudioTrackForID(*edit, row->trackId); audioTrack != nullptr && controller != nullptr) {
            const auto takes = controller->getTakes(*audioTrack);
            if (row->takeIndex >= 0 && row->takeIndex < static_cast<int>(takes.size())) {
                const auto& tk = takes[static_cast<std::size_t>(row->takeIndex)];
                controller->applyQuickSwipeComp(*audioTrack, row->takeIndex, tk.startBeat, tk.startBeat + tk.lengthBeats);
                if (onEditChanged)
                    onEditChanged();
                headerHost.repaint();
                repaint();
            }
        }
        return;
    }

    if (row->kind == RowKind::audioTrack && row->audioTrackIndex >= 0) {
        selectedTrackIndex = row->audioTrackIndex;
        if (onTrackSelected)
            onTrackSelected(selectedTrackIndex);
        headerHost.repaint();
        repaint();
    }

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
    if (row == nullptr || row->kind == RowKind::takeLane)
        return;

    auto* tr = te::findTrackForID(*edit, row->trackId);
    if (tr == nullptr)
        return;

    const int scrollY = px(static_cast<float>(verticalScrollPx));
    const int gap4 = px(kSpace4);
    const int gap8 = px(kSpace8);
    const int indent = row->depth * gap8;
    const int yLocal = row->yTop - scrollY;
    auto titleRect = juce::Rectangle<int>(indent + gap4 + gap8,
                                          yLocal + gap4,
                                          std::max(px(kSpace48), headerHost.getWidth() - indent - gap8 * 3),
                                          px(kControlSm));
    if (row->kind == RowKind::folderStack)
        titleRect.removeFromLeft(px(kControlSm) + gap4);

    if (titleRect.contains(event.getPosition()))
        beginInlineRename(*tr, titleRect);
}

//==============================================================================
bool ArrangeTimelineComponent::keyPressed(const juce::KeyPress& key)
{
    // Single-key shortcuts never fire while editing text (NRM-ACC-012).
    if (dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) != nullptr)
        return false;

    const auto mods = key.getModifiers();
    const juce::juce_wchar ch = juce::CharacterFunctions::toLowerCase(key.getTextCharacter());

    if (mods.isCommandDown() && !mods.isShiftDown() && !mods.isAltDown()) {
        if (ch == 't') {
            splitAtPlayhead();
            return true;
        }
        if (ch == 'd' && controller != nullptr) {
            const auto clips = getSelectedClips();
            if (!clips.isEmpty()) {
                std::vector<te::EditItemID> newIds;
                for (auto* c : clips) {
                    if (c != nullptr) {
                        if (auto* dup = controller->duplicateClip(*c))
                            newIds.push_back(dup->itemID);
                    }
                }
                if (!newIds.empty()) {
                    selectedClipIds = std::move(newIds);
                    if (onEditChanged)
                        onEditChanged();
                    repaint();
                }
                return true;
            }
        }
        if (ch == 'a' && edit != nullptr) {
            selectedClipIds.clear();
            for (auto* tr : te::getAudioTracks(*edit)) {
                if (tr == nullptr)
                    continue;
                for (auto* c : tr->getClips()) {
                    if (c != nullptr)
                        selectedClipIds.push_back(c->itemID);
                }
            }
            repaint();
            return true;
        }
    }

    if (!mods.isAnyModifierKeyDown()) {
        if (ch == 'a') {
            setAutomationVisible(!automationVisible);
            return true;
        }
        if (ch == 'z') {
            zoomToSelection();
            return true;
        }
        if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) {
            if (edit == nullptr)
                return false;

            if (hasMarqueeRange && marqueeEndBeat > marqueeStartBeat + kBeatEpsilon) {
                const auto audioTracks = te::getAudioTracks(*edit);
                if (marqueeTrackIndex >= 0 && marqueeTrackIndex < audioTracks.size()) {
                    if (auto* tr = audioTracks.getUnchecked(marqueeTrackIndex)) {
                        const auto t1 = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(marqueeStartBeat));
                        const auto t2 = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(marqueeEndBeat));
                        edit->getUndoManager().beginNewTransaction("Delete Marquee Region");
                        tr->deleteRegion({ t1, t2 }, nullptr);
                        hasMarqueeRange = false;
                        if (onEditChanged)
                            onEditChanged();
                        repaint();
                        return true;
                    }
                }
            }

            const auto clips = getSelectedClips();
            if (!clips.isEmpty()) {
                edit->getUndoManager().beginNewTransaction("Delete Clips");
                for (auto* c : clips) {
                    if (c != nullptr)
                        c->removeFromParent();
                }
                clearClipSelection();
                if (onEditChanged)
                    onEditChanged();
                repaint();
                return true;
            }
        }
        if (key == juce::KeyPress::escapeKey) {
            if (hasMarqueeRange) {
                hasMarqueeRange = false;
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

    if (edit == nullptr)
        return;

    const auto pos = event.getPosition();
    dragMode = DragMode::none;
    dragStartPos = pos;
    dragCurrentPos = pos;
    dragStartBeat = xToBeat(static_cast<float>(pos.x));
    dragCurrentBeat = dragStartBeat;
    initialClipStates.clear();
    activeClipId = {};
    activeTrackId = {};
    activeTakeIndex = -1;
    activeAutomationPointIndex = -1;

    // 1. Ruler interactions: Cycle range drag/resize & playhead scrub
    if (rulerBounds.contains(pos)) {
        const auto loopRange = edit->getTransport().getLoopRange();
        const double loopStartB = edit->tempoSequence.toBeats(loopRange.getStart()).inBeats();
        const double loopEndB = edit->tempoSequence.toBeats(loopRange.getEnd()).inBeats();
        const float lx1 = beatToX(loopStartB);
        const float lx2 = beatToX(loopEndB);
        const bool inCycleBand = pos.y <= rulerBounds.getY() + px(kCycleBandH + kSpace6);

        if (inCycleBand && loopRange.getLength() > te::TimeDuration::fromSeconds(0.0)) {
            initialLoopRange = loopRange;
            if (std::abs(static_cast<float>(pos.x) - lx1) <= kHandleZone) {
                dragMode = DragMode::cycleResizeLeft;
                return;
            }
            if (std::abs(static_cast<float>(pos.x) - lx2) <= kHandleZone) {
                dragMode = DragMode::cycleResizeRight;
                return;
            }
            if (static_cast<float>(pos.x) > lx1 && static_cast<float>(pos.x) < lx2) {
                dragMode = DragMode::cycleMove;
                return;
            }
        }

        const double targetBeat = snapBeat(dragStartBeat, event.mods.isAltDown());
        edit->getTransport().setPosition(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(targetBeat)));
        dragMode = DragMode::scrubPlayhead;
        repaint();
        return;
    }

    if (!timelineBounds.contains(pos))
        return;

    const auto* row = findRowAtTimelineY(pos.y);
    if (row == nullptr) {
        clearClipSelection();
        hasMarqueeRange = false;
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

    // 2. Expanded Take Lane -> Interactive Quick Swipe Comping
    if (row->kind == RowKind::takeLane) {
        dragMode = DragMode::quickSwipeComp;
        activeTrackId = row->trackId;
        activeTakeIndex = row->takeIndex;
        dragStartBeat = snapBeat(dragStartBeat, event.mods.isAltDown());
        dragCurrentBeat = dragStartBeat;
        repaint();
        return;
    }

    // 3. Timeline Automation Overlay editing (when Automation is visible)
    if (automationVisible) {
        if (auto* track = te::findTrackForID(*edit, row->trackId)) {
            if (auto* vol = getTrackVolumePlugin(*track); vol != nullptr && vol->volParam != nullptr) {
                auto& curve = vol->volParam->getCurve();
                const int hitPt = hitTestAutomationPoint(curve, laneRect, pos);

                if (event.mods.isPopupMenu() && hitPt >= 0) {
                    edit->getUndoManager().beginNewTransaction("Remove Automation Point");
                    curve.removePoint(hitPt, &edit->getUndoManager());
                    vol->volParam->curveHasChanged();
                    if (onEditChanged)
                        onEditChanged();
                    repaint();
                    return;
                }

                if (!event.mods.isCommandDown()) {
                    activeTrackId = row->trackId;
                    if (hitPt >= 0) {
                        edit->getUndoManager().beginNewTransaction("Move Automation Point");
                        activeAutomationPointIndex = hitPt;
                        activeAutomationValue = curve.getPointValue(hitPt);
                        dragMode = DragMode::automationPoint;
                        repaint();
                        return;
                    }

                    // Add new breakpoint on click in automation lane
                    const double b = snapBeat(dragStartBeat, event.mods.isAltDown());
                    const float normVal = yToNormalizedAutomation(static_cast<float>(pos.y), laneRect);
                    const auto editPos = (curve.timeBase == te::AutomationCurve::TimeBase::beats)
                                             ? te::EditPosition(te::BeatPosition::fromBeats(b))
                                             : te::EditPosition(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(b)));
                    edit->getUndoManager().beginNewTransaction("Add Automation Point");
                    activeAutomationPointIndex = curve.addPoint(editPos, normVal, 0.0f, &edit->getUndoManager());
                    activeAutomationValue = normVal;
                    vol->volParam->curveHasChanged();
                    dragMode = DragMode::automationPoint;
                    if (onEditChanged)
                        onEditChanged();
                    repaint();
                    return;
                }
            }
        }
    }

    // 4. Take folder composite disclosure toggle click
    if (row->kind == RowKind::audioTrack && controller != nullptr) {
        if (auto* at = te::findAudioTrackForID(*edit, row->trackId); at != nullptr && controller->getTakeCount(*at) > 0) {
            const auto takes = controller->getTakes(*at);
            double minBeat = std::numeric_limits<double>::max();
            double maxBeat = 0.0;
            for (const auto& tk : takes) {
                minBeat = std::min(minBeat, tk.startBeat);
                maxBeat = std::max(maxBeat, tk.startBeat + tk.lengthBeats);
            }
            const auto headerBox = juce::Rectangle<int>(px(beatToX(minBeat)),
                                                        laneRect.getY() + px(kSpace4),
                                                        std::max(px(kControlSm), px(beatToX(maxBeat) - beatToX(minBeat))),
                                                        px(kClipHeaderH));
            if (headerBox.contains(pos)) {
                controller->setTakeFolderExpanded(*at, !controller->isTakeFolderExpanded(*at));
                refreshFromEdit();
                return;
            }
        }
    }

    // 5. Ctrl+Click activates Secondary Tool (Marquee range or Scissors split)
    if (event.mods.isCommandDown()) {
        if (secondaryTool == SecondaryTool::scissors) {
            juce::Rectangle<int> clipRect;
            if (auto* clip = findClipAt(pos, *row, clipRect)) {
                const double splitB = snapBeat(dragStartBeat, event.mods.isAltDown());
                const auto splitTime = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(splitB));
                if (auto* ct = clip->getClipTrack()) {
                    const auto cPos = clip->getPosition();
                    if (splitTime > cPos.getStart() + te::TimeDuration::fromSeconds(0.001)
                        && splitTime < cPos.getEnd() - te::TimeDuration::fromSeconds(0.001)) {
                        edit->getUndoManager().beginNewTransaction("Scissors Split");
                        ct->splitClip(*clip, splitTime);
                        if (onEditChanged)
                            onEditChanged();
                        repaint();
                    }
                }
            }
            return;
        }

        // SecondaryTool::marquee
        hasMarqueeRange = true;
        marqueeTrackIndex = row->audioTrackIndex;
        const double b = snapBeat(dragStartBeat, event.mods.isAltDown());
        marqueeStartBeat = b;
        marqueeEndBeat = b;
        dragStartBeat = b;
        dragMode = DragMode::marqueeRange;
        repaint();
        return;
    }

    // 6. Primary Pointer Tool on Clip (Trim / Fade / Loop / Move / Select)
    hasMarqueeRange = false;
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
        const auto* audioClip = dynamic_cast<te::AudioClipBase*>(clip);
        const bool nearLeft = (pos.x - clipRect.getX()) <= px(kHandleZone);
        const bool nearRight = (clipRect.getRight() - pos.x) <= px(kHandleZone);
        const bool inHeader = (pos.y - clipRect.getY()) <= px(kClipHeaderH);
        const bool inTopHalf = (pos.y - clipRect.getY()) <= (clipRect.getHeight() / 2);

        InitialClipDragState init;
        init.clipId = clip->itemID;
        init.startBeat = clip->getStartBeat().inBeats();
        init.lengthBeats = clip->getLengthInBeats().inBeats();
        init.offsetSeconds = clip->getPosition().getOffset().inSeconds();
        init.audioTrackIndex = row->audioTrackIndex;
        if (audioClip != nullptr) {
            init.fadeInSeconds = audioClip->getFadeIn().inSeconds();
            init.fadeOutSeconds = audioClip->getFadeOut().inSeconds();
        }

        if (audioClip != nullptr && nearLeft && inTopHalf) {
            dragMode = DragMode::fadeIn;
            initialClipStates.push_back(init);
            edit->getUndoManager().beginNewTransaction("Adjust Fade In");
        } else if (nearRight && inHeader) {
            dragMode = DragMode::loopClip;
            initialClipStates.push_back(init);
            edit->getUndoManager().beginNewTransaction("Loop Clip");
        } else if (audioClip != nullptr && nearRight && inTopHalf) {
            dragMode = DragMode::fadeOut;
            initialClipStates.push_back(init);
            edit->getUndoManager().beginNewTransaction("Adjust Fade Out");
        } else if (nearLeft) {
            dragMode = DragMode::trimLeft;
            initialClipStates.push_back(init);
            edit->getUndoManager().beginNewTransaction("Trim Clip Start");
        } else if (nearRight) {
            dragMode = DragMode::trimRight;
            initialClipStates.push_back(init);
            edit->getUndoManager().beginNewTransaction("Trim Clip End");
        } else {
            dragMode = DragMode::moveClips;
            const auto audioTracks = te::getAudioTracks(*edit);
            for (auto* selClip : getSelectedClips()) {
                if (selClip == nullptr)
                    continue;
                InitialClipDragState st;
                st.clipId = selClip->itemID;
                st.startBeat = selClip->getStartBeat().inBeats();
                st.lengthBeats = selClip->getLengthInBeats().inBeats();
                st.offsetSeconds = selClip->getPosition().getOffset().inSeconds();
                if (auto* at = dynamic_cast<te::AudioTrack*>(selClip->getTrack()))
                    st.audioTrackIndex = audioTracks.indexOf(at);
                initialClipStates.push_back(st);
            }
            edit->getUndoManager().beginNewTransaction("Move Clips");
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

void ArrangeTimelineComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (edit == nullptr || dragMode == DragMode::none)
        return;

    const auto pos = event.getPosition();
    dragCurrentPos = pos;
    const bool ignoreSnap = event.mods.isAltDown();
    const double rawBeat = xToBeat(static_cast<float>(pos.x));
    const double snappedBeat = snapBeat(rawBeat, ignoreSnap);

    switch (dragMode) {
        case DragMode::scrubPlayhead: {
            edit->getTransport().setPosition(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(snappedBeat)));
            repaint();
            break;
        }
        case DragMode::cycleMove: {
            const double deltaB = snappedBeat - snapBeat(dragStartBeat, ignoreSnap);
            const auto initStartB = edit->tempoSequence.toBeats(initialLoopRange.getStart()).inBeats();
            const auto initEndB = edit->tempoSequence.toBeats(initialLoopRange.getEnd()).inBeats();
            const double lenB = std::max(kMinClipBeats, initEndB - initStartB);
            const double newStartB = std::max(0.0, initStartB + deltaB);
            edit->getTransport().setLoopRange({
                edit->tempoSequence.toTime(te::BeatPosition::fromBeats(newStartB)),
                edit->tempoSequence.toTime(te::BeatPosition::fromBeats(newStartB + lenB))
            });
            repaint();
            break;
        }
        case DragMode::cycleResizeLeft: {
            const double endB = edit->tempoSequence.toBeats(initialLoopRange.getEnd()).inBeats();
            const double newStartB = std::clamp(snappedBeat, 0.0, std::max(0.0, endB - kMinClipBeats));
            edit->getTransport().setLoopRange({
                edit->tempoSequence.toTime(te::BeatPosition::fromBeats(newStartB)),
                initialLoopRange.getEnd()
            });
            repaint();
            break;
        }
        case DragMode::cycleResizeRight: {
            const double startB = edit->tempoSequence.toBeats(initialLoopRange.getStart()).inBeats();
            const double newEndB = std::max(startB + kMinClipBeats, snappedBeat);
            edit->getTransport().setLoopRange({
                initialLoopRange.getStart(),
                edit->tempoSequence.toTime(te::BeatPosition::fromBeats(newEndB))
            });
            repaint();
            break;
        }
        case DragMode::moveClips: {
            const double deltaB = snapBeat(rawBeat - dragStartBeat, ignoreSnap);
            const auto* hoverRow = findRowAtTimelineY(pos.y);
            const int hoverAudioIdx = (hoverRow != nullptr && hoverRow->kind == RowKind::audioTrack)
                                          ? hoverRow->audioTrackIndex
                                          : -1;
            const auto audioTracks = te::getAudioTracks(*edit);

            int trackDelta = 0;
            if (hoverAudioIdx >= 0 && !initialClipStates.empty() && initialClipStates.front().audioTrackIndex >= 0)
                trackDelta = hoverAudioIdx - initialClipStates.front().audioTrackIndex;

            for (const auto& st : initialClipStates) {
                auto* clip = te::findClipForID(*edit, st.clipId);
                if (clip == nullptr)
                    continue;
                const double targetStartB = std::max(0.0, st.startBeat + deltaB);
                clip->setStart(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(targetStartB)), false, true);

                if (trackDelta != 0 && st.audioTrackIndex >= 0 && !audioTracks.isEmpty()) {
                    const int dstIdx = std::clamp(st.audioTrackIndex + trackDelta, 0, audioTracks.size() - 1);
                    if (auto* dstTrack = audioTracks.getUnchecked(dstIdx)) {
                        if (clip->getTrack() != dstTrack)
                            clip->moveTo(*dstTrack);
                    }
                }
            }
            repaint();
            break;
        }
        case DragMode::trimLeft: {
            if (initialClipStates.empty())
                break;
            const auto& st = initialClipStates.front();
            if (auto* clip = te::findClipForID(*edit, st.clipId)) {
                const double endB = st.startBeat + st.lengthBeats;
                const double newStartB = std::clamp(snappedBeat, 0.0, std::max(0.0, endB - kMinClipBeats));
                const auto newStartT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(newStartB));
                const auto origStartT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(st.startBeat));
                const auto origEndT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(endB));
                const auto deltaSec = (newStartT - origStartT).inSeconds();
                const auto newOffset = te::TimeDuration::fromSeconds(std::max(0.0, st.offsetSeconds + deltaSec));
                clip->setPosition(te::ClipPosition{ { newStartT, origEndT }, newOffset });
            }
            repaint();
            break;
        }
        case DragMode::trimRight: {
            if (initialClipStates.empty())
                break;
            const auto& st = initialClipStates.front();
            if (auto* clip = te::findClipForID(*edit, st.clipId)) {
                const double newEndB = std::max(st.startBeat + kMinClipBeats, snappedBeat);
                const auto newEndT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(newEndB));
                clip->setEnd(newEndT, true);
            }
            repaint();
            break;
        }
        case DragMode::fadeIn: {
            if (initialClipStates.empty() || controller == nullptr)
                break;
            const auto& st = initialClipStates.front();
            if (auto* audioClip = dynamic_cast<te::AudioClipBase*>(te::findClipForID(*edit, st.clipId))) {
                const auto startT = audioClip->getPosition().getStart();
                const auto cursorT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(rawBeat));
                const double newFadeIn = std::max(0.0, (cursorT - startT).inSeconds());
                controller->setClipFades(*audioClip, newFadeIn, st.fadeOutSeconds);
            }
            repaint();
            break;
        }
        case DragMode::fadeOut: {
            if (initialClipStates.empty() || controller == nullptr)
                break;
            const auto& st = initialClipStates.front();
            if (auto* audioClip = dynamic_cast<te::AudioClipBase*>(te::findClipForID(*edit, st.clipId))) {
                const auto endT = audioClip->getPosition().getEnd();
                const auto cursorT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(rawBeat));
                const double newFadeOut = std::max(0.0, (endT - cursorT).inSeconds());
                controller->setClipFades(*audioClip, st.fadeInSeconds, newFadeOut);
            }
            repaint();
            break;
        }
        case DragMode::loopClip: {
            if (initialClipStates.empty() || controller == nullptr)
                break;
            const auto& st = initialClipStates.front();
            if (auto* clip = te::findClipForID(*edit, st.clipId)) {
                const double newEndB = std::max(st.startBeat + kMinClipBeats, snappedBeat);
                const auto startT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(st.startBeat));
                const auto endT = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(newEndB));
                const bool shouldLoop = (newEndB > st.startBeat + st.lengthBeats + kBeatEpsilon);
                controller->setClipLooping(*clip, shouldLoop, endT - startT);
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
                if (row.kind != RowKind::audioTrack)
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
            repaint();
            break;
        }
        case DragMode::quickSwipeComp: {
            dragCurrentBeat = snappedBeat;
            repaint();
            break;
        }
        case DragMode::automationPoint: {
            auto* track = te::findTrackForID(*edit, activeTrackId);
            if (track == nullptr)
                break;
            auto* vol = getTrackVolumePlugin(*track);
            if (vol == nullptr || vol->volParam == nullptr)
                break;
            const int scrollY = px(static_cast<float>(verticalScrollPx));
            for (const auto& row : displayRows) {
                if (row.trackId == activeTrackId && row.kind != RowKind::takeLane) {
                    const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                                               timelineBounds.getY() + row.yTop - scrollY,
                                                               timelineBounds.getWidth(),
                                                               row.height);
                    const float normVal = yToNormalizedAutomation(static_cast<float>(pos.y), laneRect);
                    auto& curve = vol->volParam->getCurve();
                    const auto editPos = (curve.timeBase == te::AutomationCurve::TimeBase::beats)
                                             ? te::EditPosition(te::BeatPosition::fromBeats(snappedBeat))
                                             : te::EditPosition(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(snappedBeat)));
                    activeAutomationPointIndex = curve.movePoint(
                        activeAutomationPointIndex,
                        editPos,
                        normVal,
                        juce::Range<float>(0.0f, 1.0f),
                        false,
                        &edit->getUndoManager());
                    activeAutomationValue = normVal;
                    vol->volParam->curveHasChanged();
                    break;
                }
            }
            repaint();
            break;
        }
        case DragMode::none:
            break;
    }
}

void ArrangeTimelineComponent::mouseUp(const juce::MouseEvent&)
{
    if (edit == nullptr) {
        dragMode = DragMode::none;
        return;
    }

    const DragMode finishedMode = dragMode;
    dragMode = DragMode::none;

    if (finishedMode == DragMode::quickSwipeComp && controller != nullptr) {
        if (auto* audioTrack = te::findAudioTrackForID(*edit, activeTrackId)) {
            double swStart = std::min(dragStartBeat, dragCurrentBeat);
            double swEnd = std::max(dragStartBeat, dragCurrentBeat);
            if (swEnd - swStart <= kBeatEpsilon) {
                // Single click on a take lane assigns one snap beat (or 1 beat) to that take
                const double slice = (snapDivisionBeats > kBeatEpsilon) ? snapDivisionBeats : 1.0;
                swEnd = swStart + slice;
            }
            controller->applyQuickSwipeComp(*audioTrack, activeTakeIndex, swStart, swEnd);
            if (onEditChanged)
                onEditChanged();
            headerHost.repaint();
        }
    } else if (finishedMode == DragMode::moveClips
               || finishedMode == DragMode::trimLeft
               || finishedMode == DragMode::trimRight
               || finishedMode == DragMode::fadeIn
               || finishedMode == DragMode::fadeOut
               || finishedMode == DragMode::loopClip
               || finishedMode == DragMode::automationPoint) {
        if (onEditChanged)
            onEditChanged();
    }

    activeAutomationPointIndex = -1;
    initialClipStates.clear();
    updateScrollBars();
    repaint();
}

void ArrangeTimelineComponent::mouseDoubleClick(const juce::MouseEvent& event)
{
    if (edit == nullptr || !timelineBounds.contains(event.getPosition()))
        return;

    const auto pos = event.getPosition();
    const auto* row = findRowAtTimelineY(pos.y);
    if (row == nullptr)
        return;

    // Double-click automation node removes it cleanly
    if (automationVisible) {
        if (auto* track = te::findTrackForID(*edit, row->trackId)) {
            if (auto* vol = getTrackVolumePlugin(*track); vol != nullptr && vol->volParam != nullptr) {
                const int scrollY = px(static_cast<float>(verticalScrollPx));
                const auto laneRect = juce::Rectangle<int>(timelineBounds.getX(),
                                                           timelineBounds.getY() + row->yTop - scrollY,
                                                           timelineBounds.getWidth(),
                                                           row->height);
                auto& curve = vol->volParam->getCurve();
                const int hitPt = hitTestAutomationPoint(curve, laneRect, pos);
                if (hitPt >= 0) {
                    edit->getUndoManager().beginNewTransaction("Remove Automation Point");
                    curve.removePoint(hitPt, &edit->getUndoManager());
                    vol->volParam->curveHasChanged();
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
        if (onClipDoubleClicked)
            onClipDoubleClicked(clip);
        repaint();
    }
}

void ArrangeTimelineComponent::mouseMove(const juce::MouseEvent& event)
{
    if (edit == nullptr)
        return;

    const auto pos = event.getPosition();
    if (!timelineBounds.contains(pos)) {
        setMouseCursor(juce::MouseCursor::NormalCursor);
        return;
    }

    if (event.mods.isCommandDown()) {
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
        return;
    }

    const auto* row = findRowAtTimelineY(pos.y);
    if (row == nullptr) {
        setMouseCursor(juce::MouseCursor::NormalCursor);
        return;
    }

    if (row->kind == RowKind::takeLane) {
        setMouseCursor(juce::MouseCursor::IBeamCursor);
        return;
    }

    juce::Rectangle<int> clipRect;
    if (findClipAt(pos, *row, clipRect) != nullptr) {
        const bool nearLeft = (pos.x - clipRect.getX()) <= px(kHandleZone);
        const bool nearRight = (clipRect.getRight() - pos.x) <= px(kHandleZone);
        if (nearLeft || nearRight) {
            setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
            return;
        }
    }

    setMouseCursor(juce::MouseCursor::NormalCursor);
}

void ArrangeTimelineComponent::mouseWheelMove(const juce::MouseEvent& event,
                                              const juce::MouseWheelDetails& wheel)
{
    const float delta = (std::abs(wheel.deltaY) >= std::abs(wheel.deltaX)) ? wheel.deltaY : wheel.deltaX;

    // Alt+Scroll -> Horizontal zoom anchored at mouse cursor
    if (event.mods.isAltDown()) {
        const double anchorBeat = xToBeat(static_cast<float>(event.getPosition().x));
        const double factor = std::pow(1.22, static_cast<double>(delta * 3.0f));
        pixelsPerBeat = std::clamp(pixelsPerBeat * factor,
                                   static_cast<double>(kMinPxPerBeat),
                                   static_cast<double>(kMaxPxPerBeat));
        const double relPx = static_cast<double>(event.getPosition().x - timelineBounds.getX());
        scrollBeats = std::max(0.0, anchorBeat - relPx / std::max(1.0, pixelsPerBeat));
        updateScrollBars();
        repaint();
        return;
    }

    // Ctrl+Scroll -> Vertical track height zoom
    if (event.mods.isCommandDown()) {
        const int step = px(kSpace8) * (delta >= 0.0f ? 1 : -1);
        trackRowHeight = std::clamp(trackRowHeight + step, px(kMinTrackH), px(kMaxTrackH));
        rebuildRows();
        layoutHeaderWidgets();
        updateScrollBars();
        headerHost.repaint();
        repaint();
        return;
    }

    // Shift+Scroll or horizontal touchpad gesture -> Horizontal pan
    if (event.mods.isShiftDown() || std::abs(wheel.deltaX) > std::abs(wheel.deltaY)) {
        const double panDelta = static_cast<double>(event.mods.isShiftDown() ? -wheel.deltaY : -wheel.deltaX) * 8.0;
        scrollBeats = std::max(0.0, scrollBeats + panDelta);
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

    bool needsRepaint = false;
    bool needsHeaderRepaint = false;

    for (float& peak : trackPeaks) {
        if (peak > kMinVisiblePeak) {
            peak *= kPeakDecayFactor;
            if (peak <= kMinVisiblePeak)
                peak = 0.0f;
            needsHeaderRepaint = true;
        }
    }

    const bool recordingNow = edit->getTransport().isRecording();
    if (recordingNow && !wasRecording) {
        recordStartBeat = edit->tempoSequence.toBeats(edit->getTransport().getTimeWhenStarted()).inBeats();
        needsRepaint = true;
    } else if (!recordingNow && wasRecording) {
        refreshFromEdit();
        if (onEditChanged)
            onEditChanged();
        needsRepaint = true;
    }
    wasRecording = recordingNow;

    if (edit->getTransport().isPlaying() || recordingNow)
        needsRepaint = true;

    syncHeaderControlStates();

    if (needsHeaderRepaint)
        headerHost.repaint();
    if (needsRepaint)
        repaint();
}

} // namespace kantus
