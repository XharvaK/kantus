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
 */
class AutomationController final {
public:
    enum class Mode {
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

    explicit AutomationController(te::Edit& editToUse);

    static juce::String modeToString(Mode);
    static std::optional<Mode> modeFromString(const juce::String&);

    Mode getMode() const;
    /** Session setting: stored in the edit, not undoable, and it never dirties a render. */
    void setMode(Mode);

    /** Touch mode records only while a control is held. Latch records until the mode changes. */
    void beginGesture(te::AutomatableParameter&);
    void endGesture(te::AutomatableParameter&);

    static std::vector<ParameterRef> collectParameters(te::AudioTrack& track);
    static std::vector<ParameterRef> collectMasterParameters(te::Edit& edit);

    std::vector<Point> getPoints(te::AutomatableParameter&) const;
    bool addPoint(te::AutomatableParameter&, double beat, float normalizedValue,
                  const juce::String& label = "Add Automation Point");
    bool clear(te::AutomatableParameter&);
    int clearAll(te::AudioTrack& track);
    bool hasAutomation(te::AutomatableParameter&) const;
    float valueAt(te::AutomatableParameter&, double beat) const;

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
    juce::UndoManager& undoManager();
    static std::vector<ParameterRef> collectFromPlugins(const te::Plugin::Array& plugins);

    te::Edit& edit;
};

} // namespace kantus
