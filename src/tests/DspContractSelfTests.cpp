#include "tests/DspContractSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "dsp/TrimProcessor.h"
#include "engine/AudioSession.h"
#include "tests/DspContractHelpers.h"
#include "tests/RtAllocationProbe.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

// Dsp-contract suite, docs/dsp-spec.md section 7. Written from the spec, not from the code: the numbers
// are the spec's floors. Every check prints its raw measurement, then calls check(name, passed).
// Failures on today's code are expected; the report names the spec item that should fix each one.

namespace kantus::tests {

namespace {

namespace te = tracktion;
namespace dc = kantus::tests::dspc;

using Configure = std::function<void(te::Plugin&)>;
using Automate = std::function<void(te::Plugin&, std::int64_t, te::MidiMessageArray&)>;

constexpr double kRates[] = { 44100.0, 48000.0, 96000.0 };
constexpr double kRenderRate = 48000.0; // T2, T4, T5 and T6 run at one rate (the spec's costly cases)
constexpr int kPrepared = 512;          // block size the plugins are prepared for

//==============================================================================
// Small utilities.

std::string num(double value, int digits = 3)
{
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), "%.*f", digits, value);
    return buffer;
}

std::string rateTag(double sampleRate)
{
    return " @" + std::to_string(static_cast<int>(sampleRate));
}

/** Prints the raw measurement and passes the verdict to the suite. */
void report(const CheckFn& check, const std::string& name, bool ok, const std::string& detail)
{
    std::cout << name << "  " << detail << (ok ? "  PASS" : "  FAIL") << '\n';
    std::cout.flush();
    check(juce::String(name.c_str()), ok);
}

te::Plugin::Ptr createPlugin(te::Edit& edit, const char* xmlTypeName)
{
    return edit.getPluginCache().createNewPlugin(xmlTypeName, {});
}

void setValue(te::Plugin& plugin, const char* parameterID, double value)
{
    if (auto parameter = plugin.getAutomatableParameterByID(parameterID))
        parameter->setParameter(static_cast<float>(value), juce::dontSendNotification);
}

void initPlugin(te::Plugin& plugin, double sampleRate, int blockSize)
{
    plugin.baseClassInitialise(te::PluginInitialisationInfo { te::TimePosition::fromSeconds(0.0), sampleRate, blockSize });
}

juce::MidiMessage noteOn(int note, int velocity)
{
    return juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(velocity));
}

juce::MidiMessage noteOff(int note)
{
    return juce::MidiMessage::noteOff(1, note);
}

/** Peak of `out` over [from, to) against the level the input should give, in dB. */
double peakGainDb(const dc::Signal& out, int from, int to, double expectedPeak)
{
    return dc::dbOf(dc::peakOver(out, from, to) / std::max(1.0e-12, expectedPeak));
}

//==============================================================================
// One rendering entry point: a fresh plugin, configured, initialised, rendered, deleted.

struct Run {
    const char* xml = nullptr;
    double sampleRate = kRenderRate;
    int prepared = kPrepared;      ///< block size given to baseClassInitialise
    int capacity = kPrepared;      ///< largest block handed to applyToBuffer
    Configure configure;           ///< before initialise (parameters)
    Configure afterInit;           ///< after initialise (SFZ and sample loading)
    Automate automate;             ///< at the start of each block (parameter changes and MIDI)
    dc::RenderOptions options;     ///< block pattern, boundaries, zero blocks, allocation count
    double* renderMilliseconds = nullptr; ///< when set, receives the time spent in renderPlugin only
};

/** Renders `input` through a fresh instance. Returns an empty signal when the plugin cannot be created. */
dc::Signal render(te::Edit& edit, const Run& run, const dc::Signal& input)
{
    auto plugin = createPlugin(edit, run.xml);
    if (plugin == nullptr)
        return {};

    if (run.configure)
        run.configure(*plugin);

    initPlugin(*plugin, run.sampleRate, run.prepared);

    if (run.afterInit)
        run.afterInit(*plugin);

    // JUCE loads the reverb's impulse response on a background thread. A headless render waits for
    // it, as an offline render does, so IR mode renders the same every time.
    if (auto* reverb = dynamic_cast<kantus::StudioReverbPlugin*>(plugin.get()))
        reverb->waitForImpulseResponse(2000);

    dc::Signal output(2, input.getNumSamples());
    dc::RenderOptions options = run.options;
    te::Plugin* target = plugin.get();
    const Automate& automate = run.automate;
    options.beforeBlock = [target, &automate](std::int64_t position, te::MidiMessageArray& midi) {
        if (automate)
            automate(*target, position, midi);
    };

    // Timing covers the audio calls only, so plugin set-up and sample loading do not dilute a CPU ratio.
    const auto start = std::chrono::steady_clock::now();
    dc::renderPlugin(*target, input, output, run.sampleRate, run.capacity, options);
    const auto stop = std::chrono::steady_clock::now();
    if (run.renderMilliseconds != nullptr)
        *run.renderMilliseconds = std::chrono::duration<double, std::milli>(stop - start).count();

    plugin->baseClassDeinitialise();
    plugin->deleteFromParent();
    return output;
}

struct RenderTimes {
    double silentMs = 0.0;
    double steadyMs = 0.0;
};

/** Times a silent render against a steady one: one untimed warm-up of each, then three rounds that
    alternate them, keeping each side's fastest. Alternating means a burst of background load or a
    clock change hits both sides alike; timing all of one side first let a single burst fail the
    ratio. NaN when a plugin cannot be created, so a CPU check built on it fails. */
RenderTimes fastestRenderMsPair(te::Edit& edit, const Run& silentRun, const dc::Signal& silentInput,
                                const Run& steadyRun, const dc::Signal& steadyInput)
{
    const auto timeOnce = [&edit](const Run& run, const dc::Signal& input) {
        double ms = -1.0;
        Run timed = run;
        timed.renderMilliseconds = &ms;
        (void) render(edit, timed, input);
        return ms;
    };

    const double nan = std::nan("");
    if (timeOnce(silentRun, silentInput) < 0.0 || timeOnce(steadyRun, steadyInput) < 0.0)
        return { nan, nan };

    RenderTimes best { 1.0e12, 1.0e12 };
    for (int round = 0; round < 3; ++round) {
        const double silentMs = timeOnce(silentRun, silentInput);
        const double steadyMs = timeOnce(steadyRun, steadyInput);
        if (silentMs < 0.0 || steadyMs < 0.0)
            return { nan, nan };
        best.silentMs = std::min(best.silentMs, silentMs);
        best.steadyMs = std::min(best.steadyMs, steadyMs);
    }
    return best;
}

//==============================================================================
// Processor catalogue for the effects. Neutral is spec section 2; active is a non-trivial setting that
// the robustness tests drive. The instrument and the Quick Sampler are built in their own tests.

struct Effect {
    std::string name;
    const char* xml;
    Configure neutral;
    Configure active;
    double tailSeconds; ///< 0 when the processor has no state to decay
};

void driveConfig(te::Plugin& p, int mode, double drive, double mix)
{
    setValue(p, "mode", mode);
    setValue(p, "drive", drive);
    setValue(p, "mix", mix);
    setValue(p, "toneHz", 18000.0); // filters open
    setValue(p, "lowCutHz", 20.0);
    setValue(p, "outputDb", 0.0);
}

void filterConfig(te::Plugin& p, int mode, double cutoff, double resonance, double drive, double mix)
{
    setValue(p, "mode", mode);
    setValue(p, "slope", 0.0);
    setValue(p, "cutoffHz", cutoff);
    setValue(p, "resonance", resonance);
    setValue(p, "drive", drive);
    setValue(p, "mix", mix);
}

void reverbConfig(te::Plugin& p, int mode, double wet)
{
    setValue(p, "mode", mode);
    setValue(p, "wetPct", wet);
    setValue(p, "dryPct", 100.0);
}

void modulationConfig(te::Plugin& p, int mode, double mix)
{
    setValue(p, "mode", mode);
    setValue(p, "mix", mix);
    setValue(p, "depth", 50.0);
    setValue(p, "feedback", 30.0);
    setValue(p, "rateHz", 1.0);
}

void tapeConfig(te::Plugin& p, double mix)
{
    setValue(p, "mix", mix);
    setValue(p, "timeMs", 300.0);
    setValue(p, "feedback", 40.0);
    setValue(p, "syncDivision", 0.0);
}

void dynamicsNeutral(te::Plugin& p)
{
    if (auto* d = dynamic_cast<kantus::ChannelDynamicsPlugin*>(&p)) {
        d->setGateEnabled(false);
        d->setCompEnabled(false);
        d->setLimiterEnabled(false);
        d->setMakeupDb(0.0f);
    }
}

std::vector<Effect> effectCatalogue()
{
    std::vector<Effect> list;

    list.push_back({ "Studio Drive tube", kantus::StudioDrivePlugin::xmlTypeName,
                     [](te::Plugin& p) { driveConfig(p, 0, 0.0, 100.0); },
                     [](te::Plugin& p) { driveConfig(p, 0, 50.0, 100.0); }, 6.0 });

    list.push_back({ "Studio Filter", kantus::StudioFilterPlugin::xmlTypeName,
                     [](te::Plugin& p) { filterConfig(p, 0, 2400.0, 18.0, 0.0, 0.0); },
                     [](te::Plugin& p) { filterConfig(p, 0, 2400.0, 18.0, 0.0, 100.0); }, 6.0 });

    list.push_back({ "Channel EQ", kantus::ChannelEqPlugin::xmlTypeName,
                     [](te::Plugin&) {},
                     [](te::Plugin& p) {
                         if (auto* eq = dynamic_cast<kantus::ChannelEqPlugin*>(&p)) {
                             auto band = eq->getBand(3);
                             band.gainDb = 6.0f;
                             eq->setBand(3, band);
                         }
                     },
                     1.0 });

    list.push_back({ "Channel Dynamics", kantus::ChannelDynamicsPlugin::xmlTypeName,
                     dynamicsNeutral,
                     [](te::Plugin& p) {
                         if (auto* d = dynamic_cast<kantus::ChannelDynamicsPlugin*>(&p)) {
                             d->setCompEnabled(true);
                             d->setThresholdDb(-20.0f);
                             d->setRatio(4.0f);
                             d->setAttackMs(5.0f);
                             d->setReleaseMs(80.0f);
                         }
                     },
                     0.0 });

    list.push_back({ "Master Limiter", kantus::MasterLimiterPlugin::xmlTypeName,
                     [](te::Plugin& p) {
                         if (auto* l = dynamic_cast<kantus::MasterLimiterPlugin*>(&p))
                             l->setCeilingDb(-1.0f);
                     },
                     [](te::Plugin& p) {
                         if (auto* l = dynamic_cast<kantus::MasterLimiterPlugin*>(&p))
                             l->setCeilingDb(-1.0f);
                     },
                     0.0 });

    list.push_back({ "Studio Reverb", kantus::StudioReverbPlugin::xmlTypeName,
                     [](te::Plugin& p) { reverbConfig(p, 0, 0.0); },
                     [](te::Plugin& p) { reverbConfig(p, 0, 50.0); }, 6.0 });

    list.push_back({ "Tape Delay", kantus::TapeDelayPlugin::xmlTypeName,
                     [](te::Plugin& p) { tapeConfig(p, 0.0); },
                     [](te::Plugin& p) { tapeConfig(p, 50.0); }, 6.0 });

    list.push_back({ "Studio Modulation", kantus::StudioModulationPlugin::xmlTypeName,
                     [](te::Plugin& p) { modulationConfig(p, 0, 0.0); },
                     [](te::Plugin& p) { modulationConfig(p, 0, 50.0); }, 6.0 });

    list.push_back({ "Trim", kantus::TrimPlugin::xmlTypeName,
                     [](te::Plugin& p) { setValue(p, "trimDb", 0.0); },
                     [](te::Plugin& p) { setValue(p, "trimDb", 3.0); },
                     0.0 });

    return list;
}

//==============================================================================
// Level results for T1.

struct Level {
    bool created = false;
    bool finite = true;
    double gainDb = -200.0;
};

void reportLevel(const CheckFn& check, const std::string& name, const Level& level, double limitDb)
{
    const bool ok = level.created && level.finite && std::abs(level.gainDb) <= limitDb;
    const std::string shown = level.created ? num(level.gainDb) : std::string("n/a");
    report(check, name, ok, "gain=" + shown + " dB (limit +/-" + num(limitDb, 2) + ")");
}

/** Settled gain of a steady 1 kHz sine through an effect. The window is the middle of the render, after latency. */
Level steadyLevel(te::Edit& edit, const Effect& effect, const Configure& configure, double sampleRate, double amplitude)
{
    constexpr double seconds = 1.5;
    const int numSamples = static_cast<int>(seconds * sampleRate);
    const dc::Signal input = dc::makeSine(numSamples, 1000.0, amplitude, sampleRate);

    Run run;
    run.xml = effect.xml;
    run.sampleRate = sampleRate;
    run.configure = configure;

    const dc::Signal out = render(edit, run, input);
    Level level;

    if (out.getNumSamples() != numSamples)
        return level;

    level.created = true;
    level.finite = dc::allFinite(out);
    const int from = static_cast<int>(0.5 * sampleRate);
    const int to = static_cast<int>(1.0 * sampleRate);
    level.gainDb = dc::gainDbOver(out, input, from, to);
    return level;
}

/** Peak gain of a sample-based voice (instrument or Quick Sampler) against the peak the sample should give. */
Level peakLevelOf(const dc::Signal& out, double sampleRate, double expectedPeak)
{
    Level level;
    if (out.getNumSamples() == 0)
        return level;

    level.created = true;
    level.finite = dc::allFinite(out);
    level.gainDb = peakGainDb(out, static_cast<int>(0.5 * sampleRate), static_cast<int>(1.0 * sampleRate), expectedPeak);
    return level;
}

//==============================================================================
// Sample sources for the instrument and the Quick Sampler. Each file is a 440 Hz sine, so each key of the
// generated SFZ plays it at its natural pitch.

juce::File makeScratchFolder()
{
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("KantusDspContract_" + juce::String(juce::Time::currentTimeMillis()));
    folder.createDirectory();
    return folder;
}

bool writeWav(const juce::File& file, const std::vector<float>& samples, double sampleRate)
{
    file.deleteFile();
    auto output = file.createOutputStream();

    if (output == nullptr || ! output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wavFormat;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(sampleRate)
                             .withNumChannels(1)
                             .withBitsPerSample(24);
    auto writer = wavFormat.createWriterFor(stream, options);

    if (writer == nullptr)
        return false;

    juce::AudioBuffer<float> buffer(1, static_cast<int>(samples.size()));
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        buffer.setSample(0, i, samples[static_cast<std::size_t>(i)]);

    const bool ok = writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
    writer.reset();
    return ok;
}

std::string regionsText(const std::string& wav, const std::string& opcodes, int firstKey, int lastKey)
{
    std::string text;

    for (int key = firstKey; key <= lastKey; ++key)
        text += "<region> sample=" + wav + " lokey=" + std::to_string(key) + " hikey=" + std::to_string(key)
                + " pitch_keycenter=" + std::to_string(key) + " " + opcodes + "\n";

    return text;
}

struct SampleFiles {
    juce::File folder;
    juce::File tone;        ///< 5 s of 440 Hz at full scale
    juce::File impulse;     ///< a single full-scale sample after one silent frame
    juce::File toneSfz;     ///< keys 20 to 100, full scale
    juce::File impulseSfz;  ///< key 60 only, the impulse
    juce::File chokeSfz;    ///< key 60 in group 1 with off_by 2, key 62 in group 2 at -48.2 dB
    juce::File stealSfz;    ///< keys 20 to 84 at -48.2 dB, so 64 voices sum to -12 dBFS
    juce::File levelSfz[3]; ///< keys 60 to 63 at 0, -6 and -40 dB
    bool valid = false;
};

SampleFiles writeSampleFiles(double sampleRate)
{
    SampleFiles files;
    files.folder = makeScratchFolder();
    const int toneSamples = static_cast<int>(5.0 * sampleRate);

    std::vector<float> tone(static_cast<std::size_t>(toneSamples));
    for (int i = 0; i < toneSamples; ++i)
        tone[static_cast<std::size_t>(i)] = static_cast<float>(std::sin(dc::kTwoPi * 440.0 * i / sampleRate));

    files.tone = files.folder.getChildFile("tone.wav");
    files.impulse = files.folder.getChildFile("impulse.wav");
    const bool wroteTone = writeWav(files.tone, tone, sampleRate);
    const bool wroteImpulse = writeWav(files.impulse, { 0.0f, 1.0f }, sampleRate);

    const auto write = [&](const juce::File& file, const std::string& text) {
        file.replaceWithText(juce::String(text.c_str()));
        return file;
    };

    files.toneSfz = write(files.folder.getChildFile("tone.sfz"), regionsText("tone.wav", "", 20, 100));
    files.impulseSfz = write(files.folder.getChildFile("impulse.sfz"), regionsText("impulse.wav", "", 60, 60));
    files.chokeSfz = write(files.folder.getChildFile("choke.sfz"),
                           "<region> sample=tone.wav lokey=60 hikey=60 pitch_keycenter=60 group=1 off_by=2\n"
                           "<region> sample=tone.wav lokey=62 hikey=62 pitch_keycenter=62 group=2 volume=-48.2\n");
    files.stealSfz = write(files.folder.getChildFile("steal.sfz"), regionsText("tone.wav", "volume=-48.2", 20, 84));

    const int levelVolumes[3] = { 0, -6, -40 };
    for (int i = 0; i < 3; ++i) {
        files.levelSfz[i] = write(files.folder.getChildFile("level" + std::to_string(levelVolumes[i]) + ".sfz"),
                                  regionsText("tone.wav", "volume=" + std::to_string(levelVolumes[i]), 60, 63));
    }

    files.valid = wroteTone && wroteImpulse;
    return files;
}

void deleteSampleFiles(const SampleFiles& files)
{
    files.folder.deleteRecursively();
}

/** Built-in instrument with every synth control that could colour a sample held neutral. */
void instrumentNeutral(te::Plugin& p)
{
    setValue(p, "cutoffHz", 18000.0);
    setValue(p, "resonance", 0.0);
    setValue(p, "filterType", 0.0);
    setValue(p, "filterEnv", 0.0);
    setValue(p, "brightness", 0.0);
    setValue(p, "drive", 0.0);
    setValue(p, "width", 100.0);
    setValue(p, "lfoDepth", 0.0);
    setValue(p, "lfoTarget", 0.0);
    setValue(p, "layerBMix", 0.0);
    setValue(p, "spaceMix", 0.0);
    setValue(p, "morphX", 0.0);
    setValue(p, "morphY", 0.0);
}

Run instrumentRun(const juce::File& sfz, double sampleRate, std::vector<int> notes, int velocity)
{
    Run run;
    run.xml = kantus::StarterInstrumentPlugin::xmlTypeName;
    run.sampleRate = sampleRate;
    run.configure = instrumentNeutral;
    run.afterInit = [sfz](te::Plugin& p) {
        if (auto* instrument = dynamic_cast<kantus::StarterInstrumentPlugin*>(&p))
            (void) instrument->loadSfzFile(sfz);
    };
    run.automate = [notes, velocity](te::Plugin&, std::int64_t position, te::MidiMessageArray& midi) {
        if (position == 0)
            for (const int note : notes)
                midi.addMidiMessage(noteOn(note, velocity), 0.0, {});
    };
    return run;
}

//==============================================================================
// T1 Unity at neutral.

void testUnity(te::Edit& edit, const CheckFn& check, const SampleFiles& files)
{
    const auto effects = effectCatalogue();
    const char* driveModes[] = { "tube", "tape", "console", "bitcrush" };
    constexpr double sixDb = 0.5011872336272722; // -6 dBFS
    constexpr double fortyDb = 0.01;             // -40 dBFS
    constexpr double plus24Db = 15.848931924611133;

    for (const double sr : kRates) {
        const std::string tag = rateTag(sr);

        // Studio Drive: neutral is drive 0, an exact bypass, with the filters open.
        for (int mode = 0; mode < 4; ++mode) {
            const std::string base = std::string("T1 Studio Drive ") + driveModes[mode];
            const auto neutral = [mode](te::Plugin& p) { driveConfig(p, mode, 0.0, 100.0); };
            const auto driveTenth = [mode](te::Plugin& p) { driveConfig(p, mode, 0.1, 100.0); };

            reportLevel(check, base + " neutral -6 dBFS" + tag,
                        steadyLevel(edit, effects[0], neutral, sr, sixDb), 0.05);
            reportLevel(check, base + " neutral +24 dBFS" + tag,
                        steadyLevel(edit, effects[0], neutral, sr, plus24Db), 0.05);

            // Drive 0.001 is the value 0.1 on the 0 to 100 knob. Spec 2 says it sits within +/-0.05 dB of
            // bypass; the -6 dBFS line is the spec's own check and cannot pass under the spec's drive law
            // (see the report). The -40 dBFS line tests the continuity the spec describes.
            reportLevel(check, base + " drive=0.001 -6 dBFS (spec 2 literal)" + tag,
                        steadyLevel(edit, effects[0], driveTenth, sr, sixDb), 0.05);
            reportLevel(check, base + " drive=0.001 -40 dBFS (continuity)" + tag,
                        steadyLevel(edit, effects[0], driveTenth, sr, fortyDb), 0.05);
        }

        // Studio Filter: neutral is mix 0; open low-pass and high-pass at mix 100 also pass.
        reportLevel(check, "T1 Studio Filter mix=0 bypass" + tag,
                    steadyLevel(edit, effects[1], [](te::Plugin& p) { filterConfig(p, 0, 500.0, 50.0, 0.0, 0.0); }, sr, sixDb), 0.05);
        reportLevel(check, "T1 Studio Filter low-pass open 20 kHz" + tag,
                    steadyLevel(edit, effects[1], [](te::Plugin& p) { filterConfig(p, 0, 20000.0, 0.0, 0.0, 100.0); }, sr, sixDb), 0.05);
        reportLevel(check, "T1 Studio Filter high-pass 20 Hz" + tag,
                    steadyLevel(edit, effects[1], [](te::Plugin& p) { filterConfig(p, 1, 20.0, 0.0, 0.0, 100.0); }, sr, sixDb), 0.05);
        reportLevel(check, "T1 Studio Filter drive=0.001 -6 dBFS (spec 2 literal)" + tag,
                    steadyLevel(edit, effects[1], [](te::Plugin& p) { filterConfig(p, 0, 20000.0, 0.0, 0.1, 100.0); }, sr, sixDb), 0.05);
        reportLevel(check, "T1 Studio Filter drive=0.001 -40 dBFS (continuity)" + tag,
                    steadyLevel(edit, effects[1], [](te::Plugin& p) { filterConfig(p, 0, 20000.0, 0.0, 0.1, 100.0); }, sr, fortyDb), 0.05);

        // Channel EQ: flat defaults, with the two filters off.
        reportLevel(check, "T1 Channel EQ flat default -6 dBFS" + tag,
                    steadyLevel(edit, effects[2], [](te::Plugin&) {}, sr, sixDb), 0.05);
        reportLevel(check, "T1 Channel EQ flat default +24 dBFS" + tag,
                    steadyLevel(edit, effects[2], [](te::Plugin&) {}, sr, plus24Db), 0.05);

        // Channel Dynamics: all sections off, or the threshold above the signal.
        reportLevel(check, "T1 Channel Dynamics neutral -6 dBFS" + tag,
                    steadyLevel(edit, effects[3], dynamicsNeutral, sr, sixDb), 0.05);
        reportLevel(check, "T1 Channel Dynamics neutral +24 dBFS" + tag,
                    steadyLevel(edit, effects[3], dynamicsNeutral, sr, plus24Db), 0.05);
        reportLevel(check, "T1 Channel Dynamics threshold 0 dB above -6 dBFS" + tag,
                    steadyLevel(edit, effects[3], [](te::Plugin& p) {
                        if (auto* d = dynamic_cast<kantus::ChannelDynamicsPlugin*>(&p)) {
                            d->setGateEnabled(false);
                            d->setCompEnabled(true);
                            d->setThresholdDb(0.0f);
                            d->setRatio(4.0f);
                            d->setLimiterEnabled(false);
                        } }, sr, sixDb), 0.05);

        // Master Limiter: -6 dBFS is under its -1 dB ceiling, so it must not touch it.
        reportLevel(check, "T1 Master Limiter ceiling -1 at -6 dBFS" + tag,
                    steadyLevel(edit, effects[4], effects[4].neutral, sr, sixDb), 0.05);

        // Studio Reverb: wet off, every mode.
        for (int mode = 0; mode < 6; ++mode) {
            reportLevel(check, "T1 Studio Reverb mode=" + std::to_string(mode) + " wet=0 -6 dBFS" + tag,
                        steadyLevel(edit, effects[5], [mode](te::Plugin& p) { reverbConfig(p, mode, 0.0); }, sr, sixDb), 0.05);
        }

        reportLevel(check, "T1 Tape Delay mix=0 -6 dBFS" + tag,
                    steadyLevel(edit, effects[6], effects[6].neutral, sr, sixDb), 0.05);
        reportLevel(check, "T1 Tape Delay mix=0 +24 dBFS" + tag,
                    steadyLevel(edit, effects[6], effects[6].neutral, sr, plus24Db), 0.05);

        for (int mode = 0; mode < 4; ++mode) {
            reportLevel(check, "T1 Studio Modulation mode=" + std::to_string(mode) + " mix=0 -6 dBFS" + tag,
                        steadyLevel(edit, effects[7], [mode](te::Plugin& p) { modulationConfig(p, mode, 0.0); }, sr, sixDb), 0.05);
        }

        reportLevel(check, "T1 Trim 0 dB -6 dBFS" + tag,
                    steadyLevel(edit, effects[8], effects[8].neutral, sr, sixDb), 0.05);
        reportLevel(check, "T1 Trim 0 dB +24 dBFS" + tag,
                    steadyLevel(edit, effects[8], effects[8].neutral, sr, plus24Db), 0.05);

        // Starter Instrument, SFZ path. Full scale at velocity 127 must play at 0 dBFS.
        if (files.valid) {
            const Run full = instrumentRun(files.toneSfz, sr, { 60 }, 127);
            reportLevel(check, "T1 Starter Instrument SFZ full scale vel 127" + tag,
                        peakLevelOf(render(edit, full, dc::Signal(2, static_cast<int>(1.5 * sr))), sr, 1.0), 0.05);

            const Run minusSix = instrumentRun(files.levelSfz[1], sr, { 60 }, 127);
            reportLevel(check, "T1 Starter Instrument SFZ -6 dB sample" + tag,
                        peakLevelOf(render(edit, minusSix, dc::Signal(2, static_cast<int>(1.5 * sr))), sr, sixDb), 0.05);

            // Four voices at full scale, coherent (same 440 Hz, same start): the sum is +12 dBFS and must
            // reach 4.0 without a flattened top.
            const Run four = instrumentRun(files.levelSfz[0], sr, { 60, 61, 62, 63 }, 127);
            const auto fourOut = render(edit, four, dc::Signal(2, static_cast<int>(1.5 * sr)));
            reportLevel(check, "T1 Starter Instrument four voices +12 dBFS sum" + tag,
                        peakLevelOf(fourOut, sr, 4.0), 0.05);

            const Run tenth = instrumentRun(files.levelSfz[2], sr, { 60 }, 127);
            Run driven = tenth;
            driven.configure = [](te::Plugin& p) { instrumentNeutral(p); setValue(p, "drive", 0.1); };
            reportLevel(check, "T1 Starter Instrument drive=0.001 -40 dBFS (continuity)" + tag,
                        peakLevelOf(render(edit, driven, dc::Signal(2, static_cast<int>(1.5 * sr))), sr, fortyDb), 0.05);
            Run drivenSix = instrumentRun(files.levelSfz[1], sr, { 60 }, 127);
            drivenSix.configure = [](te::Plugin& p) { instrumentNeutral(p); setValue(p, "drive", 0.1); };
            reportLevel(check, "T1 Starter Instrument drive=0.001 -6 dBFS (spec 2 literal)" + tag,
                        peakLevelOf(render(edit, drivenSix, dc::Signal(2, static_cast<int>(1.5 * sr))), sr, sixDb), 0.05);
        } else {
            report(check, "T1 Starter Instrument SFZ files" + tag, false, "could not write the test WAV");
        }

        // Quick Sampler: the sample at root plays back unchanged at neutral gain.
        for (const double amplitude : { sixDb, plus24Db }) {
            const auto sample = dc::makeSine(static_cast<int>(1.5 * sr), 1000.0, amplitude, sr);
            Run run;
            run.xml = kantus::QuickSamplerPlugin::xmlTypeName;
            run.sampleRate = sr;
            run.configure = [sample, sr](te::Plugin& p) {
                if (auto* sampler = dynamic_cast<kantus::QuickSamplerPlugin*>(&p))
                    sampler->setSampleForTest(sample, sr, 60);
                setValue(p, "rootNote", 60.0);
                setValue(p, "tune", 0.0);
                setValue(p, "gain", 0.0);
                setValue(p, "loopMode", 0.0);
            };
            run.automate = [](te::Plugin&, std::int64_t position, te::MidiMessageArray& midi) {
                if (position == 0)
                    midi.addMidiMessage(noteOn(60, 127), 0.0, {});
            };
            const auto out = render(edit, run, dc::Signal(2, static_cast<int>(1.5 * sr)));
            reportLevel(check, std::string("T1 Quick Sampler root note ") + (amplitude > 1.0 ? "+24 dBFS" : "-6 dBFS") + rateTag(sr),
                        peakLevelOf(out, sr, amplitude), 0.05);
        }
    }
}

//==============================================================================
// T2 Block-size invariance.

/** A pseudo-random prime block pattern (1, 3, 7, 13, 37, 113, 257), fixed seed. */
std::vector<int> primeBlockPattern(std::uint64_t seed, int length)
{
    constexpr int primes[] = { 1, 3, 7, 13, 37, 113, 257 };
    dc::Noise noise(seed);
    std::vector<int> pattern;

    for (int i = 0; i < length; ++i) {
        const int index = std::clamp(static_cast<int>((noise.next() * 0.5f + 0.5f) * 7.0f), 0, 6);
        pattern.push_back(primes[index]);
    }

    return pattern;
}

struct InvarianceCase {
    std::string name;
    Run run;           ///< everything but the block pattern; automation changes parameters at sample 48000
    double limitDb;    ///< -120 dBFS for most processors, -100 for the reverb
    bool needsInput;   ///< effects read the input signal; instruments play MIDI
};

void reportInvariance(te::Edit& edit, const CheckFn& check, const InvarianceCase& test, const dc::Signal& input)
{
    constexpr int automationAt = 48000;

    // Block starts must include the automation point and any note events the test already set.
    std::vector<std::int64_t> boundaries = test.run.options.boundaries;
    boundaries.push_back(automationAt);
    std::sort(boundaries.begin(), boundaries.end());
    boundaries.erase(std::unique(boundaries.begin(), boundaries.end()), boundaries.end());

    Run reference = test.run;
    reference.capacity = 4096;
    reference.prepared = 4096;
    reference.options.pattern = { 4096 };
    reference.options.boundaries = boundaries;

    Run randomised = test.run;
    randomised.capacity = 4096;
    randomised.prepared = 4096;
    randomised.options.pattern = primeBlockPattern(0x5EEDBEEFull, 4096);
    randomised.options.boundaries = boundaries;

    const dc::Signal a = render(edit, reference, input);
    const dc::Signal b = render(edit, randomised, input);

    if (a.getNumSamples() != input.getNumSamples() || b.getNumSamples() != input.getNumSamples()) {
        report(check, "T2 " + test.name, false, "plugin could not be created");
        return;
    }

    const double diffDb = dc::dbOf(dc::maxDifference(a, b));
    const double wetDb = dc::dbOf(dc::rmsOver(a, 24000, 96000));
    const bool audible = wetDb > -60.0;
    const bool ok = diffDb <= test.limitDb && audible && dc::allFinite(a);
    report(check, "T2 " + test.name + rateTag(kRenderRate),
           ok, "max diff=" + num(diffDb, 1) + " dBFS at sample " + std::to_string(dc::maxDifferenceAt(a, b))
                   + " (limit " + num(test.limitDb, 0) + "), wet RMS=" + num(wetDb, 1) + " dBFS (guard > -60)");
}

void testBlockInvariance(te::Edit& edit, const CheckFn& check)
{
    constexpr int numSamples = 2 * 48000;
    constexpr int automationAt = 48000;
    const dc::Signal input = dc::makeBroadband(numSamples, kRenderRate, 0xC0FFEEull);
    const auto effects = effectCatalogue();

    // Each effect: active settings, then a parameter change at one second.
    std::vector<InvarianceCase> cases;

    const auto effectRun = [&](const Effect& effect, Automate automate) {
        Run run;
        run.xml = effect.xml;
        run.sampleRate = kRenderRate;
        run.configure = effect.active;
        run.automate = [automate, automationAt](te::Plugin& p, std::int64_t position, te::MidiMessageArray& midi) {
            if (automate && position == automationAt)
                automate(p, position, midi);
        };
        return run;
    };

    for (int mode = 0; mode < 4; ++mode) {
        const char* names[] = { "tube", "tape", "console", "bitcrush" };
        InvarianceCase test;
        test.name = std::string("Studio Drive ") + names[mode];
        test.run = effectRun(effects[0], [mode](te::Plugin& p, std::int64_t, te::MidiMessageArray&) {
            driveConfig(p, mode, 80.0, 100.0);
        });
        test.run.configure = [mode](te::Plugin& p) { driveConfig(p, mode, 50.0, 100.0); };
        test.limitDb = -120.0;
        test.needsInput = true;
        cases.push_back(test);
    }

    cases.push_back({ "Studio Filter low-pass",
                      effectRun(effects[1], [](te::Plugin& p, std::int64_t, te::MidiMessageArray&) {
                          setValue(p, "cutoffHz", 800.0);
                          setValue(p, "mix", 50.0);
                      }),
                      -120.0, true });

    cases.push_back({ "Channel EQ band gain",
                      effectRun(effects[2], [](te::Plugin& p, std::int64_t, te::MidiMessageArray&) {
                          if (auto* eq = dynamic_cast<kantus::ChannelEqPlugin*>(&p)) {
                              auto band = eq->getBand(3);
                              band.gainDb = 9.0f;
                              eq->setBand(3, band);
                          } }),
                      -120.0, true });

    cases.push_back({ "Channel Dynamics compressor",
                      effectRun(effects[3], [](te::Plugin& p, std::int64_t, te::MidiMessageArray&) {
                          if (auto* d = dynamic_cast<kantus::ChannelDynamicsPlugin*>(&p))
                              d->setThresholdDb(-30.0f);
                      }),
                      -120.0, true });

    cases.push_back({ "Master Limiter ceiling",
                      effectRun(effects[4], [](te::Plugin& p, std::int64_t, te::MidiMessageArray&) {
                          if (auto* l = dynamic_cast<kantus::MasterLimiterPlugin*>(&p))
                              l->setCeilingDb(-6.0f);
                      }),
                      -120.0, true });

    for (int mode = 0; mode < 6; ++mode) {
        const char* names[] = { "Studio Room", "Vocal Plate", "Lush Concert Hall", "Wood Chamber", "Shimmer", "IR Studio" };
        cases.push_back({ std::string("Studio Reverb ") + names[mode],
                          effectRun(effects[5], [](te::Plugin& p, std::int64_t, te::MidiMessageArray&) {
                              setValue(p, "wetPct", 30.0);
                          }),
                          -100.0, true });
        cases.back().run.configure = [mode](te::Plugin& p) { reverbConfig(p, mode, 50.0); };
    }

    cases.push_back({ "Tape Delay",
                      effectRun(effects[6], [](te::Plugin& p, std::int64_t, te::MidiMessageArray&) {
                          setValue(p, "mix", 30.0);
                      }),
                      -120.0, true });

    for (int mode = 0; mode < 4; ++mode) {
        cases.push_back({ "Studio Modulation mode " + std::to_string(mode),
                          effectRun(effects[7], [](te::Plugin& p, std::int64_t, te::MidiMessageArray&) {
                              setValue(p, "mix", 30.0);
                          }),
                          -120.0, true });
        cases.back().run.configure = [mode](te::Plugin& p) { modulationConfig(p, mode, 50.0); };
    }

    cases.push_back({ "Trim",
                      effectRun(effects[8], [](te::Plugin& p, std::int64_t, te::MidiMessageArray&) {
                          setValue(p, "trimDb", -6.0);
                      }),
                      -120.0, true });

    for (const auto& test : cases)
        reportInvariance(edit, check, test, input);

    // Starter Instrument, SFZ path: a held note with a cutoff change at one second, and a note off at 1.5 s.
    {
        const auto files = writeSampleFiles(kRenderRate);
        if (files.valid) {
            Run run = instrumentRun(files.toneSfz, kRenderRate, {}, 100);
            run.automate = [](te::Plugin& p, std::int64_t position, te::MidiMessageArray& midi) {
                if (position == 0)
                    midi.addMidiMessage(noteOn(60, 100), 0.0, {});
                if (position == 48000)
                    setValue(p, "cutoffHz", 2000.0);
                if (position == 72000)
                    midi.addMidiMessage(noteOff(60), 0.0, {});
            };
            InvarianceCase test { "Starter Instrument SFZ", run, -120.0, false };
            test.run.options.boundaries = { 48000, 72000 };
            const dc::Signal silent(2, numSamples);
            reportInvariance(edit, check, test, silent);
        }
        deleteSampleFiles(files);
    }

    // Starter Instrument, each built-in preset. Note 60 with a cutoff change at one second; the drum kit plays
    // its snare (38), since note 60 is not on the kit and rendered silence (2026-12-08).
    for (int preset = 0; preset < kantus::StarterInstrumentPlugin::kNumBuiltInPresets; ++preset) {
        const bool drums = kantus::StarterInstrumentPlugin::getPresetNames()[preset].containsIgnoreCase("Drum");
        const int note = drums ? 38 : 60;
        Run run;
        run.xml = kantus::StarterInstrumentPlugin::xmlTypeName;
        run.sampleRate = kRenderRate;
        run.configure = [preset](te::Plugin& p) {
            if (auto* instrument = dynamic_cast<kantus::StarterInstrumentPlugin*>(&p))
                instrument->setPreset(preset);
        };
        run.automate = [note, drums](te::Plugin& p, std::int64_t position, te::MidiMessageArray& midi) {
            // A drum hit decays, so the kit hits every half second to keep the wet guard above -60 dBFS.
            if (position == 0 || (drums && position % 24000 == 0))
                midi.addMidiMessage(noteOn(note, 100), 0.0, {});
            if (position == 48000)
                setValue(p, "cutoffHz", 3000.0);
            if (position == 72000)
                midi.addMidiMessage(noteOff(note), 0.0, {});
        };
        InvarianceCase test { "Preset " + std::to_string(preset) + " " + kantus::StarterInstrumentPlugin::getPresetNames()[preset].toStdString(), run, -120.0, false };
        test.run.options.boundaries = drums ? std::vector<std::int64_t> { 24000, 48000, 72000 }
                                            : std::vector<std::int64_t> { 48000, 72000 };
        const dc::Signal silent(2, numSamples);
        reportInvariance(edit, check, test, silent);
    }

    // Quick Sampler: a two second sample played at root, gain changes at one second.
    {
        const auto sample = dc::makeBroadband(numSamples, kRenderRate, 0xFEEDull);
        Run run;
        run.xml = kantus::QuickSamplerPlugin::xmlTypeName;
        run.sampleRate = kRenderRate;
        run.configure = [sample](te::Plugin& p) {
            if (auto* sampler = dynamic_cast<kantus::QuickSamplerPlugin*>(&p))
                sampler->setSampleForTest(sample, kRenderRate, 60);
            setValue(p, "rootNote", 60.0);
            setValue(p, "gain", 0.0);
            setValue(p, "loopMode", 0.0);
        };
        run.automate = [](te::Plugin& p, std::int64_t position, te::MidiMessageArray& midi) {
            if (position == 0)
                midi.addMidiMessage(noteOn(60, 127), 0.0, {});
            if (position == 48000)
                setValue(p, "gain", -6.0);
        };
        InvarianceCase test { "Quick Sampler", run, -120.0, false };
        test.run.options.boundaries = { 48000 };
        const dc::Signal silent(2, numSamples);
        reportInvariance(edit, check, test, silent);
    }
}

//==============================================================================
// T3 Silence, impulse, CPU, allocation, live sample-rate change, zero and double blocks.

struct RobustnessSubject {
    std::string name;
    Run neutral;     ///< neutral run template (no input, no automation)
    Run active;      ///< active run template
    double tailSeconds;
    bool isInstrument;
};

void testRobustness(te::Edit& edit, const CheckFn& check, const SampleFiles& files)
{
    const auto effects = effectCatalogue();
    std::vector<RobustnessSubject> subjects;

    for (const auto& effect : effects) {
        RobustnessSubject subject;
        subject.name = effect.name;
        subject.neutral.xml = effect.xml;
        subject.neutral.configure = effect.neutral;
        subject.active.xml = effect.xml;
        subject.active.configure = effect.active;
        subject.tailSeconds = effect.tailSeconds;
        subject.isInstrument = false;
        subjects.push_back(subject);
    }

    // Quick Sampler and the instrument carry their sample from the test: they are added separately below.

    for (const double sr : kRates) {
        const std::string tag = rateTag(sr);
        const int silenceSamples = static_cast<int>(10.0 * sr);

        for (const auto& subject : subjects) {
            const int tailSamples = static_cast<int>(subject.tailSeconds * sr);
            const int totalSamples = silenceSamples + std::max(tailSamples, static_cast<int>(0.5 * sr));

            // Silence and impulse: 10 s of silence, one full-scale impulse, then the tail.
            dc::Signal impulseInput(2, totalSamples);
            impulseInput.setSample(0, silenceSamples, 1.0f);
            impulseInput.setSample(1, silenceSamples, 1.0f);

            Run impulseRun = subject.active;
            impulseRun.sampleRate = sr;
            impulseRun.prepared = kPrepared;
            impulseRun.capacity = kPrepared;
            std::uint64_t allocations = 0;
            impulseRun.options.allocations = &allocations;

            const auto out = render(edit, impulseRun, impulseInput);
            if (out.getNumSamples() != totalSamples) {
                report(check, "T3 " + subject.name + " silence and impulse" + tag, false, "plugin could not be created");
                continue;
            }

            const bool finite = dc::allFinite(out);
            report(check, "T3 " + subject.name + " no NaN or Inf after the impulse" + tag, finite,
                   std::string(finite ? "all samples finite" : "NaN or Inf found"));

            report(check, "T3 " + subject.name + " no allocation while processing" + tag, allocations == 0,
                   "heap allocations=" + std::to_string(static_cast<unsigned long long>(allocations)) + " (limit 0)");

            if (subject.tailSeconds > 0.0) {
                const auto tail = dc::tailCheck(out, silenceSamples, static_cast<int>(0.001 * sr));
                const bool tailOk = tail.crossesMinus100 && ! tail.snapsAboveMinus140;
                report(check, "T3 " + subject.name + " impulse tail decays through -100 to -140" + tag, tailOk,
                       std::string("passes -100 dBFS=") + (tail.crossesMinus100 ? "yes" : "no")
                           + ", snaps to zero above -140=" + (tail.snapsAboveMinus140 ? "yes" : "no")
                           + ", lowest level=" + num(tail.lowestNonzeroDb, 1) + " dBFS");
            }

            // CPU: silence against steady -12 dBFS noise, warmed up and timed alternately.
            const dc::Signal silent(2, silenceSamples);
            const dc::Signal noise = dc::makeNoise(silenceSamples, dc::linearOf(-12.0), 0x12345ull);
            Run cpuRun = subject.active;
            cpuRun.sampleRate = sr;
            cpuRun.prepared = kPrepared;
            cpuRun.capacity = kPrepared;
            cpuRun.options.pattern = { kPrepared };

            const auto times = fastestRenderMsPair(edit, cpuRun, silent, cpuRun, noise);
            const double silentMs = times.silentMs;
            const double steadyMs = times.steadyMs;
            // A floor of 2 ms stops sub-millisecond timer noise from failing a very cheap processor.
            const double limitMs = std::max(1.2 * steadyMs, 2.0);
            report(check, "T3 " + subject.name + " silence CPU under 1.2x steady" + tag, silentMs <= limitMs,
                   "silence=" + num(silentMs, 2) + " ms, steady=" + num(steadyMs, 2) + " ms, limit=" + num(limitMs, 2) + " ms");

            // Zero-sample blocks change no state; a block twice the prepared size must not crash.
            const dc::Signal shortNoise = dc::makeNoise(static_cast<int>(2.0 * sr), dc::linearOf(-12.0), 0xABCDEull);
            Run plain = subject.active;
            plain.sampleRate = sr;
            plain.options.pattern = { kPrepared };
            Run withZero = plain;
            withZero.options.zeroBlockAfterEach = true;
            const auto a = render(edit, plain, shortNoise);
            const auto b = render(edit, withZero, shortNoise);
            const double zeroDiffDb = dc::dbOf(dc::maxDifference(a, b));
            report(check, "T3 " + subject.name + " zero-sample block changes no state" + tag, zeroDiffDb <= -120.0,
                   "max diff=" + num(zeroDiffDb, 1) + " dBFS (limit -120)");

            Run doubled = subject.active;
            doubled.sampleRate = sr;
            doubled.prepared = kPrepared;
            doubled.capacity = 2 * kPrepared;
            doubled.options.pattern = { 2 * kPrepared };
            const auto big = render(edit, doubled, shortNoise);
            report(check, "T3 " + subject.name + " block twice the prepared size" + tag,
                   big.getNumSamples() == shortNoise.getNumSamples() && dc::allFinite(big),
                   std::string(dc::allFinite(big) ? "rendered, all samples finite" : "NaN or Inf or no render"));
        }

        // Live sample-rate change through the same plugin: 48 -> 96 -> 44.1 kHz, then unity at 44.1 kHz.
        for (const auto& subject : subjects) {
            auto plugin = createPlugin(edit, subject.neutral.xml);
            if (plugin == nullptr) {
                report(check, "T3 " + subject.name + " live sample-rate change" + tag, false, "plugin could not be created");
                continue;
            }

            subject.neutral.configure(*plugin);
            bool finite = true;
            for (const double rate : { 48000.0, 96000.0, 44100.0 }) {
                initPlugin(*plugin, rate, kPrepared);
                const dc::Signal input = dc::makeNoise(static_cast<int>(0.3 * rate), dc::linearOf(-12.0), 0x77ull);
                dc::Signal output(2, input.getNumSamples());
                dc::RenderOptions options;
                options.pattern = { kPrepared };
                dc::renderPlugin(*plugin, input, output, rate, kPrepared, options);
                finite = finite && dc::allFinite(output);
                plugin->baseClassDeinitialise();
            }

            initPlugin(*plugin, 44100.0, kPrepared);
            const int unitySamples = static_cast<int>(1.5 * 44100.0);
            const dc::Signal sine = dc::makeSine(unitySamples, 1000.0, dc::linearOf(-6.0), 44100.0);
            dc::Signal output(2, unitySamples);
            dc::RenderOptions options;
            options.pattern = { kPrepared };
            dc::renderPlugin(*plugin, sine, output, 44100.0, kPrepared, options);
            const double gain = dc::gainDbOver(output, sine, 22050, 44100);
            plugin->baseClassDeinitialise();
            plugin->deleteFromParent();

            report(check, "T3 " + subject.name + " live switch 48-96-44.1 kHz then unity" + rateTag(44100.0),
                   finite && std::abs(gain) <= 0.05,
                   std::string(finite ? "finite" : "NaN or Inf") + ", gain=" + num(gain) + " dB (limit +/-0.05)");
        }
    }

    // Starter Instrument, SFZ path: silence, then a full-scale impulse sample at 10 s.
    for (const double sr : kRates) {
        const std::string tag = rateTag(sr);
        const auto perRate = writeSampleFiles(sr);
        if (! perRate.valid) {
            report(check, "T3 Starter Instrument sample files" + tag, false, "could not write the test WAV");
            deleteSampleFiles(perRate);
            continue;
        }

        const int silenceSamples = static_cast<int>(10.0 * sr);
        const int totalSamples = silenceSamples + static_cast<int>(0.5 * sr);
        const dc::Signal silent(2, totalSamples);

        Run impulse = instrumentRun(perRate.impulseSfz, sr, {}, 127);
        impulse.automate = [silenceSamples](te::Plugin&, std::int64_t position, te::MidiMessageArray& midi) {
            if (position == silenceSamples)
                midi.addMidiMessage(noteOn(60, 127), 0.0, {});
        };
        impulse.options.allocations = nullptr;
        std::uint64_t allocations = 0;
        impulse.options.allocations = &allocations;
        impulse.options.boundaries = { silenceSamples };
        const auto out = render(edit, impulse, silent);
        report(check, "T3 Starter Instrument silence then impulse, no NaN or Inf" + tag,
               out.getNumSamples() == totalSamples && dc::allFinite(out),
               "peak after impulse=" + num(dc::dbOf(dc::peakOver(out, silenceSamples, totalSamples)), 1) + " dBFS");
        report(check, "T3 Starter Instrument no allocation while processing" + tag, allocations == 0,
               "heap allocations=" + std::to_string(static_cast<unsigned long long>(allocations)) + " (limit 0)");

        // CPU: silence (no voice) against a held 440 Hz note.
        Run steady = instrumentRun(perRate.toneSfz, sr, { 60 }, 127);
        steady.options.pattern = { kPrepared };
        const dc::Signal silentTen(2, silenceSamples);
        Run silenceOnly = instrumentRun(perRate.toneSfz, sr, {}, 127);
        silenceOnly.options.pattern = { kPrepared };
        const auto times = fastestRenderMsPair(edit, silenceOnly, silentTen, steady, silentTen);
        const double silentMs = times.silentMs;
        const double steadyMs = times.steadyMs;
        const double limitMs = std::max(1.2 * steadyMs, 2.0);
        report(check, "T3 Starter Instrument silence CPU under 1.2x steady" + tag, silentMs <= limitMs,
               "silence=" + num(silentMs, 2) + " ms, steady=" + num(steadyMs, 2) + " ms, limit=" + num(limitMs, 2) + " ms");

        deleteSampleFiles(perRate);
    }

    // Starter Instrument presets: silence for 10 s, then one note.
    for (const double sr : kRates) {
        const std::string tag = rateTag(sr);
        const int silenceSamples = static_cast<int>(10.0 * sr);
        const int totalSamples = silenceSamples + static_cast<int>(2.0 * sr);
        const dc::Signal silent(2, totalSamples);

        for (int preset = 0; preset < kantus::StarterInstrumentPlugin::kNumBuiltInPresets; ++preset) {
            Run run;
            run.xml = kantus::StarterInstrumentPlugin::xmlTypeName;
            run.sampleRate = sr;
            run.configure = [preset](te::Plugin& p) {
                if (auto* instrument = dynamic_cast<kantus::StarterInstrumentPlugin*>(&p))
                    instrument->setPreset(preset);
            };
            const int noteOffAt = silenceSamples + static_cast<int>(1.0 * sr);
            run.automate = [silenceSamples, noteOffAt](te::Plugin&, std::int64_t position, te::MidiMessageArray& midi) {
                if (position == silenceSamples)
                    midi.addMidiMessage(noteOn(60, 127), 0.0, {});
                if (position == noteOffAt)
                    midi.addMidiMessage(noteOff(60), 0.0, {});
            };
            std::uint64_t allocations = 0;
            run.options.allocations = &allocations;
            run.options.boundaries = { silenceSamples, noteOffAt };
            const auto out = render(edit, run, silent);
            const std::string name = "T3 Preset " + std::to_string(preset) + " "
                                     + kantus::StarterInstrumentPlugin::getPresetNames()[preset].toStdString();
            report(check, name + " no NaN or Inf" + tag,
                   out.getNumSamples() == totalSamples && dc::allFinite(out),
                   "peak after note=" + num(dc::dbOf(dc::peakOver(out, silenceSamples, totalSamples)), 1) + " dBFS");
            report(check, name + " no allocation while processing" + tag, allocations == 0,
                   "heap allocations=" + std::to_string(static_cast<unsigned long long>(allocations)) + " (limit 0)");
        }
    }
}

//==============================================================================
// T4 Level sweep: channel dynamics and master limiter against their static curves.

struct SweepLevels {
    std::vector<double> levelsDb;
    dc::Signal input;
    int sectionSamples = 0;
};

SweepLevels makeLevelSweep(double sr)
{
    SweepLevels sweep;
    constexpr double sectionSeconds = 0.3;
    sweep.sectionSamples = static_cast<int>(sectionSeconds * sr);

    for (double level = -60.0; level <= 18.0 + 1.0e-9; level += 3.0)
        sweep.levelsDb.push_back(level);

    sweep.input = dc::Signal(2, sweep.sectionSamples * static_cast<int>(sweep.levelsDb.size()));

    for (std::size_t section = 0; section < sweep.levelsDb.size(); ++section) {
        const double amplitude = dc::linearOf(sweep.levelsDb[section]);

        for (int i = 0; i < sweep.sectionSamples; ++i) {
            const int n = static_cast<int>(section) * sweep.sectionSamples + i;
            const auto value = static_cast<float>(amplitude * std::sin(dc::kTwoPi * 1000.0 * n / sr));
            sweep.input.setSample(0, n, value);
            sweep.input.setSample(1, n, value);
        }
    }

    return sweep;
}

/** Compares the settled peak of each 0.3 s section against the expected output in dB. */
void checkCurve(const CheckFn& check, const std::string& name, const dc::Signal& out, const SweepLevels& sweep,
                double sr, const std::function<bool(double, double&)>& expected)
{
    double worst = 0.0;
    bool allOk = true;
    int checked = 0;

    for (std::size_t section = 0; section < sweep.levelsDb.size(); ++section) {
        const double inDb = sweep.levelsDb[section];
        double want = 0.0;

        if (! expected(inDb, want))
            continue;

        const int from = static_cast<int>(section) * sweep.sectionSamples + static_cast<int>(0.2 * sr);
        const int to = static_cast<int>(section + 1) * sweep.sectionSamples;
        const double got = dc::dbOf(dc::peakOver(out, from, to));
        const double error = got - want;
        ++checked;
        worst = std::max(worst, std::abs(error));
        allOk = allOk && std::abs(error) <= 0.2;

        std::cout << name << "  in=" << num(inDb, 0) << " dBFS out=" << num(got, 2) << " dBFS expected=" << num(want, 2)
                  << " dBFS error=" << num(error, 3) << '\n';
    }

    report(check, name + rateTag(sr), allOk && checked > 0,
           "points=" + std::to_string(checked) + ", worst error=" + num(worst, 3) + " dB (limit 0.2)");
}

void testLevels(te::Edit& edit, const CheckFn& check)
{
    constexpr double sr = kRenderRate;
    const auto sweep = makeLevelSweep(sr);
    const double threshold = -30.0;
    const double ratio = 4.0;

    // Channel Dynamics compressor: hard-knee curve, measured outside the 6 dB knee the processor uses.
    // Points within 3 dB of the threshold are skipped, because the spec names no knee width.
    {
        Run run;
        run.xml = kantus::ChannelDynamicsPlugin::xmlTypeName;
        run.sampleRate = sr;
        run.configure = [threshold, ratio](te::Plugin& p) {
            if (auto* d = dynamic_cast<kantus::ChannelDynamicsPlugin*>(&p)) {
                d->setGateEnabled(false);
                d->setCompEnabled(true);
                d->setThresholdDb(static_cast<float>(threshold));
                d->setRatio(static_cast<float>(ratio));
                d->setAttackMs(5.0f);
                d->setReleaseMs(80.0f);
                d->setMakeupDb(0.0f);
                d->setLimiterEnabled(false);
            }
        };
        const auto out = render(edit, run, sweep.input);
        checkCurve(check, "T4 Channel Dynamics compressor T=-30 R=4", out, sweep, sr, [threshold, ratio](double in, double& want) {
            if (std::abs(in - threshold) < 3.0)
                return false;
            want = in < threshold ? in : threshold + (in - threshold) / ratio;
            return true;
        });
    }

    // Channel Dynamics limiter: brickwall at -6 dBFS.
    {
        Run run;
        run.xml = kantus::ChannelDynamicsPlugin::xmlTypeName;
        run.sampleRate = sr;
        run.configure = [](te::Plugin& p) {
            if (auto* d = dynamic_cast<kantus::ChannelDynamicsPlugin*>(&p)) {
                d->setGateEnabled(false);
                d->setCompEnabled(false);
                d->setLimiterEnabled(true);
                d->setCeilingDb(-6.0f);
                d->setAttackMs(10.0f);
            }
        };
        const auto out = render(edit, run, sweep.input);
        checkCurve(check, "T4 Channel Dynamics limiter ceiling -6", out, sweep, sr, [](double in, double& want) {
            want = std::min(in, -6.0);
            return true;
        });
    }

    // Master Limiter: brickwall at -6 dBFS with its 2 ms lookahead.
    {
        Run run;
        run.xml = kantus::MasterLimiterPlugin::xmlTypeName;
        run.sampleRate = sr;
        run.configure = [](te::Plugin& p) {
            if (auto* l = dynamic_cast<kantus::MasterLimiterPlugin*>(&p)) {
                l->setCeilingDb(-6.0f);
                l->setLookaheadMs(2.0f);
                l->setReleaseMs(80.0f);
            }
        };
        const auto out = render(edit, run, sweep.input);
        checkCurve(check, "T4 Master Limiter ceiling -6", out, sweep, sr, [](double in, double& want) {
            want = std::min(in, -6.0);
            return true;
        });
    }

    // Stereo link: the left channel is driven over the threshold, the right stays below it. Both channels
    // must take the same gain reduction.
    {
        const int samples = static_cast<int>(0.6 * sr);
        dc::Signal input(2, samples);
        const double leftAmp = dc::linearOf(threshold + 6.0);
        const double rightAmp = dc::linearOf(threshold - 6.0);

        for (int i = 0; i < samples; ++i) {
            const double phase = dc::kTwoPi * 1000.0 * i / sr;
            input.setSample(0, i, static_cast<float>(leftAmp * std::sin(phase)));
            input.setSample(1, i, static_cast<float>(rightAmp * std::sin(phase)));
        }

        Run run;
        run.xml = kantus::ChannelDynamicsPlugin::xmlTypeName;
        run.sampleRate = sr;
        run.configure = [threshold, ratio](te::Plugin& p) {
            if (auto* d = dynamic_cast<kantus::ChannelDynamicsPlugin*>(&p)) {
                d->setGateEnabled(false);
                d->setCompEnabled(true);
                d->setThresholdDb(static_cast<float>(threshold));
                d->setRatio(static_cast<float>(ratio));
                d->setAttackMs(5.0f);
                d->setReleaseMs(80.0f);
                d->setLimiterEnabled(false);
            }
        };
        const auto out = render(edit, run, input);
        const int from = static_cast<int>(0.4 * sr);
        const double gainLeft = dc::dbOf(dc::peakOver(out, from, samples) / std::max(1.0e-12, leftAmp));
        double gainRight = 0.0;
        {
            double peakOut = 0.0;
            const float* data = out.getReadPointer(1);
            for (int i = from; i < samples; ++i)
                peakOut = std::max(peakOut, static_cast<double>(std::abs(data[i])));
            gainRight = dc::dbOf(peakOut / std::max(1.0e-12, rightAmp));
        }
        const double diff = std::abs(gainLeft - gainRight);
        report(check, "T4 Channel Dynamics stereo link" + rateTag(sr), diff <= 0.2 && std::abs(gainRight) > 1.0,
               "left gain=" + num(gainLeft, 2) + " dB, right gain=" + num(gainRight, 2) + " dB (quiet channel must follow, limit 0.2)");
    }
}

//==============================================================================
// T5 Clicks: a 440 Hz sine through a 4th-order 2 kHz high-pass after each change.

/** One sweep kind: a step, a 20 ms ramp or a 1 s ramp, starting at 1.0 s and returning at 2.5 s. */
struct SweepKind {
    const char* name;
    std::int64_t length;
};

constexpr SweepKind kSweepKinds[] = {
    { "step", 0 },
    { "20 ms", 960 },
    { "slow 1 s", 48000 },
};

constexpr std::int64_t kSweepStart = 48000;
constexpr std::int64_t kSweepReturn = 120000;
constexpr int kClickSamples = 182400; // 3.8 s at 48 kHz

void reportClick(const CheckFn& check, const std::string& name, const dc::Signal& out, double limitDb)
{
    const double residueDb = dc::highPassPeakDb(out, static_cast<int>(0.3 * kRenderRate), out.getNumSamples(), kRenderRate);
    report(check, name + rateTag(kRenderRate), residueDb <= limitDb,
           "residue=" + num(residueDb, 1) + " dBFS (limit " + num(limitDb, 0) + ")");
}

/** Bitcrush makes high-frequency products by design (dsp-spec 2 exempts it from the drive law and T6), so its T5
    asks only that a change adds no click above the effect itself: the high-passed peak around each change stays
    within 1 dB of the peak once the effect has settled at the new setting, or under -60 dBFS. */
void reportClickOverSettled(const CheckFn& check, const std::string& name, const dc::Signal& out, std::int64_t sweepLength)
{
    const int settledFrom = static_cast<int>(kSweepStart + sweepLength) + static_cast<int>(0.1 * kRenderRate);
    const int settledTo = static_cast<int>(kSweepReturn);
    const int changeFrom = static_cast<int>(0.3 * kRenderRate);
    const double settledDb = dc::highPassPeakDb(out, settledFrom, settledTo, kRenderRate);
    const double changeDb = std::max(dc::highPassPeakDb(out, changeFrom, settledFrom, kRenderRate),
                                     dc::highPassPeakDb(out, settledTo, out.getNumSamples(), kRenderRate));
    const double limitDb = std::max(settledDb + 1.0, -60.0);
    report(check, name + rateTag(kRenderRate), changeDb <= limitDb,
           "around the change=" + num(changeDb, 1) + " dBFS, settled effect=" + num(settledDb, 1) + " dBFS (limit "
               + num(limitDb, 1) + ")");
}

void testClicks(te::Edit& edit, const CheckFn& check, const SampleFiles& files)
{
    const dc::Signal sine = dc::makeSine(kClickSamples, 440.0, dc::linearOf(-12.0), kRenderRate);
    const auto effects = effectCatalogue();

    // Runs one effect with a knob that moves from `from` to `to` in each sweep kind.
    const auto sweepKnob = [&](const std::string& label, const Effect& effect, Configure configure,
                               const char* id, double from, double to) {
        for (const auto& kind : kSweepKinds) {
            Run run;
            run.xml = effect.xml;
            run.sampleRate = kRenderRate;
            run.capacity = 64;
            run.prepared = kPrepared;
            run.configure = configure;
            run.options.pattern = { 64 };
            const std::string parameter = id;
            run.automate = [parameter, from, to, kind](te::Plugin& p, std::int64_t position, te::MidiMessageArray&) {
                setValue(p, parameter.c_str(), dc::sweepValue(from, to, position, kSweepStart, kSweepReturn, kind.length));
            };
            const auto out = render(edit, run, sine);
            if (label.find("bitcrush") != std::string::npos)
                reportClickOverSettled(check, "T5 " + label + " " + kind.name, out, kind.length);
            else
                reportClick(check, "T5 " + label + " " + kind.name, out, -60.0);
        }
    };

    // Studio Drive drive 0 to 5 %, each mode.
    for (int mode = 0; mode < 4; ++mode) {
        const char* names[] = { "tube", "tape", "console", "bitcrush" };
        sweepKnob(std::string("Studio Drive ") + names[mode] + " drive 0-5%", effects[0],
                  [mode](te::Plugin& p) { driveConfig(p, mode, 0.0, 100.0); }, "drive", 0.0, 5.0);
    }

    // Mix knobs. The drive is 5 % so the wet path carries a little colour.
    sweepKnob("Studio Drive mix 0-100", effects[0], [](te::Plugin& p) { driveConfig(p, 0, 5.0, 0.0); }, "mix", 0.0, 100.0);
    sweepKnob("Studio Filter mix 0-100", effects[1], [](te::Plugin& p) { filterConfig(p, 0, 800.0, 30.0, 0.0, 0.0); }, "mix", 0.0, 100.0);
    sweepKnob("Studio Reverb wet 0-50", effects[5], [](te::Plugin& p) { reverbConfig(p, 0, 0.0); }, "wetPct", 0.0, 50.0);
    sweepKnob("Tape Delay mix 0-60", effects[6], [](te::Plugin& p) { tapeConfig(p, 0.0); }, "mix", 0.0, 60.0);
    sweepKnob("Studio Modulation mix 0-80", effects[7], [](te::Plugin& p) { modulationConfig(p, 0, 0.0); }, "mix", 0.0, 80.0);
    sweepKnob("Trim gain 0 to 6 dB", effects[8], [](te::Plugin& p) { setValue(p, "trimDb", 0.0); }, "trimDb", 0.0, 6.0);

    // Channel EQ: gain of a band 3.5 kHz peak (far from 440 Hz), and its frequency.
    for (const auto& kind : kSweepKinds) {
        Run run;
        run.xml = kantus::ChannelEqPlugin::xmlTypeName;
        run.sampleRate = kRenderRate;
        run.capacity = 64;
        run.prepared = kPrepared;
        run.options.pattern = { 64 };
        run.automate = [kind](te::Plugin& p, std::int64_t position, te::MidiMessageArray&) {
            if (auto* eq = dynamic_cast<kantus::ChannelEqPlugin*>(&p)) {
                auto band = eq->getBand(5);
                band.enabled = true;
                band.type = 0;
                band.freqHz = 3500.0f;
                band.q = 1.0f;
                band.gainDb = static_cast<float>(dc::sweepValue(0.0, 12.0, position, kSweepStart, kSweepReturn, kind.length));
                eq->setBand(5, band);
            }
        };
        reportClick(check, std::string("T5 Channel EQ band gain 0-12 dB ") + kind.name,
                    render(edit, run, sine), -60.0);
    }

    for (const auto& kind : kSweepKinds) {
        Run run;
        run.xml = kantus::ChannelEqPlugin::xmlTypeName;
        run.sampleRate = kRenderRate;
        run.capacity = 64;
        run.prepared = kPrepared;
        run.options.pattern = { 64 };
        run.automate = [kind](te::Plugin& p, std::int64_t position, te::MidiMessageArray&) {
            if (auto* eq = dynamic_cast<kantus::ChannelEqPlugin*>(&p)) {
                auto band = eq->getBand(5);
                band.enabled = true;
                band.type = 0;
                band.gainDb = 6.0f;
                band.q = 1.0f;
                band.freqHz = static_cast<float>(dc::sweepValue(3500.0, 4500.0, position, kSweepStart, kSweepReturn, kind.length));
                eq->setBand(5, band);
            }
        };
        reportClick(check, std::string("T5 Channel EQ band frequency 3.5-4.5 kHz ") + kind.name,
                    render(edit, run, sine), -60.0);
    }

    // Studio Reverb mode change, both ways, wet 50 %.
    {
        Run run;
        run.xml = kantus::StudioReverbPlugin::xmlTypeName;
        run.sampleRate = kRenderRate;
        run.capacity = 64;
        run.prepared = kPrepared;
        run.configure = [](te::Plugin& p) { reverbConfig(p, 0, 50.0); };
        run.options.pattern = { 64 };
        run.automate = [](te::Plugin& p, std::int64_t position, te::MidiMessageArray&) {
            setValue(p, "mode", dc::sweepValue(0.0, 1.0, position, kSweepStart, kSweepReturn, 0));
        };
        reportClick(check, "T5 Studio Reverb mode change 0-1 step", render(edit, run, sine), -60.0);
    }

    // Master Limiter bypass on and off, one second apart.
    {
        Run run;
        run.xml = kantus::MasterLimiterPlugin::xmlTypeName;
        run.sampleRate = kRenderRate;
        run.capacity = 64;
        run.prepared = kPrepared;
        run.options.pattern = { 64 };
        run.automate = [](te::Plugin& p, std::int64_t position, te::MidiMessageArray&) {
            const bool bypass = position >= kSweepStart && position < kSweepReturn;
            p.setEnabled(! bypass);
        };
        reportClick(check, "T5 Master Limiter bypass on and off", render(edit, run, sine), -60.0);
    }

    // Starter Instrument, SFZ path: cutoff across 17.9 kHz, drive 0 to 1 %.
    if (files.valid) {
        for (const auto& kind : kSweepKinds) {
            Run run = instrumentRun(files.toneSfz, kRenderRate, { 69 }, 127);
            run.options.pattern = { 64 };
            run.capacity = 64;
            run.prepared = kPrepared;
            run.automate = [kind](te::Plugin& p, std::int64_t position, te::MidiMessageArray& midi) {
                if (position == 0)
                    midi.addMidiMessage(noteOn(69, 127), 0.0, {});
                setValue(p, "cutoffHz", dc::sweepValue(18000.0, 17000.0, position, kSweepStart, kSweepReturn, kind.length));
            };
            reportClick(check, std::string("T5 Starter Instrument cutoff 18 to 17 kHz ") + kind.name,
                        render(edit, run, dc::Signal(2, kClickSamples)), -60.0);
        }

        for (const auto& kind : kSweepKinds) {
            Run run = instrumentRun(files.toneSfz, kRenderRate, { 69 }, 127);
            run.options.pattern = { 64 };
            run.capacity = 64;
            run.prepared = kPrepared;
            run.automate = [kind](te::Plugin& p, std::int64_t position, te::MidiMessageArray& midi) {
                if (position == 0)
                    midi.addMidiMessage(noteOn(69, 127), 0.0, {});
                setValue(p, "drive", dc::sweepValue(0.0, 1.0, position, kSweepStart, kSweepReturn, kind.length));
            };
            reportClick(check, std::string("T5 Starter Instrument drive 0-1 % ") + kind.name,
                        render(edit, run, dc::Signal(2, kClickSamples)), -60.0);
        }

        // Steal: 64 voices sound at -12 dBFS together, then a 65th note takes a voice. Limit -50 dBFS.
        {
            Run run = instrumentRun(files.stealSfz, kRenderRate, {}, 127);
            run.options.pattern = { 64 };
            run.capacity = 64;
            run.prepared = kPrepared;
            run.automate = [](te::Plugin&, std::int64_t position, te::MidiMessageArray& midi) {
                if (position == 9600)
                    for (int note = 20; note <= 83; ++note)
                        midi.addMidiMessage(noteOn(note, 127), 0.0, {});
                if (position == kSweepStart)
                    midi.addMidiMessage(noteOn(84, 127), 0.0, {});
            };
            run.options.boundaries = { kSweepStart };
            reportClick(check, "T5 Starter Instrument voice steal (65th note)", render(edit, run, dc::Signal(2, kClickSamples)), -50.0);
        }

        // Choke: note 60 in group 1 is cut by note 62 in group 2 at one second. Limit -50 dBFS. The choking
        // note plays at -48.2 dB, as the steal test's 65th note does: tone.wav starts at full scale with no
        // fade-in, so at full level its own onset read -48.7 dBFS and hid the choke fade (2026-12-08).
        {
            Run run = instrumentRun(files.chokeSfz, kRenderRate, {}, 127);
            run.options.pattern = { 64 };
            run.capacity = 64;
            run.prepared = kPrepared;
            run.automate = [](te::Plugin&, std::int64_t position, te::MidiMessageArray& midi) {
                if (position == 9600)
                    midi.addMidiMessage(noteOn(60, 127), 0.0, {});
                if (position == kSweepStart)
                    midi.addMidiMessage(noteOn(62, 127), 0.0, {});
            };
            run.options.boundaries = { kSweepStart };
            reportClick(check, "T5 Starter Instrument choke by off_by group", render(edit, run, dc::Signal(2, kClickSamples)), -50.0);
        }
    }
}

//==============================================================================
// T3 for the voices: the Quick Sampler, and the instrument's zero-sample, double-size and live-rate checks.

Run samplerRun(const dc::Signal& sample, double sampleRate)
{
    Run run;
    run.xml = kantus::QuickSamplerPlugin::xmlTypeName;
    run.sampleRate = sampleRate;
    run.configure = [sample, sampleRate](te::Plugin& p) {
        if (auto* sampler = dynamic_cast<kantus::QuickSamplerPlugin*>(&p))
            sampler->setSampleForTest(sample, sampleRate, 60);
        setValue(p, "rootNote", 60.0);
        setValue(p, "tune", 0.0);
        setValue(p, "gain", 0.0);
        setValue(p, "loopMode", 0.0);
    };
    return run;
}

/** Plays one note at sample 0 of every render. Used for the live-rate switch. */
Run noteAtStart(Run run, int note, int velocity)
{
    run.automate = [note, velocity](te::Plugin&, std::int64_t position, te::MidiMessageArray& midi) {
        if (position == 0)
            midi.addMidiMessage(noteOn(note, velocity), 0.0, {});
    };
    return run;
}

struct LiveResult {
    bool created = false;
    bool finite = true;
    double gainDb = -200.0;
};

/** One instance through 48, 96 and 44.1 kHz with a note at each step, then re-prepared at 44.1 kHz for a
    level check of the last note against the peak it should give. */
LiveResult liveSwitch(te::Edit& edit, const Run& templ, double expectedPeak)
{
    LiveResult result;
    auto plugin = createPlugin(edit, templ.xml);
    if (plugin == nullptr)
        return result;

    result.created = true;
    if (templ.configure)
        templ.configure(*plugin);

    te::Plugin* target = plugin.get();
    const Automate& automate = templ.automate;
    dc::RenderOptions options;
    options.pattern = { kPrepared };
    options.beforeBlock = [target, &automate](std::int64_t position, te::MidiMessageArray& midi) {
        if (automate)
            automate(*target, position, midi);
    };

    for (const double rate : { 48000.0, 96000.0, 44100.0 }) {
        initPlugin(*target, rate, kPrepared);
        if (templ.afterInit)
            templ.afterInit(*target);

        const int numSamples = static_cast<int>(0.5 * rate);
        dc::Signal input(2, numSamples);
        dc::Signal output(2, numSamples);
        dc::renderPlugin(*target, input, output, rate, kPrepared, options);
        result.finite = result.finite && dc::allFinite(output);
        target->baseClassDeinitialise();
    }

    initPlugin(*target, 44100.0, kPrepared);
    if (templ.afterInit)
        templ.afterInit(*target);

    const int numSamples = static_cast<int>(1.5 * 44100.0);
    dc::Signal input(2, numSamples);
    dc::Signal output(2, numSamples);
    dc::renderPlugin(*target, input, output, 44100.0, kPrepared, options);
    result.gainDb = peakGainDb(output, static_cast<int>(0.5 * 44100.0), numSamples, expectedPeak);
    target->baseClassDeinitialise();
    plugin->deleteFromParent();
    return result;
}

/** Zero-sample blocks and a double-size block, for one voice template at one rate. */
void reportVoiceBlocks(te::Edit& edit, const CheckFn& check, const std::string& name, const Run& templ, double sr)
{
    const std::string tag = rateTag(sr);
    const dc::Signal input(2, static_cast<int>(1.5 * sr));

    Run plain = templ;
    plain.sampleRate = sr;
    plain.prepared = kPrepared;
    plain.capacity = kPrepared;
    plain.options.pattern = { kPrepared };

    Run withZero = plain;
    withZero.options.zeroBlockAfterEach = true;

    const auto a = render(edit, plain, input);
    const auto b = render(edit, withZero, input);
    const double diffDb = dc::dbOf(dc::maxDifference(a, b));
    report(check, "T3 " + name + " zero-sample block changes no state" + tag, diffDb <= -120.0,
           "max diff=" + num(diffDb, 1) + " dBFS (limit -120)");

    Run doubled = plain;
    doubled.capacity = 2 * kPrepared;
    doubled.options.pattern = { 2 * kPrepared };
    const auto big = render(edit, doubled, input);
    const bool rendered = big.getNumSamples() == input.getNumSamples() && dc::allFinite(big);
    report(check, "T3 " + name + " block twice the prepared size" + tag, rendered,
           std::string(rendered ? "rendered, all samples finite" : "NaN or Inf or no render"));
}

void testVoiceRobustness(te::Edit& edit, const CheckFn& check, const SampleFiles& files)
{
    for (const double sr : kRates) {
        const std::string tag = rateTag(sr);
        const int silenceSamples = static_cast<int>(10.0 * sr);
        const int totalSamples = silenceSamples + static_cast<int>(0.5 * sr);

        // Quick Sampler: an impulse sample (a silent frame, then full scale) played at 10 s.
        juce::AudioBuffer<float> impulse(2, 2);
        impulse.clear();
        impulse.setSample(0, 1, 1.0f);
        impulse.setSample(1, 1, 1.0f);

        Run impulseRun = noteAtStart(samplerRun(impulse, sr), 60, 127);
        impulseRun.automate = [silenceSamples](te::Plugin&, std::int64_t position, te::MidiMessageArray& midi) {
            if (position == silenceSamples)
                midi.addMidiMessage(noteOn(60, 127), 0.0, {});
        };
        impulseRun.options.boundaries = { silenceSamples };
        std::uint64_t allocations = 0;
        impulseRun.options.allocations = &allocations;
        const dc::Signal silent(2, totalSamples);
        const auto out = render(edit, impulseRun, silent);
        report(check, "T3 Quick Sampler silence then impulse, no NaN or Inf" + tag,
               out.getNumSamples() == totalSamples && dc::allFinite(out),
               "peak after impulse=" + num(dc::dbOf(dc::peakOver(out, silenceSamples, totalSamples)), 1) + " dBFS");
        report(check, "T3 Quick Sampler no allocation while processing" + tag, allocations == 0,
               "heap allocations=" + std::to_string(static_cast<unsigned long long>(allocations)) + " (limit 0)");

        // CPU: silence against a held 10 s tone.
        juce::AudioBuffer<float> longTone = dc::makeSine(static_cast<int>(10.0 * sr), 440.0, 1.0, sr);
        const dc::Signal tenSeconds(2, silenceSamples);
        Run idle = samplerRun(longTone, sr);
        idle.options.pattern = { kPrepared };
        const auto times = fastestRenderMsPair(edit, idle, tenSeconds,
                                               noteAtStart(samplerRun(longTone, sr), 60, 127), tenSeconds);
        const double silentMs = times.silentMs;
        const double steadyMs = times.steadyMs;
        const double limitMs = std::max(1.2 * steadyMs, 2.0);
        report(check, "T3 Quick Sampler silence CPU under 1.2x steady" + tag, silentMs <= limitMs,
               "silence=" + num(silentMs, 2) + " ms, steady=" + num(steadyMs, 2) + " ms, limit=" + num(limitMs, 2) + " ms");

        const dc::Signal toneSample = dc::makeSine(static_cast<int>(1.5 * sr), 440.0, 1.0, sr);
        reportVoiceBlocks(edit, check, "Quick Sampler", noteAtStart(samplerRun(toneSample, sr), 60, 127), sr);

        const auto live = liveSwitch(edit, noteAtStart(samplerRun(toneSample, sr), 60, 127), 1.0);
        report(check, "T3 Quick Sampler live switch 48-96-44.1 kHz then unity" + rateTag(44100.0),
               live.created && live.finite && std::abs(live.gainDb) <= 0.05,
               std::string(live.finite ? "finite" : "NaN or Inf") + ", gain=" + num(live.gainDb) + " dB (limit +/-0.05)");

        // Starter Instrument, SFZ path: zero-sample and double-size blocks, and the live rate switch.
        if (files.valid) {
            Run held = instrumentRun(files.toneSfz, sr, { 60 }, 127);
            reportVoiceBlocks(edit, check, "Starter Instrument", held, sr);

            const auto instrumentLive = liveSwitch(edit, instrumentRun(files.toneSfz, sr, { 60 }, 127), 1.0);
            report(check, "T3 Starter Instrument live switch 48-96-44.1 kHz then unity" + rateTag(44100.0),
                   instrumentLive.created && instrumentLive.finite && std::abs(instrumentLive.gainDb) <= 0.05,
                   std::string(instrumentLive.finite ? "finite" : "NaN or Inf") + ", gain=" + num(instrumentLive.gainDb)
                       + " dB (limit +/-0.05)");
        }
    }
}

//==============================================================================
// T6 Aliasing.

constexpr int kFftSize = 65536;

void testAliasing(te::Edit& edit, const CheckFn& check, const SampleFiles& files)
{
    constexpr int numSamples = 86400; // 1.8 s, the FFT window starts at 0.3 s
    constexpr int windowStart = 14400;
    const double sr = kRenderRate;
    const auto effects = effectCatalogue();
    const char* names[] = { "tube", "tape", "console" };
    const double drives[] = { 28.0, 65.0, 100.0 };

    // Studio Drive, tube, tape and console at 0.28, 0.65 and 1.0 (bitcrush exempt). The 15 kHz sine at -1 dBFS.
    for (int mode = 0; mode < 3; ++mode) {
        for (const double drive : drives) {
            const auto fundamental = [&](double frequency) {
                Run run;
                run.xml = effects[0].xml;
                run.sampleRate = sr;
                run.capacity = 64;
                run.prepared = kPrepared;
                run.options.pattern = { 64 };
                run.configure = [mode, drive](te::Plugin& p) { driveConfig(p, mode, drive, 100.0); };
                return render(edit, run, dc::makeSine(numSamples, frequency, dc::linearOf(-1.0), sr));
            };

            const auto out15 = fundamental(15000.0);
            const auto out1 = fundamental(1000.0);
            const std::string label = std::string("T6 Studio Drive ") + names[mode] + " drive=" + num(drive / 100.0, 2);

            if (out15.getNumSamples() != numSamples || out1.getNumSamples() != numSamples) {
                report(check, label + rateTag(sr), false, "plugin could not be created");
                continue;
            }

            const auto spectrum15 = dc::amplitudeSpectrum(out15.getReadPointer(0) + windowStart, kFftSize);
            const auto spectrum1 = dc::amplitudeSpectrum(out1.getReadPointer(0) + windowStart, kFftSize);
            const int centre15 = static_cast<int>(std::lround(15000.0 * kFftSize / sr));
            const int centre1 = static_cast<int>(std::lround(1000.0 * kFftSize / sr));

            double worstSpur = 0.0;
            int worstBin = -1;
            for (int k = 0; k < static_cast<int>(spectrum15.size()); ++k) {
                if (std::abs(k - centre15) <= 3)
                    continue;
                if (spectrum15[static_cast<std::size_t>(k)] > worstSpur) {
                    worstSpur = spectrum15[static_cast<std::size_t>(k)];
                    worstBin = k;
                }
            }

            const double spurDb = dc::dbOf(worstSpur);
            const double ratioDb = dc::dbOf(dc::peakNear(spectrum15, centre15, 2) / std::max(1.0e-12, dc::peakNear(spectrum1, centre1, 2)));
            const bool ok = spurDb <= -70.0 && std::abs(ratioDb) <= 1.5;
            report(check, label + rateTag(sr), ok,
                   "worst alias=" + num(spurDb, 1) + " dBFS at " + num(worstBin * sr / kFftSize, 0)
                       + " Hz (limit -70), 15 kHz vs 1 kHz=" + num(ratioDb, 2) + " dB (limit +/-1.5)");
        }
    }

    // Starter Instrument presets: MIDI note 96 (about 2093 Hz) on each preset's oscillator core, through the
    // core-test hook (envelope held at 1, voice filters passed through, noise silent; layer B, LFO and the
    // master stages neutral). Aliasing is what changes when the sample rate goes up: the core is rendered at
    // 48 and at 192 kHz, and below 16 kHz every component the 48 kHz render has beyond the 192 kHz one must
    // sit 35 dB under the fundamental. Intended partials, inharmonic ones included, detune, sub-octaves and
    // fixed vibrato appear at both rates and cancel. A two-point PolyBLEP saw measures -41 dB here, a naive
    // saw -24 and an inverted BLEP -18.5 (simulated 2026-12-08); the spec's first -70 dB was beyond PolyBLEP.
    const double fundamentalHz = 440.0 * std::pow(2.0, (96 - 69) / 12.0);
    const auto renderCore = [&](int preset, double rate) {
        Run run;
        run.xml = kantus::StarterInstrumentPlugin::xmlTypeName;
        run.sampleRate = rate;
        run.capacity = 64;
        run.prepared = kPrepared;
        run.options.pattern = { 64 };
        run.configure = [preset](te::Plugin& p) {
            if (auto* instrument = dynamic_cast<kantus::StarterInstrumentPlugin*>(&p)) {
                instrument->setPreset(preset);
                instrument->setOscillatorCoreTest(true);
            }
            instrumentNeutral(p);
            setValue(p, "layerBMode", 0.0);
        };
        run.automate = [](te::Plugin&, std::int64_t position, te::MidiMessageArray& midi) {
            if (position == 0)
                midi.addMidiMessage(noteOn(96, 100), 0.0, {});
        };
        return render(edit, run, dc::Signal(2, static_cast<int>(1.8 * rate)));
    };

    for (int preset = 0; preset < kantus::StarterInstrumentPlugin::kNumBuiltInPresets; ++preset) {
        // Preset 3 is the drum kit: its voices are sampled hits with no pitched oscillator core, so
        // the note-96 test has nothing to measure. It is skipped here, not faked.
        if (preset == 3) {
            std::cout << "T6 Preset 3 Studio Drum Kit skipped: no pitched oscillator core\n";
            continue;
        }

        const std::string label = "T6 Preset " + std::to_string(preset) + " "
                                  + kantus::StarterInstrumentPlugin::getPresetNames()[preset].toStdString() + " note 96";
        const auto out48 = renderCore(preset, sr);
        const auto out192 = renderCore(preset, 4.0 * sr);

        if (out48.getNumSamples() != static_cast<int>(1.8 * sr) || out192.getNumSamples() != static_cast<int>(1.8 * 4.0 * sr)) {
            report(check, label + rateTag(sr), false, "plugin could not be created");
            continue;
        }

        // The same 1.365 s window at both rates, so the bins line up one for one.
        const auto spectrum48 = dc::amplitudeSpectrum(out48.getReadPointer(0) + windowStart, kFftSize);
        const auto spectrum192 = dc::amplitudeSpectrum(out192.getReadPointer(0) + 4 * windowStart, 4 * kFftSize);
        const double binHz = sr / kFftSize;
        // Juno Chorus Brass and Acoustic Brass Section detune their two oscillators by about ±0.35 %, so no
        // component sits exactly on the nominal pitch; the reference is the strongest one within 1 % of it.
        const int pitchBins = static_cast<int>(std::ceil(0.01 * fundamentalHz / binHz));
        const double fundamental = dc::peakNear(spectrum48, static_cast<int>(std::lround(fundamentalHz / binHz)), pitchBins);

        double worst = 0.0;
        int worstBin = 0;
        for (int k = static_cast<int>(std::ceil(20.0 / binHz)); k * binHz < 16000.0; ++k) {
            const double extra = spectrum48[static_cast<std::size_t>(k)] - spectrum192[static_cast<std::size_t>(k)];
            if (extra > worst) {
                worst = extra;
                worstBin = k;
            }
        }

        const double relativeDb = dc::dbOf(worst / std::max(1.0e-12, fundamental));
        const bool audible = dc::dbOf(fundamental) > -60.0;
        report(check, label + rateTag(sr), audible && relativeDb <= -35.0,
               "worst alias below 16 kHz=" + num(relativeDb, 1) + " dB under fundamental at " + num(worstBin * binHz, 0)
                   + " Hz (limit -35), fundamental=" + num(dc::dbOf(fundamental), 1) + " dBFS");
    }

    (void) files;
}

} // namespace

void runDspContractSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();

    // The samples are written at 48 kHz; the instrument resamples them to the engine rate.
    const auto files = writeSampleFiles(kRenderRate);

    testUnity(edit, check, files);
    testBlockInvariance(edit, check);
    testRobustness(edit, check, files);
    testVoiceRobustness(edit, check, files);
    testLevels(edit, check);
    testClicks(edit, check, files);
    testAliasing(edit, check, files);

    deleteSampleFiles(files);
}

} // namespace kantus::tests
