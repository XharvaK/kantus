#include "dsp/SketchPreviewRender.h"

#include "engine/ComposeEngine.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus {

namespace {

constexpr double kPreviewTailSeconds = 0.5;
constexpr double kAttackSeconds = 0.005;
constexpr double kReleaseSeconds = 0.06;
constexpr double kDecaySeconds = 1.2;
constexpr double kClickSeconds = 0.03;
constexpr double kClickDecaySeconds = 0.008;
constexpr double kPeakCeiling = 0.891;

int midiNoteInRange(int pitchClass, int lowNote)
{
    const int normalized = ((pitchClass % 12) + 12) % 12;
    const int lowPc = ((lowNote % 12) + 12) % 12;
    return lowNote + ((normalized - lowPc + 12) % 12);
}

double midiNoteToHz(int midiNote)
{
    return 440.0 * std::pow(2.0, (static_cast<double>(midiNote) - 69.0) / 12.0);
}

void addTone(juce::AudioBuffer<float>& out, double outRate,
             double strikeSeconds, double endSeconds,
             double frequencyHz, double amplitude, bool bass)
{
    const int totalSamples = out.getNumSamples();
    const int numChannels = out.getNumChannels();
    if (totalSamples <= 0 || numChannels < 2 || outRate <= 0.0)
        return;

    const double noteEnd = std::max(endSeconds, strikeSeconds);
    const double releaseEnd = noteEnd + kReleaseSeconds;
    int startIndex = static_cast<int>(std::ceil(strikeSeconds * outRate - 1.0e-9));
    int endIndex = static_cast<int>(std::ceil(releaseEnd * outRate));
    startIndex = std::max(0, startIndex);
    endIndex = std::min(totalSamples, endIndex);
    if (startIndex >= endIndex)
        return;

    float* left = out.getWritePointer(0);
    float* right = out.getWritePointer(1);
    const double twoPi = juce::MathConstants<double>::twoPi;
    const double sustainedUntil = noteEnd - strikeSeconds;

    for (int i = startIndex; i < endIndex; ++i)
    {
        const double t = static_cast<double>(i) / outRate - strikeSeconds;
        if (t < 0.0)
            continue;
        if (t >= sustainedUntil + kReleaseSeconds)
            break;

        double env = std::min(1.0, t / kAttackSeconds) * std::exp(-t / kDecaySeconds);
        if (t > sustainedUntil)
            env *= std::max(0.0, 1.0 - (t - sustainedUntil) / kReleaseSeconds);
        if (env <= 0.0)
            continue;

        const double phase = twoPi * frequencyHz * t;
        double wave = 0.0;
        if (bass)
        {
            wave = std::sin(phase);
        }
        else
        {
            wave = std::sin(phase)
                   + 0.35 * std::exp(-t / 0.25) * std::sin(2.0 * phase)
                   + 0.12 * std::exp(-t / 0.12) * std::sin(3.0 * phase);
        }

        const float sample = static_cast<float>(amplitude * env * wave);
        left[i] += sample;
        right[i] += sample;
    }
}

void renderChord(juce::AudioBuffer<float>& out, double outRate,
                 const AudioToMidiResult& result, double startSeconds, double endSeconds,
                 const ComposeEngine::Chord& chord)
{
    if (endSeconds <= startSeconds || outRate <= 0.0)
        return;

    const auto& grid = result.beatGrid;
    std::vector<double> strikes;
    strikes.push_back(startSeconds);
    for (double downbeat : grid.downbeatSeconds)
    {
        if (std::isfinite(downbeat) && downbeat > startSeconds + 1.0e-6 && downbeat < endSeconds - 1.0e-6)
            strikes.push_back(downbeat);
    }
    std::sort(strikes.begin(), strikes.end());
    strikes.erase(std::unique(strikes.begin(), strikes.end(),
                              [](double a, double b) { return std::abs(a - b) < 1.0e-9; }),
                  strikes.end());

    const int bassPc = chord.bassPc >= 0 ? chord.bassPc : chord.rootPc;
    const int bassMidi = midiNoteInRange(bassPc, 40);
    std::vector<int> toneMidi;
    for (int interval : chord.intervals)
        toneMidi.push_back(midiNoteInRange(chord.rootPc + interval, 52));

    for (std::size_t s = 0; s < strikes.size(); ++s)
    {
        const double strike = strikes[s];
        const double noteEnd = (s + 1 < strikes.size()) ? strikes[s + 1] : endSeconds;
        addTone(out, outRate, strike, noteEnd, midiNoteToHz(bassMidi), 0.12, true);
        for (int midi : toneMidi)
            addTone(out, outRate, strike, noteEnd, midiNoteToHz(midi), 0.10, false);
    }
}

bool isDownbeatAt(const BeatGridAnalysis& grid, double beatSeconds)
{
    if (!grid.downbeatSeconds.empty())
    {
        for (double downbeat : grid.downbeatSeconds)
            if (std::abs(downbeat - beatSeconds) <= 1.0e-4)
                return true;
        return false;
    }

    const double bpm = (std::isfinite(grid.bpm) && grid.bpm > 20.0) ? grid.bpm : 120.0;
    const int numerator = std::max(1, grid.numerator);
    const double barSeconds = 60.0 / bpm * static_cast<double>(numerator);
    const double first = std::isfinite(grid.firstDownbeatSeconds) ? grid.firstDownbeatSeconds : 0.0;
    if (barSeconds <= 0.0)
        return false;
    const double bars = (beatSeconds - first) / barSeconds;
    return std::abs(bars - std::round(bars)) <= 1.0e-4;
}

void addClickBurst(juce::AudioBuffer<float>& out, double outRate, double atSeconds, bool downbeat)
{
    const int totalSamples = out.getNumSamples();
    if (totalSamples <= 0 || out.getNumChannels() < 2 || outRate <= 0.0)
        return;
    if (!std::isfinite(atSeconds) || atSeconds < -1.0e-6)
        return;

    const double start = std::max(0.0, atSeconds);
    int startIndex = static_cast<int>(std::ceil(start * outRate - 1.0e-9));
    int endIndex = static_cast<int>(std::ceil((start + kClickSeconds) * outRate));
    startIndex = std::max(0, startIndex);
    endIndex = std::min(totalSamples, endIndex);
    if (startIndex >= endIndex)
        return;

    const double amplitude = downbeat ? 0.30 : 0.18;
    const double frequency = downbeat ? 1500.0 : 1000.0;
    const double twoPi = juce::MathConstants<double>::twoPi;
    float* left = out.getWritePointer(0);
    float* right = out.getWritePointer(1);

    for (int i = startIndex; i < endIndex; ++i)
    {
        const double t = static_cast<double>(i) / outRate - start;
        if (t < 0.0 || t >= kClickSeconds)
            continue;
        const float sample = static_cast<float>(amplitude * std::exp(-t / kClickDecaySeconds)
                                                * std::sin(twoPi * frequency * t));
        left[i] += sample;
        right[i] += sample;
    }
}

} // namespace

juce::AudioBuffer<float> renderSketchPreview(const juce::AudioBuffer<float>& hum,
                                             double humRate,
                                             const AudioToMidiResult& result,
                                             double outRate)
{
    if (!std::isfinite(outRate) || outRate <= 0.0)
        return juce::AudioBuffer<float>(2, 0);

    const int humSamples = hum.getNumSamples();
    const int humChannels = hum.getNumChannels();
    int humOutputSamples = 0;
    if (humSamples > 0 && std::isfinite(humRate) && humRate > 0.0)
        humOutputSamples = static_cast<int>(std::llround(static_cast<double>(humSamples) * outRate / humRate));

    const int totalSamples = std::max(
        0, static_cast<int>(std::llround(static_cast<double>(std::max(0, humSamples))
                                         * (humRate > 0.0 ? outRate / humRate : 0.0)
                                         + kPreviewTailSeconds * outRate)));
    juce::AudioBuffer<float> out(2, totalSamples);
    out.clear();
    if (totalSamples <= 0)
        return out;

    // Hum: resample each channel with Lagrange interpolation, mono to both channels, gain 1.
    if (humChannels > 0 && humSamples > 0 && std::isfinite(humRate) && humRate > 0.0
        && humOutputSamples > 0)
    {
        humOutputSamples = std::min(humOutputSamples, totalSamples);
        const double speedRatio = humRate / outRate;
        for (int channel = 0; channel < 2; ++channel)
        {
            const int sourceChannel = humChannels == 1 ? 0 : std::min(channel, humChannels - 1);
            juce::LagrangeInterpolator interpolator;
            interpolator.reset();
            interpolator.process(speedRatio,
                                 hum.getReadPointer(sourceChannel),
                                 out.getWritePointer(channel),
                                 humOutputSamples,
                                 humSamples,
                                 0);
        }
    }

    // Chords: electric piano voicing with a bass note, restruck at downbeats inside the span.
    for (const auto& detected : result.inferredChords)
    {
        const auto chord = ComposeEngine::parseChordSymbol(detected.name);
        if (!chord.has_value() || chord->noChord)
            continue;

        const double startSeconds = AudioToMidiEngine::quarterBeatsToSeconds(detected.startBeat,
                                                                            result.beatGrid);
        const double endSeconds = AudioToMidiEngine::quarterBeatsToSeconds(detected.endBeat,
                                                                          result.beatGrid);
        if (!std::isfinite(startSeconds) || !std::isfinite(endSeconds)
            || endSeconds <= startSeconds || startSeconds >= static_cast<double>(totalSamples) / outRate)
            continue;

        renderChord(out, outRate, result, startSeconds, endSeconds, *chord);
    }

    // Click: 30 ms bursts on every beat inside the output buffer.
    const auto& grid = result.beatGrid;
    const double bufferSeconds = static_cast<double>(totalSamples) / outRate;
    std::vector<double> beatTimes;
    if (!grid.beatSeconds.empty())
    {
        for (double beat : grid.beatSeconds)
            if (std::isfinite(beat) && beat >= 0.0 && beat < bufferSeconds)
                beatTimes.push_back(beat);
    }
    else
    {
        const double bpm = (std::isfinite(grid.bpm) && grid.bpm > 20.0) ? grid.bpm : 120.0;
        const double secondsPerBeat = 60.0 / bpm;
        const double first = std::isfinite(grid.firstDownbeatSeconds) ? grid.firstDownbeatSeconds : 0.0;
        if (secondsPerBeat > 0.0)
        {
            const int backSteps = static_cast<int>(std::floor(std::max(0.0, first) / secondsPerBeat + 1.0e-9));
            const int forwardSteps = static_cast<int>(
                std::ceil(std::max(0.0, bufferSeconds - first) / secondsPerBeat + 1.0e-9)) + 1;
            for (int k = -backSteps; k <= forwardSteps; ++k)
            {
                const double beat = first + static_cast<double>(k) * secondsPerBeat;
                if (std::isfinite(beat) && beat >= -1.0e-6 && beat < bufferSeconds)
                    beatTimes.push_back(std::max(0.0, beat));
            }
        }
    }

    for (double beat : beatTimes)
        addClickBurst(out, outRate, beat, isDownbeatAt(grid, beat));

    // Level: scale the whole preview down so a hot result peaks at -1 dBFS.
    double peak = 0.0;
    for (int channel = 0; channel < out.getNumChannels(); ++channel)
        peak = std::max(peak, static_cast<double>(out.getMagnitude(channel, 0, totalSamples)));
    if (peak > kPeakCeiling)
        out.applyGain(static_cast<float>(kPeakCeiling / peak));

    return out;
}

} // namespace kantus
