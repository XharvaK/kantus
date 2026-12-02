#include "tests/AudioToMidiSelfTests.h"

#include "engine/AudioToMidiEngine.h"
#include "engine/OnnxRuntimeBridge.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <vector>

namespace kantus::tests {

namespace {

juce::AudioBuffer<float> synthesizeNoisyMelody(const std::vector<int>& midiPitches,
                                               double noteSec,
                                               double sampleRate,
                                               float noiseAmp)
{
    const int totalSamples = static_cast<int>(std::llround(static_cast<double>(midiPitches.size()) * noteSec * sampleRate));
    juce::AudioBuffer<float> buf(1, totalSamples);
    buf.clear();

    double phase = 0.0;
    juce::Random rng(2026);
    float* dst = buf.getWritePointer(0);

    for (std::size_t n = 0; n < midiPitches.size(); ++n) {
        const double baseHz = 440.0 * std::pow(2.0, (static_cast<double>(midiPitches[n]) - 69.0) / 12.0);
        const int s0 = static_cast<int>(std::llround(static_cast<double>(n) * noteSec * sampleRate));
        const int s1 = static_cast<int>(std::llround(static_cast<double>(n + 1) * noteSec * sampleRate));
        const int segLen = std::max(1, s1 - s0);
        for (int s = s0; s < std::min(s1, totalSamples); ++s) {
            const double t = static_cast<double>(s - s0) / sampleRate;
            const double env = std::min(1.0, t / 0.025) * std::min(1.0, (noteSec - t) / 0.025);
            const double vib = 1.0 + 0.004 * std::sin(juce::MathConstants<double>::twoPi * 5.2 * t);
            const double sample = 0.45 * std::sin(phase) + 0.14 * std::sin(2.0 * phase) + 0.07 * std::sin(3.0 * phase);
            phase += juce::MathConstants<double>::twoPi * (baseHz * vib) / sampleRate;
            const float noise = (rng.nextFloat() * 2.0f - 1.0f) * noiseAmp;
            dst[s] = static_cast<float>(sample * env) + noise;
            juce::ignoreUnused(segLen);
        }
    }

    return buf;
}

juce::AudioBuffer<float> synthesizePulse120Bpm(int bars, double sampleRate)
{
    const double spb = 0.5; // 120 BPM
    const double totalSec = static_cast<double>(bars * 4) * spb;
    const int totalSamples = static_cast<int>(std::llround(totalSec * sampleRate));
    juce::AudioBuffer<float> buf(1, totalSamples);
    buf.clear();

    float* dst = buf.getWritePointer(0);
    juce::Random rng(77);

    const int totalSteps = bars * 8; // eighth notes
    for (int step = 0; step < totalSteps; ++step) {
        const double t0 = static_cast<double>(step) * 0.25;
        const int s0 = static_cast<int>(std::llround(t0 * sampleRate));
        const bool isDownbeat = (step % 8 == 0);
        const bool isBeat = (step % 2 == 0);
        const bool isSnare = (step % 8 == 2 || step % 8 == 6);

        // Closed hat on every eighth
        for (int k = 0; k < static_cast<int>(0.045 * sampleRate) && s0 + k < totalSamples; ++k) {
            const float dt = static_cast<float>(k) / static_cast<float>(sampleRate);
            const float env = std::exp(-dt * 65.0f);
            dst[s0 + k] += (rng.nextFloat() * 2.0f - 1.0f) * 0.12f * env;
        }

        if (isBeat && ! isSnare) {
            double phase = 0.0;
            for (int k = 0; k < static_cast<int>(0.18 * sampleRate) && s0 + k < totalSamples; ++k) {
                const double dt = static_cast<double>(k) / sampleRate;
                const double freq = 52.0 + 95.0 * std::exp(-dt * 38.0);
                phase += juce::MathConstants<double>::twoPi * freq / sampleRate;
                const float gain = isDownbeat ? 0.85f : 0.65f;
                dst[s0 + k] += static_cast<float>(std::sin(phase) * std::exp(-dt * 14.0)) * gain;
            }
        }

        if (isSnare) {
            for (int k = 0; k < static_cast<int>(0.14 * sampleRate) && s0 + k < totalSamples; ++k) {
                const double dt = static_cast<double>(k) / sampleRate;
                const float tone = static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * 190.0 * dt)
                                                      * std::exp(-dt * 24.0)) * 0.4f;
                const float body = (rng.nextFloat() * 2.0f - 1.0f) * static_cast<float>(std::exp(-dt * 20.0)) * 0.45f;
                dst[s0 + k] += tone + body;
            }
        }
    }

    return buf;
}

juce::AudioBuffer<float> synthesizeSeparatedDrums(double sampleRate)
{
    const int totalSamples = static_cast<int>(std::llround(2.4 * sampleRate));
    juce::AudioBuffer<float> buf(1, totalSamples);
    buf.clear();
    float* dst = buf.getWritePointer(0);
    juce::Random rng(99);

    // Hit 1 @ 0.20s: Kick (low 55 Hz sine drop)
    {
        const int s0 = static_cast<int>(0.20 * sampleRate);
        double phase = 0.0;
        for (int k = 0; k < static_cast<int>(0.18 * sampleRate); ++k) {
            const double dt = static_cast<double>(k) / sampleRate;
            const double f = 52.0 + 70.0 * std::exp(-dt * 42.0);
            phase += juce::MathConstants<double>::twoPi * f / sampleRate;
            dst[s0 + k] += static_cast<float>(std::sin(phase) * std::exp(-dt * 14.0)) * 0.85f;
        }
    }

    // Hit 2 @ 0.80s: Snare (190 Hz body + warm low-passed snare wire noise)
    {
        const int s0 = static_cast<int>(0.80 * sampleRate);
        float lpNoise = 0.0f;
        for (int k = 0; k < static_cast<int>(0.16 * sampleRate); ++k) {
            const double dt = static_cast<double>(k) / sampleRate;
            const float tone = static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * 195.0 * dt)
                                                  + 0.4 * std::sin(juce::MathConstants<double>::twoPi * 410.0 * dt))
                               * 0.40f;
            const float w = rng.nextFloat() * 2.0f - 1.0f;
            lpNoise = 0.72f * lpNoise + 0.28f * w;
            dst[s0 + k] += (tone + lpNoise * 0.55f) * static_cast<float>(std::exp(-dt * 20.0));
        }
    }

    // Hit 3 @ 1.40s: Closed Hi-Hat (highpass diff noise burst)
    {
        const int s0 = static_cast<int>(1.40 * sampleRate);
        float prev = 0.0f;
        float prev2 = 0.0f;
        for (int k = 0; k < static_cast<int>(0.055 * sampleRate); ++k) {
            const double dt = static_cast<double>(k) / sampleRate;
            const float w = rng.nextFloat() * 2.0f - 1.0f;
            const float hp = w - 2.0f * prev + prev2;
            prev2 = prev;
            prev = w;
            dst[s0 + k] += hp * 0.25f * static_cast<float>(std::exp(-dt * 65.0));
        }
    }

    return buf;
}

} // namespace

void runAudioToMidiSelfTests(const CheckFn& check)
{
    const auto ortStatus = OnnxRuntimeBridge::shared().status();

    // 1. ONNX bridge & models inventory
    check("AudioToMidi_OnnxBridgeLoadsAndDetectsModels (" + ortStatus.providerSummary + ")",
          ortStatus.compiledWithOnnx && ortStatus.dllLoaded
              && ortStatus.hasSwiftF0 && ortStatus.hasBasicPitch && ortStatus.hasBeatThis);

    // 2. SwiftF0 ONNX noisy melody transcription (C3=60, E3=64, G3=67, C4=72)
    {
        const std::vector<int> expected { 60, 64, 67, 72 };
        const auto audio = synthesizeNoisyMelody(expected, 0.55, 48000.0, 0.055f);
        AudioToMidiOptions opts;
        opts.mode = AudioToMidiMode::melodyMonophonic;
        opts.preferOnnx = true;
        opts.preferDirectMl = true;

        const auto res = AudioToMidiEngine::transcribeBuffer(audio, 48000.0, opts);
        bool pitchesOk = res.notes.size() == expected.size();
        for (std::size_t i = 0; pitchesOk && i < expected.size(); ++i)
            pitchesOk = std::abs(res.notes[i].pitch - expected[i]) <= 1;

        check("AudioToMidi_SwiftF0OnnxTranscribesNoisyMelody (usedOnnx="
                  + juce::String(res.usedOnnx ? "yes" : "no")
                  + ", dml=" + juce::String(res.usedDirectMl ? "yes" : "no")
                  + ", notes=" + juce::String(static_cast<int>(res.notes.size()))
                  + ", backend=" + res.backend + ")",
              res.ok && res.usedOnnx && pitchesOk);
    }

    // 3. Native DSP YIN fallback transcribes melody cleanly with preferOnnx=false
    {
        const std::vector<int> expected { 60, 64, 67, 72 };
        const auto audio = synthesizeNoisyMelody(expected, 0.55, 48000.0, 0.02f);
        AudioToMidiOptions opts;
        opts.mode = AudioToMidiMode::melodyMonophonic;
        opts.preferOnnx = false;

        const auto res = AudioToMidiEngine::transcribeBuffer(audio, 48000.0, opts);
        bool pitchesOk = res.notes.size() == expected.size();
        for (std::size_t i = 0; pitchesOk && i < expected.size(); ++i)
            pitchesOk = std::abs(res.notes[i].pitch - expected[i]) <= 1;

        check("AudioToMidi_NativeDspFallbackTranscribesMelody (notes="
                  + juce::String(static_cast<int>(res.notes.size()))
                  + ", backend=" + res.backend + ")",
              res.ok && ! res.usedOnnx && pitchesOk);
    }

    // 4. Beat This! Small ONNX detects 120 BPM beat & downbeat grid
    {
        const auto pulse = synthesizePulse120Bpm(4, 48000.0);
        AudioToMidiOptions opts;
        opts.preferOnnx = true;
        opts.preferDirectMl = true;

        const auto grid = AudioToMidiEngine::analyseBeatGrid(pulse, 48000.0, opts);
        const bool bpmOk = grid.bpm >= 117.0 && grid.bpm <= 123.0;
        check("AudioToMidi_BeatThisOnnxDetects120BpmGrid (usedOnnx="
                  + juce::String(grid.usedOnnx ? "yes" : "no")
                  + ", dml=" + juce::String(grid.usedDirectMl ? "yes" : "no")
                  + ", bpm=" + juce::String(grid.bpm, 1)
                  + ", beats=" + juce::String(static_cast<int>(grid.beatSeconds.size()))
                  + ", backend=" + grid.backend + ")",
              grid.ok && grid.usedOnnx && bpmOk && grid.beatSeconds.size() >= 8);
    }

    // 5. Drum 4-band transient classifier distinguishes Kick (36), Snare (38), Hi-Hat (42)
    {
        const auto drums = synthesizeSeparatedDrums(48000.0);
        AudioToMidiOptions opts;
        opts.mode = AudioToMidiMode::drumsPercussion;
        opts.preferOnnx = false;

        const auto res = AudioToMidiEngine::transcribeBuffer(drums, 48000.0, opts);
        bool hitsOk = res.notes.size() >= 3
                      && res.notes[0].pitch == 36
                      && res.notes[1].pitch == 38
                      && (res.notes[2].pitch == 42 || res.notes[2].pitch == 46);
        juce::String summary;
        for (const auto& n : res.notes)
            summary << juce::String(n.pitch) << " ";
        check("AudioToMidi_DrumTransientClassifierMapsKickSnareHat (pitches=" + summary.trim() + ")",
              res.ok && hitsOk);
    }
}

} // namespace kantus::tests
