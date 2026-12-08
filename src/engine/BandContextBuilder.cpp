#include "engine/BandContextBuilder.h"

#include "engine/ChordController.h"
#include "engine/ChordDetector.h"
#include "engine/ComposeEngine.h"
#include "engine/DrumMachineKitController.h"
#include "engine/DrumMap.h"
#include "engine/FlexController.h"
#include "engine/MarkerController.h"
#include "engine/PlayerBeatMap.h"
#include "engine/StrongBeats.h"

#include <algorithm>
#include <set>
#include <cmath>
#include <limits>

namespace kantus {
namespace {

const juce::Identifier kBandBrain ("KANTUS_BAND_BRAIN");
const juce::Identifier kRegionChords ("REGION_CHORDS");
const juce::Identifier kChord ("CHORD");
const juce::Identifier kSectionEnergy ("SECTION_ENERGY");
const juce::Identifier kPlayerNode ("PLAYER");
const juce::Identifier kBandSeed ("bandSeed");

// Every beat in this file is a quarter beat from the edit start (the BandContext unit). The edit's
// clip positions are engine beats, so they convert here. See PlayerBeatMap.h.
double clipStartBeat (const te::Clip& clip)
{
    return playerbeats::engineToQuarter (clip.edit.tempoSequence,
                                         clip.edit.tempoSequence.toBeats (clip.getPosition().getStart()).inBeats());
}

double clipEndBeat (const te::Clip& clip)
{
    return playerbeats::engineToQuarter (clip.edit.tempoSequence,
                                         clip.edit.tempoSequence.toBeats (clip.getPosition().getEnd()).inBeats());
}

juce::ValueTree playerNodeOf (const te::Clip& clip)
{
    return clip.state.getChildWithName (kPlayerNode);
}

ChordSpan spanFromSymbol (const juce::String& symbol, double start, double end)
{
    ChordSpan span;
    span.startBeat = start;
    span.endBeat = end;
    span.symbol = symbol.trim();

    if (const auto parsed = ComposeEngine::parseChordSymbol (symbol))
    {
        span.rootPc = parsed->rootPc;
        span.bassPc = parsed->bassPc;
        span.intervals = parsed->intervals;
        span.noChord = parsed->noChord;
    }

    std::sort (span.intervals.begin(), span.intervals.end());

    // W0-7: an N.C. span has no chord tones at all, so the root is not added back.
    if (! span.noChord && (span.intervals.empty() || span.intervals.front() != 0))
        span.intervals.insert (span.intervals.begin(), 0);

    return span;
}

/** K1: one chord per bar for a region with no chords anywhere, chosen by style family and
    mode, so the band moves instead of holding the key's tonic for the whole region. The
    progression runs on the song's absolute bar, so neighbouring regions continue it. */
struct DefaultChord { int degree; const char* quality; };

const std::vector<DefaultChord>& defaultProgressionFor (const juce::String& style, bool minor)
{
    static const std::vector<DefaultChord> popMajor   { {0,""},{7,""},{9,"m"},{5,""},{0,""},{7,""},{5,""},{7,""} };
    static const std::vector<DefaultChord> popMinor   { {0,"m"},{8,""},{3,""},{10,""},{0,"m"},{8,""},{5,"m"},{7,""} };
    static const std::vector<DefaultChord> rockMajor  { {0,""},{10,""},{5,""},{0,""},{0,""},{10,""},{5,""},{7,""} };
    static const std::vector<DefaultChord> rockMinor  { {0,"m"},{10,""},{8,""},{10,""},{0,"m"},{10,""},{8,""},{7,""} };
    static const std::vector<DefaultChord> jazzMajor  { {2,"m7"},{7,"7"},{0,"maj7"},{9,"7"},{2,"m7"},{7,"7"},{0,"maj7"},{0,"maj7"} };
    static const std::vector<DefaultChord> jazzMinor  { {2,"m7b5"},{7,"7"},{0,"m7"},{0,"m7"},{2,"m7b5"},{7,"7"},{0,"m7"},{8,"7"} };
    static const std::vector<DefaultChord> funkMajor  { {0,"7"},{0,"7"},{5,"7"},{0,"7"},{0,"7"},{0,"7"},{5,"7"},{7,"7"} };
    static const std::vector<DefaultChord> funkMinor  { {0,"m7"},{0,"m7"},{5,"7"},{0,"m7"},{0,"m7"},{0,"m7"},{5,"7"},{7,"7"} };
    static const std::vector<DefaultChord> bluesMajor { {0,"7"},{5,"7"},{0,"7"},{0,"7"},{5,"7"},{5,"7"},{0,"7"},{7,"7"} };

    const auto s = style.toLowerCase();
    const auto has = [&s] (std::initializer_list<const char*> words)
    {
        for (const auto* w : words)
            if (s.contains (w))
                return true;
        return false;
    };

    if (has ({ "jazz", "swing", "bossa", "bebop", "lounge" }))   return minor ? jazzMinor : jazzMajor;
    if (has ({ "blues", "shuffle" }))                            return minor ? funkMinor : bluesMajor;
    if (has ({ "funk", "soul", "disco", "motown", "rnb" }))      return minor ? funkMinor : funkMajor;
    if (has ({ "rock", "punk", "metal", "grunge", "indie" }))    return minor ? rockMinor : rockMajor;
    return minor ? popMinor : popMajor;
}

juce::String defaultProgressionName (const juce::String& style, bool minor)
{
    static const char* romanMajor[12] = { "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII" };
    juce::StringArray parts;
    const auto& prog = defaultProgressionFor (style, minor);
    for (std::size_t i = 0; i < 4 && i < prog.size(); ++i)
    {
        const auto& c = prog[i];
        juce::String roman (romanMajor[((c.degree % 12) + 12) % 12]);
        const juce::String q (c.quality);
        if (q.startsWith ("m") && ! q.startsWith ("maj"))
            roman = roman.toLowerCase() + q.substring (1);
        else
            roman += q;
        parts.add (roman);
    }
    return parts.joinIntoString ("-");
}

/** Inverse of BandContext::swungBeat: the even grid position an as-played onset came from.
    Snapping uses this so a swung off-eighth returns to its straight 16th slot instead of
    landing on the next slot (the "a" of the beat) with a large negative offset. */
double straightenSwing (double beat, const BandContext& frame)
{
    const double swing = juce::jlimit (0.0, 1.0, frame.pocket.swing);

    if (swing <= 0.0)
        return beat;

    const double grid = frame.pocket.swingSixteenths ? 0.25 : 0.5;   // one swung pair spans 2 * grid
    const double pair = grid * 2.0;
    const double split = grid + swing * grid / 3.0;
    const double pairStart = std::floor ((beat + 1.0e-9) / pair) * pair;
    const double inPair = beat - pairStart;

    if (inPair < split)
        return pairStart + inPair * (grid / split);

    return pairStart + grid + (inPair - split) * (grid / (pair - split));
}

bool isMinorScale (te::Scale::ScaleType type)
{
    switch (type)
    {
        case te::Scale::minor:
        case te::Scale::aeolian:
        case te::Scale::dorian:
        case te::Scale::phrygian:
        case te::Scale::locrian:
        case te::Scale::melodicMinor:
        case te::Scale::harmonicMinor:
            return true;
        default:
            return false;
    }
}

/** The fills the followed drummer's PLAYER receipts recorded, in region beats.

    Each Drummer region writes lastFillSpans as JSON: one entry per bar with fill notes,
    relative to that clip. The spans are clipped to this region and merged, so a fill
    crossing a clip edge arrives as one span. */
std::vector<FillSpan> drummerFillSpans (const te::Edit& edit, te::EditItemID trackId,
                                        double regionStartBeat, double regionLengthBeats)
{
    std::vector<FillSpan> spans;
    auto* track = dynamic_cast<te::ClipTrack*> (te::findTrackForID (edit, trackId));

    if (track == nullptr)
        return spans;

    const double regionEnd = regionStartBeat + regionLengthBeats;

    for (auto* clip : track->getClips())
    {
        auto* midi = dynamic_cast<te::MidiClip*> (clip);

        if (midi == nullptr)
            continue;

        const auto player = playerNodeOf (*midi);

        if (player.getProperty ("type").toString() != "drummer")
            continue;

        const auto raw = player.getProperty ("lastFillSpans").toString();

        if (raw.isEmpty())
            continue;

        const auto parsed = juce::JSON::parse (raw);
        const auto* list = parsed.getArray();

        if (list == nullptr)
            continue;

        const double clipStart = clipStartBeat (*midi);

        for (const auto& entry : *list)
        {
            if (! entry.isObject())
                continue;

            const double localStart = static_cast<double> (entry.getProperty (juce::Identifier ("startBeats"), 0.0));
            const double length = static_cast<double> (entry.getProperty (juce::Identifier ("lengthBeats"), 0.0));
            const double from = juce::jmax (regionStartBeat, clipStart + localStart);
            const double to = juce::jmin (regionEnd, clipStart + localStart + juce::jmax (0.0, length));

            if (to > from + 1.0e-6)
                spans.push_back ({ from - regionStartBeat, to - regionStartBeat });
        }
    }

    std::sort (spans.begin(), spans.end(), [] (const FillSpan& a, const FillSpan& b)
    {
        if (a.startBeat != b.startBeat)
            return a.startBeat < b.startBeat;

        return a.endBeat < b.endBeat;
    });

    std::vector<FillSpan> merged;

    for (const auto& span : spans)
    {
        if (! merged.empty() && span.startBeat <= merged.back().endBeat + 1.0e-6)
            merged.back().endBeat = juce::jmax (merged.back().endBeat, span.endBeat);
        else
            merged.push_back (span);
    }

    return merged;
}

bool clipLooksLikeDrums (const te::MidiClip& midi, bool drummerClip)
{
    if (drummerClip)
        return true;

    if (auto* track = const_cast<te::Track*> (midi.getTrack()))
        if (DrumMachineKitController::findKitForTrack (*track) != nullptr)
            return true;

    int drumKeys = 0, total = 0, hatsAndCymbals = 0;
    double lenSum = 0.0;
    std::vector<double> starts;
    std::set<int> pitches;

    for (auto* note : midi.getSequence().getNotes())
    {
        if (note == nullptr || note->isMute())
            continue;

        ++total;
        const int p = note->getNoteNumber();
        const double absoluteEngine = midi.getContentStartBeat().inBeats() + note->getStartBeat().inBeats();
        lenSum += playerbeats::engineSpanToQuarters (midi.edit.tempoSequence, absoluteEngine,
                                                     note->getLengthBeats().inBeats());

        if (p >= 35 && p <= 59)
            ++drumKeys;
        if (p == 42 || p == 44 || p == 46 || p == 49 || p == 51 || p == 53 || p == 57)
            ++hatsAndCymbals;
        starts.push_back (note->getStartBeat().inBeats());
        pitches.insert (p);
    }

    if (total == 0)
        return false;

    const bool ch10 = midi.getMidiChannel().getChannelNumber() == 10;
    if (ch10)
        return true;

    // K1: a bass line in eighths also sits between MIDI 35 and 59 with short notes, and was
    // read as drums. A drum part stacks hits (kick with hat) or keeps time on hats and
    // cymbals; a single line does neither.
    std::sort (starts.begin(), starts.end());
    int stacked = 0;
    for (std::size_t i = 0; i < starts.size(); ++i)
        if ((i > 0 && starts[i] - starts[i - 1] <= 0.02) || (i + 1 < starts.size() && starts[i + 1] - starts[i] <= 0.02))
            ++stacked;
    // A kick-only or kick-and-snare part (one or two GM kick and snare keys) still counts.
    const bool kickSnareOnly = pitches.size() <= 2
                               && std::all_of (pitches.begin(), pitches.end(), [] (int p) { return p >= 35 && p <= 40; });
    const bool drumTexture = kickSnareOnly || stacked * 100 >= total * 15 || hatsAndCymbals * 5 >= total;
    const bool shortPercussive = (lenSum / static_cast<double> (total)) <= 0.55;
    return drumKeys * 4 >= total * 3 && shortPercussive && drumTexture;
}

struct UnrolledMidiNote
{
    int pitch = 60;
    double absBeat = 0.0;
    double lengthBeats = 0.25;
    int velocity = 90;
};

std::vector<UnrolledMidiNote> unrollMidiClipNotes (const te::MidiClip& midi,
                                                   double startBeat,
                                                   double endBeat)
{
    // The window arrives in quarter beats. Notes and loop lengths are engine beats from the content
    // start, so the walk runs in engine beats and converts each onset and length on the way out.
    std::vector<UnrolledMidiNote> notes;
    const auto& sequence = midi.edit.tempoSequence;
    const double cStart = sequence.toBeats (midi.getPosition().getStart()).inBeats();
    const double cEnd = sequence.toBeats (midi.getPosition().getEnd()).inBeats();
    const double winStart = juce::jmax (playerbeats::quarterToEngine (sequence, startBeat), cStart);
    const double winEnd = juce::jmin (playerbeats::quarterToEngine (sequence, endBeat), cEnd);

    if (winEnd <= winStart + 1.0e-6)
        return notes;

    const auto& rawNotes = midi.getSequence().getNotes();

    auto addNote = [&notes, &sequence] (int pitch, double absEngine, double lenEngine, int velocity)
    {
        notes.push_back ({ pitch,
                           playerbeats::engineToQuarter (sequence, absEngine),
                           playerbeats::engineSpanToQuarters (sequence, absEngine, lenEngine),
                           velocity });
    };

    if (midi.isLooping())
    {
        const double clipLenB = juce::jmax (1.0e-4, midi.getLengthInBeats().inBeats());
        const double loopLenB = juce::jmax (0.0625, midi.getLoopLengthBeats().inBeats());
        const double loopStartB = midi.getLoopStartBeats().inBeats();
        int iterations = 0;

        for (double repOffset = 0.0; repOffset < clipLenB && iterations < 512; repOffset += loopLenB, ++iterations)
        {
            const double repAbsStart = cStart + repOffset;
            const double repAbsEnd = juce::jmin (cEnd, repAbsStart + loopLenB);

            if (repAbsEnd <= winStart + 1.0e-6 || repAbsStart >= winEnd - 1.0e-6)
                continue;

            for (auto* note : rawNotes)
            {
                if (note == nullptr || note->isMute())
                    continue;

                const double relStart = note->getStartBeat().inBeats() - loopStartB;

                if (relStart < -1.0e-6 || relStart >= loopLenB - 1.0e-6)
                    continue;

                const double absBeat = repAbsStart + relStart;

                if (absBeat < winStart - 1.0e-6 || absBeat >= winEnd - 1.0e-6)
                    continue;

                const double availLen = juce::jmax (0.05, juce::jmin (loopLenB - relStart, winEnd - absBeat));
                const double lenB = juce::jmin (availLen, juce::jmax (0.05, note->getLengthBeats().inBeats()));
                addNote (note->getNoteNumber(), absBeat, lenB, juce::jlimit (1, 127, note->getVelocity()));
            }
        }

        return notes;
    }

    const double contentStart = midi.getContentStartBeat().inBeats();

    for (auto* note : rawNotes)
    {
        if (note == nullptr || note->isMute())
            continue;

        const double absBeat = contentStart + note->getStartBeat().inBeats();

        if (absBeat < winStart - 1.0e-6 || absBeat >= winEnd - 1.0e-6)
            continue;

        const double lenB = juce::jmin (juce::jmax (0.05, winEnd - absBeat),
                                        juce::jmax (0.05, note->getLengthBeats().inBeats()));
        addNote (note->getNoteNumber(), absBeat, lenB, juce::jlimit (1, 127, note->getVelocity()));
    }

    return notes;
}

} // namespace

const juce::Identifier& BandContextBuilder::bandBrainNode() { return kBandBrain; }
const juce::Identifier& BandContextBuilder::regionChordsNode() { return kRegionChords; }

juce::ValueTree BandContextBuilder::bandBrain (te::Edit& edit, bool createIfMissing, juce::UndoManager* um)
{
    auto node = edit.state.getChildWithName (kBandBrain);

    if (! node.isValid() && createIfMissing)
    {
        node = juce::ValueTree (kBandBrain);
        const auto seed = static_cast<juce::int64> (juce::Random().nextInt (0x7fffffff)) + 1;
        node.setProperty (kBandSeed, seed, nullptr);
        edit.state.appendChild (node, um);
    }

    return node;
}

juce::uint32 BandContextBuilder::bandSeed (const te::Edit& edit)
{
    const auto node = edit.state.getChildWithName (kBandBrain);

    if (node.isValid() && node.hasProperty (kBandSeed))
        return static_cast<juce::uint32> (static_cast<juce::int64> (node.getProperty (kBandSeed)));

    return 0x6b616e74u; // stable default so un-saved edits still agree across players
}

void BandContextBuilder::setBandSeed (te::Edit& edit, juce::uint32 seed, juce::UndoManager* um)
{
    bandBrain (edit, true, um).setProperty (kBandSeed, static_cast<juce::int64> (seed), um);
}

te::EditItemID BandContextBuilder::firstDrummerTrack (const te::Edit& edit, const te::Track* excluding)
{
    for (auto* track : te::getAudioTracks (edit))
    {
        if (track == excluding)
            continue;

        for (auto* clip : track->getClips())
            if (auto* midi = dynamic_cast<te::MidiClip*> (clip))
                if (playerNodeOf (*midi).getProperty ("type").toString() == "drummer")
                    return track->itemID;
    }

    return {};
}

std::vector<RhythmOnset> BandContextBuilder::rhythmFromTrack (const te::Edit& edit, te::EditItemID trackId,
                                                              double startBeat, double endBeat,
                                                              const BandContext& frame,
                                                              const te::MidiClip* exclude,
                                                              FollowRole* roleOut)
{
    if (roleOut != nullptr)
        *roleOut = FollowRole::none;

    std::vector<RhythmOnset> result;
    auto* rawTrack = te::findTrackForID (edit, trackId);

    if (rawTrack != nullptr)
        if (auto* conductor = DrumMachineKitController::resolveDrummerTarget (*rawTrack))
            rawTrack = conductor;

    auto* track = dynamic_cast<te::ClipTrack*> (rawTrack);

    if (track == nullptr)
        return result;

    const double bpm = juce::jmax (20.0, frame.pocket.bpm);
    const double clusterWindowBeats = players::msToBeats (25.0, bpm);

    for (auto* clip : track->getClips())
    {
        if (clip == nullptr || clip->isMuted())
            continue;

        const double cStart = clipStartBeat (*clip);
        const double cEnd = clipEndBeat (*clip);

        if (cEnd <= startBeat || cStart >= endBeat)
            continue;

        if (auto* midi = dynamic_cast<te::MidiClip*> (clip))
        {
            if (midi == exclude)
                continue;

            const auto player = playerNodeOf (*midi);
            const bool drummerClip = player.getProperty ("type").toString() == "drummer";
            const auto* kit = drummerClip && midi->getTrack() != nullptr
                                  ? DrumMachineKitController::findKitForTrack (*midi->getTrack())
                                  : nullptr;
            const auto map = kit != nullptr ? DrumMachineKitController::buildKitDrumMap (*kit)
                                            : DrumMap::byId (player.getProperty ("drumMap", "gm").toString());

            const bool looksLikeDrums = clipLooksLikeDrums (*midi, drummerClip);
            auto notes = unrollMidiClipNotes (*midi, startBeat, endBeat);

            if (looksLikeDrums)
            {
                if (roleOut != nullptr && *roleOut == FollowRole::none && ! notes.empty())
                    *roleOut = FollowRole::drums;

                for (const auto& note : notes)
                {
                    RhythmOnset onset;
                    onset.beat = note.absBeat - startBeat;
                    onset.gridBeat = std::round (straightenSwing (onset.beat, frame) * 4.0) / 4.0;
                    onset.offsetMs = players::beatsToMs (onset.beat - frame.swungBeat (onset.gridBeat), bpm);
                    onset.velocity = note.velocity;

                    const int pitch = note.pitch;
                    const float strength = juce::jlimit (0.25f, 1.0f, static_cast<float> (onset.velocity) / 110.0f);

                    switch (map.pieceFor (pitch))
                    {
                        case DrumPiece::kick:       onset.kick = juce::jmax (0.55f, strength); break;
                        // A followed drum part's snare is a real hit. The drummers place kicks only, but the
                        // bass (backbeatSnareAt, snareSpace) and the accent map read these marks.
                        case DrumPiece::snare:
                        case DrumPiece::snareGhost:
                        case DrumPiece::sideStick:
                        case DrumPiece::clap:
                        case DrumPiece::rim:        onset.snare = onset.velocity < 50 ? 0.3f : juce::jmax (0.6f, strength); break;
                        case DrumPiece::hatClosed:
                        case DrumPiece::hatPedal:
                        case DrumPiece::hatOpen:
                        case DrumPiece::ride:
                        case DrumPiece::rideBell:   onset.hat = strength; break;
                        case DrumPiece::crash:
                        case DrumPiece::china:      onset.cymbal = strength; break;
                        default:
                            if (pitch == 40) onset.snare = juce::jmax (0.6f, strength);
                            else onset.hat = 0.3f * strength;
                            break;
                    }

                    result.push_back (onset);
                }
            }
            else if (! notes.empty())
            {
                std::sort (notes.begin(), notes.end(), [] (const UnrolledMidiNote& a, const UnrolledMidiNote& b)
                {
                    if (a.absBeat != b.absBeat)
                        return a.absBeat < b.absBeat;
                    return a.pitch < b.pitch;
                });

                std::vector<int> vels;
                vels.reserve (notes.size());
                for (const auto& n : notes)
                    vels.push_back (n.velocity);
                std::sort (vels.begin(), vels.end());
                const int medianVel = vels[vels.size() / 2];

                struct MelodicCluster
                {
                    double beat = 0.0;
                    double maxLen = 0.0;
                    int count = 0;
                    int lowPitch = 127;
                    int highPitch = 0;
                    int maxVel = 1;
                };

                std::vector<MelodicCluster> clusters;
                for (const auto& n : notes)
                {
                    if (! clusters.empty() && std::abs (n.absBeat - clusters.back().beat) <= clusterWindowBeats)
                    {
                        auto& cur = clusters.back();
                        cur.maxLen = juce::jmax (cur.maxLen, n.lengthBeats);
                        ++cur.count;
                        cur.lowPitch = juce::jmin (cur.lowPitch, n.pitch);
                        cur.highPitch = juce::jmax (cur.highPitch, n.pitch);
                        cur.maxVel = juce::jmax (cur.maxVel, n.velocity);
                    }
                    else
                    {
                        clusters.push_back ({ n.absBeat, n.lengthBeats, 1, n.pitch, n.pitch, n.velocity });
                    }
                }

                const double bpb = juce::jmax (1.0, frame.beatsPerBar());

                // K1 (report 58 Q4): classify the source by role first. A bass line gives the
                // kick its rhythm; a chord part only accents chord changes on strong beats and
                // anticipations; a melody only marks phrase starts and held pushes. Follow
                // writes kick and snare weights only, and one onset is a kick or a snare, never
                // both. The drummers place kicks only (K1.5); the bass and the accent map read
                // the snare marks.
                int chordClusters = 0;
                std::vector<int> lows;
                lows.reserve (clusters.size());
                for (const auto& c : clusters)
                {
                    chordClusters += c.count >= 2 ? 1 : 0;
                    lows.push_back (c.lowPitch);
                }
                std::sort (lows.begin(), lows.end());
                const int medianLow = lows.empty() ? 60 : lows[lows.size() / 2];
                const double chordShare = clusters.empty() ? 0.0
                                                           : static_cast<double> (chordClusters) / static_cast<double> (clusters.size());
                const FollowRole role = chordShare >= 0.4 ? FollowRole::chords
                                      : (medianLow < 50 ? FollowRole::bass : FollowRole::melody);
                if (roleOut != nullptr && *roleOut == FollowRole::none)
                    *roleOut = role;

                for (std::size_t ci = 0; ci < clusters.size(); ++ci)
                {
                    const auto& c = clusters[ci];
                    const double regBeat = c.beat - startBeat;
                    const double grid = std::round (straightenSwing (regBeat, frame) * 4.0) / 4.0;
                    const double nextGap = (ci + 1 < clusters.size())
                                               ? (clusters[ci + 1].beat - c.beat)
                                               : (endBeat - c.beat);
                    const double prevGap = ci > 0 ? c.beat - clusters[ci - 1].beat : 1.0e9;
                    // K1.5: strong beats and backbeats come from the shared helper, read for this bar.
                    const double beatInBar = std::fmod (juce::jmax (0.0, grid), bpb);
                    const double frac = beatInBar - std::floor (beatInBar + 1.0e-6);
                    const auto meter = strongbeats::barOf (frame, static_cast<int> (std::floor (grid / bpb + 1.0e-9)), bpb);
                    const double inBar = strongbeats::inBarOf (grid, bpb);
                    const bool strong = strongbeats::isStrong (inBar, meter);
                    const bool backbeat = strongbeats::isBackbeat (inBar, meter);
                    const bool onPulse = frac < 0.06 || frac > 0.94;
                    // A held note off the pulse. This is the weighting's own sense, not the push the drummers test.
                    const bool syncopated = frac > 0.2 && frac < 0.94 && nextGap >= 0.45;
                    const bool isDynamicPeak = c.maxVel >= medianVel + 8;
                    const bool change = ci == 0 || prevGap >= 1.0
                                        || clusters[ci - 1].lowPitch != c.lowPitch
                                        || std::abs (clusters[ci - 1].highPitch - c.highPitch) > 2;

                    RhythmOnset onset;
                    onset.beat = regBeat;
                    onset.gridBeat = grid;
                    onset.offsetMs = players::beatsToMs (onset.beat - frame.swungBeat (onset.gridBeat), bpm);
                    onset.velocity = c.maxVel;

                    const float velNorm = juce::jlimit (0.4f, 1.0f, static_cast<float> (c.maxVel) / 105.0f);
                    float kick = 0.0f;
                    float snare = 0.0f;

                    // K1.5: a kick weight of 0 means no kick. A backbeat carries none (the snare's place),
                    // and there is no floor: the drummers decide from the weight and the Lock.
                    switch (role)
                    {
                        case FollowRole::bass:
                            // Every bass note is a kick candidate, weighted by where it falls.
                            // A quick passing note can pull a kick but is weighted low.
                            if (strong)                     kick = 0.92f;
                            else if (backbeat)              kick = 0.0f;
                            else if (syncopated || onPulse) kick = 0.72f;
                            else                            kick = nextGap >= 0.45 ? 0.55f : 0.32f;
                            break;

                        case FollowRole::chords:
                            if (! change && ! isDynamicPeak)
                                break;
                            if (strong)                     kick = 0.82f;
                            else if (syncopated && change)  kick = 0.74f;
                            else if (backbeat && isDynamicPeak) snare = 0.7f;
                            break;

                        case FollowRole::melody:
                            if (strong && prevGap >= 1.0)   kick = 0.62f;
                            else if (syncopated && c.maxLen >= 0.7) kick = 0.56f;
                            break;

                        case FollowRole::none:
                        case FollowRole::drums:
                        case FollowRole::audio:
                            break;
                    }

                    // Every bass note stays an onset, a backbeat one with no kick weight: its timing still
                    // feeds the pocket and the bass's band lock. Other roles emit only weighted onsets.
                    if (kick <= 0.0f && snare <= 0.0f && role != FollowRole::bass)
                        continue;

                    onset.kick = juce::jlimit (0.0f, 1.0f, kick * (0.75f + 0.25f * velNorm));
                    onset.snare = snare > 0.0f ? juce::jlimit (0.5f, 0.9f, snare * velNorm) : 0.0f;
                    result.push_back (onset);
                }
            }
        }
        else if (auto* wave = dynamic_cast<te::WaveAudioClip*> (clip))
        {
            const auto transients = FlexController::detectTransients (*wave);
            if (transients.empty())
                continue;

            if (roleOut != nullptr && *roleOut == FollowRole::none)
                *roleOut = FollowRole::audio;

            const double cStartSec = wave->getPosition().getStart().inSeconds();
            const double cEndSec = wave->getPosition().getEnd().inSeconds();
            const double clipLenSec = juce::jmax (1.0e-4, cEndSec - cStartSec);
            const double offsetSec = wave->getPosition().getOffset().inSeconds();
            const double speed = juce::jmax (0.01, wave->getSpeedRatio());
            const auto loopRange = wave->getLoopRange();
            const bool looping = wave->isLooping() && loopRange.getLength().inSeconds() > 1.0e-3;
            const double loopStartSec = looping ? loopRange.getStart().inSeconds() : offsetSec;
            const double loopLenSec = looping ? loopRange.getLength().inSeconds() : clipLenSec;
            const double winStartBeat = juce::jmax (startBeat, cStart);
            const double winEndBeat = juce::jmin (endBeat, cEnd);
            const double bpb = juce::jmax (1.0, frame.beatsPerBar());

            int iterations = 0;
            for (double repSec = 0.0; repSec < clipLenSec && iterations < 512; repSec += loopLenSec, ++iterations)
            {
                for (const auto& t : transients)
                {
                    const double clipRelSec = (t.seconds / speed) - loopStartSec;

                    if (looping)
                    {
                        if (clipRelSec < -1.0e-6 || clipRelSec >= loopLenSec - 1.0e-6)
                            continue;
                    }
                    else
                    {
                        if (clipRelSec < -1.0e-6 || clipRelSec >= clipLenSec - 1.0e-6)
                            continue;
                    }

                    const double absSec = cStartSec + repSec + clipRelSec;
                    if (absSec < cStartSec - 1.0e-6 || absSec >= cEndSec - 1.0e-6)
                        continue;

                    const double absBeat = playerbeats::engineToQuarter (edit.tempoSequence,
                                                                         edit.tempoSequence.toBeats (te::TimePosition::fromSeconds (absSec)).inBeats());
                    if (absBeat < winStartBeat - 1.0e-6 || absBeat >= winEndBeat - 1.0e-6)
                        continue;

                    const double regBeat = absBeat - startBeat;
                    const double grid = std::round (straightenSwing (regBeat, frame) * 4.0) / 4.0;
                    const float str = juce::jlimit (0.25f, 1.0f, static_cast<float> (t.strength));

                    RhythmOnset onset;
                    onset.beat = regBeat;
                    onset.gridBeat = grid;
                    onset.offsetMs = players::beatsToMs (onset.beat - frame.swungBeat (onset.gridBeat), bpm);
                    onset.velocity = juce::jlimit (35, 127, static_cast<int> (std::lround (45.0f + 78.0f * str)));

                    // K1.5: a transient is a kick or a snare, never both. On a backbeat a strong one is a
                    // snare and a weaker one a hat; a kick never lands on a backbeat.
                    const auto meter = strongbeats::barOf (frame, static_cast<int> (std::floor (grid / bpb + 1.0e-9)), bpb);
                    const bool backbeat = strongbeats::isBackbeat (strongbeats::inBarOf (grid, bpb), meter);
                    if (backbeat && str >= 0.6f)
                        onset.snare = str;
                    else if (! backbeat && str >= 0.45f)
                        onset.kick = juce::jlimit (0.55f, 1.0f, str);
                    else
                        onset.hat = str;

                    result.push_back (onset);
                }

                if (! looping)
                    break;
            }
        }
    }

    std::sort (result.begin(), result.end(),
               [] (const RhythmOnset& a, const RhythmOnset& b) { return a.beat < b.beat; });
    return result;
}

BandContext BandContextBuilder::build (const te::Edit& edit, double regionStartBeat, double regionLengthBeats,
                                       const Options& options)
{
    BandContext context;
    const double start = juce::jmax (0.0, regionStartBeat);
    const double end = start + juce::jmax (0.25, regionLengthBeats);
    const auto startPos = te::BeatPosition::fromBeats (playerbeats::quarterToEngine (edit.tempoSequence, start));

    context.regionLengthBeats = end - start;

    // Tempo and meter at the region start.
    const auto& sig = edit.tempoSequence.getTimeSigAt (startPos);
    context.pocket.beatsPerBar = juce::jmax (1, static_cast<int> (sig.numerator.get()));
    context.pocket.beatUnit = 4.0 / juce::jmax (1, static_cast<int> (sig.denominator.get()));
    context.pocket.bpm = edit.tempoSequence.getTempoAt (startPos).getBpm();
    context.regionStartBar = edit.tempoSequence.toBarsAndBeats (edit.tempoSequence.toTime (startPos)).bars;

    // R20 BA8 and K10, spec 45 Part C: the meter grouping every player reads. Every bar of an
    // odd meter states its default grouping (9/8 2+2+2+3, 7/8 2+2+3, 11/8 2+2+3+2+2 and so on),
    // never the alternate by bar parity. A regular meter stores its even grouping, which keeps the
    // old player behaviour.
    {
        const auto variants = meters::groupingVariants (context.pocket.beatsPerBar,
                                                        context.meterDenominator());

        if (! variants.empty())
        {
            const int bars = juce::jmax (1, context.numBars());
            context.pocket.groupStarts.reserve (static_cast<std::size_t> (bars));

            for (int bar = 0; bar < bars; ++bar)
                context.pocket.groupStarts.push_back (variants.front());
        }
    }
    context.pocket.swing = juce::jlimit (0.0, 1.0, options.swing);
    context.pocket.swingSixteenths = options.swingSixteenths;
    context.pocket.feel = juce::jlimit (-1.0, 1.0, options.feel);
    context.pocket.humanize = juce::jlimit (0.0, 1.0, options.humanize);
    context.pocket.bandSeed = bandSeed (edit);

    // Key from the pitch sequence, C major when unset.
    {
        const auto& pitch = edit.pitchSequence.getPitchAtBeat (startPos);
        context.keyRootPc = ((pitch.getPitch() % 12) + 12) % 12;
        context.keyIsMinor = isMinorScale (pitch.getScale());
    }

    // Harmony: region chords shadow the Chord track for this region only. With ignoreChordTrack
    // set, no chord source is read (region, Chord track, followed or hand-played track), so the
    // style's default progression plays.
    if (options.followChords)
    {
        const bool useRegion = ! options.ignoreChordTrack && options.chordSource == "region"
                               && options.regionChords.isValid() && options.regionChords.getNumChildren() > 0;

        if (useRegion)
        {
            for (const auto& chord : options.regionChords)
            {
                if (! chord.hasType (kChord))
                    continue;

                const double cs = static_cast<double> (chord.getProperty ("startBeat", 0.0));
                const double cl = static_cast<double> (chord.getProperty ("lengthBeats", 4.0));
                context.chords.push_back (spanFromSymbol (chord.getProperty ("symbol", "C").toString(), cs, cs + cl));
            }
        }
        else if (! options.ignoreChordTrack)
        {
            for (const auto& info : ChordController::getChords (edit))
            {
                const double cs = playerbeats::engineToQuarter (edit.tempoSequence, info.startBeat);
                const double ce = cs + playerbeats::engineSpanToQuarters (edit.tempoSequence, info.startBeat,
                                                                          juce::jmax (0.01, info.lengthBeats));

                if (ce <= start || cs >= end)
                    continue;

                context.chords.push_back (spanFromSymbol (info.name, cs - start, ce - start));
            }

            // The chord at the region end, so the last bar can lead into it.
            for (const auto& info : ChordController::getChords (edit))
            {
                const double cs = playerbeats::engineToQuarter (edit.tempoSequence, info.startBeat);
                const double ce = cs + playerbeats::engineSpanToQuarters (edit.tempoSequence, info.startBeat,
                                                                          juce::jmax (0.01, info.lengthBeats));

                if (cs <= end + 1.0e-6 && ce > end + 1.0e-6)
                {
                    context.nextChord = spanFromSymbol (info.name, end - start, ce - start);
                    context.hasNextChord = true;
                    break;
                }
            }

            // If the global Chord Track is empty in this region and we follow a melodic MIDI track,
            // auto-detect chords from the followed MIDI notes so Bass/Keys/Synth track its harmony.
            if (context.chords.empty() && options.followTrackId.isValid())
            {
                auto* followRaw = te::findTrackForID (edit, options.followTrackId);
                if (auto* followTrack = dynamic_cast<te::ClipTrack*> (followRaw))
                {
                    std::vector<ChordDetectorNote> detectorNotes;
                    bool isDrumTrack = DrumMachineKitController::findKitForTrack (*followTrack) != nullptr;
                    const double extendedEnd = end + juce::jmax (4.0, context.beatsPerBar());

                    for (auto* clip : followTrack->getClips())
                    {
                        if (clip == nullptr || clip->isMuted())
                            continue;

                        auto* midi = dynamic_cast<te::MidiClip*> (clip);
                        if (midi == nullptr || midi == options.self)
                            continue;

                        const auto node = playerNodeOf (*midi);
                        if (node.getProperty ("type").toString() == "drummer" || clipLooksLikeDrums (*midi, false))
                        {
                            isDrumTrack = true;
                            continue;
                        }

                        for (const auto& n : unrollMidiClipNotes (*midi, start, extendedEnd))
                            detectorNotes.push_back ({ n.absBeat - start, n.lengthBeats, n.pitch,
                                                       static_cast<float> (n.velocity) / 127.0f });
                    }

                    if (! isDrumTrack && detectorNotes.size() >= 2)
                    {
                        ChordDetectorOptions chordOpts;
                        chordOpts.beatsPerBar = context.beatsPerBar();
                        chordOpts.grid = ChordSegmentGrid::halfBar;
                        const auto detected = mergeAdjacentChords (
                            MidiChordDetector::detect (detectorNotes, extendedEnd - start, chordOpts));

                        for (const auto& d : detected)
                        {
                            if (d.endBeat <= 1.0e-6)
                                continue;

                            if (d.startBeat < context.regionLengthBeats - 1.0e-6)
                            {
                                context.chords.push_back (spanFromSymbol (
                                    d.name,
                                    juce::jmax (0.0, d.startBeat),
                                    juce::jmin (context.regionLengthBeats, d.endBeat)));
                            }
                            else if (! context.hasNextChord && d.startBeat <= context.regionLengthBeats + 1.0e-6)
                            {
                                context.nextChord = spanFromSymbol (d.name, context.regionLengthBeats, d.endBeat);
                                context.hasNextChord = true;
                            }
                        }

                        context.chordsFromFollowTrack = ! context.chords.empty();
                        if (context.chordsFromFollowTrack)
                            context.chordsSource = followTrack->getName();
                    }
                }
            }
        }

        if (! context.chords.empty() && context.chordsSource.isEmpty())
            context.chordsSource = useRegion ? "region chords" : "Chord track";

        // K1: no chords anywhere for this region. A band member would listen to the chords
        // someone is already playing: read them from a hand-played chordal MIDI part on
        // another track (not a Komites player, not drums). Failing that, play a default
        // 8-bar progression for the style instead of one static tonic chord.
        if (context.chords.empty() && ! options.ignoreChordTrack)
        {
            const te::ClipTrack* bestTrack = nullptr;
            std::vector<ChordDetectorNote> bestNotes;
            const double extendedEnd = end + juce::jmax (4.0, context.beatsPerBar());

            for (auto* track : te::getAudioTracks (edit))
            {
                if (options.self != nullptr && track == options.self->getTrack())
                    continue;
                if (DrumMachineKitController::findKitForTrack (*track) != nullptr)
                    continue;

                std::vector<ChordDetectorNote> notes;
                for (auto* clip : track->getClips())
                {
                    auto* midi = dynamic_cast<te::MidiClip*> (clip);
                    if (midi == nullptr || midi->isMuted() || midi == options.self)
                        continue;
                    if (playerNodeOf (*midi).isValid() || clipLooksLikeDrums (*midi, false))
                        continue;
                    for (const auto& n : unrollMidiClipNotes (*midi, start, extendedEnd))
                        notes.push_back ({ n.absBeat - start, n.lengthBeats, n.pitch,
                                           static_cast<float> (n.velocity) / 127.0f });
                }

                if (notes.size() < 6)
                    continue;

                // Chordal: at least 40% of its onsets sound two or more notes together.
                std::vector<double> onsets;
                for (const auto& n : notes)
                    onsets.push_back (n.startBeat);
                std::sort (onsets.begin(), onsets.end());
                int groups = 0, stacked = 0;
                for (std::size_t i = 0; i < onsets.size();)
                {
                    std::size_t j = i + 1;
                    while (j < onsets.size() && onsets[j] - onsets[i] <= 0.06)
                        ++j;
                    ++groups;
                    stacked += (j - i) >= 2 ? 1 : 0;
                    i = j;
                }
                if (groups == 0 || static_cast<double> (stacked) / groups < 0.4)
                    continue;

                if (notes.size() > bestNotes.size())
                {
                    bestNotes = std::move (notes);
                    bestTrack = track;
                }
            }

            if (bestTrack != nullptr)
            {
                ChordDetectorOptions chordOpts;
                chordOpts.beatsPerBar = context.beatsPerBar();
                chordOpts.grid = ChordSegmentGrid::halfBar;
                for (const auto& d : mergeAdjacentChords (MidiChordDetector::detect (bestNotes, extendedEnd - start, chordOpts)))
                {
                    if (d.endBeat <= 1.0e-6)
                        continue;
                    if (d.startBeat < context.regionLengthBeats - 1.0e-6)
                        context.chords.push_back (spanFromSymbol (d.name, juce::jmax (0.0, d.startBeat),
                                                                  juce::jmin (context.regionLengthBeats, d.endBeat)));
                    else if (! context.hasNextChord && d.startBeat <= context.regionLengthBeats + 1.0e-6)
                    {
                        context.nextChord = spanFromSymbol (d.name, context.regionLengthBeats, d.endBeat);
                        context.hasNextChord = true;
                    }
                }
                if (! context.chords.empty())
                    context.chordsSource = bestTrack->getName();
            }
        }

        if (context.chords.empty())
        {
            static const char* names[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
            const auto& prog = defaultProgressionFor (options.style, context.keyIsMinor);
            const double barLen = context.beatsPerBar();
            const auto symbolAt = [&] (int absBar)
            {
                const auto& c = prog[static_cast<std::size_t> (((absBar % 8) + 8) % 8)];
                return juce::String (names[((context.keyRootPc + c.degree) % 12 + 12) % 12]) + c.quality;
            };

            int bar = 0;
            for (double s = 0.0; s < context.regionLengthBeats - 1.0e-6; s += barLen, ++bar)
            {
                auto span = spanFromSymbol (symbolAt (context.regionStartBar + bar), s,
                                            juce::jmin (context.regionLengthBeats, s + barLen));
                span.synthesized = true;
                context.chords.push_back (span);
            }
            if (! context.hasNextChord)
            {
                context.nextChord = spanFromSymbol (symbolAt (context.regionStartBar + bar), context.regionLengthBeats,
                                                    context.regionLengthBeats + barLen);
                context.nextChord.synthesized = true;
                context.hasNextChord = true;
            }
            context.chordsDefaultProgression = true;
            context.chordsSource = "default " + defaultProgressionName (options.style, context.keyIsMinor);
        }
    }

    // Sections from markers. A marker without a length runs to the next marker.
    {
        const auto markers = MarkerController::getMarkers (edit);
        const auto brain = edit.state.getChildWithName (kBandBrain);

        // Marker positions are engine beats. The section spans below are quarter beats from the edit start.
        std::vector<double> markerStarts;
        markerStarts.reserve (markers.size());
        for (const auto& marker : markers)
            markerStarts.push_back (playerbeats::engineToQuarter (edit.tempoSequence, marker.startBeat));

        // The energy a marker's section plays at: its role default, a repeat lift for a later occurrence (N6), and the
        // brain override. Shared by the sections in the region and by the neighbours N7B reads at its edges.
        const auto sectionEnergyOf = [&markers, &brain] (std::size_t i)
        {
            const auto& marker = markers[i];
            const auto role = BandContext::roleForName (marker.name);
            double energy = BandContext::defaultEnergy (role);

            // N6: a role's second and later occurrence in the song sits a little above its first (a second chorus
            // is louder than the first). Counted over every marker of the edit before this one.
            int earlier = 0;
            for (std::size_t j = 0; j < i; ++j)
                earlier += BandContext::roleForName (markers[j].name) == role ? 1 : 0;

            if (earlier > 0 && role != SectionRole::generic)
                energy = juce::jmin (1.0, energy + BandContext::repeatedRoleEnergyLift);

            if (brain.isValid())
                for (const auto& override : brain)
                    if (override.hasType (kSectionEnergy)
                        && static_cast<int> (override.getProperty ("markerId", -1)) == marker.markerId)
                        energy = juce::jlimit (0.0, 1.0, static_cast<double> (override.getProperty ("energy", energy)));

            return energy;
        };

        for (std::size_t i = 0; i < markers.size(); ++i)
        {
            const auto& m = markers[i];
            const double mStart = markerStarts[i];
            double mEnd = m.lengthBeats > 0.0 ? mStart + playerbeats::engineSpanToQuarters (edit.tempoSequence,
                                                                                            m.startBeat, m.lengthBeats)
                                              : (i + 1 < markers.size() ? markerStarts[i + 1]
                                                                        : std::numeric_limits<double>::max() / 4.0);
            if (mEnd <= start || mStart >= end)
            {
                if (std::abs (mStart - end) < 0.5)
                {
                    context.regionEndsAtSectionChange = true;

                    // N7B: the section that starts at the region end.
                    if (context.nextSectionEnergy < 0.0)
                        context.nextSectionEnergy = sectionEnergyOf (i);
                }

                // N7B: the section that ends at the region start.
                if (mEnd <= start && std::abs (mEnd - start) < 0.5 && context.previousSectionEnergy < 0.0)
                    context.previousSectionEnergy = sectionEnergyOf (i);

                continue;
            }

            SectionSpan section;
            section.name = m.name;
            section.role = BandContext::roleForName (m.name);
            section.startBeat = mStart - start;
            section.endBeat = juce::jmin (mEnd, end + 1024.0) - start;
            section.energy = sectionEnergyOf (i);

            // N3: the section's first bar and bar count from the tempo map, so mixed meters count bars.
            {
                const auto barAtQuarter = [&edit] (double quarter)
                {
                    const auto pos = te::BeatPosition::fromBeats (playerbeats::quarterToEngine (edit.tempoSequence, quarter));
                    return edit.tempoSequence.toBarsAndBeats (edit.tempoSequence.toTime (pos)).bars;
                };
                const int first = barAtQuarter (mStart);
                const int last = barAtQuarter (juce::jmin (mEnd, end + 1024.0));
                section.firstBar = first;
                section.bars = juce::jmax (1, last - first);
            }

            context.sections.push_back (section);

            if (std::abs (mStart - end) < 0.5)
                context.regionEndsAtSectionChange = true;
        }
    }

    // Band membership, the previous region on this track, and the follow source.
    const te::Track* selfTrack = options.self != nullptr ? options.self->getTrack() : nullptr;

    // N2: the song end, and whether a clip on this track starts where the region ends. Only explicit
    // arrangement markers define the song end; marker-less edits are standalone loops and never trigger song endings.
    {
        double songEnd = -1.0;
        const auto markers = MarkerController::getMarkers (edit);

        if (! markers.empty())
        {
            std::size_t last = 0;
            for (std::size_t i = 1; i < markers.size(); ++i)
                if (markers[i].startBeat > markers[last].startBeat)
                    last = i;

            const auto& m = markers[last];
            if (m.lengthBeats > 0.0)
                songEnd = playerbeats::engineToQuarter (edit.tempoSequence, m.startBeat)
                          + playerbeats::engineSpanToQuarters (edit.tempoSequence, m.startBeat, m.lengthBeats);
        }

        context.holdsSongEnd = songEnd > 0.0 && std::abs (end - songEnd) < 0.02;

        if (options.self != nullptr)
            if (auto* ownTrack = dynamic_cast<te::ClipTrack*> (options.self->getTrack()))
                for (auto* clip : ownTrack->getClips())
                    if (clip != options.self && std::abs (clipStartBeat (*clip) - end) < 0.02)
                        context.regionHasFollower = true;
    }

    // The region being generated counts for the drums style, so every player reads the same
    // intro rests whichever region it is generated for (N1).
    if (options.self != nullptr) {
        const auto selfNode = playerNodeOf (*options.self);

        if (selfNode.isValid() && selfNode.getProperty ("type").toString() == "drummer"
            && BandContext::drummerRestsIntro (selfNode.getProperty ("style").toString()))
            context.bandDrumsRestIntro = true;
    }

    for (auto* track : te::getAudioTracks (edit))
    {
        for (auto* clip : track->getClips())
        {
            auto* midi = dynamic_cast<te::MidiClip*> (clip);

            if (midi == nullptr || midi == options.self)
                continue;

            const auto node = playerNodeOf (*midi);

            if (! node.isValid())
                continue;

            const auto type = node.getProperty ("type").toString();
            const double cs = clipStartBeat (*midi);
            const double ce = clipEndBeat (*midi);

            if (track == selfTrack && std::abs (ce - start) < 0.02)
            {
                const auto spansRaw = node.getProperty ("lastFillSpans").toString();
                if (spansRaw.isNotEmpty())
                {
                    const double prevLen = juce::jmax (0.25, ce - cs);
                    // Keep the parsed var alive: getArray() points into it.
                    const auto parsedSpans = juce::JSON::parse (spansRaw);
                    if (const auto* list = parsedSpans.getArray())
                    {
                        for (const auto& entry : *list)
                        {
                            if (! entry.isObject())
                                continue;
                            const double s = static_cast<double> (entry.getProperty (juce::Identifier ("startBeats"), 0.0));
                            const double l = static_cast<double> (entry.getProperty (juce::Identifier ("lengthBeats"), 0.0));
                            if (s + l >= prevLen - 0.5)
                                context.previousRegionEndedWithFill = true;
                        }
                    }
                }
                else if (static_cast<double> (node.getProperty ("fills", 0.0)) >= 0.45)
                {
                    context.previousRegionEndedWithFill = true;
                }
            }

            if (ce <= start || cs >= end || track == selfTrack)
                continue;

            if (type == "bass") context.bandHasBass = true;
            if (type == "keys" || type == "keyboard") context.bandHasKeys = true;
            if (type == "synth") context.bandHasSynth = true;
            if (type == "drummer") context.bandHasDrums = true;

            if (type == "drummer" && BandContext::drummerRestsIntro (node.getProperty ("style").toString()))
                context.bandDrumsRestIntro = true;
        }
    }

    context.normalise();

    if (options.followTrackId.isValid())
    {
        context.hasFollowTrack = true;

        // Following a Drummer: share its swing unless this region locks its own.
        if (! options.swingLock)
            if (auto* track = dynamic_cast<te::ClipTrack*> (te::findTrackForID (edit, options.followTrackId)))
                for (auto* clip : track->getClips())
                    if (auto* midi = dynamic_cast<te::MidiClip*> (clip))
                    {
                        const auto node = playerNodeOf (*midi);

                        if (node.getProperty ("type").toString() == "drummer"
                            && clipStartBeat (*midi) <= start + 1.0e-6 && clipEndBeat (*midi) > start)
                        {
                            // A-07 (R20 B5): a corpus take publishes the swing it was played
                            // at, so a swung take keeps its swing on a straight band. A take
                            // from the rules player publishes only the recipe swing.
                            const double recipeSwing = juce::jlimit (0.0, 1.0, static_cast<double> (node.getProperty ("swing", 0.0)));
                            double published = recipeSwing;

                            if (node.getProperty ("lastSource").toString() == "groove"
                                && node.hasProperty ("measuredSwing"))
                            {
                                const double ratio = static_cast<double> (node.getProperty ("measuredSwing"));
                                published = juce::jlimit (0.0, 1.0, (ratio - 0.5) * 6.0);
                            }

                            context.pocket.swing = published;
                            context.pocket.swingSixteenths = static_cast<bool> (node.getProperty ("swingSixteenths", false));
                        }
                    }

        context.followRhythm = rhythmFromTrack (edit, options.followTrackId, start, end, context, options.self,
                                                &context.followRole);

        bool anyOverlappingSource = false;
        if (auto* rawFollow = te::findTrackForID (edit, options.followTrackId))
        {
            if (auto* conductor = DrumMachineKitController::resolveDrummerTarget (*rawFollow))
                rawFollow = conductor;

            if (auto* track = dynamic_cast<te::ClipTrack*> (rawFollow))
            {
                for (auto* clip : track->getClips())
                {
                    if (clip == nullptr || clip->isMuted() || clip == options.self)
                        continue;

                    if (clipEndBeat (*clip) <= start || clipStartBeat (*clip) >= end)
                        continue;

                    if (dynamic_cast<te::MidiClip*> (clip) != nullptr
                        || dynamic_cast<te::WaveAudioClip*> (clip) != nullptr)
                    {
                        anyOverlappingSource = true;
                        break;
                    }
                }
            }
        }

        context.audioFollowUnavailable = ! anyOverlappingSource;
    }

    // R20 S4: resolve the shared band decisions once, from the same seed and the same
    // resolved context every player reads.
    std::vector<FillSpan> drummerFills;

    if (options.followTrackId.isValid())
        drummerFills = drummerFillSpans (edit, options.followTrackId, start, juce::jmax (0.0, end - start));

    populateDecisions (context, context.pocket.bandSeed, drummerFills);

    return context;
}

void BandContextBuilder::populateDecisions (BandContext& context, juce::uint32 seed,
                                            const std::vector<FillSpan>& drummerFills)
{
    const double barLength = juce::jmax (1.0, context.beatsPerBar());
    const int bars = juce::jmax (1, context.numBars());
    auto& decisions = context.decisions;
    decisions = BandDecisions();

    auto barOfBeat = [barLength, bars] (double beat)
    {
        return juce::jlimit (0, bars - 1, static_cast<int> (std::floor (beat / barLength + 1.0e-6)));
    };

    // The drummer's fills own their bars, so the bass and the keys leave room (R20 I5).
    decisions.fillSpans = drummerFills;
    decisions.fillOwner.assign (static_cast<std::size_t> (bars), FillOwner::none);
    decisions.layOut.assign (static_cast<std::size_t> (bars), false);

    const auto ownerStream = players::stream (seed, players::tag ("band.fillOwner"));
    const auto ownerPickStream = players::stream (seed, players::tag ("band.fillOwnerPick"));

    for (int bar = 0; bar < bars; ++bar)
    {
        const double barStart = context.barStart (bar);
        const double barEnd = barStart + barLength;
        bool fillBar = false;

        for (const auto& span : decisions.fillSpans)
            if (span.startBeat < barEnd - 1.0e-6 && span.endBeat > barStart + 1.0e-6)
                fillBar = true;

        if (fillBar)
        {
            decisions.fillOwner[static_cast<std::size_t> (bar)] = FillOwner::drums;
            continue;
        }

        if (! context.bandHasBass && ! context.bandHasKeys)
            continue;

        const double energy = juce::jlimit (0.0, 1.0, context.energyAt (barStart + 0.5 * barLength));
        // UNVERIFIED: a quieter bar leaves more room for another player's fill.
        const double chance = 0.12 + 0.10 * (1.0 - energy);
        const auto absBar = static_cast<juce::uint32> (context.regionStartBar + bar);

        if (players::unit (ownerStream, absBar) >= chance)
            continue;

        FillOwner owner = context.bandHasBass ? FillOwner::bass : FillOwner::keys;

        if (context.bandHasBass && context.bandHasKeys)
            owner = players::unit (ownerPickStream, absBar) < 0.5 ? FillOwner::bass : FillOwner::keys;

        decisions.fillOwner[static_cast<std::size_t> (bar)] = owner;
    }

    // Pushes: a section the band anticipates by an eighth, more likely when the section
    // lifts the energy (R20 S4).
    if (! context.sections.empty())
    {
        decisions.pushIntoSection.assign (context.sections.size(), false);
        const auto pushStream = players::stream (seed, players::tag ("band.push"));

        for (std::size_t i = 0; i < context.sections.size(); ++i)
        {
            const auto& section = context.sections[i];

            if (section.startBeat < 0.5)
                continue;

            const double previous = i > 0 ? context.sections[i - 1].energy : 0.5;
            const double jump = section.energy - previous;
            // UNVERIFIED: the shared chance of a push, a baseline plus the energy jump.
            const double chance = juce::jlimit (0.0, 0.9, 0.25 + 1.2 * jump);
            const auto absBar = static_cast<juce::uint32> (context.regionStartBar
                                                           + barOfBeat (section.startBeat));

            if (players::unit (pushStream, absBar) < chance)
                decisions.pushIntoSection[i] = true;
        }
    }

    // Layout (N1). Each player reads its own rests. The drums rest bars 1 and 2 of a breakdown,
    // then play a kick or rim heartbeat for the rest of it. In an intro they rest bars 1 and 2
    // only when a pop or ballad drummer plays. The bass rests through a breakdown when the band
    // has keys or synth, and holds the root otherwise. The bass rests an intro's first two bars
    // only when the drums do and the band has keys or synth. Keys and synth never rest here.
    decisions.layOutBass.assign (static_cast<std::size_t> (bars), false);
    decisions.drumHeartbeat.assign (static_cast<std::size_t> (bars), false);
    decisions.bassHoldRoot.assign (static_cast<std::size_t> (bars), false);

    for (int bar = 0; bar < bars; ++bar)
    {
        const auto* section = context.sectionAt (context.barStart (bar) + 0.5 * barLength);

        if (section == nullptr)
            continue;

        // Bars into the section, from its first bar: 0 is bar 1 of the section.
        const int intoSection = static_cast<int> (std::floor ((context.barStart (bar) - section->startBeat) / barLength + 1.0e-6));
        const auto index = static_cast<std::size_t> (bar);

        if (section->role == SectionRole::intro && intoSection < 2)
        {
            decisions.layOut[index] = context.bandDrumsRestIntro;
            decisions.layOutBass[index] = context.bandDrumsRestIntro && context.bandHasKeysOrSynth();
        }
        else if (section->role == SectionRole::breakdown)
        {
            if (intoSection < 2)
                decisions.layOut[index] = true;
            else
                decisions.drumHeartbeat[index] = true;

            if (context.bandHasKeysOrSynth())
                decisions.layOutBass[index] = true;
            else
                decisions.bassHoldRoot[index] = true;
        }
    }

    // I1 and I4: the followed drums give the accent of every 16th (kick 1, snare 2,
    // crash 3) and the mean velocity of every bar.
    if (! context.followRhythm.empty())
    {
        const int stepsPerBar = juce::jmax (1, static_cast<int> (std::lround (barLength * 4.0)));
        decisions.accentMap.assign (static_cast<std::size_t> (bars * stepsPerBar), 0);
        decisions.drumBarVelocity.assign (static_cast<std::size_t> (bars), 0.0);
        std::vector<double> velocitySums (static_cast<std::size_t> (bars), 0.0);
        std::vector<int> velocityCounts (static_cast<std::size_t> (bars), 0);

        for (const auto& onset : context.followRhythm)
        {
            if (onset.gridBeat < 0.0 || onset.gridBeat >= static_cast<double> (bars) * barLength)
                continue;

            const int bar = barOfBeat (onset.gridBeat);

            // N6: a ghost snare (under velocity 50, the corpus rule) is not the bar's level, so the level the
            // followers shape toward is the kit's hits. The accents below still count every onset.
            const bool ghost = onset.snare > 0.2f && onset.velocity < 50;
            if (! ghost)
            {
                velocitySums[static_cast<std::size_t> (bar)] += onset.velocity;
                ++velocityCounts[static_cast<std::size_t> (bar)];
            }

            const int piece = onset.cymbal > 0.2f ? 3
                            : (onset.snare > 0.2f ? 2 : (onset.kick > 0.2f ? 1 : 0));

            if (piece == 0)
                continue;

            const double inBar = onset.gridBeat - static_cast<double> (bar) * barLength;
            const int step = juce::jlimit (0, stepsPerBar - 1,
                                           static_cast<int> (std::llround (inBar * 4.0)));
            auto& cell = decisions.accentMap[static_cast<std::size_t> (bar * stepsPerBar + step)];
            cell = juce::jmax (cell, piece);
        }

        for (int bar = 0; bar < bars; ++bar)
            if (velocityCounts[static_cast<std::size_t> (bar)] > 0)
                decisions.drumBarVelocity[static_cast<std::size_t> (bar)]
                    = velocitySums[static_cast<std::size_t> (bar)]
                      / static_cast<double> (velocityCounts[static_cast<std::size_t> (bar)]);
    }
}

juce::var BandContextBuilder::bandBrainToVar (const te::Edit& edit)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("bandSeed", static_cast<juce::int64> (bandSeed (edit)));
    o->setProperty ("masterGrooveTrackId", firstDrummerTrack (edit).toString());

    juce::Array<juce::var> players;

    for (auto* track : te::getAudioTracks (edit))
        for (auto* clip : track->getClips())
            if (auto* midi = dynamic_cast<te::MidiClip*> (clip))
            {
                const auto node = playerNodeOf (*midi);

                if (! node.isValid())
                    continue;

                auto* p = new juce::DynamicObject();
                p->setProperty ("clipId", midi->itemID.toString());
                p->setProperty ("trackId", track->itemID.toString());
                p->setProperty ("type", node.getProperty ("type").toString());
                p->setProperty ("style", node.getProperty ("style").toString());
                p->setProperty ("startBeat", clipStartBeat (*midi));
                p->setProperty ("endBeat", clipEndBeat (*midi));
                p->setProperty ("followTrackId", node.getProperty ("followTrackId").toString());
                players.add (juce::var (p));
            }

    o->setProperty ("players", players);
    return juce::var (o);
}

} // namespace kantus
