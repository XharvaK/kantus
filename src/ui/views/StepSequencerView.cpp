#include "ui/views/StepSequencerView.h"

#include "ui/NoteNames.h"
#include "ui/TextFit.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr int kUsualVelocity = 96;
constexpr int kLoudnessStep = 8;
constexpr double kBeatEpsilon = 1.0e-6;
/** The quietest step still fills this much of its cell. */
constexpr float kLeastFill = 0.4f;
/** How strongly the repeats of a shorter row show. */
constexpr float kRepeatAlpha = 0.4f;
constexpr float kDarkerBeat = 0.35f;

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

int nameWidth() noexcept { return px(norma::core::space::s48 * 2.0f + norma::core::space::s16); }
int rulerHeight() noexcept { return px(norma::core::space::s20); }

juce::Colour stepColour(const norma::kantus::DawColors& daw, int velocity) noexcept
{
    const float norm = std::clamp(static_cast<float>(velocity - 1) / 126.0f, 0.0f, 1.0f);
    const auto soft = NormaLookAndFeel::colour(daw.velocity_soft);
    const auto mid = NormaLookAndFeel::colour(daw.velocity_mid);
    const auto peak = NormaLookAndFeel::colour(daw.velocity_peak);

    return norm < 0.5f ? soft.interpolatedWith(mid, norm * 2.0f)
                       : mid.interpolatedWith(peak, (norm - 0.5f) * 2.0f);
}

double stepBeatsOf(const PatternRegion::Row& row) { return PatternRegion::stepBeatsForRate(row.rate); }
double cycleBeatsOf(const PatternRegion::Row& row) { return stepBeatsOf(row) * row.length; }

} // namespace

StepSequencerView::StepSequencerView(NormaLookAndFeel& lookAndFeel)
    : laf(lookAndFeel)
{
    setComponentID("kantus.pattern.grid");
    setTitle("Step grid");
    setOpaque(true);
    setWantsKeyboardFocus(true);
    setLookAndFeel(&laf);
    pattern = PatternRegion::defaultPattern();
}

StepSequencerView::~StepSequencerView()
{
    setLookAndFeel(nullptr);
}

juce::Point<int> StepSequencerView::preferredSize() noexcept
{
    return { px(norma::core::space::s48 * 20.0f), px(norma::core::space::s48 * 9.0f) };
}

void StepSequencerView::setPattern(const PatternRegion::Pattern& next)
{
    const auto clean = PatternRegion::normalised(next);
    if (clean == pattern)
        return;

    pattern = clean;
    repaint();
}

void StepSequencerView::setStepChangedCallback(StepChanged callback) { stepChanged = std::move(callback); }
void StepSequencerView::setStepSelectedCallback(StepSelected callback) { stepSelected = std::move(callback); }

void StepSequencerView::setBeatsPerBar(double beats)
{
    beatsPerBar = juce::jmax(1.0, beats);
    repaint();
}

void StepSequencerView::setSelectedCell(int row, int step)
{
    selectedRow = juce::jlimit(0, PatternRegion::kRowCount - 1, row);
    selectedStep = juce::jlimit(0, PatternRegion::kStepCount - 1, step);
    repaint();
    if (stepSelected)
        stepSelected(selectedRow, selectedStep);
}

PatternRegion::Step& StepSequencerView::stepAt(int row, int step)
{
    return pattern.rows[static_cast<std::size_t>(row)].steps[static_cast<std::size_t>(step)];
}

//==============================================================================
std::vector<int> StepSequencerView::shownRows() const
{
    std::vector<int> rows;
    for (int r = 0; r < PatternRegion::kRowCount; ++r)
        if (pattern.rows[static_cast<std::size_t>(r)].note >= 0)
            rows.push_back(r);
    return rows;
}

int StepSequencerView::lineOf(int row) const
{
    const auto rows = shownRows();
    const auto found = std::find(rows.begin(), rows.end(), row);
    return found != rows.end() ? static_cast<int>(std::distance(rows.begin(), found)) : -1;
}

double StepSequencerView::getShownBeats() const
{
    double longest = beatsPerBar;
    for (const int r : shownRows())
        longest = juce::jmax(longest, cycleBeatsOf(pattern.rows[static_cast<std::size_t>(r)]));
    return std::ceil(longest / beatsPerBar - kBeatEpsilon) * beatsPerBar;
}

StepSequencerView::Layout StepSequencerView::computeLayout() const
{
    Layout layout;
    auto area = getLocalBounds();
    const int lines = static_cast<int>(shownRows().size());

    if (lines == 0 || area.getWidth() <= nameWidth() || area.getHeight() <= rulerHeight() + lines)
        return layout;

    layout.beats = getShownBeats();
    layout.ruler = area.removeFromTop(rulerHeight()).withTrimmedLeft(nameWidth());
    layout.rowHeight = juce::jmin(area.getHeight() / lines, px(norma::core::size::controlLg));
    area = area.removeFromTop(layout.rowHeight * lines);
    layout.names = area.removeFromLeft(nameWidth());
    layout.grid = area;
    layout.pixelsPerBeat = static_cast<double>(area.getWidth()) / layout.beats;
    return layout;
}

juce::Rectangle<int> StepSequencerView::boundsOf(const Layout& layout, const Cell& cell) const
{
    const int line = lineOf(cell.row);
    if (line < 0 || layout.rowHeight <= 0)
        return {};

    const auto& row = pattern.rows[static_cast<std::size_t>(cell.row)];
    const double start = cell.repeat * cycleBeatsOf(row) + cell.step * stepBeatsOf(row);
    if (cell.step < 0 || cell.step >= row.length || start >= layout.beats - kBeatEpsilon)
        return {};

    const auto xAt = [&](double beat) { return layout.grid.getX() + juce::roundToInt(juce::jmin(beat, layout.beats) * layout.pixelsPerBeat); };
    return { xAt(start), layout.grid.getY() + line * layout.rowHeight, xAt(start + stepBeatsOf(row)) - xAt(start), layout.rowHeight };
}

StepSequencerView::Cell StepSequencerView::cellAt(const Layout& layout, juce::Point<int> position) const
{
    if (layout.rowHeight <= 0 || ! layout.grid.contains(position))
        return {};

    const auto rows = shownRows();
    const int line = (position.y - layout.grid.getY()) / layout.rowHeight;
    if (line < 0 || line >= static_cast<int>(rows.size()))
        return {};

    Cell cell;
    cell.row = rows[static_cast<std::size_t>(line)];
    const auto& row = pattern.rows[static_cast<std::size_t>(cell.row)];
    // Whole pixels, so the edge between two cells belongs to the right one.
    const double beat = (position.x - layout.grid.getX() + 0.5) / layout.pixelsPerBeat;
    const int step = static_cast<int>(std::floor(beat / stepBeatsOf(row)));
    cell.repeat = step / row.length;
    cell.step = step % row.length;
    return cell;
}

juce::Rectangle<int> StepSequencerView::getStepBoundsForTest(int row, int step) const
{
    if (row < 0 || row >= PatternRegion::kRowCount)
        return {};
    return boundsOf(computeLayout(), { row, step, 0 });
}

juce::Rectangle<int> StepSequencerView::getRowNameBoundsForTest(int row) const
{
    const auto layout = computeLayout();
    const int line = lineOf(row);
    return line < 0 ? juce::Rectangle<int>() : layout.names.withHeight(layout.rowHeight).translated(0, line * layout.rowHeight);
}

juce::String StepSequencerView::nameOf(int row) const
{
    const int note = pattern.rows[static_cast<std::size_t>(row)].note;
    return nameForNote ? nameForNote(note) : note_names::forMidiNote(note);
}

void StepSequencerView::setPlayheadBeat(double beat)
{
    const auto layout = computeLayout();
    const double next = beat < 0.0 || layout.beats <= 0.0 ? -1.0 : std::fmod(beat, layout.beats);
    if (juce::approximatelyEqual(next, playheadBeat))
        return;

    const auto lineAt = [&](double at) {
        return at < 0.0 ? juce::Rectangle<int>()
                        : juce::Rectangle<int>(layout.grid.getX() + juce::roundToInt(at * layout.pixelsPerBeat), layout.ruler.getY(),
                                               px(norma::core::space::s2), layout.grid.getBottom() - layout.ruler.getY()).expanded(1, 0);
    };
    repaint(lineAt(playheadBeat));
    playheadBeat = next;
    repaint(lineAt(playheadBeat));
}

//==============================================================================
void StepSequencerView::paintCell(juce::Graphics& g, const Layout& layout, const Cell& cell) const
{
    const auto& theme = laf.theme();
    const auto bounds = boundsOf(layout, cell);
    if (bounds.isEmpty())
        return;

    const auto& row = pattern.rows[static_cast<std::size_t>(cell.row)];
    const auto& step = row.steps[static_cast<std::size_t>(cell.step)];
    const double beat = cell.repeat * cycleBeatsOf(row) + cell.step * stepBeatsOf(row);
    const bool evenBeat = static_cast<int>(std::floor(beat + kBeatEpsilon)) % 2 == 0;
    const bool isRepeat = cell.repeat > 0;
    const float gap = bounds.getWidth() > px(norma::core::space::s12) ? norma::core::space::s2 : norma::core::border::width;
    const auto box = bounds.toFloat().reduced(gap * 0.5f);
    const float corner = juce::jmin(norma::core::radius::sm, box.getWidth() * 0.25f);

    // Every other beat is a little darker, so the eye finds the beats without counting.
    const auto light = NormaLookAndFeel::colour(theme.surface_raised);
    g.setColour(evenBeat ? light : light.interpolatedWith(NormaLookAndFeel::colour(theme.surface_sunken), kDarkerBeat));
    g.fillRoundedRectangle(box, corner);
    if (cell == hovered) {
        g.setColour(NormaLookAndFeel::colour(theme.state_hover));
        g.fillRoundedRectangle(box, corner);
    }

    if (step.enabled) {
        const float loud = static_cast<float>(step.velocity) / static_cast<float>(PatternRegion::kMaxVelocity);
        auto fill = box;
        fill = fill.removeFromBottom(box.getHeight() * (kLeastFill + (1.0f - kLeastFill) * loud));
        g.setColour(stepColour(laf.daw(), step.velocity).withMultipliedAlpha(isRepeat ? kRepeatAlpha : 1.0f));
        const int pieces = juce::jlimit(1, 8, step.ratchet);
        const float pieceWidth = fill.getWidth() / static_cast<float>(pieces);
        for (int i = 0; i < pieces; ++i)
            g.fillRoundedRectangle(fill.withX(fill.getX() + pieceWidth * static_cast<float>(i))
                                       .withWidth(pieceWidth - (i + 1 < pieces ? norma::core::space::s2 : 0.0f)),
                                   juce::jmin(corner, pieceWidth * 0.25f));

        if (step.probability < 100) {
            const auto text = juce::String(step.probability) + "%";
            const auto font = laf.makeFont(norma::core::text::label);
            g.setColour(NormaLookAndFeel::colour(theme.surface_base));
            if (text_fit::widthOf(font, text) < box.getWidth() - 2.0f && pieces == 1) {
                g.setFont(font);
                g.drawText(text, fill, juce::Justification::centred, false);
            } else {
                g.fillEllipse(fill.withSizeKeepingCentre(norma::core::space::s4, norma::core::space::s4));
            }
        }

        if (step.repeat > 0) {
            g.setColour(NormaLookAndFeel::colour(theme.accent_fill));
            g.fillRect(box.withLeft(box.getRight() - norma::core::space::s2));
        }
    }

    if (cell.row == selectedRow && cell.step == selectedStep && ! isRepeat) {
        g.setColour(NormaLookAndFeel::colour(hasKeyboardFocus(true) ? theme.line_ring : theme.line_edge));
        g.drawRoundedRectangle(box, corner, norma::core::focus::width);
    }
}

void StepSequencerView::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const auto layout = computeLayout();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_base));

    if (layout.rowHeight <= 0)
        return;

    const auto clip = g.getClipBounds();
    const auto labelFont = laf.makeFont(norma::core::text::label);
    const int gap = px(norma::core::space::s8);

    // Bars and beats above the steps.
    if (clip.intersects(layout.ruler)) {
        g.setFont(labelFont);
        const int beats = static_cast<int>(std::ceil(layout.beats - kBeatEpsilon));
        for (int beat = 0; beat < beats; ++beat) {
            const int bar = static_cast<int>(std::floor(beat / beatsPerBar + kBeatEpsilon));
            const int inBar = juce::roundToInt(beat - bar * beatsPerBar);
            g.setColour(NormaLookAndFeel::colour(inBar == 0 ? theme.text_primary : theme.text_tertiary));
            g.drawText(layout.beats > beatsPerBar + kBeatEpsilon ? juce::String(bar + 1) + "." + juce::String(inBar + 1) : juce::String(inBar + 1),
                       juce::Rectangle<int>(layout.ruler.getX() + juce::roundToInt(beat * layout.pixelsPerBeat) + px(norma::core::space::s4),
                                            layout.ruler.getY(), juce::roundToInt(layout.pixelsPerBeat), layout.ruler.getHeight()),
                       juce::Justification::centredLeft, false);
        }
    }

    const auto rows = shownRows();
    for (int line = 0; line < static_cast<int>(rows.size()); ++line) {
        const juce::Rectangle<int> strip(0, layout.grid.getY() + line * layout.rowHeight, getWidth(), layout.rowHeight);
        if (! clip.intersects(strip))
            continue;

        const int r = rows[static_cast<std::size_t>(line)];
        const auto& row = pattern.rows[static_cast<std::size_t>(r)];

        if (clip.intersects(layout.names)) {
            auto name = strip.withWidth(layout.names.getWidth()).reduced(gap, 0);
            // A row with a length or speed of its own says so.
            if (row.rate != "1/16" || std::abs(std::remainder(cycleBeatsOf(row), beatsPerBar)) > kBeatEpsilon) {
                const auto detail = row.rate == "1/16" ? juce::String(row.length) : row.rate;
                g.setFont(labelFont);
                g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
                g.drawText(detail, name.removeFromRight(px(text_fit::widthOf(labelFont, detail)) + px(norma::core::space::s2)), juce::Justification::centredRight, false);
            }
            g.setFont(laf.makeFont(r == selectedRow ? norma::core::text::strong : norma::core::text::body));
            g.setColour(NormaLookAndFeel::colour(r == selectedRow ? theme.text_primary : theme.text_secondary));
            text_fit::drawSingleLine(g, nameOf(r), name, juce::Justification::centredLeft);
        }

        for (int step = 0; ; ++step) {
            const Cell cell { r, step % row.length, step / row.length };
            const auto bounds = boundsOf(layout, cell);
            if (bounds.isEmpty())
                break;
            if (clip.intersects(bounds))
                paintCell(g, layout, cell);
        }
    }

    // Bar lines, above the cells.
    g.setColour(NormaLookAndFeel::colour(theme.line_edge));
    for (double beat = beatsPerBar; beat < layout.beats - kBeatEpsilon; beat += beatsPerBar)
        g.fillRect(layout.grid.getX() + juce::roundToInt(beat * layout.pixelsPerBeat), layout.grid.getY(),
                   px(norma::core::border::width), layout.grid.getHeight());

    if (playheadBeat >= 0.0) {
        g.setColour(NormaLookAndFeel::colour(theme.text_primary));
        g.fillRect(layout.grid.getX() + juce::roundToInt(playheadBeat * layout.pixelsPerBeat), layout.ruler.getY(),
                   px(norma::core::space::s2), layout.grid.getBottom() - layout.ruler.getY());
    }
}

//==============================================================================
void StepSequencerView::commit(const juce::String& undoName)
{
    if (onPatternEdited)
        onPatternEdited(pattern, undoName);
}

void StepSequencerView::toggleStepForTest(int row, int step)
{
    if (row < 0 || row >= PatternRegion::kRowCount || step < 0 || step >= PatternRegion::kStepCount)
        return;

    auto next = stepAt(row, step);
    next.enabled = ! next.enabled;
    if (next.enabled && next == PatternRegion::Step { true })
        next.velocity = kUsualVelocity;
    stepAt(row, step) = next;
    if (stepChanged)
        stepChanged(row, step, next);
    repaint();
    commit(next.enabled ? "Add Step" : "Remove Step");
}

void StepSequencerView::paintUpTo(const Cell& cell)
{
    // A fast drag skips cells; the line between them is painted too.
    const auto& row = pattern.rows[static_cast<std::size_t>(cell.row)];
    const int to = cell.repeat * row.length + cell.step;
    const int from = lastPainted.row == cell.row ? lastPainted.repeat * row.length + lastPainted.step : to;

    for (int s = juce::jmin(from, to); s <= juce::jmax(from, to); ++s) {
        auto& step = stepAt(cell.row, s % row.length);
        if (step.enabled == paintsOn)
            continue;
        if (paintsOn && step == PatternRegion::Step {})
            step.velocity = kUsualVelocity;
        step.enabled = paintsOn;
        changed = true;
    }

    lastPainted = cell;
    repaint();
}

void StepSequencerView::mouseDown(const juce::MouseEvent& event)
{
    grabKeyboardFocus();
    gesture = Gesture::none;
    changed = false;
    const auto layout = computeLayout();

    if (layout.names.contains(event.getPosition())) {
        const auto rows = shownRows();
        const int line = juce::jlimit(0, static_cast<int>(rows.size()) - 1, (event.getPosition().y - layout.names.getY()) / layout.rowHeight);
        const int row = rows[static_cast<std::size_t>(line)];
        setSelectedCell(row, selectedStep);
        if (event.mods.isPopupMenu()) {
            if (onRowMenu)
                onRowMenu(row, event.getScreenPosition());
        } else if (onHear) {
            onHear(pattern.rows[static_cast<std::size_t>(row)].note, kUsualVelocity);
        }
        return;
    }

    const auto cell = cellAt(layout, event.getPosition());
    if (cell.row < 0)
        return;

    setSelectedCell(cell.row, cell.step);

    if (event.mods.isPopupMenu()) {
        if (onRowMenu)
            onRowMenu(cell.row, event.getScreenPosition());
        return;
    }

    if (event.mods.isShiftDown()) {
        auto& step = stepAt(cell.row, cell.step);
        changed = ! step.enabled;
        step.enabled = true;
        gesture = Gesture::loudness;
        lastPainted = cell;
        dragStartY = event.getPosition().y;
        dragStartVelocity = step.velocity;
        repaint();
        return;
    }

    gesture = Gesture::paint;
    paintsOn = ! stepAt(cell.row, cell.step).enabled;
    lastPainted = cell;
    paintUpTo(cell);

    if (paintsOn && onHear)
        onHear(pattern.rows[static_cast<std::size_t>(cell.row)].note, stepAt(cell.row, cell.step).velocity);
}

void StepSequencerView::mouseDrag(const juce::MouseEvent& event)
{
    if (gesture == Gesture::paint) {
        const auto layout = computeLayout();
        // Outside the grid the nearest step counts, so a line can be drawn to the edge.
        const auto inside = layout.grid.reduced(1).getConstrainedPoint(event.getPosition());
        if (const auto cell = cellAt(layout, inside); cell.row >= 0 && ! (cell == lastPainted))
            paintUpTo(cell);
        return;
    }

    if (gesture != Gesture::loudness)
        return;

    auto& step = stepAt(lastPainted.row, lastPainted.step);
    const int velocity = juce::jlimit(PatternRegion::kMinVelocity, PatternRegion::kMaxVelocity,
                                      dragStartVelocity + (dragStartY - event.getPosition().y) / 2);
    if (step.velocity == velocity)
        return;

    // The cell follows at once, but the song changes once, when the mouse lets go (U3-01).
    step.velocity = velocity;
    changed = true;
    lastVelocityRepaintArea = boundsOf(computeLayout(), { lastPainted.row, lastPainted.step, 0 });
    ++velocityRepaintCount;
    repaint(lastVelocityRepaintArea);
}

void StepSequencerView::mouseUp(const juce::MouseEvent&)
{
    const auto finished = std::exchange(gesture, Gesture::none);

    if (! std::exchange(changed, false))
        return;

    if (stepChanged)
        stepChanged(lastPainted.row, lastPainted.step, stepAt(lastPainted.row, lastPainted.step));

    // The slider below shows the new loudness.
    if (stepSelected)
        stepSelected(selectedRow, selectedStep);

    commit(finished == Gesture::loudness ? "Change Loudness of Step" : paintsOn ? "Add Steps" : "Remove Steps");
}

void StepSequencerView::mouseMove(const juce::MouseEvent& event)
{
    const auto layout = computeLayout();
    const auto next = cellAt(layout, event.getPosition());
    setMouseCursor(layout.names.contains(event.getPosition()) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    setTooltip(layout.names.contains(event.getPosition()) ? "Click to hear it. Right-click for more."
               : next.row >= 0                           ? "Click or drag to place notes. Shift and drag up or down for loudness."
                                                         : "");

    if (next == hovered)
        return;

    repaint(boundsOf(layout, hovered));
    hovered = next;
    repaint(boundsOf(layout, hovered));
}

void StepSequencerView::mouseExit(const juce::MouseEvent&)
{
    repaint(boundsOf(computeLayout(), hovered));
    hovered = {};
}

bool StepSequencerView::keyPressed(const juce::KeyPress& key)
{
    const auto rows = shownRows();
    if (rows.empty())
        return false;

    const int line = juce::jmax(0, lineOf(selectedRow));
    const int length = pattern.rows[static_cast<std::size_t>(selectedRow)].length;
    const int code = key.getKeyCode();
    const bool shift = key.getModifiers() == juce::ModifierKeys::shiftModifier;

    if (shift && (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)) {
        auto& step = stepAt(selectedRow, selectedStep);
        if (step.enabled) {
            step.velocity = juce::jlimit(PatternRegion::kMinVelocity, PatternRegion::kMaxVelocity,
                                         step.velocity + (code == juce::KeyPress::upKey ? kLoudnessStep : -kLoudnessStep));
            setSelectedCell(selectedRow, selectedStep);
            commit("Change Loudness of Step");
        }
        return true;
    }

    if (key.getModifiers().isAnyModifierKeyDown())
        return false;

    const auto lineTo = [&](int next) { return rows[static_cast<std::size_t>(juce::jlimit(0, static_cast<int>(rows.size()) - 1, next))]; };

    if (code == juce::KeyPress::upKey)
        setSelectedCell(lineTo(line - 1), selectedStep);
    else if (code == juce::KeyPress::downKey)
        setSelectedCell(lineTo(line + 1), selectedStep);
    else if (code == juce::KeyPress::leftKey)
        setSelectedCell(selectedRow, (selectedStep + length - 1) % length);
    else if (code == juce::KeyPress::rightKey)
        setSelectedCell(selectedRow, (selectedStep + 1) % length);
    else if (code == juce::KeyPress::returnKey)
        toggleStepForTest(selectedRow, selectedStep);
    else if ((code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)) {
        if (stepAt(selectedRow, selectedStep).enabled)
            toggleStepForTest(selectedRow, selectedStep);
    } else
        return false;

    return true;
}

} // namespace kantus
