#include "engine/HumHarmonizer.h"

#include "engine/AudioToMidiEngine.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace kantus {

namespace {

int mod12(int x) noexcept
{
    return ((x % 12) + 12) % 12;
}

struct ModeProfile
{
    const char* name = "Major";
    std::array<double, 12> weights {};
    std::array<bool, 12> inScale {};
};

const std::array<ModeProfile, 7>& modeProfiles()
{
    static const std::array<ModeProfile, 7> profiles {{
        // Major (Ionian)
        { "Major",
          { 6.35, 0.4, 3.48, 0.4, 4.38, 4.09, 0.4, 5.19, 0.4, 3.66, 0.4, 2.88 },
          { true, false, true, false, true, true, false, true, false, true, false, true } },
        // Natural Minor (Aeolian)
        { "Minor",
          { 6.33, 0.4, 3.52, 5.38, 0.4, 3.53, 0.4, 4.75, 3.98, 0.4, 3.34, 0.4 },
          { true, false, true, true, false, true, false, true, true, false, true, false } },
        // Dorian
        { "Dorian",
          { 5.80, 0.4, 3.40, 4.80, 0.4, 3.60, 0.4, 4.85, 0.4, 3.90, 3.10, 0.4 },
          { true, false, true, true, false, true, false, true, false, true, true, false } },
        // Phrygian
        { "Phrygian",
          { 5.80, 4.40, 0.4, 4.60, 0.4, 3.70, 0.4, 4.80, 3.90, 0.4, 3.10, 0.4 },
          { true, true, false, true, false, true, false, true, true, false, true, false } },
        // Mixolydian
        { "Mixolydian",
          { 5.90, 0.4, 3.40, 0.4, 4.50, 3.60, 0.4, 4.90, 0.4, 3.40, 3.80, 0.4 },
          { true, false, true, false, true, true, false, true, false, true, true, false } },
        // Harmonic Minor
        { "Harmonic Minor",
          { 6.10, 0.4, 3.30, 5.10, 0.4, 3.60, 0.4, 4.90, 3.90, 0.4, 0.4, 3.80 },
          { true, false, true, true, false, true, false, true, true, false, false, true } },
        // Hijaz (Hicaz / Phrygian Dominant: {0, 1, 4, 5, 7, 8, 10})
        { "Hijaz",
          { 6.20, 4.55, 0.3, 0.4, 4.85, 3.85, 0.3, 5.05, 3.95, 0.3, 3.35, 0.3 },
          { true, true, false, false, true, true, false, true, true, false, true, false } },
    }};
    return profiles;
}

double beatWeightAt(double beatInBar, double beatsPerBar) noexcept
{
    if (beatInBar < 0.25)
        return 2.0; // downbeat
    const double mid = 0.5 * std::max(1.0, beatsPerBar);
    if (std::abs(beatInBar - mid) < 0.25)
        return 1.45;
    if (std::abs(beatInBar - std::round(beatInBar)) < 0.15)
        return 1.15;
    return 0.75;
}

std::vector<ChordQuality> harmonizerQualities()
{
    return {
        ChordQuality::major,
        ChordQuality::minor,
        ChordQuality::dominantSeventh,
        ChordQuality::majorSeventh,
        ChordQuality::minorSeventh,
        ChordQuality::diminished,
        ChordQuality::suspendedFourth
    };
}

struct ChordCandidateState
{
    int rootPc = 0;
    ChordQuality quality = ChordQuality::major;
};

} // namespace

//==============================================================================
KeyEstimate HumHarmonizer::detectKey(const std::vector<TranscribedNote>& notes,
                                     double beatsPerBar)
{
    KeyEstimate est;
    if (notes.empty())
        return est;

    const double bpb = std::max(1.0, beatsPerBar);
    std::array<double, 12> hist {};
    double totalWeight = 0.0;

    for (std::size_t idx = 0; idx < notes.size(); ++idx) {
        const auto& n = notes[idx];
        if (n.pitch <= 0)
            continue;
        const int pc = mod12(n.pitch);
        const double beatPos = std::fmod(std::max(0.0, n.startBeat), bpb);
        const double dur = std::max(0.15, n.lengthBeats);
        double w = dur * beatWeightAt(beatPos, bpb) * std::clamp(n.confidence, 0.3, 1.0);
        if (idx == 0)
            w *= 1.35;
        if (idx + 1 == notes.size())
            w *= 1.65;
        hist[static_cast<std::size_t>(pc)] += w;
        totalWeight += w;
    }

    if (totalWeight <= 1.0e-6)
        return est;

    for (double& x : hist)
        x /= totalWeight;

    const auto& profiles = modeProfiles();
    double bestScore = -1.0e9;
    double secondBest = -1.0e9;
    int bestRoot = 0;
    int bestModeIdx = 0;

    for (int root = 0; root < 12; ++root) {
        for (int mIdx = 0; mIdx < static_cast<int>(profiles.size()); ++mIdx) {
            const auto& prof = profiles[static_cast<std::size_t>(mIdx)];
            double dot = 0.0;
            double pNorm = 0.0;
            double outOfScale = 0.0;
            for (int interval = 0; interval < 12; ++interval) {
                const double obs = hist[static_cast<std::size_t>(mod12(root + interval))];
                const double w = prof.weights[static_cast<std::size_t>(interval)];
                dot += obs * w;
                pNorm += w * w;
                if (! prof.inScale[static_cast<std::size_t>(interval)])
                    outOfScale += obs;
            }
            const double norm = std::sqrt(std::max(1.0e-9, pNorm));
            double score = (dot / norm) - 0.55 * outOfScale;

            // Bonus when the final cadence rests on this root.
            if (mod12(notes.back().pitch) == root)
                score += 0.14;
            if (mod12(notes.front().pitch) == root)
                score += 0.06;

            // Break near-ties smoothly in favor of core diatonic Major/Minor over rarer modes.
            if (mIdx >= 2)
                score -= 0.025;

            if (score > bestScore) {
                secondBest = bestScore;
                bestScore = score;
                bestRoot = root;
                bestModeIdx = mIdx;
            } else if (score > secondBest) {
                secondBest = score;
            }
        }
    }

    est.tonicPc = bestRoot;
    est.modeName = profiles[static_cast<std::size_t>(bestModeIdx)].name;
    est.displayName = chordPitchClassName(bestRoot) + " " + est.modeName;
    const double margin = std::max(0.0, bestScore - std::max(0.0, secondBest));
    est.confidence = std::clamp(0.45 + 3.0 * margin, 0.35, 0.99);
    return est;
}

std::vector<DetectedChord> HumHarmonizer::harmonize(const std::vector<TranscribedNote>& notes,
                                                    double totalBeats,
                                                    const HarmonizerOptions& options,
                                                    KeyEstimate* outKey)
{
    const double bpb = std::max(1.0, options.beatsPerBar);
    const KeyEstimate key = detectKey(notes, bpb);
    if (outKey != nullptr)
        *outKey = key;

    const double spanBeats = std::max(totalBeats, notes.empty()
                                                      ? bpb
                                                      : (notes.back().startBeat + notes.back().lengthBeats));
    if (spanBeats <= 0.25)
        return {};

    const double segLen = std::max(1.0, bpb / std::clamp(options.chordsPerBar, 0.5, 2.0));
    const int numSegs = std::max(1, static_cast<int>(std::ceil(spanBeats / segLen - 1.0e-4)));

    const auto qualities = harmonizerQualities();
    std::vector<ChordCandidateState> states;
    states.reserve(12 * qualities.size());
    for (int root = 0; root < 12; ++root)
        for (ChordQuality q : qualities)
            states.push_back({ root, q });
    const int S = static_cast<int>(states.size());

    const auto& profiles = modeProfiles();
    int modeIdx = 0;
    for (int i = 0; i < static_cast<int>(profiles.size()); ++i) {
        if (key.modeName == profiles[static_cast<std::size_t>(i)].name) {
            modeIdx = i;
            break;
        }
    }
    const auto& keyInScale = profiles[static_cast<std::size_t>(modeIdx)].inScale;

    const juce::String gLower = options.genre.toLowerCase();
    const bool jazzSoul = gLower.contains("jazz") || gLower.contains("soul")
                          || gLower.contains("rnb") || gLower.contains("lofi");
    const bool folkWorld = gLower.contains("balkan") || gLower.contains("turk")
                           || gLower.contains("mena") || gLower.contains("folk")
                           || gLower.contains("rock");

    auto isSeventh = [](ChordQuality q) noexcept {
        return q == ChordQuality::dominantSeventh
               || q == ChordQuality::majorSeventh
               || q == ChordQuality::minorSeventh;
    };

    // Precompute diatonic compatibility of every candidate chord against the detected key.
    std::vector<double> keyPrior(static_cast<std::size_t>(S), 0.0);
    for (int s = 0; s < S; ++s) {
        const auto& st = states[static_cast<std::size_t>(s)];
        const auto& info = chordQualityInfo(st.quality);
        int chordTonesInKey = 0;
        for (int k = 0; k < info.intervalCount; ++k) {
            const int rel = mod12(st.rootPc + info.intervals[static_cast<std::size_t>(k)] - key.tonicPc);
            if (keyInScale[static_cast<std::size_t>(rel)])
                ++chordTonesInKey;
        }
        double prior = (chordTonesInKey == info.intervalCount)
                           ? 0.90
                           : (chordTonesInKey >= info.intervalCount - 1 ? 0.15 : -0.95);

        const int deg = mod12(st.rootPc - key.tonicPc);
        if (deg == 0)
            prior += 0.35; // Tonic gravity
        else if (deg == 7 || deg == 5)
            prior += 0.22; // Dominant / Subdominant gravity
        else if (modeIdx == 6 && (deg == 1 || deg == 10))
            prior += 0.25; // Hijaz bII / bVII characteristic chords

        if (jazzSoul)
            prior += isSeventh(st.quality) ? 0.28 : -0.08;
        else if (folkWorld)
            prior += isSeventh(st.quality) ? -0.18 : 0.12;
        else
            prior += (st.quality == ChordQuality::major || st.quality == ChordQuality::minor) ? 0.12 : 0.0;

        if (st.quality == ChordQuality::diminished)
            prior -= 0.25;
        keyPrior[static_cast<std::size_t>(s)] = prior;
    }

    // Build per-segment pitch-class evidence from melody notes.
    std::vector<std::array<double, 12>> segHist(static_cast<std::size_t>(numSegs));
    std::vector<double> segWeight(static_cast<std::size_t>(numSegs), 0.0);

    for (int seg = 0; seg < numSegs; ++seg) {
        const double sStart = static_cast<double>(seg) * segLen;
        const double sEnd = std::min(spanBeats, sStart + segLen);
        auto& h = segHist[static_cast<std::size_t>(seg)];
        h.fill(0.0);

        for (const auto& n : notes) {
            const double nStart = n.startBeat;
            const double nEnd = n.startBeat + std::max(0.05, n.lengthBeats);
            const double overlap = std::min(nEnd, sEnd) - std::max(nStart, sStart);
            if (overlap <= 1.0e-4 || n.pitch <= 0)
                continue;
            const double beatInBar = std::fmod(std::max(0.0, nStart), bpb);
            const double w = overlap * beatWeightAt(beatInBar, bpb);
            h[static_cast<std::size_t>(mod12(n.pitch))] += w;
            segWeight[static_cast<std::size_t>(seg)] += w;
        }
    }

    auto emissionScore = [&](int seg, int sIdx) -> double {
        const double totalW = segWeight[static_cast<std::size_t>(seg)];
        double score = keyPrior[static_cast<std::size_t>(sIdx)];
        if (totalW <= 1.0e-6)
            return score;

        const auto& st = states[static_cast<std::size_t>(sIdx)];
        const auto& info = chordQualityInfo(st.quality);
        const auto& h = segHist[static_cast<std::size_t>(seg)];

        for (int pc = 0; pc < 12; ++pc) {
            const double obs = h[static_cast<std::size_t>(pc)] / totalW;
            if (obs <= 1.0e-6)
                continue;

            const int rel = mod12(pc - st.rootPc);
            bool isMember = false;
            for (int k = 0; k < info.intervalCount; ++k) {
                if (mod12(info.intervals[static_cast<std::size_t>(k)]) == rel) {
                    isMember = true;
                    const double roleW = (k == 0) ? 1.35 : (k == 1 ? 1.15 : (k == 2 ? 0.95 : 0.75));
                    score += obs * roleW;
                    break;
                }
            }
            if (! isMember) {
                // Strong semitone clash (flat-2 above root or semitone above 3rd/5th) penalized heavily.
                bool clashes = false;
                for (int k = 0; k < info.intervalCount; ++k) {
                    if (mod12(rel - info.intervals[static_cast<std::size_t>(k)]) == 1) {
                        clashes = true;
                        break;
                    }
                }
                if (clashes)
                    score -= obs * 1.45;
                else if (keyInScale[static_cast<std::size_t>(mod12(pc - key.tonicPc))])
                    score += obs * 0.15;
                else
                    score -= obs * 0.55;
            }
        }

        return score;
    };

    const double changePenalty = std::lerp(0.62, 0.18, std::clamp(options.harmonicDensity, 0.0, 1.0));
    auto transitionScore = [&](int prevIdx, int nextIdx) -> double {
        const auto& a = states[static_cast<std::size_t>(prevIdx)];
        const auto& b = states[static_cast<std::size_t>(nextIdx)];
        if (a.rootPc == b.rootPc && a.quality == b.quality)
            return 0.12;
        if (a.rootPc == b.rootPc)
            return -0.20 * changePenalty;

        const int motion = mod12(b.rootPc - a.rootPc);
        double functional = 0.0;
        if (motion == 5)
            functional = 0.45; // descending fifth / circle progression (V->I, ii->V, vi->ii)
        else if (motion == 7)
            functional = 0.30; // ascending fifth (I->V, IV->I)
        else if (motion == 2 || motion == 10)
            functional = 0.25; // step resolution (IV->V, bVII->I)
        else if (motion == 11 && modeIdx == 6)
            functional = 0.40; // Hijaz bII -> I resolution
        else if (motion == 9 || motion == 4 || motion == 8)
            functional = 0.18; // mediant / relative motion

        return functional - changePenalty;
    };

    // Standard Viterbi DP across numSegs x S.
    std::vector<double> dpPrev(static_cast<std::size_t>(S), -1.0e9);
    std::vector<double> dpCurr(static_cast<std::size_t>(S), -1.0e9);
    std::vector<int> back(static_cast<std::size_t>(numSegs * S), -1);

    for (int s = 0; s < S; ++s) {
        double initBonus = (states[static_cast<std::size_t>(s)].rootPc == key.tonicPc) ? 0.45 : 0.0;
        dpPrev[static_cast<std::size_t>(s)] = emissionScore(0, s) + initBonus;
    }

    for (int seg = 1; seg < numSegs; ++seg) {
        std::fill(dpCurr.begin(), dpCurr.end(), -1.0e9);
        for (int next = 0; next < S; ++next) {
            const double em = emissionScore(seg, next);
            const double endBonus = (seg == numSegs - 1
                                     && states[static_cast<std::size_t>(next)].rootPc == key.tonicPc)
                                        ? 0.45
                                        : 0.0;
            double bestVal = -1.0e9;
            int bestPrev = 0;
            for (int prev = 0; prev < S; ++prev) {
                const double v = dpPrev[static_cast<std::size_t>(prev)] + transitionScore(prev, next);
                if (v > bestVal) {
                    bestVal = v;
                    bestPrev = prev;
                }
            }
            dpCurr[static_cast<std::size_t>(next)] = bestVal + em + endBonus;
            back[static_cast<std::size_t>(seg * S + next)] = bestPrev;
        }
        dpPrev.swap(dpCurr);
    }

    std::vector<int> path(static_cast<std::size_t>(numSegs), 0);
    int bestLast = 0;
    double bestTotal = dpPrev[0];
    for (int s = 1; s < S; ++s) {
        if (dpPrev[static_cast<std::size_t>(s)] > bestTotal) {
            bestTotal = dpPrev[static_cast<std::size_t>(s)];
            bestLast = s;
        }
    }
    path[static_cast<std::size_t>(numSegs - 1)] = bestLast;
    for (int seg = numSegs - 1; seg > 0; --seg)
        path[static_cast<std::size_t>(seg - 1)] = back[static_cast<std::size_t>(seg * S + path[static_cast<std::size_t>(seg)])];

    std::vector<DetectedChord> raw;
    raw.reserve(static_cast<std::size_t>(numSegs));
    for (int seg = 0; seg < numSegs; ++seg) {
        const auto& st = states[static_cast<std::size_t>(path[static_cast<std::size_t>(seg)])];
        DetectedChord dc;
        dc.startBeat = static_cast<double>(seg) * segLen;
        dc.endBeat = std::min(spanBeats, dc.startBeat + segLen);
        dc.rootPc = st.rootPc;
        dc.bassPc = st.rootPc;
        dc.quality = st.quality;
        dc.confidence = static_cast<float>(std::clamp(key.confidence, 0.45, 0.95));
        dc.name = chordDisplayName(st.rootPc, st.quality);
        raw.push_back(std::move(dc));
    }

    return mergeAdjacentChords(std::move(raw));
}

} // namespace kantus
