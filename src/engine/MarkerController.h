#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

class AudioSession;
class SessionSafety;

/**
    Sections and markers over Tracktion's MarkerManager and marker clips.

    One marker track holds both kinds. A section is a stretch of the song (Verse, Chorus) that the
    players and the arrangement read. A marker is a flag at one place, a note to the person working
    on the song; nothing reads it as structure. Songs saved before the two kinds existed hold
    sections only.

    Markers live on the engine marker track, so save and load come from the edit
    state. Each mutation is one named undo transaction. Navigation and cycle to
    marker are transport state and add no undo step.
*/
class MarkerController final {
public:
    enum class Kind { section, flag };

    struct MarkerInfo {
        int markerId = 0;
        juce::String name;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
        double startSeconds = 0.0;
        juce::uint32 colorArgb = 0;
        juce::String text;
        Kind kind = Kind::section;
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

    /** Sections and flags together, in song order. */
    static std::vector<MarkerInfo> getMarkers(const te::Edit& edit);
    static std::vector<MarkerInfo> getSectionMarkers(const te::Edit& edit);
    static std::vector<MarkerInfo> getFlags(const te::Edit& edit);
    static Kind kindOf(const te::MarkerClip& marker);
    static te::MarkerClip* findMarker(const te::Edit& edit, int markerId);

    /** Where a section that starts here ends when nobody says: with the section it stands in, or eight
        bars on, and never past the next one. */
    static double endForNewSection(const te::Edit& edit, double startBeat);

    /** A new flag also shows the flags again when they were hidden. */
    static Result add(te::Edit& edit, const juce::String& name, double startBeat, double lengthBeats = 0.0,
                      Kind kind = Kind::section);
    /** Makes a section from a flag, on the nearest bar: it takes the rest of the section it stands in,
        or eight bars up to the next one. One undo step. */
    static Result turnIntoSection(te::Edit& edit, int markerId);
    static Result rename(te::Edit& edit, int markerId, const juce::String& name);
    static Result setColor(te::Edit& edit, int markerId, juce::uint32 argb);
    static Result setNotes(te::Edit& edit, int markerId, const juce::String& text);
    static Result gotoByNumber(te::Edit& edit, int oneBasedIndex);
    /** Shows or hides the flags in the Sections lane. The sections always show. */
    static Result setLaneVisible(te::Edit& edit, bool visible);
    static bool isLaneVisible(const te::Edit& edit);
    /** Global Tracks (Tempo, Signature, Sections, Chord) are hidden by default. View state only:
        no undo step and no data change. */
    static void setGlobalTracksVisible(te::Edit& edit, bool visible);
    static bool areGlobalTracksVisible(const te::Edit& edit);
    static Result move(te::Edit& edit, int markerId, double startBeat);
    /** Sets a section's length. Zero gives the one-bar default the marker track uses. */
    static Result resize(te::Edit& edit, int markerId, double lengthBeats);
    /** Eight bars from a section start, following the meter at that point. Engine beats. */
    static double defaultSectionLength(const te::Edit& edit, double startBeat);
    /** Intro, Verse, Chorus, Bridge, Outro, then Verse. */
    static juce::String sectionNameFor(int index);
    /** Appends an 8 bar arrangement section after the last marker, named in turn Intro, Verse,
        Chorus, Bridge, Outro, then Verse. One undo step. */
    static Result appendSection(te::Edit& edit);
    /** Moves the edge before rightMarkerId, snapped to bars: both sections resize and each keeps at
        least one bar. The first section has nothing before it, so only its start moves. One undo step. */
    static Result moveBoundary(te::Edit& edit, int rightMarkerId, double newStartBeat);
    /** Moves the end of the last section, snapped to bars. One undo step. */
    static Result moveLastSectionEnd(te::Edit& edit, double newEndBeat);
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
