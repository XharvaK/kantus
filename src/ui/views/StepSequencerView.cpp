#include "ui/views/StepSequencerView.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

float gutterWidthPx() noexcept
{
    return norma::core::space::s48 + norma::core::space::s12;
}

juce::Colour stepColour(const norma::kantus::DawColors& daw, int velocity) noexcept
{
    const float norm = std::clamp(static_cast<float>(velocity - 1) / 126.0f, 0.0f, 1.0f);
    const auto soft = NormaLookAndFeel::colour(daw.velocity_soft);
    const auto mid = NormaLookAndFeel::colour(daw.velocity_mid);
    const auto peak = NormaLookAndFeel::colour(daw.velocity_peak);

    return norm < 0.5f ? soft.interpolatedWith(mid, norm * 2.0f)
                       : mid.interpolatedWith(peak, (norm - 0.5f) * 2.0f);
}

} // namespace

StepSequencerView::StepSequencerView(NormaLookAndFeel& lookAndFeel)
    : laf(lookAndFeel)
{
    setOpaque(true);
    setLookAndFeel(&laf);
}

StepSequencerView::~StepSequencerView()
{
    setLookAndFeel(nullptr);
}

void StepSequencerView::setPattern(const PatternRegion::Pattern& next)
{
    pattern = PatternRegion::normalised(next);
    repaint();
}

void StepSequencerView::setStepChangedCallback(StepChanged callback)
{
    stepChanged = std::move(callback);
}

void StepSequencerView::setPlayheadStep(int step)
{
    playheadStep = step;
    repaint();
}

StepSequencerView::Layout StepSequencerView::computeLayout() const
{
    Layout layout;
    auto area = getLocalBounds().reduced(px(norma::core::space::s8));

    if (area.isEmpty())
        return layout;

    layout.gutter = area.removeFromLeft(px(gutterWidthPx()));
    layout.grid = area;

    if (layout.grid.getHeight() < PatternRegion::kRowCount
        || layout.grid.getWidth() < PatternRegion::kStepCount)
        return layout;

    layout.rowHeight = layout.grid.getHeight() / PatternRegion::kRowCount;
    layout.stepWidth = layout.grid.getWidth() / PatternRegion::kStepCount;
    layout.grid = layout.grid.withSize(layout.stepWidth * PatternRegion::kStepCount,
                                       layout.rowHeight * PatternRegion::kRowCount);
    return layout;
}

juce::Rectangle<int> StepSequencerView::getStepBoundsForTest(int row, int step) const
{
    const auto layout = computeLayout();

    if (layout.rowHeight <= 0 || layout.stepWidth <= 0
        || row < 0 || row >= PatternRegion::kRowCount
        || step < 0 || step >= PatternRegion::kStepCount)
        return {};

    return { layout.grid.getX() + step * layout.stepWidth,
             layout.grid.getY() + row * layout.rowHeight,
             layout.stepWidth, layout.rowHeight };
}

void StepSequencerView::toggleStepForTest(int row, int step)
{
    if (row < 0 || row >= PatternRegion::kRowCount
        || step < 0 || step >= PatternRegion::kStepCount)
        return;

    auto next = pattern.rows[static_cast<std::size_t>(row)].steps[static_cast<std::size_t>(step)];
    next.enabled = ! next.enabled;
    setStep(row, step, next);
}

void StepSequencerView::setStep(int row, int step, PatternRegion::Step next)
{
    if (row < 0 || row >= PatternRegion::kRowCount
        || step < 0 || step >= PatternRegion::kStepCount)
        return;

    pattern.rows[static_cast<std::size_t>(row)].steps[static_cast<std::size_t>(step)] = next;

    if (stepChanged)
        stepChanged(row, step, next);

    repaint();
}

void StepSequencerView::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const auto& daw = laf.daw();
    const auto layout = computeLayout();

    g.fillAll(NormaLookAndFeel::colour(theme.surface_base));

    if (layout.rowHeight <= 0 || layout.stepWidth <= 0)
        return;

    g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
    g.fillRect(layout.gutter);

    for (int row = 0; row < PatternRegion::kRowCount; ++row) {
        const int y = layout.grid.getY() + row * layout.rowHeight;
        auto label = juce::Rectangle<int>(layout.gutter.getX(), y, layout.gutter.getWidth(),
                                          layout.rowHeight);
        g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.drawFittedText(juce::String(PatternRegion::defaultNoteForRow(row)),
                         label.reduced(px(norma::core::space::s4), 0),
                         juce::Justification::centredRight, 1);

        for (int step = 0; step < PatternRegion::kStepCount; ++step) {
            const auto cell = getStepBoundsForTest(row, step).reduced(1);
            const auto& data = pattern.rows[static_cast<std::size_t>(row)]
                                   .steps[static_cast<std::size_t>(step)];
            const bool inLength = step < pattern.rows[static_cast<std::size_t>(row)].length;
            const bool beatStart = step % 4 == 0;

            g.setColour(NormaLookAndFeel::colour(beatStart ? theme.surface_raised
                                                           : theme.surface_sunken));
            g.fillRect(cell);

            if (data.enabled && inLength) {
                const auto col = stepColour(daw, data.velocity);
                const int fillH = juce::jmax(2, static_cast<int>(std::lround(
                                                    static_cast<double>(cell.getHeight())
                                                    * std::clamp(static_cast<double>(data.gate),
                                                                 0.05, 1.0))));
                g.setColour(col);
                g.fillRect(cell.withTop(cell.getBottom() - fillH));

                if (data.probability < 100) {
                    g.setColour(NormaLookAndFeel::colour(theme.accent_text));
                    auto dot = cell.withSizeKeepingCentre(px(norma::core::space::s4),
                                                          px(norma::core::space::s4));
                    g.fillEllipse(dot.toFloat());
                }

                if (data.ratchet > 1) {
                    g.setColour(NormaLookAndFeel::colour(theme.surface_base));
                    const int ticks = std::min(data.ratchet - 1, 4);

                    for (int tick = 1; tick <= ticks; ++tick) {
                        const float tx = static_cast<float>(cell.getX())
                                         + static_cast<float>(cell.getWidth())
                                               * static_cast<float>(tick)
                                               / static_cast<float>(ticks + 1);
                        g.fillRect(tx, static_cast<float>(cell.getY()),
                                   static_cast<float>(norma::core::border::width),
                                   static_cast<float>(cell.getHeight()));
                    }
                }

                if (data.repeat > 0) {
                    g.setColour(NormaLookAndFeel::colour(theme.accent_fill));
                    g.fillRect(cell.getRight() - px(norma::core::space::s2), cell.getY(),
                               px(norma::core::space::s2), cell.getHeight());
                }
            }

            g.setColour(NormaLookAndFeel::colour(theme.line_divider));
            g.fillRect(cell.getRight(), cell.getY(), px(norma::core::border::width),
                       cell.getHeight());
        }

        g.setColour(NormaLookAndFeel::colour(theme.line_divider));
        g.fillRect(layout.grid.getX(), y + layout.rowHeight - px(norma::core::border::width),
                   layout.grid.getWidth(), px(norma::core::border::width));
    }

    if (playheadStep >= 0 && playheadStep < PatternRegion::kStepCount) {
        g.setColour(NormaLookAndFeel::colour(theme.accent_fill).withAlpha(0.18f));
        g.fillRect(layout.grid.getX() + playheadStep * layout.stepWidth, layout.grid.getY(),
                   layout.stepWidth, layout.grid.getHeight());
    }
}

void StepSequencerView::resized()
{
}

void StepSequencerView::mouseDown(const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
        return;

    const auto layout = computeLayout();

    if (layout.rowHeight <= 0 || layout.stepWidth <= 0
        || ! layout.grid.contains(event.getPosition()))
        return;

    const int row = (event.getPosition().y - layout.grid.getY()) / layout.rowHeight;
    const int step = (event.getPosition().x - layout.grid.getX()) / layout.stepWidth;

    toggleStepForTest(row, step);
}

} // namespace kantus
