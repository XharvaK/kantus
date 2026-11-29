#pragma once

#include "engine/BandContext.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus::songending {

/**
    N2: how a Session Player stops at the end of a song, and the rules that keep every region inside its
    own length.

    A region that holds the song's final bar (BandContext::holdsSongEnd) ends on that bar's beat 1:
        generic      drums one beat-1 hit (kick and crash, kick and ride for jazz), bass the final chord's
                     bass note held to the bar end, keys the final chord held, synth one stab on beat 1.
                     The bar before ends with a drum fill in its last beat and a one-beat bass approach.
        pop          drums a fill into a beat-1 kick and crash, bass the low root to the bar end, keys a
                     wide tonic add9 rolled and held on the pedal.
        funk         drums a 16th pickup on "a" of beat 4 before a beat-1 stinger, bass an octave pop,
                     keys a 9th stab; every note is 0.15 beats long.
        ballad       drums a soft kick and rim with no crash in the last two bars, bass the walk
                     5 4 3 1 of the final chord in the bar before, then a whole-bar hold, keys an ascending
                     roll on a maj9 bell in MIDI 74 to 81.

    Every region, ending or not, starts no note in its last half beat when no clip follows it on its track,
    and clips every note to the region end.

    Nothing here draws random numbers: the endings are fixed patterns, so they are the same on every run
    and bars before the final two bars are not touched.
*/

/** The style family an ending follows. Styles without their own ending are generic. */
enum class Family { generic, pop, funk, ballad };

/** The family of a player type and style: drummer pop, bass popModern, keys blockChords and so on. */
Family familyOf (const juce::String& type, const juce::String& style);

/** Applies the song end and the region end rules to the events of one region, in region beats (quarter
    beats). Events of a region that holds the song end are replaced in its final bar; the rest of the
    region is only trimmed. */
std::vector<PlayerEvent> apply (const juce::String& type, const juce::String& style,
                                const BandContext& context, std::vector<PlayerEvent> events);

} // namespace kantus::songending
