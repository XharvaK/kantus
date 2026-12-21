#include "ui/views/BuiltInPluginViews.h"

#include "dsp/MasterLimiterProcessor.h"
#include "dsp/MidiFxPlugins.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioOscillatorPlugin.h"
#include "engine/BuiltInPluginPresets.h"
#include "engine/PerfUiCounters.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace kantus {

namespace {

constexpr int kUiRefreshHz = 30;

const char* const kRootNoteNames[12] {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

void populateRootBox(juce::ComboBox& box)
{
    box.clear(juce::dontSendNotification);
    for (int i = 0; i < 12; ++i)
        box.addItem(kRootNoteNames[i], i + 1);
    box.setWantsKeyboardFocus(true);
}

void drawStudioMeterBar(juce::Graphics& g,
                        const NormaLookAndFeel& laf,
                        juce::Rectangle<int> bounds,
                        float normLevel,
                        std::uint32_t fillArgb)
{
    const auto& t = laf.theme();
    const auto rf = bounds.toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_base));
    g.fillRoundedRectangle(rf, norma::core::radius::xs);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(rf.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::xs, norma::core::border::width);

    const float clamped = std::clamp(normLevel, 0.0f, 1.0f);
    if (clamped > 0.005f) {
        auto fill = rf.reduced(norma::core::border::width * 1.5f);
        const float h = fill.getHeight() * clamped;
        fill = fill.withTop(fill.getBottom() - h);
        g.setColour(NormaLookAndFeel::colour(fillArgb));
        g.fillRoundedRectangle(fill, norma::core::radius::xs * 0.5f);
    }
}

/** Test-only counters for the built-in editor paint path (plan 23 item 2F-06). */
void noteBuiltInEditorPaint()
{
    auto& counters = perf_ui::builtInEditorCounters();

    if (counters.enabled)
        ++counters.paintCalls;
}

void requestBuiltInEditorRepaint(juce::Component& component, juce::Rectangle<int> area = {})
{
    auto& counters = perf_ui::builtInEditorCounters();

    if (counters.enabled)
        ++counters.repaintRequests;

    if (area.isEmpty())
        component.repaint();
    else
        component.repaint(area);
}

/** A cheap 64-bit fingerprint of the values a display actually paints. Equal keys mean
    the next frame would be identical, so the timer can skip its repaint. */
std::uint64_t displayKey(const float* values, int count, std::uint64_t seed = 0)
{
    std::uint64_t hash = 1469598103934665603ull ^ seed;

    for (int i = 0; i < count; ++i) {
        std::uint32_t bits = 0;
        const float value = values[i];
        std::memcpy(&bits, &value, sizeof(bits));
        hash = (hash ^ bits) * 1099511628211ull;
    }

    return hash;
}

std::uint64_t foldPluginParamsIntoKey(const te::Plugin* plugin, std::uint64_t key)
{
    if (plugin == nullptr)
        return key;

    key = (key ^ (plugin->isEnabled() ? 1ull : 0ull)) * 1099511628211ull;
    for (const auto* param : plugin->getAutomatableParameters()) {
        if (param == nullptr)
            continue;
        std::uint32_t bits = 0;
        const float value = param->getCurrentValue();
        std::memcpy(&bits, &value, sizeof(bits));
        key = (key ^ bits) * 1099511628211ull;
    }

    return key;
}

} // namespace

//==============================================================================
// StudioFilterEditorView
//==============================================================================

StudioFilterEditorView::StudioFilterEditorView(StudioFilterPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : filterPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Studio Filter", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    const auto modes = StudioFilterPlugin::getModeNames();
    for (std::size_t i = 0; i < modeButtons.size(); ++i) {
        auto& btn = modeButtons[i];
        btn.setButtonText(modes[static_cast<int>(i)]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < modeButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = filterPlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Change Filter Mode");
                if (auto param = studio_ui::findParamById(*p, "mode"))
                    param->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    const auto slopes = StudioFilterPlugin::getSlopeNames();
    for (std::size_t i = 0; i < slopeButtons.size(); ++i) {
        auto& btn = slopeButtons[i];
        btn.setButtonText(slopes[static_cast<int>(i)]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < slopeButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = filterPlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Change Filter Slope");
                if (auto param = studio_ui::findParamById(*p, "slope"))
                    param->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    auto refresh = [this] { repaint(displayBounds); };
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[0], "cutoffHz", "Cutoff", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[1], "resonance", "Resonance", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[2], "drive", "Drive", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[3], "mix", "Mix", updatingControls, refresh);

    setSize(studio_ui::px(norma::core::space::s48 * 10.5f),
            studio_ui::px(norma::core::space::s48 * 7.0f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(15);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

StudioFilterEditorView::~StudioFilterEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void StudioFilterEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void StudioFilterEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    for (auto& k : knobs)
        studio_ui::applyStudioKnobTheme(k, laf);
    syncFromPlugin();
}

void StudioFilterEditorView::syncFromPlugin()
{
    auto* p = filterPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    const int mode = p->getCurrentMode();
    for (std::size_t i = 0; i < modeButtons.size(); ++i)
        studio_ui::styleTogglePill(modeButtons[i], laf, static_cast<int>(i) == mode,
                                   laf.theme().accent_fill, laf.theme().accent_onFill);

    const int slope = p->getCurrentSlope();
    for (std::size_t i = 0; i < slopeButtons.size(); ++i)
        studio_ui::styleTogglePill(slopeButtons[i], laf, static_cast<int>(i) == slope,
                                   laf.theme().accent_fill, laf.theme().accent_onFill);

    for (auto& k : knobs)
        studio_ui::syncStudioKnob(k);

    updatingControls = false;
}

void StudioFilterEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void StudioFilterEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = filterPlugin.get();

    if (p == nullptr) {
        stopTimer();
        return;
    }

    const float modeAndSlope[] {
        static_cast<float>(p->getCurrentMode()),
        static_cast<float>(p->getCurrentSlope())
    };
    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(modeAndSlope, 2, 60u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }

    const float values[] {
        static_cast<float>(p->getCurrentMode()),
        static_cast<float>(p->getCurrentSlope()),
        knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 2400.0f,
        knobs[1].parameter != nullptr ? knobs[1].parameter->getCurrentValue() : 0.0f,
        knobs[2].parameter != nullptr ? knobs[2].parameter->getCurrentValue() : 0.0f,
        knobs[3].parameter != nullptr ? knobs[3].parameter->getCurrentValue() : 0.0f
    };
    const auto key = displayKey(values, 6, 6u);

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;
    requestBuiltInEditorRepaint(*this, displayBounds);
}

void StudioFilterEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap6);

    modeRowBounds = area.removeFromTop(ctrlSm);
    auto mRow = modeRowBounds;
    const int slopeW = studio_ui::px(norma::core::space::s48 * 2.5f);
    auto slopeArea = mRow.removeFromRight(slopeW);
    slopeButtons[0].setBounds(slopeArea.removeFromLeft(slopeW / 2));
    slopeButtons[1].setBounds(slopeArea);
    mRow.removeFromRight(gap8);

    const int modeBtnW = std::max(1, mRow.getWidth() / static_cast<int>(modeButtons.size()));
    for (std::size_t i = 0; i < modeButtons.size(); ++i) {
        auto cell = (i + 1 == modeButtons.size()) ? mRow : mRow.removeFromLeft(modeBtnW);
        modeButtons[i].setBounds(cell);
    }

    area.removeFromTop(gap8);
    displayBounds = area.removeFromTop(studio_ui::px(norma::core::space::s48 * 2.2f));
    area.removeFromTop(gap8);
    controlsCardBounds = area;
    studio_ui::layoutKnobGrid(knobs, controlsCardBounds.reduced(gap8, gap8), 4, 1);
}

void StudioFilterEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, displayBounds, controlsCardBounds);
    auto* p = filterPlugin.get();
    if (p == nullptr || displayBounds.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    auto plot = displayBounds.reduced(studio_ui::px(norma::core::space::s12), studio_ui::px(norma::core::space::s8));
    auto topText = plot.removeFromTop(studio_ui::px(norma::core::font::lineHeight::xs));

    const float cutoffHz = knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 2400.0f;
    g.setColour(NormaLookAndFeel::colour(t.accent_text));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawText(StudioFilterPlugin::getModeNames()[p->getCurrentMode()] + "  "
                   + StudioFilterPlugin::getSlopeNames()[p->getCurrentSlope()],
               topText, juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.drawText("Cutoff " + studio_ui::formatFrequencyHz(cutoffHz), topText, juce::Justification::centredRight);

    plot.removeFromTop(studio_ui::px(norma::core::space::s4));
    const float x0 = static_cast<float>(plot.getX());
    const float y0 = static_cast<float>(plot.getY());
    const float w = static_cast<float>(plot.getWidth());
    const float h = static_cast<float>(plot.getHeight());

    // Reference 0 dB line (-24 dB bottom .. +18 dB top)
    auto dbToY = [&](float db) {
        const float norm = (std::clamp(db, -24.0f, 18.0f) + 24.0f) / 42.0f;
        return y0 + h * (1.0f - norm);
    };
    const float zeroY = dbToY(0.0f);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawHorizontalLine(static_cast<int>(std::lround(zeroY)), x0, x0 + w);

    // The response curve is cached by mode, slope, cutoff, resonance and the plot rect.
    const float resonance = knobs[1].parameter != nullptr ? knobs[1].parameter->getCurrentValue() : 0.0f;
    const float curveValues[] {
        static_cast<float>(p->getCurrentMode()), static_cast<float>(p->getCurrentSlope()),
        cutoffHz, resonance, x0, y0, w, h
    };
    const auto curveKey = displayKey(curveValues, 8, 27u);

    if (! hasCachedFilterCurve || curveKey != filterCurveKey) {
        filterCurvePath.clear();
        filterFillPath.clear();

        const int steps = 80;
        for (int i = 0; i <= steps; ++i) {
            const float frac = static_cast<float>(i) / static_cast<float>(steps);
            const float hz = 20.0f * std::pow(1000.0f, frac);
            const float db = p->evaluateMagnitudeDb(hz);
            const float pxX = x0 + frac * w;
            const float pxY = dbToY(db);
            if (i == 0) {
                filterCurvePath.startNewSubPath(pxX, pxY);
                filterFillPath.startNewSubPath(pxX, zeroY);
                filterFillPath.lineTo(pxX, pxY);
            } else {
                filterCurvePath.lineTo(pxX, pxY);
                filterFillPath.lineTo(pxX, pxY);
            }
        }
        filterFillPath.lineTo(x0 + w, zeroY);
        filterFillPath.closeSubPath();

        filterCurveKey = curveKey;
        hasCachedFilterCurve = true;
        ++pluginViewCounters().filterPathBuilds;
        pluginViewCounters().filterEvaluations += steps + 1;
    }

    g.setColour(NormaLookAndFeel::colour(d.fxPill).withAlpha(0.28f));
    g.fillPath(filterFillPath);
    g.setColour(NormaLookAndFeel::colour(t.accent_fill));
    g.strokePath(filterCurvePath, juce::PathStrokeType(norma::core::border::width * 1.6f));
}

//==============================================================================
// StudioDriveEditorView
//==============================================================================

StudioDriveEditorView::StudioDriveEditorView(StudioDrivePlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : drivePlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Studio Drive", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    const auto modes = StudioDrivePlugin::getModeNames();
    for (std::size_t i = 0; i < modeButtons.size(); ++i) {
        auto& btn = modeButtons[i];
        btn.setButtonText(modes[static_cast<int>(i)]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < modeButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = drivePlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Change Drive Mode");
                if (auto param = studio_ui::findParamById(*p, "mode"))
                    param->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    auto refresh = [this] { repaint(displayBounds); };
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[0], "drive", "Drive", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[1], "toneHz", "Tone", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[2], "lowCutHz", "Low Cut", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[3], "outputDb", "Output", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[4], "mix", "Mix", updatingControls, refresh);

    setSize(studio_ui::px(norma::core::space::s48 * 11.0f),
            studio_ui::px(norma::core::space::s48 * 7.0f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(kUiRefreshHz);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

StudioDriveEditorView::~StudioDriveEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void StudioDriveEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void StudioDriveEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    for (auto& k : knobs)
        studio_ui::applyStudioKnobTheme(k, laf);
    syncFromPlugin();
}

void StudioDriveEditorView::syncFromPlugin()
{
    auto* p = drivePlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    const int mode = p->getCurrentMode();
    for (std::size_t i = 0; i < modeButtons.size(); ++i)
        studio_ui::styleTogglePill(modeButtons[i], laf, static_cast<int>(i) == mode,
                                   laf.theme().accent_fill, laf.theme().accent_onFill);

    for (auto& k : knobs)
        studio_ui::syncStudioKnob(k);

    updatingControls = false;
}

void StudioDriveEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void StudioDriveEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = drivePlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const float fresh = std::clamp(p->getDriveActivity(), 0.0f, 1.0f);
    smoothedActivity = fresh >= smoothedActivity ? fresh : std::max(0.0f, smoothedActivity * 0.85f);
    if (smoothedActivity < 0.002f)
        smoothedActivity = 0.0f;
    const int mode = p->getCurrentMode();

    const float modeValue[] { static_cast<float>(mode) };
    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(modeValue, 1, 7u));
    const auto paramsChanged = ! hasParamKey || paramKey != lastParamKey;
    if (paramsChanged) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }

    const float values[] { smoothedActivity };
    auto key = displayKey(values, 1, 7u);
    key = (key ^ paramKey) * 1099511628211ull;

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;

    // An activity-only tick repaints the meter bar; a mode or knob change repaints the plot.
    requestBuiltInEditorRepaint(*this,
                                paramsChanged || driveMeterBounds.isEmpty()
                                    ? displayBounds
                                    : driveMeterBounds);
}

void StudioDriveEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap6);

    modeRowBounds = area.removeFromTop(ctrlSm);
    auto mRow = modeRowBounds;
    const int btnW = std::max(1, mRow.getWidth() / static_cast<int>(modeButtons.size()));
    for (std::size_t i = 0; i < modeButtons.size(); ++i) {
        auto cell = (i + 1 == modeButtons.size()) ? mRow : mRow.removeFromLeft(btnW);
        modeButtons[i].setBounds(cell);
    }

    area.removeFromTop(gap8);
    displayBounds = area.removeFromTop(studio_ui::px(norma::core::space::s48 * 2.2f));
    auto meterArea = displayBounds.reduced(studio_ui::px(norma::core::space::s12),
                                           studio_ui::px(norma::core::space::s8));
    driveMeterBounds = meterArea.removeFromRight(studio_ui::px(norma::core::space::s24));
    area.removeFromTop(gap8);
    controlsCardBounds = area;
    studio_ui::layoutKnobGrid(knobs, controlsCardBounds.reduced(gap8, gap8), 5, 1);
}

void StudioDriveEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, displayBounds, controlsCardBounds);
    auto* p = drivePlugin.get();
    if (p == nullptr || displayBounds.isEmpty())
        return;

    const auto clip = g.getClipBounds();
    if (! clip.intersects(displayBounds))
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    auto plot = displayBounds.reduced(studio_ui::px(norma::core::space::s12), studio_ui::px(norma::core::space::s8));
    auto meterCol = plot.removeFromRight(studio_ui::px(norma::core::space::s24));
    plot.removeFromRight(studio_ui::px(norma::core::space::s12));

    if (clip.intersects(plot)) {
        auto topText = plot.removeFromTop(studio_ui::px(norma::core::font::lineHeight::xs));
        const int mode = p->getCurrentMode();
        const float drivePct = knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 28.0f;

        // The two labels are formatted only when the mode or the shown percentage changes.
        const float labelValues[] { static_cast<float>(mode), static_cast<float>(juce::roundToInt(drivePct)) };
        const auto labelKey = displayKey(labelValues, 2, 28u);
        if (! hasCachedDriveText || labelKey != driveTextKey) {
            driveModeText = StudioDrivePlugin::getModeNames()[mode] + " Transfer Curve";
            drivePercentText = "Drive " + juce::String(juce::roundToInt(drivePct)) + "%";
            driveTextKey = labelKey;
            hasCachedDriveText = true;
            pluginViewCounters().driveStringBuilds += 2;
        }

        g.setColour(NormaLookAndFeel::colour(t.accent_text));
        g.setFont(laf.makeFont(norma::core::text::label, true));
        g.drawText(driveModeText, topText, juce::Justification::centredLeft);
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.drawText(drivePercentText, topText, juce::Justification::centredRight);

        plot.removeFromTop(studio_ui::px(norma::core::space::s4));
        const float x0 = static_cast<float>(plot.getX());
        const float y0 = static_cast<float>(plot.getY());
        const float w = static_cast<float>(plot.getWidth());
        const float h = static_cast<float>(plot.getHeight());

        // Center crosshairs + linear diagonal reference
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawHorizontalLine(static_cast<int>(std::lround(y0 + h * 0.5f)), x0, x0 + w);
        g.drawLine(x0, y0 + h, x0 + w, y0, norma::core::border::width);

        // The shaper curve is cached by mode, drive and the plot rect.
        const float driveNorm = std::clamp(drivePct * 0.01f, 0.0f, 1.0f);
        const float shaperValues[] { static_cast<float>(mode), driveNorm, x0, y0, w, h };
        const auto shaperKey = displayKey(shaperValues, 6, 29u);

        if (! hasCachedShaperPath || shaperKey != shaperPathKey) {
            shaperPath.clear();
            const int steps = 64;
            for (int i = 0; i <= steps; ++i) {
                const float frac = static_cast<float>(i) / static_cast<float>(steps);
                const float xIn = frac * 2.0f - 1.0f;
                const float yOut = std::clamp(StudioDrivePlugin::transferSample(mode, driveNorm, xIn), -1.0f, 1.0f);
                const float pxX = x0 + frac * w;
                const float pxY = y0 + (1.0f - (yOut * 0.5f + 0.5f)) * h;
                if (i == 0)
                    shaperPath.startNewSubPath(pxX, pxY);
                else
                    shaperPath.lineTo(pxX, pxY);
            }

            shaperPathKey = shaperKey;
            hasCachedShaperPath = true;
            ++pluginViewCounters().drivePathBuilds;
        }

        g.setColour(NormaLookAndFeel::colour(t.accent_fill));
        g.strokePath(shaperPath, juce::PathStrokeType(norma::core::border::width * 1.8f));
    }

    // Activity bar on right
    if (clip.intersects(meterCol)) {
        const std::uint32_t actCol = smoothedActivity > 0.8f ? d.meterClip : (smoothedActivity > 0.45f ? d.meterWarn : t.accent_fill);
        drawStudioMeterBar(g, laf, meterCol, smoothedActivity, actCol);
    }
}

//==============================================================================
// MasterLimiterEditorView
//==============================================================================

MasterLimiterEditorView::MasterLimiterEditorView(MasterLimiterPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : limiterPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(
          plugin,
          lookAndFeel,
          "Master Limiter",
          [this] { syncFromPlugin(); repaint(); },
          [this] {
              if (auto* p = limiterPlugin.get()) {
                  studio_ui::beginGestureTransaction(p, "Reset Master Limiter");
                  p->setParams(MasterLimiterPlugin::Params {});
                  syncFromPlugin();
                  repaint();
              }
          })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    struct Spec {
        const char* title;
        double minV;
        double maxV;
        double step;
        double defV;
        std::function<juce::String(double)> fmt;
        std::function<void(MasterLimiterPlugin*, float)> apply;
    };

    const std::array<Spec, 3> specs {{
        { "Ceiling", -24.0, 0.0, 0.1, -1.0,
          [](double v) { return studio_ui::formatSignedDb(static_cast<float>(v)); },
          [](MasterLimiterPlugin* p, float v) { p->setCeilingDb(v); } },
        { "Lookahead", 1.0, 5.0, 0.1, 2.0,
          [](double v) { return juce::String(v, 1) + " ms"; },
          [](MasterLimiterPlugin* p, float v) { p->setLookaheadMs(v); } },
        { "Release", 10.0, 1000.0, 1.0, 80.0,
          [](double v) { return juce::String(juce::roundToInt(v)) + " ms"; },
          [](MasterLimiterPlugin* p, float v) { p->setReleaseMs(v); } }
    }};

    for (std::size_t i = 0; i < knobs.size(); ++i) {
        auto& slot = knobs[i];
        const auto& s = specs[i];
        slot.title.setText(s.title, juce::dontSendNotification);
        slot.title.setFont(laf.makeFont(norma::core::text::label));
        slot.title.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(slot.title);

        slot.readout.setFont(laf.makeFont(norma::core::text::label, true));
        slot.readout.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(slot.readout);

        slot.slider = std::make_unique<KantusKnob>(laf);
        slot.slider->setRange(s.minV, s.maxV, s.step);
        slot.slider->setDoubleClickReturnValue(true, s.defV);
        slot.slider->setWantsKeyboardFocus(true);
        slot.slider->setValueFormatter(s.fmt);
        slot.slider->onDragStart = [this] { studio_ui::beginGestureTransaction(limiterPlugin.get(), "Adjust Master Limiter"); };
        slot.slider->onValueChange = [this, i, fmt = s.fmt, applyFn = s.apply] {
            if (updatingControls)
                return;
            if (auto* p = limiterPlugin.get()) {
                const double val = knobs[i].slider->getValue();
                applyFn(p, static_cast<float>(val));
                knobs[i].readout.setText(fmt(val), juce::dontSendNotification);
                requestBuiltInEditorRepaint(*this, meterCardBounds);
            }
        };
        addAndMakeVisible(*slot.slider);
    }

    setSize(studio_ui::px(norma::core::space::s48 * 9.5f),
            studio_ui::px(norma::core::space::s48 * 6.5f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(kUiRefreshHz);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

MasterLimiterEditorView::~MasterLimiterEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void MasterLimiterEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void MasterLimiterEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    const auto& t = laf.theme();
    for (auto& k : knobs) {
        k.title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
        k.readout.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
        if (k.slider != nullptr) {
            k.slider->setColour(juce::Slider::rotarySliderFillColourId, NormaLookAndFeel::colour(t.accent_fill));
            k.slider->setColour(juce::Slider::rotarySliderOutlineColourId, NormaLookAndFeel::colour(t.surface_sunken));
            k.slider->setColour(juce::Slider::thumbColourId, NormaLookAndFeel::colour(t.accent_text));
        }
    }
}

void MasterLimiterEditorView::syncFromPlugin()
{
    auto* p = limiterPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    const float vals[3] { p->getCeilingDb(), p->getLookaheadMs(), p->getReleaseMs() };
    const juce::String texts[3] {
        studio_ui::formatSignedDb(vals[0]),
        juce::String(vals[1], 1) + " ms",
        juce::String(juce::roundToInt(vals[2])) + " ms"
    };
    for (std::size_t i = 0; i < knobs.size(); ++i) {
        if (knobs[i].slider != nullptr && !knobs[i].slider->isMouseButtonDown())
            knobs[i].slider->setValue(vals[i], juce::dontSendNotification);
        knobs[i].readout.setText(texts[i], juce::dontSendNotification);
    }
    updatingControls = false;
}

void MasterLimiterEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void MasterLimiterEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = limiterPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const float freshGr = std::clamp(p->getGainReductionDb(), 0.0f, 24.0f);
    smoothedGrDb = freshGr >= smoothedGrDb ? freshGr : std::max(0.0f, smoothedGrDb - 0.5f);

    const float paramValues[] { p->getCeilingDb(), p->getLookaheadMs(), p->getReleaseMs() };
    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(paramValues, 3, 80u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }

    const float values[] { smoothedGrDb };
    const auto key = displayKey(values, 1, 8u);

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;
    requestBuiltInEditorRepaint(*this, meterCardBounds);
}

void MasterLimiterEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int rowH = studio_ui::px(norma::core::size::row);
    const int labelH = studio_ui::px(norma::core::font::lineHeight::xs);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap8);

    meterCardBounds = area.removeFromRight(studio_ui::px(norma::core::space::s48 * 2.2f));
    area.removeFromRight(gap8);
    controlsCardBounds = area;

    auto inner = controlsCardBounds.reduced(gap8);
    const int cellW = std::max(1, (inner.getWidth() - gap8 * 2) / 3);
    for (int i = 0; i < 3; ++i) {
        auto cell = (i == 2) ? inner : inner.removeFromLeft(cellW);
        if (i < 2)
            inner.removeFromLeft(gap8);
        knobs[static_cast<std::size_t>(i)].title.setBounds(cell.removeFromTop(labelH));
        knobs[static_cast<std::size_t>(i)].readout.setBounds(cell.removeFromBottom(labelH));
        if (knobs[static_cast<std::size_t>(i)].slider != nullptr)
            knobs[static_cast<std::size_t>(i)].slider->setBounds(cell.reduced(studio_ui::px(norma::core::space::s4), 0));
    }
}

void MasterLimiterEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, meterCardBounds, controlsCardBounds);
    auto* p = limiterPlugin.get();
    if (p == nullptr || meterCardBounds.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    auto inner = meterCardBounds.reduced(studio_ui::px(norma::core::space::s8));
    auto topLabel = inner.removeFromTop(studio_ui::px(norma::core::font::lineHeight::xs));
    auto bottomVal = inner.removeFromBottom(studio_ui::px(norma::core::font::lineHeight::xs));
    inner.removeFromTop(studio_ui::px(norma::core::space::s4));
    inner.removeFromBottom(studio_ui::px(norma::core::space::s4));

    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawText("Gain Reduction", topLabel, juce::Justification::centred);

    auto barArea = inner.withSizeKeepingCentre(studio_ui::px(norma::core::space::s24), inner.getHeight());
    const float grNorm = std::clamp(smoothedGrDb / 24.0f, 0.0f, 1.0f);
    const std::uint32_t barCol = smoothedGrDb > 8.0f ? d.meterClip : (smoothedGrDb > 3.0f ? d.meterWarn : d.meterSafe);

    const auto rf = barArea.toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_base));
    g.fillRoundedRectangle(rf, norma::core::radius::xs);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(rf.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::xs, norma::core::border::width);
    if (grNorm > 0.004f) {
        auto fill = rf.reduced(norma::core::border::width * 1.5f);
        fill.setHeight(fill.getHeight() * grNorm);
        g.setColour(NormaLookAndFeel::colour(barCol));
        g.fillRoundedRectangle(fill, norma::core::radius::xs * 0.5f);
    }

    // The readout string is formatted only when the displayed tenth changes.
    const int grTenths = static_cast<int>(std::lround(smoothedGrDb * 10.0f));
    if (! grTextValid || grTenths != lastGrTenths) {
        grText = "-" + juce::String(smoothedGrDb, 1) + " dB";
        lastGrTenths = grTenths;
        grTextValid = true;
        ++pluginViewCounters().limiterGrStringBuilds;
    }

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.drawText(grText, bottomVal, juce::Justification::centred);
}

//==============================================================================
// DeEsserEditorView
//==============================================================================

DeEsserEditorView::DeEsserEditorView(te::Plugin& plugin, NormaLookAndFeel& lookAndFeel)
    : pluginRef(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "De-Esser", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    essVoxButton.setClickingTogglesState(true);
    essVoxButton.setWantsKeyboardFocus(true);
    essVoxButton.onClick = [this] {
        if (auto* p = pluginRef.get()) {
            studio_ui::beginGestureTransaction(p, "Toggle De-Esser Target");
            if (auto sense = studio_ui::findParamById(*p, "sense"))
                sense->setNormalisedParameter(essVoxButton.getToggleState() ? 1.0f : 0.0f,
                                              juce::sendNotificationSync);
            syncFromPlugin();
            repaint();
        }
    };
    addAndMakeVisible(essVoxButton);

    auto refresh = [this] { repaint(displayBounds); };
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[0], "intense", "Intensity", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[1], "sharp", "Sharpness", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[2], "depth", "Depth", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[3], "filter", "Frequency", updatingControls, refresh);

    setSize(studio_ui::px(norma::core::space::s48 * 10.0f),
            studio_ui::px(norma::core::space::s48 * 6.5f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(15);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

DeEsserEditorView::~DeEsserEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void DeEsserEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void DeEsserEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    for (auto& k : knobs)
        studio_ui::applyStudioKnobTheme(k, laf);
    syncFromPlugin();
}

void DeEsserEditorView::syncFromPlugin()
{
    auto* p = pluginRef.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    bool vox = false;
    if (auto sense = studio_ui::findParamById(*p, "sense"))
        vox = sense->getCurrentNormalisedValue() >= 0.5f;
    essVoxButton.setButtonText(vox ? "Target: Vox (Broad)" : "Target: Ess (Focused)");
    studio_ui::styleTogglePill(essVoxButton, laf, vox, laf.theme().accent_fill, laf.theme().accent_onFill);

    for (auto& k : knobs)
        studio_ui::syncStudioKnob(k);

    updatingControls = false;
}

void DeEsserEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void DeEsserEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = pluginRef.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(nullptr, 0, 90u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }

    const float values[] {
        knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentNormalisedValue() : 0.4f,
        knobs[1].parameter != nullptr ? knobs[1].parameter->getCurrentNormalisedValue() : 0.5f,
        knobs[2].parameter != nullptr ? knobs[2].parameter->getCurrentNormalisedValue() : 0.0f,
        knobs[3].parameter != nullptr ? knobs[3].parameter->getCurrentNormalisedValue() : 0.55f
    };
    const auto key = displayKey(values, 4, 9u);

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;
    requestBuiltInEditorRepaint(*this, displayBounds);
}

void DeEsserEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap6);

    essVoxButton.setBounds(area.removeFromTop(ctrlSm).removeFromLeft(studio_ui::px(norma::core::space::s48 * 3.8f)));
    area.removeFromTop(gap8);
    displayBounds = area.removeFromTop(studio_ui::px(norma::core::space::s48 * 1.8f));
    area.removeFromTop(gap8);
    controlsCardBounds = area;
    studio_ui::layoutKnobGrid(knobs, controlsCardBounds.reduced(gap8, gap8), 4, 1);
}

void DeEsserEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, displayBounds, controlsCardBounds);
    auto* p = pluginRef.get();
    if (p == nullptr || displayBounds.isEmpty())
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    auto plot = displayBounds.reduced(studio_ui::px(norma::core::space::s12), studio_ui::px(norma::core::space::s8));
    auto topText = plot.removeFromTop(studio_ui::px(norma::core::font::lineHeight::xs));

    const float intense = knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentNormalisedValue() : 0.4f;
    const float sharp = knobs[1].parameter != nullptr ? knobs[1].parameter->getCurrentNormalisedValue() : 0.5f;
    const float filterPos = knobs[3].parameter != nullptr ? knobs[3].parameter->getCurrentNormalisedValue() : 0.55f;

    g.setColour(NormaLookAndFeel::colour(t.accent_text));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawText("Sibilance Detection Band", topText, juce::Justification::centredLeft);

    plot.removeFromTop(studio_ui::px(norma::core::space::s4));
    const float x0 = static_cast<float>(plot.getX());
    const float yTop = static_cast<float>(plot.getY()) + static_cast<float>(studio_ui::px(norma::core::space::s4));
    const float w = static_cast<float>(plot.getWidth());
    const float minH = static_cast<float>(studio_ui::px(norma::core::space::s8));
    const float h = std::max(minH, static_cast<float>(plot.getHeight()) - minH);

    const float center = 0.25f + filterPos * 0.65f;
    const float width = 0.24f - sharp * 0.16f;

    // The sibilance curve is cached by the knob values and the plot rect.
    const float curveValues[] { intense, sharp, filterPos, x0, yTop, w, h };
    const auto curveKey = displayKey(curveValues, 7, 30u);

    if (! hasCachedSibilancePath || curveKey != sibilancePathKey) {
        sibilancePath.clear();
        const int steps = 56;
        for (int i = 0; i <= steps; ++i) {
            const float frac = static_cast<float>(i) / static_cast<float>(steps);
            const float dist = (frac - center) / std::max(0.03f, width);
            const float dip = intense * std::exp(-dist * dist * 2.5f);
            const float pxX = x0 + frac * w;
            const float pxY = yTop + dip * h * 0.85f;
            if (i == 0)
                sibilancePath.startNewSubPath(pxX, pxY);
            else
                sibilancePath.lineTo(pxX, pxY);
        }

        sibilancePathKey = curveKey;
        hasCachedSibilancePath = true;
        ++pluginViewCounters().deEsserPathBuilds;
    }

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawHorizontalLine(static_cast<int>(std::lround(yTop)), x0, x0 + w);
    g.setColour(NormaLookAndFeel::colour(d.monitor));
    g.strokePath(sibilancePath, juce::PathStrokeType(norma::core::border::width * 1.6f));
}

//==============================================================================
// PitchShiftEditorView
//==============================================================================

PitchShiftEditorView::PitchShiftEditorView(te::PitchShiftPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : pitchPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Pitch Shift", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    static constexpr const char* kLabels[5] { "-12 st", "-1 st", "0 st", "+1 st", "+12 st" };
    static constexpr float kSteps[5] { -12.0f, -1.0f, 0.0f, 1.0f, 12.0f };
    for (std::size_t i = 0; i < stepButtons.size(); ++i) {
        auto& btn = stepButtons[i];
        btn.setButtonText(kLabels[i]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < stepButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, val = kSteps[i]] {
            if (val == 0.0f) {
                setSemitones(0.0f);
                return;
            }
            const float cur = knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 0.0f;
            setSemitones(std::clamp(cur + val, -24.0f, 24.0f));
        };
        addAndMakeVisible(btn);
    }

    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[0], "semitones up", "Pitch",
                               updatingControls, [this] { repaint(readoutBounds); });

    setSize(studio_ui::px(norma::core::space::s48 * 8.5f),
            studio_ui::px(norma::core::space::s48 * 6.0f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(15);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

PitchShiftEditorView::~PitchShiftEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void PitchShiftEditorView::setSemitones(float value)
{
    if (auto* p = pitchPlugin.get()) {
        studio_ui::beginGestureTransaction(p, "Adjust Pitch Shift");
        if (auto param = studio_ui::findParamById(*p, "semitones up"))
            param->setParameter(value, juce::sendNotificationSync);
        syncFromPlugin();
        repaint();
    }
}

void PitchShiftEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void PitchShiftEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    studio_ui::applyStudioKnobTheme(knobs[0], laf);
    syncFromPlugin();
}

void PitchShiftEditorView::syncFromPlugin()
{
    auto* p = pitchPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;
    const float cur = knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 0.0f;
    for (std::size_t i = 0; i < stepButtons.size(); ++i)
        studio_ui::styleTogglePill(stepButtons[i], laf, i == 2 && std::abs(cur) < 0.05f,
                                   laf.theme().accent_fill, laf.theme().accent_onFill);
    studio_ui::syncStudioKnob(knobs[0]);
    updatingControls = false;
}

void PitchShiftEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void PitchShiftEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = pitchPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(nullptr, 0, 100u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }

    const float values[] {
        knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 0.0f
    };
    const auto key = displayKey(values, 1, 10u);

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;
    requestBuiltInEditorRepaint(*this, readoutBounds);
}

void PitchShiftEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap6);

    auto stepRow = area.removeFromTop(ctrlSm);
    const int btnW = std::max(1, stepRow.getWidth() / static_cast<int>(stepButtons.size()));
    for (std::size_t i = 0; i < stepButtons.size(); ++i) {
        auto cell = (i + 1 == stepButtons.size()) ? stepRow : stepRow.removeFromLeft(btnW);
        stepButtons[i].setBounds(cell);
    }

    area.removeFromTop(gap8);
    readoutBounds = area.removeFromLeft(area.getWidth() / 2);
    area.removeFromLeft(gap8);
    controlsCardBounds = area;
    studio_ui::layoutKnobGrid(knobs, controlsCardBounds.reduced(gap8, gap8), 1, 1);
}

void PitchShiftEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, readoutBounds, controlsCardBounds);
    auto* p = pitchPlugin.get();
    if (p == nullptr || readoutBounds.isEmpty())
        return;

    const auto& t = laf.theme();
    const float st = knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 0.0f;
    const juce::String sign = st > 0.05f ? "+" : "";
    auto box = readoutBounds.reduced(studio_ui::px(norma::core::space::s12));

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawText("Transpose Shift", box.removeFromTop(studio_ui::px(norma::core::font::lineHeight::xs)),
               juce::Justification::centred);

    g.setColour(NormaLookAndFeel::colour(std::abs(st) < 0.05f ? t.text_primary : t.accent_text));
    g.setFont(laf.makeFont(norma::core::text::title, true));
    g.drawText(sign + juce::String(st, 1) + " st", box, juce::Justification::centred);
}

//==============================================================================
// StudioMeterEditorView
//==============================================================================

StudioMeterEditorView::StudioMeterEditorView(StudioMeterPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : meterPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(
          plugin,
          lookAndFeel,
          "Studio Meter",
          [this] { syncFromPlugin(); repaint(); },
          [this] {
              if (auto* p = meterPlugin.get()) {
                  p->resetHold();
                  repaint();
              }
          },
          "Clear")
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    const auto targets = StudioMeterPlugin::getTargetNames();
    for (std::size_t i = 0; i < targetButtons.size(); ++i) {
        auto& btn = targetButtons[i];
        btn.setButtonText(targets[static_cast<int>(i)]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < targetButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = meterPlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Change Loudness Target");
                if (auto param = studio_ui::findParamById(*p, "target"))
                    param->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    resetPeakBtn.setWantsKeyboardFocus(true);
    resetPeakBtn.onClick = [this] {
        if (auto* p = meterPlugin.get()) {
            p->resetHold();
            requestBuiltInEditorRepaint(*this, displayBounds);
        }
    };
    addAndMakeVisible(resetPeakBtn);

    setSize(studio_ui::px(norma::core::space::s48 * 10.5f),
            studio_ui::px(norma::core::space::s48 * 7.0f));
    syncFromPlugin();
    resized();
    startTimerHz(kUiRefreshHz);

    // Seed the display key so the first idle timer tick already matches the first frame.
    timerCallback();
}

StudioMeterEditorView::~StudioMeterEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void StudioMeterEditorView::lookAndFeelChanged()
{
    headerBar.applyThemeColours();
    syncFromPlugin();
    repaint();
}

void StudioMeterEditorView::syncFromPlugin()
{
    auto* p = meterPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    const int targetIdx = p->getTargetPresetIndex();
    for (std::size_t i = 0; i < targetButtons.size(); ++i)
        studio_ui::styleTogglePill(targetButtons[i], laf, static_cast<int>(i) == targetIdx,
                                   laf.theme().accent_fill, laf.theme().accent_onFill);
}

bool StudioMeterEditorView::refreshDisplayStrings(float momentaryLufs, float shortTermLufs,
                                                   float maxPeakDb, float correlation)
{
    bool changed = false;
    const auto formatLufs = [](float v) {
        return v <= -90.0f ? juce::String("--.- LUFS") : juce::String(v, 1) + " LUFS";
    };

    const std::array<int, 4> keys {
        static_cast<int>(std::lround(momentaryLufs * 10.0f)),
        static_cast<int>(std::lround(shortTermLufs * 10.0f)),
        maxPeakDb <= -90.0f ? -100000 : static_cast<int>(std::lround(maxPeakDb * 10.0f)),
        static_cast<int>(std::lround(correlation * 100.0f))
    };

    if (! meterTextValid[0] || keys[0] != meterTextKeys[0]) {
        momentaryLufsText = formatLufs(momentaryLufs);
        meterTextKeys[0] = keys[0];
        meterTextValid[0] = true;
        changed = true;
        ++pluginViewCounters().meterStringBuilds;
    }

    if (! meterTextValid[1] || keys[1] != meterTextKeys[1]) {
        shortTermLufsText = formatLufs(shortTermLufs);
        meterTextKeys[1] = keys[1];
        meterTextValid[1] = true;
        changed = true;
        ++pluginViewCounters().meterStringBuilds;
    }

    if (! meterTextValid[2] || keys[2] != meterTextKeys[2]) {
        truePeakText = maxPeakDb <= -90.0f ? juce::String("--.- dBFS")
                                           : studio_ui::formatSignedDb(maxPeakDb);
        meterTextKeys[2] = keys[2];
        meterTextValid[2] = true;
        changed = true;
        ++pluginViewCounters().meterStringBuilds;
    }

    if (! meterTextValid[3] || keys[3] != meterTextKeys[3]) {
        correlationText = juce::String(correlation, 2);
        meterTextKeys[3] = keys[3];
        meterTextValid[3] = true;
        changed = true;
        ++pluginViewCounters().meterStringBuilds;
    }

    return changed;
}

void StudioMeterEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void StudioMeterEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = meterPlugin.get();

    if (p == nullptr) {
        stopTimer();
        return;
    }

    const float targetValue[] { p->getTargetLufsDb() };
    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(targetValue, 1, 110u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }

    const auto snap = p->getSnapshot();
    const bool textChanged = refreshDisplayStrings(snap.momentaryLufs, snap.shortTermLufs,
                                                    snap.maxPeakDb, snap.correlation);
    const float values[] {
        snap.peakLeftDb, snap.peakRightDb, snap.rmsLeftDb, snap.rmsRightDb,
        snap.momentaryLufs, snap.shortTermLufs, snap.correlation, snap.maxPeakDb,
        p->getTargetLufsDb()
    };
    const auto key = displayKey(values, 9, 11u);

    if (key == lastDisplayKey)
        return;

    lastDisplayKey = key;

    const std::array<float, 4> levels {
        snap.peakLeftDb, snap.peakRightDb, snap.rmsLeftDb, snap.rmsRightDb
    };
    bool levelsChanged = ! meterLevelsValid;
    for (std::size_t i = 0; i < levels.size() && ! levelsChanged; ++i)
        levelsChanged = levels[i] != lastMeterLevels[i];
    lastMeterLevels = levels;
    meterLevelsValid = true;

    if (textChanged || meterCardsBounds.isEmpty())
        requestBuiltInEditorRepaint(*this,
                                    meterCardsBounds.isEmpty() ? displayBounds : meterCardsBounds);
    if (levelsChanged || meterBarsBounds.isEmpty())
        requestBuiltInEditorRepaint(*this,
                                    meterBarsBounds.isEmpty() ? displayBounds : meterBarsBounds);
    if (! textChanged && ! levelsChanged)
        requestBuiltInEditorRepaint(*this, displayBounds);
}

void StudioMeterEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap6);

    targetRowBounds = area.removeFromTop(ctrlSm);
    auto tRow = targetRowBounds;
    resetPeakBtn.setBounds(tRow.removeFromRight(studio_ui::px(norma::core::space::s48 * 2.2f)));
    tRow.removeFromRight(gap8);
    const int btnW = std::max(1, tRow.getWidth() / static_cast<int>(targetButtons.size()));
    for (std::size_t i = 0; i < targetButtons.size(); ++i) {
        auto cell = (i + 1 == targetButtons.size()) ? tRow : tRow.removeFromLeft(btnW);
        targetButtons[i].setBounds(cell);
    }

    area.removeFromTop(gap8);
    displayBounds = area;

    auto inner = displayBounds.reduced(studio_ui::px(norma::core::space::s12));
    meterBarsBounds = inner.removeFromLeft(inner.getWidth() * 44 / 100);
    inner.removeFromLeft(studio_ui::px(norma::core::space::s16));
    meterCardsBounds = inner;
}

void StudioMeterEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, displayBounds, {});
    auto* p = meterPlugin.get();
    if (p == nullptr || displayBounds.isEmpty())
        return;

    const auto clip = g.getClipBounds();
    const bool paintBars = clip.intersects(meterBarsBounds);
    const bool paintCards = clip.intersects(meterCardsBounds);
    if (! paintBars && ! paintCards)
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto snap = p->getSnapshot();
    const float targetLufs = p->getTargetLufsDb();
    if (paintCards)
        refreshDisplayStrings(snap.momentaryLufs, snap.shortTermLufs, snap.maxPeakDb, snap.correlation);

    auto inner = displayBounds.reduced(studio_ui::px(norma::core::space::s12));
    auto barsArea = inner.removeFromLeft(inner.getWidth() * 44 / 100);
    inner.removeFromLeft(studio_ui::px(norma::core::space::s16));

    auto normDb = [](float db) {
        return std::clamp((db + 60.0f) / 60.0f, 0.0f, 1.0f);
    };
    auto colForDb = [&](float db) -> std::uint32_t {
        if (db > -1.0f) return d.meterClip;
        if (db > -9.0f) return d.meterWarn;
        return d.meterSafe;
    };

    if (paintBars) {
        const int barW = studio_ui::px(norma::core::space::s24);
        const int barGap = studio_ui::px(norma::core::space::s8);
        auto labelsBottom = barsArea.removeFromBottom(studio_ui::px(norma::core::font::lineHeight::xs));
        barsArea.removeFromBottom(studio_ui::px(norma::core::space::s4));

        const float levels[4] { snap.peakLeftDb, snap.peakRightDb, snap.rmsLeftDb, snap.rmsRightDb };
        const char* barNames[4] { "Pk L", "Pk R", "RMS L", "RMS R" };
        for (int i = 0; i < 4; ++i) {
            auto col = barsArea.removeFromLeft(barW);
            auto lbl = labelsBottom.removeFromLeft(barW);
            drawStudioMeterBar(g, laf, col, normDb(levels[i]), i < 2 ? colForDb(levels[i]) : t.accent_fill);
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::label));
            g.drawText(barNames[i], lbl, juce::Justification::centred);
            barsArea.removeFromLeft(barGap);
            labelsBottom.removeFromLeft(barGap);
        }
    }

    if (! paintCards)
        return;

    // Right cards: LUFS & Phase Correlation
    auto drawCard = [&](juce::Rectangle<int> b, const juce::String& title, const juce::String& val, std::uint32_t col) {
        const auto rf = b.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_base));
        g.fillRoundedRectangle(rf, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(rf.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::sm, norma::core::border::width);
        auto c = b.reduced(studio_ui::px(norma::core::space::s8), studio_ui::px(norma::core::space::s4));
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText(title, c.removeFromTop(studio_ui::px(norma::core::font::lineHeight::xs)),
                   juce::Justification::centredLeft);
        g.setColour(NormaLookAndFeel::colour(col));
        g.setFont(laf.makeFont(norma::core::text::heading, true));
        g.drawText(val, c, juce::Justification::centredLeft);
    };

    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int cardH = (inner.getHeight() - gap8 * 3) / 4;

    const auto lufsCol = [&](float v) {
        if (v <= -90.0f) return t.text_tertiary;
        return std::abs(v - targetLufs) <= 2.0f ? d.meterSafe : (v > targetLufs + 2.0f ? d.meterWarn : t.text_primary);
    };

    drawCard(inner.removeFromTop(cardH), "Momentary LUFS", momentaryLufsText, lufsCol(snap.momentaryLufs));
    inner.removeFromTop(gap8);
    drawCard(inner.removeFromTop(cardH), "Short-Term LUFS", shortTermLufsText, lufsCol(snap.shortTermLufs));
    inner.removeFromTop(gap8);
    drawCard(inner.removeFromTop(cardH), "True Peak Hold", truePeakText, colForDb(snap.maxPeakDb));
    inner.removeFromTop(gap8);

    // Correlation bar
    auto corrCard = inner;
    const auto crf = corrCard.toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_base));
    g.fillRoundedRectangle(crf, norma::core::radius::sm);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(crf.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::sm, norma::core::border::width);
    auto ci = corrCard.reduced(studio_ui::px(norma::core::space::s8), studio_ui::px(norma::core::space::s4));
    auto cTop = ci.removeFromTop(studio_ui::px(norma::core::font::lineHeight::xs));
    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawText("Phase Correlation", cTop, juce::Justification::centredLeft);
    g.setColour(NormaLookAndFeel::colour(snap.correlation < 0.0f ? d.meterClip : t.text_primary));
    g.drawText(correlationText, cTop, juce::Justification::centredRight);

    auto barRect = ci.withSizeKeepingCentre(ci.getWidth(), studio_ui::px(norma::core::space::s8)).toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(barRect, norma::core::radius::xs);
    const float midX = barRect.getCentreX();
    const float endX = midX + std::clamp(snap.correlation, -1.0f, 1.0f) * (barRect.getWidth() * 0.5f);
    g.setColour(NormaLookAndFeel::colour(snap.correlation < 0.0f ? d.meterClip : d.meterSafe));
    g.fillRoundedRectangle(juce::Rectangle<float>::leftTopRightBottom(
        std::min(midX, endX), barRect.getY(), std::max(midX, endX), barRect.getBottom()), norma::core::radius::xs);
}

//==============================================================================
// TestOscillatorEditorView
//==============================================================================

TestOscillatorEditorView::TestOscillatorEditorView(StudioOscillatorPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : oscPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Test Oscillator", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    tonePowerButton.setClickingTogglesState(true);
    tonePowerButton.setWantsKeyboardFocus(true);
    tonePowerButton.onClick = [this] {
        if (auto* p = oscPlugin.get()) {
            studio_ui::beginGestureTransaction(p, "Toggle Oscillator Tone");
            if (auto param = studio_ui::findParamById(*p, "toneEnabled"))
                param->setParameter(tonePowerButton.getToggleState() ? 1.0f : 0.0f, juce::sendNotificationSync);
            syncFromPlugin();
            repaint();
        }
    };
    addAndMakeVisible(tonePowerButton);

    const auto waves = StudioOscillatorPlugin::getWaveformNames();
    for (std::size_t i = 0; i < waveButtons.size(); ++i) {
        auto& btn = waveButtons[i];
        btn.setButtonText(waves[static_cast<int>(i)]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < waveButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = oscPlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Change Oscillator Waveform");
                if (auto param = studio_ui::findParamById(*p, "waveform"))
                    param->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    static constexpr const char* kFreqLabels[4] { "100 Hz", "440 Hz", "1 kHz", "10 kHz" };
    static constexpr float kFreqHz[4] { 100.0f, 440.0f, 1000.0f, 10000.0f };
    for (std::size_t i = 0; i < quickFreqButtons.size(); ++i) {
        auto& btn = quickFreqButtons[i];
        btn.setButtonText(kFreqLabels[i]);
        btn.setWantsKeyboardFocus(true);
        btn.onClick = [this, hz = kFreqHz[i]] {
            if (auto* p = oscPlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Set Test Frequency");
                if (auto param = studio_ui::findParamById(*p, "frequencyHz"))
                    param->setParameter(hz, juce::sendNotificationSync);
                syncFromPlugin();
                repaint();
            }
        };
        addAndMakeVisible(btn);
    }

    auto refresh = [this] { repaint(); };
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[0], "frequencyHz", "Frequency", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[1], "levelDb", "Level", updatingControls, refresh);

    setSize(studio_ui::px(norma::core::space::s48 * 10.0f),
            studio_ui::px(norma::core::space::s48 * 6.5f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(15);
}

TestOscillatorEditorView::~TestOscillatorEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void TestOscillatorEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void TestOscillatorEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    for (auto& k : knobs)
        studio_ui::applyStudioKnobTheme(k, laf);
    syncFromPlugin();
}

void TestOscillatorEditorView::syncFromPlugin()
{
    auto* p = oscPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const bool toneOn = p->isToneGenerating();
    tonePowerButton.setButtonText(toneOn ? "Tone: ON (Generating)" : "Tone: OFF (Muted)");
    studio_ui::styleTogglePill(tonePowerButton, laf, toneOn, d.meterClip, t.solid_onFill);

    const int wave = p->getCurrentWaveform();
    for (std::size_t i = 0; i < waveButtons.size(); ++i)
        studio_ui::styleTogglePill(waveButtons[i], laf, static_cast<int>(i) == wave, t.accent_fill, t.accent_onFill);

    const float curHz = knobs[0].parameter != nullptr ? knobs[0].parameter->getCurrentValue() : 1000.0f;
    static constexpr float kFreqHz[4] { 100.0f, 440.0f, 1000.0f, 10000.0f };
    for (std::size_t i = 0; i < quickFreqButtons.size(); ++i)
        studio_ui::styleTogglePill(quickFreqButtons[i], laf, std::abs(curHz - kFreqHz[i]) < 1.0f,
                                   t.accent_fill, t.accent_onFill);

    const bool tonal = wave < StudioOscillatorPlugin::kWavePink;
    if (knobs[0].slider != nullptr)
        knobs[0].slider->setEnabled(tonal);

    for (auto& k : knobs)
        studio_ui::syncStudioKnob(k);

    updatingControls = false;
}

void TestOscillatorEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void TestOscillatorEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = oscPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(nullptr, 0, 120u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }
}

void TestOscillatorEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap8);

    safetyRowBounds = area.removeFromTop(ctrlSm);
    tonePowerButton.setBounds(safetyRowBounds);
    area.removeFromTop(gap6);

    waveRowBounds = area.removeFromTop(ctrlSm);
    auto wRow = waveRowBounds;
    const int wBtnW = std::max(1, wRow.getWidth() / static_cast<int>(waveButtons.size()));
    for (std::size_t i = 0; i < waveButtons.size(); ++i) {
        auto cell = (i + 1 == waveButtons.size()) ? wRow : wRow.removeFromLeft(wBtnW);
        waveButtons[i].setBounds(cell);
    }
    area.removeFromTop(gap6);

    quickFreqRowBounds = area.removeFromTop(ctrlSm);
    auto qRow = quickFreqRowBounds;
    const int qBtnW = std::max(1, (qRow.getWidth() - gap6 * 3) / 4);
    for (std::size_t i = 0; i < quickFreqButtons.size(); ++i) {
        auto cell = (i + 1 == quickFreqButtons.size()) ? qRow : qRow.removeFromLeft(qBtnW);
        quickFreqButtons[i].setBounds(cell);
        if (i + 1 < quickFreqButtons.size())
            qRow.removeFromLeft(gap6);
    }

    area.removeFromTop(gap8);
    controlsCardBounds = area;
    studio_ui::layoutKnobGrid(knobs, controlsCardBounds.reduced(gap8, gap8), 2, 1);
}

void TestOscillatorEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, {}, controlsCardBounds);
}

//==============================================================================
// ArpeggiatorEditorView
//==============================================================================

ArpeggiatorEditorView::ArpeggiatorEditorView(KantusArpeggiatorPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : arpPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Arpeggiator", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    static constexpr const char* kModes[6] { "Up", "Down", "Up/Down", "Played", "Random", "Chord" };    for (std::size_t i = 0; i < modeButtons.size(); ++i) {
        auto& btn = modeButtons[i];
        btn.setButtonText(kModes[i]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < modeButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] {
            if (auto* p = arpPlugin.get()) {
                studio_ui::beginGestureTransaction(p, "Change Arp Mode");
                if (auto param = studio_ui::findParamById(*p, "mode"))
                    param->setParameter(static_cast<float>(i), juce::sendNotificationSync);
                syncFromPlugin();
            }
        };
        addAndMakeVisible(btn);
    }

    const auto rates = KantusArpeggiatorPlugin::getRateNames();
    for (int i = 0; i < rates.size(); ++i)
        rateBox.addItem(rates[i], i + 1);
    rateBox.setWantsKeyboardFocus(true);
    rateBox.onChange = [this] {
        if (updatingControls)
            return;
        if (auto* p = arpPlugin.get()) {
            const int idx = rateBox.getSelectedId() - 1;
            if (idx >= 0) {
                studio_ui::beginGestureTransaction(p, "Change Arp Rate");
                if (auto param = studio_ui::findParamById(*p, "rate"))
                    param->setParameter(static_cast<float>(idx), juce::sendNotificationSync);
                syncFromPlugin();
            }
        }
    };
    addAndMakeVisible(rateBox);

    latchButton.setClickingTogglesState(true);
    latchButton.setWantsKeyboardFocus(true);
    latchButton.onClick = [this] {
        if (auto* p = arpPlugin.get()) {
            studio_ui::beginGestureTransaction(p, "Toggle Arp Latch");
            if (auto param = studio_ui::findParamById(*p, "latch"))
                param->setParameter(latchButton.getToggleState() ? 1.0f : 0.0f, juce::sendNotificationSync);
            syncFromPlugin();
        }
    };
    addAndMakeVisible(latchButton);

    // Velocity mode sits with the fixed velocity control: As Played keeps the input
    // velocity, Fixed sends the fixed velocity knob value.
    const auto velocityModes = KantusArpeggiatorPlugin::getVelocityModeNames();
    for (int i = 0; i < velocityModes.size(); ++i)
        velocityModeBox.addItem(velocityModes[i], i + 1);
    velocityModeBox.setWantsKeyboardFocus(true);
    velocityModeBox.setTooltip("Velocity mode");
    velocityModeBox.onChange = [this] {
        if (updatingControls)
            return;

        if (auto* p = arpPlugin.get()) {
            const int idx = velocityModeBox.getSelectedId() - 1;

            if (idx >= 0) {
                studio_ui::beginGestureTransaction(p, "Change Arp Velocity Mode");
                if (auto param = studio_ui::findParamById(*p, "velocityMode"))
                    param->setParameter(static_cast<float>(idx), juce::sendNotificationSync);
                syncFromPlugin();
            }
        }
    };
    addAndMakeVisible(velocityModeBox);

    panicButton.setWantsKeyboardFocus(true);
    panicButton.setTooltip("Release every latched note and clear scheduled note offs");
    panicButton.onClick = [this] {
        if (auto* p = arpPlugin.get()) {
            p->midiPanic();
            syncFromPlugin();
            repaint();
        }
    };
    addAndMakeVisible(panicButton);

    auto refresh = [this] { repaint(); };
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[0], "octaveRange", "Octaves", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[1], "gatePct", "Gate", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[2], "swingPct", "Swing", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[3], "fixedVelocity", "Velocity", updatingControls, refresh);

    setSize(studio_ui::px(norma::core::space::s48 * 10.5f),
            studio_ui::px(norma::core::space::s48 * 5.8f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(15);
}

ArpeggiatorEditorView::~ArpeggiatorEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void ArpeggiatorEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void ArpeggiatorEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    for (auto& k : knobs)
        studio_ui::applyStudioKnobTheme(k, laf);
    syncFromPlugin();
}

void ArpeggiatorEditorView::syncFromPlugin()
{
    auto* p = arpPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    int mode = 0;
    if (auto mp = studio_ui::findParamById(*p, "mode"))
        mode = std::clamp(juce::roundToInt(mp->getCurrentValue()), 0, 5);
    for (std::size_t i = 0; i < modeButtons.size(); ++i)
        studio_ui::styleTogglePill(modeButtons[i], laf, static_cast<int>(i) == mode,
                                   laf.theme().accent_fill, laf.theme().accent_onFill);

    if (auto rp = studio_ui::findParamById(*p, "rate"))
        rateBox.setSelectedId(std::clamp(juce::roundToInt(rp->getCurrentValue()), 0, 10) + 1, juce::dontSendNotification);

    bool latched = false;
    if (auto lp = studio_ui::findParamById(*p, "latch"))
        latched = lp->getCurrentValue() >= 0.5f;
    studio_ui::styleTogglePill(latchButton, laf, latched, laf.theme().accent_fill, laf.theme().accent_onFill);

    int velocityMode = 0;
    if (auto vp = studio_ui::findParamById(*p, "velocityMode"))
        velocityMode = std::clamp(juce::roundToInt(vp->getCurrentValue()), 0, 1);
    velocityModeBox.setSelectedId(velocityMode + 1, juce::dontSendNotification);
    for (auto& k : knobs)
        studio_ui::syncStudioKnob(k);

    updatingControls = false;
}

void ArpeggiatorEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void ArpeggiatorEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = arpPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(nullptr, 0, 130u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }
}

void ArpeggiatorEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap6);

    modeRowBounds = area.removeFromTop(ctrlSm);
    auto mRow = modeRowBounds;
    latchButton.setBounds(mRow.removeFromRight(studio_ui::px(norma::core::space::s48 * 1.6f)));
    mRow.removeFromRight(gap6);
    rateBox.setBounds(mRow.removeFromRight(studio_ui::px(norma::core::space::s48 * 2.2f)));
    mRow.removeFromRight(gap8);

    const int btnW = std::max(1, mRow.getWidth() / static_cast<int>(modeButtons.size()));
    for (std::size_t i = 0; i < modeButtons.size(); ++i) {
        auto cell = (i + 1 == modeButtons.size()) ? mRow : mRow.removeFromLeft(btnW);
        modeButtons[i].setBounds(cell);
    }

    area.removeFromTop(gap8);
    controlsCardBounds = area;
    auto controls = controlsCardBounds.reduced(gap8, gap8);
    velocityRowBounds = controls.removeFromBottom(ctrlSm);
    controls.removeFromBottom(gap6);
    const int velocityW = juce::jmin(controls.getWidth() * 3 / 5,
                                    studio_ui::px(norma::core::space::s48 * 2.6f));
    velocityModeBox.setBounds(velocityRowBounds.removeFromLeft(velocityW));
    velocityRowBounds.removeFromLeft(gap6);
    panicButton.setBounds(velocityRowBounds.removeFromRight(studio_ui::px(norma::core::space::s48 * 1.8f)));
    studio_ui::layoutKnobGrid(knobs, controls, 4, 1);
}

void ArpeggiatorEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, {}, controlsCardBounds);
}

//==============================================================================
// ChordTriggerEditorView
//==============================================================================

ChordTriggerEditorView::ChordTriggerEditorView(KantusChordTriggerPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : chordPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "Chord Trigger", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    const auto voicings = KantusChordTriggerPlugin::getVoicingNames();
    for (int i = 0; i < voicings.size(); ++i)
        voicingBox.addItem(voicings[i], i + 1);
    voicingBox.setWantsKeyboardFocus(true);
    voicingBox.onChange = [this] {
        if (updatingControls)
            return;
        if (auto* p = chordPlugin.get()) {
            const int idx = voicingBox.getSelectedId() - 1;
            if (idx >= 0) {
                studio_ui::beginGestureTransaction(p, "Change Chord Voicing");
                if (auto param = studio_ui::findParamById(*p, "voicing"))
                    param->setParameter(static_cast<float>(idx), juce::sendNotificationSync);
                syncFromPlugin();
            }
        }
    };
    addAndMakeVisible(voicingBox);

    populateRootBox(rootKeyBox);
    rootKeyBox.onChange = [this] {
        if (updatingControls)
            return;
        if (auto* p = chordPlugin.get()) {
            const int idx = rootKeyBox.getSelectedId() - 1;
            if (idx >= 0) {
                studio_ui::beginGestureTransaction(p, "Change Root Key");
                if (auto param = studio_ui::findParamById(*p, "rootKey"))
                    param->setParameter(static_cast<float>(idx), juce::sendNotificationSync);
                syncFromPlugin();
            }
        }
    };
    addAndMakeVisible(rootKeyBox);

    const auto spreads = KantusChordTriggerPlugin::getSpreadNames();
    for (int i = 0; i < spreads.size(); ++i)
        spreadBox.addItem(spreads[i], i + 1);
    spreadBox.setWantsKeyboardFocus(true);
    spreadBox.onChange = [this] {
        if (updatingControls)
            return;
        if (auto* p = chordPlugin.get()) {
            const int idx = spreadBox.getSelectedId() - 1;
            if (idx >= 0) {
                studio_ui::beginGestureTransaction(p, "Change Voicing Spread");
                if (auto param = studio_ui::findParamById(*p, "spread"))
                    param->setParameter(static_cast<float>(idx), juce::sendNotificationSync);
                syncFromPlugin();
            }
        }
    };
    addAndMakeVisible(spreadBox);

    smartDiatonicButton.setClickingTogglesState(true);
    smartDiatonicButton.setWantsKeyboardFocus(true);
    smartDiatonicButton.onClick = [this] {
        if (auto* p = chordPlugin.get()) {
            studio_ui::beginGestureTransaction(p, "Toggle Smart Diatonic");
            if (auto param = studio_ui::findParamById(*p, "smartDiatonic"))
                param->setParameter(smartDiatonicButton.getToggleState() ? 1.0f : 0.0f, juce::sendNotificationSync);
            syncFromPlugin();
        }
    };
    addAndMakeVisible(smartDiatonicButton);

    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[0], "strumMs", "Strum", updatingControls, [this] { repaint(); });

    setSize(studio_ui::px(norma::core::space::s48 * 9.5f),
            studio_ui::px(norma::core::space::s48 * 5.2f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(15);
}

ChordTriggerEditorView::~ChordTriggerEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void ChordTriggerEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void ChordTriggerEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    studio_ui::applyStudioKnobTheme(knobs[0], laf);
    syncFromPlugin();
}

void ChordTriggerEditorView::syncFromPlugin()
{
    auto* p = chordPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    if (auto vp = studio_ui::findParamById(*p, "voicing"))
        voicingBox.setSelectedId(std::clamp(juce::roundToInt(vp->getCurrentValue()), 0, 12) + 1, juce::dontSendNotification);
    if (auto rp = studio_ui::findParamById(*p, "rootKey"))
        rootKeyBox.setSelectedId(std::clamp(juce::roundToInt(rp->getCurrentValue()), 0, 11) + 1, juce::dontSendNotification);
    if (auto sp = studio_ui::findParamById(*p, "spread"))
        spreadBox.setSelectedId(std::clamp(juce::roundToInt(sp->getCurrentValue()), 0, 2) + 1, juce::dontSendNotification);

    bool dia = false;
    if (auto dp = studio_ui::findParamById(*p, "smartDiatonic"))
        dia = dp->getCurrentValue() >= 0.5f;
    studio_ui::styleTogglePill(smartDiatonicButton, laf, dia, laf.theme().accent_fill, laf.theme().accent_onFill);

    studio_ui::syncStudioKnob(knobs[0]);
    updatingControls = false;
}

void ChordTriggerEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void ChordTriggerEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = chordPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(nullptr, 0, 140u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }
}

void ChordTriggerEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap8);

    topCardBounds = area.removeFromLeft(area.getWidth() * 62 / 100);
    area.removeFromLeft(gap8);
    controlsCardBounds = area;

    auto tInner = topCardBounds.reduced(gap8);
    voicingBox.setBounds(tInner.removeFromTop(ctrlSm));
    tInner.removeFromTop(gap6);
    auto row2 = tInner.removeFromTop(ctrlSm);
    rootKeyBox.setBounds(row2.removeFromLeft(row2.getWidth() / 2 - gap6 / 2));
    row2.removeFromLeft(gap6);
    spreadBox.setBounds(row2);
    tInner.removeFromTop(gap6);
    smartDiatonicButton.setBounds(tInner.removeFromTop(ctrlSm));

    studio_ui::layoutKnobGrid(knobs, controlsCardBounds.reduced(gap8, gap8), 1, 1);
}

void ChordTriggerEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, topCardBounds, controlsCardBounds);
}

//==============================================================================
// MidiTransposerEditorView
//==============================================================================

MidiTransposerEditorView::MidiTransposerEditorView(KantusMidiTransposerPlugin& plugin, NormaLookAndFeel& lookAndFeel)
    : transPlugin(&plugin),
      laf(lookAndFeel),
      headerBar(plugin, lookAndFeel, "MIDI Transposer", [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);

    const auto scales = KantusMidiTransposerPlugin::getScaleNames();
    for (int i = 0; i < scales.size(); ++i)
        scaleBox.addItem(scales[i], i + 1);
    scaleBox.setWantsKeyboardFocus(true);
    scaleBox.onChange = [this] {
        if (updatingControls)
            return;
        if (auto* p = transPlugin.get()) {
            const int idx = scaleBox.getSelectedId() - 1;
            if (idx >= 0) {
                studio_ui::beginGestureTransaction(p, "Change Scale Snap");
                if (auto param = studio_ui::findParamById(*p, "scaleSnap"))
                    param->setParameter(static_cast<float>(idx), juce::sendNotificationSync);
                syncFromPlugin();
            }
        }
    };
    addAndMakeVisible(scaleBox);

    populateRootBox(rootKeyBox);
    rootKeyBox.onChange = [this] {
        if (updatingControls)
            return;
        if (auto* p = transPlugin.get()) {
            const int idx = rootKeyBox.getSelectedId() - 1;
            if (idx >= 0) {
                studio_ui::beginGestureTransaction(p, "Change Root Key");
                if (auto param = studio_ui::findParamById(*p, "rootKey"))
                    param->setParameter(static_cast<float>(idx), juce::sendNotificationSync);
                syncFromPlugin();
            }
        }
    };
    addAndMakeVisible(rootKeyBox);

    auto refresh = [this] { repaint(); };
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[0], "semitones", "Semitones", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[1], "velMin", "Vel Min", updatingControls, refresh);
    studio_ui::setupStudioKnob(*this, laf, plugin, knobs[2], "velMax", "Vel Max", updatingControls, refresh);

    setSize(studio_ui::px(norma::core::space::s48 * 9.5f),
            studio_ui::px(norma::core::space::s48 * 5.5f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(15);
}

MidiTransposerEditorView::~MidiTransposerEditorView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void MidiTransposerEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void MidiTransposerEditorView::applyThemeColours()
{
    headerBar.applyThemeColours();
    for (auto& k : knobs)
        studio_ui::applyStudioKnobTheme(k, laf);
    syncFromPlugin();
}

void MidiTransposerEditorView::syncFromPlugin()
{
    auto* p = transPlugin.get();
    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    if (auto sp = studio_ui::findParamById(*p, "scaleSnap"))
        scaleBox.setSelectedId(std::clamp(juce::roundToInt(sp->getCurrentValue()), 0, 6) + 1, juce::dontSendNotification);
    if (auto rp = studio_ui::findParamById(*p, "rootKey"))
        rootKeyBox.setSelectedId(std::clamp(juce::roundToInt(rp->getCurrentValue()), 0, 11) + 1, juce::dontSendNotification);

    for (auto& k : knobs)
        studio_ui::syncStudioKnob(k);

    updatingControls = false;
}

void MidiTransposerEditorView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void MidiTransposerEditorView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = transPlugin.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(nullptr, 0, 150u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }
}

void MidiTransposerEditorView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap6);

    topCardBounds = area.removeFromTop(ctrlSm + gap8 * 2);
    auto tInner = topCardBounds.reduced(gap8);
    scaleBox.setBounds(tInner.removeFromLeft(tInner.getWidth() * 64 / 100));
    tInner.removeFromLeft(gap6);
    rootKeyBox.setBounds(tInner);

    area.removeFromTop(gap8);
    controlsCardBounds = area;
    studio_ui::layoutKnobGrid(knobs, controlsCardBounds.reduced(gap8, gap8), 3, 1);
}

void MidiTransposerEditorView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, topCardBounds, controlsCardBounds);
}

//==============================================================================
// MidiUtilityPanelView
//==============================================================================

MidiUtilityPanelView::MidiUtilityPanelView(te::Plugin& plugin,
                                           NormaLookAndFeel& lookAndFeel,
                                           juce::String summary,
                                           std::vector<ComboSpec> combos,
                                           std::vector<KnobSpec> knobSpecs)
    : pluginRef(&plugin),
      laf(lookAndFeel),
      summaryText(std::move(summary)),
      headerBar(plugin, lookAndFeel, plugin.getName(), [this] { syncFromPlugin(); repaint(); })
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(headerBar);
    addAndMakeVisible(summaryLabel);

    summaryLabel.setText(summaryText, juce::dontSendNotification);
    summaryLabel.setJustificationType(juce::Justification::centredLeft);

    comboCount = juce::jmin(static_cast<int>(combos.size()), kMaxCombos);

    for (int i = 0; i < comboCount; ++i) {
        const auto& spec = combos[static_cast<std::size_t>(i)];
        comboParamIds[static_cast<std::size_t>(i)] = spec.paramId;

        auto& title = comboTitles[static_cast<std::size_t>(i)];
        title.setText(spec.label, juce::dontSendNotification);
        title.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(title);

        auto& box = comboBoxes[static_cast<std::size_t>(i)];
        for (int item = 0; item < spec.items.size(); ++item)
            box.addItem(spec.items[item], item + 1);
        box.setWantsKeyboardFocus(true);
        box.setTooltip(spec.label);
        box.onChange = [this, i] {
            if (updatingControls)
                return;

            if (auto* p = pluginRef.get()) {
                const int index = comboBoxes[static_cast<std::size_t>(i)].getSelectedId() - 1;

                if (index >= 0) {
                    studio_ui::beginGestureTransaction(p, "Change " + comboTitles[static_cast<std::size_t>(i)].getText());
                    if (auto param = studio_ui::findParamById(*p, comboParamIds[static_cast<std::size_t>(i)]))
                        param->setParameter(static_cast<float>(index), juce::sendNotificationSync);
                    syncFromPlugin();
                }
            }
        };
        addAndMakeVisible(box);
    }

    knobCount = juce::jmin(static_cast<int>(knobSpecs.size()), kMaxKnobs);
    auto refresh = [this] { repaint(); };

    for (int i = 0; i < knobCount; ++i) {
        const auto& spec = knobSpecs[static_cast<std::size_t>(i)];
        knobParamIds[static_cast<std::size_t>(i)] = spec.paramId;
        studio_ui::setupStudioKnob(*this, laf, plugin, knobs[static_cast<std::size_t>(i)],
                                   spec.paramId, spec.label, updatingControls, refresh);
    }

    setSize(studio_ui::px(norma::core::space::s48 * 11.0f),
            studio_ui::px(norma::core::space::s48 * 6.2f));
    applyThemeColours();
    syncFromPlugin();
    resized();
    startTimerHz(15);
}

MidiUtilityPanelView::~MidiUtilityPanelView()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void MidiUtilityPanelView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void MidiUtilityPanelView::applyThemeColours()
{
    headerBar.applyThemeColours();
    summaryLabel.setColour(juce::Label::textColourId,
                           NormaLookAndFeel::colour(laf.theme().text_secondary));
    summaryLabel.setFont(laf.makeFont(norma::core::text::label));

    for (int i = 0; i < comboCount; ++i) {
        comboTitles[static_cast<std::size_t>(i)].setColour(
            juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_secondary));
        comboTitles[static_cast<std::size_t>(i)].setFont(laf.makeFont(norma::core::text::label));
    }

    for (int i = 0; i < knobCount; ++i)
        studio_ui::applyStudioKnobTheme(knobs[static_cast<std::size_t>(i)], laf);

    syncFromPlugin();
}

void MidiUtilityPanelView::syncFromPlugin()
{
    auto* p = pluginRef.get();

    if (p == nullptr)
        return;

    headerBar.refreshFromPlugin();
    updatingControls = true;

    for (int i = 0; i < comboCount; ++i) {
        if (auto param = studio_ui::findParamById(*p, comboParamIds[static_cast<std::size_t>(i)])) {
            const int index = juce::jlimit(0, juce::jmax(0, comboBoxes[static_cast<std::size_t>(i)].getNumItems() - 1),
                                           juce::roundToInt(param->getCurrentValue()));
            comboBoxes[static_cast<std::size_t>(i)].setSelectedId(index + 1, juce::dontSendNotification);
        }
    }

    for (int i = 0; i < knobCount; ++i)
        studio_ui::syncStudioKnob(knobs[static_cast<std::size_t>(i)]);

    updatingControls = false;
}

void MidiUtilityPanelView::visibilityChanged()
{
    if (isVisible()) {
        hasParamKey = false;
        syncFromPlugin();
        repaint();
    }
}

void MidiUtilityPanelView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    auto* p = pluginRef.get();
    if (p == nullptr) {
        stopTimer();
        return;
    }

    const auto paramKey = foldPluginParamsIntoKey(p, displayKey(nullptr, 0, 160u));
    if (! hasParamKey || paramKey != lastParamKey) {
        lastParamKey = paramKey;
        hasParamKey = true;
        syncFromPlugin();
    }
}

void MidiUtilityPanelView::resized()
{
    const int pad = studio_ui::px(norma::core::space::s12);
    const int gap6 = studio_ui::px(norma::core::space::s6);
    const int gap8 = studio_ui::px(norma::core::space::s8);
    const int ctrlSm = studio_ui::px(norma::core::size::controlSm);
    const int rowH = studio_ui::px(norma::core::size::row);
    const int labelH = studio_ui::px(norma::core::font::lineHeight::xs);

    auto area = getLocalBounds().reduced(pad);
    headerBar.setBounds(area.removeFromTop(rowH));
    area.removeFromTop(gap6);
    summaryLabel.setBounds(area.removeFromTop(labelH));
    area.removeFromTop(gap6);

    if (comboCount > 0) {
        combosRowBounds = area.removeFromTop(labelH + gap6 + ctrlSm);
        auto comboRow = combosRowBounds;
        auto titleRow = comboRow.removeFromTop(labelH);
        comboRow.removeFromTop(gap6);

        const int cellW = std::max(1, (comboRow.getWidth() - gap8 * (comboCount - 1)) / comboCount);

        for (int i = 0; i < comboCount; ++i) {
            auto cell = comboRow.removeFromLeft(cellW);
            comboTitles[static_cast<std::size_t>(i)].setBounds(titleRow.removeFromLeft(cellW));
            comboBoxes[static_cast<std::size_t>(i)].setBounds(cell);

            if (i + 1 < comboCount) {
                comboRow.removeFromLeft(gap8);
                titleRow.removeFromLeft(gap8);
            }
        }

        area.removeFromTop(gap8);
    }

    controlsCardBounds = area;
    auto inner = controlsCardBounds.reduced(gap8, gap8);

    if (knobCount > 0) {
        // layoutKnobGrid needs the full array; park unused cells at a zero size.
        studio_ui::layoutKnobGrid(knobs, inner, knobCount, 1);
    }
}

void MidiUtilityPanelView::paint(juce::Graphics& g)
{
    noteBuiltInEditorPaint();
    studio_ui::paintEditorChromeSurface(g, laf, {}, controlsCardBounds);
}

} // namespace kantus
