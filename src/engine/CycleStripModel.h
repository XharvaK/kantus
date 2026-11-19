#pragma once

#include <algorithm>
#include <cmath>

namespace kantus {

/**
    Pure geometric hit-testing and drag/click resolution for the two-band ruler.
    The upper band owns cycle toggle, create, move and resize; the lower band scrubs playhead.
*/
class CycleStripModel final {
public:
    static constexpr double kMinRangeBeats = 0.25;
    static constexpr float kDefaultHandleZonePx = 8.0f;
    static constexpr float kDefaultClickMoveThresholdPx = 2.0f;

    enum class Band {
        outside,
        cycleStrip,
        lowerScrub
    };

    enum class HitZone {
        none,
        lowerScrub,
        emptyStrip,
        pillBody,
        pillLeftEdge,
        pillRightEdge
    };

    enum class Action {
        none,
        toggle,
        create,
        move,
        resizeLeft,
        resizeRight,
        scrubPlayhead
    };

    struct Geometry {
        float rulerY = 0.0f;
        float cycleStripHeight = 14.0f;
        float rulerBottomY = 36.0f;
        float timelineOriginX = 0.0f;
        double scrollBeats = 0.0;
        double pixelsPerBeat = 24.0;
        float handleZonePx = kDefaultHandleZonePx;
        float clickMoveThresholdPx = kDefaultClickMoveThresholdPx;

        float beatToX(double beat) const noexcept
        {
            return timelineOriginX + static_cast<float>((beat - scrollBeats) * pixelsPerBeat);
        }

        double xToBeat(float x) const noexcept
        {
            const double safePxPerBeat = std::max(1.0, pixelsPerBeat);
            return scrollBeats + static_cast<double>(x - timelineOriginX) / safePxPerBeat;
        }
    };

    struct CycleState {
        bool enabled = false;
        double startBeat = 0.0;
        double endBeat = 0.0;

        bool hasRange() const noexcept
        {
            return std::isfinite(startBeat) && std::isfinite(endBeat) && endBeat > startBeat;
        }
    };

    struct DragUpdate {
        Action action = Action::none;
        bool shouldApplyRange = false;
        bool shouldEnableCycle = false;
        double startBeat = 0.0;
        double endBeat = 0.0;
    };

    struct ClickResult {
        Action action = Action::none;
        bool shouldToggle = false;
    };

    static float effectiveHandleZonePx(float pillWidthPx,
                                       float nominalHandleZonePx = kDefaultHandleZonePx) noexcept;
    static Band classifyBand(float y, const Geometry& geom) noexcept;
    static HitZone hitTest(float x, float y, const Geometry& geom, const CycleState& state) noexcept;
    static Action actionForPointerDown(HitZone zone) noexcept;
    static double snapBeatValue(double rawBeat, double snapDivisionBeats, bool bypassSnap) noexcept;

    /** Resolves a drag step using pre-snapped beat and delta values. */
    static DragUpdate resolveDrag(Action activeAction,
                                  float startX,
                                  float currentX,
                                  double dragStartSnappedBeat,
                                  double dragCurrentSnappedBeat,
                                  double snappedDeltaBeats,
                                  const Geometry& geom,
                                  const CycleState& initialState) noexcept;

    /** Resolves a drag step directly from pointer coordinates and snap division. */
    static DragUpdate resolveDrag(Action activeAction,
                                  float startX,
                                  float currentX,
                                  double snapDivisionBeats,
                                  bool bypassSnap,
                                  const Geometry& geom,
                                  const CycleState& initialState) noexcept;

    /** Resolves pointer release when movement stayed below the drag threshold. */
    static ClickResult resolveClick(Action activeAction,
                                    bool didDrag,
                                    const CycleState& currentState) noexcept;
};

} // namespace kantus
