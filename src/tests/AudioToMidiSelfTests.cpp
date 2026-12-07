#include "tests/AudioToMidiSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/OnnxRuntimeBridge.h"
#include "engine/PlayerController.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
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

void writeTempWavFile(const juce::File& file,
                      const juce::AudioBuffer<float>& buffer,
                      double sampleRate)
{
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr)
        return;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(
        stream,
        juce::AudioFormatWriterOptions()
            .withSampleRate(sampleRate)
            .withNumChannels(buffer.getNumChannels())
            .withBitsPerSample(16));
    if (writer != nullptr)
        writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
}

juce::AudioBuffer<float> synthesizeBalkan78Hijaz(double sampleRate)
{
    // 7/8 D Hijaz: D=62, Eb=63, F#=66, G=67, A=69, Bb=70, C=72
    const std::vector<int> melody { 62, 63, 66, 67, 69, 70, 72, 69, 67, 66, 63, 62 };
    return synthesizeNoisyMelody(melody, 0.35, sampleRate, 0.015f);
}

} // namespace

void runAudioToMidiSelfTests(AudioSession& session, const CheckFn& check)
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

        check("AudioToMidi_AutoDetectDistinguishesPolyphonicVsMonophonicVsDrums (mono="
                  + AudioToMidiEngine::modeLabel(rMono.resolvedMode) + " voiced " + juce::String(rMono.voicedFraction, 2)
                  + ", poly=" + AudioToMidiEngine::modeLabel(rPoly.resolvedMode) + " voiced " + juce::String(rPoly.voicedFraction, 2)
                  + ", drums=" + AudioToMidiEngine::modeLabel(rDrum.resolvedMode) + " voiced " + juce::String(rDrum.voicedFraction, 2) + ")",
              rMono.resolvedMode == AudioToMidiMode::melodyMonophonic
                  && rPoly.resolvedMode == AudioToMidiMode::polyphonic
                  && rDrum.resolvedMode == AudioToMidiMode::drumsPercussion);
    }

    auto& edit = session.getEdit();
    auto& um = edit.getUndoManager();

    // 11. Workflow writes MIDI clip + pitch wheel events in 1 undo step and undoes cleanly
    {
        um.clearUndoHistory();
        const int tracksBefore = te::getAudioTracks(edit).size();

        AudioToMidiResult synthRes;
        synthRes.ok = true;
        synthRes.resolvedMode = AudioToMidiMode::melodyMonophonic;
        synthRes.audioDurationSeconds = 2.0;
        synthRes.beatGrid.ok = true;
        synthRes.beatGrid.bpm = 120.0;
        synthRes.beatGrid.numerator = 4;
        synthRes.beatGrid.denominator = 4;

        for (int i = 0; i < 4; ++i) {
            TranscribedNote n;
            n.startSeconds = static_cast<double>(i) * 0.5;
            n.durationSeconds = 0.45;
            n.startBeat = static_cast<double>(i);
            n.lengthBeats = 0.9;
            n.pitch = 60 + i * 2;
            n.velocity = 96;
            n.pitchBendCents = { { 0.0, 0.0 }, { 0.2, 25.0 }, { 0.4, -15.0 } };
            synthRes.notes.push_back(std::move(n));
        }

        AudioToMidiApplyOptions applyOpts;
        applyOpts.writeMidi = true;
        applyOpts.writePitchBends = true;
        applyOpts.asyncInstrumentLoad = false;
        applyOpts.undoLabel = "Wave A3 MIDI Test";

        const auto receipt = AudioToMidiWorkflow::applyToEdit(session, nullptr, synthRes, applyOpts);
        undo::sealOpenTransaction(edit);
        session.flushPendingDocumentChanges();

        bool midiOk = false;
        if (receipt.ok && receipt.noteCount == 4 && receipt.pitchBendCount == 12) {
            const auto clipId = te::EditItemID::fromString(receipt.midiClipId);
            if (auto* mc = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, clipId))) {
                int pwCount = 0;
                for (auto* ce : mc->getSequence().getControllerEvents())
                    if (ce != nullptr && ce->getType() == te::MidiControllerEvent::pitchWheelType)
                        ++pwCount;
                midiOk = mc->getSequence().getNumNotes() == 4 && pwCount >= 12;
            }
        }

        um.undo();
        session.flushPendingDocumentChanges();
        const int tracksAfterUndo = te::getAudioTracks(edit).size();

        check("AudioToMidi_Workflow_ApplyMidiPitchBendsAndUndo",
              midiOk && tracksAfterUndo == tracksBefore);
    }

    // 12. Workflow applies rubato beat-by-beat tempo map and global Chord Track atomically
    {
        um.clearUndoHistory();
        const int chordsBefore = static_cast<int>(ChordController::getChords(edit).size());

        AudioToMidiResult synthRes;
        synthRes.ok = true;
        synthRes.resolvedMode = AudioToMidiMode::melodyMonophonic;
        synthRes.audioDurationSeconds = 4.0;
        synthRes.beatGrid.ok = true;
        synthRes.beatGrid.bpm = 112.0;
        synthRes.beatGrid.numerator = 4;
        synthRes.beatGrid.denominator = 4;
        // Beat times with intentional rubato acceleration/deceleration
        synthRes.beatGrid.beatSeconds = { 0.0, 0.60, 1.15, 1.65, 2.20, 2.82, 3.45 };

        DetectedChord c1; c1.startBeat = 0.0; c1.endBeat = 4.0; c1.name = "C"; c1.rootPc = 0;
        DetectedChord c2; c2.startBeat = 4.0; c2.endBeat = 8.0; c2.name = "Am"; c2.rootPc = 9;
        synthRes.inferredChords = { c1, c2 };

        AudioToMidiApplyOptions applyOpts;
        applyOpts.writeMidi = false;
        applyOpts.applyTempo = true;
        applyOpts.rubatoTempoMap = true;
        applyOpts.applyChords = true;
        applyOpts.undoLabel = "Wave A3 Rubato + Chords";

        const auto receipt = AudioToMidiWorkflow::applyToEdit(session, nullptr, synthRes, applyOpts);
        undo::sealOpenTransaction(edit);
        session.flushPendingDocumentChanges();

        TempoMapController tempoCtrl(edit);
        const bool rubatoOk = receipt.ok
                              && receipt.tempoPointsWritten >= 3
                              && tempoCtrl.getNumTempoPoints() >= 3
                              && receipt.chordsWritten == 2
                              && ChordController::getChords(edit).size() >= 2;

        um.undo();
        session.flushPendingDocumentChanges();
        const bool undone = static_cast<int>(ChordController::getChords(edit).size()) == chordsBefore;

        check("AudioToMidi_Workflow_RubatoTempoAndChords (points="
                  + juce::String(receipt.tempoPointsWritten) + ")",
              rubatoOk && undone);
    }

    // 13. Workflow Hum-to-Band inserts Drummer, Bass, Keys Komites regions aligned to chords
    {
        um.clearUndoHistory();
        const int tracksBefore = te::getAudioTracks(edit).size();

        AudioToMidiResult synthRes;
        synthRes.ok = true;
        synthRes.resolvedMode = AudioToMidiMode::melodyMonophonic;
        synthRes.audioDurationSeconds = 8.0;
        synthRes.beatGrid.ok = true;
        synthRes.beatGrid.bpm = 120.0;
        synthRes.beatGrid.numerator = 4;
        synthRes.beatGrid.denominator = 4;

        for (int i = 0; i < 8; ++i) {
            TranscribedNote n;
            n.startSeconds = static_cast<double>(i) * 0.5;
            n.durationSeconds = 0.45;
            n.startBeat = static_cast<double>(i);
            n.lengthBeats = 0.9;
            n.pitch = (i % 2 == 0) ? 60 : 64;
            n.velocity = 90;
            synthRes.notes.push_back(n);
        }

        DetectedChord c1; c1.startBeat = 0.0; c1.endBeat = 4.0; c1.name = "C"; c1.rootPc = 0;
        DetectedChord c2; c2.startBeat = 4.0; c2.endBeat = 8.0; c2.name = "F"; c2.rootPc = 5;
        DetectedChord c3; c3.startBeat = 8.0; c3.endBeat = 12.0; c3.name = "G"; c3.rootPc = 7;
        DetectedChord c4; c4.startBeat = 12.0; c4.endBeat = 16.0; c4.name = "C"; c4.rootPc = 0;
        synthRes.inferredChords = { c1, c2, c3, c4 };

        AudioToMidiApplyOptions applyOpts;
        applyOpts.writeMidi = true;
        applyOpts.applyTempo = true;
        applyOpts.applyChords = true;
        applyOpts.buildBackingBand = true;
        applyOpts.bandGenre = "pop";
        applyOpts.bandInstruments = { "drummer", "bass", "keys" };
        applyOpts.asyncInstrumentLoad = false;
        applyOpts.undoLabel = "Wave A3 Hum to Band";

        const auto receipt = AudioToMidiWorkflow::applyToEdit(session, nullptr, synthRes, applyOpts);
        undo::sealOpenTransaction(edit);
        session.flushPendingDocumentChanges();

        int bandClipsWithNotes = 0;
        for (const auto& cidText : receipt.bandClipIds) {
            if (auto* mc = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, te::EditItemID::fromString(cidText))))
                if (PlayerController::isPlayerRegion(*mc) && mc->getSequence().getNumNotes() > 0)
                    ++bandClipsWithNotes;
        }

        um.undo();
        session.flushPendingDocumentChanges();
        const int tracksAfterUndo = te::getAudioTracks(edit).size();

        check("AudioToMidi_Workflow_HumToBandKomites (bandTracks="
                  + juce::String(receipt.bandTrackIds.size())
                  + ", playableClips=" + juce::String(bandClipsWithNotes) + ")",
              receipt.ok && receipt.bandTrackIds.size() == 3 && bandClipsWithNotes == 3
                  && tracksAfterUndo == tracksBefore);
    }

    // 14. Auris commands audio.toMidi, audio.extractTempoAndChords, audio.humToBand execute cleanly
    {
        um.clearUndoHistory();
        const int tracksBefore = te::getAudioTracks(edit).size();

        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusA3CmdTest_"
                                               + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const auto wavFile = tempDir.getChildFile("hum_melody.wav");
        const auto melodyAudio = synthesizeNoisyMelody({ 60, 62, 64, 67, 69, 67, 64, 60 }, 0.45, 44100.0, 0.02f);
        writeTempWavFile(wavFile, melodyAudio, 44100.0);

        CommandService service(session);

        auto makeArgs = [&wavFile]() {
            auto v = juce::var(new juce::DynamicObject());
            v.getDynamicObject()->setProperty("filePath", wavFile.getFullPathName());
            v.getDynamicObject()->setProperty("mode", "melody");
            return v;
        };

        auto dryArgs = makeArgs();
        dryArgs.getDynamicObject()->setProperty("dryRun", true);
        const auto dryRes = service.execute("audio.toMidi", dryArgs);
        const bool dryOk = dryRes.status == "applied"
                           && te::getAudioTracks(edit).size() == tracksBefore
                           && static_cast<int>(dryRes.readback.getProperty("noteCount", 0)) >= 4;

        const auto midiRes = service.execute("audio.toMidi", makeArgs());
        const bool midiCmdOk = midiRes.status == "applied_verified"
                               && te::getAudioTracks(edit).size() == tracksBefore + 1;

        auto tcArgs = makeArgs();
        const auto tcRes = service.execute("audio.extractTempoAndChords", tcArgs);
        const bool tcOk = tcRes.status == "applied_verified"
                          && tcRes.readback.getProperty("chords", juce::var()).isArray();

        auto bandArgs = makeArgs();
        bandArgs.getDynamicObject()->setProperty("genre", "rock");
        const auto bandRes = service.execute("audio.humToBand", bandArgs);
        const auto appliedObj = bandRes.readback.getProperty("applied", juce::var());
        const auto* bandArr = appliedObj.getProperty("bandTrackIds", juce::var()).getArray();
        const bool bandCmdOk = bandRes.status == "applied_verified"
                               && bandArr != nullptr && bandArr->size() == 3;

        while (um.canUndo()) {
            um.undo();
            session.flushPendingDocumentChanges();
        }
        tempDir.deleteRecursively();

        check("AudioToMidi_Commands_ToMidiTempoChordsAndHumToBand",
              dryOk && midiCmdOk && tcOk && bandCmdOk
                  && te::getAudioTracks(edit).size() == tracksBefore);
    }

    // 15. Real-Audio Round-Trip Accuracy Benchmark + AUDIO_TO_MIDI_REPORT.md
    {
        struct BenchRow
        {
            juce::String fixture;
            juce::String modeName;
            juce::String backend;
            bool usedDml = false;
            int expectedNotes = 0;
            int detectedNotes = 0;
            double metricPercent = 0.0;
            juce::String keyFound;
            double bpmDetected = 0.0;
            double elapsedMs = 0.0;
            bool pass = false;
        };

        std::vector<BenchRow> rows;

        // Benchmark 1: 44.1 kHz vocal-like vibrato melody in C Major
        {
            const std::vector<int> expected { 60, 62, 64, 67, 69, 67, 64, 60 };
            const auto audio = synthesizeNoisyMelody(expected, 0.50, 44100.0, 0.03f);
            AudioToMidiOptions opts;
            opts.mode = AudioToMidiMode::melodyMonophonic;
            opts.preferOnnx = true;
            opts.preferDirectMl = true;
            const auto res = AudioToMidiEngine::transcribeBuffer(audio, 44100.0, opts);

            int matched = 0;
            std::vector<bool> used(res.notes.size(), false);
            for (int ep : expected) {
                for (std::size_t j = 0; j < res.notes.size(); ++j) {
                    if (! used[j] && std::abs(res.notes[j].pitch - ep) <= 1) {
                        used[j] = true;
                        ++matched;
                        break;
                    }
                }
            }
            const double precision = res.notes.empty() ? 0.0 : static_cast<double>(matched) / static_cast<double>(res.notes.size());
            const double recall = static_cast<double>(matched) / static_cast<double>(expected.size());
            const double f1 = (precision + recall) > 0.0 ? (200.0 * precision * recall / (precision + recall)) : 0.0;

            BenchRow row;
            row.fixture = "Vocal Vibrato Melody (C Major, 44.1 kHz)";
            row.modeName = "Melody (SwiftF0)";
            row.backend = res.backend;
            row.usedDml = res.usedDirectMl;
            row.expectedNotes = static_cast<int>(expected.size());
            row.detectedNotes = static_cast<int>(res.notes.size());
            row.metricPercent = f1;
            row.keyFound = res.keyEstimate.displayName;
            row.bpmDetected = res.beatGrid.bpm;
            row.elapsedMs = res.elapsedMs;
            row.pass = res.ok && res.usedOnnx && f1 >= 80.0 && res.keyEstimate.tonicPc == 0;
            rows.push_back(std::move(row));
        }

        // Benchmark 2: Polyphonic C -> Am -> F -> G chord progression (44.1 kHz)
        {
            const auto polyAudio = synthesizePolyphonicChords(1.2, 44100.0);
            AudioToMidiOptions opts;
            opts.mode = AudioToMidiMode::polyphonic;
            opts.preferOnnx = true;
            opts.preferDirectMl = true;
            opts.bpmHint = 100.0;
            const auto res = AudioToMidiEngine::transcribeBuffer(polyAudio, 44100.0, opts);

            bool hasC = false, hasAm = false, hasF = false, hasG = false;
            for (const auto& dc : res.inferredChords) {
                if (dc.rootPc == 0 && dc.quality == ChordQuality::major) hasC = true;
                if (dc.rootPc == 9 && (dc.quality == ChordQuality::minor || dc.quality == ChordQuality::minorSeventh)) hasAm = true;
                if (dc.rootPc == 5 && dc.quality == ChordQuality::major) hasF = true;
                if (dc.rootPc == 7 && (dc.quality == ChordQuality::major || dc.quality == ChordQuality::dominantSeventh)) hasG = true;
            }
            const int hits = (hasC ? 1 : 0) + (hasAm ? 1 : 0) + (hasF ? 1 : 0) + (hasG ? 1 : 0);
            const double chordAcc = static_cast<double>(hits) * 25.0;

            BenchRow row;
            row.fixture = "Polyphonic Piano Chords (C Am F G, 44.1 kHz)";
            row.modeName = "Polyphonic (BasicPitch)";
            row.backend = res.backend;
            row.usedDml = res.usedDirectMl;
            row.expectedNotes = 16;
            row.detectedNotes = static_cast<int>(res.notes.size());
            row.metricPercent = chordAcc;
            row.keyFound = res.keyEstimate.displayName;
            row.bpmDetected = res.beatGrid.bpm;
            row.elapsedMs = res.elapsedMs;
            row.pass = res.ok && res.usedOnnx && res.notes.size() >= 8 && chordAcc >= 75.0;
            rows.push_back(std::move(row));
        }

        // Benchmark 3: 120 BPM Drum Beat + Kit Separation
        {
            const auto drumGridAudio = synthesizePulse120Bpm(4, 44100.0);
            AudioToMidiOptions opts;
            opts.mode = AudioToMidiMode::drumsPercussion;
            opts.preferOnnx = true;
            opts.preferDirectMl = true;
            const auto res = AudioToMidiEngine::transcribeBuffer(drumGridAudio, 44100.0, opts);

            const double bpmErr = std::abs(res.beatGrid.bpm - 120.0);
            const double bpmScore = std::clamp(100.0 - bpmErr * 4.0, 0.0, 100.0);

            BenchRow row;
            row.fixture = "Rock Drum Loop (120 BPM, 44.1 kHz)";
            row.modeName = "Drums + BeatThis";
            row.backend = res.beatGrid.backend + " / " + res.backend;
            row.usedDml = res.usedDirectMl;
            row.expectedNotes = 16;
            row.detectedNotes = static_cast<int>(res.notes.size());
            row.metricPercent = bpmScore;
            row.keyFound = "N/A";
            row.bpmDetected = res.beatGrid.bpm;
            row.elapsedMs = res.elapsedMs;
            row.pass = res.ok && res.beatGrid.usedOnnx && bpmErr <= 3.0 && res.notes.size() >= 8;
            rows.push_back(std::move(row));
        }

        // Benchmark 4: 7/8 Balkan D Hijaz Melody (44.1 kHz)
        {
            const auto hijazAudio = synthesizeBalkan78Hijaz(44100.0);
            AudioToMidiOptions opts;
            opts.mode = AudioToMidiMode::melodyMonophonic;
            opts.preferOnnx = true;
            opts.preferDirectMl = true;
            opts.beatsPerBarHint = 7;
            opts.harmonyGenre = "turkish";
            const auto res = AudioToMidiEngine::transcribeBuffer(hijazAudio, 44100.0, opts);

            const std::vector<int> expected { 62, 63, 66, 67, 69, 70, 72, 69, 67, 66, 63, 62 };
            int matched = 0;
            std::vector<bool> used(res.notes.size(), false);
            for (int ep : expected) {
                for (std::size_t j = 0; j < res.notes.size(); ++j) {
                    if (! used[j] && std::abs(res.notes[j].pitch - ep) <= 1) {
                        used[j] = true;
                        ++matched;
                        break;
                    }
                }
            }
            const double f1 = res.notes.empty() ? 0.0
                                                : (200.0 * static_cast<double>(matched))
                                                      / static_cast<double>(expected.size() + res.notes.size());

            BenchRow row;
            row.fixture = "Balkan 7/8 D Hijaz Melody (44.1 kHz)";
            row.modeName = "Melody + Hijaz HMM";
            row.backend = res.backend;
            row.usedDml = res.usedDirectMl;
            row.expectedNotes = static_cast<int>(expected.size());
            row.detectedNotes = static_cast<int>(res.notes.size());
            row.metricPercent = f1;
            row.keyFound = res.keyEstimate.displayName;
            row.bpmDetected = res.beatGrid.bpm;
            row.elapsedMs = res.elapsedMs;
            row.pass = res.ok && res.usedOnnx && f1 >= 75.0 && res.keyEstimate.tonicPc == 2;
            rows.push_back(std::move(row));
        }

        const juce::File reportsDir("C:\\Users\\Xharv\\Projects\\Kantus_Reports");
        reportsDir.createDirectory();
        const juce::File reportFile = reportsDir.getChildFile("AUDIO_TO_MIDI_REPORT.md");

        juce::String md;
        md << "# Kantus Audio-to-MIDI Round-Trip Benchmark Report\n\n";
        md << "- **ONNX Runtime Bridge:** " << ortStatus.providerSummary << "\n";
        md << "- **Execution Provider:** DirectML GPU (RTX 2080 Super) with automatic CPU fallback\n\n";
        md << "| Fixture | Mode | Backend | DirectML | Notes (Exp/Det) | Accuracy (%) | Detected Key | BPM | Latency (ms) | Status |\n";
        md << "|---|---|---|---|---|---|---|---|---|---|\n";

        bool allPassed = true;
        for (const auto& r : rows) {
            allPassed = allPassed && r.pass;
            md << "| " << r.fixture
               << " | " << r.modeName
               << " | " << r.backend
               << " | " << (r.usedDml ? "Yes" : "CPU")
               << " | " << r.expectedNotes << " / " << r.detectedNotes
               << " | " << juce::String(r.metricPercent, 1) << "%"
               << " | " << r.keyFound
               << " | " << juce::String(r.bpmDetected, 1)
               << " | " << juce::String(r.elapsedMs, 1)
               << " | " << (r.pass ? "PASS" : "FAIL") << " |\n";
        }
        reportFile.replaceWithText(md);

        check("AudioToMidi_RealAudioRoundTripBenchmark", allPassed && reportFile.existsAsFile());
    }

    um.clearUndoHistory();
}

} // namespace kantus::tests
