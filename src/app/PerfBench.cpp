#include "app/PerfBench.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/MessageStallWatch.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/PianoRollComponent.h"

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
