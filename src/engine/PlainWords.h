#pragma once

#include "engine/PlainRequest.h"

#include <initializer_list>
#include <optional>
#include <utility>
#include <vector>

/** What the readers of plain requests share: reading a sentence, finding what it names in the
    song, and wording the answer. Message thread only. */
namespace kantus::plain {

using Track = SongFacts::Track;
using Section = SongFacts::Section;
using Request = std::optional<PlainRequest>;

//==============================================================================
/** The parts of a sentence that a pattern caught; part 0 is the whole sentence. */
struct Caught {
    std::vector<juce::String> parts;
    explicit operator bool() const noexcept { return ! parts.empty(); }
    const juce::String& operator[](std::size_t index) const { return parts[index]; }
    bool has(std::size_t index) const { return parts[index].isNotEmpty(); }
};

/** The whole sentence has to fit the pattern. */
Caught fits(const juce::String& sentence, const char* pattern);
inline Caught fits(const juce::String& sentence, const juce::String& pattern) { return fits(sentence, pattern.toRawUTF8()); }

juce::String join(const juce::StringArray& words);
juce::StringArray split(const juce::String& text);
juce::String replaceAll(const juce::String& text, const char* pattern, const char* with);
/** Lower case, numbers as digits, no polite words, no articles. */
juce::String readable(const juce::String& typed);
/** The words of a name, with one word for the words people use for the same thing. */
juce::StringArray nameWords(const juce::String& name);
bool containsAll(const juce::StringArray& name, const juce::StringArray& wanted);

/** "Drums, Bass and Keys". */
juce::String listOf(const juce::StringArray& names);
juce::String plainNumber(double value);
juce::String capital(const juce::String& text);
/** "bars 5 to 8", or "bar 5". */
juce::String barsText(int first, int last);

//==============================================================================
/** Finds what the words name in the song. */
class Finder final {
public:
    explicit Finder(const SongFacts& factsToUse) : facts(factsToUse) {}

    /** Every track the words name: "drums and bass", "it", "guitars". Empty when one of them is unknown. */
    std::vector<Track> tracksFor(const juce::String& words) const;
    std::optional<Section> sectionFor(const juce::String& words) const;

private:
    std::vector<Track> oneName(juce::String words) const;

    const SongFacts& facts;
};

/** "Drums and Bass are", "Drums are", but "Bass is". */
bool several(const juce::String& name);
bool several(const std::vector<Track>& tracks);
/** " are " or " is ". */
juce::String areOrIs(const std::vector<Track>& tracks);
juce::StringArray namesOf(const std::vector<Track>& tracks);

/** A section's name. With two of one name, the bar tells which. */
juce::String called(const Section& section, const SongFacts& facts);
/** The section people mean: where the playhead is, or the first of that name. */
std::optional<Section> meantSection(const juce::String& words, const SongFacts& facts, bool herePlease = true);
/** "the intro", "every chorus", "both verses", "the intro and the bridge", "the start". Empty when
    one of them is unknown. In song order, as places in the list of sections. */
std::vector<std::size_t> placesFor(const juce::String& words, const SongFacts& facts);
/** "Verse (bar 5) and Chorus", and inside a sentence "the Verse (bar 5) and Chorus". */
juce::String sectionNames(const std::vector<std::size_t>& places, const SongFacts& facts);
juce::String theSections(const std::vector<std::size_t>& places, const SongFacts& facts);
/** Its first and its last bar. */
std::pair<int, int> barsOf(const Section& section, const SongFacts& facts);
/** The section at the playhead. */
const Section* sectionHere(const SongFacts& facts);
/** "the song", "everything", "it all": every track at once. */
bool isWholeSong(const juce::String& words);

//==============================================================================
juce::var object(std::initializer_list<std::pair<const char*, juce::var>> properties);
juce::var atBeat(double beat);

PlainRequest change(const juce::String& says, const juce::String& done, std::vector<PlainRequest::Step> steps);
/** What was asked is so already, or can't be: a sentence says it, and nothing happens. */
PlainRequest nothingToDo(const juce::String& says);
/** The same, where Auris may still know what was meant. */
PlainRequest nothingKnown(const juce::String& says);
/** Moves something without changing the song, so it has no undo step. */
PlainRequest action(const juce::String& says, std::vector<PlainRequest::Step> steps);

} // namespace kantus::plain
