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

juce::AudioBuffer<float> synthesizePolyphonicChords(double chordSec, double sampleRate)
{
    // C major (48,60,64,67) -> Am (45,57,60,64) -> F major (53,60,65,69) -> G major (55,59,62,67)
    const std::vector<std::vector<int>> prog {
        { 48, 60, 64, 67 },
        { 45, 57, 60, 64 },
        { 53, 60, 65, 69 },
        { 55, 59, 62, 67 }
    };
    const int totalSamples = static_cast<int>(std::llround(static_cast<double>(prog.size()) * chordSec * sampleRate));
    juce::AudioBuffer<float> buf(1, totalSamples);
    buf.clear();
    float* dst = buf.getWritePointer(0);

    for (std::size_t c = 0; c < prog.size(); ++c) {
        const int s0 = static_cast<int>(std::llround(static_cast<double>(c) * chordSec * sampleRate));
        const int s1 = static_cast<int>(std::llround(static_cast<double>(c + 1) * chordSec * sampleRate));
        for (int midi : prog[c]) {
            const double hz = 440.0 * std::pow(2.0, (static_cast<double>(midi) - 69.0) / 12.0);
            double phase = 0.0;
            for (int s = s0; s < std::min(s1, totalSamples); ++s) {
                const double t = static_cast<double>(s - s0) / sampleRate;
                const double env = std::min(1.0, t / 0.020) * std::exp(-t * 1.15);
                const double wave = 0.24 * std::sin(phase) + 0.08 * std::sin(2.0 * phase) + 0.03 * std::sin(3.0 * phase);
                phase += juce::MathConstants<double>::twoPi * hz / sampleRate;
                dst[s] += static_cast<float>(wave * env);
            }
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

    // 6. Basic Pitch ONNX polyphonic transcription (C -> Am -> F -> G)
    {
        const auto polyAudio = synthesizePolyphonicChords(1.2, 48000.0);
        AudioToMidiOptions opts;
        opts.mode = AudioToMidiMode::polyphonic;
        opts.preferOnnx = true;
        opts.preferDirectMl = true;
        opts.bpmHint = 100.0;

        const auto res = AudioToMidiEngine::transcribeBuffer(polyAudio, 48000.0, opts);
        bool hasC = false, hasAm = false, hasF = false, hasG = false;
        juce::String chordSummary;
        for (const auto& dc : res.inferredChords) {
            chordSummary << dc.name << " ";
            if (dc.rootPc == 0 && dc.quality == ChordQuality::major) hasC = true;
            if (dc.rootPc == 9 && (dc.quality == ChordQuality::minor || dc.quality == ChordQuality::minorSeventh)) hasAm = true;
            if (dc.rootPc == 5 && dc.quality == ChordQuality::major) hasF = true;
            if (dc.rootPc == 7 && (dc.quality == ChordQuality::major || dc.quality == ChordQuality::dominantSeventh)) hasG = true;
        }
        const int chordHits = (hasC ? 1 : 0) + (hasAm ? 1 : 0) + (hasF ? 1 : 0) + (hasG ? 1 : 0);

        check("AudioToMidi_BasicPitchOnnxTranscribesPolyphonicTriads (usedOnnx="
                  + juce::String(res.usedOnnx ? "yes" : "no")
                  + ", dml=" + juce::String(res.usedDirectMl ? "yes" : "no")
                  + ", notes=" + juce::String(static_cast<int>(res.notes.size()))
                  + ", chords=[" + chordSummary.trim() + "], backend=" + res.backend + ")",
              res.ok && res.usedOnnx && res.notes.size() >= 8 && chordHits >= 3);
    }

    // 7. Native polyphonic DSP harmonic-comb fallback transcribes C major triad
    {
        const auto polyAudio = synthesizePolyphonicChords(1.2, 48000.0);
        AudioToMidiOptions opts;
        opts.mode = AudioToMidiMode::polyphonic;
        opts.preferOnnx = false;

        const auto res = AudioToMidiEngine::transcribeBuffer(polyAudio, 48000.0, opts);
        bool hasPc0 = false, hasPc4 = false, hasPc7 = false;
        for (const auto& n : res.notes) {
            if (n.startSeconds < 1.1) {
                const int pc = ((n.pitch % 12) + 12) % 12;
                if (pc == 0) hasPc0 = true;
                if (pc == 4) hasPc4 = true;
                if (pc == 7) hasPc7 = true;
            }
        }
        check("AudioToMidi_PolyphonicDspFallbackTranscribesTriad (notes="
                  + juce::String(static_cast<int>(res.notes.size())) + ")",
              res.ok && ! res.usedOnnx && hasPc0 && hasPc4 && hasPc7);
    }

    // 8. HumHarmonizer detects C Major and emits non-empty diatonic chords
    {
        std::vector<TranscribedNote> melody;
        const std::vector<int> pitches { 60, 62, 64, 65, 67, 69, 71, 72, 69, 65, 67, 64, 62, 60 };
        for (std::size_t i = 0; i < pitches.size(); ++i) {
            TranscribedNote tn;
            tn.startBeat = static_cast<double>(i);
            tn.lengthBeats = 1.0;
            tn.pitch = pitches[i];
            tn.confidence = 0.9;
            melody.push_back(tn);
        }
        KeyEstimate key;
        const auto chords = HumHarmonizer::harmonize(melody, 16.0, { 4.0, 1.0, "pop", 0.6 }, &key);
        bool allNamed = ! chords.empty();
        for (const auto& c : chords)
            allNamed = allNamed && c.name.isNotEmpty();

        check("AudioToMidi_HumHarmonizerDetectsKeyAndHarmonizesMelody (key=" + key.displayName
                  + ", chords=" + juce::String(static_cast<int>(chords.size())) + ")",
              key.tonicPc == 0 && key.modeName == "Major" && chords.size() >= 2 && allNamed);
    }

    // 9. HumHarmonizer supports odd meter 7/8 and Turkish Hijaz mode
    {
        std::vector<TranscribedNote> hijaz;
        // D Hijaz (D=2, Eb=3, F#=6, G=7, A=9, Bb=10, C=0, D=2) over 7/8 (3.5 beats/bar)
        const std::vector<int> pitches { 62, 63, 66, 67, 69, 70, 72, 74, 69, 67, 66, 63, 62, 62 };
        for (std::size_t i = 0; i < pitches.size(); ++i) {
            TranscribedNote tn;
            tn.startBeat = static_cast<double>(i);
            tn.lengthBeats = 1.0;
            tn.pitch = pitches[i];
            tn.confidence = 0.92;
            hijaz.push_back(tn);
        }
        KeyEstimate key;
        const auto chords = HumHarmonizer::harmonize(hijaz, 14.0, { 3.5, 1.0, "turkish", 0.5 }, &key);
        check("AudioToMidi_HumHarmonizerDetectsHijazModeAndOddMeter (key=" + key.displayName
                  + ", chords=" + juce::String(static_cast<int>(chords.size())) + ")",
              key.tonicPc == 2 && key.modeName == "Hijaz" && ! chords.empty());
    }

    // 10. AutoDetect distinguishes monophonic melody vs polyphonic chords vs drums
    {
        AudioToMidiOptions autoOpts;
        autoOpts.mode = AudioToMidiMode::autoDetect;
        autoOpts.preferOnnx = false;

        const auto monoAudio = synthesizeNoisyMelody({ 60, 64, 67, 72 }, 0.55, 48000.0, 0.01f);
        const auto polyAudio = synthesizePolyphonicChords(1.0, 48000.0);
        const auto drumAudio = synthesizeSeparatedDrums(48000.0);

        const auto rMono = AudioToMidiEngine::transcribeBuffer(monoAudio, 48000.0, autoOpts);
        const auto rPoly = AudioToMidiEngine::transcribeBuffer(polyAudio, 48000.0, autoOpts);
        const auto rDrum = AudioToMidiEngine::transcribeBuffer(drumAudio, 48000.0, autoOpts);

        check("AudioToMidi_AutoDetectDistinguishesPolyphonicVsMonophonicVsDrums",
              rMono.resolvedMode == AudioToMidiMode::melodyMonophonic
                  && rPoly.resolvedMode == AudioToMidiMode::polyphonic
                  && rDrum.resolvedMode == AudioToMidiMode::drumsPercussion);
    }
}

} // namespace kantus::tests
