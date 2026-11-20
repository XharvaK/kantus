#include "engine/DrumMap.h"

#include <algorithm>
#include <map>
#include <utility>
#include <vector>

namespace kantus {

juce::String drumPieceName (DrumPiece piece)
{
    switch (piece)
    {
        case DrumPiece::kick:         return "kick";
        case DrumPiece::snare:        return "snare";
        case DrumPiece::sideStick:    return "side stick";
        case DrumPiece::snareGhost:   return "snare ghost";
        case DrumPiece::hatClosed:    return "closed hat";
        case DrumPiece::hatPedal:     return "pedal hat";
        case DrumPiece::hatOpen:      return "open hat";
        case DrumPiece::tomLow:       return "low tom";
        case DrumPiece::tomMid:       return "mid tom";
        case DrumPiece::tomHigh:      return "high tom";
        case DrumPiece::ride:         return "ride";
        case DrumPiece::rideBell:     return "ride bell";
        case DrumPiece::crash:        return "crash";
        case DrumPiece::china:        return "china";
        case DrumPiece::clap:         return "clap";
        case DrumPiece::rim:          return "rim";
        case DrumPiece::shaker:       return "shaker";
        case DrumPiece::tambourine:   return "tambourine";
        case DrumPiece::other:        break;
    }

    return "drum piece";
}

juce::String drumPieceId (DrumPiece piece)
{
    switch (piece)
    {
        case DrumPiece::kick:         return "kick";
        case DrumPiece::snare:        return "snare";
        case DrumPiece::sideStick:    return "sideStick";
        case DrumPiece::snareGhost:   return "snareGhost";
        case DrumPiece::hatClosed:    return "hatClosed";
        case DrumPiece::hatPedal:     return "hatPedal";
        case DrumPiece::hatOpen:      return "hatOpen";
        case DrumPiece::tomLow:       return "tomLow";
        case DrumPiece::tomMid:       return "tomMid";
        case DrumPiece::tomHigh:      return "tomHigh";
        case DrumPiece::ride:         return "ride";
        case DrumPiece::rideBell:     return "rideBell";
        case DrumPiece::crash:        return "crash";
        case DrumPiece::china:        return "china";
        case DrumPiece::clap:         return "clap";
        case DrumPiece::rim:          return "rim";
        case DrumPiece::shaker:       return "shaker";
        case DrumPiece::tambourine:   return "tambourine";
        case DrumPiece::other:        break;
    }

    return "other";
}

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

    // Documented articulation fallbacks: a ghost is still a snare, and a pedal hat
    // is still a closed hat.
    if (piece == DrumPiece::snareGhost)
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

RemapResult DrumMap::remap (const juce::MidiMessageSequence& source, const DrumMap& target) const
{
    RemapResult result;

    std::map<DrumPiece, int> droppedByPiece;
    std::vector<std::pair<double, juce::MidiMessage>> ordered;
    ordered.reserve (static_cast<std::size_t> (source.getNumEvents()) * 2);

    const int numEvents = source.getNumEvents();

    for (int i = 0; i < numEvents; ++i)
    {
        const auto* event = source.getEventPointer (i);

        if (event == nullptr)
            continue;

        const auto& message = event->message;

        if (message.isNoteOn())
        {
            const auto piece = pieceFor (message.getNoteNumber());

            // Notes this map does not recognise are not drum roles, so they pass
            // through untouched.
            if (piece == DrumPiece::other)
            {
                ordered.emplace_back (message.getTimeStamp(), message);

                const int offIndex = source.getIndexOfMatchingKeyUp (i);
                if (offIndex >= 0 && source.getEventPointer (offIndex) != nullptr)
                {
                    const auto& off = source.getEventPointer (offIndex)->message;
                    ordered.emplace_back (off.getTimeStamp(), off);
                }

                continue;
            }

            const int targetNote = target.noteFor (piece, -1);

            if (targetNote < 0)
            {
                ++droppedByPiece[piece];
                continue;
            }

            auto on = message;
            on.setNoteNumber (targetNote);
            ordered.emplace_back (on.getTimeStamp(), on);

            const int offIndex = source.getIndexOfMatchingKeyUp (i);
            if (offIndex >= 0 && source.getEventPointer (offIndex) != nullptr)
            {
                auto off = source.getEventPointer (offIndex)->message;
                off.setNoteNumber (targetNote);
                ordered.emplace_back (off.getTimeStamp(), off);
            }
        }
        else if (message.isNoteOff() || (message.isNoteOn (true) && message.getVelocity() == 0))
        {
            // Note offs travel with the note on that owns them.
            continue;
        }
        else
        {
            // Controller data, including CC4 hi-hat pedal, is map independent.
            ordered.emplace_back (message.getTimeStamp(), message);
        }
    }

    std::stable_sort (ordered.begin(), ordered.end(),
                      [] (const auto& a, const auto& b) { return a.first < b.first; });

    result.messages.ensureStorageAllocated (static_cast<int> (ordered.size()));

    for (const auto& item : ordered)
        result.messages.add (item.second);

    for (const auto& entry : droppedByPiece)
    {
        result.droppedNotes += entry.second;
        result.warnings.add (juce::String (entry.second)
                             + (entry.second == 1 ? " note dropped, no " : " notes dropped, no ")
                             + drumPieceName (entry.first)
                             + " in kit");
    }

    return result;
}

DrumMap DrumMap::generalMidi()
{
    DrumMap map ("General MIDI");

    map.add (DrumPiece::kick, 36, "Bass Drum 1")
       .add (DrumPiece::kick, 35, "Bass Drum 2")
       .add (DrumPiece::sideStick, 37, "Side Stick")
       .add (DrumPiece::snare, 38, "Acoustic Snare")
       .add (DrumPiece::snare, 40, "Electric Snare")
       .add (DrumPiece::clap, 39, "Hand Clap")
       .add (DrumPiece::tomLow, 41, "Low Floor Tom")
       .add (DrumPiece::tomLow, 43, "High Floor Tom")
       .add (DrumPiece::tomMid, 45, "Low Tom")
       .add (DrumPiece::tomMid, 47, "Low-Mid Tom")
       .add (DrumPiece::tomMid, 48, "Hi-Mid Tom")
       .add (DrumPiece::tomHigh, 50, "High Tom")
       .add (DrumPiece::hatClosed, 42, "Closed Hi-Hat")
       .add (DrumPiece::hatPedal, 44, "Pedal Hi-Hat")
       .add (DrumPiece::hatOpen, 46, "Open Hi-Hat")
       .add (DrumPiece::crash, 49, "Crash Cymbal 1")
       .add (DrumPiece::crash, 57, "Crash Cymbal 2")
       .add (DrumPiece::crash, 55, "Splash Cymbal")
       .add (DrumPiece::ride, 51, "Ride Cymbal 1")
       .add (DrumPiece::ride, 59, "Ride Cymbal 2")
       .add (DrumPiece::rideBell, 53, "Ride Bell")
       .add (DrumPiece::china, 52, "Chinese Cymbal")
       .add (DrumPiece::tambourine, 54, "Tambourine")
       .add (DrumPiece::shaker, 82, "Shaker")
       .add (DrumPiece::shaker, 70, "Maracas")
       .add (DrumPiece::rim, 56, "Cowbell");

    return map;
}

DrumMap DrumMap::avlDrumkits()
{
    DrumMap map ("AVL Drumkits");

    // GM layout, written out so the assumption is visible and adjustable.
    map.add (DrumPiece::kick, 36, "Kick")
       .add (DrumPiece::kick, 35, "Kick 2")
       .add (DrumPiece::sideStick, 37, "Side Stick")
       .add (DrumPiece::snare, 38, "Snare")
       .add (DrumPiece::snare, 40, "Snare Rim")
       .add (DrumPiece::clap, 39, "Clap")
       .add (DrumPiece::tomLow, 41, "Floor Tom Low")
       .add (DrumPiece::tomLow, 43, "Floor Tom High")
       .add (DrumPiece::tomMid, 45, "Tom Low")
       .add (DrumPiece::tomMid, 47, "Tom Mid")
       .add (DrumPiece::tomMid, 48, "Tom Mid High")
       .add (DrumPiece::tomHigh, 50, "Tom High")
       .add (DrumPiece::hatClosed, 42, "Closed Hat")
       .add (DrumPiece::hatPedal, 44, "Pedal Hat")
       .add (DrumPiece::hatOpen, 46, "Open Hat")
       .add (DrumPiece::crash, 49, "Crash Left")
       .add (DrumPiece::crash, 57, "Crash Right")
       .add (DrumPiece::ride, 51, "Ride")
       .add (DrumPiece::ride, 59, "Ride 2")
       .add (DrumPiece::rideBell, 53, "Ride Bell")
       .add (DrumPiece::china, 52, "China")
       .add (DrumPiece::tambourine, 54, "Tambourine")
       .add (DrumPiece::shaker, 82, "Shaker");

    return map;
}

DrumMap DrumMap::tr808()
{
    DrumMap map ("TR-808");

    map.add (DrumPiece::kick, 36, "Bass Drum")
       .add (DrumPiece::snare, 38, "Snare")
       .add (DrumPiece::rim, 37, "Rim Shot")
       .add (DrumPiece::clap, 39, "Hand Clap")
       .add (DrumPiece::hatClosed, 42, "Closed Hat")
       .add (DrumPiece::hatPedal, 44, "Pedal Hat")
       .add (DrumPiece::hatOpen, 46, "Open Hat")
       .add (DrumPiece::tomLow, 45, "Low Tom")
       .add (DrumPiece::tomMid, 47, "Mid Tom")
       .add (DrumPiece::tomHigh, 50, "High Tom")
       .add (DrumPiece::crash, 49, "Cymbal")
       .add (DrumPiece::ride, 51, "Cymbal as Ride")
       .add (DrumPiece::tambourine, 54, "Tambourine")
       .add (DrumPiece::shaker, 70, "Maracas");

    return map;
}

DrumMap DrumMap::mtPowerDrumKit()
{
    DrumMap map ("MT Power Drum Kit 2");

    // GM note numbers, with the plugin's own articulation labels.
    map.add (DrumPiece::kick, 36, "Kick")
       .add (DrumPiece::sideStick, 37, "Side Stick")
       .add (DrumPiece::snare, 38, "Snare")
       .add (DrumPiece::snare, 40, "Snare Rim")
       .add (DrumPiece::clap, 39, "Clap")
       .add (DrumPiece::tomLow, 41, "Floor Tom")
       .add (DrumPiece::tomLow, 43, "Floor Tom High")
       .add (DrumPiece::tomMid, 45, "Tom 1")
       .add (DrumPiece::tomMid, 47, "Tom 2")
       .add (DrumPiece::tomMid, 48, "Tom 3")
       .add (DrumPiece::tomHigh, 50, "Tom 4")
       .add (DrumPiece::hatClosed, 42, "Closed Hat")
       .add (DrumPiece::hatPedal, 44, "Pedal Hat")
       .add (DrumPiece::hatOpen, 46, "Open Hat")
       .add (DrumPiece::crash, 49, "Crash Left")
       .add (DrumPiece::crash, 57, "Crash Right")
       .add (DrumPiece::ride, 51, "Ride")
       .add (DrumPiece::rideBell, 53, "Ride Bell")
       .add (DrumPiece::china, 52, "China")
       .add (DrumPiece::tambourine, 54, "Tambourine")
       .add (DrumPiece::shaker, 82, "Shaker");

    return map;
}

} // namespace kantus
