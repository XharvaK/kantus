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

    /** Touch mode records only while a control is held. Latch records until the mode changes. */
    void beginGesture(te::AutomatableParameter&);
    void beginGesture(te::AutomatableParameter&, double beat);
    void noteGestureValue(te::AutomatableParameter&, double beat);
    void endGesture(te::AutomatableParameter&);
    void endGesture(te::AutomatableParameter&, double beat);

    static std::vector<ParameterRef> collectParameters(te::AudioTrack& track);
    static std::vector<ParameterRef> collectParameters(te::Track& track);
    static std::vector<ParameterRef> collectMasterParameters(te::Edit& edit);

    /** The parameter the timeline overlays for this track, or Volume when unset. */
    ParameterRef getActiveAutomationParameter(te::Track& track) const;
    void setActiveAutomationParameter(te::Track& track, const juce::String& paramId);

    std::vector<Point> getPoints(te::AutomatableParameter&) const;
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

    /** Clip-local region automation stored under KANTUS_REGION_AUTOMATION. */
    static std::vector<RegionPoint> getRegionPoints(const te::Clip& clip, const juce::String& paramId);
    static bool setRegionPoints(te::Clip& clip, const juce::String& paramId,
                                const std::vector<RegionPoint>& points,
                                const juce::String& label);
    /** Adds every region point to the track curve, offset by the clip start. */
    bool convertRegionToTrack(te::Clip& clip, te::Track& track, const juce::String& paramId);
    /** Copies track curve points inside the clip into clip-local region points. */
    bool convertTrackToRegion(te::Clip& clip, te::Track& track, const juce::String& paramId);
    /** Moves points at and after the split to the right clip, rebased to its start. */
    static bool partitionRegionAutomationOnSplit(te::Clip& left, te::Clip& right, te::Edit& edit);

    /** True when a curve point is a runtime projection of clip region automation. */
    static bool isRegionProjectionPoint(const te::AutomationCurve& curve, int index);
    /** Rebuilds the tagged projection points for one track from its clips. */
    static void syncRegionProjection(te::Track& track);
    /** Rebuilds every track projection; call before playback and offline render. */
    static void syncAllRegionProjection(te::Edit& edit);
    /** Removes projection points without touching user automation. */
    static void clearRegionProjection(te::Edit& edit);

    /** Snapshots beat positions for the lifetime of one tempo edit, then restores them. */
    class TempoGuard final {
    public:
        explicit TempoGuard(te::Edit&);
        ~TempoGuard();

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
    static ParameterRef findParameter(te::Track& track, const juce::String& paramId);
    static bool writeRegionPoints(te::Clip& clip, const juce::String& paramId,
                                  const std::vector<RegionPoint>& points,
                                  juce::UndoManager* um);
    void refreshTrackBypass(const te::Track& track);
    void refreshRecordManager();

    te::Edit& edit;
    Gesture gesture;
};

} // namespace kantus
