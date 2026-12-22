#include "engine/HumHarmonizer.h"

#include "engine/AudioToMidiEngine.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace kantus {

namespace {

int mod12(int x) noexcept
{
    return ((x % 12) + 12) % 12;
}

struct Mode
{
    const char* name = "Major";
    /** How often a melody in this mode sings each step above the keynote. Major and minor follow
        published counts of folk songs (Temperley, Music and Probability); the rarer modes move the
        steps that set them apart. */
    std::array<double, 12> steps {};
    std::array<bool, 12> inScale {};
    /** How common the mode is before a note is heard. 0 is never guessed on its own. */
    double prior = 0.0;
};

const std::array<Mode, 7>& modes()
{
    static const std::array<Mode, 7> all {{
        { "Major",
          { 0.184, 0.003, 0.155, 0.004, 0.191, 0.109, 0.006, 0.214, 0.003, 0.078, 0.006, 0.055 },
          { true, false, true, false, true, true, false, true, false, true, false, true }, 0.52 },
        { "Minor",
          { 0.192, 0.005, 0.149, 0.179, 0.003, 0.144, 0.004, 0.201, 0.042, 0.012, 0.060, 0.022 },
          { true, false, true, true, false, true, false, true, true, false, true, false }, 0.36 },
        { "Dorian",
          { 0.192, 0.004, 0.149, 0.175, 0.004, 0.130, 0.005, 0.195, 0.005, 0.075, 0.070, 0.006 },
          { true, false, true, true, false, true, false, true, false, true, true, false }, 0.035 },
        { "Phrygian",
          { 0.210, 0.120, 0.004, 0.160, 0.004, 0.130, 0.004, 0.170, 0.080, 0.004, 0.090, 0.004 },
          { true, true, false, true, false, true, false, true, true, false, true, false }, 0.01 },
        { "Mixolydian",
          { 0.190, 0.003, 0.140, 0.005, 0.190, 0.110, 0.005, 0.205, 0.004, 0.080, 0.070, 0.006 },
          { true, false, true, false, true, true, false, true, false, true, true, false }, 0.03 },
        // Minor with a raised seventh: chosen from Minor by which seventh is sung.
        { "Harmonic Minor", {},
          { true, false, true, true, false, true, false, true, true, false, false, true }, 0.0 },
        // Hijaz (Hicaz / Phrygian Dominant: {0, 1, 4, 5, 7, 8, 10})
        { "Hijaz",
          { 0.210, 0.130, 0.004, 0.006, 0.170, 0.130, 0.004, 0.170, 0.080, 0.004, 0.080, 0.006 },
          { true, true, false, false, true, true, false, true, true, false, true, false }, 0.045 },
    }};
    return all;
}

constexpr int kMinorIndex = 1;
constexpr int kHarmonicMinorIndex = 5;

/** How often a tune starts and ends on each step above the keynote. */
constexpr std::array<double, 12> kFirstNote { 0.33, 0.005, 0.05, 0.13, 0.13, 0.04, 0.005, 0.36, 0.02, 0.03, 0.02, 0.02 };
constexpr std::array<double, 12> kLastNote { 0.62, 0.005, 0.08, 0.07, 0.07, 0.02, 0.003, 0.14, 0.01, 0.015, 0.02, 0.01 };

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
KeyEstimate HumHarmonizer::detectKey(const std::vector<TranscribedNote>& notes)
{
    // Which key makes these notes most likely? Bars and beats stay out of it, because a hum's
    // beats are the least certain thing about it.
    KeyEstimate est;
    std::array<double, 12> sung {};
    double total = 0.0;
    int count = 0, firstPitch = 0, lastPitch = 0;

    for (const auto& n : notes) {
        if (n.pitch <= 0)
            continue;
        const double weight = std::pow(std::clamp(n.lengthBeats, 0.15, 3.0), 0.7) * std::clamp(n.confidence, 0.3, 1.0);
        sung[static_cast<std::size_t>(mod12(n.pitch))] += weight;
        total += weight;
        lastPitch = n.pitch;
        if (count++ == 0)
            firstPitch = n.pitch;
    }

    if (total <= 1.0e-6)
        return est;

    constexpr double kRarest = 0.005; // a wrong note costs something, never everything
    const double evidence = std::min(24, count);
    std::vector<double> scores;
    double best = -1.0e9;
    int bestRoot = 0, bestMode = 0;

    for (int root = 0; root < 12; ++root) {
        for (int m = 0; m < static_cast<int>(modes().size()); ++m) {
            const auto& mode = modes()[static_cast<std::size_t>(m)];
            if (mode.prior <= 0.0)
                continue;

            double sum = 0.0, fit = 0.0;
            for (const double step : mode.steps)
                sum += std::max(kRarest, step);
            for (int step = 0; step < 12; ++step)
                fit += sung[static_cast<std::size_t>(mod12(root + step))] / total
                       * std::log(std::max(kRarest, mode.steps[static_cast<std::size_t>(step)]) / sum);

            const double score = evidence * fit + std::log(mode.prior)
                                 + 0.5 * std::log(kFirstNote[static_cast<std::size_t>(mod12(firstPitch - root))])
                                 + 0.7 * std::log(kLastNote[static_cast<std::size_t>(mod12(lastPitch - root))]);
            scores.push_back(score);
            if (score > best) {
                best = score;
                bestRoot = root;
                bestMode = m;
            }
        }
    }

    const double leadingNote = sung[static_cast<std::size_t>(mod12(bestRoot + 11))];
    if (bestMode == kMinorIndex && leadingNote > 0.02 * total
        && leadingNote > sung[static_cast<std::size_t>(mod12(bestRoot + 10))])
        bestMode = kHarmonicMinorIndex;

    double all = 0.0;
    for (const double score : scores)
        all += std::exp(score - best);

    est.tonicPc = bestRoot;
    est.modeName = modes()[static_cast<std::size_t>(bestMode)].name;
    // People say "A minor" whichever seventh the tune uses.
    est.displayName = chordPitchClassName(bestRoot) + " "
                      + (bestMode == kHarmonicMinorIndex ? juce::String("Minor") : est.modeName);
    est.confidence = std::clamp(1.0 / all, 0.05, 0.99);
    return est;
}

std::vector<DetectedChord> HumHarmonizer::harmonize(const std::vector<TranscribedNote>& notes,
                                                    double totalBeats,
                                                    const HarmonizerOptions& options,
                                                    KeyEstimate* outKey)
{
    const double bpb = std::max(1.0, options.beatsPerBar);
    const KeyEstimate key = detectKey(notes);
    if (outKey != nullptr)
        *outKey = key;

    const double spanBeats = std::max(totalBeats, notes.empty()
                                                      ? bpb
                                                      : (notes.back().startBeat + notes.back().lengthBeats));
    if (spanBeats <= 0.25)
        return {};

    const double segLen = std::max(1.0, bpb / std::clamp(options.chordsPerBar, 0.5, 2.0));
    // The first chord also covers what is sung before the first bar line.
    const double lead = std::fmod(std::max(0.0, options.firstBarBeat), segLen);
    const int numSegs = std::max(1, static_cast<int>(std::ceil((spanBeats - lead) / segLen - 1.0e-4)));
    const auto segStart = [&](int seg) { return seg == 0 ? 0.0 : lead + static_cast<double>(seg) * segLen; };
    const auto segEnd = [&](int seg) { return std::min(spanBeats, lead + static_cast<double>(seg + 1) * segLen); };

    const auto qualities = harmonizerQualities();
    std::vector<ChordCandidateState> states;
    states.reserve(12 * qualities.size());
    for (int root = 0; root < 12; ++root)
        for (ChordQuality q : qualities)
            states.push_back({ root, q });
    const int S = static_cast<int>(states.size());

    const auto& profiles = modes();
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
        const double sStart = segStart(seg);
        const double sEnd = segEnd(seg);
        auto& h = segHist[static_cast<std::size_t>(seg)];
        h.fill(0.0);

        for (const auto& n : notes) {
            const double nStart = n.startBeat;
            const double nEnd = n.startBeat + std::max(0.05, n.lengthBeats);
            const double overlap = std::min(nEnd, sEnd) - std::max(nStart, sStart);
            if (overlap <= 1.0e-4 || n.pitch <= 0)
                continue;
            const double beatInBar = std::fmod(nStart - options.firstBarBeat + 64.0 * bpb, bpb);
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
        dc.startBeat = segStart(seg);
        dc.endBeat = segEnd(seg);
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
