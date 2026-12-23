#pragma once

#include "engine/PlainWords.h"

#include <functional>

/** The readers of plain requests, each for one kind of thing people ask for. Every one takes the
    sentence as readable() leaves it and gives a request, or nothing when it is about something else.
    PlainRequest::understand asks them in turn. Message thread only. */
namespace kantus::plain {

// PlainMixWords.cpp: how it sounds.
Request loudness(const juce::String& s, const SongFacts& facts);
Request muteOrSolo(const juce::String& s, const SongFacts& facts);
Request pan(const juce::String& s, const SongFacts& facts);
Request effect(const juce::String& s, const SongFacts& facts);
/** "more reverb on the vocals", "no echo on the guitar", "compress the vocals". */
Request effectAmount(const juce::String& s, const SongFacts& facts);
/** "make the bass warmer", "the guitar is too harsh", "cut the lows on the piano". */
Request tone(const juce::String& s, const SongFacts& facts);
/** "fade out at the end", "fade the piano in", "fade the drums out in the outro". */
Request fade(const juce::String& s, const SongFacts& facts);
/** "vocals louder in the chorus", "make the bridge quieter". */
Request loudnessInSections(const juce::String& s, const SongFacts& facts);
/** "sidechain the bass to the drums". */
Request makeRoom(const juce::String& s, const SongFacts& facts);

// PlainSongWords.cpp: where it goes.
Request goSomewhere(const juce::String& s, const SongFacts& facts);
Request loop(const juce::String& s, const SongFacts& facts);
Request chords(const juce::String& typed, const SongFacts& facts);
Request repeatChords(const juce::String& s, const SongFacts& facts);
/** "change the chord at bar 3 to Dm", "make the second chord a G7". */
Request oneChord(const juce::String& typed, const SongFacts& facts);
/** "what chords are these", "what key is this in": the answer is the request's words. */
Request questions(const juce::String& s, const SongFacts& facts);
/** "write chords for a sad song", "a chord progression in A minor". The same words again give the next one. */
Request chordIdea(const juce::String& typed, const juce::String& s, const SongFacts& facts);
/** "up 2 semitones", "transpose the piano down an octave", "change the key to E minor". */
Request otherKey(const juce::String& typed, const juce::String& s, const SongFacts& facts);
Request copyBars(const juce::String& s, const SongFacts& facts);
/** "insert 4 bars at bar 9", "delete bars 9 to 12", "make the intro 4 bars long", "end the song here". */
Request moreOrFewerBars(const juce::String& s, const SongFacts& facts);
/** "move this to bar 9", "copy it to the chorus", "delete this": the regions that are selected. */
Request moveRegions(const juce::String& s, const SongFacts& facts);
Request section(const juce::String& s, const SongFacts& facts);
Request whoPlays(const juce::String& typed, const juce::String& readableWords, const SongFacts& facts);
/** The same by bars: "mute the drums in bar 8", "no bass for 4 bars", "the drums come in at bar 9". */
Request whoPlaysInBars(const juce::String& s, const SongFacts& facts);
Request arrange(const juce::String& s, const SongFacts& facts);

// PlainLeadInWords.cpp
/** "build up to the chorus", "stop everything for a beat before the drop", "no riser before the bridge". */
Request leadIn(const juce::String& s, const SongFacts& facts);

// PlainPlayerWords.cpp: tracks and who plays them.
Request otherSound(const juce::String& s, const SongFacts& facts);
/** "another take of the bass", "make the drums busier", "change the drums to something jazzy". */
Request playDifferently(const juce::String& s, const SongFacts& facts);
/** "duplicate the bass", "delete the guitar", "quantize the piano", "turn the guitar into notes". */
Request wholeTrack(const juce::String& s, const SongFacts& facts);
Request players(const juce::String& s, const SongFacts& facts);
Request newTrack(const juce::String& typed, const juce::String& s, const SongFacts& facts);

// PlainMissing.cpp
using SentenceReader = std::function<Request(const SongFacts&)>;
/** Words that are only not plain because they name a section or an instrument the song doesn't have,
    or one word for several tracks: the answer says which. `read` reads them again with other facts,
    and `works` says whether other words would do something. */
Request whatIsMissing(const juce::String& s, const SongFacts& facts, const SentenceReader& read,
                      const std::function<bool(const juce::String& words)>& works);

} // namespace kantus::plain
