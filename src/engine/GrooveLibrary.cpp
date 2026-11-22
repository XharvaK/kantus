#include "engine/GrooveLibrary.h"

#include <cstring>
#include <utility>

namespace kantus {

namespace {

constexpr std::uint16_t formatVersion = 1;
constexpr std::uint16_t expectedTicksPerBeat = 480;
constexpr size_t headerBytes = 32;
constexpr size_t recordBytes = 16;
constexpr size_t eventBytes = 5;
constexpr std::uint8_t pieceCount = 14;

std::uint16_t readU16 (const std::uint8_t* p) noexcept
{
    return static_cast<std::uint16_t> (static_cast<std::uint32_t> (p[0])
                                       | (static_cast<std::uint32_t> (p[1]) << 8));
}

std::uint32_t readU32 (const std::uint8_t* p) noexcept
{
    return static_cast<std::uint32_t> (p[0])
         | (static_cast<std::uint32_t> (p[1]) << 8)
         | (static_cast<std::uint32_t> (p[2]) << 16)
         | (static_cast<std::uint32_t> (p[3]) << 24);
}

/** Reads the NUL terminated UTF-8 string that starts at offset. The terminator must
    lie before end, so the read never leaves the buffer. */
bool readString (const std::uint8_t* base, size_t offset, size_t end, juce::String& out)
{
    if (offset >= end)
        return false;

    for (size_t i = offset; i < end; ++i)
    {
        if (base[i] == 0)
        {
            out = juce::String::fromUTF8 (reinterpret_cast<const char*> (base + offset),
                                          static_cast<int> (i - offset));
            return true;
        }
    }

    return false;
}

/** The span of events lies inside the event list, or the span is rejected. */
const GrooveEvent* eventSpan (const std::vector<GrooveEvent>& events, int first, int count) noexcept
{
    if (first < 0 || count < 0)
        return nullptr;

    if (static_cast<size_t> (first) + static_cast<size_t> (count) > events.size())
        return nullptr;

    return events.data() + first;
}

juce::File libraryFileIn (const juce::File& folder)
{
    return folder.getChildFile ("resources").getChildFile ("drummer").getChildFile ("groove_library.bin");
}

} // namespace

bool GrooveLibrary::loadFromMemory (const void* data, size_t numBytes)
{
    GrooveLibrary parsed;

    if (! parsed.parse (data, numBytes))
    {
        *this = GrooveLibrary();
        return false;
    }

    *this = std::move (parsed);
    return true;
}

bool GrooveLibrary::loadFromFile (const juce::File& file)
{
    juce::MemoryBlock block;

    if (! file.loadFileAsData (block))
        return false;

    return loadFromMemory (block.getData(), block.getSize());
}

bool GrooveLibrary::parse (const void* data, size_t numBytes)
{
    if (data == nullptr || numBytes < headerBytes)
        return false;

    const auto* bytes = static_cast<const std::uint8_t*> (data);

    if (std::memcmp (bytes, "KGRV", 4) != 0)
        return false;

    if (readU16 (bytes + 4) != formatVersion || readU16 (bytes + 6) != expectedTicksPerBeat)
        return false;

    const std::uint16_t numStyles = readU16 (bytes + 8);
    const std::uint16_t numPerformances = readU16 (bytes + 10);
    const std::uint64_t numPhrases = readU32 (bytes + 12);
    const std::uint64_t numFills = readU32 (bytes + 16);
    const std::uint64_t eventRecordCount = readU32 (bytes + 20);
    const std::uint64_t stringBytes = readU32 (bytes + 24);

    // The styles are variable length; everything after them has a fixed size.
    size_t offset = headerBytes;

    for (std::uint16_t s = 0; s < numStyles; ++s)
    {
        if (offset >= numBytes)
            return false;

        const size_t length = bytes[offset];
        ++offset;

        if (length > numBytes - offset)
            return false;

        styleNames.add (juce::String::fromUTF8 (reinterpret_cast<const char*> (bytes + offset),
                                                static_cast<int> (length)));
        offset += length;
    }

    // Exact size check: the image must hold precisely the sections its header declares.
    const std::uint64_t performanceStart = offset;
    const std::uint64_t phraseStart = performanceStart + static_cast<std::uint64_t> (numPerformances) * recordBytes;
    const std::uint64_t fillStart = phraseStart + numPhrases * recordBytes;
    const std::uint64_t eventStart = fillStart + numFills * recordBytes;
    const std::uint64_t stringStart = eventStart + eventRecordCount * eventBytes;
    const std::uint64_t imageEnd = stringStart + stringBytes;

    if (imageEnd != static_cast<std::uint64_t> (numBytes))
        return false;

    const auto eventsBase = static_cast<size_t> (eventStart);
    const auto stringsBase = static_cast<size_t> (stringStart);
    const auto imageSize = static_cast<size_t> (imageEnd);

    eventList.reserve (static_cast<size_t> (eventRecordCount));

    for (std::uint64_t i = 0; i < eventRecordCount; ++i)
    {
        const std::uint8_t* p = bytes + eventsBase + static_cast<size_t> (i) * eventBytes;
        const std::uint8_t piece = p[2];

        if (piece >= pieceCount)
            return false;

        eventList.push_back ({ static_cast<std::int16_t> (readU16 (p)),
                               static_cast<GroovePiece> (piece),
                               p[3],
                               p[4] });
    }

    for (std::uint16_t i = 0; i < numPerformances; ++i)
    {
        const std::uint8_t* p = bytes + performanceStart + static_cast<size_t> (i) * recordBytes;

        GroovePerformance performance;
        performance.styleIndex = p[0];
        performance.drummer = p[1];
        performance.bpm = readU16 (p + 2);
        performance.firstPhrase = static_cast<int> (readU32 (p + 4));
        performance.phraseCount = readU16 (p + 8);
        performance.swung = (p[10] & 1) != 0;

        const std::uint32_t sourceOffset = readU32 (p + 12);

        if (performance.styleIndex >= numStyles || sourceOffset >= stringBytes)
            return false;

        if (! readString (bytes, stringsBase + sourceOffset, imageSize, performance.sourceId))
            return false;

        if (static_cast<std::uint64_t> (readU32 (p + 4)) + performance.phraseCount > numPhrases)
            return false;

        performanceList.push_back (performance);
    }

    for (std::uint64_t i = 0; i < numPhrases; ++i)
    {
        const std::uint8_t* p = bytes + phraseStart + static_cast<size_t> (i) * recordBytes;

        GroovePhrase phrase;
        phrase.performance = readU16 (p);
        phrase.indexInPerformance = readU16 (p + 2);
        phrase.firstEvent = static_cast<int> (readU32 (p + 4));
        phrase.eventCount = readU16 (p + 8);
        phrase.density = p[10];
        phrase.syncopation = p[11];
        phrase.meanVelocity = p[12];
        phrase.ghostCount = p[13];
        phrase.hatVelSd = p[14];

        const std::uint8_t flags = p[15];
        phrase.fillish = (flags & 1) != 0;
        phrase.hasCrash = (flags & 2) != 0;
        phrase.usesRide = (flags & 4) != 0;
        phrase.sixteenthHats = (flags & 8) != 0;

        if (phrase.performance >= numPerformances)
            return false;

        if (static_cast<std::uint64_t> (readU32 (p + 4)) + phrase.eventCount > eventRecordCount)
            return false;

        phraseList.push_back (phrase);
    }

    for (std::uint64_t i = 0; i < numFills; ++i)
    {
        const std::uint8_t* p = bytes + fillStart + static_cast<size_t> (i) * recordBytes;

        GrooveFill fill;
        fill.styleIndex = p[0];
        fill.drummer = p[1];
        fill.bpm = readU16 (p + 2);
        fill.firstEvent = static_cast<int> (readU32 (p + 4));
        fill.eventCount = readU16 (p + 8);
        fill.lengthBeats = p[10];
        fill.landsWithCrash = (p[11] & 1) != 0;
        fill.density = p[12];
        fill.tomCount = p[13];
        fill.meanVelocity = p[14];

        if (fill.styleIndex >= numStyles)
            return false;

        if (static_cast<std::uint64_t> (readU32 (p + 4)) + fill.eventCount > eventRecordCount)
            return false;

        fillList.push_back (fill);
    }

    loaded = true;
    return true;
}

bool GrooveLibrary::isLoaded() const noexcept
{
    return loaded;
}

const juce::StringArray& GrooveLibrary::styles() const noexcept
{
    return styleNames;
}

int GrooveLibrary::styleIndex (const juce::String& family) const noexcept
{
    return styleNames.indexOf (family);
}

const std::vector<GroovePerformance>& GrooveLibrary::performances() const noexcept
{
    return performanceList;
}

const std::vector<GroovePhrase>& GrooveLibrary::phrases() const noexcept
{
    return phraseList;
}

const std::vector<GrooveFill>& GrooveLibrary::fills() const noexcept
{
    return fillList;
}

int GrooveLibrary::numEvents() const noexcept
{
    return static_cast<int> (eventList.size());
}

const GrooveEvent* GrooveLibrary::phraseEvents (const GroovePhrase& phrase) const noexcept
{
    return eventSpan (eventList, phrase.firstEvent, phrase.eventCount);
}

const GrooveEvent* GrooveLibrary::fillEvents (const GrooveFill& fill) const noexcept
{
    return eventSpan (eventList, fill.firstEvent, fill.eventCount);
}

juce::File GrooveLibrary::locateLibraryFile()
{
    const auto fromEnvironment = juce::SystemStats::getEnvironmentVariable ("KANTUS_GROOVE_LIBRARY", {});

    if (fromEnvironment.isNotEmpty())
    {
        const juce::File file (fromEnvironment);

        if (file.existsAsFile())
            return file;
    }

    const auto executable = juce::File::getSpecialLocation (juce::File::currentExecutableFile);

    for (auto folder = executable.getParentDirectory();
         folder != folder.getParentDirectory();
         folder = folder.getParentDirectory())
    {
        const auto candidate = libraryFileIn (folder);

        if (candidate.existsAsFile())
            return candidate;
    }

    return {};
}

const GrooveLibrary& GrooveLibrary::shared()
{
    static const GrooveLibrary library = []
    {
        GrooveLibrary result;
        const auto file = locateLibraryFile();

        if (file != juce::File())
            result.loadFromFile (file);

        return result;
    }();

    return library;
}

juce::String GrooveLibrary::pieceId (GroovePiece piece)
{
    switch (piece)
    {
        case GroovePiece::kick:       return "kick";
        case GroovePiece::snare:      return "snare";
        case GroovePiece::snareRim:   return "snareRim";
        case GroovePiece::sideStick:  return "sideStick";
        case GroovePiece::hatClosed:  return "hatClosed";
        case GroovePiece::hatOpen:    return "hatOpen";
        case GroovePiece::hatPedal:   return "hatPedal";
        case GroovePiece::tomHigh:    return "tomHigh";
        case GroovePiece::tomMid:     return "tomMid";
        case GroovePiece::tomLow:     return "tomLow";
        case GroovePiece::crash:      return "crash";
        case GroovePiece::crash2:     return "crash2";
        case GroovePiece::ride:       return "ride";
        case GroovePiece::rideBell:   return "rideBell";
    }

    return {};
}

} // namespace kantus
