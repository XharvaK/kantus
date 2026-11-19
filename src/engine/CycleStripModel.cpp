#include "engine/CycleStripModel.h"

#include <juce_core/juce_core.h>

namespace kantus {

float CycleStripModel::effectiveHandleZonePx(float pillWidthPx, float nominalHandleZonePx) noexcept
{
    juce::ignoreUnused(pillWidthPx);
    return nominalHandleZonePx;
}

CycleStripModel::Band CycleStripModel::classifyBand(float y, const Geometry& geom) noexcept
{
    juce::ignoreUnused(y, geom);
    return Band::outside;
}

CycleStripModel::HitZone CycleStripModel::hitTest(float x,
                                                  float y,
                                                  const Geometry& geom,
                                                  const CycleState& state) noexcept
{
    juce::ignoreUnused(x, y, geom, state);
    return HitZone::none;
}

CycleStripModel::Action CycleStripModel::actionForPointerDown(HitZone zone) noexcept
{
    juce::ignoreUnused(zone);
    return Action::none;
}

double CycleStripModel::snapBeatValue(double rawBeat, double snapDivisionBeats, bool bypassSnap) noexcept
{
    juce::ignoreUnused(snapDivisionBeats, bypassSnap);
    return rawBeat;
}

CycleStripModel::DragUpdate CycleStripModel::resolveDrag(Action activeAction,
                                                         float startX,
                                                         float currentX,
                                                         double dragStartSnappedBeat,
                                                         double dragCurrentSnappedBeat,
                                                         double snappedDeltaBeats,
                                                         const Geometry& geom,
                                                         const CycleState& initialState) noexcept
{
    juce::ignoreUnused(activeAction, startX, currentX, dragStartSnappedBeat,
                       dragCurrentSnappedBeat, snappedDeltaBeats, geom, initialState);
    return {};
}

CycleStripModel::DragUpdate CycleStripModel::resolveDrag(Action activeAction,
                                                         float startX,
                                                         float currentX,
                                                         double snapDivisionBeats,
                                                         bool bypassSnap,
                                                         const Geometry& geom,
                                                         const CycleState& initialState) noexcept
{
    juce::ignoreUnused(activeAction, startX, currentX, snapDivisionBeats,
                       bypassSnap, geom, initialState);
    return {};
}

CycleStripModel::ClickResult CycleStripModel::resolveClick(Action activeAction,
                                                           bool didDrag,
                                                           const CycleState& currentState) noexcept
{
    juce::ignoreUnused(activeAction, didDrag, currentState);
    return {};
}

} // namespace kantus
