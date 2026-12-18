#include "tests/SketchSelfTests.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/MediaFoundationAudio.h"
#include "engine/ProjectController.h"
#include "engine/SongSketch.h"
#include "engine/UndoScope.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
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
        options.undoLabel = "Song Sketch";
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

        const bool undoLabelOk = edit.getUndoManager().getUndoDescription() == "Song Sketch";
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
                            && property(realResult.readback, "undo").toString() == "Song Sketch"
                            && edit.getUndoManager().getUndoDescription() == "Song Sketch";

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
                               && property(oneResult.readback, "undo").toString() == "Song Sketch"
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
}

} // namespace kantus::tests
