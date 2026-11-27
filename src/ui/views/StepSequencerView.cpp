#include "ui/views/StepSequencerView.h"

namespace kantus {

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
    pattern = next;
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
    layout.gutter = {};
    layout.grid = getLocalBounds();
    return layout;
}

juce::Rectangle<int> StepSequencerView::getStepBoundsForTest(int row, int step) const
{
    juce::ignoreUnused(row, step);
    return {};
}

void StepSequencerView::toggleStepForTest(int row, int step)
{
    juce::ignoreUnused(row, step);
}

void StepSequencerView::setStep(int row, int step, PatternRegion::Step next)
{
    juce::ignoreUnused(row, step, next);
}

void StepSequencerView::paint(juce::Graphics& g)
{
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_base));
}

void StepSequencerView::resized()
{
}

void StepSequencerView::mouseDown(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
}

} // namespace kantus
