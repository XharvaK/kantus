#include "ui/views/MixerViewComponent.h"

#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"

#include <algorithm>
#include <cmath>
#include <set>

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
        g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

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

    auto setupFilterBtn = [this](juce::TextButton& btn, const juce::String& tip, TrackFilter filter) {
        btn.setClickingTogglesState(true);
        btn.setWantsKeyboardFocus(false);
        btn.setTooltip(tip);
        btn.onClick = [this, filter] { setActiveFilter(filter); };
        addAndMakeVisible(btn);
    };

    setupFilterBtn(filterAllBtn, "Show all audio, MIDI, and bus channels", TrackFilter::all);
    setupFilterBtn(filterAudioBtn, "Show audio channels only", TrackFilter::audio);
    setupFilterBtn(filterMidiBtn, "Show MIDI and instrument channels only", TrackFilter::midi);
    setupFilterBtn(filterBussesBtn, "Show Aux and Bus channels only", TrackFilter::busses);

    addAuxBusBtn.setWantsKeyboardFocus(false);
    addAuxBusBtn.setTooltip("Create a new Aux Bus return track");
    addAuxBusBtn.onClick = [this] { addAuxBusTrack(); };
    addAndMakeVisible(addAuxBusBtn);

    popOutBtn.setWantsKeyboardFocus(false);
    popOutBtn.setTooltip("Open Mixer in its own window (Ctrl+2)");
    popOutBtn.onClick = [this] {
        if (popOutCallback)
            popOutCallback();
    };
    addAndMakeVisible(popOutBtn);

    stripRack = std::make_unique<StripRackComponent>(laf);
    stripsViewport.setViewedComponent(stripRack.get(), false);
    stripsViewport.setScrollBarsShown(false, true);
    stripsViewport.setScrollBarThickness(px(norma::core::space::s8));
    stripsViewport.setWantsKeyboardFocus(false);
    addAndMakeVisible(stripsViewport);

    masterStrip = std::make_unique<ChannelStripComponent>(*edit, pluginHost, projectController, laf, true);
    masterStrip->onOpenPluginEditor = [this](te::Plugin& plugin) {
        if (openPluginEditorCallback)
            openPluginEditorCallback(plugin);
    };
    masterStrip->onTrackStateChanged = [this] {
        repaint();
    };
    addAndMakeVisible(*masterStrip);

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
    if (masterStrip != nullptr)
        masterStrip->setEdit(*edit);
    refreshTracks();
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

void MixerViewComponent::setActiveFilter(TrackFilter filter)
{
    activeFilter = filter;
    updateFilterButtonStates();
    refreshTracks();
}

void MixerViewComponent::updateFilterButtonStates()
{
    const auto& t = laf.theme();

    auto styleFilter = [&](juce::TextButton& btn, bool active) {
        btn.setToggleState(active, juce::dontSendNotification);
        btn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
        btn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));
        btn.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
    };

    styleFilter(filterAllBtn, activeFilter == TrackFilter::all);
    styleFilter(filterAudioBtn, activeFilter == TrackFilter::audio);
    styleFilter(filterMidiBtn, activeFilter == TrackFilter::midi);
    styleFilter(filterBussesBtn, activeFilter == TrackFilter::busses);
}

bool MixerViewComponent::matchesFilter(const te::AudioTrack& track) const
{
    const auto kind = ChannelStripComponent::classifyTrack(track);
    switch (activeFilter) {
        case TrackFilter::all:    return true;
        case TrackFilter::audio:  return kind == ChannelStripComponent::TrackKind::audio;
        case TrackFilter::midi:   return kind == ChannelStripComponent::TrackKind::midi;
        case TrackFilter::busses: return kind == ChannelStripComponent::TrackKind::bus;
    }
    return true;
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

void MixerViewComponent::addAuxBusTrack()
{
    if (edit == nullptr)
        return;

    std::set<int> usedBuses;
    for (auto* track : te::getAudioTracks(*edit)) {
        if (track == nullptr)
            continue;
        if (auto* ret = track->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>())
            usedBuses.insert(ret->busNumber.get());
    }

    int nextBus = 0;
    while (usedBuses.count(nextBus) > 0)
        ++nextBus;

    if (auto* newBus = projectController.addAuxBusTrack("Bus " + juce::String(nextBus + 1), nextBus)) {
        const int idx = findAudioTrackIndex(newBus);
        if (idx >= 0) {
            selectedTrackIndex = idx;
            if (trackSelectedCallback)
                trackSelectedCallback(idx);
        }
    }

    refreshTracks();
}

void MixerViewComponent::refreshTracks()
{
    if (edit == nullptr || stripRack == nullptr)
        return;

    const auto savedScrollPos = stripsViewport.getViewPosition();

    stripRack->removeAllChildren();
    trackStrips.clear();

    const auto allTracks = te::getAudioTracks(*edit);
    lastTrackCount = allTracks.size();

    if (selectedTrackIndex >= allTracks.size())
        selectedTrackIndex = std::max(0, allTracks.size() - 1);

    te::AudioTrack* selectedTrack = (selectedTrackIndex >= 0 && selectedTrackIndex < allTracks.size())
                                        ? allTracks.getUnchecked(selectedTrackIndex)
                                        : nullptr;

    for (auto* track : allTracks) {
        if (track == nullptr || !matchesFilter(*track))
            continue;

        auto strip = std::make_unique<ChannelStripComponent>(*edit, pluginHost, projectController, laf, false);
        strip->setTrack(track);
        strip->setSelected(selectedTrack != nullptr && track == selectedTrack);

        strip->onSelectTrack = [this](te::AudioTrack* clickedTrack) {
            const int idx = findAudioTrackIndex(clickedTrack);
            if (idx >= 0) {
                setSelectedTrackIndex(idx);
                if (trackSelectedCallback)
                    trackSelectedCallback(idx);
            }
        };

        strip->onOpenPluginEditor = [this](te::Plugin& plugin) {
            if (openPluginEditorCallback)
                openPluginEditorCallback(plugin);
        };

        strip->onTrackStateChanged = [this] {
            if (edit == nullptr)
                return;
            const int currentCount = te::getAudioTracks(*edit).size();
            if (currentCount != lastTrackCount) {
                juce::Component::SafePointer<MixerViewComponent> safeThis(this);
                juce::MessageManager::callAsync([safeThis] {
                    if (safeThis != nullptr)
                        safeThis->refreshTracks();
                });
            } else {
                for (auto& s : trackStrips) {
                    if (s != nullptr)
                        s->refreshFromTrack();
                }
            }
        };

        stripRack->addAndMakeVisible(*strip);
        trackStrips.push_back(std::move(strip));
    }

    switch (activeFilter) {
        case TrackFilter::busses:
            stripRack->setEmptyMessage(juce::String::fromUTF8("No Aux Busses yet \xe2\x80\x94 click + Aux Bus to create one"));
            break;
        case TrackFilter::midi:
            stripRack->setEmptyMessage("No MIDI tracks in this project");
            break;
        case TrackFilter::audio:
            stripRack->setEmptyMessage("No audio tracks in this project");
            break;
        case TrackFilter::all:
            stripRack->setEmptyMessage("No tracks in this project");
            break;
    }

    if (masterStrip != nullptr)
        masterStrip->refreshFromTrack();

    layoutStripRack();
    stripsViewport.setViewPosition(savedScrollPos);
    repaint();
}

void MixerViewComponent::updateMeters(float inputPeak, float masterPeak)
{
    if (masterStrip != nullptr)
        masterStrip->setMeterLevels(masterPeak, masterPeak, 0.0f);

    if (edit == nullptr)
        return;

    const auto allTracks = te::getAudioTracks(*edit);
    te::AudioTrack* firstAudioTrack = allTracks.isEmpty() ? nullptr : allTracks.getUnchecked(0);

    for (auto& strip : trackStrips) {
        if (strip == nullptr)
            continue;

        auto* track = strip->getTrack();
        if (track == nullptr)
            continue;

        const bool isAudio = (ChannelStripComponent::classifyTrack(*track) == ChannelStripComponent::TrackKind::audio);
        const bool receivesLiveInput = isAudio && (hasWaveInputAssigned(*edit, *track) || track == firstAudioTrack);
        const float peak = receivesLiveInput ? inputPeak : 0.0f;
        strip->setMeterLevels(peak, peak, 0.0f);
    }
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

    // Header bar
    headerBounds = area.removeFromTop(rowH);
    auto bar = headerBounds.reduced(gap12, gap4);

    filterAllBtn.setBounds(bar.removeFromLeft(px(norma::core::space::s48)).withSizeKeepingCentre(px(norma::core::space::s48), ctrlSm));
    bar.removeFromLeft(gap4);

    const int audioW = px(norma::core::space::s48 + norma::core::space::s8);
    filterAudioBtn.setBounds(bar.removeFromLeft(audioW).withSizeKeepingCentre(audioW, ctrlSm));
    bar.removeFromLeft(gap4);

    const int midiW = px(norma::core::space::s48 + norma::core::space::s4);
    filterMidiBtn.setBounds(bar.removeFromLeft(midiW).withSizeKeepingCentre(midiW, ctrlSm));
    bar.removeFromLeft(gap4);

    const int bussesW = px(norma::core::space::s48 + norma::core::space::s16);
    filterBussesBtn.setBounds(bar.removeFromLeft(bussesW).withSizeKeepingCentre(bussesW, ctrlSm));

    const int popOutW = px(norma::core::space::s48 * 2.0f + norma::core::space::s24);
    popOutBtn.setBounds(bar.removeFromRight(popOutW).withSizeKeepingCentre(popOutW, ctrlSm));
    bar.removeFromRight(gap8);

    const int auxW = px(norma::core::space::s48 + norma::core::space::s32);
    addAuxBusBtn.setBounds(bar.removeFromRight(auxW).withSizeKeepingCentre(auxW, ctrlSm));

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

    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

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
