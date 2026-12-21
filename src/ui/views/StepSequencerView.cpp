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

void StepSequencerView::setStepSelectedCallback(StepSelected callback)
{
    stepSelected = std::move(callback);
}

void StepSequencerView::setRowChangedCallback(RowChanged callback)
{
    rowChanged = std::move(callback);
}

void StepSequencerView::setSelectedCell(int row, int step)
{
    selectedRow = juce::jlimit(0, PatternRegion::kRowCount - 1, row);
    selectedStep = juce::jlimit(0, PatternRegion::kStepCount - 1, step);
    repaint();
    if (stepSelected)
        stepSelected(selectedRow, selectedStep);
}

void StepSequencerView::setPlayheadStep(int step)
{
    if (step == playheadStep)
        return;

    const int oldStep = playheadStep;
    playheadStep = step;

    const auto layout = computeLayout();
    if (layout.stepWidth <= 0 || layout.rowHeight <= 0)
        return;

    auto colRect = [&](int s) -> juce::Rectangle<int> {
        if (s < 0 || s >= PatternRegion::kStepCount)
            return {};
        return { layout.grid.getX() + s * layout.stepWidth, layout.grid.getY(),
                 layout.stepWidth, layout.grid.getHeight() };
    };

    const auto oldRect = colRect(oldStep);
    const auto newRect = colRect(step);
    if (! oldRect.isEmpty())
        repaint(oldRect);
    if (! newRect.isEmpty())
        repaint(newRect);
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

    const auto clip = g.getClipBounds();
    const int divW = px(norma::core::border::width);
    const int dotSize = px(norma::core::space::s4);
    const int repeatW = px(norma::core::space::s2);
    const int labelPad = px(norma::core::space::s4);
    const auto metaFont = laf.makeFont(norma::core::text::label);

    if (clip.intersects(layout.gutter)) {
        g.setColour(NormaLookAndFeel::colour(theme.surface_chrome));
        g.fillRect(layout.gutter);
    }

    const int firstRow = std::max(0, (clip.getY() - layout.grid.getY()) / layout.rowHeight);
    const int lastRow = std::min(PatternRegion::kRowCount - 1,
                                 (clip.getBottom() - 1 - layout.grid.getY()) / layout.rowHeight);
    const int firstStep = std::max(0, (clip.getX() - layout.grid.getX()) / layout.stepWidth);
    const int lastStep = std::min(PatternRegion::kStepCount - 1,
                                  (clip.getRight() - 1 - layout.grid.getX()) / layout.stepWidth);

    const bool drawGutter = clip.intersects(layout.gutter);
    const bool drawGrid = clip.intersects(layout.grid);

    if (drawGutter || drawGrid) {
        g.setFont(metaFont);
        for (int row = firstRow; row <= lastRow; ++row) {
            const int y = layout.grid.getY() + row * layout.rowHeight;
            const auto& rowData = pattern.rows[static_cast<std::size_t>(row)];

            if (drawGutter) {
                auto label = juce::Rectangle<int>(layout.gutter.getX(), y, layout.gutter.getWidth(),
                                                  layout.rowHeight);
                g.setColour(NormaLookAndFeel::colour(row == selectedRow ? theme.text_primary
                                                                        : theme.text_secondary));
                const juce::String noteName = juce::MidiMessage::getMidiNoteName(
                    PatternRegion::defaultNoteForRow(row), true, true, 4);
                const juce::String rowLabel = (rowData.rate != "1/16" || rowData.length != 16)
                                                  ? (noteName + " " + rowData.rate)
                                                  : noteName;
                g.drawFittedText(rowLabel,
                                 label.reduced(labelPad, 0),
                                 juce::Justification::centredRight, 1);
            }

            if (! drawGrid)
                continue;

            for (int step = firstStep; step <= lastStep; ++step) {
                const auto cell = juce::Rectangle<int>(layout.grid.getX() + step * layout.stepWidth,
                                                       y, layout.stepWidth, layout.rowHeight).reduced(1);
                const auto& data = rowData.steps[static_cast<std::size_t>(step)];
                const bool inLength = step < rowData.length;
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
                        auto dot = cell.withSizeKeepingCentre(dotSize, dotSize);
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
                        g.fillRect(cell.getRight() - repeatW, cell.getY(),
                                   repeatW, cell.getHeight());
                    }
                }

                g.setColour(NormaLookAndFeel::colour(theme.line_divider));
                g.fillRect(cell.getRight(), cell.getY(), divW, cell.getHeight());

                if (row == selectedRow && step == selectedStep) {
                    g.setColour(NormaLookAndFeel::colour(theme.line_ring));
                    g.drawRect(cell, divW);
                }
            }

            g.setColour(NormaLookAndFeel::colour(theme.line_divider));
            g.fillRect(layout.grid.getX(), y + layout.rowHeight - divW,
                       layout.grid.getWidth(), divW);
        }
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
    const auto layout = computeLayout();
    if (layout.rowHeight <= 0 || layout.stepWidth <= 0)
        return;

    if (layout.gutter.contains(event.getPosition())) {
        const int row = juce::jlimit(0, PatternRegion::kRowCount - 1,
                                     (event.getPosition().y - layout.grid.getY()) / layout.rowHeight);
        setSelectedCell(row, selectedStep);
        if (event.mods.isPopupMenu())
            showRowMenu(row, event.getScreenPosition());
        return;
    }

    if (! layout.grid.contains(event.getPosition()))
        return;

    const int row = (event.getPosition().y - layout.grid.getY()) / layout.rowHeight;
    const int step = (event.getPosition().x - layout.grid.getX()) / layout.stepWidth;
    setSelectedCell(row, step);

    if (event.mods.isPopupMenu())
        return;

    if (event.mods.isShiftDown()) {
        auto current = pattern.rows[static_cast<std::size_t>(row)].steps[static_cast<std::size_t>(step)];
        if (!current.enabled) {
            current.enabled = true;
            setStep(row, step, current);
        }
        draggingVelocity = true;
        dragStartY = event.getPosition().y;
        dragStartVelocity = current.velocity;
        dragRow = row;
        dragStep = step;
        return;
    }

    toggleStepForTest(row, step);
}

void StepSequencerView::mouseDrag(const juce::MouseEvent& event)
{
    if (!draggingVelocity)
        return;

    auto& cell = pattern.rows[static_cast<std::size_t>(dragRow)]
                     .steps[static_cast<std::size_t>(dragStep)];
    const int velocity = juce::jlimit(PatternRegion::kMinVelocity, PatternRegion::kMaxVelocity,
                                      dragStartVelocity + (dragStartY - event.getPosition().y) / 2);

    if (cell.velocity == velocity && cell.enabled)
        return;

    // Preview the value in the cell at once, but send the command only on mouse up so a
    // drag is one model write and one undo step (U3-01).
    cell.enabled = true;
    cell.velocity = velocity;
    velocityCommitPending = true;

    lastVelocityRepaintArea = getStepBoundsForTest(dragRow, dragStep);
    ++velocityRepaintCount;
    if (! lastVelocityRepaintArea.isEmpty())
        repaint(lastVelocityRepaintArea);
}

void StepSequencerView::mouseUp(const juce::MouseEvent&)
{
    draggingVelocity = false;

    if (! velocityCommitPending)
        return;

    velocityCommitPending = false;
    const auto& cell = pattern.rows[static_cast<std::size_t>(dragRow)]
                           .steps[static_cast<std::size_t>(dragStep)];

    if (stepChanged)
        stepChanged(dragRow, dragStep, cell);

    if (! lastVelocityRepaintArea.isEmpty())
        repaint(lastVelocityRepaintArea);
}

void StepSequencerView::showRowMenu(int row, juce::Point<int> screenPos)
{
    const auto& current = pattern.rows[static_cast<std::size_t>(row)];
    juce::PopupMenu menu;
    juce::PopupMenu lenMenu;
    for (int len : { 4, 8, 12, 16, 32, 64 })
        lenMenu.addItem(100 + len, juce::String(len) + " steps", true, current.length == len);
    menu.addSubMenu("Row Length", lenMenu);

    juce::PopupMenu rateMenu;
    int rateIdx = 1;
    for (const char* rate : { "1/4", "1/8", "1/16", "1/32" })
        rateMenu.addItem(200 + rateIdx++, rate, true, current.rate == rate);
    menu.addSubMenu("Row Rate", rateMenu);

    juce::Component::SafePointer<StepSequencerView> safeThis(this);
    menu.showMenuAsync(
        juce::PopupMenu::Options().withTargetScreenArea({ screenPos.x, screenPos.y,
                                                          px(norma::core::border::width),
                                                          px(norma::core::border::width) }),
        [safeThis, row](int result) {
            if (safeThis == nullptr || result == 0)
                return;
            auto& self = *safeThis;
            auto& targetRow = self.pattern.rows[static_cast<std::size_t>(row)];
            if (result >= 100 && result < 200)
                targetRow.length = result - 100;
            else if (result >= 201 && result <= 204) {
                static constexpr const char* kRates[] = { "1/4", "1/8", "1/16", "1/32" };
                targetRow.rate = kRates[result - 201];
            }
            self.pattern = PatternRegion::normalised(self.pattern);
            if (self.rowChanged)
                self.rowChanged(row, targetRow.length, targetRow.rate);
            self.repaint();
        });
}

} // namespace kantus
