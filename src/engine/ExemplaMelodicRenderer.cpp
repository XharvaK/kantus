#include "engine/ExemplaMelodicRenderer.h"
#include "engine/PhaseWarp.h"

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
                                       const BandContext& context,
                                       int absBar,
                                       double barStart,
                                       double barLength,
                                       double fills,
                                       double complexity,
                                       std::uint32_t streamSeed)
{
    const double energy = context.energyAt(barStart + 0.5 * barLength);
    if (BandContext::isChorusLevel(energy) && ! card.chorus8Bars.empty())
        return &card.chorus8Bars[static_cast<std::size_t>(absBar % static_cast<int>(card.chorus8Bars.size()))];

    if (! BandContext::isChorusLevel(energy) && ! card.verse8Bars.empty())
        return &card.verse8Bars[static_cast<std::size_t>(absBar % static_cast<int>(card.verse8Bars.size()))];

    if ((absBar % 4) == 3 && card.hasTurnaround && fills >= 0.15)
        return &card.turnaround;

    if (card.hasVerseCell2 && ! card.hasVerseCell1)
        return &card.verseCell2;
    if (card.hasVerseCell1 && card.hasVerseCell2) {
        const double pickProb = juce::jlimit(0.15, 0.70, 0.20 + complexity * 0.45);
        if ((absBar % 2 == 1 && complexity >= 0.65)
            || players::unit(streamSeed, static_cast<std::uint32_t>(absBar), 99u) < pickProb)
            return &card.verseCell2;
    }

    if (card.hasVerseCell1)
        return &card.verseCell1;
    if (card.hasTurnaround)
        return &card.turnaround;
    return nullptr;
}

bool isBarInFill(const BandContext& context, double barStart, double barLength) noexcept
{
    const double barEnd = barStart + barLength;
    for (const auto& span : context.decisions.fillSpans) {
        if (span.endBeat > barStart + 0.05 && span.startBeat < barEnd - 0.05)
            return true;
    }
    return false;
}

std::vector<double> extractBarKickBeats(const BandContext& context,
                                        int bar,
                                        double barStart,
                                        double barLength)
{
    std::vector<double> kicks;
    const auto& map = context.decisions.accentMap;
    if (! map.empty()) {
        const int base = bar * 16;
        const double step = barLength / 16.0;
        for (int s = 0; s < 16; ++s) {
            const int idx = base + s;
            if (idx >= 0 && static_cast<std::size_t>(idx) < map.size()
                && map[static_cast<std::size_t>(idx)] == 1)
                kicks.push_back(barStart + static_cast<double>(s) * step);
        }
    }

    for (const auto& onset : context.followRhythm) {
        if (onset.kick >= 0.5f && onset.beat >= barStart - 0.12 && onset.beat < barStart + barLength + 0.12)
            kicks.push_back(onset.beat);
    }

    std::sort(kicks.begin(), kicks.end());
    kicks.erase(std::unique(kicks.begin(), kicks.end(), [](double a, double b) {
        return std::abs(a - b) < 0.02;
    }), kicks.end());
    return kicks;
}

bool hasSnareNearStep(const BandContext& context, int bar, int step16, double straightBeat) noexcept
{
    const auto& map = context.decisions.accentMap;
    if (! map.empty()) {
        const int idx = bar * 16 + juce::jlimit(0, 15, step16);
        if (idx >= 0 && static_cast<std::size_t>(idx) < map.size()
            && map[static_cast<std::size_t>(idx)] == 2)
            return true;
    }
    return context.snareAt(straightBeat, 0.12) >= 0.5f;
}

struct PhraseSolvedChord
{
    double startBeat = 0.0;
    double endBeat = 4.0;
    std::vector<int> pitches;
};

double meanPitch(const std::vector<int>& notes) noexcept
{
    if (notes.empty())
        return 60.0;
    int sum = 0;
    for (int n : notes)
        sum += n;
    return static_cast<double>(sum) / static_cast<double>(notes.size());
}

std::vector<std::vector<int>> buildChordCandidates(const ChordSpan& chord,
                                                   int lowNote,
                                                   int highNote,
                                                   int centrePitch,
                                                   bool allowRootless)
{
    std::vector<int> pcs;
    pcs.push_back(((chord.rootPc % 12) + 12) % 12);
    for (int iv : chord.intervals) {
        const int pc = ((chord.rootPc + iv) % 12 + 12) % 12;
        if (std::find(pcs.begin(), pcs.end(), pc) == pcs.end())
            pcs.push_back(pc);
        if (pcs.size() >= 4)
            break;
    }
    if (pcs.size() == 3) {
        // Optional root doubling gives richer 4-voice close/drop2 shapes cleanly if needed.
        pcs.push_back(pcs.front());
    }

    std::vector<std::vector<int>> pcSets;
    pcSets.push_back(pcs);
    if (allowRootless && chord.intervals.size() >= 4) {
        std::vector<int> rootless;
        for (std::size_t i = 1; i < chord.intervals.size() && rootless.size() < 4; ++i)
            rootless.push_back(((chord.rootPc + chord.intervals[i]) % 12 + 12) % 12);
        if (rootless.size() == 3)
            rootless.push_back(((chord.rootPc + 14) % 12 + 12) % 12); // add 9th color cleanly
        if (rootless.size() >= 3)
            pcSets.push_back(std::move(rootless));
    }

    std::vector<std::vector<int>> candidates;
    for (const auto& set : pcSets) {
        const int nVoices = static_cast<int>(set.size());
        for (int baseOct = 2; baseOct <= 6; ++baseOct) {
            for (int inv = 0; inv < nVoices; ++inv) {
                std::vector<int> close;
                close.reserve(static_cast<std::size_t>(nVoices));
                int prev = -1;
                for (int i = 0; i < nVoices; ++i) {
                    const int pc = set[static_cast<std::size_t>((inv + i) % nVoices)];
                    int p = baseOct * 12 + pc;
                    if (prev >= 0) {
                        while (p <= prev)
                            p += 12;
                    }
                    close.push_back(p);
                    prev = p;
                }

                auto tryAccept = [&](std::vector<int> v) {
                    std::sort(v.begin(), v.end());
                    v.erase(std::unique(v.begin(), v.end()), v.end());
                    if (v.size() < 3)
                        return;
                    if (v.front() >= lowNote && v.back() <= highNote && (v.back() - v.front()) <= 14)
                        candidates.push_back(std::move(v));
                };

                tryAccept(close);
                if (close.size() == 4) {
                    auto drop2 = close;
                    drop2[2] -= 12;
                    tryAccept(std::move(drop2));
                }
            }
        }
    }

    std::sort(candidates.begin(), candidates.end());
    candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());

    if (candidates.empty()) {
        std::vector<int> fallback;
        int prev = -1;
        for (int iv : chord.intervals) {
            int p = closestPitchInRange((chord.rootPc + iv) % 12, centrePitch, lowNote, highNote);
            if (prev >= 0 && p <= prev && p + 12 <= highNote)
                p += 12;
            fallback.push_back(p);
            prev = p;
        }
        std::sort(fallback.begin(), fallback.end());
        fallback.erase(std::unique(fallback.begin(), fallback.end()), fallback.end());
        if (! fallback.empty())
            candidates.push_back(std::move(fallback));
    }

    return candidates;
}

double voiceLeadingTransitionCost(const std::vector<int>& prev,
                                  const std::vector<int>& curr,
                                  int centrePitch,
                                  double parallelPenalty) noexcept
{
    double cost = 0.0;
    const std::size_t shared = std::min(prev.size(), curr.size());
    for (std::size_t k = 0; k < shared; ++k)
        cost += static_cast<double>(std::abs(curr[k] - prev[k]));
    if (prev.size() != curr.size())
        cost += 2.0 * static_cast<double>(std::max(prev.size(), curr.size()) - shared);

    cost += 0.35 * std::abs(meanPitch(curr) - static_cast<double>(centrePitch));

    int commonTones = 0;
    for (int p : curr)
        if (std::find(prev.begin(), prev.end(), p) != prev.end())
            ++commonTones;
    cost -= 1.25 * static_cast<double>(commonTones);

    if (parallelPenalty > 0.0 && shared >= 2) {
        int parallels = 0;
        for (std::size_t i = 0; i < shared; ++i) {
            for (std::size_t j = i + 1; j < shared; ++j) {
                const int d1 = curr[i] - prev[i];
                const int d2 = curr[j] - prev[j];
                if (d1 == 0 || d2 == 0 || (d1 > 0) != (d2 > 0))
                    continue;
                const int intPrev = ((prev[j] - prev[i]) % 12 + 12) % 12;
                const int intCurr = ((curr[j] - curr[i]) % 12 + 12) % 12;
                if (intPrev == intCurr && (intCurr == 0 || intCurr == 7))
                    ++parallels;
            }
        }
        cost += parallelPenalty * static_cast<double>(parallels) * 4.0;
    }

    return cost;
}

std::vector<PhraseSolvedChord> solvePhraseVoicings(const BandContext& context,
                                                   double wStart,
                                                   double wEnd,
                                                   int lowNote,
                                                   int highNote,
                                                   int centrePitch,
                                                   double parallelPenalty)
{
    // Collect distinct chords strictly within this 4-bar phrase window [wStart, wEnd).
    struct HarmonicStep { double s; double e; const ChordSpan* chord; };
    std::vector<HarmonicStep> steps;
    for (const auto& c : context.chords) {
        if (c.noChord || c.endBeat <= wStart + 1.0e-5 || c.startBeat >= wEnd - 1.0e-5)
            continue;
        const double cs = juce::jmax(wStart, c.startBeat);
        const double ce = juce::jmin(wEnd, c.endBeat);
        if (! steps.empty()
            && steps.back().chord->rootPc == c.rootPc
            && steps.back().chord->intervals == c.intervals
            && std::abs(steps.back().e - cs) < 0.05) {
            steps.back().e = ce;
            continue;
        }
        steps.push_back({ cs, ce, &c });
    }

    if (steps.empty())
        return {};

    const bool allowRootless = context.bandHasBass;
    std::vector<std::vector<std::vector<int>>> candPerStep(steps.size());
    for (std::size_t t = 0; t < steps.size(); ++t)
        candPerStep[t] = buildChordCandidates(*steps[t].chord, lowNote, highNote, centrePitch, allowRootless);

    std::vector<std::vector<double>> dpCost(steps.size());
    std::vector<std::vector<int>> dpPrev(steps.size());

    dpCost[0].resize(candPerStep[0].size());
    dpPrev[0].assign(candPerStep[0].size(), -1);
    for (std::size_t j = 0; j < candPerStep[0].size(); ++j) {
        const auto& v = candPerStep[0][j];
        const double spanPenalty = 0.15 * static_cast<double>(v.back() - v.front());
        dpCost[0][j] = 0.65 * std::abs(meanPitch(v) - static_cast<double>(centrePitch)) + spanPenalty;
    }

    for (std::size_t t = 1; t < steps.size(); ++t) {
        const std::size_t mCurr = candPerStep[t].size();
        const std::size_t mPrev = candPerStep[t - 1].size();
        dpCost[t].assign(mCurr, 1.0e9);
        dpPrev[t].assign(mCurr, 0);

        for (std::size_t j = 0; j < mCurr; ++j) {
            for (std::size_t i = 0; i < mPrev; ++i) {
                const double trans = voiceLeadingTransitionCost(candPerStep[t - 1][i],
                                                                candPerStep[t][j],
                                                                centrePitch,
                                                                parallelPenalty);
                const double total = dpCost[t - 1][i] + trans;
                if (total < dpCost[t][j] - 1.0e-9) {
                    dpCost[t][j] = total;
                    dpPrev[t][j] = static_cast<int>(i);
                }
            }
        }
    }

    int bestLast = 0;
    double bestVal = 1.0e12;
    for (std::size_t j = 0; j < dpCost.back().size(); ++j) {
        if (dpCost.back()[j] < bestVal) {
            bestVal = dpCost.back()[j];
            bestLast = static_cast<int>(j);
        }
    }

    std::vector<PhraseSolvedChord> solved(steps.size());
    int curIdx = bestLast;
    for (int t = static_cast<int>(steps.size()) - 1; t >= 0; --t) {
        solved[static_cast<std::size_t>(t)].startBeat = steps[static_cast<std::size_t>(t)].s;
        solved[static_cast<std::size_t>(t)].endBeat = steps[static_cast<std::size_t>(t)].e;
        solved[static_cast<std::size_t>(t)].pitches = candPerStep[static_cast<std::size_t>(t)][static_cast<std::size_t>(curIdx)];
        curIdx = dpPrev[static_cast<std::size_t>(t)][static_cast<std::size_t>(curIdx)];
    }

    return solved;
}

const std::vector<int>* lookupSolvedVoicing(const std::vector<PhraseSolvedChord>& phraseVoicings,
                                            double beat) noexcept
{
    for (const auto& sc : phraseVoicings)
        if (beat >= sc.startBeat - 0.02 && beat < sc.endBeat - 0.01)
            return &sc.pitches;
    return nullptr;
}

void emitKeysSustainPedal(std::vector<PlayerEvent>& outEvents,
                          const BandContext& context,
                          int channel)
{
    if (context.regionLengthBeats <= 0.1 || context.chords.empty())
        return;

    const double bpm = context.pocket.bpm > 10.0 ? context.pocket.bpm : 120.0;
    const double pressDelay = players::msToBeats(24.0, bpm);

    auto pushCc64 = [&](double beat, int val) {
        PlayerEvent ev;
        ev.kind = PlayerEvent::Kind::controller;
        ev.pitch = 64;
        ev.value = juce::jlimit(0, 127, val);
        ev.startBeats = juce::jlimit(0.0, juce::jmax(0.0, context.regionLengthBeats - 0.005), beat);
        ev.lengthBeats = 0.0;
        ev.velocity = 0;
        ev.channel = channel;
        ev.articulation = "pedal";
        outEvents.push_back(std::move(ev));
    };

    const ChordSpan* prev = nullptr;
    for (const auto& c : context.chords) {
        if (c.startBeat >= context.regionLengthBeats - 0.02)
            break;
        if (c.noChord) {
            if (prev != nullptr)
                pushCc64(c.startBeat, 0);
            prev = nullptr;
            continue;
        }
        const bool harmonicChange = (prev == nullptr)
                                      || (prev->rootPc != c.rootPc)
                                      || (prev->intervals != c.intervals);
        if (harmonicChange) {
            if (c.startBeat > 0.02)
                pushCc64(juce::jmax(0.0, c.startBeat - 0.015), 0);
            else
                pushCc64(0.0, 0);
            if (c.startBeat + pressDelay < context.regionLengthBeats - 0.05)
                pushCc64(c.startBeat + pressDelay, 127);
        }
        prev = &c;
    }

    pushCc64(juce::jmax(0.0, context.regionLengthBeats - 0.02), 0);
}

void emitSynthExpressionBar(std::vector<PlayerEvent>& outEvents,
                            const BandContext& context,
                            double barStart,
                            double barLength,
                            int bar,
                            int channel,
                            int controllerNumber)
{
    const int ccNum = (controllerNumber > 0 && controllerNumber <= 119) ? controllerNumber : 74;
    for (int sub = 0; sub < 2; ++sub) {
        const double beat = barStart + static_cast<double>(sub) * (0.5 * barLength);
        if (beat >= context.regionLengthBeats - 0.01)
            break;
        const double energy = context.energyAt(beat);
        const double wave = std::sin(static_cast<double>(bar * 2 + sub) * 0.85);

        PlayerEvent ccCutoff;
        ccCutoff.kind = PlayerEvent::Kind::controller;
        ccCutoff.pitch = ccNum;
        ccCutoff.value = juce::jlimit(28, 124, juce::roundToInt(38.0 + energy * 68.0 + wave * 10.0));
        ccCutoff.startBeats = beat;
        ccCutoff.lengthBeats = 0.0;
        ccCutoff.velocity = 0;
        ccCutoff.channel = channel;
        ccCutoff.articulation = "expr";
        outEvents.push_back(std::move(ccCutoff));

        PlayerEvent ccExpr;
        ccExpr.kind = PlayerEvent::Kind::controller;
        ccExpr.pitch = 11;
        ccExpr.value = juce::jlimit(58, 124, juce::roundToInt(66.0 + energy * 48.0));
        ccExpr.startBeats = beat;
        ccExpr.lengthBeats = 0.0;
        ccExpr.velocity = 0;
        ccExpr.channel = channel;
        ccExpr.articulation = "expr";
        outEvents.push_back(std::move(ccExpr));
    }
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
    const std::vector<PhraseSolvedChord>* phraseVoicings = nullptr;
    const std::vector<double>* barKicks = nullptr;
    const PhaseWarpProfile* phaseWarp = nullptr;
    int bar = 0;
    int absBar = 0;
    double barStart = 0.0;
    double barLength = 4.0;
    int lowNote = 28;
    int highNote = 55;
    int centrePitch = 40;
    int channel = 1;
    bool useBassAnchor = true;
    bool isBass = false;
    bool useViterbiChord = false;
    bool barInFill = false;
    double complexity = 0.5;
    double intensity = 0.5;
    double humanize = 0.35;
    double sustainScale = 0.85;
    double ghostChance = 0.3;
    double kickLockWeight = 0.0;
    double snareDuckWeight = 0.0;
    double slidesProb = 0.0;
    double chordRollMs = 0.0;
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
    const double bpm = context.pocket.bpm > 10.0 ? context.pocket.bpm : 120.0;

    for (int s = 0; s < stepsInBar; ++s) {
        const int srcIdx = s % patSteps;
        const auto& tok = spec.track->tokens[static_cast<std::size_t>(srcIdx)];
        if (tok == "." || tok == "~")
            continue;

        double straightBeat = spec.barStart + static_cast<double>(s) * stepBeats;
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

        // Fill breathing: open musical space on weak inner subdivisions during a drum fill.
        if (spec.barInFill && s > 0 && level < 7) {
            const double roll = players::unit(spec.streamSeed,
                                              static_cast<std::uint32_t>(spec.absBar),
                                              static_cast<std::uint32_t>(s + 101));
            if (roll < 0.62)
                continue;
        }

        const int step16 = juce::jlimit(0, 15, static_cast<int>(std::llround((straightBeat - spec.barStart) * 4.0)));
        const bool snareHere = ! spec.isBass && spec.snareDuckWeight > 0.20
                               && hasSnareNearStep(context, spec.bar, step16, straightBeat);
        if (snareHere && s > 0 && level <= 5) {
            const double roll = players::unit(spec.streamSeed,
                                              static_cast<std::uint32_t>(spec.absBar),
                                              static_cast<std::uint32_t>(s + 131));
            if (roll < spec.snareDuckWeight)
                continue;
        }

        bool isKickLocked = false;
        if (spec.isBass && spec.kickLockWeight > 0.20 && spec.barKicks != nullptr && ! spec.barKicks->empty()) {
            double bestKick = -1.0;
            double bestDist = 0.27;
            for (double kb : *spec.barKicks) {
                const double d = std::abs(kb - straightBeat);
                if (d < bestDist) {
                    bestDist = d;
                    bestKick = kb;
                }
            }
            if (bestKick >= 0.0 && (s > 0 || bestDist < 0.12)
                && (spec.kickLockWeight >= 0.55
                    || players::unit(spec.streamSeed,
                                     static_cast<std::uint32_t>(spec.absBar),
                                     static_cast<std::uint32_t>(s + 157)) < spec.kickLockWeight)) {
                straightBeat = bestKick;
                isKickLocked = true;
            }
        }

        const auto& chord = context.chordAt(straightBeat);
        if (chord.noChord)
            continue;

        const ChordSpan* nextChord = context.chordAfter(straightBeat);
        if (nextChord == nullptr && context.hasNextChord)
            nextChord = &context.nextChord;

        bool isGhost = false;
        bool isApproach = false;
        std::vector<int> pitches;
        if (spec.useViterbiChord && spec.phraseVoicings != nullptr
            && (tok.containsChar('+') || tok == "C")) {
            if (const auto* solved = lookupSolvedVoicing(*spec.phraseVoicings, straightBeat))
                pitches = *solved;
        }
        if (pitches.empty()) {
            pitches = resolveTokenPitches(tok, chord, nextChord,
                                          spec.lowNote, spec.highNote,
                                          spec.centrePitch, spec.useBassAnchor,
                                          isGhost, isApproach);
        }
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
        if (isKickLocked)
            vel += 5;
        if (spec.barInFill)
            vel -= 10;
        if (snareHere)
            vel -= juce::roundToInt(10.0 * spec.snareDuckWeight);

        if (isGhost)
            vel = juce::jlimit(20, 62, vel - 28);
        else
            vel = juce::jlimit(24, 122, vel);

        double warpedBeat = straightBeat;
        if (spec.phaseWarp != nullptr && ! spec.phaseWarp->lowBpmAnchors.empty())
            warpedBeat = PhaseWarp::warpBeat(straightBeat, spec.barLength, bpm, *spec.phaseWarp);

        const double extraMs = context.residualMs(spec.residualPiece,
                                                  static_cast<std::int64_t>(spec.absBar) * 32 + s)
                               * spec.humanize;
        const bool usePocket = spec.humanize > 1.0e-9;
        const double playedBeat = juce::jmax(0.0, context.performedBeat(warpedBeat, extraMs, usePocket));
        if (playedBeat >= context.regionLengthBeats - 0.01)
            continue;

        const bool emitSlide = spec.isBass && isApproach && spec.slidesProb > 0.20;
        if (emitSlide) {
            PlayerEvent bendStart;
            bendStart.kind = PlayerEvent::Kind::pitchBend;
            bendStart.pitch = 0;
            bendStart.value = 7168;
            bendStart.startBeats = juce::jmax(0.0, playedBeat - 0.002);
            bendStart.lengthBeats = 0.0;
            bendStart.velocity = 0;
            bendStart.channel = spec.channel;
            bendStart.articulation = "slide";
            outEvents.push_back(std::move(bendStart));

            PlayerEvent bendEnd;
            bendEnd.kind = PlayerEvent::Kind::pitchBend;
            bendEnd.pitch = 0;
            bendEnd.value = 8192;
            bendEnd.startBeats = juce::jmin(context.regionLengthBeats - 0.005,
                                            playedBeat + juce::jmin(noteLen * 0.45, players::msToBeats(55.0, bpm)));
            bendEnd.lengthBeats = 0.0;
            bendEnd.velocity = 0;
            bendEnd.channel = spec.channel;
            bendEnd.articulation = "slide";
            outEvents.push_back(std::move(bendEnd));
        }

        const double rollPerVoice = (spec.chordRollMs > 0.0 && pitches.size() >= 3)
                                        ? players::msToBeats(spec.chordRollMs, bpm)
                                        : 0.0;

        for (std::size_t idx = 0; idx < pitches.size(); ++idx) {
            const double start = playedBeat + static_cast<double>(idx) * rollPerVoice;
            if (start >= context.regionLengthBeats - 0.01)
                break;

            PlayerEvent ev;
            ev.kind = PlayerEvent::Kind::note;
            ev.pitch = pitches[idx];
            ev.startBeats = start;
            ev.lengthBeats = noteLen;
            ev.velocity = vel;
            ev.channel = spec.channel;
            ev.articulation = isKickLocked ? "kickLock"
                            : (emitSlide ? "slide"
                            : (isGhost ? "ghost"
                            : (isApproach ? "approach" : "root")));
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
    const double kickLockWeight = (request.lockMode == "off")
                                      ? 0.0
                                      : juce::jlimit(0.0, 1.0, card.v2.kickLockWeight * request.followStrength);
    const std::uint32_t streamSeed = players::stream(request.seed, players::tag("exempla.bass"));
    const auto phaseWarp = PhaseWarp::fromExemplaV2(card.v2);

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
        const auto* pat = chooseBarPattern(card, context, absBar, barStart, barLength,
                                           request.fills, request.complexity, streamSeed);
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

        const auto barKicks = extractBarKickBeats(context, bar, barStart, barLength);

        LaneRenderSpec spec;
        spec.pat = pat;
        spec.track = bassTrack;
        spec.velTrack = findVelTrackFor(*pat, bassTrack->piece);
        spec.barKicks = &barKicks;
        spec.phaseWarp = &phaseWarp;
        spec.bar = bar;
        spec.absBar = absBar;
        spec.barStart = barStart;
        spec.barLength = barLength;
        spec.lowNote = lowNote;
        spec.highNote = highNote;
        spec.centrePitch = centrePitch;
        spec.channel = request.channel;
        spec.useBassAnchor = true;
        spec.isBass = true;
        spec.barInFill = isBarInFill(context, barStart, barLength);
        spec.complexity = request.complexity;
        spec.intensity = request.intensity;
        spec.humanize = request.humanize;
        spec.sustainScale = sustainScale;
        spec.ghostChance = request.ghostsAndMutes;
        spec.kickLockWeight = kickLockWeight;
        spec.slidesProb = request.slides;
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
    const int rhLow = 55;
    const int rhCentre = juce::jlimit(58, rhTop - 4, request.rightPosition);

    // Clear the bass register when a Bass Player is active in the band (zero low-mid mud below C2 = MIDI 48).
    int lhLow = card.registerLow > 0 ? juce::jlimit(28, 45, card.registerLow) : 33;
    int lhHigh = 53;
    if (context.bandHasBass) {
        lhLow = 48;
        lhHigh = 59;
    }
    const int lhCentre = juce::jlimit(lhLow, lhHigh, request.leftPosition);
    const std::uint32_t streamSeed = players::stream(request.seed, players::tag("exempla.keys"));

    const bool skipPedalStyle = card.style.containsIgnoreCase("clav")
                                || card.style.containsIgnoreCase("stabs")
                                || card.style.containsIgnoreCase("skank");
    const bool emitPedal = (request.sustainPedal > 0) || (request.sustainPedal < 0 && ! skipPedalStyle);
    const double chordRollMs = (request.strum != 0.0)
                                   ? std::abs(request.strum) * 14.0
                                   : (4.0 + 6.0 * request.humanize);
    const auto phaseWarp = PhaseWarp::fromExemplaV2(card.v2);

    std::vector<PlayerEvent> events;
    events.reserve(static_cast<std::size_t>(numBars) * 28);

    std::vector<PhraseSolvedChord> phraseVoicings;
    int activePhraseIdx = -1;

    for (int bar = 0; bar < numBars; ++bar) {
        const double barStart = static_cast<double>(bar) * barLength;
        if (barStart >= context.regionLengthBeats - 0.01)
            break;

        const int phraseIdx = bar / 4;
        if (phraseIdx != activePhraseIdx) {
            activePhraseIdx = phraseIdx;
            const double wStart = static_cast<double>(phraseIdx * 4) * barLength;
            const double wEnd = juce::jmin(context.regionLengthBeats, static_cast<double>((phraseIdx + 1) * 4) * barLength);
            phraseVoicings = solvePhraseVoicings(context, wStart, wEnd, rhLow, rhTop,
                                                 rhCentre, card.v2.parallelPenalty);
        }

        const int absBar = context.regionStartBar + bar;
        const auto* pat = chooseBarPattern(card, context, absBar, barStart, barLength,
                                           request.fills, request.complexity, streamSeed);
        if (pat == nullptr)
            continue;

        const bool inFill = isBarInFill(context, barStart, barLength);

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
            spec.phraseVoicings = isRH ? &phraseVoicings : nullptr;
            spec.phaseWarp = &phaseWarp;
            spec.bar = bar;
            spec.absBar = absBar;
            spec.barStart = barStart;
            spec.barLength = barLength;
            spec.lowNote = isLH ? lhLow : rhLow;
            spec.highNote = isLH ? lhHigh : rhTop;
            spec.centrePitch = isLH ? lhCentre : rhCentre;
            spec.channel = request.channel;
            spec.useBassAnchor = isLH;
            spec.useViterbiChord = isRH;
            spec.barInFill = inFill;
            spec.complexity = request.complexity;
            spec.intensity = request.intensity;
            spec.humanize = request.humanize;
            spec.sustainScale = 0.88;
            spec.ghostChance = 0.25;
            spec.snareDuckWeight = card.v2.snareDuckWeight;
            spec.chordRollMs = isRH ? chordRollMs : 0.0;
            spec.streamSeed = streamSeed + (isLH ? 11u : 29u);
            spec.residualPiece = "keys";
            renderLaneBar(events, context, spec);
        }
    }

    if (emitPedal)
        emitKeysSustainPedal(events, context, request.channel);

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
    const auto phaseWarp = PhaseWarp::fromExemplaV2(card.v2);

    std::vector<PlayerEvent> events;
    events.reserve(static_cast<std::size_t>(numBars) * 24);

    std::vector<PhraseSolvedChord> phraseVoicings;
    int activePhraseIdx = -1;

    for (int bar = 0; bar < numBars; ++bar) {
        const double barStart = static_cast<double>(bar) * barLength;
        if (barStart >= context.regionLengthBeats - 0.01)
            break;

        const int phraseIdx = bar / 4;
        if (phraseIdx != activePhraseIdx) {
            activePhraseIdx = phraseIdx;
            const double wStart = static_cast<double>(phraseIdx * 4) * barLength;
            const double wEnd = juce::jmin(context.regionLengthBeats, static_cast<double>((phraseIdx + 1) * 4) * barLength);
            phraseVoicings = solvePhraseVoicings(context, wStart, wEnd, lowNote, highNote,
                                                 centrePitch, card.v2.parallelPenalty);
        }

        const int absBar = context.regionStartBar + bar;
        const auto* pat = chooseBarPattern(card, context, absBar, barStart, barLength,
                                           0.5, request.complexity, streamSeed);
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
        spec.phraseVoicings = &phraseVoicings;
        spec.phaseWarp = &phaseWarp;
        spec.bar = bar;
        spec.absBar = absBar;
        spec.barStart = barStart;
        spec.barLength = barLength;
        spec.lowNote = lowNote;
        spec.highNote = highNote;
        spec.centrePitch = centrePitch;
        spec.channel = request.channel;
        spec.useBassAnchor = false;
        spec.useViterbiChord = true;
        spec.barInFill = isBarInFill(context, barStart, barLength);
        spec.complexity = request.complexity;
        spec.intensity = request.intensity;
        spec.humanize = request.humanize;
        spec.sustainScale = sustainScale;
        spec.ghostChance = 0.35;
        spec.snareDuckWeight = card.v2.snareDuckWeight;
        spec.streamSeed = streamSeed;
        spec.residualPiece = "keys";
        renderLaneBar(events, context, spec);

        if (request.synthLfo)
            emitSynthExpressionBar(events, context, barStart, barLength, bar,
                                   request.channel, request.lfoController);
    }

    cleanupAndSortEvents(events, context);
    return events;
}

} // namespace kantus
