#include "ui/views/QuickSamplerView.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

bool isSupportedAudioFile(const juce::String& path)
{
    const juce::String extension = juce::File(path).getFileExtension().toLowerCase();
    return extension == ".wav" || extension == ".aif" || extension == ".aiff"
           || extension == ".aifc" || extension == ".flac" || extension == ".mp3";
}

constexpr std::array<const char*, 3> kPlayModeTooltips {
    "Classic: the sound lasts while the key is held, then fades out over the Release time.",
    "One Shot: the whole sample plays once per note, whatever the note length.",
    "Slice: each key plays one slice, starting at the root note. Use Detect Slices to find them."
};

constexpr std::array<const char*, 3> kLoopModeTooltips {
    "Off: the sample does not loop.",
    "Loop: Classic mode repeats the section between Loop Start and Loop End. Other modes ignore it.",
    "Ping-Pong: Classic mode runs the loop section forward, then backward. Other modes ignore it."
};

} // namespace

QuickSamplerViewCounters& quickSamplerViewCounters()
{
    static QuickSamplerViewCounters counters;
    return counters;
}

//==============================================================================
QuickSamplerView::QuickSamplerView(QuickSamplerPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : laf(lookAndFeel),
      pluginRef(&plugin)
{
    setLookAndFeel(&laf);
    setSize(px(norma::core::space::s48 * 15.0f), px(norma::core::space::s48 * 9.0f));

    loadButton.setWantsKeyboardFocus(true);
    loadButton.setTooltip("Load a WAV, AIFF, AIFC, FLAC or MP3 sample.");
    loadButton.onClick = [this] { chooseSampleFile(); };
    addAndMakeVisible(loadButton);

    detectButton.setWantsKeyboardFocus(true);
    detectButton.setTooltip("Find transients and map them to consecutive keys from the root note");
    detectButton.onClick = [this] {
        if (auto* p = pluginRef.get()) {
            if (!p->hasSample()) {
                showStatus("Load a sample first.", false);
                repaint();
                return;
            }

            if (auto* undoManager = p->getUndoManager())
                undoManager->beginNewTransaction("Detect Slices");

            findSlices(*p);
        }
    };
    addAndMakeVisible(detectButton);

    const auto modeNames = QuickSamplerPlugin::getPlayModeNames();
    for (int i = 0; i < static_cast<int>(modeButtons.size()); ++i) {
        auto& button = modeButtons[static_cast<std::size_t>(i)];
        button.setButtonText(modeNames[i]);
        button.setClickingTogglesState(true);
        button.setRadioGroupId(1001);
        button.setWantsKeyboardFocus(true);
        button.setTooltip(kPlayModeTooltips[static_cast<std::size_t>(i)]);
        button.onClick = [this, i] {
            if (auto* p = pluginRef.get()) {
                if (auto* undoManager = p->getUndoManager())
                    undoManager->beginNewTransaction("Change Play Mode");
                p->setPlayMode(i);
                // A whole sound as one slice is no use, so the slices are found along with the mode.
                if (i == static_cast<int>(QuickSamplerPlugin::PlayMode::slice) && p->hasSample() && p->getDetectedSliceCount() <= 1)
                    findSlices(*p);
            }
            if (syncFromPlugin())
                repaint();
        };
        addAndMakeVisible(button);
    }

    const auto loopNames = QuickSamplerPlugin::getLoopModeNames();
    for (int i = 0; i < static_cast<int>(loopButtons.size()); ++i) {
        auto& button = loopButtons[static_cast<std::size_t>(i)];
        button.setButtonText(loopNames[i]);
        button.setClickingTogglesState(true);
        button.setRadioGroupId(1002);
        button.setWantsKeyboardFocus(true);
        button.setTooltip(kLoopModeTooltips[static_cast<std::size_t>(i)]);
        button.onClick = [this, i] {
            if (auto* p = pluginRef.get()) {
                if (auto* undoManager = p->getUndoManager())
                    undoManager->beginNewTransaction("Change Loop Mode");
                p->setLoopMode(i);
            }
            if (syncFromPlugin())
                repaint();
        };
        addAndMakeVisible(button);
    }

    configureControls();
    syncFromPlugin();
    startTimerHz(12);
}

QuickSamplerView::~QuickSamplerView()
{
    stopTimer();
    fileChooser.reset();
    setLookAndFeel(nullptr);
}

//==============================================================================
te::AutomatableParameter* QuickSamplerView::findParameter(const juce::String& paramId) const
{
    if (auto* p = pluginRef.get())
        return p->getAutomatableParameterByID(paramId).get();

    return nullptr;
}

void QuickSamplerView::findSlices(QuickSamplerPlugin& sampler)
{
    const int count = sampler.detectTransients();
    showStatus("Found " + juce::String(count) + (count == 1 ? " slice." : " slices."), false);
    syncFromPlugin();
    rebuildWaveformCache();
    repaint();
}

void QuickSamplerView::configureControls()
{
    for (auto& control : paramControls) {
        control.slider.setSliderStyle(juce::Slider::LinearHorizontal);
        control.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        control.slider.setWantsKeyboardFocus(true);
        control.slider.setTooltip(control.tooltip);
        addAndMakeVisible(control.slider);

        if (auto* parameter = findParameter(control.paramId)) {
            const auto range = parameter->getValueRange();
            control.slider.setRange(static_cast<double>(range.getStart()),
                                    static_cast<double>(range.getEnd()),
                                    0.0);
            control.slider.setValue(static_cast<double>(parameter->getCurrentValue()),
                                    juce::dontSendNotification);
        }

        auto* cell = &control;

        control.slider.onDragStart = [this, cell] {
            if (auto* p = pluginRef.get()) {
                if (auto* undoManager = p->getUndoManager())
                    undoManager->beginNewTransaction("Adjust " + cell->label);
            }

            if (auto* parameter = findParameter(cell->paramId))
                parameter->parameterChangeGestureBegin();
        };

        control.slider.onDragEnd = [this, cell] {
            if (auto* parameter = findParameter(cell->paramId))
                parameter->parameterChangeGestureEnd();
        };

        control.slider.onValueChange = [this, cell] {
            if (updatingControls)
                return;

            if (auto* parameter = findParameter(cell->paramId))
                parameter->setParameter(static_cast<float>(cell->slider.getValue()),
                                        juce::sendNotificationSync);

            repaint();
        };
    }
}

std::uint64_t QuickSamplerView::computeSyncKey() const
{
    auto* p = pluginRef.get();
    if (p == nullptr)
        return 0;

    std::uint64_t key = 1469598103934665603ull;
    const auto mix = [&key](std::uint64_t value) {
        key = (key ^ value) * 1099511628211ull;
    };
    const auto mixFloat = [&mix](float value) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        mix(bits);
    };

    mix(static_cast<std::uint64_t>(p->getPlayMode()));
    mix(static_cast<std::uint64_t>(p->getLoopMode()));
    mix(static_cast<std::uint64_t>(p->getSampleRevision()));
    mix(p->hasSample() ? 1u : 0u);
    mix(p->isSampleMissing() ? 1u : 0u);
    mix(static_cast<std::uint64_t>(p->getLoopStartSample()));
    mix(static_cast<std::uint64_t>(p->getLoopEndSample()));
    mix(static_cast<std::uint64_t>(p->getActiveSliceCount()));
    mix(static_cast<std::uint64_t>(p->getDetectedSliceCount()));
    mixFloat(static_cast<float>(p->getLoadedSampleRate()));

    if (const auto* buffer = p->getLoadedSampleBuffer())
        mix(static_cast<std::uint64_t>(buffer->getNumSamples()));
    else
        mix(0u);

    for (const auto& control : paramControls) {
        if (auto* parameter = findParameter(control.paramId))
            mixFloat(parameter->getCurrentValue());
    }

    return key;
}

void QuickSamplerView::setFastPoll(bool fast)
{
    if (fastPoll == fast)
        return;

    fastPoll = fast;
    startTimerHz(fast ? 12 : 3);
}

bool QuickSamplerView::syncFromPlugin()
{
    auto* p = pluginRef.get();
    if (p == nullptr)
        return false;

    const auto key = computeSyncKey();
    updatingControls = true;

    const int playMode = p->getPlayMode();
    for (int i = 0; i < static_cast<int>(modeButtons.size()); ++i)
        modeButtons[static_cast<std::size_t>(i)].setToggleState(playMode == i, juce::dontSendNotification);

    const int loopMode = p->getLoopMode();
    for (int i = 0; i < static_cast<int>(loopButtons.size()); ++i)
        loopButtons[static_cast<std::size_t>(i)].setToggleState(loopMode == i, juce::dontSendNotification);

    // Only Classic loops and only Slice has slices, so the other modes' controls rest.
    const bool loops = playMode == static_cast<int>(QuickSamplerPlugin::PlayMode::classic);
    for (auto& button : loopButtons)
        button.setEnabled(loops);
    for (auto& control : paramControls) {
        if (control.paramId == "loopStart" || control.paramId == "loopEnd")
            control.slider.setEnabled(loops && loopMode != 0);
        else if (control.paramId == "release")
            control.slider.setEnabled(loops);
        else if (control.paramId == "sliceCount")
            control.slider.setEnabled(playMode == static_cast<int>(QuickSamplerPlugin::PlayMode::slice));
    }

    const auto* buffer = p->getLoadedSampleBuffer();
    const int numFrames = buffer != nullptr ? buffer->getNumSamples() : 0;

    double loopMaximum = static_cast<double>(QuickSamplerPlugin::kMaxLoopSamples);
    if (numFrames > 1)
        loopMaximum = static_cast<double>(juce::jmin(numFrames, QuickSamplerPlugin::kMaxLoopSamples));

    for (auto& control : paramControls) {
        if (control.paramId == "loopStart" || control.paramId == "loopEnd") {
            if (!control.slider.isMouseButtonDown()
                && std::abs(control.slider.getMaximum() - loopMaximum) > 0.5) {
                control.slider.setRange(0.0, loopMaximum, 1.0);
            }
        }

        if (auto* parameter = findParameter(control.paramId)) {
            if (!control.slider.isMouseButtonDown())
                control.slider.setValue(static_cast<double>(parameter->getCurrentValue()),
                                        juce::dontSendNotification);
        }
    }

    updatingControls = false;

    const bool changed = !hasSyncKey || key != lastSyncKey;
    lastSyncKey = key;
    hasSyncKey = true;

    if (changed) {
        idleTimerTicks = 0;
        setFastPoll(true);
    }

    return changed;
}

void QuickSamplerView::chooseSampleFile()
{
    fileChooser = std::make_unique<juce::FileChooser>("Load Sample",
                                                      juce::File {},
                                                      "*.wav;*.aif;*.aiff;*.aifc;*.flac;*.mp3");

    const int chooserFlags = juce::FileBrowserComponent::openMode
                             | juce::FileBrowserComponent::canSelectFiles;

    juce::Component::SafePointer<QuickSamplerView> safeThis(this);
    fileChooser->launchAsync(chooserFlags, [safeThis](const juce::FileChooser& chooser) {
        if (safeThis.getComponent() == nullptr)
            return;

        auto* p = safeThis->pluginRef.get();
        const auto file = chooser.getResult();
        if (p == nullptr || !file.existsAsFile())
            return;

        if (auto* undoManager = p->getUndoManager())
            undoManager->beginNewTransaction("Load Sample");

        safeThis->showLoadResult(p->loadSampleFile(file), file);
        safeThis->cachedRevision = 0;
        safeThis->syncFromPlugin();
        safeThis->rebuildWaveformCache();
        safeThis->repaint();
    });
}

void QuickSamplerView::showStatus(const juce::String& text, bool isError)
{
    statusText = text;
    statusIsError = isError;
}

void QuickSamplerView::showLoadResult(bool loaded, const juce::File& file)
{
    if (loaded)
        showStatus({}, false);
    else
        showStatus("Could not load " + file.getFileName() + ".", true);
}

//==============================================================================
void QuickSamplerView::timerCallback()
{
    ++quickSamplerViewCounters().timerTicks;

    auto* p = pluginRef.get();
    if (p == nullptr)
        return;

    bool changed = false;
    const auto plot = getWaveformPlotBounds();
    if (p->getSampleRevision() != cachedRevision || plot.getWidth() != cachedPeakWidth) {
        rebuildWaveformCache();
        changed = true;
    }

    if (syncFromPlugin())
        changed = true;

    if (! changed) {
        // Idle: back off to a slow poll; the next change (or a control change) speeds it up.
        if (fastPoll && ++idleTimerTicks >= 16)
            setFastPoll(false);
        return;
    }

    ++quickSamplerViewCounters().timerRepaints;
    repaint();
}

void QuickSamplerView::resized()
{
    const int pad = px(norma::core::space::s12);
    const int gap = px(norma::core::space::s8);
    const int rowHeight = px(norma::core::size::row);
    const int controlHeight = px(norma::core::size::controlMd);
    const int headerHeight = px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad, gap);

    headerBounds = area.removeFromTop(headerHeight);

    auto header = headerBounds;
    const int buttonWidth = px(norma::core::space::s48 * 2.4f);
    loadButton.setBounds(header.removeFromRight(buttonWidth)
                             .withSizeKeepingCentre(buttonWidth, controlHeight));
    header.removeFromRight(gap);
    detectButton.setBounds(header.removeFromRight(buttonWidth)
                               .withSizeKeepingCentre(buttonWidth, controlHeight));

    auto nameArea = header;
    nameBounds = nameArea.removeFromTop(px(norma::core::text::strong.lineHeight));
    infoBounds = nameArea;

    area.removeFromTop(gap);

    const int controlsHeight = rowHeight * 3 + gap * 2;
    auto controls = area.removeFromBottom(controlsHeight);
    area.removeFromBottom(gap);
    waveformBounds = area;

    auto row1 = controls.removeFromTop(rowHeight);
    controls.removeFromTop(gap);
    auto row2 = controls.removeFromTop(rowHeight);
    controls.removeFromTop(gap);
    auto row3 = controls.removeFromTop(rowHeight);

    const int modeWidth = px(norma::core::space::s48 * 1.8f);
    const int modeGap = px(norma::core::space::s6);

    for (int i = 0; i < static_cast<int>(modeButtons.size()); ++i) {
        modeButtons[static_cast<std::size_t>(i)].setBounds(
            row1.removeFromLeft(modeWidth).withSizeKeepingCentre(modeWidth, controlHeight));
        row1.removeFromLeft(modeGap);
    }

    for (int i = static_cast<int>(loopButtons.size()) - 1; i >= 0; --i) {
        loopButtons[static_cast<std::size_t>(i)].setBounds(
            row1.removeFromRight(modeWidth).withSizeKeepingCentre(modeWidth, controlHeight));
        row1.removeFromRight(modeGap);
    }

    const int cellsInRow2 = 4;
    const int cellWidth2 = juce::jmax(0, (row2.getWidth() - gap * (cellsInRow2 - 1)) / cellsInRow2);
    for (int i = 0; i < cellsInRow2; ++i) {
        auto cell = row2.removeFromLeft(cellWidth2);
        setParamCellBounds(i, cell);
        if (i + 1 < cellsInRow2)
            row2.removeFromLeft(gap);
    }

    const int cellsInRow3 = 4;
    const int cellWidth3 = juce::jmax(0, (row3.getWidth() - gap * (cellsInRow3 - 1)) / cellsInRow3);
    for (int i = 0; i < cellsInRow3; ++i) {
        auto cell = row3.removeFromLeft(cellWidth3);
        if (i < 3)
            setParamCellBounds(4 + i, cell);
        else
            sliceReadoutBounds = cell;
        if (i + 1 < cellsInRow3)
            row3.removeFromLeft(gap);
    }

    rebuildWaveformCache();
}

void QuickSamplerView::setParamCellBounds(int index, juce::Rectangle<int> cell)
{
    if (index < 0 || index >= static_cast<int>(paramControls.size()))
        return;

    auto& control = paramControls[static_cast<std::size_t>(index)];
    control.cellBounds = cell;

    auto textArea = cell.removeFromTop(px(norma::core::text::label.lineHeight));
    control.textBounds = textArea;

    // The track is drawn at the slider's centre, so a 24 px hit zone centred on it looks the same.
    const auto sliderArea = cell.reduced(0, px(norma::core::space::s2));
    control.slider.setBounds(sliderArea.withSizeKeepingCentre(sliderArea.getWidth(),
                                                              px(norma::core::size::controlSm)));
}

juce::Rectangle<int> QuickSamplerView::getParamSliderHitBoundsForTest(int index) const
{
    return paramControls[static_cast<std::size_t>(index)].slider.getBounds();
}

//==============================================================================
juce::Rectangle<int> QuickSamplerView::getWaveformPlotBounds() const
{
    return waveformBounds.reduced(px(norma::core::space::s6), px(norma::core::space::s6));
}

void QuickSamplerView::rebuildWaveformCache()
{
    ++quickSamplerViewCounters().waveformRebuilds;
    auto* p = pluginRef.get();
    const auto plot = getWaveformPlotBounds();
    const int width = juce::jmax(0, plot.getWidth());

    cachedRevision = p != nullptr ? p->getSampleRevision() : 0;
    cachedPeakWidth = width;
    peakMin.clear();
    peakMax.clear();

    if (p == nullptr || width <= 0)
        return;

    const auto* buffer = p->getLoadedSampleBuffer();
    if (buffer == nullptr || buffer->getNumSamples() <= 0)
        return;

    const int numFrames = buffer->getNumSamples();
    const int numChannels = buffer->getNumChannels();

    peakMin.assign(static_cast<std::size_t>(width), 0.0f);
    peakMax.assign(static_cast<std::size_t>(width), 0.0f);

    for (int column = 0; column < width; ++column) {
        const int start = static_cast<int>(static_cast<juce::int64>(numFrames) * column / width);
        const int end = static_cast<int>(static_cast<juce::int64>(numFrames) * (column + 1) / width);
        const int last = juce::jmin(numFrames, juce::jmax(start + 1, end));
        const int stride = juce::jmax(1, (last - start) / 24);

        float low = 0.0f;
        float high = 0.0f;

        for (int i = start; i < last; i += stride) {
            float sum = 0.0f;
            for (int channel = 0; channel < numChannels; ++channel)
                sum += buffer->getSample(channel, i);

            const float value = sum / static_cast<float>(numChannels);
            low = juce::jmin(low, value);
            high = juce::jmax(high, value);
        }

        peakMin[static_cast<std::size_t>(column)] = low;
        peakMax[static_cast<std::size_t>(column)] = high;
    }
}

float QuickSamplerView::sampleToX(int sample, int numFrames) const
{
    const auto plot = getWaveformPlotBounds();
    if (numFrames <= 1 || plot.getWidth() <= 0)
        return static_cast<float>(plot.getX());

    const float normalised = juce::jlimit(0.0f, 1.0f, static_cast<float>(sample) / static_cast<float>(numFrames));
    return static_cast<float>(plot.getX()) + normalised * static_cast<float>(plot.getWidth());
}

//==============================================================================
void QuickSamplerView::paint(juce::Graphics& g)
{
    ++quickSamplerViewCounters().paintCalls;
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_chrome));

    paintHeader(g);

    if (waveformBounds.getWidth() > 0 && waveformBounds.getHeight() > 0) {
        const auto well = waveformBounds.toFloat();
        g.setColour(NormaLookAndFeel::colour(theme.surface_sunken));
        g.fillRoundedRectangle(well, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(theme.line_divider));
        g.drawRoundedRectangle(well, norma::core::radius::sm, norma::core::border::width);

        paintWaveform(g);
    }

    for (const auto& control : paramControls)
        paintParameterCell(g, control);

    if (pluginRef.get() != nullptr && sliceReadoutBounds.getWidth() > 0) {
        const auto text = sliceReadoutText();

        g.setFont(laf.makeFont(norma::core::text::label));
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.drawText(text, sliceReadoutBounds, juce::Justification::centredRight, true);
    }

    if (dragHighlight) {
        g.setColour(NormaLookAndFeel::colour(theme.accent_text));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(norma::core::focus::offset),
                               norma::core::radius::md,
                               norma::core::focus::width);
    }
}

juce::String QuickSamplerView::sliceReadoutText() const
{
    auto* p = pluginRef.get();
    if (p == nullptr)
        return {};

    if (p->getDetectedSliceCount() <= 1)
        return {};

    return juce::String(p->getActiveSliceCount()) + " of " + juce::String(p->getDetectedSliceCount()) + " slices";
}

juce::StringArray QuickSamplerView::getVisibleStringsForTests()
{
    juce::StringArray out;
    for (auto* button : { &loadButton, &detectButton }) {
        out.add(button->getButtonText());
        out.add(button->getTooltip());
    }
    for (auto& button : modeButtons) {
        out.add(button.getButtonText());
        out.add(button.getTooltip());
    }
    for (auto& button : loopButtons) {
        out.add(button.getButtonText());
        out.add(button.getTooltip());
    }
    for (auto& control : paramControls) {
        out.add(control.label);
        out.add(control.slider.getTooltip());
    }
    out.add(sliceReadoutText());
    return out;
}

void QuickSamplerView::paintHeader(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    auto* p = pluginRef.get();

    juce::String name = "No sound yet";
    juce::String info = "WAV, AIFF, FLAC or MP3";
    juce::Colour nameColour = NormaLookAndFeel::colour(theme.text_primary);
    juce::Colour infoColour = NormaLookAndFeel::colour(theme.text_tertiary);

    if (p != nullptr) {
        if (p->isSampleMissing()) {
            name = p->getSampleName();
            nameColour = NormaLookAndFeel::colour(theme.status_failed);
            info = "The file isn't there. Put it back, or load another one.";
        } else if (p->hasSample()) {
            name = p->getSamplePath().isEmpty() ? "Untitled sample" : p->getSampleName();
            if (name.isEmpty())
                name = "Untitled sample";

            const auto* buffer = p->getLoadedSampleBuffer();
            const int numFrames = buffer != nullptr ? buffer->getNumSamples() : 0;
            const double rate = p->getLoadedSampleRate();
            const double seconds = rate > 0.0 ? static_cast<double>(numFrames) / rate : 0.0;

            const juce::String dot = juce::String::fromUTF8(" \xc2\xb7 ");
            info = juce::String(seconds, 2) + " s" + dot + juce::String(rate / 1000.0, 1) + " kHz";
            if (p->getDetectedSliceCount() > 1)
                info << dot << p->getDetectedSliceCount() << " slices";
        }
    } else {
        name = "Sampler unavailable";
        info = {};
    }

    g.setFont(laf.makeFont(norma::core::text::strong));
    g.setColour(nameColour);
    g.drawText(name, nameBounds, juce::Justification::centredLeft, true);

    if (statusText.isNotEmpty()) {
        info = statusText;
        infoColour = statusIsError ? NormaLookAndFeel::colour(theme.status_failed)
                                   : NormaLookAndFeel::colour(theme.text_secondary);
    }

    g.setFont(laf.makeFont(norma::core::text::label));
    g.setColour(infoColour);
    g.drawText(info, infoBounds, juce::Justification::centredLeft, true);
}

void QuickSamplerView::paintWaveform(juce::Graphics& g)
{
    auto* p = pluginRef.get();
    if (p == nullptr)
        return;

    const auto& theme = laf.theme();
    const auto& daw = laf.daw();
    const auto plot = getWaveformPlotBounds();
    if (plot.getWidth() <= 0 || plot.getHeight() <= 0)
        return;

    const auto* buffer = p->getLoadedSampleBuffer();
    const int numFrames = buffer != nullptr ? buffer->getNumSamples() : 0;

    if (buffer == nullptr || numFrames <= 1) {
        g.setFont(laf.makeFont(norma::core::text::body));
        g.setColour(NormaLookAndFeel::colour(p->isSampleMissing() ? theme.status_failed
                                                                  : theme.text_tertiary));
        g.drawText(p->isSampleMissing() ? "No audio loaded" : "Drop a sound here",
                   plot,
                   juce::Justification::centred,
                   false);
        return;
    }

    const float centreY = static_cast<float>(plot.getCentreY());
    const float halfHeight = static_cast<float>(plot.getHeight()) * 0.5f
                             - norma::core::space::s2;

    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.drawHorizontalLine(plot.getCentreY(),
                         static_cast<float>(plot.getX()),
                         static_cast<float>(plot.getRight()));

    if (!peakMin.empty() && cachedPeakWidth == plot.getWidth()) {
        const int columns = juce::jmin(cachedPeakWidth, plot.getWidth());
        g.setColour(NormaLookAndFeel::colour(daw.track_audio));

        for (int column = 0; column < columns; ++column) {
            const float low = juce::jlimit(-1.0f, 1.0f, peakMin[static_cast<std::size_t>(column)]);
            const float high = juce::jlimit(-1.0f, 1.0f, peakMax[static_cast<std::size_t>(column)]);

            const float top = centreY - high * halfHeight;
            const float bottom = centreY - low * halfHeight;

            g.drawVerticalLine(plot.getX() + column,
                               juce::jmin(top, bottom),
                               juce::jmax(top, bottom) + norma::core::border::width);
        }
    }

    const int loopStart = juce::jlimit(0, numFrames, p->getLoopStartSample());
    const int loopEnd = juce::jlimit(loopStart, numFrames, p->getLoopEndSample());
    const bool loopEnabled = p->getLoopMode() != 0;

    if (loopEnd > loopStart && plot.getWidth() > 0) {
        const float loopLeft = sampleToX(loopStart, numFrames);
        const float loopRight = sampleToX(loopEnd, numFrames);

        if (loopEnabled) {
            g.setColour(NormaLookAndFeel::colour(theme.accent_fill).withAlpha(0.18f));
            g.fillRect(juce::Rectangle<float>(loopLeft,
                                              static_cast<float>(plot.getY()),
                                              loopRight - loopLeft,
                                              static_cast<float>(plot.getHeight())));
        }

        g.setColour(NormaLookAndFeel::colour(daw.cycle));
        g.drawVerticalLine(juce::roundToInt(loopLeft),
                           static_cast<float>(plot.getY()),
                           static_cast<float>(plot.getBottom()));
        g.drawVerticalLine(juce::jmax(plot.getX(), juce::roundToInt(loopRight) - 1),
                           static_cast<float>(plot.getY()),
                           static_cast<float>(plot.getBottom()));
    }

    const int sliceCount = p->getActiveSliceCount();
    if (sliceCount > 0) {
        g.setColour(NormaLookAndFeel::colour(daw.send).withAlpha(0.8f));

        for (int slice = 0; slice < sliceCount; ++slice) {
            const float x = sampleToX(p->getSliceStartSample(slice), numFrames);
            g.drawVerticalLine(juce::roundToInt(x),
                               static_cast<float>(plot.getY()),
                               static_cast<float>(plot.getBottom()));
        }
    }
}

void QuickSamplerView::paintParameterCell(juce::Graphics& g, const ParamControl& control)
{
    const auto& theme = laf.theme();

    g.setFont(laf.makeFont(norma::core::text::label));
    const bool rests = ! control.slider.isEnabled();
    g.setColour(NormaLookAndFeel::colour(rests ? theme.text_disabled : theme.text_tertiary));
    g.drawText(control.label, control.textBounds, juce::Justification::centredLeft, false);

    if (auto* parameter = findParameter(control.paramId)) {
        g.setColour(NormaLookAndFeel::colour(rests ? theme.text_disabled : theme.text_secondary));
        auto text = parameter->getCurrentValueAsString();
        // The loop points are kept in samples, which say nothing to a person.
        if (control.paramId == "loopStart" || control.paramId == "loopEnd") {
            auto* p = pluginRef.get();
            const double rate = p != nullptr && p->hasSample() ? p->getLoadedSampleRate() : 0.0;
            text = rate > 0.0 ? juce::String(static_cast<double>(parameter->getCurrentValue()) / rate, 3) + " s"
                              : juce::String::fromUTF8("\xe2\x80\x93");
        }

        g.drawText(text,
                   control.textBounds,
                   juce::Justification::centredRight,
                   false);
    }
}

//==============================================================================
bool QuickSamplerView::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& path : files)
        if (isSupportedAudioFile(path))
            return true;

    return false;
}

void QuickSamplerView::fileDragEnter(const juce::StringArray& files, int, int)
{
    if (!isInterestedInFileDrag(files))
        return;

    dragHighlight = true;
    repaint();
}

void QuickSamplerView::fileDragExit(const juce::StringArray&)
{
    if (!dragHighlight)
        return;

    dragHighlight = false;
    repaint();
}

void QuickSamplerView::filesDropped(const juce::StringArray& files, int, int)
{
    dragHighlight = false;

    auto* p = pluginRef.get();
    if (p != nullptr) {
        for (const auto& path : files) {
            if (!isSupportedAudioFile(path))
                continue;

            const juce::File file(path);
            if (auto* undoManager = p->getUndoManager())
                undoManager->beginNewTransaction("Load Sample");

            showLoadResult(p->loadSampleFile(file), file);
            cachedRevision = 0;
            break;
        }
    }

    syncFromPlugin();
    rebuildWaveformCache();
    repaint();
}

} // namespace kantus
