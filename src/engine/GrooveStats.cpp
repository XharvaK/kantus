#include "engine/GrooveStats.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <set>
#include <utility>
#include <vector>

namespace kantus {

namespace {

constexpr int kTicksPerBeat = 480;
constexpr int kTicksPerSlot = 120;
constexpr int kGhostCeiling = 50;
constexpr double kBusyBandSplit = 1.0 / 3.0;

int slotOfTick (int tick) noexcept
{
    const int grid = static_cast<int> (std::lround (static_cast<double> (tick) / kTicksPerSlot));
    return ((grid % 16) + 16) % 16;
}

/** 2H-A11: a two bar phrase has 32 sixteenths, so coupling pairs the piece with the kick at
    its own phrase slot instead of folding bar two onto bar one. */
int couplingSlotOfTick (int tick) noexcept
{
    const int grid = static_cast<int> (std::lround (static_cast<double> (tick) / kTicksPerSlot));
    return ((grid % 32) + 32) % 32;
}

/** 2H-A11: the mean off eighth ratio of one phrase, so a swung take measures against its own
    triplet grid instead of the straight sixteenths. */
double phraseSwingRatio (const GrooveEvent* events, int count) noexcept
{
    double sum = 0.0;
    int n = 0;

    for (int e = 0; e < count; ++e)
    {
        const int frac = ((events[e].tick % kTicksPerBeat) + kTicksPerBeat) % kTicksPerBeat;

        if (frac >= 264 && frac < 374)
        {
            sum += static_cast<double> (frac) / kTicksPerBeat;
            ++n;
        }
    }

    return n > 0 ? sum / static_cast<double> (n) : 0.5;
}

double offsetMsOf (int tick, double bpm, bool swung = false) noexcept
{
    int grid = static_cast<int> (std::lround (static_cast<double> (tick) / kTicksPerSlot)) * kTicksPerSlot;

    if (swung)
    {
        const int swungGrid = static_cast<int> (std::lround (static_cast<double> (tick) / 160.0)) * 160;

        if (std::abs (tick - swungGrid) < std::abs (tick - grid))
            grid = swungGrid;
    }

    const double beats = static_cast<double> (tick - grid) / kTicksPerBeat;

    return beats * 60000.0 / juce::jmax (20.0, bpm);
}

/** Linear interpolation between the sorted samples at the quantile q in 0..1. */
double quantileOfSorted (const std::vector<double>& sorted, double q) noexcept
{
    if (sorted.empty())
        return 0.0;

    if (sorted.size() == 1)
        return sorted.front();

    const double position = juce::jlimit (0.0, 1.0, q) * static_cast<double> (sorted.size() - 1);
    const auto low = static_cast<std::size_t> (std::floor (position));
    const auto high = static_cast<std::size_t> (std::ceil (position));

    if (low == high)
        return sorted[low];

    const double fraction = position - static_cast<double> (low);
    return sorted[low] + (sorted[high] - sorted[low]) * fraction;
}

double medianOf (std::vector<double> values)
{
    std::sort (values.begin(), values.end());
    return quantileOfSorted (values, 0.5);
}

double busynessOf (const GroovePhrase& phrase) noexcept
{
    return 0.5 * static_cast<double> (phrase.density) + 0.5 * static_cast<double> (phrase.syncopation);
}

double knotInterpolated (const std::array<double, 9>& knots, double q) noexcept
{
    const double q0 = juce::jlimit (0.0, 1.0, q);

    if (q0 <= GrooveStats::quantileKnots[0])
        return knots[0];

    if (q0 >= GrooveStats::quantileKnots[GrooveStats::quantileCount - 1])
        return knots[GrooveStats::quantileCount - 1];

    for (int k = 0; k < GrooveStats::quantileCount - 1; ++k)
        if (q0 <= GrooveStats::quantileKnots[k + 1])
        {
            const double span = GrooveStats::quantileKnots[k + 1] - GrooveStats::quantileKnots[k];
            const double fraction = span > 0.0 ? (q0 - GrooveStats::quantileKnots[k]) / span : 0.0;
            return knots[static_cast<std::size_t> (k)]
                 + (knots[static_cast<std::size_t> (k + 1)] - knots[static_cast<std::size_t> (k)]) * fraction;
        }

    return knots[GrooveStats::quantileCount - 1];
}

} // namespace

int GrooveStats::familyIndex (const juce::String& familyName) const noexcept
{
    for (std::size_t i = 0; i < families.size(); ++i)
        if (families[i].name == familyName)
            return static_cast<int> (i);

    return -1;
}

juce::String GrooveStats::familyName (int family) const
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return {};

    return families[static_cast<std::size_t> (family)].name;
}

double GrooveStats::quantile (int family, GroovePiece piece, int slot, double q) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    const int pieceIndex = static_cast<int> (piece);

    if (pieceIndex < 0 || pieceIndex >= pieceCount)
        return 0.0;

    const int safeSlot = ((slot % slotCount) + slotCount) % slotCount;
    return knotInterpolated (families[static_cast<std::size_t> (family)].velQ[static_cast<std::size_t> (safeSlot)]
                                     [static_cast<std::size_t> (pieceIndex)],
                             q);
}

double GrooveStats::medianVelocity (int family, GroovePiece piece, int slot) const noexcept
{
    return quantile (family, piece, slot, 0.5);
}

double GrooveStats::hitProbability (int family, GroovePiece piece, int slot, int band) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()) || band < 0 || band >= bandCount)
        return 0.0;

    const int pieceIndex = static_cast<int> (piece);

    if (pieceIndex < 0 || pieceIndex >= pieceCount)
        return 0.0;

    const int safeSlot = ((slot % slotCount) + slotCount) % slotCount;
    const auto& stats = families[static_cast<std::size_t> (family)];
    const int phraseCount = stats.phraseBandCount[static_cast<std::size_t> (band)];

    if (phraseCount <= 0)
        return 0.0;

    return static_cast<double> (stats.hitP[static_cast<std::size_t> (safeSlot)]
                                        [static_cast<std::size_t> (pieceIndex)]
                                        [static_cast<std::size_t> (band)])
           / static_cast<double> (phraseCount);
}

int GrooveStats::pieceHitCount (int family, GroovePiece piece, int slot) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0;

    const int pieceIndex = static_cast<int> (piece);

    if (pieceIndex < 0 || pieceIndex >= pieceCount)
        return 0;

    const int safeSlot = ((slot % slotCount) + slotCount) % slotCount;
    return families[static_cast<std::size_t> (family)].hitCount[static_cast<std::size_t> (safeSlot)]
                                                          [static_cast<std::size_t> (pieceIndex)];
}

double GrooveStats::ghostShare (int family) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    const auto& stats = families[static_cast<std::size_t> (family)];
    return stats.snareHits > 0 ? static_cast<double> (stats.snareGhosts) / static_cast<double> (stats.snareHits)
                               : 0.0;
}

double GrooveStats::ghostProbability (int family, int slot) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    const int safeSlot = ((slot % slotCount) + slotCount) % slotCount;
    return families[static_cast<std::size_t> (family)].ghostP[static_cast<std::size_t> (safeSlot)];
}

double GrooveStats::ghostVelocityQuantile (int family, double q) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    return knotInterpolated (families[static_cast<std::size_t> (family)].ghostVelQ, q);
}

double GrooveStats::ghostCountQuantile (int family, double q) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    return knotInterpolated (families[static_cast<std::size_t> (family)].ghostCountQ, q);
}

double GrooveStats::meanVelocity (int family, GroovePiece piece) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    const int pieceIndex = static_cast<int> (piece);

    if (pieceIndex < 0 || pieceIndex >= pieceCount)
        return 0.0;

    return families[static_cast<std::size_t> (family)].meanVel[static_cast<std::size_t> (pieceIndex)];
}

double GrooveStats::leanMsAtQ (int family, GroovePiece piece, int q) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    const int pieceIndex = static_cast<int> (piece);

    if (pieceIndex < 0 || pieceIndex >= pieceCount || q < 0 || q >= 4)
        return 0.0;

    return families[static_cast<std::size_t> (family)].leanAtQ[static_cast<std::size_t> (pieceIndex)]
                                                          [static_cast<std::size_t> (q)];
}

double GrooveStats::snareAccentMean (int family) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    return families[static_cast<std::size_t> (family)].snareAccentVelocityMean;
}

double GrooveStats::snareGhostMean (int family) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    return families[static_cast<std::size_t> (family)].snareGhostVelocityMean;
}

double GrooveStats::ghostTarget (double g0, double g90, double g) noexcept
{
    const double amount = juce::jlimit (0.0, 1.0, g);
    const double base = juce::jmax (0.0, g0);
    const double busy = juce::jmax (0.0, g90);

    if (amount <= 0.5)
        return base * 2.0 * amount;

    return base + (2.0 * amount - 1.0) * juce::jmax (0.0, busy - base);
}

double GrooveStats::meanOffsetMs (int family, GroovePiece piece) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    const int pieceIndex = static_cast<int> (piece);

    if (pieceIndex < 0 || pieceIndex >= pieceCount)
        return 0.0;

    return families[static_cast<std::size_t> (family)].lean[static_cast<std::size_t> (pieceIndex)].meanMs;
}

double GrooveStats::offsetSdMs (int family, GroovePiece piece) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    const int pieceIndex = static_cast<int> (piece);

    if (pieceIndex < 0 || pieceIndex >= pieceCount)
        return 0.0;

    return families[static_cast<std::size_t> (family)].lean[static_cast<std::size_t> (pieceIndex)].sdMs;
}

double GrooveStats::offsetLagOne (int family, GroovePiece piece) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    const int pieceIndex = static_cast<int> (piece);

    if (pieceIndex < 0 || pieceIndex >= pieceCount)
        return 0.0;

    return families[static_cast<std::size_t> (family)].lean[static_cast<std::size_t> (pieceIndex)].lagOne;
}

double GrooveStats::kickCoupling (int family, GroovePiece piece) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    const int pieceIndex = static_cast<int> (piece);

    if (pieceIndex < 0 || pieceIndex >= pieceCount)
        return 0.0;

    return families[static_cast<std::size_t> (family)].coupling[static_cast<std::size_t> (pieceIndex)];
}

double GrooveStats::tempoMedian (int family) const noexcept
{
    if (family < 0 || family >= static_cast<int> (families.size()))
        return 0.0;

    return families[static_cast<std::size_t> (family)].tempoMedian;
}

double GrooveStats::sampleVelocity (int family, GroovePiece piece, int slot, double u,
                                    double intensityBar, double dynamics) const noexcept
{
    const double u1 = juce::jlimit (0.02, 0.98, u + 0.35 * (intensityBar - 0.5));
    const double u2 = 0.5 + (u1 - 0.5) * (0.6 + 0.8 * juce::jlimit (0.0, 1.0, dynamics));

    return quantile (family, piece, slot, u2);
}

GrooveStats GrooveStats::build (const GrooveLibrary& library)
{
    GrooveStats result;
    const auto startMs = juce::Time::getMillisecondCounterHiRes();

    const auto& styles = library.styles();
    const auto& performances = library.performances();
    const auto& phrases = library.phrases();

    result.families.resize (static_cast<std::size_t> (styles.size()));

    for (std::size_t f = 0; f < result.families.size(); ++f)
        result.families[f].name = styles[static_cast<int> (f)];

    struct PhraseInfo
    {
        int phrase = 0;
        int performance = 0;
        double busyness = 0.0;
        int band = 0;
    };

    std::vector<std::vector<PhraseInfo>> familyPhrases (result.families.size());
    std::vector<std::vector<double>> familyTempos (result.families.size());

    for (std::size_t p = 0; p < performances.size(); ++p)
    {
        const auto& performance = performances[p];

        if (performance.styleIndex < 0 || performance.styleIndex >= static_cast<int> (result.families.size()))
            continue;

        auto& family = result.families[static_cast<std::size_t> (performance.styleIndex)];
        ++family.performanceCount;
        familyTempos[static_cast<std::size_t> (performance.styleIndex)].push_back (static_cast<double> (performance.bpm));

        for (int i = performance.firstPhrase; i < performance.firstPhrase + performance.phraseCount; ++i)
        {
            if (i < 0 || i >= static_cast<int> (phrases.size()))
                continue;

            const auto& phrase = phrases[static_cast<std::size_t> (i)];

            if (phrase.fillish)
                continue;

            ++family.phraseCount;

            PhraseInfo info;
            info.phrase = i;
            info.performance = static_cast<int> (p);
            info.busyness = busynessOf (phrase);
            familyPhrases[static_cast<std::size_t> (performance.styleIndex)].push_back (info);
        }
    }

    // Busy bands from the family's own phrase busyness distribution.
    for (std::size_t f = 0; f < result.families.size(); ++f)
    {
        auto& infos = familyPhrases[f];
        auto& family = result.families[f];

        std::vector<double> busy;
        busy.reserve (infos.size());

        for (const auto& info : infos)
            busy.push_back (info.busyness);

        std::sort (busy.begin(), busy.end());
        const double lowEdge = quantileOfSorted (busy, kBusyBandSplit);
        const double highEdge = quantileOfSorted (busy, 2.0 * kBusyBandSplit);

        for (auto& info : infos)
        {
            info.band = info.busyness <= lowEdge ? 0 : (info.busyness <= highEdge ? 1 : 2);
            ++family.phraseBandCount[static_cast<std::size_t> (info.band)];
        }
    }

    // Velocity samples and lean offsets per family, piece and slot.
    std::vector<std::array<std::array<std::vector<double>, pieceCount>, slotCount>> velocities (result.families.size());
    std::vector<std::array<std::array<std::vector<double>, pieceCount>, slotCount>> offsets (result.families.size());

    struct CouplingAccumulator
    {
        double sumX = 0.0;
        double sumY = 0.0;
        double sumXX = 0.0;
        double sumYY = 0.0;
        double sumXY = 0.0;
        int count = 0;
    };

    std::vector<std::array<CouplingAccumulator, pieceCount>> coupling (result.families.size());

    for (std::size_t f = 0; f < result.families.size(); ++f)
    {
        auto& family = result.families[f];
        auto& familyVelocity = velocities[f];
        auto& familyOffset = offsets[f];

        for (const auto& info : familyPhrases[f])
        {
            const auto& phrase = phrases[static_cast<std::size_t> (info.phrase)];
            const GrooveEvent* events = library.phraseEvents (phrase);

            if (events == nullptr)
                continue;

            const double bpm = static_cast<double> (performances[static_cast<std::size_t> (info.performance)].bpm);
            const bool swung = phraseSwingRatio (events, phrase.eventCount) >= 0.60;

            std::set<std::pair<int, int>> presentPhraseSlots;
            std::map<int, double> kickOffsetAtSlot;

            for (int e = 0; e < phrase.eventCount; ++e)
            {
                const auto& event = events[e];
                const int slot = slotOfTick (event.tick);
                const int couplingSlot = couplingSlotOfTick (event.tick);
                const int pieceIndex = static_cast<int> (event.piece);

                if (pieceIndex < 0 || pieceIndex >= pieceCount)
                    continue;

                familyVelocity[static_cast<std::size_t> (slot)][static_cast<std::size_t> (pieceIndex)]
                    .push_back (static_cast<double> (event.velocity));

                familyOffset[static_cast<std::size_t> (slot)][static_cast<std::size_t> (pieceIndex)]
                    .push_back (offsetMsOf (event.tick, bpm, swung));

                // 2H-A11: the hit count table was declared but never filled.
                ++family.hitCount[static_cast<std::size_t> (slot)][static_cast<std::size_t> (pieceIndex)];

                if (event.piece == GroovePiece::kick)
                    kickOffsetAtSlot[couplingSlot] = offsetMsOf (event.tick, bpm, swung);

                if (event.piece == GroovePiece::snare)
                {
                    ++family.snareHits;

                    if (event.velocity < kGhostCeiling)
                        ++family.snareGhosts;
                }

                presentPhraseSlots.emplace (slot, pieceIndex);
            }

            for (const auto& entry : presentPhraseSlots)
                ++family.hitP[static_cast<std::size_t> (entry.first)]
                             [static_cast<std::size_t> (entry.second)]
                             [static_cast<std::size_t> (info.band)];

            // Coupling: this piece's offset against the kick offset at the same phrase slot.
            for (const auto& kick : kickOffsetAtSlot)
            {
                for (int pieceIndex = 0; pieceIndex < pieceCount; ++pieceIndex)
                {
                    if (pieceIndex == static_cast<int> (GroovePiece::kick))
                        continue;

                    for (int e = 0; e < phrase.eventCount; ++e)
                    {
                        const auto& event = events[e];

                        if (static_cast<int> (event.piece) != pieceIndex
                            || couplingSlotOfTick (event.tick) != kick.first)
                            continue;

                        auto& acc = coupling[f][static_cast<std::size_t> (pieceIndex)];
                        const double y = offsetMsOf (event.tick, bpm, swung);
                        acc.sumX += kick.second;
                        acc.sumY += y;
                        acc.sumXX += kick.second * kick.second;
                        acc.sumYY += y * y;
                        acc.sumXY += kick.second * y;
                        ++acc.count;
                        break;
                    }
                }
            }
        }

        juce::ignoreUnused (family);
    }

    // Velocity quantiles.
    for (std::size_t f = 0; f < result.families.size(); ++f)
    {
        for (int slot = 0; slot < slotCount; ++slot)
        {
            for (int pieceIndex = 0; pieceIndex < pieceCount; ++pieceIndex)
            {
                auto values = velocities[f][static_cast<std::size_t> (slot)][static_cast<std::size_t> (pieceIndex)];
                std::sort (values.begin(), values.end());

                for (int k = 0; k < quantileCount; ++k)
                    result.families[f].velQ[static_cast<std::size_t> (slot)]
                                          [static_cast<std::size_t> (pieceIndex)]
                                          [static_cast<std::size_t> (k)]
                        = values.empty() ? 0.0 : quantileOfSorted (values, quantileKnots[k]);
            }
        }

        // A2-02: the pooled mean velocity of each piece, the anchor the rules engine keeps
        // its kit balance on while the tables supply the shape.
        for (int pieceIndex = 0; pieceIndex < pieceCount; ++pieceIndex)
        {
            double sum = 0.0;
            int count = 0;

            for (int slot = 0; slot < slotCount; ++slot)
                for (double value : velocities[f][static_cast<std::size_t> (slot)][static_cast<std::size_t> (pieceIndex)])
                {
                    sum += value;
                    ++count;
                }

            result.families[f].meanVel[static_cast<std::size_t> (pieceIndex)]
                = count > 0 ? sum / static_cast<double> (count) : 0.0;
        }
    }

    // A2-01: the ghost snare count of one playable phrase, per family.
    for (std::size_t f = 0; f < result.families.size(); ++f)
    {
        std::vector<double> counts;
        counts.reserve (familyPhrases[f].size());

        for (const auto& info : familyPhrases[f])
            counts.push_back (static_cast<double> (phrases[static_cast<std::size_t> (info.phrase)].ghostCount));

        std::sort (counts.begin(), counts.end());

        for (int k = 0; k < quantileCount; ++k)
            result.families[f].ghostCountQ[static_cast<std::size_t> (k)]
                = counts.empty() ? 0.0 : quantileOfSorted (counts, quantileKnots[k]);
    }

    for (std::size_t f = 0; f < result.families.size(); ++f)
        if (! familyTempos[f].empty())
            result.families[f].tempoMedian = medianOf (familyTempos[f]);

    // Lean mean, SD and lag one; coupling correlation.
    for (std::size_t f = 0; f < result.families.size(); ++f)
    {
        for (int pieceIndex = 0; pieceIndex < pieceCount; ++pieceIndex)
        {
            std::vector<double> pooled;

            for (int slot = 0; slot < slotCount; ++slot)
            {
                const auto& values = offsets[f][static_cast<std::size_t> (slot)][static_cast<std::size_t> (pieceIndex)];
                pooled.insert (pooled.end(), values.begin(), values.end());
            }

            auto& lean = result.families[f].lean[static_cast<std::size_t> (pieceIndex)];

            if (pooled.empty())
                continue;

            double sum = 0.0;
            for (double value : pooled)
                sum += value;

            const double mean = sum / static_cast<double> (pooled.size());
            double variance = 0.0;

            for (double value : pooled)
                variance += (value - mean) * (value - mean);

            variance /= static_cast<double> (pooled.size());

            lean.meanMs = mean;
            lean.sdMs = std::sqrt (juce::jmax (0.0, variance));
            lean.count = static_cast<int> (pooled.size());

            // A2-02 (R20 S3): the detrended mean offset at each 16th position inside the
            // beat. The pooled mean is subtracted, so a take's global lean is removed and
            // only the shape of the beat is left.
            for (int q = 0; q < 4; ++q)
            {
                double qSum = 0.0;
                int qCount = 0;

                for (int slot = q; slot < slotCount; slot += 4)
                    for (double value : offsets[f][static_cast<std::size_t> (slot)][static_cast<std::size_t> (pieceIndex)])
                    {
                        qSum += value;
                        ++qCount;
                    }

                result.families[f].leanAtQ[static_cast<std::size_t> (pieceIndex)][static_cast<std::size_t> (q)]
                    = qCount > 0 ? qSum / static_cast<double> (qCount) - mean : 0.0;
            }

            double lagSum = 0.0;
            int lagCount = 0;

            for (const auto& info : familyPhrases[f])
            {
                const auto& phrase = phrases[static_cast<std::size_t> (info.phrase)];
                const GrooveEvent* events = library.phraseEvents (phrase);

                if (events == nullptr)
                    continue;

                const double bpm = static_cast<double> (performances[static_cast<std::size_t> (info.performance)].bpm);
                const bool swung = phraseSwingRatio (events, phrase.eventCount) >= 0.60;
                double previous = 0.0;
                bool havePrevious = false;

                for (int e = 0; e < phrase.eventCount; ++e)
                {
                    if (static_cast<int> (events[e].piece) != pieceIndex)
                        continue;

                    const double current = offsetMsOf (events[e].tick, bpm, swung);

                    if (havePrevious)
                    {
                        lagSum += (current - mean) * (previous - mean);
                        ++lagCount;
                    }

                    previous = current;
                    havePrevious = true;
                }
            }

            lean.lagOne = (lagCount > 0 && variance > 1.0e-12)
                              ? lagSum / static_cast<double> (lagCount) / variance
                              : 0.0;
        }

        for (int pieceIndex = 0; pieceIndex < pieceCount; ++pieceIndex)
        {
            const auto& acc = coupling[f][static_cast<std::size_t> (pieceIndex)];

            if (acc.count < 4)
                continue;

            const double n = static_cast<double> (acc.count);
            const double covariance = acc.sumXY - acc.sumX * acc.sumY / n;
            const double varianceX = acc.sumXX - acc.sumX * acc.sumX / n;
            const double varianceY = acc.sumYY - acc.sumY * acc.sumY / n;
            const double denominator = std::sqrt (varianceX * varianceY);

            result.families[f].coupling[static_cast<std::size_t> (pieceIndex)]
                = denominator > 1.0e-12 ? covariance / denominator : 0.0;
        }
    }

    // Ghost share per slot (ghost snares over all snares at the slot) and ghost velocities.
    {
        std::vector<std::array<int, slotCount>> snares (result.families.size());
        std::vector<std::array<int, slotCount>> ghosts (result.families.size());
        std::vector<std::vector<double>> ghostVelocities (result.families.size());
        std::vector<std::vector<double>> accentVelocities (result.families.size());

        for (std::size_t p = 0; p < performances.size(); ++p)
        {
            const auto& performance = performances[p];

            if (performance.styleIndex < 0 || performance.styleIndex >= static_cast<int> (result.families.size()))
                continue;

            for (int i = performance.firstPhrase; i < performance.firstPhrase + performance.phraseCount; ++i)
            {
                if (i < 0 || i >= static_cast<int> (phrases.size()))
                    continue;

                const auto& phrase = phrases[static_cast<std::size_t> (i)];

                if (phrase.fillish)
                    continue;

                const GrooveEvent* events = library.phraseEvents (phrase);

                if (events == nullptr)
                    continue;

                for (int e = 0; e < phrase.eventCount; ++e)
                {
                    if (events[e].piece != GroovePiece::snare)
                        continue;

                    const int slot = slotOfTick (events[e].tick);
                    ++snares[static_cast<std::size_t> (performance.styleIndex)][static_cast<std::size_t> (slot)];

                    if (events[e].velocity < kGhostCeiling)
                    {
                        ++ghosts[static_cast<std::size_t> (performance.styleIndex)][static_cast<std::size_t> (slot)];
                        ghostVelocities[static_cast<std::size_t> (performance.styleIndex)]
                            .push_back (static_cast<double> (events[e].velocity));
                    }
                    else
                    {
                        accentVelocities[static_cast<std::size_t> (performance.styleIndex)]
                            .push_back (static_cast<double> (events[e].velocity));
                    }
                }
            }
        }

        for (std::size_t f = 0; f < result.families.size(); ++f)
        {
            for (int slot = 0; slot < slotCount; ++slot)
            {
                const int total = snares[f][static_cast<std::size_t> (slot)];
                result.families[f].ghostP[static_cast<std::size_t> (slot)]
                    = total > 0 ? static_cast<double> (ghosts[f][static_cast<std::size_t> (slot)])
                                      / static_cast<double> (total)
                                : 0.0;
            }

            auto& values = ghostVelocities[f];
            std::sort (values.begin(), values.end());

            for (int k = 0; k < quantileCount; ++k)
                result.families[f].ghostVelQ[static_cast<std::size_t> (k)]
                    = values.empty() ? 0.0 : quantileOfSorted (values, quantileKnots[k]);

            // A2-02: the two snare families' own means, so the rules engine takes its ghost
            // gap from the corpus instead of a hand tuned constant.
            const auto& accents = accentVelocities[f];
            result.families[f].snareGhostVelocityMean
                = values.empty() ? 0.0
                                 : std::accumulate (values.begin(), values.end(), 0.0)
                                       / static_cast<double> (values.size());
            result.families[f].snareAccentVelocityMean
                = accents.empty() ? 0.0
                                  : std::accumulate (accents.begin(), accents.end(), 0.0)
                                        / static_cast<double> (accents.size());
        }
    }

    result.built = true;
    result.buildTimeMs = juce::Time::getMillisecondCounterHiRes() - startMs;
    return result;
}

const GrooveStats& GrooveStats::shared()
{
    static const GrooveStats statistics = []
    {
        const auto& library = GrooveLibrary::shared();
        return library.isLoaded() ? build (library) : GrooveStats();
    }();

    return statistics;
}

} // namespace kantus
