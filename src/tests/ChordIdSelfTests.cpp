#include "tests/ChordIdSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/ChordDetector.h"
#include "engine/CommandService.h"
#include "engine/ComposeEngine.h"
#include "engine/ProjectController.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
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

juce::var readObjectProperty(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

juce::var makeDetectArgs(const juce::String& clipId,
                         const char* source,
                         double startBeat,
                         double endBeat,
                         bool write)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("clipId", clipId);
    object->setProperty("source", source);

    auto* range = new juce::DynamicObject();
    range->setProperty("startBeat", startBeat);
    range->setProperty("endBeat", endBeat);
    object->setProperty("range", juce::var(range));
    object->setProperty("write", write);
    return juce::var(object);
}

struct ScratchTrack
{
    explicit ScratchTrack(AudioSession& audioSession)
        : session(audioSession)
    {
        track = session.getProjectController().addAudioTrack("Chord Detect Test");
    }

    ~ScratchTrack()
    {
        if (track != nullptr)
            session.getProjectController().deleteTrack(*track);
    }

    AudioSession& session;
    te::AudioTrack* track = nullptr;
};

struct ScratchFile
{
    explicit ScratchFile(const juce::String& name)
    {
        file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                   .getChildFile(name + "-" + juce::String(juce::Time::currentTimeMillis()) + ".wav");
    }

    ~ScratchFile() { file.deleteFile(); }

    juce::File file;
};

bool writeWav(const juce::File& file, const juce::AudioBuffer<float>& audio, double sampleRate)
{
    file.deleteFile();
    juce::WavAudioFormat wav;
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);

    if (! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(sampleRate)
                                .withNumChannels(audio.getNumChannels())
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());
}

bool findSteadyWindow(const te::Edit& edit,
                      double lengthBeats,
                      double& startBeat,
                      double& bpm,
                      double& beatsPerBar)
{
    for (double candidate = 64.0; candidate <= 8192.0; candidate += 8.0) {
        const double end = candidate + lengthBeats;
        bool hasPointInside = false;

        for (auto* tempo : edit.tempoSequence.getTempos()) {
            if (tempo == nullptr)
                continue;

            const double point = tempo->getStartBeat().inBeats();

            if (point > candidate + 1.0e-6 && point < end - 1.0e-6) {
                hasPointInside = true;
                break;
            }
        }

        for (auto* signature : edit.tempoSequence.getTimeSigs()) {
            if (signature == nullptr)
                continue;

            const double point = signature->getStartBeat().inBeats();

            if (point > candidate + 1.0e-6 && point < end - 1.0e-6) {
                hasPointInside = true;
                break;
            }
        }

        if (hasPointInside)
            continue;

        const double startBpm = edit.tempoSequence.getTempoAt(
            te::BeatPosition::fromBeats(candidate)).getBpm();
        const double endBpm = edit.tempoSequence.getTempoAt(
            te::BeatPosition::fromBeats(end)).getBpm();

        if (std::abs(startBpm - endBpm) >= 0.01)
            continue;

        const auto& signature = edit.tempoSequence.getTimeSigAt(
            te::BeatPosition::fromBeats(candidate));

        const double denom = juce::jmax(1, signature.denominator.get());
        startBeat = candidate;
        bpm = startBpm;
        beatsPerBar = juce::jmax(1.0, static_cast<double>(signature.numerator.get()) * (4.0 / denom));
        return true;
    }

    return false;
}

void testChordDetectCommand(const CheckFn& check, AudioSession& session)
{
    CommandService service(session);
    auto& edit = session.getEdit();

    const auto& specs = CommandService::specs();
    const bool specPresent = std::any_of(specs.begin(), specs.end(), [](const CommandSpec& spec) {
        return spec.id == "kantus.chord.detect";
    });

    ScratchTrack scratch(session);

    if (! specPresent || scratch.track == nullptr) {
        check("C3-07 kantus.chord.detect runs dry first and writes the chord track in one undo step",
              false);
        return;
    }

    double kStartBeat = 0.0;
    double ignoredBpm = 0.0;
    double beatsPerBar = 4.0;

    if (! findSteadyWindow(edit, 16.0, kStartBeat, ignoredBpm, beatsPerBar)) {
        check("C3-07 kantus.chord.detect runs dry first and writes the chord track in one undo step",
              false);
        return;
    }

    const double barBeats = beatsPerBar;
    const double kEndBeat = kStartBeat + barBeats * 2.0;

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(kStartBeat));
    const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(kEndBeat));
    auto clip = scratch.track->insertMIDIClip("Chord Detect MIDI",
                                              te::TimeRange(startTime, endTime), nullptr);

    if (clip == nullptr) {
        check("C3-07 kantus.chord.detect runs dry first and writes the chord track in one undo step",
              false);
        return;
    }

    const int cMajor[] { 36, 48, 52, 55, 60 };
    const int gMajor[] { 43, 55, 59, 62, 67 };

    for (int pitch : cMajor)
        clip->getSequence().addNote(pitch, te::BeatPosition::fromBeats(0.0),
                                    te::BeatDuration::fromBeats(barBeats), 100, 1, nullptr);

    for (int pitch : gMajor)
        clip->getSequence().addNote(pitch, te::BeatPosition::fromBeats(barBeats),
                                    te::BeatDuration::fromBeats(barBeats), 100, 1, nullptr);

    const juce::String clipId = clip->itemID.toString();
    edit.getUndoManager().clearUndoHistory();
    const int beforeChords = static_cast<int>(ChordController::getChords(edit).size());
    const int beforeUndo = edit.getUndoManager().getUndoDescriptions().size();
    const bool beforeHasTrack = ChordController::hasChordTrack(edit);

    const auto dryArgs = makeDetectArgs(clipId, "midi", kStartBeat, kEndBeat, false);
    const auto dryResult = service.execute("kantus.chord.detect", dryArgs);
    auto* dryChords = readObjectProperty(dryResult.readback, "chords").getArray();

    const bool dryOk = dryResult.status == "applied"
                       && static_cast<int>(readObjectProperty(dryResult.readback, "count")) == 2
                       && dryChords != nullptr && dryChords->size() == 2
                       && readObjectProperty((*dryChords)[0], "name").toString() == "C"
                       && readObjectProperty((*dryChords)[1], "name").toString() == "G"
                       && readObjectProperty((*dryChords)[0], "confidence").isDouble()
                       && ChordController::getChords(edit).size()
                              == static_cast<std::size_t>(beforeChords)
                       && edit.getUndoManager().getUndoDescriptions().size() == beforeUndo
                       && ChordController::hasChordTrack(edit) == beforeHasTrack;

    const auto writeArgs = makeDetectArgs(clipId, "midi", kStartBeat, kEndBeat, true);
    const auto serviceDryResult = service.execute("kantus.chord.detect", writeArgs, {}, {}, true);

    const bool serviceDryOk = serviceDryResult.status == "applied"
                              && ChordController::getChords(edit).size()
                                     == static_cast<std::size_t>(beforeChords)
                              && edit.getUndoManager().getUndoDescriptions().size() == beforeUndo;

    const auto writeResult = service.execute("kantus.chord.detect", writeArgs);
    const auto written = ChordController::getChords(edit);
    const int afterUndo = edit.getUndoManager().getUndoDescriptions().size();
    const auto label = edit.getUndoManager().getUndoDescription();

    bool positionsOk = written.size() == static_cast<std::size_t>(beforeChords + 2);

    if (positionsOk) {
        std::vector<ChordController::ChordInfo> added;

        for (const auto& chord : written)
            if (chord.startBeat >= kStartBeat - 1.0e-6 && chord.startBeat < kEndBeat - 1.0e-6)
                added.push_back(chord);

        std::sort(added.begin(), added.end(), [](const auto& a, const auto& b) {
            return a.startBeat < b.startBeat;
        });

        positionsOk = added.size() == 2
                      && std::abs(added[0].startBeat - kStartBeat) < 1.0e-3
                      && std::abs(added[0].lengthBeats - barBeats) < 1.0e-3
                      && added[0].name == "C"
                      && std::abs(added[1].startBeat - (kStartBeat + barBeats)) < 1.0e-3
                      && std::abs(added[1].lengthBeats - barBeats) < 1.0e-3
                      && added[1].name == "G";
    }

    const bool writeOk = writeResult.status == "applied_verified"
                         && positionsOk
                         && afterUndo == beforeUndo + 1
                         && label == "Detect Chords";

    edit.getUndoManager().undo();
    const bool undoOk = ChordController::getChords(edit).size()
                        == static_cast<std::size_t>(beforeChords);

    edit.getUndoManager().redo();
    const bool redoOk = ChordController::getChords(edit).size()
                        == static_cast<std::size_t>(beforeChords + 2);
    edit.getUndoManager().undo();

    check("C3-07 kantus.chord.detect runs dry first and writes the chord track in one undo step"
              " (spec " + juce::String(specPresent ? 1 : 0)
              + ", dry " + juce::String(dryOk ? 1 : 0)
              + ", serviceDry " + juce::String(serviceDryOk ? 1 : 0)
              + ", write " + juce::String(writeOk ? 1 : 0)
              + " [status " + writeResult.status
              + ", written " + juce::String(static_cast<int>(written.size()))
              + ", want " + juce::String(beforeChords + 2)
              + ", undoDelta " + juce::String(afterUndo - beforeUndo)
              + ", positions " + juce::String(positionsOk ? 1 : 0) + "]"
              + ", undo " + juce::String(undoOk ? 1 : 0)
              + ", redo " + juce::String(redoOk ? 1 : 0)
              + ", label '" + label + "')",
          specPresent && dryOk && serviceDryOk && writeOk && undoOk && redoOk);
}

void testChordDetectAudioCommand(const CheckFn& check, AudioSession& session)
{
    auto& edit = session.getEdit();
    double startBeat = 0.0;
    double bpm = 0.0;
    double beatsPerBar = 4.0;

    if (! findSteadyWindow(edit, 16.0, startBeat, bpm, beatsPerBar)) {
        check("C3-07 kantus.chord.detect reads an audio clip through an offline render", false);
        return;
    }

    ScratchTrack scratch(session);
    ScratchFile scratchFile("kantus-chord-detect-audio");

    if (scratch.track == nullptr) {
        check("C3-07 kantus.chord.detect reads an audio clip through an offline render", false);
        return;
    }

    const std::vector<ExpectedChord> progression {
        { 0, ChordQuality::major },
        { 7, ChordQuality::major }
    };

    const double lengthBeats = beatsPerBar * 2.0;
    juce::AudioBuffer<float> audio;
    const bool rendered = renderSynthChords(edit, progression, bpm, beatsPerBar, 48000, 512, audio)
                          && writeWav(scratchFile.file, audio, 48000.0);

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto endTime = edit.tempoSequence.toTime(
        te::BeatPosition::fromBeats(startBeat + lengthBeats));
    auto clip = rendered ? scratch.track->insertWaveClip("Chord Detect Audio", scratchFile.file,
                                                         te::ClipPosition { { startTime, endTime }, {} },
                                                         false)
                         : nullptr;

    bool ok = clip != nullptr;

    if (ok) {
        CommandService service(session);
        const auto result = service.execute(
            "kantus.chord.detect",
            makeDetectArgs(clip->itemID.toString(), "audio", startBeat,
                           startBeat + lengthBeats, false));
        auto* chords = readObjectProperty(result.readback, "chords").getArray();

        ok = result.status == "applied"
             && static_cast<int>(readObjectProperty(result.readback, "count")) == 2
             && chords != nullptr && chords->size() == 2
             && readObjectProperty((*chords)[0], "name").toString() == "C"
             && readObjectProperty((*chords)[1], "name").toString() == "G"
             && std::abs(static_cast<double>(readObjectProperty(result.readback, "tuningCents")))
                    < 10.0;
    }

    check("C3-07 kantus.chord.detect reads an audio clip through an offline render", ok);
}

void testSilence(const CheckFn& check)
{
    const auto midi = MidiChordDetector::detect({}, 4.0);

    juce::AudioBuffer<float> silent(2, 48000);
    silent.clear();

    AudioChordRequest request;
    request.audio = &silent;
    request.sampleRate = 48000.0;
    request.lengthBeats = 4.0;
    const auto audio = AudioChordDetector::detect(request);

    check("C3-05 and C3-06 silence never invents a chord",
          midi.empty() && audio.chords.empty() && audio.framesAnalysed == 0);
}

juce::String describeChord(const ComposeEngine::Chord& chord)
{
    juce::String text = "root " + juce::String(chord.rootPc) + " bass " + juce::String(chord.bassPc)
                        + " intervals";

    for (const int interval : chord.intervals)
        text << " " << interval;

    if (chord.noChord)
        text << " noChord";

    return text;
}

juce::String describeParse(const std::optional<ComposeEngine::Chord>& chord)
{
    return chord.has_value() ? describeChord(*chord) : juce::String("unparsed");
}

// W0-7: a symbol parses to the same root, slash bass, intervals and no-chord flag as the
// canonical spelling. The got and want values go in the check name for the log.
void checkSameChord(const CheckFn& check,
                    const juce::String& label,
                    const juce::String& symbol,
                    const juce::String& canonical)
{
    const auto got = ComposeEngine::parseChordSymbol(symbol);
    const auto want = ComposeEngine::parseChordSymbol(canonical);

    const bool ok = got.has_value() && want.has_value()
                    && got->rootPc == want->rootPc
                    && got->bassPc == want->bassPc
                    && got->intervals == want->intervals
                    && got->noChord == want->noChord;

    check(label + " (got " + describeParse(got) + ", want " + describeParse(want) + ")", ok);
}

void testSymbolAliasesAndNoChord(const CheckFn& check)
{
    // Minor shorthand: a hyphen is minor, and the seventh and flat five keep their meaning.
    checkSameChord(check, "CH-01 C-7 parses as Cm7", "C-7", "Cm7");
    checkSameChord(check, "CH-01 C- parses as Cm", "C-", "Cm");
    checkSameChord(check, "CH-01 C-7b5 parses as Cm7b5", "C-7b5", "Cm7b5");

    // Major seventh: the Greek capital delta (U+0394) and the caret, alone or with a 7.
    checkSameChord(check, "CH-02 C(delta)7 parses as Cmaj7",
                   juce::String::fromUTF8("C\xce\x94" "7"), "Cmaj7");
    checkSameChord(check, "CH-02 C(delta) parses as Cmaj7",
                   juce::String::fromUTF8("C\xce\x94"), "Cmaj7");
    checkSameChord(check, "CH-02 C^7 parses as Cmaj7", "C^7", "Cmaj7");
    checkSameChord(check, "CH-02 C^ parses as Cmaj7", "C^", "Cmaj7");

    // Half diminished: the o with stroke (U+00F8, or U+00D8 in capitals).
    checkSameChord(check, "CH-03 C(o-stroke)7 parses as Cm7b5",
                   juce::String::fromUTF8("C\xc3\xb8" "7"), "Cm7b5");
    checkSameChord(check, "CH-03 C(o-stroke) parses as Cm7b5",
                   juce::String::fromUTF8("C\xc3\xb8"), "Cm7b5");
    checkSameChord(check, "CH-03 C(O-stroke)7 parses as Cm7b5",
                   juce::String::fromUTF8("C\xc3\x98" "7"), "Cm7b5");

    // No chord: N.C., NC and N.C all parse to a value with noChord set and no intervals.
    for (const char* text : { "N.C.", "NC", "N.C" }) {
        const auto parsed = ComposeEngine::parseChordSymbol(juce::String(text));
        const bool ok = parsed.has_value() && parsed->noChord && parsed->intervals.empty();
        check(juce::String("CH-04 ") + text + " parses as no chord (got " + describeParse(parsed) + ")",
              ok);
    }

    const auto major = ComposeEngine::parseChordSymbol("C");
    check("CH-04 C keeps noChord false and its triad (got " + describeParse(major) + ")",
          major.has_value() && ! major->noChord && major->intervals.size() == 3);

    // The slash and progression helpers take a no-chord value without indexing an empty list.
    const auto noChord = ComposeEngine::parseChordSymbol("N.C.");
    const bool voiceEmpty = noChord.has_value()
                            && ComposeEngine::voiceChord(*noChord, {}, 48, 72).empty();

    ComposeEngine::ProgressionRequest request;
    request.chords = { "C", "N.C.", "F" };
    request.beatsPerChord = 4.0;
    request.voicing = "lead";
    request.perform = "block";
    const auto notes = ComposeEngine::progression(request);

    int restStarts = 0;
    int otherStarts = 0;

    for (const auto& note : notes) {
        if (note.startBeats >= 4.0 - 1.0e-6 && note.startBeats < 8.0 - 1.0e-6)
            ++restStarts;
        else
            ++otherStarts;
    }

    check("CH-05 voiceChord and progression rest on an N.C. bar (rest notes "
              + juce::String(restStarts) + ", other notes " + juce::String(otherStarts) + ")",
          voiceEmpty && restStarts == 0 && otherStarts > 0);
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
    testChordDetectCommand(check, session);
    testChordDetectAudioCommand(check, session);
    testSilence(check);
    testNames(check);
    testSymbolAliasesAndNoChord(check);
}

} // namespace kantus::tests
