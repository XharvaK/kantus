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
/** How far a quarter note counts against what songs usually do. */
constexpr double kEvidence = 0.7;
/** How far the chords of a key count for the key itself. */
constexpr double kChordsSay = 0.9;

/** How often a tune starts and ends on each step above the keynote. */
constexpr std::array<double, 12> kFirstNote { 0.33, 0.005, 0.05, 0.13, 0.13, 0.04, 0.005, 0.36, 0.02, 0.03, 0.02, 0.02 };
constexpr std::array<double, 12> kLastNote { 0.62, 0.005, 0.08, 0.07, 0.07, 0.02, 0.003, 0.14, 0.01, 0.015, 0.02, 0.01 };

/** The major key with the same notes, or nearly: it says how notes and chords are written. */
int majorKeynoteOf(int root, int mode) noexcept
{
    static constexpr std::array<int, 7> toMajor { 0, 3, 10, 8, 5, 3, 8 };
    return mod12(root + toMajor[static_cast<std::size_t>(mode)]);
}

/** How much a note says about the chord, by where in the bar it starts. A quarter note on an
    ordinary beat counts as 1. */
double beatWeightAt(double beatInBar, double beatsPerBar) noexcept
{
    if (beatInBar < 0.25 || beatInBar > beatsPerBar - 0.13) // sung a touch early, it is still the downbeat
        return 1.6;
    if (std::abs(beatInBar - 0.5 * std::max(1.0, beatsPerBar)) < 0.25)
        return 1.2;
    if (std::abs(beatInBar - std::round(beatInBar)) < 0.2)
        return 0.9;
    return 0.6;
}

/** A chord as a step above the keynote. */
struct Step
{
    int degree = 0;
    bool minor = false;
    double share = 0.0; ///< of the bars in songs of this mode
};

/** Which chords the songs of a mode use, and how often. Major and minor lean on counts of rock and
    folk songs (de Clercq and Temperley, A corpus analysis of rock harmony); the rarer modes put
    the chords that make them what they are in front. */
std::vector<Step> stepsOf(const juce::String& mode)
{
    constexpr bool minor = true, major = false;
    if (mode == "Minor" || mode == "Harmonic Minor")
        return { { 0, minor, 0.38 }, { 7, major, 0.15 }, { 5, minor, 0.13 }, { 10, major, 0.12 }, { 8, major, 0.09 },
                 { 3, major, 0.08 }, { 7, minor, 0.03 }, { 5, major, 0.01 } };
    if (mode == "Dorian")
        return { { 0, minor, 0.42 }, { 10, major, 0.20 }, { 5, major, 0.14 }, { 3, major, 0.09 }, { 7, minor, 0.07 },
                 { 5, minor, 0.03 }, { 7, major, 0.03 }, { 2, minor, 0.02 } };
    if (mode == "Phrygian")
        return { { 0, minor, 0.42 }, { 1, major, 0.20 }, { 10, minor, 0.14 }, { 3, major, 0.09 }, { 5, minor, 0.08 },
                 { 8, major, 0.07 } };
    if (mode == "Mixolydian")
        return { { 0, major, 0.42 }, { 10, major, 0.20 }, { 5, major, 0.18 }, { 7, minor, 0.07 }, { 7, major, 0.05 },
                 { 2, minor, 0.04 }, { 9, minor, 0.04 } };
    if (mode == "Hijaz")
        return { { 0, major, 0.44 }, { 1, major, 0.20 }, { 5, minor, 0.16 }, { 10, minor, 0.13 }, { 8, major, 0.03 } };
    return { { 0, major, 0.38 }, { 7, major, 0.22 }, { 5, major, 0.20 }, { 9, minor, 0.08 }, { 2, minor, 0.06 },
             { 4, minor, 0.02 }, { 10, major, 0.012 }, { 2, major, 0.012 }, { 4, major, 0.005 }, { 5, minor, 0.005 } };
}

/** How gladly one chord goes to another, next to how common that one is anyway. */
double pullOf(const Step& from, const Step& to)
{
    const bool dominant = from.degree == 7 && ! from.minor;
    if (dominant)
        return to.degree == 0 ? 3.0 : to.degree == 9 || to.degree == 8 ? 1.2 : 0.45;
    if (mod12(to.degree - from.degree) == 5) // down a fifth: ii to V, vi to ii, I to IV
        return from.degree == 0 ? 1.1 : 1.8;
    if (from.degree == 5 && to.degree == 7)
        return 1.4;
    if (to.degree == 0)
        return 1.3;
    return 1.0;
}

struct KeyScore
{
    int root = 0, mode = 0;
    double score = 0.0; ///< log likelihood
};

/** How likely each key makes these notes. Bars and beats stay out of it, because a hum's beats are
    the least certain thing about it. */
std::vector<KeyScore> scoreKeys(const std::vector<TranscribedNote>& notes)
{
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

    std::vector<KeyScore> keys;
    if (total <= 1.0e-6)
        return keys;

    constexpr double kRarest = 0.005; // a wrong note costs something, never everything
    const double evidence = std::min(24, count);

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

            keys.push_back({ root, m,
                             evidence * fit + std::log(mode.prior)
                                 + 0.5 * std::log(kFirstNote[static_cast<std::size_t>(mod12(firstPitch - root))])
                                 + 0.7 * std::log(kLastNote[static_cast<std::size_t>(mod12(lastPitch - root))]) });
        }
    }

    // Minor with a raised seventh, when that is the seventh sung.
    for (auto& key : keys) {
        const double leadingNote = sung[static_cast<std::size_t>(mod12(key.root + 11))];
        if (key.mode == kMinorIndex && leadingNote > 0.02 * total
            && leadingNote > sung[static_cast<std::size_t>(mod12(key.root + 10))])
            key.mode = kHarmonicMinorIndex;
    }

    std::stable_sort(keys.begin(), keys.end(), [](const KeyScore& x, const KeyScore& y) { return x.score > y.score; });
    return keys;
}

/** The first of the keys, named, and how sure it is next to the others. */
KeyEstimate estimateOf(const std::vector<KeyScore>& keys)
{
    KeyEstimate est;
    if (keys.empty())
        return est;

    double all = 0.0;
    for (const auto& key : keys)
        all += std::exp(key.score - keys.front().score);

    const auto& best = keys.front();
    est.tonicPc = best.root;
    est.modeName = modes()[static_cast<std::size_t>(best.mode)].name;
    // People say "A minor" whichever seventh the tune uses.
    est.displayName = pitchNameInKey(best.root, majorKeynoteOf(best.root, best.mode)) + " "
                      + (best.mode == kHarmonicMinorIndex ? juce::String("Minor") : est.modeName);
    est.confidence = std::clamp(1.0 / all, 0.05, 0.99);
    return est;
}

/** The bars, or whatever the chords change on. */
struct Stretches
{
    double lead = 0.0, length = 4.0, end = 0.0;
    int count = 1;

    double startOf(int i) const noexcept { return i == 0 ? 0.0 : lead + i * length; }
    double endOf(int i) const noexcept { return std::min(end, lead + (i + 1) * length); }
};

/** The best way through a key's chords for what is sung. */
struct Way
{
    std::vector<Step> steps; ///< one for each stretch
    std::vector<ChordQuality> qualities;
    double score = 0.0;
};

Way chordsIn(const KeyScore& key, const std::vector<TranscribedNote>& notes, const Stretches& where, const HarmonizerOptions& options)
{
    const auto steps = stepsOf(modes()[static_cast<std::size_t>(key.mode)].name);
    const int S = static_cast<int>(steps.size());
    const auto& inScale = modes()[static_cast<std::size_t>(key.mode)].inScale;
    const int numSegs = where.count;
    const double bpb = std::max(1.0, options.beatsPerBar);

    // What is sung in each stretch, as steps above the keynote.
    std::vector<std::array<double, 12>> sung(static_cast<std::size_t>(numSegs));

    for (int seg = 0; seg < numSegs; ++seg) {
        auto& heard = sung[static_cast<std::size_t>(seg)];
        heard.fill(0.0);

        for (const auto& n : notes) {
            const double overlap = std::min(n.startBeat + std::max(0.05, n.lengthBeats), where.endOf(seg)) - std::max(n.startBeat, where.startOf(seg));
            // The tail of a note that belongs to the stretch before says nothing.
            if (n.pitch <= 0 || overlap <= std::min(0.2, 0.5 * n.lengthBeats))
                continue;
            const double beatInBar = std::fmod(std::max(n.startBeat, where.startOf(seg)) - options.firstBarBeat + 64.0 * bpb, bpb);
            heard[static_cast<std::size_t>(mod12(n.pitch - key.root))]
                += std::pow(std::min(overlap, 4.0), 0.7) * beatWeightAt(beatInBar, bpb) * std::clamp(n.confidence, 0.4, 1.0);
        }
    }

    // How likely the chord makes what is sung over it.
    const auto fit = [&](int seg, int s) {
        const auto& step = steps[static_cast<std::size_t>(s)];
        double sum = 0.0;

        for (int note = 0; note < 12; ++note) {
            const double weight = sung[static_cast<std::size_t>(seg)][static_cast<std::size_t>(note)];
            if (weight <= 0.0)
                continue;
            const int above = mod12(note - step.degree);
            const bool dominant = step.degree == 7 && ! step.minor;
            const double chance = above == 0 || above == (step.minor ? 3 : 4) || above == 7 ? 0.25
                                  : above == 10 && dominant ? 0.12
                                  : ! inScale[static_cast<std::size_t>(note)] ? 0.03 // sung a little off, more often than meant
                                  : above == 2 || above == 9            ? 0.06 // the ninth and the sixth colour a chord
                                                                        : 0.035;
            sum += weight * std::log(chance);
        }

        return kEvidence * sum;
    };

    const double stay = std::lerp(0.5, 0.2, std::clamp(options.harmonicDensity, 0.0, 1.0));
    std::vector<double> goes(static_cast<std::size_t>(S * S));

    for (int from = 0; from < S; ++from) {
        const auto& one = steps[static_cast<std::size_t>(from)];
        double all = 0.0;
        for (int to = 0; to < S; ++to)
            if (to != from)
                all += steps[static_cast<std::size_t>(to)].share * pullOf(one, steps[static_cast<std::size_t>(to)]);
        for (int to = 0; to < S; ++to)
            goes[static_cast<std::size_t>(from * S + to)]
                = std::log(to == from ? stay : (1.0 - stay) * steps[static_cast<std::size_t>(to)].share * pullOf(one, steps[static_cast<std::size_t>(to)]) / all);
    }

    const auto emissionScore = [&](int seg, int s) {
        double score = fit(seg, s);
        const auto& step = steps[static_cast<std::size_t>(s)];
        // Songs start at home, and end there or on the way.
        if (seg == 0)
            score += std::log(step.degree == 0 ? 0.7 : 0.3 * step.share);
        if (seg == numSegs - 1)
            score += std::log(step.degree == 0 ? 0.7 : step.degree == 7 ? 0.2 : 0.1);
        return score;
    };
    const auto transitionScore = [&](int from, int to) { return goes[static_cast<std::size_t>(from * S + to)]; };

    // Standard Viterbi DP across numSegs x S.
    std::vector<double> dpPrev(static_cast<std::size_t>(S), -1.0e9);
    std::vector<double> dpCurr(static_cast<std::size_t>(S), -1.0e9);
    std::vector<int> back(static_cast<std::size_t>(numSegs * S), -1);

    for (int s = 0; s < S; ++s)
        dpPrev[static_cast<std::size_t>(s)] = emissionScore(0, s);

    for (int seg = 1; seg < numSegs; ++seg) {
        std::fill(dpCurr.begin(), dpCurr.end(), -1.0e9);
        for (int next = 0; next < S; ++next) {
            const double em = emissionScore(seg, next);
            double bestVal = -1.0e9;
            int bestPrev = 0;
            for (int prev = 0; prev < S; ++prev) {
                const double v = dpPrev[static_cast<std::size_t>(prev)] + transitionScore(prev, next);
                if (v > bestVal) {
                    bestVal = v;
                    bestPrev = prev;
                }
            }
            dpCurr[static_cast<std::size_t>(next)] = bestVal + em;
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

    const juce::String genre = options.genre.toLowerCase();
    const bool sevenths = genre.contains("jazz") || genre.contains("soul") || genre.contains("rnb") || genre.contains("lofi");
    const bool plain = genre.contains("balkan") || genre.contains("turk") || genre.contains("mena") || genre.contains("folk")
                       || genre.contains("rock");
    const auto qualityOf = [&](int seg, const Step& step) {
        const bool dominant = step.degree == 7 && ! step.minor;
        const auto& heard = sung[static_cast<std::size_t>(seg)];
        double all = 0.0;
        for (const double weight : heard)
            all += weight;
        // The seventh over the dominant belongs to it when somebody sings it.
        if (dominant && (sevenths || (! plain && heard[5] > 0.3 * all)))
            return ChordQuality::dominantSeventh;
        if (sevenths)
            return step.minor ? ChordQuality::minorSeventh
                              : inScale[static_cast<std::size_t>(mod12(step.degree + 11))] ? ChordQuality::majorSeventh
                                                                                          : ChordQuality::major;
        return step.minor ? ChordQuality::minor : ChordQuality::major;
    };

    Way way;
    way.score = bestTotal;

    for (int seg = 0; seg < numSegs; ++seg) {
        way.steps.push_back(steps[static_cast<std::size_t>(path[static_cast<std::size_t>(seg)])]);
        way.qualities.push_back(qualityOf(seg, way.steps.back()));
    }

    return way;
}

} // namespace

//==============================================================================
KeyEstimate HumHarmonizer::detectKey(const std::vector<TranscribedNote>& notes)
{
    return estimateOf(scoreKeys(notes));
}

std::vector<DetectedChord> HumHarmonizer::harmonize(const std::vector<TranscribedNote>& notes,
                                                    double totalBeats,
                                                    const HarmonizerOptions& options,
                                                    KeyEstimate* outKey)
{
    if (outKey != nullptr)
        *outKey = {};

    auto keys = scoreKeys(notes);
    const double bpb = std::max(1.0, options.beatsPerBar);
    const double end = std::max(totalBeats, notes.empty() ? bpb : notes.back().startBeat + notes.back().lengthBeats);
    if (end <= 0.25)
        return {};
    if (keys.empty())
        keys.push_back({});

    Stretches where;
    where.length = std::max(1.0, bpb / std::clamp(options.chordsPerBar, 0.5, 2.0));
    // The first chord also covers what is sung before the first bar line.
    where.lead = std::fmod(std::max(0.0, options.firstBarBeat), where.length);
    where.end = end;
    where.count = std::max(1, static_cast<int>(std::ceil((end - where.lead) / where.length - 1.0e-4)));

    // The likeliest keys, each with its best chords: a key whose chords make sense is likelier still.
    keys.resize(std::min<std::size_t>(keys.size(), 8));
    std::vector<Way> ways;
    for (auto& key : keys) {
        ways.push_back(chordsIn(key, notes, where, options));
        key.score += kChordsSay * ways.back().score;
    }

    const auto best = static_cast<std::size_t>(std::max_element(keys.begin(), keys.end(), [](const KeyScore& x, const KeyScore& y) { return x.score < y.score; })
                                               - keys.begin());
    const auto way = ways[best];
    std::swap(keys[0], keys[best]);
    const auto key = estimateOf(keys);
    if (outKey != nullptr)
        *outKey = key;

    std::vector<DetectedChord> chords;

    for (int i = 0; i < where.count; ++i) {
        DetectedChord chord;
        chord.startBeat = where.startOf(i);
        chord.endBeat = where.endOf(i);
        chord.rootPc = mod12(key.tonicPc + way.steps[static_cast<std::size_t>(i)].degree);
        chord.bassPc = chord.rootPc;
        chord.quality = way.qualities[static_cast<std::size_t>(i)];
        chord.confidence = static_cast<float>(std::clamp(key.confidence, 0.45, 0.95));
        chords.push_back(chord);
    }

    spellChords(chords, majorKeynoteOf(keys[0].root, keys[0].mode));
    return mergeAdjacentChords(std::move(chords));
}

} // namespace kantus
