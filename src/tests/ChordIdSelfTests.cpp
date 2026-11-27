#include "tests/ChordIdSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/ChordDetector.h"

#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

struct ExpectedChord
{
    int rootPc = 0;
    ChordQuality quality = ChordQuality::major;
};

void addChordNotes(std::vector<ChordDetectorNote>& notes,
                   double startBeat,
                   double lengthBeats,
                   int rootPc,
                   ChordQuality quality,
                   float velocity)
{
    const auto& info = chordQualityInfo(quality);
    const int rootMidi = 48 + ((rootPc % 12) + 12) % 12;

    notes.push_back({ startBeat, lengthBeats, rootMidi - 12, velocity });

    for (int i = 0; i < info.intervalCount; ++i) {
        const int interval = info.intervals[static_cast<std::size_t>(i)];
        notes.push_back({ startBeat, lengthBeats, rootMidi + interval,
                          velocity * (i == 0 ? 1.0f : 0.88f) });
    }
}

void appendProgression(std::vector<ChordDetectorNote>& notes,
                       double startBeat,
                       double beatsPerChord,
                       const std::vector<ExpectedChord>& chords)
{
    for (std::size_t i = 0; i < chords.size(); ++i)
        addChordNotes(notes, startBeat + static_cast<double>(i) * beatsPerChord,
                      beatsPerChord, chords[i].rootPc, chords[i].quality, 0.9f);
}

struct Accuracy
{
    int total = 0;
    int correct = 0;
    int structureErrors = 0;
};

Accuracy measure(const std::vector<ChordDetectorNote>& notes,
                 double lengthBeats,
                 const std::vector<ExpectedChord>& expected,
                 int segmentsPerChord,
                 const ChordDetectorOptions& options)
{
    Accuracy accuracy;
    const auto detected = MidiChordDetector::detect(notes, lengthBeats, options);

    const int wanted = static_cast<int>(expected.size()) * segmentsPerChord;

    if (static_cast<int>(detected.size()) != wanted) {
        ++accuracy.structureErrors;
        return accuracy;
    }

    for (std::size_t i = 0; i < detected.size(); ++i) {
        const auto& want = expected[i / static_cast<std::size_t>(segmentsPerChord)];
        ++accuracy.total;

        if (detected[i].rootPc == want.rootPc && detected[i].quality == want.quality)
            ++accuracy.correct;
    }

    return accuracy;
}

void testProgressionAccuracy(const CheckFn& check)
{
    ChordDetectorOptions options;

    int total = 0;
    int correct = 0;
    int structureErrors = 0;

    for (int key = 0; key < 12; ++key) {
        const std::vector<ExpectedChord> twoFiveOne {
            { (key + 2) % 12, ChordQuality::minorSeventh },
            { (key + 7) % 12, ChordQuality::dominantSeventh },
            { key, ChordQuality::majorSeventh }
        };

        std::vector<ChordDetectorNote> notes;
        appendProgression(notes, 0.0, 4.0, twoFiveOne);
        auto accuracy = measure(notes, 12.0, twoFiveOne, 2, options);
        total += accuracy.total;
        correct += accuracy.correct;
        structureErrors += accuracy.structureErrors;
    }

    for (int key = 0; key < 12; ++key) {
        const std::vector<ExpectedChord> pop {
            { key, ChordQuality::major },
            { (key + 7) % 12, ChordQuality::major },
            { (key + 9) % 12, ChordQuality::minor },
            { (key + 5) % 12, ChordQuality::major }
        };

        std::vector<ChordDetectorNote> notes;
        appendProgression(notes, 0.0, 4.0, pop);
        auto accuracy = measure(notes, 16.0, pop, 2, options);
        total += accuracy.total;
        correct += accuracy.correct;
        structureErrors += accuracy.structureErrors;
    }

    for (int key = 0; key < 12; ++key) {
        const int fourth = (key + 5) % 12;
        const int fifth = (key + 7) % 12;

        const std::vector<ExpectedChord> blues {
            { key, ChordQuality::dominantSeventh }, { key, ChordQuality::dominantSeventh },
            { key, ChordQuality::dominantSeventh }, { key, ChordQuality::dominantSeventh },
            { fourth, ChordQuality::dominantSeventh }, { fourth, ChordQuality::dominantSeventh },
            { key, ChordQuality::dominantSeventh }, { key, ChordQuality::dominantSeventh },
            { fifth, ChordQuality::dominantSeventh }, { fourth, ChordQuality::dominantSeventh },
            { key, ChordQuality::dominantSeventh }, { fifth, ChordQuality::dominantSeventh }
        };

        std::vector<ChordDetectorNote> notes;
        appendProgression(notes, 0.0, 4.0, blues);
        auto accuracy = measure(notes, 48.0, blues, 2, options);
        total += accuracy.total;
        correct += accuracy.correct;
        structureErrors += accuracy.structureErrors;
    }

    const double ratio = total > 0 ? static_cast<double>(correct) / static_cast<double>(total) : 0.0;

    check("C3-05 MIDI detector reaches 95 percent on ii V I, I V vi IV and 12-bar blues in 12 keys"
              " (measured " + juce::String(correct) + "/" + juce::String(total)
              + ", " + juce::String(structureErrors) + " structure errors)",
          structureErrors == 0 && ratio >= 0.95);
}

void testAllTemplates(const CheckFn& check)
{
    ChordDetectorOptions options;
    juce::String failures;

    for (const auto& info : chordQualityTable()) {
        std::vector<ChordDetectorNote> notes;
        addChordNotes(notes, 0.0, 4.0, 0, info.quality, 0.9f);

        const auto detected = MidiChordDetector::detect(notes, 4.0, options);
        bool ok = detected.size() == 2;

        for (const auto& chord : detected)
            ok = ok && chord.rootPc == 0 && chord.quality == info.quality;

        if (! ok)
            failures += juce::String(info.symbol) + " ";
    }

    check("C3-05 MIDI detector identifies all 14 chord qualities"
              + (failures.isEmpty() ? juce::String() : " (missed " + failures.trim() + ")"),
          failures.isEmpty());
}

void testBassAndInversions(const CheckFn& check)
{
    ChordDetectorOptions options;

    // C major in first inversion: E is the lowest note, the root is still C.
    std::vector<ChordDetectorNote> inverted;
    inverted.push_back({ 0.0, 4.0, 40, 0.9f });  // E2
    inverted.push_back({ 0.0, 4.0, 52, 0.9f });  // E3
    inverted.push_back({ 0.0, 4.0, 55, 0.85f }); // G3
    inverted.push_back({ 0.0, 4.0, 60, 0.85f }); // C4

    const auto inversion = MidiChordDetector::detect(inverted, 4.0, options);
    const bool inversionOk = inversion.size() == 2
                             && inversion.front().rootPc == 0
                             && inversion.front().bassPc == 4
                             && inversion.front().quality == ChordQuality::major;

    // C6 and Am7 share the same pitch classes; the bass note separates them.
    std::vector<ChordDetectorNote> cSix;
    cSix.push_back({ 0.0, 4.0, 36, 0.9f }); // C2
    cSix.push_back({ 0.0, 4.0, 48, 0.9f }); // C3
    cSix.push_back({ 0.0, 4.0, 52, 0.85f });
    cSix.push_back({ 0.0, 4.0, 55, 0.85f });
    cSix.push_back({ 0.0, 4.0, 57, 0.85f }); // A3

    const auto sixth = MidiChordDetector::detect(cSix, 4.0, options);
    const bool sixthOk = sixth.size() == 2
                         && sixth.front().rootPc == 0
                         && sixth.front().bassPc == 0
                         && sixth.front().quality == ChordQuality::sixth;

    std::vector<ChordDetectorNote> aMinorSeven {
        { 0.0, 4.0, 45, 0.9f },  // A2 bass
        { 0.0, 4.0, 57, 0.9f },  // A3
        { 0.0, 4.0, 60, 0.85f }, // C4
        { 0.0, 4.0, 64, 0.85f }, // E4
        { 0.0, 4.0, 67, 0.85f }  // G4
    };

    const auto minorSeven = MidiChordDetector::detect(aMinorSeven, 4.0, options);
    const bool minorSevenOk = minorSeven.size() == 2
                              && minorSeven.front().rootPc == 9
                              && minorSeven.front().bassPc == 9
                              && minorSeven.front().quality == ChordQuality::minorSeventh;

    check("C3-05 MIDI detector reports the bass note and resolves inversions and shared pitch sets"
              " (inversion " + juce::String(inversionOk ? 1 : 0)
              + ", C6 " + juce::String(sixthOk ? 1 : 0)
              + ", Am7 " + juce::String(minorSevenOk ? 1 : 0) + ")",
          inversionOk && sixthOk && minorSevenOk);
}

void testSmoothingAndGrids(const CheckFn& check)
{
    ChordDetectorOptions options;

    // Four bars of C major; the third bar omits the third. A single segment cannot tell
    // major from minor, so the Viterbi change penalty has to keep the surrounding C major.
    std::vector<ChordDetectorNote> notes;
    addChordNotes(notes, 0.0, 8.0, 0, ChordQuality::major, 0.9f);
    notes.push_back({ 8.0, 4.0, 48, 0.9f }); // C3
    notes.push_back({ 8.0, 4.0, 55, 0.9f }); // G3

    const auto smoothed = MidiChordDetector::detect(notes, 12.0, options);
    bool smoothingOk = smoothed.size() == 6;

    for (const auto& chord : smoothed)
        smoothingOk = smoothingOk && chord.rootPc == 0 && chord.quality == ChordQuality::major;

    // The beat grid produces one segment per beat.
    std::vector<ChordDetectorNote> twoBars;
    addChordNotes(twoBars, 0.0, 8.0, 0, ChordQuality::major, 0.9f);
    ChordDetectorOptions beatOptions;
    beatOptions.grid = ChordSegmentGrid::beat;
    const auto beats = MidiChordDetector::detect(twoBars, 8.0, beatOptions);
    const bool gridOk = beats.size() == 8
                        && std::abs(beats.front().startBeat - 0.0) < 1.0e-6
                        && std::abs(beats.back().endBeat - 8.0) < 1.0e-6;

    check("C3-05 MIDI detector smooths one ambiguous segment and supports beat and half-bar grids"
              " (beat grid " + juce::String(static_cast<int>(beats.size())) + " segments)",
          smoothingOk && gridOk);
}

void testDurationVelocityWeighting(const CheckFn& check)
{
    ChordDetectorOptions options;

    std::vector<ChordDetectorNote> notes;
    addChordNotes(notes, 0.0, 4.0, 0, ChordQuality::major, 0.9f);

    // A quiet, short passing tone must not outvote the sustained chord.
    notes.push_back({ 1.0, 0.2, 50, 0.12f }); // D3

    const auto detected = MidiChordDetector::detect(notes, 4.0, options);
    bool ok = detected.size() == 2;

    for (const auto& chord : detected)
        ok = ok && chord.rootPc == 0 && chord.quality == ChordQuality::major;

    check("C3-05 MIDI duration and velocity weighting ignores a quiet passing tone", ok);
}

void testMergeAndConfidence(const CheckFn& check)
{
    ChordDetectorOptions options;

    std::vector<ChordDetectorNote> notes;
    addChordNotes(notes, 0.0, 4.0, 0, ChordQuality::major, 0.9f);
    addChordNotes(notes, 4.0, 4.0, 7, ChordQuality::major, 0.9f);

    const auto segments = MidiChordDetector::detect(notes, 8.0, options);
    const auto merged = mergeAdjacentChords(segments);

    const bool mergeOk = segments.size() == 4
                         && merged.size() == 2
                         && std::abs(merged[0].startBeat - 0.0) < 1.0e-6
                         && std::abs(merged[0].endBeat - 4.0) < 1.0e-6
                         && merged[0].rootPc == 0
                         && merged[1].rootPc == 7
                         && std::abs(merged[1].startBeat - 4.0) < 1.0e-6
                         && std::abs(merged[1].endBeat - 8.0) < 1.0e-6;

    std::vector<ChordDetectorNote> cMajor;
    addChordNotes(cMajor, 0.0, 4.0, 0, ChordQuality::major, 0.9f);
    const auto major = MidiChordDetector::detect(cMajor, 4.0, options);

    std::vector<ChordDetectorNote> cSix;
    addChordNotes(cSix, 0.0, 4.0, 0, ChordQuality::sixth, 0.9f);
    const auto sixth = MidiChordDetector::detect(cSix, 4.0, options);

    const float majorConfidence = major.empty() ? 0.0f : major.front().confidence;
    const float sixthConfidence = sixth.empty() ? 0.0f : sixth.front().confidence;

    // C6 is also Am7 without the bass, so its confidence must sit below a plain major triad.
    const bool confidenceOk = majorConfidence > 0.5f
                              && sixthConfidence > 0.0f
                              && sixthConfidence < majorConfidence;

    check("C3-05 MIDI segments merge into chord spans and confidence reflects ambiguity"
              " (major " + juce::String(majorConfidence, 2)
              + ", C6 " + juce::String(sixthConfidence, 2) + ")",
          mergeOk && confidenceOk);
}

bool renderSynthChords(te::Edit& edit,
                       const std::vector<ExpectedChord>& chords,
                       double bpm,
                       double beatsPerChord,
                       int sampleRate,
                       int blockSize,
                       juce::AudioBuffer<float>& result)
{
    if (chords.empty() || bpm <= 0.0 || beatsPerChord <= 0.0)
        return false;

    const double totalBeats = beatsPerChord * static_cast<double>(chords.size());
    const int totalSamples = static_cast<int>(std::llround(totalBeats * 60.0 / bpm
                                                           * static_cast<double>(sampleRate)));

    if (totalSamples <= 0)
        return false;

    auto plugin = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
    auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());

    if (starter == nullptr)
        return false;

    starter->setPreset(2); // Analog Synth Pad

    auto setParameter = [&plugin](const char* parameterID, float value) {
        if (auto parameter = plugin->getAutomatableParameterByID(parameterID))
            parameter->setParameter(value, juce::sendNotificationSync);
    };

    setParameter("envAttack", 0.3f);
    setParameter("envDecay", 1.0f);
    setParameter("envSustain", 1.6f);
    setParameter("envRelease", 0.4f);
    setParameter("filterType", 0.0f);

    plugin->baseClassInitialise({ te::TimePosition::fromSeconds(0.0),
                                  static_cast<double>(sampleRate), blockSize });

    result.setSize(2, totalSamples);
    result.clear();

    juce::AudioBuffer<float> block(2, blockSize);
    std::vector<int> activeNotes;
    int nextChord = 0;

    for (int sample = 0; sample < totalSamples; sample += blockSize) {
        block.clear();

        te::MidiMessageArray midi;
        const double beatNow = static_cast<double>(sample) / static_cast<double>(sampleRate)
                               * bpm / 60.0;

        while (nextChord < static_cast<int>(chords.size())
               && beatNow >= static_cast<double>(nextChord) * beatsPerChord - 1.0e-9) {
            for (int note : activeNotes)
                midi.addMidiMessage(juce::MidiMessage::noteOff(1, note), 0.0, {});

            activeNotes.clear();

            const auto& chord = chords[static_cast<std::size_t>(nextChord)];
            const auto& info = chordQualityInfo(chord.quality);
            const int rootMidi = 48 + ((chord.rootPc % 12) + 12) % 12;

            activeNotes.push_back(rootMidi - 12);

            for (int i = 0; i < info.intervalCount; ++i)
                activeNotes.push_back(rootMidi + info.intervals[static_cast<std::size_t>(i)]);

            for (int note : activeNotes)
                midi.addMidiMessage(juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(100)),
                                    0.0, {});

            ++nextChord;
        }

        const double startSeconds = static_cast<double>(sample) / static_cast<double>(sampleRate);
        const te::TimeRange range(te::TimePosition::fromSeconds(startSeconds),
                                  te::TimePosition::fromSeconds(startSeconds
                                                                + static_cast<double>(blockSize)
                                                                      / static_cast<double>(sampleRate)));
        te::PluginRenderContext context(&block, 0, blockSize, &midi, 0.0, range,
                                        true, false, false, false);
        plugin->applyToBuffer(context);

        const int count = std::min(blockSize, totalSamples - sample);

        for (int channel = 0; channel < 2; ++channel)
            result.copyFrom(channel, sample, block, channel, 0, count);
    }

    plugin->baseClassDeinitialise();
    plugin->deleteFromParent();
    return true;
}

double detectionAccuracy(const std::vector<DetectedChord>& detected,
                         const std::vector<ExpectedChord>& expected,
                         int segmentsPerChord)
{
    if (static_cast<int>(detected.size())
        != static_cast<int>(expected.size()) * segmentsPerChord)
        return 0.0;

    int correct = 0;

    for (std::size_t i = 0; i < detected.size(); ++i) {
        const auto& want = expected[i / static_cast<std::size_t>(segmentsPerChord)];

        if (detected[i].rootPc == want.rootPc && detected[i].quality == want.quality)
            ++correct;
    }

    return static_cast<double>(correct) / static_cast<double>(detected.size());
}

void testAudioChords(const CheckFn& check, AudioSession& session)
{
    const std::vector<ExpectedChord> progression {
        { 0, ChordQuality::major },
        { 7, ChordQuality::major },
        { 9, ChordQuality::minor },
        { 5, ChordQuality::major },
        { 2, ChordQuality::minorSeventh },
        { 7, ChordQuality::dominantSeventh },
        { 0, ChordQuality::majorSeventh },
        { 5, ChordQuality::majorSeventh }
    };

    constexpr int kSampleRate = 48000;
    constexpr int kBlockSize = 512;
    constexpr double kBpm = 120.0;
    constexpr double kBeatsPerChord = 4.0;

    juce::AudioBuffer<float> audio;
    const bool rendered = renderSynthChords(session.getEdit(), progression, kBpm, kBeatsPerChord,
                                            kSampleRate, kBlockSize, audio);

    AudioChordRequest request;
    request.audio = &audio;
    request.sampleRate = kSampleRate;
    request.bpm = kBpm;
    request.startBeat = 0.0;
    request.lengthBeats = kBeatsPerChord * static_cast<double>(progression.size());
    request.options.grid = ChordSegmentGrid::halfBar;
    request.options.beatsPerBar = 4.0;

    const auto result = AudioChordDetector::detect(request);
    const double accuracy = detectionAccuracy(result.chords, progression, 2);

    check("C3-06 audio detector reaches 85 percent on offline Kantus Synth chords"
              " (measured " + juce::String(accuracy * 100.0, 1) + " percent, "
              + juce::String(static_cast<int>(result.chords.size())) + " segments, tuning "
              + juce::String(result.tuningCents, 1) + " cents)",
          rendered && result.framesAnalysed > 0 && accuracy >= 0.85);
}

void testAudioTuning(const CheckFn& check)
{
    constexpr double kSampleRate = 48000.0;
    const double cents = 25.0;
    const double ratio = std::pow(2.0, cents / 1200.0);
    const int numSamples = static_cast<int>(kSampleRate * 2.0);

    juce::AudioBuffer<float> audio(2, numSamples);
    audio.clear();

    for (int midi : { 48, 52, 55, 60 }) {
        const double frequency = 440.0 * std::pow(2.0, (static_cast<double>(midi) - 69.0) / 12.0)
                                 * ratio;

        for (int harmonic = 1; harmonic <= 3; ++harmonic) {
            const double amplitude = 0.12 / static_cast<double>(harmonic);

            for (int sample = 0; sample < numSamples; ++sample) {
                const double phase = 2.0 * juce::MathConstants<double>::pi
                                     * frequency * static_cast<double>(harmonic)
                                     * static_cast<double>(sample) / kSampleRate;
                const float value = static_cast<float>(amplitude * std::sin(phase));

                audio.addSample(0, sample, value);
                audio.addSample(1, sample, value);
            }
        }
    }

    const double estimate = AudioChordDetector::estimateTuningCents(audio, kSampleRate);

    AudioChordRequest request;
    request.audio = &audio;
    request.sampleRate = kSampleRate;
    request.bpm = 120.0;
    request.lengthBeats = 4.0;
    const auto result = AudioChordDetector::detect(request);
    const bool detected = ! result.chords.empty()
                          && result.chords.front().rootPc == 0
                          && result.chords.front().quality == ChordQuality::major;

    check("C3-06 audio tuning estimation follows a 25 cent detune and drives detection"
              " (measured " + juce::String(estimate, 2) + " cents)",
          std::abs(estimate - cents) <= 6.0
              && std::abs(result.tuningCents - cents) <= 6.0
              && detected);
}

void testNames(const CheckFn& check)
{
    const bool namesOk = chordDisplayName(0, ChordQuality::major) == "C"
                         && chordDisplayName(2, ChordQuality::minorSeventh) == "Dm7"
                         && chordDisplayName(6, ChordQuality::halfDiminishedSeventh) == "F#m7b5"
                         && chordDisplayName(10, ChordQuality::majorSeventh) == "A#maj7"
                         && chordDisplayName(1, ChordQuality::ninth) == "C#9";

    check("C3-05 chord names use sharps and the Tracktion suffix spelling", namesOk);
}

} // namespace

void runChordIdSelfTests(AudioSession& session, const CheckFn& check)
{
    testProgressionAccuracy(check);
    testAllTemplates(check);
    testBassAndInversions(check);
    testSmoothingAndGrids(check);
    testDurationVelocityWeighting(check);
    testMergeAndConfidence(check);
    testAudioChords(check, session);
    testAudioTuning(check);
    testNames(check);
}

} // namespace kantus::tests
