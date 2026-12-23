#include "tests/SketchSelfTests.h"

#include "dsp/QuickSamplerPlugin.h"
#include "dsp/SketchPreviewRender.h"
#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/MediaFoundationAudio.h"
#include "engine/ProjectController.h"
#include "engine/RehearsalController.h"
#include "engine/SketchController.h"
#include "engine/SketchPreviewPlayer.h"
#include "engine/SongSketch.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"
#include "ui/CommandRegistry.h"
#include "ui/HumToBandDialog.h"
#include "ui/MainComponent.h"
#include "ui/MainMenuModel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

struct ScopedTestDir
{
    explicit ScopedTestDir(const juce::String& label)
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("KantusSketch_" + label + "_"
                                + juce::String(juce::Time::currentTimeMillis())
                                + "_" + juce::String(juce::Random::getSystemRandom().nextInt(10000))))
    {
        dir.createDirectory();
    }

    ~ScopedTestDir() { dir.deleteRecursively(); }

    ScopedTestDir(const ScopedTestDir&) = delete;
    ScopedTestDir& operator=(const ScopedTestDir&) = delete;

    juce::File dir;
};

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var property(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);
    return {};
}

bool writeWavFile(const juce::File& file, const juce::AudioBuffer<float>& buffer, double sampleRate)
{
    file.deleteFile();
    auto output = file.createOutputStream();
    if (output == nullptr || ! output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(sampleRate)
                             .withNumChannels(buffer.getNumChannels())
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);
    if (writer == nullptr)
        return false;
    return writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
}

juce::AudioBuffer<float> makeSoundBuffer(double sampleRate = 48000.0)
{
    const int total = static_cast<int>(sampleRate * 4.5);
    juce::AudioBuffer<float> buffer(1, total);
    buffer.clear();

    const int start = static_cast<int>(sampleRate * 1.0);
    const int length = static_cast<int>(sampleRate * 2.0);
    const double amplitude = std::pow(10.0, -12.0 / 20.0);
    float* dst = buffer.getWritePointer(0);
    for (int i = 0; i < length && start + i < total; ++i) {
        const double t = static_cast<double>(i) / sampleRate;
        dst[start + i] = static_cast<float>(amplitude * std::sin(juce::MathConstants<double>::twoPi * 220.0 * t));
    }
    return buffer;
}

int countClips(const te::Edit& edit)
{
    int count = 0;
    for (auto* clipTrack : te::getClipTracks(edit))
        if (clipTrack != nullptr)
            count += clipTrack->getClips().size();
    return count;
}

int countStarterDemoClips(const te::Edit& edit)
{
    int count = 0;
    for (auto* clipTrack : te::getClipTracks(edit)) {
        if (clipTrack == nullptr)
            continue;
        for (auto* clip : clipTrack->getClips())
            if (clip != nullptr && static_cast<bool>(clip->state.getProperty("kantusStarterDemo", false)))
                ++count;
    }
    return count;
}

int countPlayerTracks(const te::Edit& edit)
{
    int count = 0;
    for (auto* track : te::getAllTracks(edit))
        if (track != nullptr && komites::KomitesController::isPlayerTrack(*track))
            ++count;
    return count;
}

te::AudioTrack* findAudioTrackByName(te::Edit& edit, const juce::String& name)
{
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->getName() == name)
            return track;
    return nullptr;
}

te::AudioTrack* findAudioTrackById(te::Edit& edit, const juce::String& idText)
{
    const auto id = te::EditItemID::fromString(idText);
    if (id.isInvalid())
        return nullptr;
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID == id)
            return track;
    return nullptr;
}

te::WaveAudioClip* findWaveClipInTrack(te::AudioTrack& track)
{
    if (track.getClips().isEmpty())
        return nullptr;
    for (auto* clip : track.getClips())
        if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip))
            return wave;
    return nullptr;
}

AudioToMidiResult makeBeatResult(double bpm,
                                 int beatCount,
                                 double firstBeatSeconds,
                                 double firstDownbeatSeconds,
                                 double durationSeconds)
{
    AudioToMidiResult result;
    result.ok = true;
    result.resolvedMode = AudioToMidiMode::melodyMonophonic;
    result.audioDurationSeconds = durationSeconds;
    result.beatGrid.ok = true;
    result.beatGrid.bpm = bpm;
    result.beatGrid.numerator = 4;
    result.beatGrid.denominator = 4;
    result.beatGrid.firstDownbeatSeconds = firstDownbeatSeconds;

    const double spb = 60.0 / bpm;
    for (int i = 0; i < beatCount; ++i)
        result.beatGrid.beatSeconds.push_back(firstBeatSeconds + static_cast<double>(i) * spb);

    const int nearest = [&]() {
        int best = 0;
        double bestDistance = std::abs(result.beatGrid.beatSeconds.front() - firstDownbeatSeconds);
        for (int i = 1; i < beatCount; ++i) {
            const double distance = std::abs(result.beatGrid.beatSeconds[static_cast<std::size_t>(i)]
                                              - firstDownbeatSeconds);
            if (distance < bestDistance) {
                bestDistance = distance;
                best = i;
            }
        }
        return best;
    }();
    for (int i = nearest; i < beatCount; i += 4)
        result.beatGrid.downbeatSeconds.push_back(result.beatGrid.beatSeconds[static_cast<std::size_t>(i)]);
    for (int i = nearest - 4; i >= 0; i -= 4)
        result.beatGrid.downbeatSeconds.push_back(result.beatGrid.beatSeconds[static_cast<std::size_t>(i)]);
    std::sort(result.beatGrid.downbeatSeconds.begin(), result.beatGrid.downbeatSeconds.end());
    return result;
}

DetectedChord makeChord(const juce::String& name, double startBeat, double endBeat)
{
    DetectedChord chord;
    chord.name = name;
    chord.startBeat = startBeat;
    chord.endBeat = endBeat;
    chord.confidence = 1.0f;
    return chord;
}

TranscribedNote makeNote(double startSeconds, double durationSeconds, int pitch)
{
    TranscribedNote note;
    note.startSeconds = startSeconds;
    note.durationSeconds = durationSeconds;
    note.pitch = pitch;
    note.velocity = 90;
    return note;
}

AudioToMidiResult makeBarsResult(int bars, const std::vector<int>& pitches, const std::vector<DetectedChord>& chords)
{
    AudioToMidiResult result;
    result.ok = true;
    result.resolvedMode = AudioToMidiMode::melodyMonophonic;
    result.audioDurationSeconds = static_cast<double>(bars) * 2.0 + 1.0;
    result.beatGrid.ok = true;
    result.beatGrid.bpm = 120.0;
    result.beatGrid.numerator = 4;
    result.beatGrid.denominator = 4;
    result.beatGrid.firstDownbeatSeconds = 0.0;

    const int beatCount = bars * 4 + 4;
    for (int i = 0; i < beatCount; ++i) {
        result.beatGrid.beatSeconds.push_back(static_cast<double>(i) * 0.5);
        if (i % 4 == 0)
            result.beatGrid.downbeatSeconds.push_back(static_cast<double>(i) * 0.5);
    }

    for (int bar = 0; bar < bars; ++bar) {
        const int pitch = bar < static_cast<int>(pitches.size()) ? pitches[static_cast<std::size_t>(bar)] : -1;
        if (pitch < 0)
            continue;
        result.notes.push_back(makeNote(static_cast<double>(bar) * 2.0 + 0.1, 0.4, pitch));
    }
    result.inferredChords = chords;
    return result;
}

juce::KeyPress shiftVKey()
{
    return juce::KeyPress('V', juce::ModifierKeys::shiftModifier, 0);
}

AudioToMidiResult makeBarsResultAtBpm(int bars, double bpm, const std::vector<DetectedChord>& chords)
{
    AudioToMidiResult result;
    result.ok = true;
    result.resolvedMode = AudioToMidiMode::melodyMonophonic;
    const double spb = 60.0 / bpm;
    const double barLength = 4.0 * spb;
    result.audioDurationSeconds = static_cast<double>(bars) * barLength + 1.0;
    result.beatGrid.ok = true;
    result.beatGrid.bpm = bpm;
    result.beatGrid.numerator = 4;
    result.beatGrid.denominator = 4;
    result.beatGrid.firstDownbeatSeconds = 0.0;

    const int beatCount = bars * 4 + 4;
    for (int i = 0; i < beatCount; ++i) {
        result.beatGrid.beatSeconds.push_back(static_cast<double>(i) * spb);
        if (i % 4 == 0)
            result.beatGrid.downbeatSeconds.push_back(static_cast<double>(i) * spb);
    }
    for (int bar = 0; bar < bars; ++bar)
        result.notes.push_back(makeNote(static_cast<double>(bar) * barLength + 0.1, 0.4, 60));
    result.inferredChords = chords;
    return result;
}

juce::AudioBuffer<float> makeVoiceMemoBuffer(double sampleRate)
{
    const int total = static_cast<int>(sampleRate * 5.0);
    juce::AudioBuffer<float> buffer(1, total);
    buffer.clear();
    const int start = static_cast<int>(sampleRate * 1.0);
    const int end = static_cast<int>(sampleRate * 4.0);
    for (int i = start; i < end && i < total; ++i) {
        const double t = static_cast<double>(i - start) / sampleRate;
        buffer.setSample(0, i,
                         static_cast<float>(0.25 * std::sin(juce::MathConstants<double>::twoPi * 220.0 * t)));
    }
    return buffer;
}

bool sameSections(const std::vector<SketchSection>& actual, const std::vector<SketchSection>& expected)
{
    if (actual.size() != expected.size())
        return false;
    for (std::size_t i = 0; i < actual.size(); ++i) {
        if (actual[i].name != expected[i].name
            || actual[i].startBar != expected[i].startBar
            || actual[i].bars != expected[i].bars)
            return false;
    }
    return true;
}

juce::String sectionsText(const std::vector<SketchSection>& sections)
{
    juce::StringArray parts;
    for (const auto& section : sections)
        parts.add(section.name + " " + juce::String(section.startBar) + "+" + juce::String(section.bars));
    return parts.joinIntoString(", ");
}

juce::AudioBuffer<float> makeHum6s(double sampleRate)
{
    const int total = static_cast<int>(sampleRate * 6.0);
    juce::AudioBuffer<float> buffer(1, total);
    buffer.clear();
    float* dst = buffer.getWritePointer(0);

    const int pitches[] = { 60, 64, 67, 72, 67, 64, 60 };
    const double start = 0.2;
    const double step = 0.75;
    const double length = 0.62;
    for (int n = 0; n < 7; ++n) {
        const double hz = 440.0 * std::pow(2.0, (static_cast<double>(pitches[n]) - 69.0) / 12.0);
        const int s0 = static_cast<int>(std::llround((start + static_cast<double>(n) * step) * sampleRate));
        const int s1 = std::min(total, s0 + static_cast<int>(std::llround(length * sampleRate)));
        double phase = 0.0;
        for (int s = s0; s < s1; ++s) {
            const double local = static_cast<double>(s - s0) / sampleRate;
            const double env = std::min(1.0, local / 0.02)
                               * std::min(1.0, (length - local) / 0.04);
            phase += juce::MathConstants<double>::twoPi * hz / sampleRate;
            const double sample = 0.3 * (std::sin(phase) + 0.35 * std::sin(2.0 * phase)
                                         + 0.1 * std::sin(3.0 * phase));
            dst[s] = static_cast<float>(sample * env);
        }
    }
    return buffer;
}

struct WavSummary
{
    double seconds = 0.0;
    float peak = 0.0f;
};

WavSummary readWavSummary(const juce::File& file)
{
    WavSummary summary;
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->sampleRate <= 0.0)
        return summary;

    summary.seconds = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
    const int channels = static_cast<int>(reader->numChannels);
    const int samples = static_cast<int>(std::min<juce::int64>(reader->lengthInSamples, 48000 * 10));
    juce::AudioBuffer<float> buffer(channels > 0 ? channels : 1, samples);
    buffer.clear();
    if (channels > 0 && samples > 0 && reader->read(&buffer, 0, samples, 0, true, channels > 1))
        summary.peak = buffer.getMagnitude(0, samples);
    return summary;
}

double goertzelPower(const juce::AudioBuffer<float>& buffer, int channel,
                     double sampleRate, double hz, int startSample, int numSamples)
{
    if (channel < 0 || channel >= buffer.getNumChannels() || sampleRate <= 0.0
        || numSamples <= 0 || startSample < 0
        || startSample + numSamples > buffer.getNumSamples())
        return 0.0;

    const double omega = juce::MathConstants<double>::twoPi * hz / sampleRate;
    const double coefficient = 2.0 * std::cos(omega);
    double s1 = 0.0;
    double s2 = 0.0;
    const float* data = buffer.getReadPointer(channel);
    for (int i = 0; i < numSamples; ++i)
    {
        const double s0 = static_cast<double>(data[startSample + i]) + coefficient * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    return s1 * s1 + s2 * s2 - s1 * s2 * coefficient;
}

} // namespace

void runSketchSelfTests(AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused(session);
    ScopedTestDir tempDir("sketch");

    // S1-1 the sound range skips silence
    {
        const auto buffer = makeSoundBuffer();
        const auto range = SongSketch::findSoundRange(buffer, 48000.0);
        const bool ok = std::abs(range.getStart() - 0.85) <= 0.03
                        && std::abs(range.getEnd() - 3.30) <= 0.03;
        check("S1-1 the sound range skips silence (range "
                  + juce::String(range.getStart(), 3) + ".." + juce::String(range.getEnd(), 3) + ")",
              ok);
    }

    // S1-2 trimming keeps the audio in place
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        const auto wavFile = tempDir.dir.getChildFile("sound.wav");
        const auto buffer = makeSoundBuffer();
        const bool wrote = writeWavFile(wavFile, buffer, 48000.0);

        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* clip = wrote && vocals != nullptr
                         ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 0.0))
                         : nullptr;
        const juce::int64 sizeBefore = wavFile.getSize();
        const juce::int64 modBefore = wavFile.getLastModificationTime().toMilliseconds();

        bool smallTrimIgnored = false;
        bool trimmed = false;
        bool inPlace = false;
        bool fileUntouched = false;

        if (clip != nullptr) {
            const auto initial = clip->getPosition();
            const auto smallRet = SongSketch::trimClipToSound(*clip, juce::Range<double>(0.1, 4.4));
            const auto afterSmall = clip->getPosition();
            smallTrimIgnored = ! smallRet
                               && afterSmall.getStart() == initial.getStart()
                               && afterSmall.getOffset() == initial.getOffset()
                               && afterSmall.getLength() == initial.getLength();

            juce::AudioBuffer<float> before;
            double rateBefore = 0.0;
            juce::String error;
            const bool extractedBefore = AudioToMidiWorkflow::extractClipAudio(edit, *clip, before, rateBefore, error);
            const auto soundRange = SongSketch::findSoundRange(before, rateBefore);
            trimmed = extractedBefore && SongSketch::trimClipToSound(*clip, soundRange);

            const auto pos = clip->getPosition();
            trimmed = trimmed
                      && std::abs(pos.getStart().inSeconds() - 0.85) <= 0.02
                      && std::abs(pos.getOffset().inSeconds() - 0.85) <= 0.02
                      && std::abs(pos.getLength().inSeconds() - 2.45) <= 0.02;

            juce::AudioBuffer<float> after;
            double rateAfter = 0.0;
            const bool extractedAfter = AudioToMidiWorkflow::extractClipAudio(edit, *clip, after, rateAfter, error);
            if (extractedBefore && extractedAfter && rateBefore > 0.0 && rateAfter > 0.0) {
                const int beforeIndex = static_cast<int>(std::llround(1.5 * rateBefore));
                const int afterIndex = static_cast<int>(std::llround((1.5 - 0.85) * rateAfter));
                if (beforeIndex >= 0 && beforeIndex < before.getNumSamples()
                    && afterIndex >= 0 && afterIndex < after.getNumSamples()) {
                    inPlace = std::abs(before.getSample(0, beforeIndex)
                                       - after.getSample(0, afterIndex)) < 1.0e-4f;
                }
            }

            fileUntouched = wavFile.getSize() == sizeBefore
                            && wavFile.getLastModificationTime().toMilliseconds() == modBefore;
        }

        check("S1-2 trimming keeps the audio in place",
              wrote && clip != nullptr && smallTrimIgnored && trimmed && inPlace && fileUntouched);
    }

    // S1-3 double and half tempo
    {
        AudioToMidiOptions options;
        options.mode = AudioToMidiMode::melodyMonophonic;
        options.preferOnnx = false;

        auto base = makeBeatResult(90.0, 16, 0.5, 0.5, 12.0);
        for (int i = 0; i < 4; ++i) {
            const double start = base.beatGrid.beatSeconds[static_cast<std::size_t>(i)];
            base.notes.push_back(makeNote(start, 0.35, 60 + i * 2));
        }
        base = AudioToMidiEngine::refinalise(base, options);

        const auto doubled = SongSketch::withTempoFactor(base, 2.0, options);
        const auto halved = SongSketch::withTempoFactor(base, 0.5, options);

        bool doubledOk = std::abs(doubled.beatGrid.bpm - 180.0) < 1.0e-6
                         && doubled.beatGrid.beatSeconds.size() == 31
                         && std::abs(doubled.beatGrid.firstDownbeatSeconds - 0.5) < 1.0e-6
                         && doubled.beatGrid.downbeatSeconds.size() == 8;
        if (doubledOk) {
            for (int i = 0; i < 8; ++i) {
                const double expected = doubled.beatGrid.beatSeconds[static_cast<std::size_t>(i * 4)];
                if (std::abs(doubled.beatGrid.downbeatSeconds[static_cast<std::size_t>(i)] - expected) > 1.0e-6)
                    doubledOk = false;
            }
        }

        bool halvedOk = std::abs(halved.beatGrid.bpm - 45.0) < 1.0e-6
                        && halved.beatGrid.beatSeconds.size() == 8
                        && std::abs(halved.beatGrid.firstDownbeatSeconds - 0.5) < 1.0e-6
                        && std::abs(halved.beatGrid.beatSeconds.front() - 0.5) < 1.0e-6
                        && halved.beatGrid.downbeatSeconds.size() == 2;
        if (halvedOk) {
            for (std::size_t i = 0; i < halved.beatGrid.downbeatSeconds.size(); ++i) {
                const double expected = halved.beatGrid.beatSeconds[i * 4];
                if (std::abs(halved.beatGrid.downbeatSeconds[i] - expected) > 1.0e-6)
                    halvedOk = false;
            }
        }

        bool notesOk = base.notes.size() == 4 && doubled.notes.size() == 4 && halved.notes.size() == 4;
        if (notesOk) {
            for (std::size_t i = 0; i < base.notes.size(); ++i) {
                if (std::abs(doubled.notes[i].startBeat - 2.0 * base.notes[i].startBeat) > 1.0e-6
                    || std::abs(halved.notes[i].startBeat - 0.5 * base.notes[i].startBeat) > 1.0e-6)
                    notesOk = false;
            }
        }

        check("S1-3 double and half tempo", doubledOk && halvedOk && notesOk);
    }

    // S1-4 beat 1 moves by one beat
    {
        AudioToMidiOptions options;
        options.mode = AudioToMidiMode::melodyMonophonic;
        options.preferOnnx = false;

        auto base = makeBeatResult(90.0, 16, 0.5, 0.5, 12.0);
        base.notes.push_back(makeNote(0.5, 0.3, 60));
        base = AudioToMidiEngine::refinalise(base, options);

        const auto shifted = SongSketch::withDownbeatShift(base, 1, options);
        const double expectedNext = base.beatGrid.beatSeconds[1];
        const bool plusOk = std::abs(shifted.beatGrid.firstDownbeatSeconds - expectedNext) < 1.0e-6
                            && ! shifted.beatGrid.downbeatSeconds.empty()
                            && std::abs(shifted.beatGrid.downbeatSeconds.front() - expectedNext) < 1.0e-6;

        auto atZero = makeBeatResult(90.0, 16, 0.0, 0.0, 12.0);
        atZero.notes.push_back(makeNote(0.0, 0.3, 60));
        atZero = AudioToMidiEngine::refinalise(atZero, options);
        const auto minus = SongSketch::withDownbeatShift(atZero, -1, options);
        const bool minusOk = std::abs(minus.beatGrid.firstDownbeatSeconds) < 1.0e-9
                             && minus.beatGrid.beatSeconds == atZero.beatGrid.beatSeconds
                             && minus.notes.size() == 1
                             && std::abs(minus.notes[0].startBeat - atZero.notes[0].startBeat) < 1.0e-9;

        check("S1-4 beat 1 moves by one beat", plusOk && minusOk);
    }

    // S1-5 sections are proposed from chords and pitch
    {
        const auto sixteen = makeBarsResult(16, std::vector<int>(16, 60),
                                            { makeChord("C", 0.0, 32.0), makeChord("Am", 32.0, 64.0) });
        const auto s1 = SongSketch::proposeSections(sixteen);
        const bool oneOk = sameSections(s1, { { "Verse", 0, 8 }, { "Chorus", 8, 8 } });

        std::vector<int> pitches(32, 60);
        for (int bar = 8; bar < 16; ++bar)
            pitches[static_cast<std::size_t>(bar)] = 63;
        for (int bar = 24; bar < 32; ++bar)
            pitches[static_cast<std::size_t>(bar)] = 63;
        const auto thirtyTwo = makeBarsResult(32, pitches, { makeChord("C", 0.0, 128.0) });
        const auto s2 = SongSketch::proposeSections(thirtyTwo);
        const bool twoOk = sameSections(s2, { { "Verse", 0, 8 }, { "Chorus", 8, 8 },
                                              { "Verse", 16, 8 }, { "Chorus", 24, 8 } });

        std::vector<int> pitched(10, -1);
        for (int bar = 2; bar < 10; ++bar)
            pitched[static_cast<std::size_t>(bar)] = 60;
        const auto introResult = makeBarsResult(10, pitched, { makeChord("C", 0.0, 40.0) });
        const auto s3 = SongSketch::proposeSections(introResult);
        const bool threeOk = sameSections(s3, { { "Intro", 0, 2 }, { "Verse", 2, 8 } });

        const auto six = makeBarsResult(6, std::vector<int>(6, 60), { makeChord("C", 0.0, 24.0) });
        const auto s4 = SongSketch::proposeSections(six);
        const bool fourOk = sameSections(s4, { { "Verse", 0, 6 } });

        check("S1-5 sections are proposed from chords and pitch ("
                  + sectionsText(s1) + " | " + sectionsText(s2) + " | "
                  + sectionsText(s3) + " | " + sectionsText(s4) + ")",
              oneOk && twoOk && threeOk && fourOk);
    }

    // S1-6 a blank project is recognised
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& host = testSession.getPluginHostManager();
        auto& project = testSession.getProjectController();

        project.resetToStarterDemo(host);
        const bool starterBlank = SongSketch::isBlankForSketch(edit);

        project.resetToEmptyProject(host);
        const bool emptyBlank = SongSketch::isBlankForSketch(edit);

        project.resetToStarterDemo(host);
        const auto wavFile = tempDir.dir.getChildFile("blank-import.wav");
        const bool wrote = writeWavFile(wavFile, makeSoundBuffer(), 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        const bool imported = wrote && vocals != nullptr
                              && project.importAudioFile(*vocals, wavFile, 0.0) != nullptr;
        const bool clipMakesBusy = imported && ! SongSketch::isBlankForSketch(edit);

        project.resetToStarterDemo(host);
        const auto marker = MarkerController::add(edit, "Verse", 0.0, 16.0);
        const bool sectionMakesBusy = marker.ok && ! SongSketch::isBlankForSketch(edit);

        project.resetToStarterDemo(host);
        auto* player = testSession.getKomitesController() != nullptr
                           ? testSession.getKomitesController()->createPlayer("bass_slap")
                           : nullptr;
        const bool playerMakesBusy = player != nullptr && ! SongSketch::isBlankForSketch(edit);

        check("S1-6 a blank project is recognised",
              starterBlank && emptyBlank && clipMakesBusy && sectionMakesBusy && playerMakesBusy);
    }

    // S1-7 a song sketch is one undo step
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());

        const auto wavFile = tempDir.dir.getChildFile("hum-s1-7.wav");
        auto humBuffer = makeSoundBuffer();
        const bool wrote = writeWavFile(wavFile, humBuffer, 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* humClip = wrote && vocals != nullptr
                            ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 0.0))
                            : nullptr;

        std::vector<int> pitches(16, 60);
        std::vector<DetectedChord> chords { makeChord("C", 0.0, 32.0), makeChord("Am", 32.0, 64.0) };
        const auto result = makeBarsResult(16, pitches, chords);
        const auto proposed = SongSketch::proposeSections(result);

        SketchApplyOptions options;
        options.sections = proposed;
        options.writeSections = true;
        options.muteMelody = true;
        options.replaceStarterDemo = true;
        options.undoLabel = "Song from a Hum";
        options.apply.writeMidi = true;
        options.apply.writePitchBends = false;
        options.apply.applyTempo = true;
        options.apply.applyChords = true;
        options.apply.buildBackingBand = true;
        options.apply.bandFeel = "warm pop";
        options.apply.bandInstruments = juce::StringArray { "drums", "bass" };
        options.apply.asyncInstrumentLoad = false;

        const auto receipt = humClip != nullptr
                                 ? SongSketch::applySongSketch(testSession, *humClip, result, options)
                                 : SketchApplyReceipt();
        testSession.flushPendingDocumentChanges();

        const bool undoLabelOk = edit.getUndoManager().getUndoDescription() == "Song from a Hum";
        const bool demoGone = countStarterDemoClips(edit) == 0;

        const auto sections = ArrangementController::getSections(edit);
        const bool sectionsOk = sections.size() == 2
                                && sections[0].name == "Verse"
                                && sections[1].name == "Chorus"
                                && std::abs(sections[0].startBeat) < 0.05
                                && std::abs(sections[1].startBeat - 32.0) < 0.05
                                && std::abs(sections[0].endBeat - 32.0) < 0.05
                                && std::abs(sections[1].endBeat - 64.0) < 0.05;

        auto* melodyTrack = findAudioTrackById(edit, receipt.apply.midiTrackId);
        const bool melodyMuted = melodyTrack != nullptr && project.isTrackMuted(*melodyTrack);

        auto* controller = testSession.getKomitesController();
        const auto players = controller != nullptr ? controller->getPlayerTracks()
                                                   : juce::Array<te::AudioTrack*>();
        bool styleOk = controller != nullptr && players.size() == 2;
        if (styleOk) {
            for (auto* playerTrack : players) {
                const auto state = playerTrack != nullptr ? controller->getState(*playerTrack)
                                                          : std::optional<komites::KomitesController::PlayerState>();
                if (! state.has_value() || ! state->styleText.endsWith(", warm pop"))
                    styleOk = false;
            }
        }

        bool undoOk = false;
        if (receipt.ok) {
            edit.getUndoManager().undo();
            testSession.flushPendingDocumentChanges();
            const bool demoBack = countStarterDemoClips(edit) >= 1;
            const bool noSections = ArrangementController::getSections(edit).empty();
            const bool noPlayers = countPlayerTracks(edit) == 0;
            const bool noMelody = findAudioTrackById(edit, receipt.apply.midiTrackId) == nullptr;
            undoOk = demoBack && noSections && noPlayers && noMelody;
        }

        check("S1-7 a song sketch is one undo step",
              wrote && humClip != nullptr && receipt.ok
                  && receipt.sectionsWritten == 2
                  && undoLabelOk && demoGone && sectionsOk && melodyMuted && styleOk && undoOk);
    }

    // S1-7b a beat is played by a kit in place of the recording, and the players hear the song with it
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());

        const auto wavFile = tempDir.dir.getChildFile("beat-s1-7.wav");
        const bool wrote = writeWavFile(wavFile, makeSoundBuffer(), 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* clip = wrote && vocals != nullptr
                         ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 0.0))
                         : nullptr;

        auto result = makeBarsResult(8, std::vector<int>(8, 36), {});
        result.resolvedMode = AudioToMidiMode::drumsPercussion;

        const auto doubled = SongSketch::withTempoFactor(result, 2.0, {});
        const auto shifted = SongSketch::withDownbeatShift(result, 1, {});
        const bool gridOk = std::abs(doubled.beatGrid.bpm - 240.0) < 1.0e-6
                            && std::abs(shifted.beatGrid.firstDownbeatSeconds - 0.5) < 1.0e-6
                            && doubled.inferredChords.empty() && doubled.keyEstimate.displayName.isEmpty();

        SketchApplyOptions options;
        options.sections = SongSketch::proposeSections(result);
        options.muteMelody = false;
        options.replaceStarterDemo = true;
        options.undoLabel = "Song from a Beat";
        options.apply.writeMidi = true;
        options.apply.applyTempo = true;
        options.apply.applyChords = true;
        options.apply.buildBackingBand = true;
        options.apply.bandInstruments = juce::StringArray { "bass" };
        options.apply.asyncInstrumentLoad = false;

        const auto receipt = clip != nullptr ? SongSketch::applySongSketch(testSession, *clip, result, options)
                                             : SketchApplyReceipt();
        testSession.flushPendingDocumentChanges();

        auto* kit = findAudioTrackById(edit, receipt.apply.midiTrackId);
        const auto tracks = te::getAudioTracks(edit);
        const bool placeOk = kit != nullptr && kit->getName() == "Drum Kit" && ! project.isTrackMuted(*kit)
                             && tracks.indexOf(kit) == tracks.indexOf(vocals) + 1;
        const bool recordingSilent = clip != nullptr && clip->isMuted();

        auto* controller = testSession.getKomitesController();
        const auto players = controller != nullptr ? controller->getPlayerTracks() : juce::Array<te::AudioTrack*>();
        const auto state = players.size() == 1 ? controller->getState(*players.getFirst())
                                               : std::optional<komites::KomitesController::PlayerState>();
        const bool hearsKit = state.has_value() && kit != nullptr
                              && state->listensTo.isEmpty();

        edit.getUndoManager().undo();
        testSession.flushPendingDocumentChanges();
        const bool undoOk = clip != nullptr && ! clip->isMuted()
                            && findAudioTrackById(edit, receipt.apply.midiTrackId) == nullptr;

        check("S1-7b a kit plays a beat in place of the recording (grid " + juce::String((int) gridOk) + ", place "
                  + juce::String((int) placeOk) + ", silent " + juce::String((int) recordingSilent) + ", hears "
                  + juce::String((int) hearsKit) + ", undo " + juce::String((int) undoOk) + ")",
              receipt.ok && gridOk && placeOk && recordingSilent && hearsKit && undoOk);
    }

    // S1-7c the music's first downbeat lands on a bar line, whatever comes before it in the recording
    {
        struct Case
        {
            juce::String name;
            double clipStart;    // seconds; what lies before it was silence when cut is set
            bool cut;
            bool pickup;         // a note half a second before the downbeat
            bool otherMusic;     // the song already holds a region
            double downbeatBeat;
            double tempoBeat;
        };
        const double bpm = 96.0;
        const double downbeat = 0.61;
        const Case cases[] = {
            { "silence first", 0.0, false, false, false, 0.0, 0.0 },
            { "five silent seconds", 5.0, true, false, false, 0.0, 0.0 },
            { "a pickup", 0.0, false, true, false, 4.0, 0.0 },
            { "recorded at bar 3", 4.0, false, false, false, 8.0, 0.0 },
            { "in a song", 4.3, false, false, true, 8.0, 8.0 },
        };

        for (const auto& c : cases) {
            AudioSession testSession(false);
            auto& edit = testSession.getEdit();
            auto& project = testSession.getProjectController();
            const auto wavFile = tempDir.dir.getChildFile("hum-bars.wav");
            juce::AudioBuffer<float> silence(1, 20 * 48000);
            silence.clear();
            const bool wrote = writeWavFile(wavFile, silence, 48000.0);
            auto* track = project.addAudioTrack("Hum");
            auto* clip = wrote && track != nullptr
                             ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*track, wavFile, c.cut ? 0.0 : 2.0 * c.clipStart))
                             : nullptr;
            if (clip == nullptr) {
                check("S1-7c the downbeat lands on a bar line: " + c.name, false);
                continue;
            }
            const bool trimmed = ! c.cut || SongSketch::trimClipToSound(*clip, { c.clipStart, 20.0 });
            if (c.otherMusic)
                if (auto* other = project.addAudioTrack("Other"))
                    other->insertMIDIClip("Other", { te::TimePosition(), te::TimePosition::fromSeconds(2.0) }, nullptr);

            AudioToMidiResult result;
            result.ok = true;
            result.resolvedMode = AudioToMidiMode::melodyMonophonic;
            result.audioDurationSeconds = 8.0;
            result.beatGrid.ok = true;
            result.beatGrid.bpm = bpm;
            result.beatGrid.numerator = 4;
            result.beatGrid.denominator = 4;
            result.beatGrid.firstDownbeatSeconds = downbeat;
            for (int i = 0; i < 12; ++i)
                result.beatGrid.beatSeconds.push_back(downbeat + i * 60.0 / bpm);
            if (c.pickup)
                result.notes.push_back(makeNote(downbeat - 0.5, 0.3, 67));
            for (int bar = 0; bar < 2; ++bar)
                result.notes.push_back(makeNote(downbeat + bar * 4.0 * 60.0 / bpm, 0.4, 60 + bar));
            const double firstBar = AudioToMidiWorkflow::firstBarBeat(result);
            result.inferredChords = { makeChord("C", 0.0, firstBar + 4.0), makeChord("Am", firstBar + 4.0, firstBar + 8.0) };

            SketchApplyOptions options;
            options.sections = { { "Verse", 0, 2 } };
            options.undoLabel = "Song from a Hum";
            options.apply.writePitchBends = false;
            options.apply.applyTempo = true;
            options.apply.applyChords = true;
            options.apply.asyncInstrumentLoad = false;

            const auto before = clip->getPosition();
            const auto receipt = SongSketch::applySongSketch(testSession, *clip, result, options);
            testSession.flushPendingDocumentChanges();

            const TempoMapController tempo(edit);
            const auto points = tempo.getTempoPoints();
            const auto sections = ArrangementController::getSections(edit);
            const auto chords = ChordController::getChords(edit);
            auto* notes = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, te::EditItemID::fromString(receipt.apply.midiClipId)));

            const auto now = clip->getPosition();
            const double contentStart = now.getStart().inSeconds() - now.getOffset().inSeconds();
            const double soundStart = contentStart + before.getOffset().inSeconds() + downbeat;
            const double soundBeat = edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(soundStart)).inBeats();
            const bool soundOk = std::abs(soundBeat - c.downbeatBeat) < 1.0e-3;
            const bool tempoOk = ! points.empty() && std::abs(points.back().startBeat - c.tempoBeat) < 1.0e-6
                                 && points.size() == (c.tempoBeat > 0.0 ? 2u : 1u)
                                 && std::abs(points.back().bpm - bpm) < 1.0e-6;
            const bool sectionOk = sections.size() == 1 && std::abs(sections[0].startBeat - c.downbeatBeat) < 1.0e-6;
            const bool chordsOk = chords.size() == 2 && std::abs(chords[0].startBeat - c.downbeatBeat) < 1.0e-3
                                  && std::abs(chords[1].startBeat - c.downbeatBeat - 4.0) < 1.0e-3;
            bool notesOk = notes != nullptr && notes->getSequence().getNumNotes() == (c.pickup ? 3 : 2);
            if (notesOk) {
                const double clipBeat = notes->getStartBeat().inBeats();
                const auto beatOf = [&](int index) { return clipBeat + notes->getSequence().getNote(index)->getStartBeat().inBeats(); };
                notesOk = std::abs(clipBeat - c.downbeatBeat + (c.pickup ? 1.0 : 0.0)) < 1.0e-3
                          && std::abs(beatOf(c.pickup ? 1 : 0) - c.downbeatBeat) < 1.0e-3
                          && (! c.pickup || std::abs(beatOf(0) - (c.downbeatBeat - 0.8)) < 1.0e-3);
            }

            undo::step(edit, [&edit] { return edit.getUndoManager().undo(); });
            testSession.flushPendingDocumentChanges();
            const auto back = clip->getPosition();
            const bool undoOk = std::abs((back.getStart() - before.getStart()).inSeconds()) < 1.0e-6
                                && std::abs((back.getOffset() - before.getOffset()).inSeconds()) < 1.0e-6
                                && std::abs((back.getLength() - before.getLength()).inSeconds()) < 1.0e-6
                                && std::abs(tempo.getBpmAtBeat(0.0) - 120.0) < 1.0e-6;

            check("S1-7c the downbeat lands on a bar line: " + c.name + " (sound at beat " + juce::String(soundBeat, 3)
                      + ", tempo " + juce::String((int) tempoOk) + ", section " + juce::String((int) sectionOk) + ", chords "
                      + juce::String((int) chordsOk) + ", notes " + juce::String((int) notesOk) + ", undo " + juce::String((int) undoOk) + ")",
                  trimmed && receipt.ok && soundOk && tempoOk && sectionOk && chordsOk && notesOk && undoOk);
        }
    }

    // S1-7d the chord line has one entry for each bar, and comes back as the same chords
    {
        auto result = makeBarsResult(6, {}, { makeChord("C", 0.0, 9.0), makeChord("Am", 9.0, 13.0), makeChord("F", 13.0, 15.0),
                                              makeChord("G", 15.0, 17.0) });
        result.beatGrid.firstDownbeatSeconds = 0.5; // one beat of pickup
        const auto line = AudioToMidiWorkflow::formatChordStrip(result);
        const auto read = AudioToMidiWorkflow::parseChordStripOverride(line, 4.0, 16.0);
        check("S1-7d the chord line goes bar by bar (" + line + ")",
              line == "C | C | Am | F G" && read.size() == 5 && std::abs(read[2].startBeat - 8.0) < 1.0e-6
                  && std::abs(read[4].startBeat - 14.0) < 1.0e-6);
    }

    // S1-8 a song with sections keeps them
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());

        const auto wavFile = tempDir.dir.getChildFile("hum-s1-8.wav");
        const bool wrote = writeWavFile(wavFile, makeSoundBuffer(), 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* humClip = wrote && vocals != nullptr
                            ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 0.0))
                            : nullptr;

        const auto existing = MarkerController::add(edit, "Intro", 0.0, 8.0);
        auto result = makeBeatResult(120.0, 8, 0.0, 0.0, 5.0);
        result.ok = true;
        result.resolvedMode = AudioToMidiMode::melodyMonophonic;

        SketchApplyOptions options;
        options.sections = { { "Verse", 0, 8 } };
        options.writeSections = true;
        options.muteMelody = false;
        options.replaceStarterDemo = false;
        options.apply.writeMidi = false;
        options.apply.applyTempo = false;
        options.apply.applyChords = false;
        options.apply.buildBackingBand = false;
        options.apply.asyncInstrumentLoad = false;

        const auto receipt = humClip != nullptr
                                 ? SongSketch::applySongSketch(testSession, *humClip, result, options)
                                 : SketchApplyReceipt();
        const auto sections = ArrangementController::getSections(edit);

        check("S1-8 a song with sections keeps them",
              wrote && humClip != nullptr && existing.ok && receipt.ok
                  && receipt.sectionsWritten == 0
                  && sections.size() == 1
                  && sections[0].name == "Intro");
    }

    // S1-9 M4A is read
    {
        const auto m4aFile = tempDir.dir.getChildFile("tone.m4a");
        juce::AudioBuffer<float> tone(1, 48000);
        for (int i = 0; i < tone.getNumSamples(); ++i) {
            const double t = static_cast<double>(i) / 48000.0;
            tone.setSample(0, i, static_cast<float>(0.5 * std::sin(juce::MathConstants<double>::twoPi * 440.0 * t)));
        }

        juce::String writeError;
        const bool wroteM4a = writeAacM4a(m4aFile, tone, 48000.0, 192, &writeError);

        const auto wavFile = tempDir.dir.getChildFile("tone-decoded.wav");
        juce::String decodeError;
        const bool decoded = wroteM4a && decodeToWav(m4aFile, wavFile, &decodeError);
        const auto summary = decoded ? readWavSummary(wavFile) : WavSummary();
        const bool wavOk = decoded && std::abs(summary.seconds - 1.0) <= 0.06 && summary.peak > 0.3f;

        const auto txtFile = tempDir.dir.getChildFile("notes.txt");
        txtFile.replaceWithText("not audio");
        juce::String txtError;
        const bool txtRejected = ! decodeToWav(txtFile, tempDir.dir.getChildFile("notes-out.wav"), &txtError)
                                 && txtError == "Could not read " + txtFile.getFileName() + ".";

        const auto emptyFile = tempDir.dir.getChildFile("empty.m4a");
        emptyFile.deleteFile();
        {
            auto stream = emptyFile.createOutputStream();
            if (stream != nullptr)
                stream->flush();
        }
        juce::String emptyError;
        const bool emptyRejected = ! decodeToWav(emptyFile, tempDir.dir.getChildFile("empty-out.wav"), &emptyError)
                                   && emptyError == emptyFile.getFileName() + " has no audio.";

        AudioSession testSession(false);
        juce::String convertError;
        const auto converted = SongSketch::convertForImport(testSession, m4aFile, &convertError);
        const bool convertOk = converted.existsAsFile()
                               && converted.getFileExtension().equalsIgnoreCase(".wav")
                               && converted.getParentDirectory() == testSession.getImportedAudioFolder();

        check("S1-9 M4A is read", wroteM4a && wavOk && txtRejected && emptyRejected && convertOk);
    }

    // S1-10 audio.songSketch
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        const auto humFile = tempDir.dir.getChildFile("hum6s.wav");
        const bool wrote = writeWavFile(humFile, makeHum6s(48000.0), 48000.0);

        CommandService service(testSession);
        auto makeArgs = [&]() {
            auto args = makeObject();
            setProp(args, "filePath", humFile.getFullPathName());
            setProp(args, "preferOnnx", false);
            setProp(args, "applyTempo", true);
            return args;
        };

        const int tracksBefore = te::getAudioTracks(edit).size();
        const int clipsBefore = countClips(edit);
        auto dryArgs = makeArgs();
        setProp(dryArgs, "dryRun", true);
        const auto dryResult = service.execute("audio.songSketch", dryArgs);
        const auto* drySections = property(dryResult.readback, "sections").getArray();
        const double dryBpm = static_cast<double>(property(dryResult.readback, "bpm"));
        const bool dryOk = wrote && dryResult.status == "applied"
                           && drySections != nullptr && ! drySections->isEmpty()
                           && dryBpm > 0.0
                           && te::getAudioTracks(edit).size() == tracksBefore
                           && countClips(edit) == clipsBefore;

        auto realArgs = makeArgs();
        const auto realResult = service.execute("audio.songSketch", realArgs);
        testSession.flushPendingDocumentChanges();
        const bool realOk = realResult.status == "applied_verified"
                            && property(realResult.readback, "undo").toString() == "Song from a Hum"
                            && edit.getUndoManager().getUndoDescription() == "Song from a Hum";

        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* importedClip = vocals != nullptr ? findWaveClipInTrack(*vocals) : nullptr;
        const juce::String clipId = importedClip != nullptr ? importedClip->itemID.toString() : juce::String();

        bool tempoOk = false;
        if (realOk && clipId.isNotEmpty()) {
            edit.getUndoManager().undo();
            testSession.flushPendingDocumentChanges();

            auto clipArgs = makeObject();
            setProp(clipArgs, "clipId", clipId);
            setProp(clipArgs, "preferOnnx", false);
            setProp(clipArgs, "applyTempo", true);

            auto factorOneArgs = clipArgs;
            setProp(factorOneArgs, "tempoFactor", 1.0);
            const auto oneResult = service.execute("audio.songSketch", factorOneArgs);
            testSession.flushPendingDocumentChanges();
            const double bpmOne = static_cast<double>(property(oneResult.readback, "bpm"));
            const double firstBeatOne = static_cast<double>(property(oneResult.readback, "firstSectionBeat"));
            const double tempoOne = edit.tempoSequence.getTempoAt(
                te::BeatPosition::fromBeats(std::max(0.0, firstBeatOne))).getBpm();
            const bool oneOk = oneResult.status == "applied_verified"
                               && property(oneResult.readback, "undo").toString() == "Song from a Hum"
                               && bpmOne > 0.0;

            if (oneOk) {
                edit.getUndoManager().undo();
                testSession.flushPendingDocumentChanges();
            }

            auto factorTwoArgs = clipArgs;
            setProp(factorTwoArgs, "tempoFactor", 2.0);
            const auto twoResult = service.execute("audio.songSketch", factorTwoArgs);
            testSession.flushPendingDocumentChanges();
            const double bpmTwo = static_cast<double>(property(twoResult.readback, "bpm"));
            const double firstBeatTwo = static_cast<double>(property(twoResult.readback, "firstSectionBeat"));
            const double tempoTwo = edit.tempoSequence.getTempoAt(
                te::BeatPosition::fromBeats(std::max(0.0, firstBeatTwo))).getBpm();
            const bool twoOk = twoResult.status == "applied_verified"
                               && std::abs(bpmTwo - 2.0 * bpmOne) < 1.0e-9
                               && tempoTwo > tempoOne + 1.0e-6;

            if (twoOk)
                edit.getUndoManager().undo();
            testSession.flushPendingDocumentChanges();
            tempoOk = oneOk && twoOk;
        }

        check("S1-10 audio.songSketch", wrote && dryOk && realOk && tempoOk);
    }

    // S2-1 the preview keeps the level safe
    {
        const double humRate = 44100.0;
        const double outRate = 48000.0;
        juce::AudioBuffer<float> hum(1, static_cast<int>(humRate * 3.0));
        for (int i = 0; i < hum.getNumSamples(); ++i)
        {
            const double t = static_cast<double>(i) / humRate;
            hum.setSample(0, i, static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * 220.0 * t)));
        }

        const auto result = makeBeatResult(120.0, 8, 0.0, 0.0, 3.0);
        const auto out = renderSketchPreview(hum, humRate, result, outRate);
        const int expectedSamples = static_cast<int>(std::llround((3.0 + 0.5) * outRate));
        float peak = 0.0f;
        for (int channel = 0; channel < out.getNumChannels(); ++channel)
            peak = std::max(peak, out.getMagnitude(channel, 0, out.getNumSamples()));

        const bool ok = out.getNumChannels() == 2
                        && std::abs(out.getNumSamples() - expectedSamples) <= 4
                        && peak <= 0.8911f && peak > 0.8f;
        check("S2-1 the preview keeps the level safe", ok);
    }

    // S2-2 the preview plays the chords
    {
        const double rate = 48000.0;
        juce::AudioBuffer<float> hum(1, static_cast<int>(rate * 4.0));
        hum.clear();
        auto result = makeBeatResult(120.0, 16, 0.0, 0.0, 4.0);
        result.inferredChords.push_back(makeChord("Am", 0.0, 8.0));

        const auto out = renderSketchPreview(hum, rate, result, rate);
        const int start = static_cast<int>(0.1 * rate);
        const int end = static_cast<int>(3.9 * rate);
        const int count = end - start;
        double sumSquares = 0.0;
        for (int i = start; i < end; ++i)
        {
            const double sample = static_cast<double>(out.getSample(0, i));
            sumSquares += sample * sample;
        }
        const double rms = count > 0 ? std::sqrt(sumSquares / static_cast<double>(count)) : 0.0;
        const double power220 = goertzelPower(out, 0, rate, 220.0, start, count);
        const double powerOther = goertzelPower(out, 0, rate, 207.65, start, count);

        const bool ok = rms > 0.01 && power220 > 4.0 * powerOther;
        check("S2-2 the preview plays the chords", ok);
    }

    // S2-3 the preview clicks on the beats
    {
        const double rate = 48000.0;
        juce::AudioBuffer<float> hum(1, static_cast<int>(rate * 4.0));
        hum.clear();
        const auto result = makeBeatResult(120.0, 8, 0.0, 0.0, 4.0);
        const auto out = renderSketchPreview(hum, rate, result, rate);

        bool peaksOk = true;
        bool gapsOk = true;
        const int burstSamples = static_cast<int>(0.010 * rate);
        const int gapStartOffset = static_cast<int>(0.24 * rate);
        const int gapEndOffset = static_cast<int>(0.26 * rate);
        for (double beat : result.beatGrid.beatSeconds)
        {
            if (beat < 0.0 || beat >= 4.0)
                continue;

            const int beatIndex = static_cast<int>(std::llround(beat * rate));
            const int peakEnd = std::min(out.getNumSamples(), beatIndex + burstSamples);
            float peak = 0.0f;
            for (int i = std::max(0, beatIndex); i < peakEnd; ++i)
                peak = std::max(peak, std::abs(out.getSample(0, i)));
            if (peak <= 0.1f)
                peaksOk = false;

            const int gapStart = std::min(out.getNumSamples(), beatIndex + gapStartOffset);
            const int gapEnd = std::min(out.getNumSamples(), beatIndex + gapEndOffset);
            double sumSquares = 0.0;
            const int gapCount = gapEnd - gapStart;
            for (int i = gapStart; i < gapEnd; ++i)
            {
                const double sample = static_cast<double>(out.getSample(0, i));
                sumSquares += sample * sample;
            }
            const double rms = gapCount > 0 ? std::sqrt(sumSquares / static_cast<double>(gapCount)) : 0.0;
            if (rms >= 0.01)
                gapsOk = false;
        }

        check("S2-3 the preview clicks on the beats", peaksOk && gapsOk);
    }

    // S2-4 the player plays and stops
    {
        AudioSession testSession(false);
        auto& player = testSession.getSketchPreviewPlayer();
        player.setTestMode(true);

        const int rate = 48000;
        const int totalSamples = rate / 2;
        auto first = std::make_shared<juce::AudioBuffer<float>>(2, totalSamples);
        for (int i = 0; i < totalSamples; ++i)
        {
            first->setSample(0, i, static_cast<float>(i) / static_cast<float>(totalSamples));
            first->setSample(1, i, static_cast<float>(totalSamples - i) / static_cast<float>(totalSamples));
        }
        std::weak_ptr<juce::AudioBuffer<float>> weakFirst = first;

        const int block = 512;
        std::vector<float> left(block, 0.0f);
        std::vector<float> right(block, 0.0f);
        float* channels[2] = { left.data(), right.data() };

        juce::String error;
        const bool played = player.play(first, 48000.0, &error);
        bool firstBlockOk = played;
        if (played)
        {
            player.processForTest(channels, 2, block);
            for (int i = 0; i < block; ++i)
                if (left[static_cast<std::size_t>(i)] != first->getSample(0, i)
                    || right[static_cast<std::size_t>(i)] != first->getSample(1, i))
                    firstBlockOk = false;
        }

        player.stop();
        std::fill(left.begin(), left.end(), 1.0f);
        std::fill(right.begin(), right.end(), 1.0f);
        player.processForTest(channels, 2, block);
        bool stoppedZero = true;
        for (int i = 0; i < block; ++i)
            if (left[static_cast<std::size_t>(i)] != 0.0f || right[static_cast<std::size_t>(i)] != 0.0f)
                stoppedZero = false;

        bool endStops = player.play(first, 48000.0, &error);
        if (endStops)
            for (int b = 0; b < 48 && player.isPlaying(); ++b)
                player.processForTest(channels, 2, block);
        endStops = endStops && !player.isPlaying();

        auto second = std::make_shared<juce::AudioBuffer<float>>(1, totalSamples);
        for (int i = 0; i < totalSamples; ++i)
            second->setSample(0, i, 0.25f + static_cast<float>(i) / static_cast<float>(totalSamples) * 0.5f);

        const bool secondPlayed = player.play(second, 48000.0, &error);
        bool secondBlockOk = secondPlayed;
        if (secondPlayed)
        {
            player.processForTest(channels, 2, block);
            for (int i = 0; i < block; ++i)
                if (left[static_cast<std::size_t>(i)] != second->getSample(0, i)
                    || right[static_cast<std::size_t>(i)] != second->getSample(0, i))
                    secondBlockOk = false;
        }
        first.reset();
        const bool heldUntilCallback = !weakFirst.expired();
        player.stop();
        const bool releasedOld = weakFirst.expired();

        player.setTestMode(false);
        check("S2-4 the player plays and stops",
              played && firstBlockOk && stoppedZero && endStops
                  && secondPlayed && secondBlockOk && heldUntilCallback && releasedOld);
    }

    // S2-5 no device, no preview
    {
        AudioSession testSession(false);
        auto& player = testSession.getSketchPreviewPlayer();
        auto audio = std::make_shared<juce::AudioBuffer<float>>(1, 4800);
        audio->clear();
        juce::String error;
        const bool played = player.play(audio, 48000.0, &error);
        const bool ok = !played && error == "No audio device for the preview." && !player.isPlaying();
        check("S2-5 no device, no preview", ok);
    }

    // S2-6 Sketch starts with the click off
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        if (auto* initialVocals = findAudioTrackByName(edit, "Vocals"))
        {
            project.setTrackArmed(*initialVocals, false);
            project.setTrackMonitoring(*initialVocals, false);
        }
        if (! testSession.isMetronomeEnabled())
            testSession.toggleMetronome();
        testSession.setCountInMode(RecordController::CountInMode::barCount(1));
        testSession.setCycleEnabled(true);
        testSession.setPositionBeats(8.0);

        struct FakeSketch
        {
            int startIndex = -1;
            bool recording = false;
            bool startResult = true;
        };
        FakeSketch fake;
        SketchController::Hooks hooks;
        hooks.startRecording = [&fake](int index) {
            fake.startIndex = index;
            if (fake.startResult)
                fake.recording = true;
            return fake.startResult;
        };
        hooks.isRecording = [&fake] { return fake.recording; };
        hooks.stop = [&fake] { fake.recording = false; };

        auto& controller = testSession.getSketchController();
        controller.setHooksForTest(hooks);
        const auto started = controller.start(-1);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        const int vocalsIndex = vocals != nullptr ? te::getAudioTracks(edit).indexOf(vocals) : -1;
        const double beatAtStart = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
        const bool startOk = started.ok && countStarterDemoClips(edit) == 0
                             && std::abs(beatAtStart) <= 1.0e-4
                             && vocals != nullptr && project.isTrackArmed(*vocals)
                             && !testSession.isMetronomeEnabled()
                             && testSession.getCountInMode().isOff()
                             && !testSession.isCycleEnabled()
                             && fake.startIndex == vocalsIndex && vocalsIndex >= 0;

        controller.cancel();
        const bool restored = testSession.isMetronomeEnabled()
                              && !testSession.getCountInMode().isOff()
                              && testSession.isCycleEnabled()
                              && vocals != nullptr && !project.isTrackArmed(*vocals);

        fake.startResult = false;
        fake.recording = false;
        fake.startIndex = -1;
        const auto failed = controller.start(-1);
        const bool failedOk = !failed.ok && failed.code == "could_not_start"
                              && failed.message == "Recording could not start."
                              && testSession.isMetronomeEnabled()
                              && !testSession.getCountInMode().isOff()
                              && testSession.isCycleEnabled()
                              && vocals != nullptr && !project.isTrackArmed(*vocals)
                              && fake.startIndex == vocalsIndex;
        fake.startResult = true;

        fake.recording = true;
        const auto recordingRefused = controller.start(-1);
        const bool recordingOk = !recordingRefused.ok && recordingRefused.code == "recording"
                                 && recordingRefused.message == "Stop recording first.";
        fake.recording = false;

        bool rehearsalBusyOk = false;
        if (auto* rehearsal = testSession.getRehearsalController())
        {
            bool rehearsalRecording = false;
            RehearsalController::Hooks rehearsalHooks;
            rehearsalHooks.startRecording = [&rehearsalRecording](int) {
                rehearsalRecording = true;
                return true;
            };
            rehearsalHooks.isRecording = [&rehearsalRecording] { return rehearsalRecording; };
            rehearsalHooks.stop = [&rehearsalRecording] { rehearsalRecording = false; };
            rehearsalHooks.play = [] {};
            rehearsalHooks.isPlaying = [] { return true; };
            rehearsalHooks.positionBeats = [] { return 0.0; };
            rehearsal->setHooksForTest(rehearsalHooks);

            RehearsalController::SpanRequest request;
            request.startBeat = 0.0;
            request.endBeat = 4.0;
            request.preferredTrackIndex = vocalsIndex;
            const auto rehearsalStarted = rehearsal->start(request);
            const auto busy = controller.start(-1);
            rehearsalBusyOk = rehearsalStarted.ok && !busy.ok && busy.code == "busy"
                              && busy.message == "Finish the rehearsal first.";

            rehearsalRecording = false;
            for (int i = 0; i < 220 && rehearsal->isActive(); ++i)
                rehearsal->tick();
            rehearsal->setHooksForTest(RehearsalController::Hooks {});
        }

        controller.setHooksForTest(SketchController::Hooks {});
        check("S2-6 Sketch starts with the click off",
              startOk && restored && failedOk && recordingOk && rehearsalBusyOk);
    }

    // S2-7 a finished sketch is trimmed and handed over
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        if (auto* initialVocals = findAudioTrackByName(edit, "Vocals"))
        {
            project.setTrackArmed(*initialVocals, false);
            project.setTrackMonitoring(*initialVocals, false);
        }
        if (! testSession.isMetronomeEnabled())
            testSession.toggleMetronome();
        testSession.setCountInMode(RecordController::CountInMode::barCount(1));
        testSession.setCycleEnabled(true);

        struct FakeSketch
        {
            bool recording = false;
            int startIndex = -1;
        };
        FakeSketch fake;
        SketchController::Hooks hooks;
        hooks.startRecording = [&fake](int index) {
            fake.startIndex = index;
            fake.recording = true;
            return true;
        };
        hooks.isRecording = [&fake] { return fake.recording; };
        hooks.stop = [&fake] { fake.recording = false; };

        auto& controller = testSession.getSketchController();
        controller.setHooksForTest(hooks);
        bool readyCalled = false;
        te::EditItemID readyId;
        controller.onSketchReady = [&readyCalled, &readyId](te::EditItemID clipId) {
            readyCalled = true;
            readyId = clipId;
        };

        const auto started = controller.start(-1);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        const int vocalsIndex = vocals != nullptr ? te::getAudioTracks(edit).indexOf(vocals) : -1;
        bool wrote = false;
        te::WaveAudioClip* takeClip = nullptr;
        double initialStartSeconds = 0.0;
        if (started.ok && vocals != nullptr && fake.startIndex == vocalsIndex)
        {
            const int rate = 48000;
            juce::AudioBuffer<float> take(1, rate * 4);
            take.clear();
            for (int i = rate; i < rate * 3; ++i)
            {
                const double t = static_cast<double>(i - rate) / static_cast<double>(rate);
                take.setSample(0, i,
                               static_cast<float>(0.25 * std::sin(juce::MathConstants<double>::twoPi * 220.0 * t)));
            }
            const auto wavFile = tempDir.dir.getChildFile("sketch-take-s2-7.wav");
            wrote = writeWavFile(wavFile, take, 48000.0);
            auto* imported = wrote ? project.importAudioFile(*vocals, wavFile, 0.0) : nullptr;
            takeClip = dynamic_cast<te::WaveAudioClip*>(imported);
            if (takeClip != nullptr)
                initialStartSeconds = takeClip->getPosition().getStart().inSeconds();
        }

        for (int i = 0; i < 2; ++i)
            controller.tick();
        fake.recording = false;
        for (int i = 0; i < 3; ++i)
            controller.tick();

        const double trimmedStartSeconds = takeClip != nullptr
                                               ? takeClip->getPosition().getStart().inSeconds()
                                               : -999.0;
        const bool restoredClick = testSession.isMetronomeEnabled();
        const bool restoredCountIn = !testSession.getCountInMode().isOff();
        const bool restoredCycle = testSession.isCycleEnabled();
        const bool restoredArm = vocals != nullptr && !project.isTrackArmed(*vocals);
        const bool clipTrimmed = takeClip != nullptr
                                 && std::abs(trimmedStartSeconds - (initialStartSeconds + 0.85)) <= 0.03;
        const bool callbackOk = readyCalled && takeClip != nullptr && readyId == takeClip->itemID;
        const bool undoOk = edit.getUndoManager().getUndoDescription() == "Finish Humming";

        check("S2-7 a finished sketch is trimmed and handed over",
              started.ok && wrote && takeClip != nullptr && restoredClick && restoredCountIn
                  && restoredCycle && restoredArm && clipTrimmed && callbackOk && undoOk
                  && !controller.isActive());
    }

    // S2-9 Hum again: the old hum stays until the new one is there
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        auto* vocals = findAudioTrackByName(edit, "Vocals");

        juce::AudioBuffer<float> tone(1, 48000 * 3);
        for (int i = 0; i < tone.getNumSamples(); ++i)
            tone.setSample(0, i, static_cast<float>(0.25 * std::sin(juce::MathConstants<double>::twoPi * 220.0 * i / 48000.0)));
        juce::AudioBuffer<float> silence(1, 48000 * 3);
        silence.clear();

        const auto put = [&](const juce::String& name, const juce::AudioBuffer<float>& audio, double beat) -> te::WaveAudioClip* {
            const auto file = tempDir.dir.getChildFile(name);
            return vocals != nullptr && writeWavFile(file, audio, 48000.0)
                       ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, file, beat))
                       : nullptr;
        };
        put("other-s2-9.wav", tone, 40.0); // the song isn't blank
        auto* oldHum = put("old-hum-s2-9.wav", tone, 18.0);
        const auto oldId = oldHum != nullptr ? oldHum->itemID : te::EditItemID();

        bool recording = false;
        int startIndex = -1;
        te::EditItemID ready;
        auto& controller = testSession.getSketchController();
        controller.setHooksForTest({ [&](int index) { startIndex = index; recording = true; return true; },
                                     [&] { return recording; }, [&] { recording = false; } });
        controller.onSketchReady = [&ready](te::EditItemID id) { ready = id; };

        const auto hum = [&](const juce::String& name, const juce::AudioBuffer<float>& audio) {
            controller.startAgain(oldId);
            const bool started = controller.isActive()
                                 && std::abs(edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats() - 16.0) < 0.01;
            auto* old = te::findClipForID(edit, oldId);
            const bool quiet = old != nullptr && old->isMuted();
            auto* take = put(name, audio, 16.0);
            controller.tick();
            controller.tick();
            recording = false;
            for (int i = 0; i < 3; ++i)
                controller.tick();
            return started && quiet && take != nullptr;
        };

        const bool silentRan = oldHum != nullptr && hum("silent-again-s2-9.wav", silence);
        auto* kept = te::findClipForID(edit, oldId);
        check("S2-9 Hum again starts at the old hum's bar, and a silent try leaves the old hum as it was",
              silentRan && kept != nullptr && ! kept->isMuted() && ! ready.isValid());

        const bool goodRan = kept != nullptr && hum("new-hum-s2-9.wav", tone);
        const bool replaced = te::findClipForID(edit, oldId) == nullptr && ready.isValid() && ready != oldId;
        edit.getUndoManager().undo();
        check("S2-9 the new hum takes the old one's place, and one undo brings the old one back",
              goodRan && startIndex == te::getAudioTracks(edit).indexOf(vocals) && replaced
                  && te::findClipForID(edit, oldId) != nullptr);
        controller.setHooksForTest(SketchController::Hooks {});
    }

    // S2-8 a silent or short sketch is not handed over
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        bool recording = false;
        int callbacks = 0;
        SketchController::Hooks hooks;
        hooks.startRecording = [&recording](int) {
            recording = true;
            return true;
        };
        hooks.isRecording = [&recording] { return recording; };
        hooks.stop = [&recording] { recording = false; };

        auto& controller = testSession.getSketchController();
        controller.setHooksForTest(hooks);
        controller.onSketchReady = [&callbacks](te::EditItemID) { ++callbacks; };

        auto runStandIn = [&](const juce::String& fileName, const juce::AudioBuffer<float>& take,
                              bool& wroteOut) -> SketchController::Status {
            project.resetToStarterDemo(testSession.getPluginHostManager());
            if (auto* initialVocals = findAudioTrackByName(edit, "Vocals"))
            {
                project.setTrackArmed(*initialVocals, false);
                project.setTrackMonitoring(*initialVocals, false);
            }
            if (! testSession.isMetronomeEnabled())
                testSession.toggleMetronome();
            testSession.setCountInMode(RecordController::CountInMode::barCount(1));
            testSession.setCycleEnabled(true);

            recording = false;
            callbacks = 0;
            const auto started = controller.start(-1);
            auto* vocals = findAudioTrackByName(edit, "Vocals");
            wroteOut = false;
            if (started.ok && vocals != nullptr)
            {
                const auto wavFile = tempDir.dir.getChildFile(fileName);
                wroteOut = writeWavFile(wavFile, take, 48000.0);
                if (wroteOut)
                    project.importAudioFile(*vocals, wavFile, 0.0);
            }

            controller.tick();
            controller.tick();
            recording = false;
            controller.tick();
            controller.tick();
            controller.tick();
            return controller.getStatus();
        };

        juce::AudioBuffer<float> silent(1, 48000 * 2);
        silent.clear();
        bool wroteSilent = false;
        const auto silentStatus = runStandIn("sketch-silent-s2-8.wav", silent, wroteSilent);
        const bool silentOk = wroteSilent && callbacks == 0 && !controller.isActive()
                              && silentStatus.lastCode == "silent"
                              && silentStatus.lastMessage == "Kantus heard only silence.";

        juce::AudioBuffer<float> shortTone(1, 24000);
        for (int i = 0; i < shortTone.getNumSamples(); ++i)
        {
            const double t = static_cast<double>(i) / 48000.0;
            shortTone.setSample(0, i,
                                static_cast<float>(0.25 * std::sin(juce::MathConstants<double>::twoPi * 220.0 * t)));
        }
        bool wroteShort = false;
        const auto shortStatus = runStandIn("sketch-short-s2-8.wav", shortTone, wroteShort);
        const bool shortOk = wroteShort && callbacks == 0 && !controller.isActive()
                             && shortStatus.lastCode == "too_short"
                             && shortStatus.lastMessage == "That was too short. Hum for a few seconds.";

        controller.setHooksForTest(SketchController::Hooks {});
        check("S2-8 a silent or short sketch is not handed over", silentOk && shortOk);
    }

    // S3-1 Hum a Song is catalogued
    {
        commands::CommandRegistry registry;
        for (auto spec : commands::makeCoreCommandCatalog())
            registry.add(std::move(spec));

        const auto* spec = registry.find("kantus.record.sketch");
        const auto key = shiftVKey();
        bool hasShiftV = false;
        if (spec != nullptr)
            for (const auto& shortcut : spec->shortcuts)
                if (shortcut == key)
                    hasShiftV = true;

        const auto menuIds = menus::menuCommandIds();
        const bool inMenu = std::find(menuIds.begin(), menuIds.end(), juce::String("kantus.record.sketch"))
                            != menuIds.end();
        const bool ok = spec != nullptr && spec->label == "Hum a Song"
                        && spec->category == "Magenta" && hasShiftV
                        && registry.shortcutClashes().empty() && inMenu;
        check("S3-1 Hum a Song is catalogued", ok);
    }

    // S3-2 Shift+V starts and stops a sketch
    {
        AudioSession testSession(false);
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        MainComponent mainView(testSession);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);

        int stopCalls = 0;
        bool recording = false;
        SketchController::Hooks hooks;
        hooks.startRecording = [&recording](int) {
            recording = true;
            return true;
        };
        hooks.isRecording = [&recording] { return recording; };
        hooks.stop = [&recording, &stopCalls] {
            recording = false;
            ++stopCalls;
        };

        auto& controller = testSession.getSketchController();
        controller.setHooksForTest(hooks);

        const bool firstHandled = mainView.keyPressed(shiftVKey());
        const bool startOk = firstHandled && controller.isActive() && recording
                             && mainView.getNoticeTextForTest()
                                    == "Listening. Hum your idea, then press Shift+V or Space to stop.";

        const bool secondHandled = mainView.keyPressed(shiftVKey());
        const bool stopOk = secondHandled && stopCalls == 1;

        controller.cancel();
        controller.setHooksForTest(SketchController::Hooks {});
        check("S3-2 Shift+V starts and stops a sketch", startOk && stopOk);
    }

    // S3-3 a ready sketch opens Song Sketch
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        const auto wavFile = tempDir.dir.getChildFile("sketch-s3-3.wav");
        const bool wrote = writeWavFile(wavFile, makeSoundBuffer(), 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* clip = wrote && vocals != nullptr
                         ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 0.0))
                         : nullptr;

        MainComponent mainView(testSession);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);

        bool ok = clip != nullptr && testSession.getSketchController().onSketchReady != nullptr;
        if (ok) {
            testSession.getSketchController().onSketchReady(clip->itemID);
            auto* dialog = mainView.getHumToBandDialogForTest();
            ok = dialog != nullptr && dialog->isSketchMode() && ! dialog->isFineTuneOpen()
                 && dialog->getCreateButtonTextForTest() == "Make the song";
        }
        check("S3-3 a ready sketch opens Song Sketch", ok);
    }

    // S3-4 the tempo buttons and section bar work
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        const auto wavFile = tempDir.dir.getChildFile("sketch-s3-4.wav");
        const bool wrote = writeWavFile(wavFile, makeSoundBuffer(), 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* clip = wrote && vocals != nullptr
                         ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 0.0))
                         : nullptr;

        MainComponent mainView(testSession);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);
        mainView.openSongSketchWindow(clip);
        auto* dialog = mainView.getHumToBandDialogForTest();
        bool ok = dialog != nullptr && dialog->isSketchMode();
        if (ok) {
            const auto base = makeBarsResultAtBpm(16, 90.0,
                                                  { makeChord("C", 0.0, 32.0), makeChord("Am", 32.0, 64.0) });
            dialog->setResultForTests(base);

            const bool sectionsOk = sameSections(dialog->getSectionsForTest(),
                                                 { { "Verse", 0, 8 }, { "Chorus", 8, 8 } });

            dialog->clickSectionForTest(0);
            const auto clicked = dialog->getSectionsForTest();
            const bool clickOk = clicked.size() == 2 && clicked[0].name == "Pre-Chorus";

            const bool splitOk = dialog->splitSectionForTest(1, 12)
                                 && dialog->getSectionsForTest().size() == 3
                                 && dialog->getSectionsForTest()[1].bars == 3
                                 && dialog->getSectionsForTest()[2].bars == 5;
            const bool mergeOk = dialog->mergeSectionForTest(1)
                                 && dialog->getSectionsForTest().size() == 2
                                 && dialog->getSectionsForTest()[1].bars == 8;

            const bool heardOk = dialog->getTempoTextForTest() == "90" && dialog->getLengthTextForTest() == "16 bars";
            const bool halfOk = dialog->pressTempoButtonForTest("Half")
                                && dialog->getTempoTextForTest() == "45";
            const auto beforeShift = dialog->getResult();
            const bool laterOk = dialog->pressTempoButtonForTest("Beat 1 right")
                                 && beforeShift.beatGrid.beatSeconds.size() >= 2
                                 && std::abs(dialog->getResult().beatGrid.firstDownbeatSeconds
                                             - beforeShift.beatGrid.beatSeconds[1]) < 1.0e-6
                                 && dialog->getResult().beatGrid.firstDownbeatSeconds
                                        > beforeShift.beatGrid.firstDownbeatSeconds + 1.0e-6;

            ok = sectionsOk && clickOk && splitOk && mergeOk && heardOk && halfOk && laterOk;
        }
        check("S3-4 the tempo buttons and section bar work", ok);
    }

    // S3-4b Kantus says when a recording sounds like a beat, and one button takes it as one
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        const auto wavFile = tempDir.dir.getChildFile("sketch-s3-4b.wav");
        const bool wrote = writeWavFile(wavFile, makeSoundBuffer(), 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* clip = wrote && vocals != nullptr
                         ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 0.0))
                         : nullptr;

        MainComponent mainView(testSession);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);
        mainView.openSongSketchWindow(clip);
        auto* dialog = mainView.getHumToBandDialogForTest();
        juce::String failed = dialog == nullptr ? "no window" : "";
        const auto expect = [&failed](bool ok, const char* what) {
            if (! ok)
                failed << (failed.isEmpty() ? "" : ", ") << what;
        };
        if (dialog != nullptr) {
            auto hum = makeBarsResultAtBpm(8, 90.0, { makeChord("C", 0.0, 32.0) });
            hum.keyEstimate.displayName = "C major";
            dialog->setResultForTests(hum);
            expect(dialog->getKindTextForTest().isEmpty() && ! dialog->pressKindButtonForTest(), "a hum needs no question");
            expect(dialog->getKeyTextForTest() == "Key C major", "the key of a hum");

            const juce::String reason = "It sounds percussive.";
            hum.suggestion = { AudioToMidiMode::drumsPercussion, reason };
            hum.diagnosis = reason;
            dialog->setResultForTests(hum);
            expect(dialog->getKindTextForTest() == "This sounds like a beat, not a tune.", "it says so");
            expect(! dialog->getStatusText().contains(reason), "and says it once");
            expect(dialog->isMuteMelodyOnForTest(), "nothing changed yet");

            expect(dialog->pressKindButtonForTest(), "the button");
            auto beat = makeBarsResultAtBpm(8, 90.0, {});
            beat.resolvedMode = AudioToMidiMode::drumsPercussion;
            dialog->setResultForTests(beat);
            expect(dialog->getKindTextForTest() == "Kantus treats this as a beat.", "it is a beat now");
            expect(dialog->getKeyTextForTest() == "Hits 8", "hits in place of a key");
            expect(! dialog->isMuteMelodyOnForTest(), "the kit is heard");
            const auto options = dialog->buildApplyOptionsForTests(true, true);
            expect(options.bandInstruments == juce::StringArray("bass") && options.undoLabel == "Song from a Beat",
                   "a bass, and no second drummer");
            expect(dialog->getBandNoteTextForTests() == "Your beat is played by a drum kit.", "the note under the band");
            expect(dialog->pressTempoButtonForTest("Half") && dialog->getTempoTextForTest() == "45", "half the tempo");

            expect(dialog->pressKindButtonForTest(), "and back");
            dialog->setResultForTests(hum);
            expect(dialog->isMuteMelodyOnForTest()
                       && dialog->buildApplyOptionsForTests(true, true).bandInstruments == juce::StringArray("drums", "bass"),
                   "a hum again");
        }
        check("S3-4b a beat is taken as a beat with one button" + (failed.isEmpty() ? juce::String() : " (" + failed + ")"),
              failed.isEmpty());
    }

    // S3-4c what is clearly a beat is one from the start, and a hum never is
    {
        const auto recording = [](bool hits) {
            juce::AudioBuffer<float> audio(1, 48000 * 6);
            juce::Random random(7);
            for (int i = 0; i < audio.getNumSamples(); ++i) {
                const double t = i / 48000.0;
                const double sinceHit = std::fmod(t, 0.3);
                audio.setSample(0, i, 0.4f * (hits ? (random.nextFloat() * 2.0f - 1.0f) * static_cast<float>(std::exp(-sinceHit * 45.0))
                                                   : static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * 220.0 * t)
                                                                        * std::min(1.0, sinceHit * 40.0))));
            }
            return audio;
        };
        juce::String failed;
        for (const bool hits : { true, false }) {
            AudioSession testSession(false);
            auto& project = testSession.getProjectController();
            project.resetToEmptyProject(testSession.getPluginHostManager());
            auto* voice = project.addAudioTrack("Voice");
            const auto file = tempDir.dir.getChildFile(hits ? "sketch-s3-4c-beat.wav" : "sketch-s3-4c-hum.wav");
            auto* clip = voice != nullptr && writeWavFile(file, recording(hits), 48000.0)
                             ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*voice, file, 0.0)) : nullptr;
            MainComponent mainView(testSession);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);
            mainView.openSongSketchWindow(clip);
            auto* dialog = mainView.getHumToBandDialogForTest();
            if (dialog == nullptr) {
                failed << "no window ";
                continue;
            }
            // A window without a screen waits to be told.
            dialog->startAnalysis();
            const auto until = juce::Time::getMillisecondCounter() + 20000u;
            do {
                dialog->waitForAnalysis();
                juce::MessageManager::getInstance()->runDispatchLoopUntil(120);
            } while (dialog->isAnalyzing() && juce::Time::getMillisecondCounter() < until);
            const auto said = dialog->getKindTextForTest();
            if (! dialog->hasResult())
                failed << "no result: " << dialog->getStatusText() << " ";
            if (said != (hits ? "This is a beat, so a drum kit plays it." : ""))
                failed << (hits ? "beat: " : "hum: ") << said << " ";
            if (hits && ! (dialog->pressKindButtonForTest() && dialog->getKindTextForTest() != "This is a beat, so a drum kit plays it."))
                failed << "the button ";
        }
        check("S3-4c a clear beat is a beat from the start" + (failed.isEmpty() ? juce::String() : " (" + failed + ")"), failed.isEmpty());
    }

    // S3-5 the defaults follow the project
    {
        bool blankOk = false;
        {
            AudioSession testSession(false);
            auto& edit = testSession.getEdit();
            auto& project = testSession.getProjectController();
            project.resetToStarterDemo(testSession.getPluginHostManager());
            const auto wavFile = tempDir.dir.getChildFile("sketch-s3-5-blank.wav");
            const bool wrote = writeWavFile(wavFile, makeSoundBuffer(), 48000.0);
            auto* vocals = findAudioTrackByName(edit, "Vocals");
            auto* clip = wrote && vocals != nullptr
                             ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 0.0))
                             : nullptr;

            MainComponent mainView(testSession);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);
            mainView.openSongSketchWindow(clip);
            auto* dialog = mainView.getHumToBandDialogForTest();
            blankOk = dialog != nullptr && dialog->isSketchMode()
                      && dialog->isApplyTempoOnForTest()
                      && dialog->isMuteMelodyOnForTest()
                      && dialog->isWriteSectionsOnForTest()
                      && dialog->isWriteSectionsEnabledForTest();
        }

        bool sectionsOk = false;
        {
            AudioSession testSession(false);
            auto& edit = testSession.getEdit();
            auto& project = testSession.getProjectController();
            project.resetToStarterDemo(testSession.getPluginHostManager());
            const auto wavFile = tempDir.dir.getChildFile("sketch-s3-5-sections.wav");
            const bool wrote = writeWavFile(wavFile, makeSoundBuffer(), 48000.0);
            auto* vocals = findAudioTrackByName(edit, "Vocals");
            auto* clip = wrote && vocals != nullptr
                             ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 0.0))
                             : nullptr;
            MarkerController::add(edit, "Intro", 0.0, 8.0);

            MainComponent mainView(testSession);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);
            mainView.openSongSketchWindow(clip);
            auto* dialog = mainView.getHumToBandDialogForTest();
            sectionsOk = dialog != nullptr && ! dialog->isWriteSectionsOnForTest()
                         && ! dialog->isWriteSectionsEnabledForTest()
                         && dialog->getWriteSectionsTooltipForTest() == "This song already has sections.";
        }
        check("S3-5 the defaults follow the project", blankOk && sectionsOk);
    }

    // S3-6 Create Sketch is one undo step and plays
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        const auto wavFile = tempDir.dir.getChildFile("sketch-s3-6.wav");
        const bool wrote = writeWavFile(wavFile, makeSoundBuffer(), 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* clip = wrote && vocals != nullptr
                         ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 4.0))
                         : nullptr;

        MainComponent mainView(testSession);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);
        mainView.openSongSketchWindow(clip);
        auto* dialog = mainView.getHumToBandDialogForTest();
        bool ok = dialog != nullptr && dialog->isSketchMode();
        if (ok) {
            const auto result = makeBarsResult(16, std::vector<int>(16, 60),
                                               { makeChord("C", 0.0, 32.0), makeChord("Am", 32.0, 64.0) });
            dialog->setResultForTests(result);

            // An idea fills the field, and a second press empties it.
            dialog->pressFeelChipForTest(0);
            const bool feelOk = dialog->getFeelTextForTest() == "warm pop";
            dialog->pressFeelChipForTest(0);
            check("S3-6 a feel idea writes its words in the field, and pressing it again clears them",
                  feelOk && dialog->getFeelTextForTest().isEmpty());

            const int closedHeight = dialog->getHeight();
            dialog->setFineTuneOpen(true);
            const int openHeight = dialog->getHeight();
            dialog->setFineTuneOpen(false);
            check("S3-6 the window grows for Fine-tune and shrinks again",
                  openHeight > closedHeight && dialog->getHeight() == closedHeight);
            testSession.setPositionBeats(12.0);
            const bool applied = dialog->applyBackingBand();
            testSession.flushPendingDocumentChanges();
            const auto sections = ArrangementController::getSections(edit);
            const double positionBeat = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
            ok = applied
                 && edit.getUndoManager().getUndoDescription() == "Song from a Hum"
                 && ! sections.empty()
                 && std::abs(positionBeat - 4.0) < 0.05
                 && testSession.isPlaying();
        }
        testSession.stop(false);
        check("S3-6 Create Sketch is one undo step and plays", ok);
    }

    // S3-7 the preview needs a device
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        const auto wavFile = tempDir.dir.getChildFile("sketch-s3-7.wav");
        const bool wrote = writeWavFile(wavFile, makeSoundBuffer(), 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* clip = wrote && vocals != nullptr
                         ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, wavFile, 0.0))
                         : nullptr;

        MainComponent mainView(testSession);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);
        mainView.openSongSketchWindow(clip);
        auto* dialog = mainView.getHumToBandDialogForTest();
        bool ok = dialog != nullptr && dialog->isSketchMode();
        if (ok) {
            auto& player = testSession.getSketchPreviewPlayer();
            player.setTestMode(false);
            dialog->setResultForTests(makeBarsResult(4, std::vector<int>(4, 60), { makeChord("C", 0.0, 16.0) }));

            dialog->pressPreviewForTest();
            dialog->waitForPreviewForTest();
            const bool refusedOk = dialog->getStatusText() == "No audio device for the preview."
                                   && ! player.isPlaying()
                                   && dialog->getPreviewButtonTextForTest() == "Listen";

            player.setTestMode(true);
            dialog->pressPreviewForTest();
            dialog->waitForPreviewForTest();
            const bool playingOk = player.isPlaying()
                                   && dialog->getPreviewButtonTextForTest() == "Stop";
            player.stop();
            player.setTestMode(false);
            ok = refusedOk && playingOk;
        }
        check("S3-7 the preview needs a device", ok);
    }

    // S3-8 a voice memo dropped on a blank project opens Song Sketch
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        const auto wavFile = tempDir.dir.getChildFile("voice-memo-s3-8.wav");
        const bool wrote = writeWavFile(wavFile, makeVoiceMemoBuffer(48000.0), 48000.0);

        MainComponent mainView(testSession);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);
        if (wrote)
            mainView.filesDropped({ wavFile.getFullPathName() }, 600, 400);

        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* clip = vocals != nullptr ? findWaveClipInTrack(*vocals) : nullptr;
        const auto* dialog = mainView.getHumToBandDialogForTest();
        const bool clipOk = clip != nullptr
                            && std::abs(clip->getPosition().getOffset().inSeconds() - 0.85) <= 0.03
                            && std::abs(clip->getPosition().getStart().inSeconds() - 0.85) <= 0.03;
        const bool ok = wrote && clipOk && dialog != nullptr && dialog->isSketchMode()
                        && edit.getUndoManager().getUndoDescription() == "Import Audio";
        check("S3-8 a voice memo dropped on a blank project opens Song Sketch", ok);
    }

    // A first recording lands on the empty audio track the user made, or on one named after the file.
    // Two minutes or more is a finished recording: it only lands on a track.
    {
        const auto drop = [&](bool makeTrack, const juce::String& fileName, const juce::AudioBuffer<float>& audio, double rate,
                              bool wantsWindow, const juce::String& trackName) {
            AudioSession testSession(false);
            testSession.getProjectController().resetToEmptyProject(testSession.getPluginHostManager(), ProjectController::FirstTracks::none);
            const auto file = tempDir.dir.getChildFile(fileName + ".wav");
            if (! writeWavFile(file, audio, rate))
                return false;
            MainComponent mainView(testSession);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);
            if (makeTrack && ! mainView.getCommandRegistry().invoke("kantus.track.newAudio"))
                return false;
            auto& edit = testSession.getEdit();
            const int before = te::getAudioTracks(edit).size();
            mainView.filesDropped({ file.getFullPathName() }, 900, 700);
            auto* track = findAudioTrackByName(edit, trackName);
            return track != nullptr && findWaveClipInTrack(*track) != nullptr
                   && te::getAudioTracks(edit).size() == before + (makeTrack ? 0 : 1)
                   && (mainView.getHumToBandDialogForTest() != nullptr) == wantsWindow;
        };
        juce::AudioBuffer<float> longAudio(1, 8000 * 125);
        for (int i = 0; i < longAudio.getNumSamples(); ++i)
            longAudio.setSample(0, i, 0.2f * std::sin(static_cast<float>(i) * 0.2f));
        const auto memo = makeVoiceMemoBuffer(48000.0);
        check("S3-8 a first recording takes the empty track that is there", drop(true, "idea one", memo, 48000.0, true, "Audio 1"));
        check("S3-8 without a track the first recording makes one with its own name", drop(false, "idea two", memo, 48000.0, true, "idea two"));
        check("S3-8 a long first recording lands on a track and opens nothing", drop(false, "whole song", longAudio, 8000.0, false, "whole song"));
    }

    // A sound dropped on a Quick Sampler goes into it, not into the song.
    {
        AudioSession testSession(false);
        testSession.getProjectController().resetToEmptyProject(testSession.getPluginHostManager(), ProjectController::FirstTracks::none);
        const auto first = tempDir.dir.getChildFile("first sound.wav"), second = tempDir.dir.getChildFile("second sound.wav");
        juce::AudioBuffer<float> longer(1, 90000);
        for (int i = 0; i < longer.getNumSamples(); ++i)
            longer.setSample(0, i, 0.3f * std::sin(static_cast<float>(i) * 0.05f));
        juce::AudioBuffer<float> shorter(longer.getArrayOfWritePointers(), 1, 30000);
        const bool wrote = writeWavFile(first, shorter, 48000.0) && writeWavFile(second, longer, 48000.0);
        MainComponent mainView(testSession);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);
        auto& edit = testSession.getEdit();
        mainView.getCommandRegistry().invoke("kantus.track.newQuickSampler");
        const auto tracks = te::getAudioTracks(edit);
        auto* sampler = tracks.isEmpty() ? nullptr : tracks.getLast()->pluginList.findFirstPluginOfType<QuickSamplerPlugin>();
        auto* arrange = mainView.getArrangeViewForTest();
        bool loaded = false, headerLoads = false, laneMakesTrack = false, undone = false;

        if (wrote && sampler != nullptr && arrange != nullptr) {
            const auto lane = arrange->getTrackLaneBounds(tracks.size() - 1).translated(arrange->getX(), arrange->getY());
            // The file it names, and that file's sound: the two sounds have different lengths.
            const auto holds = [&](const juce::File& file) {
                juce::MessageManager::getInstance()->runDispatchLoopUntil(60);
                const auto* sound = sampler->getLoadedSampleBuffer();
                return sound != nullptr && sampler->getSamplePath() == file.getFullPathName()
                       && (sound->getNumSamples() > 60000) == (file == second);
            };
            mainView.filesDropped({ first.getFullPathName() }, lane.getCentreX(), lane.getCentreY());
            loaded = holds(first) && te::getAudioTracks(edit).size() == tracks.size()
                     && mainView.getHumToBandDialogForTest() == nullptr;
            mainView.filesDropped({ second.getFullPathName() }, lane.getX() - 60, lane.getCentreY());
            headerLoads = holds(second) && te::getAudioTracks(edit).size() == tracks.size();
            undone = edit.getUndoManager().getUndoDescription() == "Load Sample";
            edit.undo();
            undone = undone && holds(first);
            edit.redo();
            undone = undone && holds(second);
            edit.undo();
            undone = undone && holds(first);
            mainView.filesDropped({ second.getFullPathName() }, lane.getCentreX(), lane.getCentreY());
            laneMakesTrack = holds(first) && te::getAudioTracks(edit).size() == tracks.size() + 1;
        }

        check("Quick Sampler: a sound dropped on its empty track goes into it", loaded);
        check("Quick Sampler: a sound dropped on its track's header replaces the one it has, and Undo brings that back",
              headerLoads && undone);
        check("Quick Sampler: with a sound in it, a file dropped in its lane is a recording for the song", laneMakesTrack);
    }

    // S3-9 a file dropped on a song offers Song Sketch
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());
        const auto existingWav = tempDir.dir.getChildFile("song-s3-9.wav");
        const bool wroteExisting = writeWavFile(existingWav, makeSoundBuffer(), 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* existingClip = wroteExisting && vocals != nullptr
                                 ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, existingWav, 0.0))
                                 : nullptr;

        const auto memoFile = tempDir.dir.getChildFile("memo-s3-9.wav");
        const bool wroteMemo = writeWavFile(memoFile, makeVoiceMemoBuffer(48000.0), 48000.0);

        MainComponent mainView(testSession);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);

        bool ok = existingClip != nullptr && wroteMemo;
        if (ok) {
            mainView.filesDropped({ memoFile.getFullPathName() }, 600, 400);
            const bool noticeOk = mainView.getNoticeTextForTest()
                                  == "Build a song sketch from \"memo-s3-9\"?";
            auto* arrange = mainView.getArrangeViewForTest();
            const auto ids = arrange != nullptr ? arrange->getLastDroppedClipIds()
                                                : std::vector<te::EditItemID> {};
            auto* newClip = ids.size() == 1
                                ? dynamic_cast<te::WaveAudioClip*>(te::findClipForID(edit, ids.front()))
                                : nullptr;
            const bool ran = mainView.runNoticeActionForTest();
            auto* dialog = mainView.getHumToBandDialogForTest();
            ok = noticeOk && newClip != nullptr && ran && dialog != nullptr
                 && dialog->isSketchMode()
                 && edit.getUndoManager().getUndoDescription() == "Trim Silence";
        }
        check("S3-9 a file dropped on a song offers Song Sketch", ok);
    }

    // S3-10 M4A drops are converted
    {
        const auto m4aFile = tempDir.dir.getChildFile("memo-s3-10.m4a");
        juce::AudioBuffer<float> tone(1, 48000);
        for (int i = 0; i < tone.getNumSamples(); ++i) {
            const double t = static_cast<double>(i) / 48000.0;
            tone.setSample(0, i,
                           static_cast<float>(0.4 * std::sin(juce::MathConstants<double>::twoPi * 330.0 * t)));
        }
        juce::String writeError;
        const bool wroteM4a = writeAacM4a(m4aFile, tone, 48000.0, 192, &writeError);
        const bool extOk = ArrangeTimelineComponent::isSupportedAudioDropExtension(".m4a")
                           && ArrangeTimelineComponent::isSupportedAudioDropExtension(".aac");

        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& project = testSession.getProjectController();
        project.resetToStarterDemo(testSession.getPluginHostManager());

        const auto existingWav = tempDir.dir.getChildFile("song-s3-10.wav");
        const bool wroteExisting = writeWavFile(existingWav, makeSoundBuffer(), 48000.0);
        auto* vocals = findAudioTrackByName(edit, "Vocals");
        auto* existingClip = wroteExisting && vocals != nullptr
                                 ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*vocals, existingWav, 0.0))
                                 : nullptr;

        MainComponent mainView(testSession);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);

        bool ok = wroteM4a && extOk && existingClip != nullptr;
        if (ok) {
            mainView.filesDropped({ m4aFile.getFullPathName() }, 600, 400);
            auto* arrange = mainView.getArrangeViewForTest();
            const auto ids = arrange != nullptr ? arrange->getLastDroppedClipIds()
                                                : std::vector<te::EditItemID> {};
            auto* imported = ids.size() == 1
                                 ? dynamic_cast<te::WaveAudioClip*>(te::findClipForID(edit, ids.front()))
                                 : nullptr;
            const juce::String extension = imported != nullptr
                                               ? imported->getOriginalFile().getFileExtension().toLowerCase()
                                               : juce::String();
            ok = imported != nullptr && extension == ".wav";
        }
        check("S3-10 M4A drops are converted", ok);
    }
}

} // namespace kantus::tests
