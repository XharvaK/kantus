#include "ui/views/MixerViewComponent.h"

#include "engine/AudioSession.h"
#include "engine/PerfUiCounters.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/TrackStacks.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>

namespace kantus {

namespace {

int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
}

int getMixerStripWidth() noexcept
{
    return px(norma::core::space::s48 * 2.0f + norma::core::space::s32);
}

juce::String withShortcutHint(const juce::String& text, const juce::String& hint)
{
    return hint.isEmpty() ? text : text + " (" + hint + ")";
}

bool hasWaveInputAssigned(te::Edit& edit, const te::AudioTrack& track)
{
    for (auto* instance : edit.getAllInputDevices()) {
        if (instance != nullptr
            && instance->getInputDevice().getDeviceType() == te::InputDevice::waveDevice
            && te::isOnTargetTrack(*instance, track, 0)) {
            return true;
        }
    }
    return false;
}

} // namespace

//==============================================================================
// StripRackComponent (scrollable container inside juce::Viewport)
//==============================================================================

class MixerViewComponent::StripRackComponent final : public juce::Component {
public:
    explicit StripRackComponent(NormaLookAndFeel& lookAndFeel)
        : laf(lookAndFeel)
    {
    }

    void setEmptyMessage(const juce::String& message)
    {
        if (emptyMessage != message) {
            emptyMessage = message;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        g.fillAll(NormaLookAndFeel::colour(t.surface_base));

        if (getNumChildComponents() == 0 && emptyMessage.isNotEmpty()) {
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::body));
            g.drawFittedText(emptyMessage,
                             getLocalBounds().reduced(px(norma::core::space::s16)),
                             juce::Justification::centred,
                             2);
        }
    }

private:
    NormaLookAndFeel& laf;
    juce::String emptyMessage;
};

//==============================================================================
// MixerViewComponent
//==============================================================================

MixerViewComponent::MixerViewComponent(te::Edit& editRef,
                                       PluginHostManager& host,
                                       ProjectController& controller,
                                       NormaLookAndFeel& lookAndFeel)
    : edit(&editRef),
      pluginHost(host),
      projectController(controller),
      laf(lookAndFeel)
{
    setLookAndFeel(&laf);

    // Unified bottom-dock tab controls (hidden until setDockedTabBar(true, ...))
    dockMixerTabBtn.setClickingTogglesState(false);
    dockMixerTabBtn.setToggleState(true, juce::dontSendNotification);
    dockMixerTabBtn.setWantsKeyboardFocus(true);
    dockMixerTabBtn.setConnectedEdges(juce::Button::ConnectedOnRight);
    addChildComponent(dockMixerTabBtn);

    dockPianoRollTabBtn.setClickingTogglesState(false);
    dockPianoRollTabBtn.setToggleState(false, juce::dontSendNotification);
    dockPianoRollTabBtn.setWantsKeyboardFocus(true);
    dockPianoRollTabBtn.setConnectedEdges(juce::Button::ConnectedOnLeft);
    dockPianoRollTabBtn.onClick = [this] {
        if (switchToPianoRollCallback)
            switchToPianoRollCallback();
    };
    addChildComponent(dockPianoRollTabBtn);

    auto setupFilterBtn = [this](juce::TextButton& btn, const juce::String& tip, TrackFilter filter) {
        btn.setClickingTogglesState(true);
        btn.setWantsKeyboardFocus(true);
        btn.setTooltip(tip);
        btn.onClick = [this, filter] { setActiveFilter(filter); };
        addAndMakeVisible(btn);
    };

    setupFilterBtn(filterAllBtn, "Show every track", TrackFilter::all);
    setupFilterBtn(filterAudioBtn, "Show only audio tracks", TrackFilter::audio);
    setupFilterBtn(filterMidiBtn, "Show only software instruments", TrackFilter::midi);
    setupFilterBtn(filterBusesBtn, "Show only buses", TrackFilter::buses);

    // The four filters are one segmented control: only the outer ends stay round.
    filterAllBtn.setConnectedEdges(juce::Button::ConnectedOnRight);
    filterAudioBtn.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    filterMidiBtn.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    filterBusesBtn.setConnectedEdges(juce::Button::ConnectedOnLeft);

    addAuxBusBtn.setWantsKeyboardFocus(true);
    addAuxBusBtn.setTooltip("Add a bus, so several tracks can share an effect.");
    addAuxBusBtn.onClick = [this] { showNewBusMenu(); };
    addAndMakeVisible(addAuxBusBtn);

    popOutBtn.setWantsKeyboardFocus(true);
    refreshShortcutTooltips();
    popOutBtn.onClick = [this] {
        if (popOutCallback)
            popOutCallback();
    };
    addAndMakeVisible(popOutBtn);

    stripRack = std::make_unique<StripRackComponent>(laf);
    stripsViewport.setViewedComponent(stripRack.get(), false);
    stripsViewport.setScrollBarsShown(false, true);
    stripsViewport.setScrollBarThickness(px(norma::core::space::s8));
    stripsViewport.setWantsKeyboardFocus(true);
    addAndMakeVisible(stripsViewport);

    masterStrip = std::make_unique<ChannelStripComponent>(*edit, pluginHost, projectController, laf, true);
    masterStrip->onNotice = [this](const juce::String& message) {
        if (onNotice)
            onNotice(message);
    };
    masterStrip->onOpenMaster = [this] {
        if (onOpenMaster)
            onOpenMaster();
    };
    masterStrip->onOpenPluginEditor = [this](te::Plugin& plugin) {
        if (openPluginEditorCallback)
            openPluginEditorCallback(plugin);
    };
    masterStrip->onTrackValueChanged = [this] {
        if (mixerStateChangedCallback)
            mixerStateChangedCallback(false);
    };
    masterStrip->onTrackListChanged = [this] {
        if (masterStrip != nullptr)
            masterStrip->refreshFromTrack();
        if (mixerStateChangedCallback)
            mixerStateChangedCallback(true);
    };
    addAndMakeVisible(*masterStrip);

    updateDockTabStyles();
    updateFilterButtonStates();
    refreshTracks();
}

MixerViewComponent::~MixerViewComponent()
{
    stripsViewport.setViewedComponent(nullptr, false);
    trackStrips.clear();
    stripRack.reset();
    masterStrip.reset();
    setLookAndFeel(nullptr);
}

void MixerViewComponent::setEdit(te::Edit& newEdit)
{
    edit = &newEdit;
    selectedTrackIndex = 0;

    // Every strip must follow the new Edit before the rebuild: a reused strip otherwise
    // keeps reading the Edit that is about to be destroyed on a project load (plan 22
    // item 2H-B01).
    for (auto& strip : trackStrips) {
        if (strip != nullptr)
            strip->setEdit(newEdit);
    }
    if (masterStrip != nullptr)
        masterStrip->setEdit(newEdit);

    // The cached track ids belong to the previous Edit and are resolved again when the
    // rebuild runs.
    cachedFirstAudioTrackId = {};
    cachedAudioTrackCount = 0;
    cachedWaveInputTrackIds.clear();
    tracksDirty = true;
    refreshTracks();
}

void MixerViewComponent::setDockedTabBar(bool docked, std::function<void()> onSwitchToPianoRoll)
{
    dockedTabBarVisible = docked;
    switchToPianoRollCallback = std::move(onSwitchToPianoRoll);
    dockMixerTabBtn.setVisible(dockedTabBarVisible);
    dockPianoRollTabBtn.setVisible(dockedTabBarVisible);
    updateDockTabStyles();
    resized();
    repaint();
}

void MixerViewComponent::setEmbeddedLeftInset(int leftInsetPx)
{
    const int clamped = std::max(0, leftInsetPx);
    if (embeddedLeftInset == clamped)
        return;
    embeddedLeftInset = clamped;
    resized();
    repaint();
}

void MixerViewComponent::setPopOutCallback(std::function<void()> callback)
{
    popOutCallback = std::move(callback);
}

void MixerViewComponent::setOpenPluginEditorCallback(std::function<void(te::Plugin&)> callback)
{
    openPluginEditorCallback = std::move(callback);
}

void MixerViewComponent::setTrackSelectedCallback(std::function<void(int)> callback)
{
    trackSelectedCallback = std::move(callback);
}

void MixerViewComponent::setMixerStateChangedCallback(std::function<void(bool structural)> callback)
{
    mixerStateChangedCallback = std::move(callback);
}

void MixerViewComponent::setSelectedTrackIndex(int trackIndex)
{
    selectedTrackIndex = trackIndex;
    if (edit == nullptr)
        return;

    const auto allTracks = te::getAudioTracks(*edit);
    te::AudioTrack* selectedTrack = (selectedTrackIndex >= 0 && selectedTrackIndex < allTracks.size())
                                        ? allTracks.getUnchecked(selectedTrackIndex)
                                        : nullptr;

    for (auto& strip : trackStrips) {
        if (strip != nullptr)
            strip->setSelected(selectedTrack != nullptr && strip->getTrack() == selectedTrack);
    }
}

void MixerViewComponent::syncControlValuesFromEdit()
{
    // While the deferred rebuild is pending the strips still point at the previous Edit,
    // so reading them here would touch a destroyed document (plan 22 item 2H-B01).
    if (tracksDirty)
        return;

    for (auto& strip : trackStrips) {
        if (strip != nullptr)
            strip->refreshFromTrack();
    }
    if (masterStrip != nullptr)
        masterStrip->refreshFromTrack();
}

void MixerViewComponent::setActiveFilter(TrackFilter filter)
{
    activeFilter = filter;
    updateFilterButtonStates();
    refreshTracks();
}

void MixerViewComponent::lookAndFeelChanged()
{
    updateDockTabStyles();
    updateFilterButtonStates();
    repaint();
}

void MixerViewComponent::updateDockTabStyles()
{
    const auto& t = laf.theme();

    dockMixerTabBtn.setToggleState(true, juce::dontSendNotification);
    dockMixerTabBtn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
    dockMixerTabBtn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));
    dockMixerTabBtn.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));

    dockPianoRollTabBtn.setToggleState(false, juce::dontSendNotification);
    dockPianoRollTabBtn.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
    dockPianoRollTabBtn.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
}

void MixerViewComponent::updateFilterButtonStates()
{
    const auto& t = laf.theme();

    auto styleFilter = [&](juce::TextButton& btn, bool active) {
        // One segmented control: no accent fill, the selected segment steps up to the
        // raised surface and the others sit on the sunken one.
        btn.setToggleState(active, juce::dontSendNotification);
        btn.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_sunken));
        btn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.surface_raised));
        btn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.text_primary));
        btn.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
    };

    styleFilter(filterAllBtn, activeFilter == TrackFilter::all);
    styleFilter(filterAudioBtn, activeFilter == TrackFilter::audio);
    styleFilter(filterMidiBtn, activeFilter == TrackFilter::midi);
    styleFilter(filterBusesBtn, activeFilter == TrackFilter::buses);
}

bool MixerViewComponent::matchesFilter(const te::Track& track) const
{
    if (const auto* audio = dynamic_cast<const te::AudioTrack*>(&track)) {
        const auto kind = ChannelStripComponent::classifyTrack(*audio);

        switch (activeFilter) {
            case TrackFilter::all:    return true;
            case TrackFilter::audio:  return kind == ChannelStripComponent::TrackKind::audio;
            case TrackFilter::midi:   return kind == ChannelStripComponent::TrackKind::midi;
            case TrackFilter::buses:  return kind == ChannelStripComponent::TrackKind::bus;
        }

        return true;
    }

    if (TrackStacks::isStackFolder(&track)) {
        if (activeFilter == TrackFilter::all)
            return true;

        const auto kind = TrackStacks::kindOf(&track);

        if (activeFilter == TrackFilter::midi)
            return kind == TrackStacks::Kind::midiSumming;

        return activeFilter == TrackFilter::audio;
    }

    return false;
}

int MixerViewComponent::findAudioTrackIndex(const te::AudioTrack* track) const
{
    if (edit == nullptr || track == nullptr)
        return -1;

    const auto tracks = te::getAudioTracks(*edit);
    for (int i = 0; i < tracks.size(); ++i) {
        if (tracks.getUnchecked(i) == track)
            return i;
    }
    return -1;
}

void MixerViewComponent::showNewBusMenu()
{
    if (edit == nullptr)
        return;

    juce::PopupMenu menu;
    ChannelStripComponent::addNewBusItems(menu, *edit, 1, true);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(addAuxBusBtn),
                       [safeThis = juce::Component::SafePointer<MixerViewComponent>(this)](int result) {
                           if (safeThis != nullptr && result > 0)
                               safeThis->addAuxBusTrack(result - 1);
                       });
}

void MixerViewComponent::addAuxBusTrack(int effect)
{
    if (edit == nullptr)
        return;

    te::AudioTrack* newBus = nullptr;
    {
        undo::beginBatchTransaction(*edit, "New Bus");
        undo::BatchScope batch;
        newBus = ChannelStripComponent::addBus(*edit, projectController, effect);
    }
    if (newBus == nullptr)
        return;

    const int idx = findAudioTrackIndex(newBus);
    if (idx >= 0) {
        selectedTrackIndex = idx;
        if (trackSelectedCallback)
            trackSelectedCallback(idx);
    }

    refreshTracks();
    if (mixerStateChangedCallback)
        mixerStateChangedCallback(true);
}

void MixerViewComponent::setShortcutTextProvider(std::function<juce::String(const juce::String&)> provider)
{
    shortcutTextProvider = std::move(provider);
    refreshShortcutTooltips();
}

juce::String MixerViewComponent::shortcutHint(const juce::String& commandId) const
{
    return shortcutTextProvider ? shortcutTextProvider(commandId) : juce::String();
}

void MixerViewComponent::setInOwnWindow(bool inOwnWindow)
{
    isInOwnWindow = inOwnWindow;
    popOutBtn.setButtonText(inOwnWindow ? "Put back" : "Own window");
    refreshShortcutTooltips();
    resized();
}

void MixerViewComponent::refreshShortcutTooltips()
{
    dockMixerTabBtn.setTooltip(withShortcutHint("Mixer", shortcutHint("kantus.view.toggleMixer")));
    dockPianoRollTabBtn.setTooltip(withShortcutHint("Piano Roll", shortcutHint("kantus.view.togglePianoRoll")));
    popOutBtn.setTooltip(withShortcutHint(isInOwnWindow ? "Put the mixer back into the main window" : "The mixer in a window of its own", shortcutHint("kantus.window.mixerPopOut")));
}

juce::StringArray MixerViewComponent::getVisibleStringsForTests()
{
    juce::StringArray out;
    for (auto* button : { &dockMixerTabBtn, &dockPianoRollTabBtn, &filterAllBtn, &filterAudioBtn,
                                &filterMidiBtn, &filterBusesBtn, &addAuxBusBtn, &popOutBtn }) {
        out.add(button->getButtonText());
        out.add(button->getTooltip());
    }
    return out;
}

juce::StringArray MixerViewComponent::getStripStatesForTest() const
{
    juce::StringArray states;

    for (const auto& strip : trackStrips) {
        if (strip == nullptr)
            continue;

        auto* track = strip->getRepresentedTrack();
        juce::String state;
        state << (track != nullptr ? track->itemID.getRawID() : 0)
              << "|" << (track != nullptr ? track->getName() : juce::String())
              << "|" << (strip->isSelected() ? 1 : 0);
        states.add(state);
    }

    return states;
}

bool MixerViewComponent::metersVisible() const noexcept
{
    if (meterVisibleOverride >= 0)
        return meterVisibleOverride != 0;

    // isShowing() also covers a visible mixer behind a hidden pane, which has no pixels
    // to update (plan 22 item 2H-B01).
    return isShowing();
}

const te::Edit* MixerViewComponent::getStripEditForTest(int index) const
{
    if (index < 0 || index >= static_cast<int>(trackStrips.size()) || trackStrips[static_cast<std::size_t>(index)] == nullptr)
        return nullptr;

    return trackStrips[static_cast<std::size_t>(index)]->getEditForTest();
}

void MixerViewComponent::visibilityChanged()
{
    // A hidden mixer records its dirty state and refreshes once when shown again
    // (plan 22 item E-08).
    if (isVisible() && tracksDirty)
        refreshTracks();
}

void MixerViewComponent::refreshTracks()
{
    if (edit == nullptr || stripRack == nullptr)
        return;

    auto& perf = perf_ui::mixerCounters();
    if (perf.enabled)
        ++perf.refreshTracksCalls;

    if (!isVisible()) {
        tracksDirty = true;
        return;
    }

    const bool auxBusesFull = ChannelStripComponent::countAuxBusesInUse(*edit) >= ChannelStripComponent::kMaxAuxBusCount;
    addAuxBusBtn.setEnabled(! auxBusesFull);
    addAuxBusBtn.setTooltip(auxBusesFull
                                ? "All " + juce::String(ChannelStripComponent::kMaxAuxBusCount) + " buses are in use."
                                : "Add a bus, so several tracks can share an effect.");

    const auto savedScrollPos = stripsViewport.getViewPosition();

    // Reuse the strip a track already has; create only for a new track and remove only for
    // a track that went away (plan 22 item E-08). The key can repeat when several strips
    // have lost their track, so this is a multimap; a plain map silently dropped all but
    // the last such strip (plan 22 item 2H-B01).
    std::unordered_multimap<std::uint64_t, std::unique_ptr<ChannelStripComponent>> reusable;
    for (auto& existing : trackStrips) {
        if (existing == nullptr)
            continue;
        auto* represented = existing->getRepresentedTrack();
        const auto key = represented != nullptr ? represented->itemID.getRawID() : 0;
        reusable.emplace(key, std::move(existing));
    }
    trackStrips.clear();

    const auto allTracks = te::getAudioTracks(*edit);
    const auto mixableTracks = TrackStacks::getMixableTracks(*edit);
    lastTrackCount = static_cast<int>(mixableTracks.size());

    // The meter tick reads the first audio track; refreshTracks is the one place that
    // resolves it (plan 22 item E-07).
    cachedFirstAudioTrackId = allTracks.isEmpty() ? te::EditItemID{}
                                                    : allTracks.getUnchecked(0)->itemID;
    cachedAudioTrackCount = allTracks.size();

    // The live-input probe walks the track's inputs and its plugins, so it is resolved
    // once per rebuild instead of once per meter tick (plan 22 item 2H-B01).
    cachedWaveInputTrackIds.clear();
    for (auto* track : allTracks) {
        if (track != nullptr && hasWaveInputAssigned(*edit, *track))
            cachedWaveInputTrackIds.insert(track->itemID.getRawID());
    }

    if (selectedTrackIndex >= allTracks.size())
        selectedTrackIndex = std::max(0, allTracks.size() - 1);

    te::AudioTrack* selectedTrack = (selectedTrackIndex >= 0 && selectedTrackIndex < allTracks.size())
                                        ? allTracks.getUnchecked(selectedTrackIndex)
                                        : nullptr;

    for (auto* entry : mixableTracks) {
        if (entry == nullptr)
            continue;

        // Internal sidechain key buses carry the key signal and are not user mixer strips
        // (plan 22 item 2H-M02).
        if (auto* audio = dynamic_cast<te::AudioTrack*>(entry))
            if (PluginHostManager::isSidechainKeyBus(*audio))
                continue;

        if (! matchesFilter(*entry))
            continue;

        std::unique_ptr<ChannelStripComponent> strip;

        if (const auto it = reusable.find(entry->itemID.getRawID()); it != reusable.end()) {
            strip = std::move(it->second);
            reusable.erase(it);
        }

        if (strip == nullptr) {
            strip = std::make_unique<ChannelStripComponent>(*edit, pluginHost, projectController, laf, false);
            if (perf.enabled)
                ++perf.stripCreates;
        }

        if (auto* folder = dynamic_cast<te::FolderTrack*>(entry)) {
            strip->setFolderTrack(folder);
            strip->setSelected(false);
            strip->onSelectTrack = nullptr;
        } else {
            auto* audio = dynamic_cast<te::AudioTrack*>(entry);
            strip->setTrack(audio);
            strip->setSelected(selectedTrack != nullptr && audio == selectedTrack);

            strip->onSelectTrack = [this](te::AudioTrack* clickedTrack) {
                const int idx = findAudioTrackIndex(clickedTrack);
                if (idx >= 0) {
                    setSelectedTrackIndex(idx);
                    if (trackSelectedCallback)
                        trackSelectedCallback(idx);
                }
            };
        }

        strip->onNotice = [this](const juce::String& message) {
            if (onNotice)
                onNotice(message);
        };

        strip->onOpenPluginEditor = [this](te::Plugin& plugin) {
            if (openPluginEditorCallback)
                openPluginEditorCallback(plugin);
        };

        // Lightweight value change: keep existing strips alive during fader/pan/mute/solo drags
        strip->onTrackValueChanged = [this] {
            if (mixerStateChangedCallback)
                mixerStateChangedCallback(false);
        };

        // Structural change: rebuild asynchronously if the strip list changed, else refresh in-place
        strip->onTrackListChanged = [this] {
            if (edit == nullptr)
                return;
            const int currentCount = static_cast<int>(TrackStacks::getMixableTracks(*edit).size());
            if (currentCount != lastTrackCount) {
                juce::Component::SafePointer<MixerViewComponent> safeThis(this);
                juce::MessageManager::callAsync([safeThis] {
                    if (safeThis != nullptr)
                        safeThis->refreshTracks();
                });
            } else {
                syncControlValuesFromEdit();
            }
            if (mixerStateChangedCallback)
                mixerStateChangedCallback(true);
        };

        stripRack->addAndMakeVisible(*strip);
        trackStrips.push_back(std::move(strip));
    }

    for (auto& entry : reusable) {
        if (entry.second != nullptr) {
            stripRack->removeChildComponent(entry.second.get());
            if (perf.enabled)
                ++perf.stripRemovals;
        }
    }

    switch (activeFilter) {
        case TrackFilter::buses:
            stripRack->setEmptyMessage("No buses yet. + Bus adds one.");
            break;
        case TrackFilter::midi:
            stripRack->setEmptyMessage("No software instruments yet");
            break;
        case TrackFilter::audio:
            stripRack->setEmptyMessage("No audio tracks yet");
            break;
        case TrackFilter::all:
            stripRack->setEmptyMessage("No tracks yet");
            break;
    }

    if (masterStrip != nullptr)
        masterStrip->refreshFromTrack();

    tracksDirty = false;

    layoutStripRack();
    stripsViewport.setViewPosition(savedScrollPos);
    repaint();
}

void MixerViewComponent::updateMeters(float inputPeak, float masterPeakL, float masterPeakR)
{
    auto& perf = perf_ui::mixerCounters();
    if (perf.enabled)
        ++perf.meterTicks;

    // A hidden or popped-out mixer has no pixels to update (plan 22 item E-07).
    if (!metersVisible())
        return;

    if (masterStrip != nullptr) {
        masterStrip->setMeterLevels(masterPeakL, masterPeakR, 0.0f);
        if (perf.enabled)
            ++perf.meterStripUpdates;
    }

    if (edit == nullptr)
        return;

    // The first audio track is resolved by refreshTracks; the meter tick never walks the
    // edit for the track list (plan 22 items E-07 and E-08).
    te::AudioTrack* firstAudioTrack = cachedFirstAudioTrackId.isValid()
                                          ? te::findAudioTrackForID(*edit, cachedFirstAudioTrackId)
                                          : nullptr;

    for (auto& strip : trackStrips) {
        if (strip == nullptr)
            continue;

        auto* track = strip->getTrack();

        if (track == nullptr) {
            // A stack master strip reads its folder's own level meter.
            if (strip->getFolderTrack() != nullptr) {
                strip->setMeterLevels(0.0f, 0.0f, 0.0f);
                if (perf.enabled)
                    ++perf.meterStripUpdates;
            }

            continue;
        }

        const bool isAudio = (ChannelStripComponent::classifyTrack(*track) == ChannelStripComponent::TrackKind::audio);
        const bool receivesLiveInput = isAudio
                                       && (cachedWaveInputTrackIds.count(track->itemID.getRawID()) > 0
                                           || track == firstAudioTrack);
        const float peak = receivesLiveInput ? inputPeak : 0.0f;
        strip->setMeterLevels(peak, peak, 0.0f);
        if (perf.enabled)
            ++perf.meterStripUpdates;
    }
}

void MixerViewComponent::updateMeters(float inputPeak, float masterPeak)
{
    updateMeters(inputPeak, masterPeak, masterPeak);
}

void MixerViewComponent::updateMeters(const AudioSession& session,
                                      const std::array<float, 32>& hwInPeaks,
                                      const std::array<bool, 32>& hwInClipped,
                                      float masterPeakL,
                                      float masterPeakR)
{
    auto& perf = perf_ui::mixerCounters();
    if (perf.enabled)
        ++perf.meterTicks;

    if (!metersVisible())
        return;

    if (masterStrip != nullptr) {
        masterStrip->setMeterLevels(masterPeakL, masterPeakR, 0.0f);
        if (perf.enabled)
            ++perf.meterStripUpdates;
    }

    if (edit == nullptr)
        return;

    for (auto& strip : trackStrips) {
        if (strip == nullptr)
            continue;

        auto* track = strip->getTrack();
        if (track == nullptr) {
            if (strip->getFolderTrack() != nullptr) {
                strip->setMeterLevels(0.0f, 0.0f, 0.0f);
                if (perf.enabled)
                    ++perf.meterStripUpdates;
            }
            continue;
        }

        // The strip probes the session only while its last reading was active or its meter
        // has not settled yet; a silent strip costs nothing per tick (P4 finding U4-06).
        if (strip->updateInputMeterFromSession(session, hwInPeaks, hwInClipped)) {
            if (perf.enabled)
                ++perf.meterStripUpdates;
        }
    }
}

ChannelStripComponent* MixerViewComponent::getStripForAudioTrackForTest(const te::AudioTrack* track) const noexcept
{
    if (track == nullptr)
        return nullptr;
    for (const auto& strip : trackStrips) {
        if (strip != nullptr && strip->getTrack() == track)
            return strip.get();
    }
    return nullptr;
}

void MixerViewComponent::layoutStripRack()
{
    if (stripRack == nullptr)
        return;

    const int gap6 = px(norma::core::space::s6);
    const int stripW = getMixerStripWidth();
    const int sbThickness = px(norma::core::space::s8);

    const int count = static_cast<int>(trackStrips.size());
    const int requiredW = (count > 0)
                              ? (count * stripW + std::max(0, count - 1) * gap6)
                              : stripsViewportBounds.getWidth();
    const bool needsHScroll = (requiredW > stripsViewportBounds.getWidth());

    const int rackH = std::max(px(norma::core::space::s48 * 3.0f),
                               stripsViewportBounds.getHeight() - (needsHScroll ? sbThickness : 0));
    const int rackW = std::max(stripsViewportBounds.getWidth(), requiredW);

    stripRack->setBounds(0, 0, rackW, rackH);

    int x = 0;
    for (auto& strip : trackStrips) {
        if (strip != nullptr) {
            strip->setBounds(x, 0, stripW, rackH);
            x += stripW + gap6;
        }
    }

    // Align pinned Stereo Out master strip pixel-for-pixel with scrollable track strips
    if (masterStrip != nullptr) {
        masterStrip->setBounds(masterStripBounds.withHeight(rackH));
    }
}

void MixerViewComponent::resized()
{
    const int gap4 = px(norma::core::space::s4);
    const int gap8 = px(norma::core::space::s8);
    const int gap12 = px(norma::core::space::s12);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int rowH = px(norma::core::size::row);
    const int dividerW = px(norma::core::border::width);

    auto area = getLocalBounds();

    // Single unified 34px Header bar when embedded in Bottom Dock (or 32px popped out)
    headerBounds = area.removeFromTop(embeddedLeftInset > 0
                                          ? px(norma::core::space::s32 + norma::core::space::s2)
                                          : rowH);
    auto bar = headerBounds.reduced(gap12, gap4);

    if (embeddedLeftInset > 0)
        bar.removeFromLeft(std::min(embeddedLeftInset, std::max(0, bar.getWidth() - gap12)));

    dockTabDividerBounds = {};
    if (dockedTabBarVisible) {
        const int mixerTabW = px(norma::core::space::s48 + norma::core::space::s8);
        const int prTabW = px(norma::core::space::s48 + norma::core::space::s32);
        dockMixerTabBtn.setBounds(bar.removeFromLeft(mixerTabW).withSizeKeepingCentre(mixerTabW, ctrlSm));
        dockPianoRollTabBtn.setBounds(bar.removeFromLeft(prTabW).withSizeKeepingCentre(prTabW, ctrlSm));
        bar.removeFromLeft(gap8);
        dockTabDividerBounds = bar.removeFromLeft(dividerW).reduced(0, px(norma::core::space::s2));
        bar.removeFromLeft(gap8);
    }

    // Right actions: [+ Bus] [Own window]
    // A narrow bar gives up the button for the separate window first: the Window menu has it too.
    const int allW = px(norma::core::space::s48);
    const int audioW = px(norma::core::space::s48 + norma::core::space::s8);
    const int midiW = px(norma::core::space::s48 + norma::core::space::s4);
    const int busesW = px(norma::core::space::s48 + norma::core::space::s16);
    const int filterGroupW = allW + audioW + midiW + busesW;
    const int popOutW = laf.fittedWidth(popOutBtn);
    const int auxW = laf.fittedWidth(addAuxBusBtn);
    const bool popOutFits = bar.getWidth() >= filterGroupW + popOutW + auxW + gap8 * 2;

    popOutBtn.setVisible(popOutFits);
    if (popOutFits) {
        popOutBtn.setBounds(bar.removeFromRight(popOutW).withSizeKeepingCentre(popOutW, ctrlSm));
        bar.removeFromRight(gap8);
    }

    addAuxBusBtn.setBounds(bar.removeFromRight(auxW).withSizeKeepingCentre(auxW, ctrlSm));
    bar.removeFromRight(gap8);

    // Filter buttons: [All | Audio | MIDI | Buses] centered in middle when docked, scaled cleanly when narrow
    const int availW = std::max(0, bar.getWidth());
    int aW = allW;
    int auW = audioW;
    int mW = midiW;
    int bW = busesW;
    if (availW < filterGroupW && filterGroupW > 0) {
        const float scale = static_cast<float>(availW) / static_cast<float>(filterGroupW);
        aW = juce::jmax(1, static_cast<int>(std::floor(static_cast<float>(allW) * scale)));
        auW = juce::jmax(1, static_cast<int>(std::floor(static_cast<float>(audioW) * scale)));
        mW = juce::jmax(1, static_cast<int>(std::floor(static_cast<float>(midiW) * scale)));
        bW = juce::jmax(1, availW - aW - auW - mW);
    }
    const int actualGroupW = aW + auW + mW + bW;

    auto filterArea = (dockedTabBarVisible && availW > actualGroupW)
                          ? bar.withSizeKeepingCentre(actualGroupW, ctrlSm)
                          : bar.withWidth(std::min(availW, actualGroupW));

    filterAllBtn.setBounds(filterArea.removeFromLeft(aW).withSizeKeepingCentre(aW, ctrlSm));
    filterAudioBtn.setBounds(filterArea.removeFromLeft(auW).withSizeKeepingCentre(auW, ctrlSm));
    filterMidiBtn.setBounds(filterArea.removeFromLeft(mW).withSizeKeepingCentre(mW, ctrlSm));
    filterBusesBtn.setBounds(filterArea.removeFromLeft(bW).withSizeKeepingCentre(bW, ctrlSm));

    // Main mixer body
    auto body = area.reduced(gap12, gap8);
    const int stripW = getMixerStripWidth();

    masterStripBounds = body.removeFromRight(stripW);
    body.removeFromRight(gap8);
    masterDividerBounds = body.removeFromRight(dividerW);
    body.removeFromRight(gap8);

    stripsViewportBounds = body;
    stripsViewport.setBounds(stripsViewportBounds);

    layoutStripRack();
}

void MixerViewComponent::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    g.fillAll(NormaLookAndFeel::colour(embeddedLeftInset > 0 ? d.pane_dock : t.surface_chrome));

    // Optional vertical divider between dock tabs and filter controls
    if (!dockTabDividerBounds.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(dockTabDividerBounds);
    }

    // Header separator line
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(headerBounds.getX(),
               headerBounds.getBottom() - px(norma::core::border::width),
               headerBounds.getWidth(),
               px(norma::core::border::width));

    // Divider between scrollable track rack and pinned Stereo Out master strip
    if (!masterDividerBounds.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(masterDividerBounds);
    }
}

} // namespace kantus
