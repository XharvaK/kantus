#pragma once

#include <juce_data_structures/juce_data_structures.h>

namespace kantus::song_repair {

/** Puts values right that no song can have, before the engine builds the song from them: a region
    that is -1 s long, a tempo of "nan", a side chain from channel -7. A bad disk or an editor can
    leave such things in a file, and some of them would take Kantus down while it opens the song.
    Everything else stays as it is. Returns how many values were wrong. */
int putRight(juce::ValueTree& song);

} // namespace kantus::song_repair
