#include "app/PerfBench.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/DrumMachineKitController.h"
#include "engine/KomitesController.h"
#include "engine/MessageStallWatch.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/PatchLibrary.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/PianoRollComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <timeapi.h>
 #pragma comment(lib, "winmm.lib")
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <map>
#include <vector>

namespace kantus {
namespace {

namespace te = tracktion;

//==============================================================================
struct Config {
    double sampleRate = 48000.0;
    int blockSize = 128;

    juce::String label() const { return juce::String(juce::roundToInt(sampleRate / 1000.0)) + " kHz / " + juce::String(blockSize); }
    double budgetMs() const { return 1000.0 * blockSize / sampleRate; }
};

struct Options {
    juce::File outDir;
    int runs = 5;
    double seconds = 6.0;
    double warmupSeconds = 1.0;
    bool quick = false;
    bool paced = true;
    bool ui = true;
    bool jobs = true;
    std::vector<Config> configs { { 48000.0, 128 }, { 48000.0, 512 }, { 96000.0, 256 } };
    std::vector<int> threads;
    juce::StringArray scenarios { "starter-stopped", "starter-playing", "starter-recording", "song", "dense" };
};

juce::String valueAfter(const juce::StringArray& args, const juce::String& flag)
{
    const int index = args.indexOf(flag);
    return index >= 0 && index + 1 < args.size() ? args[index + 1].trim() : juce::String();
}

bool parseOptions(const juce::StringArray& args, Options& options, juce::String& error)
{
    const auto out = valueAfter(args, "--out");
    if (out.isEmpty()) {
        error = "Usage: Kantus --perf-bench --out <folder> [--runs N] [--seconds S] [--warmup S] [--configs 48000/128,96000/256]"
                " [--threads 1,8] [--scenarios starter-stopped,starter-playing,starter-recording,song,dense] [--flat] [--no-ui] [--no-jobs] [--quick]";
        return false;
    }

    options.outDir = juce::File::getCurrentWorkingDirectory().getChildFile(out);
    const int allCpus = juce::jmax(1, juce::SystemStats::getNumCpus());
    options.threads = { 1, allCpus };

    if (args.contains("--quick")) {
        options.quick = true;
        options.runs = 1;
        options.seconds = 2.0;
        options.warmupSeconds = 0.5;
        options.configs = { { 48000.0, 256 } };
        options.threads = { allCpus };
    }

    if (const auto v = valueAfter(args, "--runs"); v.isNotEmpty())
        options.runs = juce::jlimit(1, 50, v.getIntValue());
    if (const auto v = valueAfter(args, "--seconds"); v.isNotEmpty())
        options.seconds = juce::jlimit(0.5, 600.0, v.getDoubleValue());
    if (const auto v = valueAfter(args, "--warmup"); v.isNotEmpty())
        options.warmupSeconds = juce::jlimit(0.0, 60.0, v.getDoubleValue());
    if (const auto v = valueAfter(args, "--configs"); v.isNotEmpty()) {
        options.configs.clear();
        for (const auto& item : juce::StringArray::fromTokens(v, ",", {})) {
            const auto rate = item.upToFirstOccurrenceOf("/", false, false).getDoubleValue();
            const auto block = item.fromFirstOccurrenceOf("/", false, false).getIntValue();
            if (rate < 8000.0 || rate > 384000.0 || block < 16 || block > 8192) {
                error = "bad --configs entry '" + item + "': use <rate>/<block>, for example 48000/128";
                return false;
            }
            options.configs.push_back({ rate, block });
        }
    }
    if (const auto v = valueAfter(args, "--threads"); v.isNotEmpty()) {
        options.threads.clear();
        for (const auto& item : juce::StringArray::fromTokens(v, ",", {}))
            options.threads.push_back(juce::jlimit(1, allCpus, item.getIntValue()));
    }
    if (const auto v = valueAfter(args, "--scenarios"); v.isNotEmpty())
        options.scenarios = juce::StringArray::fromTokens(v, ",", {});

    options.paced = ! args.contains("--flat");
    options.ui = ! args.contains("--no-ui");
    options.jobs = ! args.contains("--no-jobs");
    return true;
}

//==============================================================================
struct RunStats {
    double p50 = 0.0, p99 = 0.0, max = 0.0, mean = 0.0;
    double xruns = 0.0;   // a count, held as double so spreadText can read it
    int blocks = 0;
};

double quantile(const std::vector<double>& sorted, double q)
{
    if (sorted.empty())
        return 0.0;
    const double pos = q * static_cast<double>(sorted.size() - 1);
    const auto lo = static_cast<std::size_t>(std::floor(pos));
    const auto hi = std::min(sorted.size() - 1, lo + 1);
    const double frac = pos - static_cast<double>(lo);
    return sorted[lo] + (sorted[hi] - sorted[lo]) * frac;
}

RunStats summarise(std::vector<double> ms, double budgetMs)
{
    RunStats stats;
    stats.blocks = static_cast<int>(ms.size());
    if (ms.empty())
        return stats;

    std::sort(ms.begin(), ms.end());
    stats.p50 = quantile(ms, 0.5);
    stats.p99 = quantile(ms, 0.99);
    stats.max = ms.back();
    double sum = 0.0;
    for (double v : ms) {
        sum += v;
        if (v > budgetMs)
            ++stats.xruns;
    }
    stats.mean = sum / static_cast<double>(ms.size());
    return stats;
}

struct Spread {
    double median = 0.0;
    double iqr = 0.0;
};

Spread spreadOf(std::vector<double> values)
{
    Spread s;
    if (values.empty())
        return s;
    std::sort(values.begin(), values.end());
    s.median = quantile(values, 0.5);
    s.iqr = quantile(values, 0.75) - quantile(values, 0.25);
    return s;
}

//==============================================================================
/** Plays the device's part: calls the hosted device block by block on its own thread, at the
    block rate when paced (a late block starts at once, with no catch-up burst), and times each. */
class BlockRunner final : public juce::Thread {
public:
    BlockRunner(AudioSession& s, const Config& c, int warm, int measured, bool pacedRun)
        : juce::Thread("Kantus bench audio"), session(s), config(c), warmBlocks(warm),
          measuredBlocks(measured), paced(pacedRun)
    {
    }

    void run() override
    {
        juce::AudioBuffer<float> buffer(2, config.blockSize);
        juce::MidiBuffer midi;
        const double blockMs = config.budgetMs();
        const double step = juce::MathConstants<double>::twoPi * 220.0 / config.sampleRate;
        times.reserve(static_cast<std::size_t>(measuredBlocks));
        double next = juce::Time::getMillisecondCounterHiRes();

        for (int i = 0; i < warmBlocks + measuredBlocks && ! threadShouldExit(); ++i) {
            if (paced) {
                waitUntil(next);
                next += blockMs;
                const double now = juce::Time::getMillisecondCounterHiRes();
                if (now > next + blockMs)
                    next = now;
            }

            // A quiet sine at the input, for the recording scenario and input monitoring.
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
                auto* data = buffer.getWritePointer(ch);
                double p = phase;
                for (int n = 0; n < config.blockSize; ++n, p += step)
                    data[n] = static_cast<float>(0.1 * std::sin(p));
            }
            phase = std::fmod(phase + step * config.blockSize, juce::MathConstants<double>::twoPi);
            midi.clear();

            const auto start = juce::Time::getHighResolutionTicks();
            session.processHostedBlock(buffer, midi);
            const auto end = juce::Time::getHighResolutionTicks();

            if (i >= warmBlocks)
                times.push_back(juce::Time::highResolutionTicksToSeconds(end - start) * 1000.0);
        }

        finished.store(true, std::memory_order_release);
    }

    static void waitUntil(double targetMs)
    {
        for (;;) {
            const double left = targetMs - juce::Time::getMillisecondCounterHiRes();
            if (left <= 0.0)
                return;
            if (left > 2.0)
                juce::Thread::sleep(1);
            else
                juce::Thread::yield();
        }
    }

    std::vector<double> times;
    std::atomic<bool> finished { false };

private:
    AudioSession& session;
    Config config;
    int warmBlocks = 0;
    int measuredBlocks = 0;
    bool paced = true;
    double phase = 0.0;
};

/** Runs one measurement while the message thread keeps dispatching, as it does in the app. */
std::vector<double> measureBlocks(AudioSession& session, const Config& config, double seconds,
                                  double warmupSeconds, bool paced)
{
    const auto blocksFor = [&config](double s) {
        return juce::jmax(1, static_cast<int>(std::ceil(s * config.sampleRate / config.blockSize)));
    };

    BlockRunner runner(session, config, warmupSeconds > 0.0 ? blocksFor(warmupSeconds) : 0, blocksFor(seconds), paced);
    if (! runner.startRealtimeThread(juce::Thread::RealtimeOptions{}.withPeriodMs(config.budgetMs())))
        runner.startThread(juce::Thread::Priority::highest);

    while (! runner.finished.load(std::memory_order_acquire))
        juce::MessageManager::getInstance()->runDispatchLoopUntil(5);

    runner.stopThread(2000);
    return runner.times;
}

double threadCpuMs()
{
#if JUCE_WINDOWS
    FILETIME created {}, exited {}, kernel {}, user {};
    if (GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user) == 0)
        return 0.0;
    const auto toMs = [](const FILETIME& t) {
        const auto ticks = (static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
        return static_cast<double>(ticks) / 10000.0;
    };
    return toMs(kernel) + toMs(user);
#else
    return 0.0;
#endif
}

void pump(double ms)
{
    const double until = juce::Time::getMillisecondCounterHiRes() + ms;
    while (juce::Time::getMillisecondCounterHiRes() < until)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(5);
}

//==============================================================================
constexpr int kSongBars = 64;
constexpr double kSongBeats = 4.0 * static_cast<double>(kSongBars);

struct LaneInfo {
    te::Track* track = nullptr;
    juce::String name;
};

struct SongBuild {
    std::vector<LaneInfo> lanes;
    te::AudioTrack* bass = nullptr;
    te::AudioTrack* drumKey = nullptr;
    juce::StringArray sessionNotes;
};

te::VolumeAndPanPlugin* volumeOf(te::Track* track)
{
    if (auto* audio = dynamic_cast<te::AudioTrack*>(track))
        return audio->getVolumePlugin();
    if (auto* folder = dynamic_cast<te::FolderTrack*>(track))
        return folder->getVolumePlugin();
    return nullptr;
}

void addClipNote(te::MidiClip& clip, int pitch, double startBeat, double lengthBeats, int velocity)
{
    clip.getSequence().addNote(pitch, te::BeatPosition::fromBeats(startBeat),
                               te::BeatDuration::fromBeats(lengthBeats), velocity, 0, nullptr);
}

/** Kick on 1 and 3, snare on 2 and 4, closed hats on every eighth, for the whole song. */
void writeDrumPattern(te::MidiClip& clip)
{
    for (int bar = 0; bar < kSongBars; ++bar) {
        const double barBeat = 4.0 * static_cast<double>(bar);
        addClipNote(clip, 36, barBeat + 0.0, 0.12, 112);
        addClipNote(clip, 36, barBeat + 2.0, 0.12, 100);
        addClipNote(clip, 38, barBeat + 1.0, 0.12, 108);
        addClipNote(clip, 38, barBeat + 3.0, 0.12, 108);
        for (int eighth = 0; eighth < 8; ++eighth)
            addClipNote(clip, 42, barBeat + 0.5 * static_cast<double>(eighth), 0.08, 78);
    }
}

/** The chord roots C, Am, F, G as eighth notes, one bar each. */
void writeBassLine(te::MidiClip& clip)
{
    static const std::array<int, 4> roots { 36, 33, 29, 31 };
    for (int bar = 0; bar < kSongBars; ++bar) {
        const int root = roots[static_cast<std::size_t>(bar % 4)];
        for (int eighth = 0; eighth < 8; ++eighth)
            addClipNote(clip, root, 4.0 * static_cast<double>(bar) + 0.5 * static_cast<double>(eighth), 0.45, 96);
    }
}

/** Whole-bar C, Am, F, G triads around `base`. */
void writeChordPart(te::MidiClip& clip, int base)
{
    static const std::array<int, 4> roots { 0, 9, 5, 7 };
    static const std::array<int, 4> thirds { 4, 3, 4, 4 };
    for (int bar = 0; bar < kSongBars; ++bar) {
        const auto chord = static_cast<std::size_t>(bar % 4);
        const int root = base + roots[chord];
        const double barBeat = 4.0 * static_cast<double>(bar);
        addClipNote(clip, root, barBeat, 3.9, 86);
        addClipNote(clip, root + thirds[chord], barBeat, 3.9, 82);
        addClipNote(clip, root + 7, barBeat, 3.9, 82);
    }
}

/** One 16-note phrase per four bars, an arpeggio over that block's four chords. */
void writeLeadPart(te::MidiClip& clip)
{
    static const std::array<int, 4> roots { 0, 9, 5, 7 };
    static const std::array<int, 4> thirds { 4, 3, 4, 4 };
    for (int block = 0; block < kSongBars / 4; ++block) {
        for (int n = 0; n < 16; ++n) {
            const auto chord = static_cast<std::size_t>(n / 4);
            const int step = n % 4;
            const int degree = step == 0 ? 0 : (step == 1 ? thirds[chord] : (step == 2 ? 7 : 12));
            const int pitch = 72 + roots[chord] + degree;
            addClipNote(clip, pitch, 16.0 * static_cast<double>(block) + static_cast<double>(n), 0.9, 92);
        }
    }
}

/** A 64-bar sine bass line in the temp folder: the audio lane, and nothing else reads it. */
bool writeSineBassWav(const juce::File& file)
{
    constexpr double sampleRate = 48000.0;
    constexpr double eighthSeconds = 0.25 * 60.0 / 120.0 * 2.0; // an eighth at 120 BPM
    const int numSamples = static_cast<int>(juce::roundToInt(kSongBeats * 0.5 * sampleRate));
    static const std::array<double, 4> roots { 65.406, 55.0, 43.654, 49.0 };

    juce::AudioBuffer<float> buffer(1, numSamples);
    auto* data = buffer.getWritePointer(0);
    double phase = 0.0;
    const double phaseStep = juce::MathConstants<double>::twoPi / sampleRate;

    for (int i = 0; i < numSamples; ++i) {
        const double t = static_cast<double>(i) / sampleRate;
        const auto eighth = static_cast<int>(t / eighthSeconds);
        const double intoEighth = t - static_cast<double>(eighth) * eighthSeconds;
        const double envelope = 1.0 - intoEighth / eighthSeconds;
        const double hz = roots[static_cast<std::size_t>((eighth / 8) % 4)];
        data[i] = static_cast<float>(0.25 * envelope * std::sin(phase));
        phase += phaseStep * hz;
    }

    file.deleteFile();
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr || ! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(sampleRate)
                             .withNumChannels(1)
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);
    return writer != nullptr && writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

/** Loads the first factory SFZ patch in `category`; when the category has none, or its content is
    not installed, the New Tracks dialog's built-in instrument stays and the note says so.
    `--quick` keeps the patch's synth fallback and FX but skips the sample decode, which is the
    one part of the build that would push the quick bench past a minute. */
juce::String applyFactoryPatch(te::Edit& edit, te::AudioTrack& track, PluginHostManager& host,
                               PatchLibrary& library, const juce::String& category, bool loadSfz)
{
    for (const auto* patch : library.listPatches(category, {}, "instrument")) {
        if (patch == nullptr || patch->preferredKind != "sfz" || patch->preferredRelPath.isEmpty())
            continue;

        juce::String resolveNote;
        const auto content = PatchLibrary::resolveContentFile(patch->preferredRelPath, &resolveNote);
        const bool contentPresent = content.existsAsFile();

        auto patchToLoad = *patch;
        if (! contentPresent || ! loadSfz) {
            patchToLoad.preferredKind.clear();
            patchToLoad.preferredRelPath.clear();
        }

        juce::String error;
        if (! library.loadPatchInto(edit, track, patchToLoad, &error, false, true)) {
            host.insertBuiltInOnTrack(track, StarterInstrumentPlugin::xmlTypeName, 0);
            return category + ": patch " + patch->id + " failed (" + error + "); built-in instrument";
        }

        if (! contentPresent)
            return category + ": patch " + patch->id + ", SFZ content missing; fallback synth";
        if (! loadSfz)
            return category + ": patch " + patch->id + " (SFZ; quick: fallback synth, samples not decoded)";
        return category + ": patch " + patch->id + " (SFZ)";
    }

    host.insertBuiltInOnTrack(track, StarterInstrumentPlugin::xmlTypeName, 0);
    return category + ": no SFZ patch, built-in instrument";
}

bool insertSend(te::Track& track, int busNumber, float gainDb)
{
    auto sendPtr = track.edit.getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {});
    auto* send = dynamic_cast<te::AuxSendPlugin*>(sendPtr.get());
    if (send == nullptr)
        return false;

    int insertIndex = track.pluginList.size();
    if (auto* volume = track.pluginList.findFirstPluginOfType<te::VolumeAndPanPlugin>())
        if (const int volumeIndex = track.pluginList.indexOf(volume); volumeIndex >= 0)
            insertIndex = volumeIndex;

    track.pluginList.insertPlugin(sendPtr, insertIndex, nullptr);
    send->busNumber = busNumber;
    send->setGainDb(gainDb);
    return true;
}

/** A ramp per four bars, the same 0.70 to 0.85 gain range the old dense session used. */
void addVolumeRamps(te::VolumeAndPanPlugin& volume)
{
    constexpr double blockSeconds = 4.0 * 4.0 * 60.0 / 120.0;
    const double lengthSeconds = kSongBeats * 60.0 / 120.0;
    auto& curve = volume.volParam->getCurve();

    for (double start = 0.0; start < lengthSeconds; start += blockSeconds) {
        curve.addPoint(te::TimePosition::fromSeconds(start), 0.70f, 0.0f, nullptr);
        curve.addPoint(te::TimePosition::fromSeconds(juce::jmin(lengthSeconds, start + blockSeconds - 0.01)),
                       0.85f, 0.0f, nullptr);
    }
}

/** The song: eight lanes of plain tracks, 64 bars at 120 BPM 4/4. `copies` makes the dense
    session's three passes over the same lanes. */
bool buildSongSession(AudioSession& session, int copies, bool loadSfz, SongBuild& build, juce::String& error)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& host = session.getPluginHostManager();
    auto& library = PatchLibrary::shared();
    library.refresh();

    controller.resetToEmptyProject(host);
    edit.getUndoManager().clearUndoHistory();

    const auto wav = juce::File::getSpecialLocation(juce::File::tempDirectory)
                         .getChildFile("kantus_perf_bench_sine_bass.wav");
    if (! writeSineBassWav(wav)) {
        error = "could not write the synthetic bass WAV";
        return false;
    }

    const auto beatAt = [&edit](double beats) {
        return edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beats));
    };
    const te::TimeRange songRange { beatAt(0.0), beatAt(kSongBeats) };

    const std::vector<KitPad> pads {
        { 36, "Kick", 0, DrumPiece::kick },
        { 38, "Snare", 0, DrumPiece::snare },
        { 42, "Closed Hat", 1, DrumPiece::hatClosed },
    };

    for (int copy = 0; copy < copies; ++copy) {
        const auto suffix = copies > 1 ? " " + juce::String(copy + 1) : juce::String();

        auto* kit = DrumMachineKitController::createKit(edit, "Drums" + suffix, pads);
        auto* conductor = kit != nullptr ? DrumMachineKitController::findConductor(*kit) : nullptr;
        auto drumClip = conductor != nullptr ? conductor->insertMIDIClip("Drums", songRange, nullptr) : nullptr;
        if (kit == nullptr || conductor == nullptr || drumClip == nullptr) {
            error = "could not build the drum kit lane";
            return false;
        }
        writeDrumPattern(*drumClip);

        auto addMidiLane = [&](const juce::String& name, const juce::String& category,
                               const std::function<void(te::MidiClip&)>& write) -> te::AudioTrack* {
            auto* track = controller.addMidiTrack(name);
            auto clip = track != nullptr ? track->insertMIDIClip(name + " Clip", songRange, nullptr) : nullptr;
            if (clip == nullptr)
                return nullptr;

            write(*clip);
            build.sessionNotes.addIfNotAlreadyThere(applyFactoryPatch(edit, *track, host, library, category, loadSfz));
            return track;
        };

        auto* bass = addMidiLane("Bass" + suffix, "Bass", [](te::MidiClip& clip) { writeBassLine(clip); });
        auto* keys = addMidiLane("Keys" + suffix, "Electric Pianos", [](te::MidiClip& clip) { writeChordPart(clip, 60); });
        auto* pad = addMidiLane("Pad" + suffix, "Synthesizer", [](te::MidiClip& clip) { writeChordPart(clip, 48); });
        auto* lead = addMidiLane("Lead" + suffix, "Guitars", [](te::MidiClip& clip) { writeLeadPart(clip); });
        if (bass == nullptr || keys == nullptr || pad == nullptr || lead == nullptr) {
            error = "could not add an instrument lane";
            return false;
        }
        if (copy == 0)
            build.bass = bass;

        auto* audio = controller.addAudioTrack("Audio" + suffix);
        if (audio == nullptr
            || audio->insertWaveClip("Sine Bass", wav, te::ClipPosition { songRange, {} }, false) == nullptr) {
            error = "could not add the audio lane";
            return false;
        }

        auto* player = session.getKomitesController() != nullptr
                           ? session.getKomitesController()->createPlayer("bass_slap", "Komites" + suffix)
                           : nullptr;
        if (player == nullptr) {
            player = controller.addAudioTrack("Komites" + suffix);
            build.sessionNotes.addIfNotAlreadyThere("Komites player unavailable; a plain audio track stands in");
        }
        if (player == nullptr) {
            error = "could not add the Komites lane";
            return false;
        }

        auto* bus = controller.addAudioTrack("Bus" + suffix);
        if (bus == nullptr) {
            error = "could not add the bus lane";
            return false;
        }
        host.insertBuiltInOnTrack(*bus, StudioReverbPlugin::xmlTypeName);

        build.lanes.push_back({ kit, "Drums" + suffix });
        build.lanes.push_back({ bass, "Bass" + suffix });
        build.lanes.push_back({ keys, "Keys" + suffix });
        build.lanes.push_back({ pad, "Pad" + suffix });
        build.lanes.push_back({ lead, "Lead" + suffix });
        build.lanes.push_back({ audio, "Audio" + suffix });
        build.lanes.push_back({ player, "Komites" + suffix });
        build.lanes.push_back({ bus, "Bus" + suffix });

        if (copy == 0) {
            const auto padTracks = DrumMachineKitController::findPadTracks(*kit);
            build.drumKey = padTracks.empty() ? conductor : padTracks.front();
        }
    }

    return true;
}

/** The dense extras: two send buses, two sends on every lane, six ramped lanes, and the bass
    keyed from the drums. Fills `note` with what the session holds. */
bool addDenseExtras(AudioSession& session, SongBuild& build, juce::String& note, juce::String& error)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& host = session.getPluginHostManager();

    auto* reverbBus = controller.addAuxBusTrack("Reverb", 0);
    auto* delayBus = controller.addAuxBusTrack("Delay", 1);
    if (reverbBus == nullptr || delayBus == nullptr) {
        error = "could not add the two send buses";
        return false;
    }
    host.insertBuiltInOnTrack(*reverbBus, StudioReverbPlugin::xmlTypeName);
    host.insertBuiltInOnTrack(*delayBus, TapeDelayPlugin::xmlTypeName);

    int sends = 0;
    for (const auto& lane : build.lanes) {
        if (lane.track == nullptr)
            continue;
        sends += insertSend(*lane.track, 0, -12.0f) ? 1 : 0;
        sends += insertSend(*lane.track, 1, -18.0f) ? 1 : 0;
    }

    int automated = 0;
    for (const auto& lane : build.lanes) {
        if (automated >= 6)
            break;
        if (auto* volume = volumeOf(lane.track)) {
            addVolumeRamps(*volume);
            ++automated;
        }
    }

    juce::String sidechain = "none";
    if (build.bass != nullptr && build.drumKey != nullptr) {
        if (auto dynamics = host.insertBuiltInOnTrack(*build.bass, ChannelDynamicsPlugin::xmlTypeName)) {
            juce::String sideError;
            sidechain = PluginHostManager::setPluginSidechainSource(edit, *dynamics,
                                                                    build.drumKey->itemID.toString(), false,
                                                                    &sideError)
                            ? "bass keyed from the drums"
                            : ("not wired: " + sideError);
        } else {
            sidechain = "bass dynamics could not be inserted";
        }
    }

    note = juce::String(static_cast<int>(build.lanes.size())) + " lanes, " + juce::String(sends)
           + " sends to 2 buses, volume automation on " + juce::String(automated) + " lanes, sidechain "
           + sidechain + ", 64 bars at 120 BPM, no multi-out rack (no built-in multi-out instrument)";
    if (! build.sessionNotes.isEmpty())
        note += ". " + build.sessionNotes.joinIntoString("; ");
    return true;
}

/** Builds the dense session: the song's eight lanes three times over, then the two send buses,
    volume automation and the sidechain. `loadSfz` lets `--quick` skip the sample decode. */
bool buildDenseSession(AudioSession& session, bool loadSfz, juce::String& note, juce::String& error)
{
    SongBuild build;
    return buildSongSession(session, 3, loadSfz, build, error)
           && addDenseExtras(session, build, note, error);
}

/** The dense session built exactly as the bench has always built it, with its SFZ samples loaded. */
bool loadDenseSession(AudioSession& session, juce::String& note, juce::String& error)
{
    return buildDenseSession(session, true, note, error);
}

juce::String describeSongBuild(const SongBuild& build)
{
    juce::String note = "8 lanes (drums, bass, keys, pad, lead, audio, Komites, bus), 64 bars at 120 BPM, "
                        "no multi-out rack (no built-in multi-out instrument)";
    if (! build.sessionNotes.isEmpty())
        note += ". " + build.sessionNotes.joinIntoString("; ");
    return note;
}

void startTransportForRun(AudioSession& session, const juce::String& scenario)
{
    auto& transport = session.getEdit().getTransport();

    if (scenario == "starter-stopped") {
        if (transport.isPlaying())
            transport.stop(false, false);
        return;
    }

    if (scenario == "starter-recording") {
        session.toggleRecord(0);
        return;
    }

    // Songs start a quarter of the way in, past the intro, so each run plays full bars.
    const double length = session.getEdit().getLength().inSeconds();
    const double start = scenario == "starter-playing" ? 0.0 : length * 0.25;
    transport.setPosition(te::TimePosition::fromSeconds(start));
    transport.play(false);
}

void stopTransportAfterRun(AudioSession& session)
{
    auto& transport = session.getEdit().getTransport();
    if (transport.isPlaying() || transport.isRecording())
        transport.stop(false, true);
    pump(50.0);
}

//==============================================================================
struct CellResult {
    juce::String scenario;
    int threads = 0;
    Config config;
    std::vector<RunStats> runs;
    juce::String note;
};

struct JobResult {
    juce::String name;
    std::vector<double> ms;
    juce::String note;
};

juce::String fmt(double v, int digits = 3) { return juce::String(v, digits); }

juce::String spreadText(const std::vector<RunStats>& runs, double RunStats::*member, int digits = 3)
{
    std::vector<double> values;
    for (const auto& r : runs)
        values.push_back(r.*member);
    const auto s = spreadOf(values);
    return fmt(s.median, digits) + " (" + fmt(s.iqr, digits) + ")";
}

juce::var cellToVar(const CellResult& cell)
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty("scenario", cell.scenario);
    obj->setProperty("threads", cell.threads);
    obj->setProperty("sampleRate", cell.config.sampleRate);
    obj->setProperty("blockSize", cell.config.blockSize);
    obj->setProperty("budgetMs", cell.config.budgetMs());
    obj->setProperty("note", cell.note);
    juce::Array<juce::var> runs;
    for (const auto& r : cell.runs) {
        auto* run = new juce::DynamicObject();
        run->setProperty("p50", r.p50);
        run->setProperty("p99", r.p99);
        run->setProperty("max", r.max);
        run->setProperty("mean", r.mean);
        run->setProperty("xruns", r.xruns);
        run->setProperty("blocks", r.blocks);
        runs.add(juce::var(run));
    }
    obj->setProperty("runs", runs);
    return juce::var(obj);
}

} // namespace

//==============================================================================
int runPerfBench(const juce::StringArray& args, const std::function<void(const juce::String&)>& say,
                 const juce::String& commit)
{
    Options options;
    juce::String error;
    if (! parseOptions(args, options, error)) {
        say(error);
        return 2;
    }

    if (! options.outDir.createDirectory()) {
        say("Could not create " + options.outDir.getFullPathName());
        return 2;
    }

#if JUCE_WINDOWS
    // 1 ms sleeps, so the pacing loop can wait for a 2.67 ms block without spinning all of it.
    timeBeginPeriod(1);
#endif

    const auto started = juce::Time::getCurrentTime();
    say("Perf bench to " + options.outDir.getFullPathName() + " (" + juce::String(options.runs) + " runs of "
        + fmt(options.seconds, 1) + " s after " + fmt(options.warmupSeconds, 1) + " s warm-up, "
        + (options.paced ? "paced at the block rate" : "flat out") + ")");

    std::vector<CellResult> cells;
    std::vector<JobResult> jobs;
    std::vector<MessageStallWatch::Stall> stalls;
    std::map<juce::String, juce::String> ui;
    juce::String songNote;
    juce::String denseNote;
    int savedThreads = -1;

    auto runScenarios = [&](AudioSession& session, const juce::StringArray& names) {
        if (savedThreads < 0)
            savedThreads = session.getAudioThreadCountSetting();

        for (const auto& scenario : names) {
            if (! options.scenarios.contains(scenario))
                continue;

            for (int threads : options.threads) {
                session.setAudioThreadCount(threads);

                for (const auto& config : options.configs) {
                    CellResult cell;
                    cell.scenario = scenario;
                    cell.threads = threads;
                    cell.config = config;

                    juce::String startError;
                    if (! session.startHostedAudio(config.sampleRate, config.blockSize, &startError)) {
                        cell.note = "hosted audio failed: " + startError;
                        say("  " + scenario + " " + config.label() + ": " + cell.note);
                        cells.push_back(cell);
                        continue;
                    }

                    if (scenario == "starter-recording")
                        if (auto* track = te::getAudioTracks(session.getEdit())[0])
                            session.getProjectController().setTrackArmed(*track, true);

                    for (int run = 0; run < options.runs; ++run) {
                        startTransportForRun(session, scenario);
                        pump(30.0);
                        auto times = measureBlocks(session, config, options.seconds, options.warmupSeconds, options.paced);
                        if (scenario == "starter-recording" && run == 0)
                            cell.note = session.isRecording() ? "recording"
                                                              : ("not recording: " + session.getLastRecordStartError());
                        stopTransportAfterRun(session);
                        cell.runs.push_back(summarise(std::move(times), config.budgetMs()));
                    }

                    session.stopHostedAudio();
                    if (scenario == "song" && songNote.isNotEmpty())
                        cell.note = songNote;
                    if (scenario == "dense" && denseNote.isNotEmpty())
                        cell.note = denseNote;

                    say("  " + scenario + ", " + juce::String(threads) + " thread" + (threads == 1 ? "" : "s") + ", "
                        + config.label() + ": p50 " + spreadText(cell.runs, &RunStats::p50) + " ms, p99 "
                        + spreadText(cell.runs, &RunStats::p99) + " ms, max " + spreadText(cell.runs, &RunStats::max)
                        + " ms, xruns " + spreadText(cell.runs, &RunStats::xruns, 0) + " (budget "
                        + fmt(config.budgetMs(), 2) + " ms)" + (cell.note.isNotEmpty() ? "  [" + cell.note + "]" : ""));
                    cells.push_back(cell);
                }
            }
        }
    };

    // 1. The starter project, as a new session opens it.
    {
        AudioSession session(false);
        runScenarios(session, { "starter-stopped", "starter-playing", "starter-recording" });
        if (savedThreads >= 0)
            session.setAudioThreadCount(savedThreads);
    }

    // 2. The song: eight plain lanes on 64 bars, built in code.
    if (options.scenarios.contains("song")) {
        AudioSession session(false);
        SongBuild build;
        juce::String buildError;
        if (buildSongSession(session, 1, ! options.quick, build, buildError)) {
            songNote = describeSongBuild(build);
            say("  song session built: " + songNote);
            runScenarios(session, { "song" });
        } else {
            say("  song: could not build: " + buildError);
        }
        if (savedThreads >= 0)
            session.setAudioThreadCount(savedThreads);
    }

    // 3. The dense session, then the message-thread jobs and the UI on it.
    if (options.scenarios.contains("dense") || options.jobs || options.ui) {
        AudioSession session(false);
        const auto buildStart = juce::Time::getHighResolutionTicks();
        const bool loaded = options.quick ? buildDenseSession(session, false, denseNote, error)
                                          : loadDenseSession(session, denseNote, error);
        const double buildMs = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - buildStart) * 1000.0;

        if (! loaded) {
            say("  dense: could not build: " + error);
        } else {
            say("  dense session built in " + fmt(buildMs / 1000.0, 1) + " s: " + denseNote);
            runScenarios(session, { "dense" });

            MessageStallWatch watch;
            if (options.jobs) {
                jobs.push_back({ "Build the dense session (24 lanes, instruments loaded)", { buildMs }, {} });
                watch.start();
                pump(100.0);

                auto timeJob = [&](const juce::String& name, int repeats, const std::function<juce::String()>& job) {
                    JobResult result;
                    result.name = name;
                    for (int i = 0; i < repeats; ++i) {
                        const ScopedMessageTask task("perf-bench job");
                        const auto t0 = juce::Time::getHighResolutionTicks();
                        result.note = job();
                        result.ms.push_back(juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0) * 1000.0);
                        pump(50.0);
                    }
                    jobs.push_back(result);
                    say("  job: " + name + ": " + fmt(spreadOf(result.ms).median, 1) + " ms");
                };

                auto& e = session.getEdit();
                const auto bundle = options.outDir.getChildFile("perf_bench_dense.kantus");
                timeJob("Save the project bundle", 3, [&session, bundle] {
                    return session.getProjectController().saveProjectBundle(bundle) ? juce::String("saved") : juce::String("save failed");
                });
                bundle.deleteRecursively();

                te::MidiClip* target = nullptr;
                for (auto* track : te::getAudioTracks(e)) {
                    for (auto* clip : track->getClips())
                        if ((target = dynamic_cast<te::MidiClip*>(clip)) != nullptr)
                            break;
                    if (target != nullptr)
                        break;
                }

                if (target != nullptr) {
                    auto& um = e.getUndoManager();
                    timeJob("Add 500 notes as one undo step", 1, [&e, &um, target] {
                        um.beginNewTransaction("perf-bench notes");
                        auto& sequence = target->getSequence();
                        for (int i = 0; i < 500; ++i)
                            sequence.addNote(48 + (i % 24), te::BeatPosition::fromBeats(0.25 * i),
                                             te::BeatDuration::fromBeats(0.2), 90, 0, &um);
                        um.beginNewTransaction();
                        return juce::String(sequence.getNumNotes()) + " notes in the region";
                    });
                    timeJob("Undo the 500 notes", 1, [&um] { return um.undo() ? juce::String("undone") : juce::String("nothing to undo"); });
                    timeJob("Redo the 500 notes", 1, [&um] { return um.redo() ? juce::String("redone") : juce::String("nothing to redo"); });
                }

                // Wave P2: 200-bar 4-lane song and batched 500-note undo/redo jobs. The lanes are
                // plain MIDI now; the old session players are gone.
                {
                    AudioSession longSession(false);
                    auto& le = longSession.getEdit();
                    auto& ctrl = longSession.getProjectController();
                    const std::array<const char*, 4> chords { "Cmaj7", "Am7", "Fmaj7", "G7" };
                    for (int bar = 0; bar < 200; bar += 4)
                        ChordController::addChord(le, chords[static_cast<std::size_t>((bar / 4) % 4)],
                                                  bar * 4.0, 16.0, false);

                    const std::array<const char*, 4> names { "Drums 200", "Bass 200", "Keys 200", "Guitar 200" };
                    for (std::size_t t = 0; t < 4; ++t) {
                        if (auto* tr = ctrl.addMidiTrack(names[t])) {
                            auto clip = tr->insertMIDIClip(
                                "200-bar part",
                                { le.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)),
                                  le.tempoSequence.toTime(te::BeatPosition::fromBeats(800.0)) },
                                nullptr);
                            if (clip != nullptr) {
                                auto& sequence = clip->getSequence();
                                for (int bar = 0; bar < 200; ++bar) {
                                    const int root = 48 + static_cast<int>(t) * 7 + (bar % 12);
                                    sequence.addNote(root, te::BeatPosition::fromBeats(bar * 4.0),
                                                     te::BeatDuration::fromBeats(1.0), 90, 0, nullptr);
                                    sequence.addNote(root + 4, te::BeatPosition::fromBeats(bar * 4.0),
                                                     te::BeatDuration::fromBeats(1.0), 86, 0, nullptr);
                                    sequence.addNote(root + 7, te::BeatPosition::fromBeats(bar * 4.0),
                                                     te::BeatDuration::fromBeats(1.0), 86, 0, nullptr);
                                }
                            }
                        }
                    }
                    le.getUndoManager().clearUndoHistory();

                    if (auto* plainTrack = ctrl.addMidiTrack("Batch 500 Track")) {
                        auto plainClip = plainTrack->insertMIDIClip(
                            "200-bar Batch Target",
                            { le.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)),
                              le.tempoSequence.toTime(te::BeatPosition::fromBeats(800.0)) },
                            nullptr);
                        if (plainClip != nullptr) {
                            auto& lum = le.getUndoManager();
                            std::vector<MidiBatchNote> batchNotes;
                            batchNotes.reserve(500);
                            for (int i = 0; i < 500; ++i) {
                                MidiBatchNote bn;
                                bn.pitch = 48 + (i % 24);
                                bn.startBeat = 1.5 * i;
                                bn.lengthBeats = 0.25;
                                bn.velocity = 90;
                                batchNotes.push_back(bn);
                            }
                            timeJob("Batch-add 500 notes (200-bar clip)", 1, [&lum, plainClip, &batchNotes] {
                                lum.beginNewTransaction("perf-bench batch 500 notes");
                                MidiBatchWriteOptions opts;
                                opts.replaceNotes = false;
                                opts.replaceControllers = false;
                                opts.keepSysex = true;
                                writeMidiBatchToClip(*plainClip, batchNotes, {}, opts, &lum);
                                lum.beginNewTransaction();
                                return juce::String(plainClip->getSequence().getNumNotes()) + " notes in the clip";
                            });
                            timeJob("Undo 500 batched notes (200-bar clip)", 1, [&lum] {
                                return lum.undo() ? juce::String("undone") : juce::String("nothing to undo");
                            });
                            timeJob("Redo 500 batched notes (200-bar clip)", 1, [&lum] {
                                return lum.redo() ? juce::String("redone") : juce::String("nothing to redo");
                            });
                        }
                    }
                }

                // Wave P3 scripted session: open bundle -> edit 500 notes (PianoRoll attached)
                // -> async manual save -> async autosave -> undo, asserting max stall <= 50 ms.
                {
                    const auto p3Bundle = options.outDir.getChildFile("perf_bench_p3_session.kantus");
                    p3Bundle.deleteRecursively();

                    {
                        AudioSession seedSession(false);
                        auto& se = seedSession.getEdit();
                        auto& sctrl = seedSession.getProjectController();
                        const std::array<const char*, 4> names { "P3 Drums", "P3 Bass", "P3 Keys", "P3 Guitar" };
                        ChordController::addChord(se, "Cmaj7", 0.0, 16.0, false);
                        for (std::size_t t = 0; t < 4; ++t) {
                            if (auto* tr = sctrl.addMidiTrack(names[t])) {
                                auto clip = tr->insertMIDIClip(
                                    "P3 part",
                                    { se.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)),
                                      se.tempoSequence.toTime(te::BeatPosition::fromBeats(32.0)) },
                                    nullptr);
                                if (clip != nullptr) {
                                    auto& sequence = clip->getSequence();
                                    for (int bar = 0; bar < 8; ++bar) {
                                        const int root = 48 + static_cast<int>(t) * 5 + (bar % 4);
                                        sequence.addNote(root, te::BeatPosition::fromBeats(bar * 4.0),
                                                         te::BeatDuration::fromBeats(2.0), 90, 0, nullptr);
                                        sequence.addNote(root + 4, te::BeatPosition::fromBeats(bar * 4.0),
                                                         te::BeatDuration::fromBeats(2.0), 86, 0, nullptr);
                                    }
                                }
                            }
                        }
                        if (auto* plainTr = sctrl.addMidiTrack("P3 Lead")) {
                            plainTr->insertMIDIClip("Lead Clip",
                                                    { se.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)),
                                                      se.tempoSequence.toTime(te::BeatPosition::fromBeats(160.0)) },
                                                    nullptr);
                        }
                        sctrl.saveProjectBundle(p3Bundle);
                    }

                    AudioSession p3Session(false);
                    NormaLookAndFeel p3LookAndFeel;
                    PianoRollComponent p3PianoRoll(p3Session.getEdit(), p3LookAndFeel);
                    p3PianoRoll.setBounds(0, 0, 1280, 480);
                    p3PianoRoll.setVisible(true);
                    SessionSafety p3Safety(p3Session.getProjectController(), p3Session.getEdit());

                    MessageStallWatch p3Watch;
                    p3Watch.start();
                    pump(40.0);

                    const auto tScript0 = juce::Time::getHighResolutionTicks();

                    double openMs = 0.0;
                    {
                        const ScopedMessageTask task("p3 open");
                        const auto t0 = juce::Time::getHighResolutionTicks();
                        p3Session.getProjectController().loadProjectBundle(p3Bundle);
                        p3Safety.setEdit(p3Session.getEdit());
                        p3Safety.setProjectFile(p3Bundle);
                        p3Safety.markClean();
                        p3PianoRoll.setEdit(p3Session.getEdit());
                        openMs = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0) * 1000.0;
                    }
                    pump(25.0);

                    te::MidiClip* p3Target = nullptr;
                    for (auto* tr : te::getAudioTracks(p3Session.getEdit())) {
                        if (tr->getName() == "P3 Lead") {
                            for (auto* c : tr->getClips())
                                if ((p3Target = dynamic_cast<te::MidiClip*>(c)) != nullptr)
                                    break;
                        }
                    }
                    if (p3Target != nullptr)
                        p3PianoRoll.setTargetClip(p3Target);

                    double editMs = 0.0;
                    if (p3Target != nullptr) {
                        const ScopedMessageTask task("p3 edit 500 notes");
                        auto& um = p3Session.getEdit().getUndoManager();
                        std::vector<MidiBatchNote> bnList;
                        bnList.reserve(500);
                        for (int i = 0; i < 500; ++i) {
                            MidiBatchNote bn;
                            bn.pitch = 48 + (i % 24);
                            bn.startBeat = 0.25 * i;
                            bn.lengthBeats = 0.2;
                            bn.velocity = 90;
                            bnList.push_back(bn);
                        }
                        const auto t0 = juce::Time::getHighResolutionTicks();
                        um.beginNewTransaction("p3 edit 500 notes");
                        MidiBatchWriteOptions opts;
                        opts.replaceNotes = false;
                        opts.replaceControllers = false;
                        writeMidiBatchToClip(*p3Target, bnList, {}, opts, &um);
                        um.beginNewTransaction();
                        p3Safety.noteStateChanged();
                        editMs = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0) * 1000.0;
                    }
                    pump(40.0);

                    double saveTriggerMs = 0.0;
                    {
                        const ScopedMessageTask task("p3 manual save trigger");
                        const auto t0 = juce::Time::getHighResolutionTicks();
                        p3Safety.requestManualSave(p3Bundle, false, true, {}, {});
                        saveTriggerMs = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0) * 1000.0;
                    }
                    for (int guard = 0; guard < 500 && p3Safety.hasPendingAutosaveWrite(); ++guard)
                        pump(5.0);

                    if (p3Target != nullptr) {
                        auto& um = p3Session.getEdit().getUndoManager();
                        um.beginNewTransaction("p3 autosave edit");
                        p3Target->getSequence().addNote(72, te::BeatPosition::fromBeats(130.0), te::BeatDuration::fromBeats(0.5), 100, 0, &um);
                        um.beginNewTransaction();
                        p3Safety.noteStateChanged();
                    }
                    pump(25.0);

                    double autosaveTriggerMs = 0.0;
                    {
                        const ScopedMessageTask task("p3 autosave trigger");
                        const auto t0 = juce::Time::getHighResolutionTicks();
                        p3Safety.requestAutosave(juce::Time::currentTimeMillis() + 600000);
                        autosaveTriggerMs = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0) * 1000.0;
                    }
                    for (int guard = 0; guard < 500 && p3Safety.hasPendingAutosaveWrite(); ++guard)
                        pump(5.0);

                    double undoMs = 0.0;
                    {
                        const ScopedMessageTask task("p3 undo");
                        const auto t0 = juce::Time::getHighResolutionTicks();
                        p3Session.getEdit().getUndoManager().undo();
                        p3Session.getEdit().getUndoManager().undo();
                        undoMs = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0) * 1000.0;
                    }
                    pump(40.0);

                    const double totalScriptMs = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - tScript0) * 1000.0;
                    p3Watch.stop();
                    const auto p3Stalls = p3Watch.takeStalls();
                    double maxP3StallMs = 0.0;
                    for (const auto& s : p3Stalls)
                        maxP3StallMs = std::max(maxP3StallMs, s.ms);

                    p3Safety.waitForAutosaveWrite(5000);
                    p3Safety.deleteAutosave();
                    p3Bundle.deleteRecursively();

                    JobResult p3Job;
                    p3Job.name = "P3 scripted session (open -> edit 500 notes -> save -> autosave -> undo)";
                    p3Job.ms.push_back(totalScriptMs);
                    p3Job.note = "open=" + fmt(openMs, 1) + " ms, edit=" + fmt(editMs, 1)
                               + " ms, saveTrigger=" + fmt(saveTriggerMs, 1)
                               + " ms, autosaveTrigger=" + fmt(autosaveTriggerMs, 1)
                               + " ms, undo=" + fmt(undoMs, 1)
                               + " ms, maxStall=" + fmt(maxP3StallMs, 1) + " ms ("
                               + juce::String(static_cast<int>(p3Stalls.size())) + " stalls > 16 ms)";
                    jobs.push_back(p3Job);
                    say("  job: " + p3Job.name + ": " + fmt(totalScriptMs, 1) + " ms [" + p3Job.note + "]");
                }

                pump(200.0);
                watch.stop();
                stalls = watch.takeStalls();
            }

            if (options.ui) {
                auto view = std::make_unique<MainComponent>(session, Appearance::dark);
                view->configureForScreenshotView("arrange");
                view->setBounds(0, 0, 1920, 1080);
                pump(300.0);

                // The message thread's own CPU time per second: timers, model refreshes and
                // repaint requests. With no window on screen nothing is painted here.
                const double cpu0 = threadCpuMs();
                const double wall0 = juce::Time::getMillisecondCounterHiRes();
                pump(5000.0);
                const double stoppedCpu = (threadCpuMs() - cpu0) / ((juce::Time::getMillisecondCounterHiRes() - wall0) / 1000.0);
                ui["Message thread CPU, stopped (ms per s)"] = fmt(stoppedCpu, 1);

                const Config uiConfig { 48000.0, 256 };
                juce::String uiError;
                if (session.startHostedAudio(uiConfig.sampleRate, uiConfig.blockSize, &uiError)) {
                    startTransportForRun(session, "dense");
                    const double cpu1 = threadCpuMs();
                    const double wall1 = juce::Time::getMillisecondCounterHiRes();
                    auto times = measureBlocks(session, uiConfig, 5.0, 0.5, true);
                    const double playingCpu = (threadCpuMs() - cpu1) / ((juce::Time::getMillisecondCounterHiRes() - wall1) / 1000.0);
                    stopTransportAfterRun(session);
                    session.stopHostedAudio();
                    const auto stats = summarise(std::move(times), uiConfig.budgetMs());
                    ui["Message thread CPU, playing (ms per s)"] = fmt(playingCpu, 1);
                    ui["Audio p99 with the UI open, 48 kHz / 256 (ms)"] = fmt(stats.p99);
                } else {
                    ui["Message thread CPU, playing (ms per s)"] = "hosted audio failed: " + uiError;
                }

                // Full-frame paint into a software image at 1920 x 1080, ten frames per view.
                for (const auto* mode : { "arrange", "mixer", "pianoroll" }) {
                    view->configureForScreenshotView(mode);
                    std::vector<double> paint;
                    for (int frame = 0; frame < 10; ++frame) {
                        double ms = 0.0;
                        (void) view->renderToImage(1920, 1080, 1.0f, &ms);
                        paint.push_back(ms);
                    }
                    const auto s = spreadOf(paint);
                    ui["Full-frame paint, " + juce::String(mode) + " (ms, median of 10)"] = fmt(s.median, 1) + " (IQR " + fmt(s.iqr, 1) + ")";
                }

                view.reset();
                for (const auto& [key, value] : ui)
                    say("  ui: " + key + ": " + value);
            }
        }

        if (savedThreads >= 0)
            session.setAudioThreadCount(savedThreads);
    }

#if JUCE_WINDOWS
    timeEndPeriod(1);
#endif

    // Reports.
    const double minutes = (juce::Time::getCurrentTime() - started).inMinutes();
    auto* root = new juce::DynamicObject();
    root->setProperty("commit", commit);
    root->setProperty("date", started.toISO8601(true));
    root->setProperty("cpu", juce::SystemStats::getCpuModel());
    root->setProperty("logicalCores", juce::SystemStats::getNumCpus());
    root->setProperty("os", juce::SystemStats::getOperatingSystemName());
    root->setProperty("runs", options.runs);
    root->setProperty("seconds", options.seconds);
    root->setProperty("warmupSeconds", options.warmupSeconds);
    root->setProperty("paced", options.paced);
    root->setProperty("minutes", minutes);
    juce::Array<juce::var> cellVars;
    for (const auto& cell : cells)
        cellVars.add(cellToVar(cell));
    root->setProperty("audio", cellVars);
    juce::Array<juce::var> jobVars;
    for (const auto& job : jobs) {
        auto* obj = new juce::DynamicObject();
        obj->setProperty("name", job.name);
        juce::Array<juce::var> ms;
        for (double v : job.ms)
            ms.add(v);
        obj->setProperty("ms", ms);
        obj->setProperty("note", job.note);
        jobVars.add(juce::var(obj));
    }
    root->setProperty("jobs", jobVars);
    juce::Array<juce::var> stallVars;
    for (const auto& s : stalls) {
        auto* obj = new juce::DynamicObject();
        obj->setProperty("task", s.task);
        obj->setProperty("ms", s.ms);
        obj->setProperty("atSeconds", s.atSeconds);
        stallVars.add(juce::var(obj));
    }
    root->setProperty("stalls", stallVars);
    auto* uiObj = new juce::DynamicObject();
    for (const auto& [key, value] : ui)
        uiObj->setProperty(juce::Identifier(key.removeCharacters(" ,()/.").replaceCharacter('-', '_')), value);
    root->setProperty("ui", juce::var(uiObj));
    options.outDir.getChildFile("perf_bench.json").replaceWithText(juce::JSON::toString(juce::var(root)));

    juce::String md;
    md << "# Kantus perf bench\n\n";
    md << "- Commit `" << commit << "`, " << started.toString(true, true, false, true) << ", " << fmt(minutes, 1) << " minutes\n";
    md << "- " << juce::SystemStats::getCpuModel() << ", " << juce::SystemStats::getNumCpus() << " logical cores, "
       << juce::SystemStats::getOperatingSystemName() << "\n";
    md << "- " << options.runs << " runs of " << fmt(options.seconds, 1) << " s after " << fmt(options.warmupSeconds, 1)
       << " s warm-up, " << (options.paced ? "paced at the block rate on a real-time thread" : "flat out") << "\n\n";
    md << "## Audio callback\n\n";
    md << "Time of one hosted device callback, in ms: the whole live graph plus Kantus's own callback. Each cell is the median of the runs, "
          "with the IQR in brackets. An xrun is a callback longer than the block.\n\n";
    md << "| Scenario | Threads | Rate / block | Budget | p50 | p99 | Max | Xruns per run | Note |\n|---|---|---|---|---|---|---|---|---|\n";
    for (const auto& cell : cells)
        md << "| " << cell.scenario << " | " << cell.threads << " | " << cell.config.label() << " | " << fmt(cell.config.budgetMs(), 2)
           << " | " << spreadText(cell.runs, &RunStats::p50) << " | " << spreadText(cell.runs, &RunStats::p99) << " | "
           << spreadText(cell.runs, &RunStats::max) << " | " << spreadText(cell.runs, &RunStats::xruns, 0) << " | " << cell.note << " |\n";

    if (! jobs.empty()) {
        md << "\n## Message-thread jobs (dense session)\n\n| Job | ms (median) | Runs | Note |\n|---|---|---|---|\n";
        for (const auto& job : jobs)
            md << "| " << job.name << " | " << fmt(spreadOf(job.ms).median, 1) << " | " << (int) job.ms.size() << " | " << job.note << " |\n";
        md << "\n## The stall watch during the jobs\n\n```\n" << MessageStallWatch::describe(stalls) << "```\n";
    }

    if (! ui.empty()) {
        md << "\n## UI (dense session, main window 1920 x 1080, not on screen)\n\n| Measure | Value |\n|---|---|\n";
        for (const auto& [key, value] : ui)
            md << "| " << key << " | " << value << " |\n";
        md << "\nWith no window on screen, components that check isShowing() skip work, and nothing is painted by the system. "
              "The paint rows are a software render of the whole tree, comparable from wave to wave but not Direct2D's own cost.\n";
    }

    options.outDir.getChildFile("perf_bench.md").replaceWithText(md);
    say("Wrote " + options.outDir.getChildFile("perf_bench.md").getFullPathName());
    return 0;
}

} // namespace kantus
