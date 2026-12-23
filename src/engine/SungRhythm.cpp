#include "engine/SungRhythm.h"

#include "engine/AudioToMidiEngine.h"
#include "engine/BeatCount.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <map>

namespace kantus {

namespace {

/** How often a note lasts this many beats, for the time from one note's start to the next. */
struct NoteLength { double beats; double share; };
constexpr std::array<NoteLength, 10> kNoteLengths {{
    { 0.25, 0.05 }, { 1.0 / 3.0, 0.005 }, { 0.5, 0.24 }, { 2.0 / 3.0, 0.005 }, { 0.75, 0.03 },
    { 1.0, 0.36 }, { 1.5, 0.08 }, { 2.0, 0.14 }, { 3.0, 0.05 }, { 4.0, 0.04 },
}};

constexpr double kTimingError = 0.045; // how far a singer lands from the beat, in seconds

double normalDensity(double distance, double deviation)
{
    const double z = distance / deviation;
    return std::exp(-0.5 * z * z) / (deviation * 2.5066);
}

/** How well a beat of this length explains the times between the notes. */
double tempoScore(const std::vector<double>& gaps, double beat)
{
    double score = 0.0;
    for (const double gap : gaps) {
        double chance = 0.005; // a breath or a pause can take any time
        for (const auto& length : kNoteLengths)
            chance += length.share
                      * normalDensity(gap - length.beats * beat, kTimingError * std::sqrt(1.0 + 0.25 * length.beats));
        score += std::log(chance);
    }
    return score;
}

/** The line through the notes: time = start + beat number * beat. */
struct Line { double start = 0.0; double beat = 0.5; };

Line fitLine(const std::vector<double>& times, const std::vector<double>& numbers)
{
    const double n = static_cast<double>(times.size());
    double meanX = 0.0, meanY = 0.0, xy = 0.0, xx = 0.0;
    for (std::size_t i = 0; i < times.size(); ++i) {
        meanX += numbers[i] / n;
        meanY += times[i] / n;
    }
    for (std::size_t i = 0; i < times.size(); ++i) {
        xy += (numbers[i] - meanX) * (times[i] - meanY);
        xx += (numbers[i] - meanX) * (numbers[i] - meanX);
    }
    const double beat = xy / std::max(1.0e-9, xx);
    return { meanY - meanX * beat, beat };
}

double wrap(double value, double length)
{
    const double rest = std::fmod(value, length);
    return rest < 0.0 ? rest + length : rest;
}

bool isWhole(double beats) { return std::abs(beats - std::round(beats)) < 1.0e-6; }

/** How often a note starts at this place in the bar, against notes spread evenly. */
double placeInBar(double place, int beatsPerBar)
{
    const bool offbeat = isWhole(place * 2.0) && ! isWhole(place);
    if (beatsPerBar == 3)
        return place == 0.0 ? 1.35 : place == 1.0 ? 0.51 : place == 2.0 ? 0.60 : offbeat ? 0.15 : 0.03;
    return place == 0.0 ? 1.36 : place == 2.0 ? 0.84 : isWhole(place) ? 0.52 : offbeat ? 0.18 : 0.04;
}

/** How well bars of this length explain the notes, when the first note falls at firstPlace. */
double barScore(const std::vector<double>& numbers, const std::vector<double>& lengths, int beatsPerBar, double firstPlace)
{
    double score = std::log(beatsPerBar == 4 ? 0.65 : 0.35);
    score += std::log(firstPlace == 0.0 ? 0.55
                      : firstPlace == beatsPerBar - 1.0 ? 0.22 // a pickup of one beat
                      : isWhole(firstPlace) ? 0.06 : 0.05);

    double evidence = 0.0;
    for (std::size_t i = 0; i < numbers.size(); ++i) {
        const double place = wrap(numbers[i] + firstPlace, beatsPerBar);
        const double length = std::min(lengths[i], 4.0);
        evidence += length * std::log(placeInBar(place, beatsPerBar));

        // A note held over a bar line is a syncopation, or a bar line in the wrong place.
        if (const double over = place + length - beatsPerBar; over > 0.01 && place != 0.0)
            evidence -= 0.5 * std::min(1.0, over);
    }
    score += 0.6 * evidence;

    std::map<int, double> lengthAt;
    for (std::size_t i = 0; i < numbers.size(); ++i)
        lengthAt[static_cast<int>(std::lround(numbers[i] * 4.0))] = lengths[i];

    double same = 0.0;
    int compared = 0;
    for (const int bars : { 1, 2, 4 }) {
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            const double later = numbers[i] + bars * beatsPerBar;
            if (later > numbers.back())
                continue;
            ++compared;
            if (const auto found = lengthAt.find(static_cast<int>(std::lround(later * 4.0))); found != lengthAt.end())
                same += found->second == lengths[i] ? 1.0 : 0.4;
        }
    }
    if (compared > 0)
        score += 8.0 * same / compared * std::min(1.0, compared / 12.0);
    return score;
}

/** How well the notes fall on sixteenths when a beat lasts this long, from 0 to 1. */
double onSixteenths(const std::vector<TranscribedNote>& notes, double beat)
{
    std::complex<double> sum;
    for (const auto& note : notes)
        sum += std::polar(1.0, note.startSeconds / (0.25 * beat) * 2.0 * 3.14159265358979);
    return std::abs(sum) / std::max(1.0, static_cast<double>(notes.size()));
}

/** Where the bars begin when the beats are known. */
void settleNoteBars(const std::vector<TranscribedNote>& notes, BeatGridAnalysis& grid)
{
    std::vector<std::pair<double, double>> played;
    for (const auto& note : notes)
        if (played.empty() || note.startSeconds - played.back().first >= 0.07)
            played.emplace_back(note.startSeconds, note.durationSeconds);
    if (played.size() < 5 || ! std::is_sorted(played.begin(), played.end()))
        return;

    auto& beats = grid.beatSeconds;
    const double period = 60.0 / grid.bpm;
    startAtSound(beats, period, played.front().first);

    // Every note on its sixteenth, counted from the first beat.
    std::vector<double> numbers, lengths;
    for (const auto& note : played) {
        const auto beat = nearestBeat(beats, note.first);
        numbers.push_back(static_cast<double>(beat) + std::round((note.first - beats[beat]) / period * 4.0) / 4.0);
    }
    for (std::size_t i = 0; i + 1 < numbers.size(); ++i)
        lengths.push_back(std::max(0.25, numbers[i + 1] - numbers[i]));
    lengths.push_back(std::max(1.0, played.back().second / period));

    const double first = numbers.front();
    for (auto& number : numbers)
        number -= first;

    constexpr double kSameAsHeard = 2.0; // what the bar line the beat model heard counts for
    const int heard = grid.downbeatSeconds.empty() ? -1 : static_cast<int>(nearestBeat(beats, grid.downbeatSeconds.front()));
    const int heardLength = grid.numerator;
    double best = -1.0e12;
    int firstBar = 0;
    for (const int beatsPerBar : { 4, 3 })
        for (int bar = 0; bar < beatsPerBar; ++bar) // the beat that starts one
            if (const double score = barScore(numbers, lengths, beatsPerBar, wrap(first - bar, beatsPerBar)) + (beatsPerBar == heardLength && heard % beatsPerBar == bar ? kSameAsHeard : 0.0); score > best) {
                best = score;
                firstBar = bar;
                grid.numerator = beatsPerBar;
            }

    grid.downbeatSeconds.clear();
    for (auto i = static_cast<std::size_t>(firstBar); i < beats.size(); i += static_cast<std::size_t>(grid.numerator))
        grid.downbeatSeconds.push_back(beats[i]);
    if (! grid.downbeatSeconds.empty())
        grid.firstDownbeatSeconds = grid.downbeatSeconds.front();
}

} // namespace

//==============================================================================
void settleLineRhythm(const std::vector<TranscribedNote>& notes, double bpmHint, double durationSeconds, BeatGridAnalysis& grid)
{
    const auto rhythm = findSungRhythm(notes, bpmHint);
    if (grid.tight) {
        const double usual = bpmHint > 20.0 ? bpmHint : 105.0;
        const double sung = rhythm ? 60.0 / rhythm->beatSeconds : 0.0;
        const auto awayFromUsual = [usual](double bpm) { return std::abs(std::log2(bpm / usual)); };
        const auto isTimes = [&](double factor) { return std::abs(sung / (factor * grid.bpm) - 1.0) < 0.03; };
        const bool sungFits = rhythm && (isTimes(1.0) ? onSixteenths(notes, rhythm->beatSeconds) > onSixteenths(notes, 60.0 / grid.bpm)
                                                      : (isTimes(0.5) || isTimes(2.0)) && awayFromUsual(sung) < awayFromUsual(grid.bpm));
        if (! sungFits) {
            settleNoteBars(notes, grid);
            return;
        }
    }
    if (rhythm)
        useSungRhythm(*rhythm, durationSeconds, grid);
}

std::optional<SungRhythm> findSungRhythm(const std::vector<TranscribedNote>& notes, double bpmHint)
{
    std::vector<std::pair<double, double>> sung;
    for (const auto& note : notes)
        sung.emplace_back(note.startSeconds, note.durationSeconds);
    std::sort(sung.begin(), sung.end());

    std::vector<double> times, gaps;
    for (const auto& note : sung) {
        // Two starts closer than this are one attack that was heard twice.
        if (! times.empty() && note.first - times.back() < 0.07)
            continue;
        if (! times.empty())
            gaps.push_back(note.first - times.back());
        times.push_back(note.first);
    }
    if (times.size() < 5)
        return std::nullopt;

    // 1. The tempo, with a pull towards the ones people sing at.
    const double usual = bpmHint > 20.0 ? bpmHint : 105.0;
    const double spread = bpmHint > 20.0 ? 0.2 : 0.45; // in octaves
    double beat = 0.5, best = -1.0e12;
    for (double bpm = 48.0; bpm <= 200.0; bpm *= 1.004) {
        const double away = std::log2(bpm / usual) / spread;
        const double score = tempoScore(gaps, 60.0 / bpm) - 0.5 * away * away;
        if (score > best) {
            best = score;
            beat = 60.0 / bpm;
        }
    }

    // 2. Every note on its sixteenth, and the line through them.
    std::vector<double> numbers;
    Line line;
    for (int pass = 0; pass < 3; ++pass) {
        numbers.assign(1, 0.0);
        for (const double gap : gaps)
            numbers.push_back(numbers.back() + std::max(0.25, std::round(gap / beat * 4.0) / 4.0));
        line = fitLine(times, numbers);
        if (std::abs(line.beat / beat - 1.0) > 0.06)
            return std::nullopt; // the singer changes tempo too much for one line
        beat = line.beat;
    }

    // Free singing lands on no beat. Half beats are what a beat can be told apart by.
    int onHalfBeats = 0;
    for (const double gap : gaps) {
        const double halves = std::max(1.0, std::round(gap / beat * 2.0));
        onHalfBeats += std::abs(gap - halves * 0.5 * beat) < std::min(0.06, 0.12 * beat) ? 1 : 0;
    }
    if (onHalfBeats < 0.6 * static_cast<double>(gaps.size()))
        return std::nullopt;

    // 3. The bars.
    std::vector<double> lengths;
    for (std::size_t i = 0; i + 1 < numbers.size(); ++i)
        lengths.push_back(numbers[i + 1] - numbers[i]);
    lengths.push_back(std::max(1.0, sung.back().second / beat));

    SungRhythm rhythm;
    double firstPlace = 0.0;
    best = -1.0e12;
    for (const int beatsPerBar : { 4, 3 }) {
        for (double place = 0.0; place < beatsPerBar; place += 0.5) {
            const double score = barScore(numbers, lengths, beatsPerBar, place);
            if (score > best) {
                best = score;
                rhythm.beatsPerBar = beatsPerBar;
                firstPlace = place;
            }
        }
    }

    rhythm.beatSeconds = beat;

    // Where a beat falls: on the line, moved by how early or late the singer is around it.
    const auto timeOf = [&](double number) {
        double pull = 0.0, weights = 1.0;
        for (std::size_t i = 0; i < times.size(); ++i) {
            const double distance = (numbers[i] - number) / 3.0;
            const double weight = std::exp(-0.5 * distance * distance);
            pull += weight * (times[i] - (line.start + numbers[i] * line.beat));
            weights += weight;
        }
        return line.start + number * line.beat + pull / weights;
    };

    // Beats are numbered from the bar line at or before the first note.
    const double firstBar = -firstPlace;
    rhythm.firstBarSeconds = std::max(0.0, timeOf(firstPlace > 0.0 ? firstBar + rhythm.beatsPerBar : firstBar));
    for (double number = firstBar - 4.0 * rhythm.beatsPerBar; number <= numbers.back() + lengths.back() + 1.0e-6; number += 1.0)
        if (const double time = timeOf(number); time >= 0.0)
            rhythm.beatTimes.push_back(time);
    return rhythm;
}

void useSungRhythm(const SungRhythm& rhythm, double durationSeconds, BeatGridAnalysis& grid)
{
    grid.ok = true;
    grid.bpm = AudioToMidiEngine::tidyBpm(60.0 / rhythm.beatSeconds, durationSeconds);
    grid.numerator = rhythm.beatsPerBar;
    grid.denominator = 4;
    grid.firstDownbeatSeconds = rhythm.firstBarSeconds;
    grid.beatSeconds = rhythm.beatTimes;
    grid.downbeatSeconds.clear();

    const auto first = std::min_element(grid.beatSeconds.begin(), grid.beatSeconds.end(), [&](double a, double b) {
        return std::abs(a - rhythm.firstBarSeconds) < std::abs(b - rhythm.firstBarSeconds);
    });
    const auto step = static_cast<std::size_t>(rhythm.beatsPerBar);
    for (auto i = static_cast<std::size_t>(std::distance(grid.beatSeconds.begin(), first)); i < grid.beatSeconds.size(); i += step)
        grid.downbeatSeconds.push_back(grid.beatSeconds[i]);
}

} // namespace kantus
