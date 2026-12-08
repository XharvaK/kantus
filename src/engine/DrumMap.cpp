#include "engine/DrumMap.h"

#include <algorithm>
#include <map>
#include <utility>
#include <vector>

namespace kantus {

namespace {

VelocityCurveProfile identityCurve()
{
    VelocityCurveProfile curve;
    curve.points = { { 1, 1 }, { 127, 127 } };
    return curve;
}

} // namespace

int VelocityCurveProfile::map (int velocity) const
{
    const int input = juce::jlimit (1, 127, velocity);

    if (points.empty())
        return input;

    if (input <= points.front().first)
        return juce::jlimit (1, 127, points.front().second);

    if (input >= points.back().first)
        return juce::jlimit (1, 127, points.back().second);

    for (std::size_t i = 1; i < points.size(); ++i)
    {
        const auto& lower = points[i - 1];
        const auto& upper = points[i];

        if (input <= upper.first)
        {
            const double span = static_cast<double> (upper.first - lower.first);

            if (span <= 0.0)
                return juce::jlimit (1, 127, upper.second);

            const double t = static_cast<double> (input - lower.first) / span;
            const double value = static_cast<double> (lower.second)
                                 + t * static_cast<double> (upper.second - lower.second);

            return juce::jlimit (1, 127, juce::roundToInt (value));
        }
    }

    return input;
}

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
        case DrumPiece::snareRim:     return "snare rimshot";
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
        case DrumPiece::snareRim:     return "snareRim";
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

DrumMap& DrumMap::addHandPercussion (int gmKey, int kitKey)
{
    if (handKeyFor (gmKey) < 0)
        handPercussion.emplace_back (gmKey, kitKey);

    return *this;
}

int DrumMap::handKeyFor (int gmKey) const noexcept
{
    for (const auto& [from, to] : handPercussion)
        if (from == gmKey)
            return to;

    return -1;
}

bool DrumMap::declaresHandPercussion() const noexcept
{
    return ! handPercussion.empty();
}

int DrumMap::cc4Value (double openness) const
{
    const double amount = juce::jlimit (0.0, 1.0, openness);
    const int closedHigh = juce::jlimit (0, 127, juce::roundToInt (110.0 - 100.0 * amount));

    return cc4ClosedIsHigh ? closedHigh : 127 - closedHigh;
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

    // The generator's own tom pitches (43, 47, 50) come first, so a GM to GM remap
    // keeps the three toms on their numbers.
    map.add (DrumPiece::kick, 36, "Bass Drum 1")
       .add (DrumPiece::kick, 35, "Bass Drum 2")
       .add (DrumPiece::sideStick, 37, "Side Stick")
       .add (DrumPiece::snare, 38, "Acoustic Snare")
       .add (DrumPiece::clap, 39, "Hand Clap")
       .add (DrumPiece::snareRim, 40, "Electric Snare")
       .add (DrumPiece::tomLow, 43, "High Floor Tom")
       .add (DrumPiece::tomLow, 41, "Low Floor Tom")
       .add (DrumPiece::tomMid, 47, "Low-Mid Tom")
       .add (DrumPiece::tomMid, 45, "Low Tom")
       .add (DrumPiece::tomHigh, 50, "High Tom")
       .add (DrumPiece::tomHigh, 48, "Hi-Mid Tom")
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

    // The standard GM percussion keys that no role claims are hand percussion, and a GM bank
    // plays them on their own numbers.
    for (int key = 58; key <= 81; ++key)
        if (! map.containsNote (key))
            map.addHandPercussion (key, key);

    map.setVelocityCurve (identityCurve());
    return map;
}

DrumMap DrumMap::avlDrumkits()
{
    DrumMap map ("AVL Drumkits");

    // Measured from Black_Pearl_2023_repack.sfz. Red_Zeppelin_2023_repack.sfz has the
    // same key layout with its own sample names. Keys 35 (StickClick), 48 (HatSwish),
    // 50, 52 and 58 (chokes) are not bound, so they never play a role.
    map.add (DrumPiece::kick, 36, "Kick")
       .add (DrumPiece::sideStick, 37, "Side Stick")
       .add (DrumPiece::snare, 38, "Snare")
       .add (DrumPiece::snareRim, 40, "Snare Edge")
       .add (DrumPiece::clap, 39, "Hand Clap")
       .add (DrumPiece::tomLow, 43, "Floor Tom Edge")
       .add (DrumPiece::tomLow, 41, "Floor Tom")
       .add (DrumPiece::tomMid, 45, "Tom")
       .add (DrumPiece::tomHigh, 47, "Tom Edge")
       .add (DrumPiece::hatClosed, 42, "Closed Hat")
       .add (DrumPiece::hatPedal, 44, "Pedal Hat")
       .add (DrumPiece::hatOpen, 46, "Semi Open Hat")
       .add (DrumPiece::crash, 49, "Crash 1")
       .add (DrumPiece::crash, 57, "Crash 2")
       .add (DrumPiece::crash, 60, "Crash 3")
       .add (DrumPiece::crash, 55, "Splash")
       .add (DrumPiece::ride, 51, "Ride")
       .add (DrumPiece::ride, 59, "Ride Shank")
       .add (DrumPiece::rideBell, 53, "Ride Bell")
       .add (DrumPiece::china, 62, "China")
       .add (DrumPiece::tambourine, 54, "Tambourine")
       .add (DrumPiece::shaker, 61, "Maraca")
       .add (DrumPiece::other, 56, "Cowbell");

    // Measured snare layers, identical in both kits: 1-26, 27-52, 53-77, 78-102 and
    // 103-127. Ghosts (20..44) land at 11..24, inside the soft layer. 60..80 land in
    // the third layer (58..72). Accents from 100 up land in the top layer (103 up).
    VelocityCurveProfile curve;
    curve.points = { { 1, 1 }, { 44, 24 }, { 60, 58 }, { 80, 72 }, { 100, 103 }, { 127, 127 } };
    map.setVelocityCurve (curve);
    return map;
}

DrumMap DrumMap::tr808()
{
    DrumMap map ("TR-808");

    // Measured from TR808.sfz. Its key= values are note names with C4 = 60:
    // C2 36, Db2 37, D2 38, Eb2 39, F2 41, Gb2 42, Bb2 46, B2 47, C3 48, Eb3 51,
    // Ab3 56, D4 62, Eb4 63, E4 64, Bb4 70, Eb5 75.
    map.add (DrumPiece::kick, 36, "Bass Drum")
       .add (DrumPiece::rim, 37, "Rim Shot")
       .add (DrumPiece::snare, 38, "Snare")
       .add (DrumPiece::clap, 39, "Hand Clap")
       .add (DrumPiece::tomLow, 41, "Low Tom")
       .add (DrumPiece::hatClosed, 42, "Closed Hat")
       .add (DrumPiece::hatOpen, 46, "Open Hat")
       .add (DrumPiece::tomMid, 47, "Mid Tom")
       .add (DrumPiece::tomHigh, 48, "High Tom")
       .add (DrumPiece::crash, 51, "Cymbal")
       .add (DrumPiece::ride, 51, "Cymbal as Ride")
       .add (DrumPiece::other, 56, "Cowbell")
       .add (DrumPiece::other, 62, "Low Conga")
       .add (DrumPiece::other, 63, "Mid Conga")
       .add (DrumPiece::other, 64, "High Conga")
       .add (DrumPiece::shaker, 70, "Maracas")
       .add (DrumPiece::other, 75, "Claves");

    map.setVelocityCurve (identityCurve());
    return map;
}

DrumMap DrumMap::salamanderDrumkit()
{
    DrumMap map ("Salamander Drumkit");

    // Measured from ALL.sfz, a single file with no includes. Chokes (51, 54, 56, 58,
    // 61), bellchime 64 and snare off 37 and 39 are not bound.
    map.add (DrumPiece::kick, 36, "Kick 2")
       .add (DrumPiece::kick, 35, "Kick")
       .add (DrumPiece::snare, 38, "Snare 2")
       .add (DrumPiece::snare, 40, "Snare 1")
       .add (DrumPiece::sideStick, 41, "Snare Stick")
       .add (DrumPiece::hatClosed, 42, "Closed Hat")
       .add (DrumPiece::hatPedal, 44, "Pedal Hat")
       .add (DrumPiece::hatOpen, 46, "Open Hat")
       // The kit has two toms on disk (loTom 43, hiTom 45), so the rule for two toms
       // applies: tomLow takes the lower one and both tomMid and tomHigh take the higher.
       .add (DrumPiece::tomLow, 43, "Low Tom")
       .add (DrumPiece::tomMid, 45, "High Tom")
       .add (DrumPiece::tomHigh, 45, "High Tom")
       .add (DrumPiece::ride, 52, "Ride 1")
       .add (DrumPiece::ride, 48, "Ride 2")
       .add (DrumPiece::rideBell, 53, "Ride 1 Bell")
       .add (DrumPiece::rideBell, 49, "Ride 2 Bell")
       .add (DrumPiece::crash, 55, "Crash 1")
       .add (DrumPiece::crash, 57, "Crash 2")
       .add (DrumPiece::crash, 62, "Crash 3")
       .add (DrumPiece::crash, 63, "Splash")
       .add (DrumPiece::crash, 50, "Ride 2 Crash")
       .add (DrumPiece::china, 59, "China 1")
       .add (DrumPiece::china, 60, "China 2")
       .add (DrumPiece::other, 47, "Cowbell");

    // Measured snare layers: ghost 1-29, mezzo piano 30-59, forte 60-100 and
    // fortissimo 101-127. Ghosts (20..44) land at 13..27, inside the ghost layer.
    // 60..80 land in forte (62..80), and accents from 100 up land in fortissimo.
    VelocityCurveProfile curve;
    curve.points = { { 1, 1 }, { 44, 27 }, { 60, 62 }, { 80, 80 }, { 100, 101 }, { 127, 127 } };
    map.setVelocityCurve (curve);
    return map;
}

DrumMap DrumMap::rolandTd11()
{
    DrumMap map ("Roland TD-11");

    map.add (DrumPiece::kick, 36, "Kick")
       .add (DrumPiece::snare, 38, "Snare Head")
       .add (DrumPiece::snareRim, 40, "Snare Rim")
       .add (DrumPiece::sideStick, 37, "Cross Stick")
       .add (DrumPiece::hatClosed, 42, "Hat Bow")
       .add (DrumPiece::hatClosed, 22, "Hat Edge")
       .add (DrumPiece::hatOpen, 46, "Hat Open Bow")
       .add (DrumPiece::hatOpen, 26, "Hat Open Edge")
       .add (DrumPiece::hatPedal, 44, "Hat Pedal")
       .add (DrumPiece::tomHigh, 48, "Tom 1")
       .add (DrumPiece::tomHigh, 50, "Tom 1 Rim")
       .add (DrumPiece::tomMid, 45, "Tom 2")
       .add (DrumPiece::tomMid, 47, "Tom 2 Rim")
       .add (DrumPiece::tomLow, 43, "Tom 3")
       .add (DrumPiece::tomLow, 58, "Tom 3 Rim")
       .add (DrumPiece::crash, 49, "Crash 1")
       .add (DrumPiece::crash, 55, "Crash 1 Edge")
       .add (DrumPiece::crash, 57, "Crash 2")
       .add (DrumPiece::crash, 52, "Crash 2 Edge")
       .add (DrumPiece::ride, 51, "Ride")
       .add (DrumPiece::ride, 59, "Ride Edge")
       .add (DrumPiece::rideBell, 53, "Ride Bell");

    map.setVelocityCurve (identityCurve());
    return map;
}

DrumMap DrumMap::mtPowerDrumKit()
{
    DrumMap map ("MT Power Drum Kit 2");

    // GM note numbers, with the plugin's own articulation labels.
    map.add (DrumPiece::kick, 36, "Kick")
       .add (DrumPiece::sideStick, 37, "Side Stick")
       .add (DrumPiece::snare, 38, "Snare")
       .add (DrumPiece::snare, 40, "Snare 2")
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

    map.setVelocityCurve (identityCurve());
    return map;
}

DrumMap DrumMap::swirlyDrums()
{
    DrumMap map ("Swirly Drums");

    map.add (DrumPiece::kick, 36, "Kick")
       .add (DrumPiece::snare, 38, "Snare")
       .add (DrumPiece::snareRim, 40, "Snare Edge")
       .add (DrumPiece::sideStick, 39, "Brush Dig")
       .add (DrumPiece::hatClosed, 42, "Hat Tight")
       .add (DrumPiece::hatPedal, 44, "Hat Foot")
       .add (DrumPiece::hatOpen, 46, "Hat Open")
       .add (DrumPiece::tomLow, 41, "Floor Tom")
       .add (DrumPiece::tomMid, 45, "Mid Tom")
       .add (DrumPiece::tomHigh, 47, "High Tom")
       .add (DrumPiece::crash, 49, "Crash")
       .add (DrumPiece::ride, 51, "Ride")
       .add (DrumPiece::tambourine, 54, "Hat Splash");

    map.setCc4ClosedIsHigh (false);
    map.setVelocityCurve (identityCurve());
    return map;
}

DrumMap DrumMap::freepatsWorld()
{
    DrumMap map ("FreePats World Percussion");

    // Keys read from WorldPercussion.sfz, not its README. The hand percussion table answers
    // the keys the percussion generator writes; a GM maracas is the kit's maracas (67), not
    // its egg shaker, and a cowbell or agogo rings the claves (60) so the bell timeline survives.
    map.add (DrumPiece::clap, 59, "Hand Clap")
       .add (DrumPiece::tambourine, 57, "Tambourine")
       .add (DrumPiece::shaker, 55, "Egg Shaker Fast");

    map.addHandPercussion (64, 63)
       .addHandPercussion (63, 64)
       .addHandPercussion (62, 65)
       .addHandPercussion (61, 53)
       .addHandPercussion (60, 52)
       .addHandPercussion (75, 60)
       .addHandPercussion (70, 67)
       .addHandPercussion (82, 55)
       .addHandPercussion (69, 56)
       .addHandPercussion (76, 61)
       .addHandPercussion (54, 57)
       .addHandPercussion (56, 60)
       .addHandPercussion (67, 60);

    map.setVelocityCurve (identityCurve());
    return map;
}

DrumMap DrumMap::freepatsDarbuka()
{
    DrumMap map ("FreePats Darbuka");

    // The same SFZ as freepatsWorld(). Doum, tek and pa answer the darbuka and bongo keys;
    // the other hand percussion has no darbuka sound and is dropped.
    map.add (DrumPiece::clap, 59, "Hand Clap")
       .add (DrumPiece::tambourine, 57, "Tambourine (riq stand-in)")
       .add (DrumPiece::shaker, 55, "Egg Shaker Fast");

    map.addHandPercussion (64, 69)
       .addHandPercussion (63, 70)
       .addHandPercussion (62, 71)
       .addHandPercussion (61, 69)
       .addHandPercussion (60, 70)
       .addHandPercussion (54, 57);

    map.setVelocityCurve (identityCurve());
    return map;
}

DrumMap DrumMap::byId (const juce::String& id)
{
    const auto key = id.trim().toLowerCase();

    if (key == "avl")             return avlDrumkits();
    if (key == "808")             return tr808();
    if (key == "salamander")      return salamanderDrumkit();
    if (key == "td11")            return rolandTd11();
    if (key == "mtpower")         return mtPowerDrumKit();
    if (key == "swirly")          return swirlyDrums();
    if (key == "freepats-world")  return freepatsWorld();
    if (key == "freepats-darbuka") return freepatsDarbuka();

    return generalMidi();
}

juce::StringArray DrumMap::ids()
{
    return { "gm", "avl", "808", "salamander", "td11", "mtpower", "swirly", "freepats-world", "freepats-darbuka" };
}

void DrumMap::setPieceCurve (DrumPiece piece, VelocityCurveProfile curve)
{
    const auto index = static_cast<std::size_t> (piece);

    if (index < pieceCurves.size())
        pieceCurves[index] = std::move (curve);
}

bool DrumMap::hasPieceCurve (DrumPiece piece) const noexcept
{
    const auto index = static_cast<std::size_t> (piece);

    return index < pieceCurves.size() && ! pieceCurves[index].points.empty();
}

int DrumMap::mapVelocity (DrumPiece piece, int velocity) const
{
    const auto index = static_cast<std::size_t> (piece);

    if (index < pieceCurves.size() && ! pieceCurves[index].points.empty())
        return pieceCurves[index].map (velocity);

    return velocityCurveProfile.map (velocity);
}

} // namespace kantus

