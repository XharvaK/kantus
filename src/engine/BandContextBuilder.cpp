#include "engine/BandContextBuilder.h"

#include "engine/ChordController.h"
#include "engine/ComposeEngine.h"
#include "engine/DrumMachineKitController.h"
#include "engine/DrumMap.h"
#include "engine/MarkerController.h"

#include <algorithm>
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

double clipStartBeat (const te::Clip& clip)
{
    return clip.edit.tempoSequence.toBeats (clip.getPosition().getStart()).inBeats();
}

double clipEndBeat (const te::Clip& clip)
{
    return clip.edit.tempoSequence.toBeats (clip.getPosition().getEnd()).inBeats();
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
    }

    std::sort (span.intervals.begin(), span.intervals.end());

    if (span.intervals.empty() || span.intervals.front() != 0)
        span.intervals.insert (span.intervals.begin(), 0);

    return span;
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
                                                              const te::MidiClip* exclude)
{
    std::vector<RhythmOnset> result;
    auto* track = dynamic_cast<te::ClipTrack*> (te::findTrackForID (edit, trackId));

    if (track == nullptr)
        return result;

    const double bpm = juce::jmax (20.0, frame.pocket.bpm);

    for (auto* clip : track->getClips())
    {
        auto* midi = dynamic_cast<te::MidiClip*> (clip);

        if (midi == nullptr || midi == exclude)
            continue;

        const double cStart = clipStartBeat (*midi);
        const double cEnd = clipEndBeat (*midi);

        if (cEnd <= startBeat || cStart >= endBeat)
            continue;

        const auto player = playerNodeOf (*midi);
        const bool drummerClip = player.getProperty ("type").toString() == "drummer";
        // A Drummer on a drum machine kit wrote the kit's pad notes, so read its hits with the kit's map.
        const auto* kit = drummerClip && midi->getTrack() != nullptr
                              ? DrumMachineKitController::findKitForTrack (*midi->getTrack())
                              : nullptr;
        const auto map = kit != nullptr ? DrumMachineKitController::buildKitDrumMap (*kit)
                                        : DrumMap::byId (player.getProperty ("drumMap", "gm").toString());
        const double contentStart = midi->getContentStartBeat().inBeats();

        // A plain MIDI clip counts as drums when most notes sit on GM drum keys on channel 10.
        bool looksLikeDrums = drummerClip;

        if (! looksLikeDrums)
        {
            int drumKeys = 0, total = 0;

            for (auto* note : midi->getSequence().getNotes())
            {
                ++total;
                const int p = note->getNoteNumber();

                if (p >= 35 && p <= 59)
                    ++drumKeys;
            }

            looksLikeDrums = total > 0 && midi->getMidiChannel().getChannelNumber() == 10
                             && drumKeys * 4 >= total * 3;
        }

        for (auto* note : midi->getSequence().getNotes())
        {
            const double absolute = contentStart + note->getStartBeat().inBeats();

            if (absolute < juce::jmax (startBeat, cStart) - 1.0e-6 || absolute >= juce::jmin (endBeat, cEnd) - 1.0e-6)
                continue;

            RhythmOnset onset;
            onset.beat = absolute - startBeat;
            onset.gridBeat = std::round (straightenSwing (onset.beat, frame) * 4.0) / 4.0;
            onset.offsetMs = players::beatsToMs (onset.beat - frame.swungBeat (onset.gridBeat), bpm);
            onset.velocity = note->getVelocity();

            const int pitch = note->getNoteNumber();
            const float strength = juce::jlimit (0.25f, 1.0f, static_cast<float> (onset.velocity) / 110.0f);

            if (looksLikeDrums)
            {
                switch (map.pieceFor (pitch))
                {
                    case DrumPiece::kick:       onset.kick = juce::jmax (0.55f, strength); break;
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
            }
            else
            {
                // A melodic track: low notes act like kicks, the rest as light pulse.
                if (pitch < 48) onset.kick = 0.6f * strength;
                else onset.hat = 0.3f * strength;
            }

            result.push_back (onset);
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
    const auto startPos = te::BeatPosition::fromBeats (start);

    context.regionLengthBeats = end - start;

    // Tempo and meter at the region start.
    const auto& sig = edit.tempoSequence.getTimeSigAt (startPos);
    context.pocket.beatsPerBar = juce::jmax (1, static_cast<int> (sig.numerator.get()));
    context.pocket.beatUnit = 4.0 / juce::jmax (1, static_cast<int> (sig.denominator.get()));
    context.pocket.bpm = edit.tempoSequence.getTempoAt (startPos).getBpm();
    context.regionStartBar = static_cast<int> (std::floor (start / context.beatsPerBar() + 1.0e-6));

    // R20 BA8 and K10: the meter grouping every player reads. The two named variants of an
    // asymmetric meter alternate with the absolute bar parity, so a region that starts on an
    // even bar states the first grouping and the next bar its rotation; a regular meter stores
    // its even grouping, which keeps the old player behaviour.
    {
        const auto variants = meters::groupingVariants (context.pocket.beatsPerBar,
                                                        context.meterDenominator());

        if (! variants.empty())
        {
            const int bars = juce::jmax (1, context.numBars());
            context.pocket.groupStarts.reserve (static_cast<std::size_t> (bars));

            for (int bar = 0; bar < bars; ++bar)
            {
                const int absBar = context.regionStartBar + bar;
                const auto index = static_cast<std::size_t> (std::abs (absBar))
                                   % variants.size();
                context.pocket.groupStarts.push_back (variants[index]);
            }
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

    // Harmony: region chords shadow the Chord track for this region only.
    if (options.followChords)
    {
        const bool useRegion = options.chordSource == "region" && options.regionChords.isValid()
                               && options.regionChords.getNumChildren() > 0;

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
        else
        {
            for (const auto& info : ChordController::getChords (edit))
            {
                const double cs = info.startBeat;
                const double ce = info.startBeat + juce::jmax (0.01, info.lengthBeats);

                if (ce <= start || cs >= end)
                    continue;

                context.chords.push_back (spanFromSymbol (info.name, cs - start, ce - start));
            }

            // The chord at the region end, so the last bar can lead into it.
            for (const auto& info : ChordController::getChords (edit))
            {
                const double ce = info.startBeat + juce::jmax (0.01, info.lengthBeats);

                if (info.startBeat <= end + 1.0e-6 && ce > end + 1.0e-6)
                {
                    context.nextChord = spanFromSymbol (info.name, end - start, ce - start);
                    context.hasNextChord = true;
                    break;
                }
            }
        }
    }

    // Sections from markers. A marker without a length runs to the next marker.
    {
        const auto markers = MarkerController::getMarkers (edit);
        const auto brain = edit.state.getChildWithName (kBandBrain);

        for (std::size_t i = 0; i < markers.size(); ++i)
        {
            const auto& m = markers[i];
            double mEnd = m.lengthBeats > 0.0 ? m.startBeat + m.lengthBeats
                                              : (i + 1 < markers.size() ? markers[i + 1].startBeat
                                                                        : std::numeric_limits<double>::max() / 4.0);
            if (mEnd <= start || m.startBeat >= end)
            {
                if (std::abs (m.startBeat - end) < 0.5)
                    context.regionEndsAtSectionChange = true;
                continue;
            }

            SectionSpan section;
            section.name = m.name;
            section.role = BandContext::roleForName (m.name);
            section.startBeat = m.startBeat - start;
            section.endBeat = juce::jmin (mEnd, end + 1024.0) - start;
            section.energy = BandContext::defaultEnergy (section.role);

            if (brain.isValid())
                for (const auto& override : brain)
                    if (override.hasType (kSectionEnergy)
                        && static_cast<int> (override.getProperty ("markerId", -1)) == m.markerId)
                        section.energy = juce::jlimit (0.0, 1.0, static_cast<double> (override.getProperty ("energy", section.energy)));

            context.sections.push_back (section);

            if (std::abs (m.startBeat - end) < 0.5)
                context.regionEndsAtSectionChange = true;
        }
    }

    // Band membership, the previous region on this track, and the follow source.
    const te::Track* selfTrack = options.self != nullptr ? options.self->getTrack() : nullptr;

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

            if (track == selfTrack && std::abs (ce - start) < 0.02
                && static_cast<double> (node.getProperty ("fills", 0.0)) >= 0.45)
                context.previousRegionEndedWithFill = true;

            if (ce <= start || cs >= end || track == selfTrack)
                continue;

            if (type == "bass") context.bandHasBass = true;
            if (type == "keys" || type == "keyboard") context.bandHasKeys = true;
            if (type == "drummer") context.bandHasDrums = true;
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

        context.followRhythm = rhythmFromTrack (edit, options.followTrackId, start, end, context, options.self);

        bool anyMidi = false;
        if (auto* track = dynamic_cast<te::ClipTrack*> (te::findTrackForID (edit, options.followTrackId)))
            for (auto* clip : track->getClips())
                if (dynamic_cast<te::MidiClip*> (clip) != nullptr)
                    anyMidi = true;

        context.audioFollowUnavailable = ! anyMidi;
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

    // Layout: a breakdown empties the band, and bar 0 of an intro may rest first.
    for (int bar = 0; bar < bars; ++bar)
    {
        const auto* section = context.sectionAt (context.barStart (bar) + 0.5 * barLength);

        if (section == nullptr)
            continue;

        if (section->role == SectionRole::breakdown
            || (bar == 0 && section->role == SectionRole::intro))
            decisions.layOut[static_cast<std::size_t> (bar)] = true;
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
            velocitySums[static_cast<std::size_t> (bar)] += onset.velocity;
            ++velocityCounts[static_cast<std::size_t> (bar)];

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
