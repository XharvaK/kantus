#include "engine/HeardTempo.h"

#include "engine/AudioToMidiEngine.h"
#include "engine/BeatCount.h"
#include "engine/SongSketch.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace kantus {

namespace {

/** The bar lines of a player who strays from one tempo by a tenth of a beat for a while. */
std::vector<double> barsOfWanderer(const BeatGridAnalysis& grid)
{
    const auto beats = smoothBeats(grid.beatSeconds);
    const double period = 60.0 / grid.bpm;
    if (numberBeats(beats, period).back() != static_cast<int>(beats.size()) - 1)
        return {};

    const double middle = 0.5 * static_cast<double>(beats.size() - 1);
    double mean = 0.0, xy = 0.0, xx = 0.0;
    for (const double beat : beats)
        mean += beat / static_cast<double>(beats.size());
    for (std::size_t i = 0; i < beats.size(); ++i) {
        const double x = static_cast<double>(i) - middle;
        xy += x * (beats[i] - mean);
        xx += x * x;
    }
    int strays = 0; // a few beats heard wrongly are no wandering
    for (std::size_t i = 0; i < beats.size(); ++i)
        strays += std::abs(beats[i] - mean - (static_cast<double>(i) - middle) * xy / xx) > 0.1 * period ? 1 : 0;
    if (strays < 6)
        return {};

    std::vector<double> bars;
    for (auto i = nearestBeat(beats, grid.firstDownbeatSeconds); i < beats.size(); i += static_cast<std::size_t>(grid.numerator))
        bars.push_back(beats[i]);

    // Nobody goes from one tempo to quite another between two bars. That is a stretch heard on the
    // off-beats.
    const double bar = grid.numerator * period;
    for (std::size_t i = 1; i < bars.size(); ++i) {
        const double length = bars[i] - bars[i - 1];
        if (std::abs(length / bar - 1.0) > 0.2 || (i > 1 && std::abs(length / (bars[i - 1] - bars[i - 2]) - 1.0) > 0.045))
            return {};
    }
    return bars.size() > 2 ? bars : std::vector<double> {};
}

/** Puts the song's bar lines where the recording's are, from this bar on. */
void followBars(te::Edit& edit, const HeardTempo& tempo, double firstBar)
{
    const undo::BatchScope callersStep;
    TempoMapController map(edit);
    const double later = firstBar - tempo.barSeconds.front();
    double beat = edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(firstBar)).inBeats();
    double reached = firstBar, bpm = tempo.bpm;

    for (std::size_t i = 1; i < tempo.barSeconds.size(); ++i) {
        const double length = tempo.barSeconds[i] + later - reached;
        if (std::abs(tempo.beatsPerBar * 60.0 / bpm - length) > 0.01) {
            bpm = std::round(tempo.beatsPerBar * 6000.0 / length) / 100.0;
            if (! map.setTempoAtBeat(beat, bpm, TempoMapController::kStepCurve).ok)
                return;
        }
        reached += tempo.beatsPerBar * 60.0 / bpm;
        beat += tempo.beatsPerBar;
    }
    map.setTempoAtBeat(beat, tempo.bpm, TempoMapController::kStepCurve);
}

} // namespace

std::optional<HeardTempo> findHeardTempo(const juce::AudioBuffer<float>& audio, double rate, int beatsPerBarHint, bool several,
                                         const std::function<bool()>& shouldStop)
{
    if (audio.getNumSamples() == 0 || rate <= 0.0)
        return std::nullopt;

    AudioToMidiOptions options;
    options.preferDirectMl = false;
    options.inferChords = false;
    options.beatsPerBarHint = beatsPerBarHint;
    if (! several) {
        const auto pitches = AudioToMidiEngine::extractMonophonicPitch(AudioToMidiEngine::resampleMono(audio, rate, 16000.0), options,
                                                                       nullptr, nullptr, nullptr, shouldStop);
        options.mode = AudioToMidiEngine::suggestMode(audio, rate, &pitches).mode;
    }

    // The notes of a lone voice, and the hits of a beat, tell the bars better than the beat model does.
    const auto grid = ! several && options.mode != AudioToMidiMode::polyphonic
                          ? AudioToMidiEngine::transcribeBuffer(audio, rate, options, nullptr, shouldStop).beatGrid
                          : AudioToMidiEngine::analyseBeatGrid(audio, rate, options, shouldStop);

    if ((shouldStop && shouldStop()) || ! grid.ok || grid.confidence < 0.45 || grid.beatSeconds.size() < 8 || grid.bpm <= 0.0)
        return std::nullopt;

    // Music in free time has beats too, but they don't lie evenly. Measured: 0.022 of a beat at most
    // on 98 steady recordings, 0.031 on 24 of loose playing without a click, and over 0.05 on nine
    // in ten of 40 made in free time.
    constexpr double kEven = 0.036;
    if (beatWobble(grid.beatSeconds, 60.0 / grid.bpm) > kEven * 60.0 / grid.bpm)
        return std::nullopt;

    HeardTempo heard { grid.bpm, juce::jmax(1, grid.numerator), juce::jmax(0.0, grid.firstDownbeatSeconds),
                       SongSketch::findSoundRange(audio, rate).getStart(), barsOfWanderer(grid) };
    if (! heard.barSeconds.empty())
        heard.firstBarSeconds = juce::jmax(0.0, heard.barSeconds.front());
    return heard;
}

bool isTempoOf(double songBpm, const HeardTempo& tempo)
{
    if (tempo.barSeconds.size() > 1 && std::abs(songBpm * (tempo.barSeconds[1] - tempo.barSeconds[0]) / (tempo.beatsPerBar * 60.0) - 1.0) < 0.005)
        return true; // it follows them already

    static constexpr std::array<double, 3> kFactors { 0.5, 1.0, 2.0 };
    return std::any_of(kFactors.begin(), kFactors.end(), [&](double factor) {
        return std::abs(tempo.bpm * factor / juce::jmax(1.0, songBpm) - 1.0) < 0.02;
    });
}

std::optional<double> giveSongTempo(te::Edit& edit, const HeardTempo& tempo, double startBeat, double pickup, bool songIsEmpty)
{
    const undo::BatchScope callersStep;
    TempoMapController map(edit);

    if (songIsEmpty && map.getNumTempoPoints() == 1 && map.getNumSignaturePoints() == 1
        && map.getSignatureAtBeat(0.0).numerator != tempo.beatsPerBar)
        map.setSignatureAtBeat(0.0, tempo.beatsPerBar, 4);

    if (! map.setTempoAtBeat(0.0, tempo.bpm).ok)
        return std::nullopt;

    const auto timeOf = [&edit](double beat) { return edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat)).inSeconds(); };
    const double earliest = timeOf(startBeat) + pickup - 0.001;
    int bar = map.getBarNumberForBeat(startBeat);
    while (timeOf(map.getBeatForBarNumber(bar)) < earliest)
        ++bar;

    return timeOf(map.getBeatForBarNumber(bar));
}

bool fitSongToRecording(te::WaveAudioClip& recording, const HeardTempo& tempo)
{
    auto& edit = recording.edit;
    const auto place = recording.getPosition();
    const double startBeat = edit.tempoSequence.toBeats(place.getStart()).inBeats();

    // A first note a touch before the bar line is on it.
    double pickup = juce::jmax(0.0, tempo.firstBarSeconds - tempo.firstSoundSeconds);
    if (pickup < 0.25 * 60.0 / tempo.bpm)
        pickup = 0.0;

    undo::beginTransaction(edit, "Set Tempo From Recording");
    const auto bar = giveSongTempo(edit, tempo, startBeat, pickup, true);

    if (bar.has_value() && ! tempo.barSeconds.empty())
        followBars(edit, tempo, *bar);

    if (bar.has_value()) {
        const double start = *bar - tempo.firstBarSeconds;
        const double cut = juce::jlimit(0.0, 0.9 * place.getLength().inSeconds(), edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat)).inSeconds() - start);
        recording.setPosition({ te::TimeRange(te::TimePosition::fromSeconds(start + cut), place.getLength() - te::TimeDuration::fromSeconds(cut)),
                                place.getOffset() + te::TimeDuration::fromSeconds(cut) });
    }

    undo::sealOpenTransaction(edit);
    return bar.has_value();
}

} // namespace kantus
