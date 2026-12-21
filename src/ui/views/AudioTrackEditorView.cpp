#include "ui/views/AudioTrackEditorView.h"

#include "engine/FlexController.h"
#include "engine/GainStaging.h"
#include "engine/RegionController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>

namespace kantus {
namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

// The view opens at a comfortable editing size, on the Norma grid.
constexpr int kDefaultWidth = static_cast<int>(norma::core::space::s48 * 16.0f);   // 768
constexpr int kDefaultHeight = static_cast<int>(norma::core::space::s48 * 7.0f);   // 336

constexpr int kMaxPeakColumns = 4096;

} // namespace

struct AudioTrackEditorView::PeakScanState {
    std::atomic<bool> cancel { false };
    bool succeeded = false;
    juce::String key;
    int width = 0;
    std::vector<float> minimums;
    std::vector<float> maximums;
};

//==============================================================================
AudioTrackEditorView::AudioTrackEditorView(te::Edit& editToUse,
                                           te::Clip& clip,
                                           NormaLookAndFeel& lookAndFeel)
    : edit(editToUse),
      clipId(clip.itemID),
      laf(lookAndFeel)
{
    setOpaque(true);
    setLookAndFeel(&laf);
    formatManager.registerBasicFormats();

    auto setupSlider = [this](juce::Slider& slider, const juce::String& tooltip,
                              juce::Label& caption, const juce::String& captionText) {
        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::TextBoxRight, false,
                               px(norma::core::space::s48 * 1.25f),
                               px(norma::core::size::controlSm));
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour());
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour());
        slider.setTooltip(tooltip);
        addAndMakeVisible(slider);

        caption.setText(captionText, juce::dontSendNotification);
        caption.setJustificationType(juce::Justification::centredRight);
        caption.setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(caption);
    };

    setupSlider(gainSlider, "Region gain in dB", gainCaption, "Region Gain");
    setupSlider(fadeInSlider, "Fade in, in milliseconds", fadeInCaption, "Fade In");
    setupSlider(fadeOutSlider, "Fade out, in milliseconds", fadeOutCaption, "Fade Out");

    gainSlider.setRange(RegionController::minGainDb, RegionController::maxGainDb, 0.1);
    gainSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 1) + " dB";
    };
    gainSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.getDoubleValue();
    };

    auto setupFadeSlider = [](juce::Slider& slider) {
        slider.setRange(0.0, 1000.0, 1.0);
        slider.textFromValueFunction = [](double value) {
            return juce::String(juce::roundToInt(value)) + " ms";
        };
        slider.valueFromTextFunction = [](const juce::String& text) {
            return text.getDoubleValue();
        };
    };

    setupFadeSlider(fadeInSlider);
    setupFadeSlider(fadeOutSlider);

    gainSlider.onDragStart = [this] { beginGesture("Set Region Gain"); };
    gainSlider.onValueChange = [this] {
        if (! updating)
            applyGainDb(static_cast<float>(gainSlider.getValue()), ! gestureActive);
    };
    gainSlider.onDragEnd = [this] { finishGesture(); };

    fadeInSlider.onDragStart = [this] { beginGesture("Set Region Fades"); };
    fadeInSlider.onValueChange = [this] {
        if (! updating && ! gestureActive)
            applyFades(fadeInSlider.getValue(), fadeOutSlider.getValue(), true);
    };
    fadeInSlider.onDragEnd = [this] { finishGesture(); };

    fadeOutSlider.onDragStart = [this] { beginGesture("Set Region Fades"); };
    fadeOutSlider.onValueChange = [this] {
        if (! updating && ! gestureActive)
            applyFades(fadeInSlider.getValue(), fadeOutSlider.getValue(), true);
    };
    fadeOutSlider.onDragEnd = [this] { finishGesture(); };

    normalizeButton.setTooltip("Normalize the region to a -1 dBTP ceiling");
    normalizeButton.onClick = [this] { normalizeRegion(); };
    addAndMakeVisible(normalizeButton);

    flexButton.setClickingTogglesState(false);
    flexButton.setTooltip("Toggle Flex Time for this region");
    flexButton.onClick = [this] { toggleFlexMode(); };
    addAndMakeVisible(flexButton);

    sliceButton.setTooltip("Split the region at its detected transients");
    sliceButton.onClick = [this] { sliceAtTransients(); };
    addAndMakeVisible(sliceButton);

    audioToMidiButton.setTooltip("Transcribe notes, tempo, chords, or build a backing band from this audio region");
    audioToMidiButton.onClick = [this] {
        if (auto* wave = resolveWaveClip(); wave != nullptr && onAudioToMidiRequested)
            onAudioToMidiRequested(wave);
    };
    addAndMakeVisible(audioToMidiButton);

    setSize(kDefaultWidth, kDefaultHeight);
    applyThemeColours();
    refreshFromClip();
    startTimerHz(30);
}

AudioTrackEditorView::~AudioTrackEditorView()
{
    stopTimer();
    if (activePeakScan != nullptr)
        activePeakScan->cancel.store(true);
    if (peakWorker.joinable())
        peakWorker.join();
    activePeakScan.reset();
    setLookAndFeel(nullptr);
}

//==============================================================================
te::Clip* AudioTrackEditorView::resolveClip() const
{
    return te::findClipForID(edit, clipId);
}

te::WaveAudioClip* AudioTrackEditorView::resolveWaveClip() const
{
    return dynamic_cast<te::WaveAudioClip*>(resolveClip());
}

bool AudioTrackEditorView::isAudioRegion() const
{
    return dynamic_cast<te::AudioClipBase*>(resolveClip()) != nullptr;
}

//==============================================================================
void AudioTrackEditorView::refreshFromClip()
{
    if (gestureActive)
        return;

    audioRegion = isAudioRegion();
    transientSeconds = audioRegion ? collectTransientSeconds() : std::vector<double> {};

    updateToolbarValues();
    requestPeaksAsync();

    const bool enabled = audioRegion && resolveClip() != nullptr;

    for (auto* slider : { &gainSlider, &fadeInSlider, &fadeOutSlider })
        slider->setEnabled(enabled);

    for (auto* button : { &normalizeButton, &flexButton, &sliceButton, &audioToMidiButton })
        button->setEnabled(enabled);

    repaint();
}

void AudioTrackEditorView::updateToolbarValues()
{
    updating = true;

    auto* clip = resolveClip();
    float gainDb = 0.0f;
    double fadeInSeconds = 0.0;
    double fadeOutSeconds = 0.0;
    double lengthMs = 1000.0;

    if (clip != nullptr) {
        const auto info = RegionController::read(*clip);
        gainDb = info.gainDb;
        fadeInSeconds = info.fadeInSeconds;
        fadeOutSeconds = info.fadeOutSeconds;
        lengthMs = std::max(1.0, clip->getPosition().getLength().inSeconds() * 1000.0);
    }

    gainSlider.setRange(RegionController::minGainDb, RegionController::maxGainDb, 0.1);
    fadeInSlider.setRange(0.0, lengthMs, 1.0);
    fadeOutSlider.setRange(0.0, lengthMs, 1.0);

    gainSlider.setValue(gainDb, juce::dontSendNotification);
    fadeInSlider.setValue(fadeInSeconds * 1000.0, juce::dontSendNotification);
    fadeOutSlider.setValue(fadeOutSeconds * 1000.0, juce::dontSendNotification);

    auto* wave = resolveWaveClip();
    flexButton.setToggleState(wave != nullptr
                                  && FlexController::getMode(*wave) != FlexController::Mode::off,
                              juce::dontSendNotification);

    updating = false;
}

//==============================================================================
std::vector<double> AudioTrackEditorView::collectTransientSeconds() const
{
    std::vector<double> seconds;

    auto* wave = resolveWaveClip();

    if (wave == nullptr)
        return seconds;

    // The clip's own detection is used when it has finished; otherwise the cached, background
    // safe read of the same file stands in.
    const auto [finished, times] = wave->getWarpTimeManager().getTransientTimes();

    if (finished) {
        for (const auto& time : times)
            seconds.push_back(time.inSeconds());
    } else {
        for (const auto& transient : FlexController::detectTransients(*wave))
            seconds.push_back(transient.seconds);
    }

    std::sort(seconds.begin(), seconds.end());
    return seconds;
}

void AudioTrackEditorView::requestPeaksAsync()
{
    const int width = juce::jmin(kMaxPeakColumns,
                                 getWaveformBounds().reduced(px(norma::core::space::s6)).getWidth());

    if (width <= 0)
        return;

    auto* wave = resolveWaveClip();

    if (wave == nullptr) {
        peakMin.clear();
        peakMax.clear();
        cachedPeakWidth = 0;
        loadedPeakKey = {};
        inFlightPeakKey = {};
        return;
    }

    const auto file = wave->getOriginalFile();
    const auto position = wave->getPosition();
    const double offsetSeconds = std::max(0.0, position.getOffset().inSeconds());
    const double lengthSeconds = position.getLength().inSeconds() * getSpeedRatio();
    const juce::String key = file.getFullPathName() + "|" + juce::String(offsetSeconds, 9)
                             + "|" + juce::String(lengthSeconds, 9) + "|" + juce::String(width);

    if (key == loadedPeakKey && width == cachedPeakWidth)
        return;

    if (key == inFlightPeakKey)
        return;

    if (! file.existsAsFile() || lengthSeconds <= 0.0) {
        peakMin.clear();
        peakMax.clear();
        cachedPeakWidth = width;
        loadedPeakKey = key;
        inFlightPeakKey = {};
        return;
    }

    if (activePeakScan != nullptr)
        activePeakScan->cancel.store(true);
    if (peakWorker.joinable())
        peakWorker.join();

    auto state = std::make_shared<PeakScanState>();
    state->key = key;
    state->width = width;
    activePeakScan = state;
    inFlightPeakKey = key;
    ++peakRebuildCount;

    auto safeThis = juce::Component::SafePointer<AudioTrackEditorView>(this);
    const juce::String filePath = file.getFullPathName();

    peakWorker = std::thread([state, safeThis, filePath, offsetSeconds, lengthSeconds, width]() {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(juce::File(filePath)));

        bool succeeded = false;
        std::vector<float> minimums(static_cast<std::size_t>(width), 0.0f);
        std::vector<float> maximums(static_cast<std::size_t>(width), 0.0f);

        if (reader != nullptr && ! state->cancel.load()) {
            const double sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
            const auto startSample = static_cast<juce::int64>(std::llround(offsetSeconds * sampleRate));
            const auto numSamples = static_cast<juce::int64>(std::llround(lengthSeconds * sampleRate));

            if (numSamples > 0) {
                const int channels = juce::jlimit(1, 2, static_cast<int>(reader->numChannels));
                constexpr int kChunk = 4096;
                juce::AudioBuffer<float> block(channels, kChunk);
                const auto stride = std::max<juce::int64>(1, numSamples / 2000000);
                succeeded = true;

                for (juce::int64 offset = 0; offset < numSamples; offset += kChunk) {
                    if (state->cancel.load())
                        return;

                    const int toRead = static_cast<int>(std::min<juce::int64>(kChunk, numSamples - offset));
                    block.clear();
                    reader->read(&block, 0, toRead, startSample + offset, true, true);

                    for (int i = 0; i < toRead; i += static_cast<int>(stride)) {
                        float sum = 0.0f;

                        for (int channel = 0; channel < channels; ++channel)
                            sum += block.getSample(channel, i);

                        const float value = sum / static_cast<float>(channels);
                        const int column = juce::jlimit(0, width - 1,
                                                        static_cast<int>((offset + i) * width / numSamples));

                        minimums[static_cast<std::size_t>(column)] =
                            juce::jmin(minimums[static_cast<std::size_t>(column)], value);
                        maximums[static_cast<std::size_t>(column)] =
                            juce::jmax(maximums[static_cast<std::size_t>(column)], value);
                    }
                }
            }
        }

        if (state->cancel.load())
            return;

        state->succeeded = succeeded;
        state->minimums = std::move(minimums);
        state->maximums = std::move(maximums);

        juce::MessageManager::callAsync([safeThis, state]() {
            if (safeThis != nullptr)
                safeThis->applyPeakScanResult(state);
        });
    });
}

void AudioTrackEditorView::applyPeakScanResult(const std::shared_ptr<PeakScanState>& state)
{
    if (state == nullptr || activePeakScan != state || state->cancel.load())
        return;

    activePeakScan.reset();

    if (inFlightPeakKey == state->key)
        inFlightPeakKey.clear();

    loadedPeakKey = state->key;
    cachedPeakWidth = state->width;

    if (state->succeeded) {
        peakMin = std::move(state->minimums);
        peakMax = std::move(state->maximums);
    } else {
        peakMin.clear();
        peakMax.clear();
    }

    repaint();
}

//==============================================================================
void AudioTrackEditorView::applyGainDb(float db, bool startTransaction)
{
    if (updating)
        return;

    auto* clip = resolveClip();

    if (clip == nullptr || ! isAudioRegion())
        return;

    const float clamped = juce::jlimit(RegionController::minGainDb,
                                       RegionController::maxGainDb, db);
    const auto result = RegionController::setGainDb({ clip }, clamped, startTransaction);

    if (! result.ok) {
        updateToolbarValues();
        return;
    }

    gainSlider.setValue(clamped, juce::dontSendNotification);
    repaint();

    if (onRegionChanged)
        onRegionChanged();
}

void AudioTrackEditorView::applyFades(double fadeInMs, double fadeOutMs, bool startTransaction)
{
    if (updating)
        return;

    auto* clip = resolveClip();

    if (clip == nullptr || ! isAudioRegion())
        return;

    const auto result = RegionController::setFades({ clip },
                                                   fadeInMs / 1000.0,
                                                   fadeOutMs / 1000.0,
                                                   startTransaction);

    if (! result.ok) {
        updateToolbarValues();
        return;
    }

    repaint();

    if (onRegionChanged)
        onRegionChanged();
}

void AudioTrackEditorView::normalizeRegion()
{
    auto* wave = resolveWaveClip();

    if (wave == nullptr)
        return;

    const auto result = GainStaging::normalizeClip(*wave, std::nullopt, -1.0, -1.0);

    refreshFromClip();

    if (result.success && onRegionChanged)
        onRegionChanged();
}

void AudioTrackEditorView::toggleFlexMode()
{
    auto* wave = resolveWaveClip();

    if (wave == nullptr)
        return;

    const auto mode = FlexController::getMode(*wave);
    FlexController::setMode(*wave, mode == FlexController::Mode::off
                                        ? FlexController::Mode::polyphonic
                                        : FlexController::Mode::off);
    updateToolbarValues();
    repaint();

    if (onRegionChanged)
        onRegionChanged();
}

void AudioTrackEditorView::sliceAtTransients()
{
    auto* clip = resolveClip();
    auto* track = clip != nullptr ? clip->getClipTrack() : nullptr;

    if (clip == nullptr || track == nullptr || transientSeconds.empty())
        return;

    const double startSeconds = clip->getPosition().getStart().inSeconds();
    const double offsetSeconds = getSourceOffsetSeconds();
    const double speed = getSpeedRatio();

    undo::beginTransaction(edit, "Slice at Transients");

    te::Clip* current = clip;
    int splits = 0;

    for (const double transient : transientSeconds) {
        if (current == nullptr)
            break;

        const auto splitTime = te::TimePosition::fromSeconds(startSeconds
                                                             + (transient - offsetSeconds) / speed);

        if (splitTime <= current->getPosition().getStart()
            || splitTime >= current->getPosition().getEnd())
            continue;

        if (auto* right = track->splitClip(*current, splitTime)) {
            current = right;
            ++splits;
        }
    }

    undo::sealOpenTransaction(edit);

    if (splits > 0) {
        refreshFromClip();

        if (onRegionChanged)
            onRegionChanged();
    }
}

//==============================================================================
void AudioTrackEditorView::beginGesture(const juce::String& label)
{
    if (gestureActive)
        return;

    gestureActive = true;
    undo::beginTransaction(edit, label);
}

void AudioTrackEditorView::finishGesture()
{
    if (! gestureActive)
        return;

    gestureActive = false;
    undo::sealOpenTransaction(edit);
    refreshFromClip();
}

//==============================================================================
float AudioTrackEditorView::getRegionGainDbForTest() const
{
    auto* clip = resolveClip();
    return clip != nullptr ? RegionController::read(*clip).gainDb : 0.0f;
}

void AudioTrackEditorView::setRegionGainDbForTest(float db)
{
    applyGainDb(db, true);
    refreshFromClip();
}

double AudioTrackEditorView::getFadeInMsForTest() const
{
    auto* clip = resolveClip();
    return clip != nullptr ? RegionController::read(*clip).fadeInSeconds * 1000.0 : 0.0;
}

double AudioTrackEditorView::getFadeOutMsForTest() const
{
    auto* clip = resolveClip();
    return clip != nullptr ? RegionController::read(*clip).fadeOutSeconds * 1000.0 : 0.0;
}

//==============================================================================
juce::Rectangle<int> AudioTrackEditorView::getWaveformBounds() const
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s12));

    if (area.getHeight() <= px(norma::core::size::row))
        return {};

    area.removeFromBottom(px(norma::core::size::row));
    area.removeFromBottom(px(norma::core::space::s8));
    return area;
}

juce::Rectangle<float> AudioTrackEditorView::getGainBand() const
{
    const auto plot = getWaveformBounds().toFloat().reduced(norma::core::space::s6);
    return plot.withHeight(plot.getHeight() / 3.0f);
}

juce::Rectangle<float> AudioTrackEditorView::getFadeInHandleBounds() const
{
    const auto plot = getWaveformBounds().toFloat().reduced(norma::core::space::s6);
    const float side = norma::core::space::s12;
    return { fadeInX() - side * 0.5f, plot.getY() - side * 0.5f, side, side };
}

juce::Rectangle<float> AudioTrackEditorView::getFadeOutHandleBounds() const
{
    const auto plot = getWaveformBounds().toFloat().reduced(norma::core::space::s6);
    const float side = norma::core::space::s12;
    return { fadeOutX() - side * 0.5f, plot.getY() - side * 0.5f, side, side };
}

double AudioTrackEditorView::getTimelineLengthSeconds() const
{
    auto* clip = resolveClip();
    return clip != nullptr ? clip->getPosition().getLength().inSeconds() : 0.0;
}

double AudioTrackEditorView::getSourceOffsetSeconds() const
{
    auto* clip = resolveClip();
    return clip != nullptr ? clip->getPosition().getOffset().inSeconds() : 0.0;
}

double AudioTrackEditorView::getSpeedRatio() const
{
    auto* wave = resolveWaveClip();
    return wave != nullptr ? std::max(0.01, wave->getSpeedRatio()) : 1.0;
}

float AudioTrackEditorView::sourceSecondsToX(double seconds) const
{
    const auto plot = getWaveformBounds().toFloat().reduced(norma::core::space::s6);
    const double length = getTimelineLengthSeconds() * getSpeedRatio();

    if (plot.getWidth() <= 0.0f || length <= 0.0)
        return plot.getX();

    const double fraction = (seconds - getSourceOffsetSeconds()) / length;
    return plot.getX() + static_cast<float>(fraction) * plot.getWidth();
}

float AudioTrackEditorView::gainToY(float db) const
{
    const auto band = getGainBand();
    const float t = (db - RegionController::minGainDb)
                    / (RegionController::maxGainDb - RegionController::minGainDb);
    return band.getBottom() - juce::jlimit(0.0f, 1.0f, t) * band.getHeight();
}

float AudioTrackEditorView::yToGain(float y) const
{
    const auto band = getGainBand();

    if (band.getHeight() <= 0.0f)
        return 0.0f;

    const float t = juce::jlimit(0.0f, 1.0f, (band.getBottom() - y) / band.getHeight());
    return RegionController::minGainDb
           + t * (RegionController::maxGainDb - RegionController::minGainDb);
}

float AudioTrackEditorView::fadeInX() const
{
    const auto plot = getWaveformBounds().toFloat().reduced(norma::core::space::s6);
    const double length = getTimelineLengthSeconds();

    if (length <= 0.0 || plot.getWidth() <= 0.0f)
        return plot.getX();

    const double seconds = fadeInSlider.getValue() / 1000.0;
    return plot.getX() + static_cast<float>(seconds / length) * plot.getWidth();
}

float AudioTrackEditorView::fadeOutX() const
{
    const auto plot = getWaveformBounds().toFloat().reduced(norma::core::space::s6);
    const double length = getTimelineLengthSeconds();

    if (length <= 0.0 || plot.getWidth() <= 0.0f)
        return plot.getRight();

    const double seconds = fadeOutSlider.getValue() / 1000.0;
    return plot.getRight() - static_cast<float>(seconds / length) * plot.getWidth();
}

float AudioTrackEditorView::playheadX() const
{
    auto* clip = resolveClip();
    const auto plot = getWaveformBounds();

    if (clip == nullptr || plot.isEmpty())
        return -1.0f;

    const auto position = clip->getPosition();
    const double start = position.getStart().inSeconds();
    const double length = position.getLength().inSeconds();

    if (length <= 0.0)
        return -1.0f;

    const double seconds = edit.getTransport().getPosition().inSeconds();

    if (seconds < start || seconds > start + length)
        return -1.0f;

    return static_cast<float>(plot.getX())
           + static_cast<float>((seconds - start) / length) * static_cast<float>(plot.getWidth());
}

//==============================================================================
void AudioTrackEditorView::visibilityChanged()
{
    if (isVisible()) {
        refreshFromClip();
        repaint();
    }
}

void AudioTrackEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    const float x = playheadX();

    if (std::abs(x - lastPlayheadX) < 0.5f)
        return;

    const auto plot = getWaveformBounds();

    auto repaintStrip = [this, &plot](float position) {
        if (position < 0.0f || plot.isEmpty())
            return;

        repaint(juce::Rectangle<int>(juce::roundToInt(position) - px(norma::core::border::width) - 1,
                                     plot.getY(),
                                     px(norma::core::space::s6),
                                     plot.getHeight()));
    };

    repaintStrip(lastPlayheadX);
    repaintStrip(x);
    lastPlayheadX = x;
}

//==============================================================================
void AudioTrackEditorView::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s12));
    auto toolbar = area.removeFromBottom(px(norma::core::size::row));

    const int gap = px(norma::core::space::s8);
    auto fromRight = toolbar;
    audioToMidiButton.setBounds(fromRight.removeFromRight(px(norma::core::space::s48 * 2.55f)));
    fromRight.removeFromRight(gap);
    sliceButton.setBounds(fromRight.removeFromRight(px(norma::core::space::s48 * 3.0f)));
    fromRight.removeFromRight(gap);
    flexButton.setBounds(fromRight.removeFromRight(px(norma::core::space::s48 * 1.25f)));
    fromRight.removeFromRight(gap);
    normalizeButton.setBounds(fromRight.removeFromRight(px(norma::core::space::s48 * 2.1f)));
    fromRight.removeFromRight(px(norma::core::space::s16));

    const int captionWidth = px(norma::core::space::s48 * 1.7f);
    auto layoutColumn = [captionWidth](juce::Rectangle<int> column,
                                       juce::Label& caption,
                                       juce::Slider& slider) {
        caption.setBounds(column.removeFromLeft(captionWidth));
        slider.setBounds(column);
    };

    const int columnWidth = juce::jmax(0, fromRight.getWidth() / 3);
    layoutColumn(fromRight.removeFromLeft(columnWidth), gainCaption, gainSlider);
    layoutColumn(fromRight.removeFromLeft(columnWidth), fadeInCaption, fadeInSlider);
    layoutColumn(fromRight, fadeOutCaption, fadeOutSlider);

    requestPeaksAsync();
}

//==============================================================================
void AudioTrackEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void AudioTrackEditorView::applyThemeColours()
{
    const auto& t = laf.theme();

    for (auto* caption : { &gainCaption, &fadeInCaption, &fadeOutCaption }) {
        caption->setFont(laf.makeFont(norma::core::text::label));
        caption->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_tertiary));
    }

    for (auto* slider : { &gainSlider, &fadeInSlider, &fadeOutSlider }) {
        slider->setColour(juce::Slider::trackColourId, NormaLookAndFeel::colour(t.accent_fill));
        slider->setColour(juce::Slider::backgroundColourId,
                          NormaLookAndFeel::colour(t.surface_sunken));
        slider->setColour(juce::Slider::textBoxTextColourId,
                          NormaLookAndFeel::colour(t.text_primary));
    }

    for (auto* button : { &normalizeButton, &sliceButton }) {
        button->setColour(juce::TextButton::buttonColourId,
                          NormaLookAndFeel::colour(t.surface_raised));
        button->setColour(juce::TextButton::textColourOffId,
                          NormaLookAndFeel::colour(t.text_secondary));
    }

    flexButton.setColour(juce::TextButton::buttonColourId,
                         NormaLookAndFeel::colour(t.surface_raised));
    flexButton.setColour(juce::TextButton::buttonOnColourId,
                         NormaLookAndFeel::colour(t.accent_fill));
    flexButton.setColour(juce::TextButton::textColourOffId,
                         NormaLookAndFeel::colour(t.text_secondary));
    flexButton.setColour(juce::TextButton::textColourOnId,
                         NormaLookAndFeel::colour(t.accent_onFill));
}

//==============================================================================
void AudioTrackEditorView::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();

    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    const auto plot = getWaveformBounds();

    if (plot.isEmpty())
        return;

    const auto plotRect = plot.toFloat();

    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(plotRect, norma::core::radius::sm);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(plotRect, norma::core::radius::sm, norma::core::border::width);

    if (! audioRegion) {
        g.setColour(NormaLookAndFeel::colour(t.text_disabled));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawText("This region has no audio to edit.", plot, juce::Justification::centred, false);
        return;
    }

    const auto inner = plotRect.reduced(norma::core::space::s6);

    if (inner.getWidth() <= 0.0f || inner.getHeight() <= 0.0f)
        return;

    const auto clip = g.getClipBounds().toFloat();
    const float centreY = inner.getCentreY();
    const float halfHeight = inner.getHeight() * 0.5f;
    const int columns = juce::jmin(static_cast<int>(peakMin.size()),
                                   static_cast<int>(peakMax.size()),
                                   static_cast<int>(inner.getWidth()));

    // Zero line behind the waveform.
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(inner.getX(), centreY, inner.getWidth(), norma::core::border::width);

    g.setColour(NormaLookAndFeel::colour(laf.daw().track_audio).withAlpha(0.85f));

    const int firstCol = std::max(0, static_cast<int>(std::floor(clip.getX() - inner.getX() - norma::core::border::width)));
    const int endCol = std::min(columns, static_cast<int>(std::ceil(clip.getRight() - inner.getX())) + 1);
    for (int column = firstCol; column < endCol; ++column) {
        const float top = centreY - peakMax[static_cast<std::size_t>(column)] * halfHeight;
        const float bottom = centreY - peakMin[static_cast<std::size_t>(column)] * halfHeight;
        const float height = juce::jmax(norma::core::border::width, bottom - top);
        g.fillRect(inner.getX() + static_cast<float>(column), top,
                   norma::core::border::width, height);
    }

    // Transient markers from the clip's own detection.
    if (! transientSeconds.empty()) {
        double srcOffset = 0.0;
        double srcLength = 0.0;
        if (auto* wave = resolveWaveClip()) {
            const auto pos = wave->getPosition();
            srcOffset = pos.getOffset().inSeconds();
            srcLength = pos.getLength().inSeconds() * std::max(0.01, wave->getSpeedRatio());
        } else if (auto* c = resolveClip()) {
            const auto pos = c->getPosition();
            srcOffset = pos.getOffset().inSeconds();
            srcLength = pos.getLength().inSeconds();
        }
        if (srcLength > 0.0) {
            const double invSrcLen = 1.0 / srcLength;
            const float minX = std::max(inner.getX(), clip.getX() - norma::core::border::width);
            const float maxX = std::min(inner.getRight(), clip.getRight());
            g.setColour(NormaLookAndFeel::colour(laf.daw().cycle).withAlpha(0.55f));
            for (const double transient : transientSeconds) {
                const float x = inner.getX()
                                + static_cast<float>((transient - srcOffset) * invSrcLen) * inner.getWidth();
                if (x > minX && x < maxX)
                    g.fillRect(x, inner.getY(), norma::core::border::width, inner.getHeight());
            }
        }
    }

    // Fade curves: a shaded wedge above each curve, so the fade reads at a glance.
    const float inX = fadeInX();
    const float outX = fadeOutX();
    const juce::Colour curveColour = NormaLookAndFeel::colour(t.text_secondary);
    const juce::Colour shadeColour = NormaLookAndFeel::colour(t.surface_chrome).withAlpha(0.55f);

    if (inX > inner.getX() + norma::core::border::width) {
        juce::Path curve;
        curve.startNewSubPath(inner.getX(), inner.getY());
        curve.quadraticTo(inner.getX() + (inX - inner.getX()) * 0.55f,
                          inner.getY() + (centreY - inner.getY()) * 0.15f,
                          inX, centreY);

        juce::Path shade(curve);
        shade.lineTo(inX, inner.getY());
        shade.closeSubPath();
        g.setColour(shadeColour);
        g.fillPath(shade);

        g.setColour(curveColour);
        g.strokePath(curve, juce::PathStrokeType(norma::core::border::width));
    }

    if (outX < inner.getRight() - norma::core::border::width) {
        juce::Path curve;
        curve.startNewSubPath(outX, centreY);
        curve.quadraticTo(outX + (inner.getRight() - outX) * 0.45f,
                          inner.getY() + (centreY - inner.getY()) * 0.15f,
                          inner.getRight(), inner.getY());

        juce::Path shade(curve);
        shade.lineTo(inner.getRight(), inner.getY());
        shade.closeSubPath();
        g.setColour(shadeColour);
        g.fillPath(shade);

        g.setColour(curveColour);
        g.strokePath(curve, juce::PathStrokeType(norma::core::border::width));
    }

    // Fade handles at the top edge.
    const auto inHandle = getFadeInHandleBounds().constrainedWithin(plotRect);
    const auto outHandle = getFadeOutHandleBounds().constrainedWithin(plotRect);

    for (const auto& handle : { inHandle, outHandle }) {
        g.setColour(NormaLookAndFeel::colour(t.accent_fill));
        g.fillRoundedRectangle(handle, norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(handle, norma::core::radius::xs, norma::core::border::width);
    }

    // Region Gain line across the top third, with its grip.
    const float gainY = gainToY(static_cast<float>(gainSlider.getValue()));
    g.setColour(NormaLookAndFeel::colour(t.accent_fill));
    g.fillRect(inner.getX(), gainY, inner.getWidth(), norma::core::border::width * 2.0f);

    const float gripSide = norma::core::space::s8;
    const auto grip = juce::Rectangle<float>(inner.getX() + norma::core::space::s4,
                                             gainY - gripSide * 0.5f,
                                             gripSide, gripSide);
    g.setColour(NormaLookAndFeel::colour(t.accent_fill));
    g.fillEllipse(grip);
    g.setColour(NormaLookAndFeel::colour(t.accent_onFill));
    g.drawEllipse(grip.reduced(norma::core::border::width), norma::core::border::width);

    // Playhead.
    const float playX = playheadX();

    if (playX >= 0.0f) {
        const bool rolling = edit.getTransport().isPlaying();
        g.setColour(NormaLookAndFeel::colour(laf.daw().playhead)
                        .withAlpha(rolling ? 0.95f : 0.55f));
        g.fillRect(playX, plotRect.getY(), norma::core::border::width, plotRect.getHeight());
    }
}

//==============================================================================
AudioTrackEditorView::DragMode AudioTrackEditorView::hitTestDragZone(juce::Point<float> position) const
{
    if (! audioRegion)
        return DragMode::none;

    if (getFadeInHandleBounds().expanded(norma::core::space::s2).contains(position))
        return DragMode::fadeIn;

    if (getFadeOutHandleBounds().expanded(norma::core::space::s2).contains(position))
        return DragMode::fadeOut;

    const auto plot = getWaveformBounds().toFloat().reduced(norma::core::space::s6);

    if (! plot.contains(position))
        return DragMode::none;

    const float gainY = gainToY(static_cast<float>(gainSlider.getValue()));
    const float hitHalfHeight = norma::core::size::controlSm * 0.5f;

    if (std::abs(position.getY() - gainY) <= hitHalfHeight)
        return DragMode::regionGain;

    return DragMode::none;
}

void AudioTrackEditorView::mouseMove(const juce::MouseEvent& event)
{
    const auto mode = hitTestDragZone(event.position);

    if (mode == hoverMode)
        return;

    hoverMode = mode;

    switch (mode) {
        case DragMode::regionGain:
            setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
            break;
        case DragMode::fadeIn:
        case DragMode::fadeOut:
            setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
            break;
        case DragMode::none:
            setMouseCursor(juce::MouseCursor::NormalCursor);
            break;
    }

    repaint();
}

void AudioTrackEditorView::mouseExit(const juce::MouseEvent&)
{
    if (hoverMode == DragMode::none)
        return;

    hoverMode = DragMode::none;
    setMouseCursor(juce::MouseCursor::NormalCursor);
    repaint();
}

void AudioTrackEditorView::mouseDown(const juce::MouseEvent& event)
{
    dragMode = hitTestDragZone(event.position);

    if (dragMode == DragMode::none)
        return;

    beginGesture(dragMode == DragMode::regionGain ? "Set Region Gain" : "Set Region Fades");
    mouseDrag(event);
}

void AudioTrackEditorView::mouseDrag(const juce::MouseEvent& event)
{
    const auto plot = getWaveformBounds().toFloat().reduced(norma::core::space::s6);
    const double lengthMs = getTimelineLengthSeconds() * 1000.0;

    if (plot.getWidth() <= 0.0f || lengthMs <= 0.0)
        return;

    switch (dragMode) {
        case DragMode::regionGain: {
            const float db = yToGain(event.position.y);
            gainSlider.setValue(db, juce::dontSendNotification);
            applyGainDb(db, false);
            break;
        }

        case DragMode::fadeIn: {
            const float fraction = juce::jlimit(0.0f, 1.0f,
                                                (event.position.x - plot.getX())
                                                    / plot.getWidth());
            const double ms = juce::jlimit(0.0, lengthMs, static_cast<double>(fraction) * lengthMs);
            fadeInSlider.setValue(ms, juce::dontSendNotification);
            applyFades(ms, fadeOutSlider.getValue(), false);
            break;
        }

        case DragMode::fadeOut: {
            const float fraction = juce::jlimit(0.0f, 1.0f,
                                                (plot.getRight() - event.position.x)
                                                    / plot.getWidth());
            const double ms = juce::jlimit(0.0, lengthMs, static_cast<double>(fraction) * lengthMs);
            fadeOutSlider.setValue(ms, juce::dontSendNotification);
            applyFades(fadeInSlider.getValue(), ms, false);
            break;
        }

        case DragMode::none:
            break;
    }
}

void AudioTrackEditorView::mouseUp(const juce::MouseEvent&)
{
    dragMode = DragMode::none;
    finishGesture();
}

} // namespace kantus
