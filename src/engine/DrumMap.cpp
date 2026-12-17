#include "engine/DrumMap.h"

#include <utility>

namespace kantus {

DrumMap::DrumMap (juce::String mapName)
    : name (std::move (mapName))
{
}

DrumMap& DrumMap::add (DrumPiece piece, int midiNote, juce::String entryName)
{
    entries.push_back ({ midiNote, piece, std::move (entryName) });
    return *this;
}

int DrumMap::noteFor (DrumPiece piece, int fallbackNote) const
{
    for (const auto& entry : entries)
        if (entry.piece == piece)
            return entry.midiNote;

    // Documented articulation fallbacks: a ghost and a rimshot are still a snare,
    // and a pedal hat is still a closed hat.
    if (piece == DrumPiece::snareGhost || piece == DrumPiece::snareRim)
        return noteFor (DrumPiece::snare, fallbackNote);

    if (piece == DrumPiece::hatPedal)
        return noteFor (DrumPiece::hatClosed, fallbackNote);

    return fallbackNote;
}

DrumPiece DrumMap::pieceFor (int midiNote) const
{
    for (const auto& entry : entries)
        if (entry.midiNote == midiNote)
            return entry.piece;

    return DrumPiece::other;
}

bool DrumMap::hasPiece (DrumPiece piece) const
{
    return noteFor (piece, -1) >= 0;
}

bool DrumMap::containsNote (int midiNote) const
{
    for (const auto& entry : entries)
        if (entry.midiNote == midiNote)
            return true;

    return false;
}

} // namespace kantus
