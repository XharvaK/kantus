#pragma once

#include "engine/BandContext.h"
#include "engine/DrummerGenerator.h"
#include "engine/PhraseBank.h"

#include <cstdint>
#include <vector>

namespace kantus {

/** What one played region asks for: a role and genre, the region length and the player's dials. */
struct PhraseRequest
{
    juce::String role, genre;
    int bars = 8;
    double intensity = 0.5, complexity = 0.5, dynamics = 0.5;
    int lowestNote = -1, highestNote = -1;   // -1: the role's default range
    std::uint32_t seed = 1;
};

/**
    Plays real phrases from the PhraseBank, re-pitched and re-timed to the song.

    Planning lays whole phrases over the region in the form A, A', B, A per section, with the
    bass locked to followed kicks and the drums filled at the end of every eight bars. Rendering
    keeps every phrase's own played timing, then bends it to the song's chords: bass roles
    resolve to the chord tones under each note, keys and guitar solve voicings with a beam search
    so the parts move by the smallest sensible distance.

    Every draw is keyed by a musical coordinate, so the same request and context always give the
    same notes.
*/
class PhrasePlayer
{
public:
    static PhraseRequest requestFromVar (const juce::String& role, const juce::var& recipe,
                                         const BandContext& context);

    static std::vector<PlayerEvent> generate (const PhraseRequest&, const BandContext&,
                                              const PhraseBank& = PhraseBank::shared());
    static std::vector<DrumNote> generateDrums (const PhraseRequest&, const BandContext&,
                                                const PhraseBank& = PhraseBank::shared());

    struct Placed
    {
        const Phrase* phrase = nullptr;
        double startBeat = 0.0;
        int firstBar = 0;
        int bars = 0;
    };

    /** partners, for a drummer, are the genre's bass phrases: in the genres where the bass locks to
        the kick, a section groove is chosen with a kick pattern those basses can lock to. */
    static std::vector<Placed> plan (const std::vector<Phrase>& pool, const PhraseRequest&,
                                     const BandContext&, const std::vector<Phrase>* partners = nullptr);
};

} // namespace kantus
