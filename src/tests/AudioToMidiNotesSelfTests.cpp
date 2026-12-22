#include "tests/AudioToMidiNotesSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiBenchmark.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/UndoScope.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus::tests {

namespace {

constexpr double kFrameRate = 62.5; // SwiftF0: 16 kHz, hop 256

double midiToHz(double midi)
{
    return 440.0 * std::pow(2.0, (midi - 69.0) / 12.0);
}

/** A pitch track by hand: (seconds, midi, level) segments, one frame every 16 ms. */
struct FrameSegment { double seconds; double midi; double rms; };

std::vector<PitchFrame> framesFrom(const std::vector<FrameSegment>& segments,
                                   double vibratoCents = 0.0,
                                   double vibratoHz = 5.5)
{
    std::vector<PitchFrame> frames;
    double t = 0.0;
    for (const auto& seg : segments) {
        const auto count = static_cast<int>(std::lround(seg.seconds * kFrameRate));
        for (int i = 0; i < count; ++i) {
            PitchFrame f;
            f.timeSeconds = t;
            const double local = static_cast<double>(i) / kFrameRate;
            const double cents = vibratoCents * std::sin(juce::MathConstants<double>::twoPi * vibratoHz * local);
            f.hz = seg.midi > 0.0 ? midiToHz(seg.midi + cents / 100.0) : 0.0;
            f.confidence = seg.midi > 0.0 ? 0.92 : 0.05;
            f.rms = seg.rms;
            frames.push_back(f);
            t += 1.0 / kFrameRate;
        }
    }
    return frames;
}

juce::AudioBuffer<float> synthHum(const std::vector<int>& pitches, double noteSec, double sampleRate,
                                  float amplitude, double vibratoCents)
{
    const double gap = 0.05;
    const int total = static_cast<int>(sampleRate * (0.3 + static_cast<double>(pitches.size()) * (noteSec + gap)));
    juce::AudioBuffer<float> buf(1, total);
    buf.clear();
    auto* dst = buf.getWritePointer(0);
    double phase = 0.0;
    for (std::size_t n = 0; n < pitches.size(); ++n) {
        const int s0 = static_cast<int>(sampleRate * (0.15 + static_cast<double>(n) * (noteSec + gap)));
        const int len = static_cast<int>(sampleRate * noteSec);
        for (int k = 0; k < len && s0 + k < total; ++k) {
            const double t = static_cast<double>(k) / sampleRate;
            const double cents = vibratoCents * std::sin(juce::MathConstants<double>::twoPi * 5.5 * t);
            phase += juce::MathConstants<double>::twoPi * midiToHz(pitches[n] + cents / 100.0) / sampleRate;
            const double env = std::min(1.0, t / 0.02) * std::min(1.0, (noteSec - t) / 0.03);
            dst[s0 + k] = static_cast<float>(amplitude * env
                                             * (std::sin(phase) + 0.4 * std::sin(2.0 * phase) + 0.15 * std::sin(3.0 * phase)));
        }
    }
    return buf;
}

juce::String pitchList(const std::vector<TranscribedNote>& notes)
{
    juce::StringArray parts;
    for (const auto& n : notes)
        parts.add(juce::String(n.pitch) + "@" + juce::String(n.startSeconds, 2));
    return parts.joinIntoString(" ");
}

} // namespace

void runAudioToMidiNotesSelfTests(AudioSession& session, const CheckFn& check)
{
    AudioToMidiOptions melody;
    melody.mode = AudioToMidiMode::melodyMonophonic;

    // 1. The segmenter keeps a note with wide vibrato as one note.
    {
        const auto frames = framesFrom({ { 0.2, 0.0, 0.0005 }, { 1.4, 60.0, 0.1 }, { 0.2, 0.0, 0.0005 } }, 70.0);
        const auto notes = AudioToMidiEngine::segmentMonophonicNotes(frames, {}, melody);
        check("A2M-S2 vibrato of +/-70 cents stays one note (" + pitchList(notes) + ")",
              notes.size() == 1 && notes[0].pitch == 60);
    }

    // 2. A legato change of pitch splits at the change, close to where it happens.
    {
        auto frames = framesFrom({ { 0.2, 0.0, 0.0005 }, { 0.6, 60.0, 0.1 }, { 0.6, 62.0, 0.1 }, { 0.2, 0.0, 0.0005 } }, 20.0);
        const auto notes = AudioToMidiEngine::segmentMonophonicNotes(frames, {}, melody);
        const bool ok = notes.size() == 2 && notes[0].pitch == 60 && notes[1].pitch == 62
                        && std::abs(notes[1].startSeconds - 0.8) < 0.05;
        check("A2M-S2 legato 60 -> 62 splits at the change (" + pitchList(notes) + ")", ok);
    }

    // 3. One pitch sung twice with a short level dip between ("la la") becomes two notes.
    {
        const auto frames = framesFrom({ { 0.2, 0.0, 0.0005 }, { 0.5, 64.0, 0.1 }, { 0.05, 64.0, 0.012 },
                                         { 0.5, 64.0, 0.1 }, { 0.2, 0.0, 0.0005 } });
        const auto notes = AudioToMidiEngine::segmentMonophonicNotes(frames, {}, melody);
        check("A2M-S2 repeated same-pitch notes split at the level dip (" + pitchList(notes) + ")",
              notes.size() == 2 && notes[0].pitch == 64 && notes[1].pitch == 64);
    }

    // 4. A scoop from a semitone below is absorbed into the target note.
    {
        const auto frames = framesFrom({ { 0.2, 0.0, 0.0005 }, { 0.06, 66.0, 0.08 }, { 0.8, 67.0, 0.1 }, { 0.2, 0.0, 0.0005 } });
        const auto notes = AudioToMidiEngine::segmentMonophonicNotes(frames, {}, melody);
        check("A2M-S2 a short scoop is absorbed into the target note (" + pitchList(notes) + ")",
              notes.size() == 1 && notes[0].pitch == 67);
    }

    // 5. Note Split: higher never finds fewer notes than lower on the same frames.
    {
        const auto frames = framesFrom({ { 0.2, 0.0, 0.0005 }, { 0.5, 60.0, 0.1 }, { 0.15, 61.0, 0.1 },
                                         { 0.5, 62.0, 0.1 }, { 0.06, 62.0, 0.03 }, { 0.5, 62.0, 0.1 },
                                         { 0.2, 0.0, 0.0005 } }, 30.0);
        auto low = melody;
        low.noteSplit = 0.0;
        auto high = melody;
        high.noteSplit = 1.0;
        const auto a = AudioToMidiEngine::segmentMonophonicNotes(frames, {}, low);
        const auto b = AudioToMidiEngine::segmentMonophonicNotes(frames, {}, high);
        check("A2M-S2 Note Split 100 finds at least as many notes as 0 (" + juce::String(static_cast<int>(a.size()))
                  + " vs " + juce::String(static_cast<int>(b.size())) + ")",
              ! a.empty() && b.size() >= a.size());
    }

    // 6. Sensitivity: a quiet phrase passes at the default and more passes as it rises.
    {
        const auto frames = framesFrom({ { 0.3, 0.0, 0.0004 }, { 0.5, 60.0, 0.1 }, { 0.2, 0.0, 0.0004 },
                                         { 0.5, 62.0, 0.006 }, { 0.3, 0.0, 0.0004 } });
        auto low = melody;
        low.sensitivity = 0.0;
        auto high = melody;
        high.sensitivity = 1.0;
        const auto def = AudioToMidiEngine::segmentMonophonicNotes(frames, {}, melody);
        const auto a = AudioToMidiEngine::segmentMonophonicNotes(frames, {}, low);
        const auto b = AudioToMidiEngine::segmentMonophonicNotes(frames, {}, high);
        check("A2M-S2 a phrase 24 dB quieter still passes at the default Sensitivity ("
                  + pitchList(def) + "; at 0: " + pitchList(a) + "; at 100: " + pitchList(b) + ")",
              def.size() == 2 && b.size() >= a.size());
    }

    // 7. Input conditioning: a quiet take on the right side of a stereo input with noise on the left.
    {
        auto hum = synthHum({ 60, 64, 67, 72 }, 0.45, 48000.0, 0.008f, 0.0);
        juce::AudioBuffer<float> stereo(2, hum.getNumSamples());
        juce::Random rng(58);
        for (int i = 0; i < stereo.getNumSamples(); ++i)
            stereo.setSample(0, i, 0.0001f * (rng.nextFloat() * 2.0f - 1.0f));
        stereo.copyFrom(1, 0, hum, 0, 0, hum.getNumSamples());

        InputConditioning info;
        const auto mono = AudioToMidiEngine::conditionInput(stereo, &info);
        const float peak = mono.getMagnitude(0, mono.getNumSamples());
        check("A2M-S2 conditioning picks the louder channel and raises a quiet take (channel "
                  + juce::String(info.channelUsed) + ", gain " + juce::String(info.gainDb, 1) + " dB, peak "
                  + juce::String(info.peakDbfs, 1) + " dBFS)",
              info.channelUsed == 1 && info.gainDb > 20.0 && peak > 0.7f && peak <= 1.0f);

        const auto res = AudioToMidiEngine::transcribeBuffer(stereo, 48000.0, melody);
        bool pitchesOk = res.notes.size() == 4;
        const int expected[] { 60, 64, 67, 72 };
        for (std::size_t i = 0; pitchesOk && i < 4; ++i)
            pitchesOk = res.notes[i].pitch == expected[i];
        check("A2M-S2 the quiet one-sided take transcribes all four notes (" + pitchList(res.notes) + "; "
                  + res.diagnosis + ")",
              res.ok && pitchesOk && res.conditioning.channelUsed == 1);
    }

    // 8. A hummed take with sharp consonant clicks is never suggested as drums.
    {
        auto hum = synthHum({ 60, 62, 64, 65, 67, 65, 64, 62 }, 0.3, 48000.0, 0.25f, 30.0);
        juce::Random rng(7);
        auto* dst = hum.getWritePointer(0);
        for (int n = 0; n < 8; ++n) {
            const int s0 = static_cast<int>(48000.0 * (0.15 + n * 0.35));
            for (int k = 0; k < 600 && s0 + k < hum.getNumSamples(); ++k)
                dst[s0 + k] += 0.8f * (rng.nextFloat() * 2.0f - 1.0f) * (1.0f - static_cast<float>(k) / 600.0f);
        }
        const auto suggestion = AudioToMidiEngine::suggestMode(hum, 48000.0);
        check("A2M-S2 a hum with consonant clicks is not suggested as drums (" + suggestion.reason + ")",
              suggestion.mode != AudioToMidiMode::drumsPercussion);
    }

    // 8b. Tuned toms are pitched but decay from each hit: they are suggested as drums.
    {
        constexpr double sr = 48000.0;
        juce::AudioBuffer<float> toms(1, static_cast<int>(sr * 3.4));
        toms.clear();
        auto* dst = toms.getWritePointer(0);
        const double tomHz[] { 196.0, 147.0, 110.0, 196.0, 147.0, 110.0, 98.0, 98.0 };
        for (int n = 0; n < 8; ++n) {
            const int s0 = static_cast<int>(sr * (0.1 + n * 0.4));
            for (int k = 0; k < static_cast<int>(sr * 0.3) && s0 + k < toms.getNumSamples(); ++k) {
                const double t = static_cast<double>(k) / sr;
                dst[s0 + k] += static_cast<float>(0.8 * std::exp(-t * 18.0)
                                                  * std::sin(juce::MathConstants<double>::twoPi * tomHz[n] * t));
            }
        }
        const auto suggestion = AudioToMidiEngine::suggestMode(toms, sr);
        check("A2M-S2 tuned toms that decay from each hit are suggested as drums (" + suggestion.reason + ")",
              suggestion.mode == AudioToMidiMode::drumsPercussion);
    }

    // 9. Diagnosis: a silent take says so; no pitch with a percussive sound points to Drums.
    {
        juce::AudioBuffer<float> silent(1, 48000);
        silent.clear();
        silent.setSample(0, 100, 0.0005f);
        const auto res = AudioToMidiEngine::transcribeBuffer(silent, 48000.0, melody);
        check("A2M-S2 a silent take is diagnosed as nearly silent (" + res.diagnosis + ")",
              res.ok && res.notes.empty() && res.diagnosis.contains("nearly silent"));

        AudioToMidiResult noPitch;
        noPitch.ok = true;
        noPitch.resolvedMode = AudioToMidiMode::melodyMonophonic;
        noPitch.conditioning.peakDbfs = -6.0;
        noPitch.voicedFraction = 0.05;
        noPitch.suggestion = { AudioToMidiMode::drumsPercussion, "It sounds percussive, short hits that fade at once: try Drums or beatbox." };
        const auto text = AudioToMidiEngine::diagnose(noPitch);
        check("A2M-S2 no clear pitch on a percussive take points to Drums (" + text + ")",
              text.contains("No clear pitch") && text.contains("Drums"));
    }

    // 10. Live re-segmenting reuses the pitch frames and leaves other modes alone.
    {
        AudioToMidiResult base;
        base.ok = true;
        base.resolvedMode = AudioToMidiMode::melodyMonophonic;
        base.audioDurationSeconds = 2.0;
        base.pitchFrames = framesFrom({ { 0.2, 0.0, 0.0005 }, { 0.5, 64.0, 0.1 }, { 0.05, 64.0, 0.012 },
                                        { 0.5, 64.0, 0.1 }, { 0.2, 0.0, 0.0005 } });
        auto opts = melody;
        opts.inferChords = false;
        const auto again = AudioToMidiEngine::resegment(base, opts);
        AudioToMidiResult drums = base;
        drums.resolvedMode = AudioToMidiMode::drumsPercussion;
        const auto drumsAgain = AudioToMidiEngine::resegment(drums, opts);
        check("A2M-S2 resegment re-runs the segmenter on the cached frames (" + pitchList(again.notes) + ")",
              again.notes.size() == 2 && again.pitchFrames.size() == base.pitchFrames.size()
                  && drumsAgain.notes.empty());
    }

    // 11. The note F1 scorer and the annotation reader.
    {
        std::vector<ReferenceNote> ref { { 0.50, 0.40, 60.0 }, { 1.00, 0.40, 62.1 } };
        std::vector<TranscribedNote> est(3);
        est[0].startSeconds = 0.53; est[0].durationSeconds = 0.38; est[0].pitch = 60;
        est[1].startSeconds = 1.04; est[1].durationSeconds = 0.10; est[1].pitch = 62;
        est[2].startSeconds = 1.50; est[2].durationSeconds = 0.30; est[2].pitch = 65;
        const auto s = AudioToMidiBenchmark::scoreNotes(ref, est);
        check("A2M-S2 scorer: 2 of 3 notes match, F1 0.8, one offset miss (F1 " + juce::String(s.f1, 3)
                  + ", with offsets " + juce::String(s.f1WithOffset, 3) + ")",
              s.matched == 2 && std::abs(s.f1 - 0.8) < 1.0e-6 && s.matchedWithOffset == 1);

        std::vector<TranscribedNote> late(1);
        late[0].startSeconds = 0.56; late[0].durationSeconds = 0.4; late[0].pitch = 60;
        std::vector<TranscribedNote> wrongPitch(1);
        wrongPitch[0].startSeconds = 0.5; wrongPitch[0].durationSeconds = 0.4; wrongPitch[0].pitch = 61;
        check("A2M-S2 scorer: 60 ms late or a semitone off does not match",
              AudioToMidiBenchmark::scoreNotes({ ref[0] }, late).matched == 0
                  && AudioToMidiBenchmark::scoreNotes({ ref[0] }, wrongPitch).matched == 0);

        const auto csv = juce::File::createTempFile(".csv");
        csv.replaceWithText("0.5,261.6256,0.4\n1.0, 293.6648 ,0.3\nnot,a,row\n");
        const auto loaded = AudioToMidiBenchmark::loadReferenceNotes(csv);
        csv.deleteFile();
        check("A2M-S2 the annotation reader takes onset, Hz and duration rows",
              loaded.size() == 2 && std::abs(loaded[0].midi - 60.0) < 0.01 && std::abs(loaded[1].midi - 62.0) < 0.01
                  && std::abs(loaded[1].durationSeconds - 0.3) < 1.0e-9);

        // S2.5: labels that are the prompt melody (HumTrans) sit late and an octave away from the take.
        std::vector<ReferenceNote> prompt;
        const int promptMelody[] = { 62, 66, 67, 69, 69, 72, 74, 73, 71, 69 };
        for (int i = 0; i < 10; ++i)
            prompt.push_back({ 0.4 * i, 0.3, static_cast<double>(promptMelody[i]) });
        std::vector<TranscribedNote> hummed(10);
        for (int i = 0; i < 10; ++i) {
            hummed[static_cast<std::size_t>(i)].startSeconds = 0.4 * i + 0.22;
            hummed[static_cast<std::size_t>(i)].durationSeconds = 0.3;
            hummed[static_cast<std::size_t>(i)].pitch = promptMelody[i] - 12;
        }
        const auto fit = AudioToMidiBenchmark::fitLabelAlignment(prompt, hummed);
        const auto aligned = AudioToMidiBenchmark::scoreNotes(AudioToMidiBenchmark::applyAlignment(prompt, fit), hummed);
        check("A2M-S2.5 label alignment finds a 220 ms lag an octave down (shift "
                  + juce::String(1000.0 * fit.shiftSeconds, 0) + " ms, " + juce::String(fit.semis) + " st, x"
                  + juce::String(fit.scale, 3) + ", F1 " + juce::String(aligned.f1, 3) + ")",
              std::abs(fit.shiftSeconds - 0.22) <= 0.006 && fit.semis == -12 && std::abs(fit.scale - 1.0) < 1.0e-9
                  && aligned.f1 > 0.999 && fit.looseRecall > 0.999
                  && AudioToMidiBenchmark::scoreNotes(prompt, hummed).matched == 0);
    }

    // 12. Notes land by time on the project's own tempo, and quantize snaps to the project grid.
    {
        auto& edit = session.getEdit();
        auto& um = edit.getUndoManager();
        const double oldBpm = edit.tempoSequence.getTempo(0)->getBpm();
        session.setBpm(100.0);
        um.clearUndoHistory();

        AudioToMidiResult res;
        res.ok = true;
        res.resolvedMode = AudioToMidiMode::melodyMonophonic;
        res.audioDurationSeconds = 3.0;
        res.beatGrid.ok = true;
        res.beatGrid.bpm = 120.0; // the take's own tempo differs from the project's
        TranscribedNote a;
        a.startSeconds = 1.2;     // 2.0 beats at 100 BPM (2.4 on the take's grid)
        a.durationSeconds = 0.6;  // 1.0 beat
        a.pitch = 60;
        TranscribedNote b = a;
        b.startSeconds = 1.86;    // 3.1 beats; quantized to 3.0
        b.pitch = 62;
        res.notes = { a, b };

        const auto readStarts = [&edit](const juce::String& clipId) {
            std::vector<double> starts;
            if (auto* mc = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, te::EditItemID::fromString(clipId))))
                for (auto* n : mc->getSequence().getNotes())
                    starts.push_back(n->getStartBeat().inBeats());
            std::sort(starts.begin(), starts.end());
            return starts;
        };

        AudioToMidiApplyOptions apply;
        apply.writePitchBends = false;
        apply.asyncInstrumentLoad = false;
        apply.undoLabel = "S2 placement";
        const auto r1 = AudioToMidiWorkflow::applyToEdit(session, nullptr, res, apply);
        undo::sealOpenTransaction(edit);
        const auto sung = readStarts(r1.midiClipId);
        um.undo();

        apply.quantizeStrength = 1.0;
        const auto r2 = AudioToMidiWorkflow::applyToEdit(session, nullptr, res, apply);
        undo::sealOpenTransaction(edit);
        const auto snapped = readStarts(r2.midiClipId);
        um.undo();

        session.setBpm(oldBpm);
        session.flushPendingDocumentChanges();

        const bool sungOk = sung.size() == 2 && std::abs(sung[0] - 2.0) < 0.01 && std::abs(sung[1] - 3.1) < 0.01;
        const bool snappedOk = snapped.size() == 2 && std::abs(snapped[0] - 2.0) < 0.01 && std::abs(snapped[1] - 3.0) < 0.01;
        check("A2M-S2 notes land by time on the project tempo, quantize snaps to its grid (sung "
                  + juce::String(sung.empty() ? -1.0 : sung.back(), 2) + ", snapped "
                  + juce::String(snapped.empty() ? -1.0 : snapped.back(), 2) + ")",
              sungOk && snappedOk);
    }
}

} // namespace kantus::tests
