#pragma once

#include <juce_core/juce_core.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace kantus {

/** Pieces of the Roland TD-11 kit as stored in the groove library. */
enum class GroovePiece : std::uint8_t
{
    kick, snare, snareRim, sideStick, hatClosed, hatOpen, hatPedal,
    tomHigh, tomMid, tomLow, crash, crash2, ride, rideBell
};

struct GrooveEvent
{
    std::int16_t tick;          // relative to the start of its bar or phrase, 480 per quarter
    GroovePiece piece;
    std::uint8_t velocity;
    std::uint8_t openness;      // hats only: 0 closed, 255 fully open
};

struct GroovePerformance
{
    int styleIndex;
    int drummer;
    int bpm;
    int firstPhrase;
    int phraseCount;
    bool swung;
    juce::String sourceId;
};

struct GroovePhrase
{
    int performance;
    int indexInPerformance;
    int firstEvent;
    int eventCount;
    int density;
    int syncopation;
    int meanVelocity;
    int ghostCount;
    int hatVelSd;
    bool fillish;
    bool hasCrash;
    bool usesRide;
    bool sixteenthHats;
};

struct GrooveFill
{
    int styleIndex;
    int drummer;
    int bpm;
    int firstEvent;
    int eventCount;
    int lengthBeats;
    bool landsWithCrash;
    int density;
    int tomCount;
    int meanVelocity;
};

class GrooveLibrary
{
public:
    static constexpr int ticksPerBeat = 480;

    /** Parses a library image. Returns false (and leaves the object empty) on any
        size, magic, version or bounds error; never reads past the buffer. */
    bool loadFromMemory (const void* data, size_t numBytes);
    bool loadFromFile (const juce::File& file);
    bool isLoaded() const noexcept;

    const juce::StringArray& styles() const noexcept;
    int styleIndex (const juce::String& family) const noexcept;   // -1 when absent

    const std::vector<GroovePerformance>& performances() const noexcept;
    const std::vector<GroovePhrase>& phrases() const noexcept;
    const std::vector<GrooveFill>& fills() const noexcept;
    int numEvents() const noexcept;

    /** Events of a phrase or fill, as a contiguous span. Returns nullptr when the
        record does not lie inside this library. */
    const GrooveEvent* phraseEvents (const GroovePhrase&) const noexcept;
    const GrooveEvent* fillEvents (const GrooveFill&) const noexcept;

    /** The file the shared library loads from, or an empty file when none exists.
        Order: the KANTUS_GROOVE_LIBRARY environment variable, the file next to the
        executable at resources/drummer/groove_library.bin, then walking up from the
        executable's folder looking for resources/drummer/groove_library.bin. */
    static juce::File locateLibraryFile();

    /** The library shared by the app. Loads lazily, thread safe, from locateLibraryFile().
        Returns an unloaded library when none is found; callers must fall back. */
    static const GrooveLibrary& shared();

    static juce::String pieceId (GroovePiece piece);

private:
    bool parse (const void* data, size_t numBytes);

    bool loaded = false;
    juce::StringArray styleNames;
    std::vector<GroovePerformance> performanceList;
    std::vector<GroovePhrase> phraseList;
    std::vector<GrooveFill> fillList;
    std::vector<GrooveEvent> eventList;
};

} // namespace kantus
