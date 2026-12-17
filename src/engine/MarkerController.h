#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

class AudioSession;
class SessionSafety;

/**
    Marker model over Tracktion's MarkerManager and marker clips.

    Markers live on the engine marker track, so save and load come from the edit
    state. Each mutation is one named undo transaction. Navigation and cycle to
    marker are transport state and add no undo step.
*/
class MarkerController final {
public:
    struct MarkerInfo {
        int markerId = 0;
        juce::String name;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
        double startSeconds = 0.0;
        juce::uint32 colorArgb = 0;
        juce::String text;
    };

    struct Result {
        bool ok = false;
        juce::String commandId;
        juce::String errorCode;
        juce::String message;
        int markerId = 0;
        double startBeat = 0.0;

        static Result success(const juce::String& id, const juce::String& text, int marker = 0, double beat = 0.0);
        static Result failure(const juce::String& id, const juce::String& code, const juce::String& text);
    };

    MarkerController() = delete;

    static juce::StringArray getCommandIds();
    static juce::var describeCommands();

    static std::vector<MarkerInfo> getMarkers(const te::Edit& edit);
    static te::MarkerClip* findMarker(const te::Edit& edit, int markerId);

    static Result add(te::Edit& edit, const juce::String& name, double startBeat, double lengthBeats = 0.0);
    static Result rename(te::Edit& edit, int markerId, const juce::String& name);
    static Result setColor(te::Edit& edit, int markerId, juce::uint32 argb);
    static Result setNotes(te::Edit& edit, int markerId, const juce::String& text);
    static Result gotoByNumber(te::Edit& edit, int oneBasedIndex);
    static Result setLaneVisible(te::Edit& edit, bool visible);
    static bool isLaneVisible(const te::Edit& edit);
    /** Global Tracks (Tempo, Signature, Marker, Chord) are hidden by default. View state only:
        no undo step and no data change. */
    static void setGlobalTracksVisible(te::Edit& edit, bool visible);
    static bool areGlobalTracksVisible(const te::Edit& edit);
    static Result move(te::Edit& edit, int markerId, double startBeat);
    /** Sets the marker span. Zero gives the one-bar default the marker track uses. */
    static Result resize(te::Edit& edit, int markerId, double lengthBeats);
    /** Eight bars from a section start, following the meter at that point. Engine beats. */
    static double defaultSectionLength(const te::Edit& edit, double startBeat);
    /** Intro, Verse, Chorus, Bridge, Outro, then Verse. */
    static juce::String sectionNameFor(int index);
    /** Appends an 8 bar arrangement section after the last marker, named in turn Intro, Verse,
        Chorus, Bridge, Outro, then Verse. One undo step. */
    static Result appendSection(te::Edit& edit);
    /** Moves the boundary before rightMarkerId, snapped to bars: both sections resize and each
        keeps at least one bar. One undo step. */
    static Result moveBoundary(te::Edit& edit, int rightMarkerId, double newStartBeat);
    static Result remove(te::Edit& edit, int markerId);
    static Result gotoNext(te::Edit& edit, double fromBeat);
    static Result gotoPrevious(te::Edit& edit, double fromBeat);
    static Result cycleToMarker(te::Edit& edit, SessionSafety* safety, int markerId);

    static Result applyCommand(AudioSession& session, const juce::String& commandId, const juce::var& args);
    static Result applyCommand(te::Edit& edit,
                               SessionSafety* safety,
                               const juce::String& commandId,
                               const juce::var& args);

    static juce::var toJson(const te::Edit& edit);
};

} // namespace kantus
