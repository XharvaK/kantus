#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
 * Automation for mixer and plugin parameters.
 *
 * Tracktion stores automation points against an AutomationCurve with either a
 * beat or a time base. Kantus curves are time based, so a tempo edit would move
 * the music under the points. TempoGuard snapshots the beat position of every
 * point before a tempo edit and rewrites the point times afterwards, which keeps
 * automation on beats without an engine change.
 *
 * Per-track modes are a Kantus model: Mode::off bypasses that track's curves,
 * while read/touch/latch/write follow the usual Logic semantics. The mode is
 * stored as "kantusAutomationMode" on the track state so projects round trip.
 */
class AutomationController final {
public:
    enum class Mode {
        off,
        read,
        touch,
        latch,
        write
    };

    struct ParameterRef {
        te::AutomatableParameter::Ptr parameter;
        /** Unique on a track: "pluginItemId:paramId" for plugin parameters, the plain paramID for built-ins. */
        juce::String key;
        juce::String ownerName;
        juce::String name;
        bool isVolume = false;
        bool isPan = false;
        bool isTrim = false;
        bool isPluginParameter = false;

        juce::String getDisplayName() const
        {
            return ownerName.isNotEmpty() ? ownerName + " / " + name : name;
        }
    };

    struct Point {
        double beat = 0.0;
        float value = 0.0f;
        float curve = 0.0f;
    };

    /** A clip-local automation point, relative to the clip start. */
    struct RegionPoint {
        double beat = 0.0;
        float value = 0.0f;
        float curve = 0.0f;
    };

    explicit AutomationController(te::Edit& editToUse);

    static juce::String modeToString(Mode);
    static std::optional<Mode> modeFromString(const juce::String&);

    Mode getMode() const;
    /** Session setting: stored in the edit, not undoable, and it never dirties a render. */
    void setMode(Mode);

    /** Per-track mode persisted on the track state, falling back to getMode(). */
    Mode getTrackMode(const te::Track& track) const;
    void setTrackMode(te::Track& track, Mode mode);
    /** False when the track mode is Off: its curves are bypassed. */
    bool isAutomationPlaybackActive(const te::Track& track) const;
    /** Re-applies every track's mode to its track and region curves. Call after a project loads. */
    void refreshAllBypass();

    /**
     * The unique key of a parameter on its track. Two instances of one plugin share
     * paramIDs, so plugin parameters are keyed by the owning plugin's item ID too.
     * Built-in volume, pan and trim keep their plain paramID.
     */
    static juce::String parameterKey(const te::AutomatableParameter&);

    /**
     * Touch mode records only while a control is held. Latch holds the last value from the release
     * until the transport stops (transportStopped), or until the track leaves Latch. Outside playback
     * a release finishes at once.
     */
    void beginGesture(te::AutomatableParameter&);
    void beginGesture(te::AutomatableParameter&, double beat);
    void noteGestureValue(te::AutomatableParameter&, double beat);
    void endGesture(te::AutomatableParameter&);
    void endGesture(te::AutomatableParameter&, double beat);

    /**
     * Transport hooks for Latch and Write, called on the message thread when playback starts and stops,
     * with the playhead beat at that moment. Stop writes the Latch holds from their release to the stop
     * beat. Write tracks overwrite every automated parameter from the start beat to the stop beat with
     * the last value a gesture or hold wrote in the pass, or its current value when nothing did, except
     * spans that a gesture wrote during the pass. A pass that never started is a no-op. Pass state lives
     * beside the Edit, so controllers made for one UI call can share it.
     */
    void transportStarted(double beat);
    void transportStopped(double beat);

    /**
     * Drops the pass state of an Edit that is being replaced, and any entry whose state tree has no
     * other owner. AudioSession::replaceEdit calls this for the outgoing Edit.
     */
    static void forgetTransportPass(te::Edit&);

    /** Test seam: number of transport passes kept for one Edit state. */
    static int getTransportPassCountForTests(const juce::ValueTree& editState);

    static std::vector<ParameterRef> collectParameters(te::AudioTrack& track);
    static std::vector<ParameterRef> collectParameters(te::Track& track);
    static std::vector<ParameterRef> collectMasterParameters(te::Edit& edit);

    /** The parameter the timeline overlays for this track, or Volume when unset. */
    ParameterRef getActiveAutomationParameter(te::Track& track) const;
    void setActiveAutomationParameter(te::Track& track, const juce::String& paramId);

    std::vector<Point> getPoints(te::AutomatableParameter&) const;
    /** Rewrites a parameter's curve from points in beats with normalized values, keeping each
        point's curve. Uses the Edit's UndoManager and opens no transaction of its own. */
    void setPoints(te::AutomatableParameter&, const std::vector<Point>& points);
    bool addPoint(te::AutomatableParameter&, double beat, float normalizedValue,
                  const juce::String& label = "Add Automation Point");
    bool clear(te::AutomatableParameter&);
    int clearAll(te::AudioTrack& track);
    bool hasAutomation(te::AutomatableParameter&) const;
    float valueAt(te::AutomatableParameter&, double beat) const;

    /** Value readout in the parameter's own units (dB, L/C/R, Hz or %). */
    static juce::String formatParameterValue(const ParameterRef&, float normalizedValue);

    /** UI values are normalized 0..1; Tracktion curves store parameter units. */
    static float toNormalizedValue(const te::AutomatableParameter&, float parameterValue);
    static float toParameterValue(const te::AutomatableParameter&, float normalizedValue);

    /**
     * Clip-local region automation lives in the clip's own absolute automation
     * curve (Tracktion clip automation). It is undoable, moves and splits with the
     * clip, and is rendered by the playback graph, so no track curve is touched.
     *
     * Mode::off sets bypass on the clip curves as well as the track curves. Playback
     * and the offline render honour it, because the engine checks it per block. The
     * engine's stopped-transport value path does not read it, but the next block
     * re-applies the parameter from the track value, so it does not hold silence back.
     */
    static std::vector<RegionPoint> getRegionPoints(const te::Clip& clip, const juce::String& paramId);
    static bool setRegionPoints(te::Clip& clip, const juce::String& paramId,
                                const std::vector<RegionPoint>& points,
                                const juce::String& label);
    /** Adds every region point to the track curve, offset by the clip start. */
    bool convertRegionToTrack(te::Clip& clip, te::Track& track, const juce::String& paramId);
    /** Copies track curve points inside the clip into clip-local region points. */
    bool convertTrackToRegion(te::Clip& clip, te::Track& track, const juce::String& paramId);
    /**
     * Moves saved region automation from the legacy KANTUS_REGION_AUTOMATION child
     * and strips points left behind by the retired projection pass. Returns the
     * number of items changed. Call once after an Edit is loaded.
     */
    static int migrateLegacyRegionAutomation(te::Edit& edit);

    /** Snapshots beat positions for the lifetime of one tempo edit, then restores them. */
    class TempoGuard final {
    public:
        explicit TempoGuard(te::Edit&);
        ~TempoGuard();

        /** Restores now, inside the caller's undo transaction, and disarms the destructor. */
        void restoreNow();

        TempoGuard(const TempoGuard&) = delete;
        TempoGuard& operator=(const TempoGuard&) = delete;

    private:
        struct Entry {
            te::AutomatableParameter* parameter = nullptr;
            std::vector<Point> points;
        };

        void snapshot();
        void restore();

        te::Edit& edit;
        juce::String beforeTempoState;
        std::vector<Entry> entries;
        bool active = false;
    };

private:
    struct GestureSample {
        double beat = 0.0;
        float value = 0.0f;
    };

    struct Gesture {
        bool active = false;
        te::AutomatableParameter* parameter = nullptr;
        Mode mode = Mode::read;
        double startBeat = 0.0;
        double lastBeat = 0.0;
        float startValue = 0.0f;
        float lastValue = 0.0f;
        std::vector<GestureSample> samples;
    };

    juce::UndoManager& undoManager();
    static std::vector<ParameterRef> collectFromPlugins(const te::Plugin::Array& plugins);
    /** Finds by exact key first, then by plain paramID (old projects). */
    static ParameterRef findParameter(te::Track& track, const juce::String& paramId);
    static te::AutomatableParameter::Ptr resolveRegionParameter(te::Clip& clip, const juce::String& paramId);
    /** Sets AutomationCurve::bypass on every curve of every clip curve modifier of a track. */
    static void applyRegionBypass(te::Track& track, bool bypassed);
    /** Replaces the visible region points in the clip's curve. Does not begin an undo transaction. */
    static bool writeRegionPoints(te::Clip& clip, const juce::String& paramId,
                                  const std::vector<RegionPoint>& points);
    void refreshTrackBypass(const te::Track& track);
    /** A curve that has just got its first point follows the mode its track is in. */
    void refreshCurveBypass(te::AutomatableParameter& parameter);
    void refreshRecordManager();

    te::Edit& edit;
    /** One gesture per Edit, shared by every controller on it: the UI often begins a gesture with one
        controller and ends it with another. */
    static Gesture& gestureFor(te::Edit&);

    Gesture& gesture;
};

} // namespace kantus
