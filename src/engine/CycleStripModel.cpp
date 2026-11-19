#include "engine/CycleStripModel.h"

#include <juce_core/juce_core.h>

namespace kantus {

float CycleStripModel::effectiveHandleZonePx(float pillWidthPx, float nominalHandleZonePx) noexcept
{
    if (pillWidthPx <= 0.0f || nominalHandleZonePx <= 0.0f)
        return 0.0f;

    return std::min(nominalHandleZonePx, pillWidthPx / 3.0f);
}

CycleStripModel::Band CycleStripModel::classifyBand(float y, const Geometry& geom) noexcept
{
    if (y < geom.rulerY || y >= geom.rulerBottomY)
        return Band::outside;

    if (y < geom.rulerY + geom.cycleStripHeight)
        return Band::cycleStrip;

    return Band::lowerScrub;
}

CycleStripModel::HitZone CycleStripModel::hitTest(float x,
                                                  float y,
                                                  const Geometry& geom,
                                                  const CycleState& state) noexcept
{
    const auto band = classifyBand(y, geom);
    if (band == Band::outside)
        return HitZone::none;
    if (band == Band::lowerScrub)
        return HitZone::lowerScrub;

    if (state.hasRange()) {
        const float lx1 = geom.beatToX(state.startBeat);
        const float lx2 = geom.beatToX(state.endBeat);
        const float pillW = std::max(0.0f, lx2 - lx1);
        const float hz = effectiveHandleZonePx(pillW, geom.handleZonePx);

        if (std::abs(x - lx1) <= hz)
            return HitZone::pillLeftEdge;
        if (std::abs(x - lx2) <= hz)
            return HitZone::pillRightEdge;
        if (x > lx1 && x < lx2)
            return HitZone::pillBody;
    }

    return HitZone::emptyStrip;
}

CycleStripModel::Action CycleStripModel::actionForPointerDown(HitZone zone) noexcept
{
    switch (zone) {
        case HitZone::lowerScrub:    return Action::scrubPlayhead;
        case HitZone::pillLeftEdge:  return Action::resizeLeft;
        case HitZone::pillRightEdge: return Action::resizeRight;
        case HitZone::pillBody:      return Action::move;
        case HitZone::emptyStrip:    return Action::create;
        case HitZone::none:          return Action::none;
    }
    return Action::none;
}

double CycleStripModel::snapBeatValue(double rawBeat, double snapDivisionBeats, bool bypassSnap) noexcept
{
    const double clamped = std::max(0.0, rawBeat);
    if (bypassSnap || snapDivisionBeats <= 1.0e-6)
        return clamped;

    return std::max(0.0, std::round(clamped / snapDivisionBeats) * snapDivisionBeats);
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
    DragUpdate update;
    update.action = activeAction;

    const bool didDrag = std::abs(currentX - startX) >= geom.clickMoveThresholdPx;
    if (!didDrag) {
        update.startBeat = initialState.startBeat;
        update.endBeat = initialState.endBeat;
        return update;
    }

    switch (activeAction) {
        case Action::create: {
            const double cStart = std::max(0.0, std::min(dragStartSnappedBeat, dragCurrentSnappedBeat));
            const double cEnd = std::max(0.0, std::max(dragStartSnappedBeat, dragCurrentSnappedBeat));
            if (cEnd - cStart >= kMinRangeBeats - 1.0e-6) {
                update.shouldApplyRange = true;
                update.shouldEnableCycle = true;
                update.startBeat = cStart;
                update.endBeat = cEnd;
            }
            break;
        }
        case Action::move: {
            const double len = std::max(kMinRangeBeats, initialState.endBeat - initialState.startBeat);
            const double newStart = std::max(0.0, initialState.startBeat + snappedDeltaBeats);
            update.shouldApplyRange = true;
            update.startBeat = newStart;
            update.endBeat = newStart + len;
            break;
        }
        case Action::resizeLeft: {
            const double maxStart = std::max(0.0, initialState.endBeat - kMinRangeBeats);
            const double newStart = std::clamp(dragCurrentSnappedBeat, 0.0, maxStart);
            const double end = std::max(newStart + kMinRangeBeats, initialState.endBeat);
            update.shouldApplyRange = true;
            update.startBeat = newStart;
            update.endBeat = end;
            break;
        }
        case Action::resizeRight: {
            const double start = std::max(0.0, initialState.startBeat);
            const double newEnd = std::max(start + kMinRangeBeats, dragCurrentSnappedBeat);
            update.shouldApplyRange = true;
            update.startBeat = start;
            update.endBeat = newEnd;
            break;
        }
        case Action::scrubPlayhead:
        case Action::toggle:
        case Action::none: {
            update.startBeat = initialState.startBeat;
            update.endBeat = initialState.endBeat;
            break;
        }
    }

    return update;
}

CycleStripModel::DragUpdate CycleStripModel::resolveDrag(Action activeAction,
                                                         float startX,
                                                         float currentX,
                                                         double snapDivisionBeats,
                                                         bool bypassSnap,
                                                         const Geometry& geom,
                                                         const CycleState& initialState) noexcept
{
    const double startBeat = snapBeatValue(geom.xToBeat(startX), snapDivisionBeats, bypassSnap);
    const double currentBeat = snapBeatValue(geom.xToBeat(currentX), snapDivisionBeats, bypassSnap);
    const double rawDelta = geom.xToBeat(currentX) - geom.xToBeat(startX);
    const double snappedDelta = (bypassSnap || snapDivisionBeats <= 1.0e-6)
                                    ? rawDelta
                                    : (std::round(rawDelta / snapDivisionBeats) * snapDivisionBeats);

    return resolveDrag(activeAction, startX, currentX, startBeat, currentBeat, snappedDelta, geom, initialState);
}

CycleStripModel::ClickResult CycleStripModel::resolveClick(Action activeAction,
                                                           bool didDrag,
                                                           const CycleState& currentState) noexcept
{
    juce::ignoreUnused(currentState);
    if (!didDrag && (activeAction == Action::move || activeAction == Action::create))
        return { Action::toggle, true };

    return { Action::none, false };
}

} // namespace kantus
