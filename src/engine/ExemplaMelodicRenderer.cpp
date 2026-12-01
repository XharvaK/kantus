#include "engine/ExemplaMelodicRenderer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace kantus {

namespace {

int degreeAtomSemitones(const juce::String& rawAtom, const ChordSpan& chord)
{
    const auto atom = rawAtom.trim();
    if (atom == "R" || atom == "1") return 0;
    if (atom == "-8") return -12;
    if (atom == "b2") return 1;
    if (atom == "2") return 2;
    if (atom == "b3") return 3;
    if (atom == "3") return chord.isMinor() ? 3 : 4;
    if (atom == "4") return 5;
    if (atom == "b5") return 6;
    if (atom == "5") return chord.fifth();
    if (atom == "#5") return 8;
    if (atom == "6") return 9;
    if (atom == "b7") return 10;
    if (atom == "7") return chord.seventh() > 0 ? chord.seventh() : 11;
    if (atom == "8") return 12;
    if (atom == "9") return 14;
    if (atom == "11") return 17;
    if (atom == "13") return 21;
    return 0;
}

int closestPitchInRange(int pitchClass, int centre, int lowNote, int highNote) noexcept
{
    const int pc = ((pitchClass % 12) + 12) % 12;
    int best = juce::jlimit(lowNote, highNote, 36 + pc);
    int bestDist = 999;

    for (int oct = 0; oct <= 10; ++oct) {
        const int cand = oct * 12 + pc;
        if (cand < lowNote || cand > highNote)
            continue;
        const int dist = std::abs(cand - centre);
        if (dist < bestDist) {
            bestDist = dist;
            best = cand;
        }
    }

    if (bestDist == 999) {
        int fallback = ((centre / 12) * 12) + pc;
        while (fallback < lowNote && fallback + 12 <= highNote)
            fallback += 12;
        while (fallback > highNote && fallback - 12 >= lowNote)
            fallback -= 12;
        best = juce::jlimit(lowNote, highNote, fallback);
    }

    return best;
}

int clampOctaves(int pitch, int lowNote, int highNote) noexcept
{
    int p = pitch;
    while (p < lowNote && p + 12 <= 127)
        p += 12;
    while (p > highNote && p - 12 >= 0)
        p -= 12;
    if (p < lowNote || p > highNote)
        p = closestPitchInRange(p, (lowNote + highNote) / 2, lowNote, highNote);
    return juce::jlimit(0, 127, p);
}

std::vector<int> resolveTokenPitches(const juce::String& token,
                                     const ChordSpan& chord,
                                     const ChordSpan* nextChord,
                                     int lowNote,
                                     int highNote,
                                     int centrePitch,
                                     bool useBassAnchor,
                                     bool& outIsGhost,
                                     bool& outIsApproach)
{
    outIsGhost = false;
    outIsApproach = false;

    const auto tok = token.trim();
    if (tok.isEmpty() || tok == "." || tok == "~")
        return {};

    const int anchorPc = useBassAnchor ? chord.anchorPc() : chord.rootPc;
    const int rootBase = closestPitchInRange(anchorPc, centrePitch, lowNote, highNote);

    if (tok == "x") {
        outIsGhost = true;
        return { rootBase };
    }

    if (tok == "A") {
        outIsApproach = true;
        const ChordSpan& targetChord = (nextChord != nullptr && ! nextChord->noChord) ? *nextChord : chord;
        const int targetPc = useBassAnchor ? targetChord.anchorPc() : targetChord.rootPc;
        const int targetPitch = closestPitchInRange(targetPc, centrePitch, lowNote, highNote);
        const int approach = (targetPitch - 1 >= lowNote) ? (targetPitch - 1) : (targetPitch + 1);
        return { clampOctaves(approach, lowNote, highNote) };
    }

    juce::StringArray atoms;
    atoms.addTokens(tok, "+", "");
    atoms.removeEmptyStrings();
    if (atoms.isEmpty())
        return {};

    if (atoms.size() == 1) {
        const int semi = degreeAtomSemitones(atoms[0], chord);
        return { clampOctaves(rootBase + semi, lowNote, highNote) };
    }

    std::vector<int> pitches;
    pitches.reserve(static_cast<std::size_t>(atoms.size()));

    // Keep the chord centered gently by starting near the bottom of its natural stack.
    const int baseRoot = closestPitchInRange(anchorPc, juce::jmax(lowNote, centrePitch - 4), lowNote, highNote);
    int prev = -1;
    for (const auto& atom : atoms) {
        const int semi = degreeAtomSemitones(atom, chord);
        int p = baseRoot + semi;
        if (prev >= 0) {
            while (p <= prev)
                p += 12;
        }
        pitches.push_back(p);
        prev = p;
    }

    while (! pitches.empty() && pitches.back() > highNote && pitches.front() - 12 >= lowNote) {
        for (int& p : pitches)
            p -= 12;
    }

    std::vector<int> unique;
    for (int p : pitches) {
        const int c = clampOctaves(p, lowNote, highNote);
        if (std::find(unique.begin(), unique.end(), c) == unique.end())
            unique.push_back(c);
    }

    std::sort(unique.begin(), unique.end());
    return unique;
}

const ExemplaPattern* chooseBarPattern(const ExemplaCard& card,
                                       int bar,
                                       int absBar,
                                       double fills,
                                       double complexity,
                                       std::uint32_t streamSeed)
{
    if ((bar % 4) == 3 && card.hasTurnaround && fills >= 0.15)
        return &card.turnaround;

    if (card.hasVerseCell2 && ! card.hasVerseCell1)
        return &card.verseCell2;
    if (card.hasVerseCell1 && card.hasVerseCell2) {
        const double pickProb = juce::jlimit(0.15, 0.70, 0.20 + complexity * 0.45);
        if ((bar % 2 == 1 && complexity >= 0.65) || players::unit(streamSeed, static_cast<std::uint32_t>(absBar), 99u) < pickProb)
            return &card.verseCell2;
    }

    if (card.hasVerseCell1)
        return &card.verseCell1;
    if (card.hasTurnaround)
        return &card.turnaround;
    return nullptr;
}

const ExemplaPatternTrack* findVelTrackFor(const ExemplaPattern& pat, const juce::String& piece)
{
    const auto wanted = piece + "Vel";
    for (const auto& t : pat.tracks)
        if (t.piece.equalsIgnoreCase(wanted))
            return &t;
    for (const auto& t : pat.tracks)
        if (t.piece.endsWithIgnoreCase("Vel"))
            return &t;
    return nullptr;
}

int trackLevelAt(const ExemplaPatternTrack* velTrack, int srcStep) noexcept
{
    if (velTrack == nullptr || velTrack->steps.empty())
        return 6;
    const int lv = velTrack->steps[static_cast<std::size_t>(srcStep % static_cast<int>(velTrack->steps.size()))];
    return lv > 0 ? lv : 6;
}

void cleanupAndSortEvents(std::vector<PlayerEvent>& events, const BandContext& context)
{
    context.dropRestNotes(events);

    const double regionLen = context.regionLengthBeats;
    events.erase(std::remove_if(events.begin(), events.end(),
                                [regionLen](PlayerEvent& e) {
                                    if (! e.isNote())
                                        return false;
                                    if (e.startBeats >= regionLen - 0.01)
                                        return true;
                                    e.lengthBeats = juce::jmin(juce::jmax(0.02, e.lengthBeats),
                                                               juce::jmax(0.02, regionLen - e.startBeats));
                                    return false;
                                }),
                 events.end());

    std::stable_sort(events.begin(), events.end(), [](const PlayerEvent& a, const PlayerEvent& b) {
        if (std::abs(a.startBeats - b.startBeats) > 1.0e-7)
            return a.startBeats < b.startBeats;
        if (a.kind != b.kind)
            return static_cast<int>(a.kind) < static_cast<int>(b.kind);
        return a.pitch < b.pitch;
    });

    // Trim any earlier note on the same pitch so consecutive identical pitches never overlap.
    for (std::size_t i = 0; i < events.size(); ++i) {
        if (! events[i].isNote())
            continue;
        for (std::size_t j = i + 1; j < events.size(); ++j) {
            if (! events[j].isNote() || events[j].pitch != events[i].pitch)
                continue;
            if (events[j].startBeats >= events[i].endBeats() - 0.005)
                break;
            events[i].lengthBeats = juce::jmax(0.02, events[j].startBeats - events[i].startBeats - 0.01);
            break;
        }
    }
}

struct LaneRenderSpec
{
    const ExemplaPattern* pat = nullptr;
    const ExemplaPatternTrack* track = nullptr;
    const ExemplaPatternTrack* velTrack = nullptr;
    int bar = 0;
    int absBar = 0;
    double barStart = 0.0;
    double barLength = 4.0;
    int lowNote = 28;
    int highNote = 55;
    int centrePitch = 40;
    int channel = 1;
    bool useBassAnchor = true;
    double complexity = 0.5;
    double intensity = 0.5;
    double humanize = 0.35;
    double sustainScale = 0.85;
    double ghostChance = 0.3;
    std::uint32_t streamSeed = 1;
    juce::String residualPiece = "bass";
};

void renderLaneBar(std::vector<PlayerEvent>& outEvents,
                   const BandContext& context,
                   const LaneRenderSpec& spec)
{
    if (spec.pat == nullptr || spec.track == nullptr || ! spec.track->isSymbolic())
        return;

    const int patSteps = static_cast<int>(spec.track->tokens.size());
    if (patSteps <= 0)
        return;

    const double stepBeats = spec.pat->stepBeats > 0.0 ? spec.pat->stepBeats : 0.25;
    const int stepsInBar = juce::jmax(1, static_cast<int>(std::llround(spec.barLength / stepBeats)));

    for (int s = 0; s < stepsInBar; ++s) {
        const int srcIdx = s % patSteps;
        const auto& tok = spec.track->tokens[static_cast<std::size_t>(srcIdx)];
        if (tok == "." || tok == "~")
            continue;

        const double straightBeat = spec.barStart + static_cast<double>(s) * stepBeats;
        if (straightBeat >= context.regionLengthBeats - 0.01)
            break;

        const int level = trackLevelAt(spec.velTrack, srcIdx);

        // Deterministic complexity thinning keeps beat 1 downbeat solid and scales back inner steps.
        if (s > 0 && spec.complexity < 0.45 && tok != "x") {
            const double keepProb = juce::jlimit(0.18, 0.95, 0.25 + spec.complexity * 1.45);
            const double roll = players::unit(spec.streamSeed,
                                              static_cast<std::uint32_t>(spec.absBar),
                                              static_cast<std::uint32_t>(s + 17));
            if (roll >= keepProb)
                continue;
        }

        const auto& chord = context.chordAt(straightBeat);
        if (chord.noChord)
            continue;

        const ChordSpan* nextChord = context.chordAfter(straightBeat);
        if (nextChord == nullptr && context.hasNextChord)
            nextChord = &context.nextChord;

        bool isGhost = false;
        bool isApproach = false;
        const auto pitches = resolveTokenPitches(tok, chord, nextChord,
                                                 spec.lowNote, spec.highNote,
                                                 spec.centrePitch, spec.useBassAnchor,
                                                 isGhost, isApproach);
        if (pitches.empty())
            continue;

        if (isGhost && players::unit(spec.streamSeed, static_cast<std::uint32_t>(spec.absBar),
                                     static_cast<std::uint32_t>(s + 53)) > spec.ghostChance)
            continue;

        int spanSteps = 1;
        for (int look = s + 1; look < stepsInBar; ++look) {
            const auto& nextTok = spec.track->tokens[static_cast<std::size_t>(look % patSteps)];
            if (nextTok != "~")
                break;
            ++spanSteps;
        }

        const double rawLen = static_cast<double>(spanSteps) * stepBeats * spec.sustainScale;
        const double noteLen = isGhost ? juce::jmin(0.12, stepBeats * 0.65)
                                       : juce::jmax(0.08, rawLen);

        const double energy = context.energyAt(straightBeat);
        int vel = 38 + level * 8 + juce::roundToInt((spec.intensity - 0.5) * 34.0 + (energy - 0.5) * 14.0);
        const double drumLv = context.drumLevelAt(spec.bar);
        if (drumLv > 0.0)
            vel += juce::roundToInt((drumLv - static_cast<double>(vel)) * 0.25);

        if (isGhost)
            vel = juce::jlimit(20, 62, vel - 28);
        else
            vel = juce::jlimit(24, 122, vel);

        const double extraMs = context.residualMs(spec.residualPiece,
                                                  static_cast<std::int64_t>(spec.absBar) * 32 + s)
                               * spec.humanize;
        const double playedBeat = juce::jmax(0.0, context.performedBeat(straightBeat, extraMs, true));
        if (playedBeat >= context.regionLengthBeats - 0.01)
            continue;

        for (int pitch : pitches) {
            PlayerEvent ev;
            ev.kind = PlayerEvent::Kind::note;
            ev.pitch = pitch;
            ev.startBeats = playedBeat;
            ev.lengthBeats = noteLen;
            ev.velocity = vel;
            ev.channel = spec.channel;
            ev.articulation = isGhost ? "ghost" : (isApproach ? "approach" : "root");
            outEvents.push_back(std::move(ev));
        }
    }
}

} // namespace

std::vector<PlayerEvent> renderExemplaBass(const ExemplaCard& card,
                                           const BassRequest& request,
                                           const BandContext& contextIn)
{
    BandContext context = contextIn;
    context.normalise();
    if (context.regionLengthBeats <= 1.0e-6)
        return {};

    if (! request.followChords)
        context.chords = { context.tonicChord(0.0, context.regionLengthBeats) };

    context.normalise();
    if (request.followChords && context.hasNextChord)
        context.chords.push_back(context.nextChord);
    context.fillNoChordSpans();

    const double barLength = juce::jmax(0.5, context.beatsPerBar());
    const int numBars = juce::jmax(1, static_cast<int>(std::ceil(context.regionLengthBeats / barLength - 1.0e-6)));
    const int lowNote = juce::jlimit(23, 40, request.lowestNote);
    const int highNote = juce::jlimit(lowNote + 12, 67, request.highestNote);
    const int centrePitch = (lowNote + highNote) / 2;
    const double sustainScale = juce::jlimit(0.45, 0.98, 0.55 + request.phrasing * 0.43);
    const std::uint32_t streamSeed = players::stream(request.seed, players::tag("exempla.bass"));

    std::vector<PlayerEvent> events;
    events.reserve(static_cast<std::size_t>(numBars) * 16);

    for (int bar = 0; bar < numBars; ++bar) {
        if (static_cast<std::size_t>(bar) < context.decisions.layOutBass.size()
            && context.decisions.layOutBass[static_cast<std::size_t>(bar)])
            continue;

        const double barStart = static_cast<double>(bar) * barLength;
        if (barStart >= context.regionLengthBeats - 0.01)
            break;

        const int absBar = context.regionStartBar + bar;
        const auto* pat = chooseBarPattern(card, bar, absBar, request.fills, request.complexity, streamSeed);
        if (pat == nullptr)
            continue;

        const ExemplaPatternTrack* bassTrack = nullptr;
        for (const auto& t : pat->tracks) {
            if (t.piece.equalsIgnoreCase("bass") && t.isSymbolic()) {
                bassTrack = &t;
                break;
            }
        }
        if (bassTrack == nullptr) {
            for (const auto& t : pat->tracks) {
                if (t.isSymbolic()) {
                    bassTrack = &t;
                    break;
                }
            }
        }
        if (bassTrack == nullptr)
            continue;

        LaneRenderSpec spec;
        spec.pat = pat;
        spec.track = bassTrack;
        spec.velTrack = findVelTrackFor(*pat, bassTrack->piece);
        spec.bar = bar;
        spec.absBar = absBar;
        spec.barStart = barStart;
        spec.barLength = barLength;
        spec.lowNote = lowNote;
        spec.highNote = highNote;
        spec.centrePitch = centrePitch;
        spec.channel = request.channel;
        spec.useBassAnchor = true;
        spec.complexity = request.complexity;
        spec.intensity = request.intensity;
        spec.humanize = request.humanize;
        spec.sustainScale = sustainScale;
        spec.ghostChance = request.ghostsAndMutes;
        spec.streamSeed = streamSeed;
        spec.residualPiece = "bass";
        renderLaneBar(events, context, spec);
    }

    cleanupAndSortEvents(events, context);
    return events;
}

std::vector<PlayerEvent> renderExemplaKeys(const ExemplaCard& card,
                                           const KeysRequest& request,
                                           const BandContext& contextIn)
{
    BandContext context = contextIn;
    context.normalise();
    if (context.regionLengthBeats <= 1.0e-6 || context.chords.empty())
        return {};

    context.fillNoChordSpans();
    if (! request.followChords && ! context.chords.empty()) {
        auto tonic = context.chords.front();
        tonic.startBeat = 0.0;
        tonic.endBeat = context.regionLengthBeats;
        tonic.noChord = false;
        context.chords = { tonic };
        context.hasNextChord = false;
    }
    if (request.followChords && context.hasNextChord)
        context.chords.push_back(context.nextChord);

    const double barLength = juce::jmax(0.5, context.beatsPerBar());
    const int numBars = juce::jmax(1, static_cast<int>(std::ceil(context.regionLengthBeats / barLength - 1.0e-6)));
    const bool playLeft = request.leftHand && request.leftVoicing != "off";
    const bool playRight = request.rightHand;
    const int rhTop = request.registerTop >= 60 ? juce::jlimit(64, 96, request.registerTop)
                                                : (card.registerHigh >= 64 ? juce::jlimit(64, 90, card.registerHigh) : 84);
    const int rhCentre = juce::jlimit(58, rhTop - 4, request.rightPosition);
    const int lhLow = card.registerLow > 0 ? juce::jlimit(28, 45, card.registerLow) : 33;
    const int lhCentre = juce::jlimit(lhLow + 3, 50, request.leftPosition);
    const std::uint32_t streamSeed = players::stream(request.seed, players::tag("exempla.keys"));

    std::vector<PlayerEvent> events;
    events.reserve(static_cast<std::size_t>(numBars) * 24);

    for (int bar = 0; bar < numBars; ++bar) {
        const double barStart = static_cast<double>(bar) * barLength;
        if (barStart >= context.regionLengthBeats - 0.01)
            break;

        const int absBar = context.regionStartBar + bar;
        const auto* pat = chooseBarPattern(card, bar, absBar, request.fills, request.complexity, streamSeed);
        if (pat == nullptr)
            continue;

        for (const auto& track : pat->tracks) {
            if (! track.isSymbolic())
                continue;

            const bool isLH = track.piece.equalsIgnoreCase("keysLH");
            const bool isRH = track.piece.equalsIgnoreCase("keysRH");
            if (isLH && ! playLeft)
                continue;
            if (isRH && ! playRight)
                continue;
            if (! isLH && ! isRH)
                continue;

            LaneRenderSpec spec;
            spec.pat = pat;
            spec.track = &track;
            spec.velTrack = findVelTrackFor(*pat, track.piece);
            spec.bar = bar;
            spec.absBar = absBar;
            spec.barStart = barStart;
            spec.barLength = barLength;
            spec.lowNote = isLH ? lhLow : 55;
            spec.highNote = isLH ? 53 : rhTop;
            spec.centrePitch = isLH ? lhCentre : rhCentre;
            spec.channel = request.channel;
            spec.useBassAnchor = isLH;
            spec.complexity = request.complexity;
            spec.intensity = request.intensity;
            spec.humanize = request.humanize;
            spec.sustainScale = 0.88;
            spec.ghostChance = 0.25;
            spec.streamSeed = streamSeed + (isLH ? 11u : 29u);
            spec.residualPiece = "keys";
            renderLaneBar(events, context, spec);
        }
    }

    cleanupAndSortEvents(events, context);
    return events;
}

std::vector<PlayerEvent> renderExemplaSynth(const ExemplaCard& card,
                                            const SynthPlayerRequest& request,
                                            const BandContext& contextIn)
{
    BandContext context = contextIn;
    context.normalise();
    if (context.regionLengthBeats <= 1.0e-6 || context.chords.empty())
        return {};

    context.fillNoChordSpans();
    if (context.hasNextChord)
        context.chords.push_back(context.nextChord);

    const double barLength = juce::jmax(0.5, context.beatsPerBar());
    const int numBars = juce::jmax(1, static_cast<int>(std::ceil(context.regionLengthBeats / barLength - 1.0e-6)));
    const int lowNote = card.registerLow > 0 ? juce::jlimit(28, 60, card.registerLow) : 45;
    const int highNote = card.registerHigh > lowNote + 12 ? juce::jlimit(64, 96, card.registerHigh)
                                                          : juce::jlimit(lowNote + 12, 96, lowNote + request.octaveRange * 12 + 7);
    const int centrePitch = (lowNote + highNote) / 2;
    const double sustainScale = request.legato ? 0.98 : juce::jlimit(0.35, 0.96, request.gate * 1.15);
    const std::uint32_t streamSeed = players::stream(request.seed, players::tag("exempla.synth"));

    std::vector<PlayerEvent> events;
    events.reserve(static_cast<std::size_t>(numBars) * 20);

    for (int bar = 0; bar < numBars; ++bar) {
        const double barStart = static_cast<double>(bar) * barLength;
        if (barStart >= context.regionLengthBeats - 0.01)
            break;

        const int absBar = context.regionStartBar + bar;
        const auto* pat = chooseBarPattern(card, bar, absBar, 0.5, request.complexity, streamSeed);
        if (pat == nullptr)
            continue;

        const ExemplaPatternTrack* synthTrack = nullptr;
        for (const auto& t : pat->tracks) {
            if (t.piece.equalsIgnoreCase("synth") && t.isSymbolic()) {
                synthTrack = &t;
                break;
            }
        }
        if (synthTrack == nullptr) {
            for (const auto& t : pat->tracks) {
                if (t.isSymbolic()) {
                    synthTrack = &t;
                    break;
                }
            }
        }
        if (synthTrack == nullptr)
            continue;

        LaneRenderSpec spec;
        spec.pat = pat;
        spec.track = synthTrack;
        spec.velTrack = findVelTrackFor(*pat, synthTrack->piece);
        spec.bar = bar;
        spec.absBar = absBar;
        spec.barStart = barStart;
        spec.barLength = barLength;
        spec.lowNote = lowNote;
        spec.highNote = highNote;
        spec.centrePitch = centrePitch;
        spec.channel = request.channel;
        spec.useBassAnchor = false;
        spec.complexity = request.complexity;
        spec.intensity = request.intensity;
        spec.humanize = request.humanize;
        spec.sustainScale = sustainScale;
        spec.ghostChance = 0.35;
        spec.streamSeed = streamSeed;
        spec.residualPiece = "keys";
        renderLaneBar(events, context, spec);
    }

    cleanupAndSortEvents(events, context);
    return events;
}

} // namespace kantus
