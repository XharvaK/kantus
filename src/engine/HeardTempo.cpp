#include "engine/HeardTempo.h"

#include "engine/AudioToMidiEngine.h"
#include "engine/SongSketch.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace kantus {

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

    // One tempo for the song only fits when nearly every beat comes when it should.
    const double beat = 60.0 / grid.bpm;
    int steady = 0;
    for (std::size_t i = 1; i < grid.beatSeconds.size(); ++i) {
        const double beats = (grid.beatSeconds[i] - grid.beatSeconds[i - 1]) / beat;
        steady += beats > 0.5 && std::abs(beats - std::round(beats)) < 0.15 ? 1 : 0;
    }
    if (steady < 0.7 * static_cast<double>(grid.beatSeconds.size() - 1))
        return std::nullopt;

    return HeardTempo { grid.bpm, juce::jmax(1, grid.numerator), juce::jmax(0.0, grid.firstDownbeatSeconds),
                        SongSketch::findSoundRange(audio, rate).getStart() };
}

bool isTempoOf(double songBpm, const HeardTempo& tempo)
{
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
