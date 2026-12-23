#include "engine/BeatCount.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace kantus {

namespace {

constexpr double kShortestBeat = 0.22, kLongestBeat = 1.5; // seconds
constexpr double kLeftOut = 0.5;      // what a heard beat outside the count costs
constexpr double kMissed = 0.5;       // what a beat that nobody heard costs, for four at most
constexpr double kUneven = 25.0;      // times the square of how far a gap is from whole beats
constexpr double kNewStart = 3.0;     // where the count starts afresh, nothing costs more
constexpr int kLookBack = 16;         // beats

struct Run
{
    struct Beat { double seconds; int number; int part; }; // a new part begins where the count starts afresh
    std::vector<Beat> beats;
};

/** The run of heard beats that explains them best when a beat lasts this long. */
Run bestRun(const std::vector<double>& heard, double period)
{
    struct Step { double score; int from = -1, beats = 0; bool fresh = false; };
    const int count = static_cast<int>(heard.size());
    std::vector<Step> steps;
    steps.reserve(heard.size());

    for (int j = 0; j < count; ++j) {
        Step best { -kLeftOut * j };
        for (int i = std::max(0, j - kLookBack); i < j; ++i) {
            const double gap = (heard[static_cast<std::size_t>(j)] - heard[static_cast<std::size_t>(i)]) / period;
            const double beats = std::max(1.0, std::round(gap));
            const double uneven = kUneven * (gap - beats) * (gap - beats);
            const double score = steps[static_cast<std::size_t>(i)].score + 1.0 - kMissed * std::min(4.0, beats - 1.0)
                                 - kLeftOut * (j - i - 1) - std::min(kNewStart, uneven);
            if (score > best.score)
                best = { score, i, static_cast<int>(beats), uneven > kNewStart };
        }
        steps.push_back(best);
    }

    int last = 0;
    for (int j = 1; j < count; ++j)
        if (steps[static_cast<std::size_t>(j)].score + kLeftOut * j > steps[static_cast<std::size_t>(last)].score + kLeftOut * last)
            last = j;

    std::vector<int> order;
    for (int j = last; j >= 0; j = steps[static_cast<std::size_t>(j)].from)
        order.push_back(j);
    std::reverse(order.begin(), order.end());

    Run run;
    int number = 0, part = 0;
    for (const int j : order) {
        const auto& step = steps[static_cast<std::size_t>(j)];
        number += step.beats;
        part += step.fresh ? 1 : 0;
        run.beats.push_back({ heard[static_cast<std::size_t>(j)], number, part });
    }
    return run;
}

/** Seconds per beat: one slope through all the parts of the run. The beat model works in steps of
    20 ms, so a single gap can be 3 % off. */
double slopeOf(const Run& run, double period)
{
    double xy = 0.0, xx = 0.0;
    for (std::size_t begin = 0; begin < run.beats.size();) {
        std::size_t end = begin;
        double x = 0.0, y = 0.0;
        for (; end < run.beats.size() && run.beats[end].part == run.beats[begin].part; ++end) {
            x += run.beats[end].number;
            y += run.beats[end].seconds;
        }
        x /= static_cast<double>(end - begin);
        y /= static_cast<double>(end - begin);
        for (; begin < end; ++begin) {
            const double away = run.beats[begin].number - x;
            xy += away * (run.beats[begin].seconds - y);
            xx += away * away;
        }
    }
    return xx > 0.0 ? xy / xx : period;
}

/** How far eight beats in a row lie from their own even time; three quarters of them lie closer. */
double wobbleOf(const Run& run)
{
    const std::size_t window = std::min<std::size_t>(8, run.beats.size());
    std::vector<double> wobbles;
    for (std::size_t begin = 0; begin + window <= run.beats.size(); ++begin) {
        if (run.beats[begin].part != run.beats[begin + window - 1].part)
            continue;
        const Run part { { run.beats.begin() + static_cast<std::ptrdiff_t>(begin), run.beats.begin() + static_cast<std::ptrdiff_t>(begin + window) } };
        const double period = slopeOf(part, 0.0);
        double middle = 0.0, sum = 0.0;
        for (const auto& beat : part.beats)
            middle += (beat.seconds - beat.number * period) / static_cast<double>(window);
        for (const auto& beat : part.beats)
            sum += std::pow(beat.seconds - beat.number * period - middle, 2.0);
        wobbles.push_back(std::sqrt(sum / static_cast<double>(window)));
    }
    if (wobbles.empty())
        return 1.0;
    std::sort(wobbles.begin(), wobbles.end());
    return wobbles[wobbles.size() * 3 / 4];
}

/** Takes out the short stretches that were counted on the off-beats: they sit half a beat away from
    the longest part. */
void leaveOutOffbeats(Run& run, double period)
{
    if (run.beats.empty() || run.beats.back().part == 0)
        return;

    std::vector<int> sizes(static_cast<std::size_t>(run.beats.back().part) + 1, 0);
    for (const auto& beat : run.beats)
        ++sizes[static_cast<std::size_t>(beat.part)];
    const int longest = static_cast<int>(std::distance(sizes.begin(), std::max_element(sizes.begin(), sizes.end())));
    const auto isLongest = [longest](const Run::Beat& beat) { return beat.part == longest; };
    const auto first = *std::find_if(run.beats.begin(), run.beats.end(), isLongest);
    const auto last = *std::find_if(run.beats.rbegin(), run.beats.rend(), isLongest);

    std::erase_if(run.beats, [&](const Run::Beat& beat) {
        if (beat.part == longest || sizes[static_cast<std::size_t>(beat.part)] > kLookBack)
            return false;
        const double away = (beat.seconds - (beat.part < longest ? first : last).seconds) / period;
        return std::abs(std::abs(away - std::round(away)) - 0.5) < 0.2;
    });
}

} // namespace

std::optional<BeatCount> countBeats(const std::vector<double>& heard, double usualBpm)
{
    // The gaps that come up most are the tempos to try.
    std::map<int, int> gaps; // in steps of 20 ms
    for (std::size_t i = 1; i < heard.size(); ++i)
        if (const double gap = heard[i] - heard[i - 1]; gap >= kShortestBeat && gap <= kLongestBeat)
            ++gaps[static_cast<int>(std::lround(gap * 50.0))];
    std::vector<std::pair<int, double>> tries;
    for (const auto& [steps, times] : gaps)
        tries.emplace_back(times, steps / 50.0);
    std::stable_sort(tries.begin(), tries.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    if (tries.size() > 14)
        tries.resize(14);

    std::optional<BeatCount> found;
    Run foundRun;
    double best = 0.0;
    for (const auto& [times, first] : tries) {
        double period = first;
        auto run = bestRun(heard, period);
        bool holds = true;
        for (int pass = 0; pass < 4 && holds; ++pass) {
            const double slope = slopeOf(run, period);
            holds = std::abs(slope / first - 1.0) < 0.1;
            const bool settled = std::abs(slope / period - 1.0) < 1.0e-4;
            if (holds)
                period = slope;
            if (settled)
                break;
            if (holds)
                run = bestRun(heard, period);
        }
        if (! holds || run.beats.size() < 2)
            continue;

        const double expected = (run.beats.back().seconds - run.beats.front().seconds) / period + 1.0;
        const double agree = static_cast<double>(run.beats.size()) - run.beats.back().part;
        const double share = std::min(1.0, 2.0 * agree / (static_cast<double>(heard.size()) + expected));
        const double away = std::log2(60.0 / period / usualBpm);
        if (const double score = share * std::exp(-0.5 * away * away); score > best) {
            best = score;
            found = BeatCount { period, {}, share, 0.0 };
            foundRun = std::move(run);
        }
    }
    if (! found.has_value())
        return found;

    leaveOutOffbeats(foundRun, found->period);
    for (const auto& beat : foundRun.beats) {
        if (! found->seconds.empty()) {
            const double before = found->seconds.back();
            const int beats = std::max(1, static_cast<int>(std::lround((beat.seconds - before) / found->period)));
            for (int i = 1; i < beats; ++i)
                found->seconds.push_back(before + i * (beat.seconds - before) / beats);
        }
        found->seconds.push_back(beat.seconds);
    }
    found->wobble = wobbleOf(foundRun);
    return found;
}

double beatWobble(const std::vector<double>& beats, double period)
{
    Run run;
    const auto numbers = numberBeats(beats, period);
    for (std::size_t i = 0; i < beats.size(); ++i)
        run.beats.push_back({ beats[i], numbers[i], 0 });
    return wobbleOf(run);
}

std::vector<double> smoothBeats(const std::vector<double>& beats)
{
    constexpr double kReach = 2.5; // beats to each side that count most
    const int count = static_cast<int>(beats.size());
    std::vector<double> smooth;
    for (int i = 0; i < count; ++i) {
        // A line through the beats around this one, the nearer the heavier.
        double weights = 0.0, x = 0.0, y = 0.0, xx = 0.0, xy = 0.0;
        for (int j = std::max(0, i - 8); j <= std::min(count - 1, i + 8); ++j) {
            const double away = j - i;
            const double weight = std::exp(-0.5 * away * away / (kReach * kReach));
            const double seconds = beats[static_cast<std::size_t>(j)];
            weights += weight;
            x += weight * away;
            y += weight * seconds;
            xx += weight * away * away;
            xy += weight * away * seconds;
        }
        const double spread = weights * xx - x * x;
        smooth.push_back(spread > 1.0e-9 ? (xx * y - x * xy) / spread : beats[static_cast<std::size_t>(i)]);
    }
    return smooth;
}

std::vector<int> numberBeats(const std::vector<double>& beats, double period)
{
    std::vector<int> numbers;
    for (std::size_t i = 0; i < beats.size(); ++i)
        numbers.push_back(i == 0 ? 0 : numbers.back() + std::max(1, static_cast<int>(std::lround((beats[i] - beats[i - 1]) / period))));
    return numbers;
}

void startAtSound(std::vector<double>& beats, double period, double firstSound)
{
    std::vector<double> before;
    for (double at = beats.front() - period; at > std::max(-0.05, firstSound - 0.25 * period); at -= period)
        before.push_back(std::max(0.0, at));
    beats.insert(beats.begin(), before.rbegin(), before.rend());
}

std::size_t nearestBeat(const std::vector<double>& beats, double seconds)
{
    auto nearest = static_cast<std::size_t>(std::distance(beats.begin(), std::lower_bound(beats.begin(), beats.end(), seconds)));
    if (nearest == beats.size() || (nearest > 0 && seconds - beats[nearest - 1] < beats[nearest] - seconds))
        --nearest;
    return nearest;
}

} // namespace kantus
