#include "tests/PerfDspSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/AudioSession.h"
#include "engine/Profiling.h"
#include "tests/RtAllocationProbe.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kSampleRate = 48000.0;
constexpr int kBlockSize = 512;

const te::PluginInitialisationInfo kInitInfo {
    te::TimePosition::fromSeconds(0.0), kSampleRate, kBlockSize
};

#if defined(KANTUS_TRACY) && KANTUS_TRACY
static_assert(kantus::profiling::enabled, "KANTUS_TRACY must enable the profiling zones");
#else
static_assert(! kantus::profiling::enabled,
              "KANTUS_ZONE must compile out in the default build");
#endif

te::Plugin::Ptr createPlugin(te::Edit& edit, const char* xmlTypeName)
{
    return edit.getPluginCache().createNewPlugin(xmlTypeName, {});
}

void setParameter(te::Plugin& plugin, const char* parameterID, float value)
{
    if (auto parameter = plugin.getAutomatableParameterByID(parameterID))
        parameter->setParameter(value, juce::sendNotificationSync);
}

void renderBlock(te::Plugin& plugin, juce::AudioBuffer<float>& buffer, te::MidiMessageArray* midi,
                 std::int64_t firstSample)
{
    const auto startSeconds = static_cast<double>(firstSample) / kSampleRate;
    const te::TimeRange range(te::TimePosition::fromSeconds(startSeconds),
                              te::TimePosition::fromSeconds(startSeconds
                                                            + static_cast<double>(buffer.getNumSamples())
                                                                  / kSampleRate));
    te::PluginRenderContext context(&buffer, 0, buffer.getNumSamples(), midi, 0.0, range,
                                   true, false, false, false);
    plugin.applyToBuffer(context);
}

juce::AudioBuffer<float> makeSine(int numSamples, float frequency, float amplitude)
{
    juce::AudioBuffer<float> buffer(2, numSamples);
    const double increment = juce::MathConstants<double>::twoPi * frequency / kSampleRate;

    for (int i = 0; i < numSamples; ++i) {
        const auto value = static_cast<float>(amplitude * std::sin(increment * static_cast<double>(i)));
        buffer.setSample(0, i, value);
        buffer.setSample(1, i, value);
    }

    return buffer;
}

void fillSine(juce::AudioBuffer<float>& buffer, float frequency, float amplitude)
{
    const double increment = juce::MathConstants<double>::twoPi * frequency / kSampleRate;

    for (int i = 0; i < buffer.getNumSamples(); ++i) {
        const auto value = static_cast<float>(amplitude * std::sin(increment * static_cast<double>(i)));

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample(channel, i, value);
    }
}

/** A tiny SFZ and tone for the decoded bank cache test, under a temp root. */
juce::File writeBankCacheTestSfz(const juce::File& folder)
{
    folder.createDirectory();

    const auto wav = folder.getChildFile("cacheTone.wav");
    wav.deleteFile();
    auto output = wav.createOutputStream();

    if (output == nullptr || !output->openedOk())
        return {};

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wavFormat;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(44100.0)
                             .withNumChannels(1)
                             .withBitsPerSample(16);
    auto writer = wavFormat.createWriterFor(stream, options);

    if (writer == nullptr)
        return {};

    juce::AudioBuffer<float> tone(1, 11025);

    for (int i = 0; i < tone.getNumSamples(); ++i)
        tone.setSample(0, i, static_cast<float>(0.4 * std::sin(
            juce::MathConstants<double>::twoPi * 440.0 * static_cast<double>(i) / 44100.0)));

    if (!writer->writeFromAudioSampleBuffer(tone, 0, tone.getNumSamples()))
        return {};

    writer.reset();

    const auto sfz = folder.getChildFile("cacheTone.sfz");
    sfz.replaceWithText("<region> sample=cacheTone.wav pitch_keycenter=60 lokey=0 hikey=127 lovel=1 hivel=127\n");
    return sfz;
}

//==============================================================================
// D-01: the per-sample voice renderer must not call pow. Every pow it needs is
// either a note-on constant or a per-block parameter.
void testSynthPowCallsPerBlock(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);

    if (plugin == nullptr) {
        check("PerfDsp_Synth_Pow_Per_Block", false);
        return;
    }

    auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());

    if (starter == nullptr) {
        check("PerfDsp_Synth_Pow_Per_Block", false);
        return;
    }

    starter->setPreset(0);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> buffer(2, kBlockSize);
    dspOpCounters().reset();

    constexpr int kBlocks = 4;
    std::int64_t firstSample = 0;

    for (int block = 0; block < kBlocks; ++block) {
        buffer.clear();
        te::MidiMessageArray midi;

        if (block == 0)
            midi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0.0, {});

        renderBlock(*plugin, buffer, &midi, firstSample);
        firstSample += kBlockSize;
    }

    const auto powCalls = dspOpCounters().powCalls.load(std::memory_order_relaxed);
    plugin->baseClassDeinitialise();

    // Three pows per block are legitimate: two morph cells and the dynamic cutoff
    // in applyToBuffer. A fourth covers the note-on rate. Anything above that is a
    // pow that runs once per sample or once per voice and sample.
    constexpr std::uint64_t kAllowed = 3u * static_cast<std::uint64_t>(kBlocks) + 2u;
    std::cout << "PerfDsp: synth pow calls for " << kBlocks << " blocks of "
              << kBlockSize << " samples: " << powCalls << " (limit " << kAllowed << ")\n";
    std::cout.flush();

    check("PerfDsp_Synth_Pow_Per_Block", powCalls > 0u && powCalls <= kAllowed);
}

// D-02: the voice bus filter must not retune when its cutoff is constant, the
// drive stage must not call tanh on a per-block constant once per sample, and the
// LFO sine must not run when every consumer multiplies it by zero.
void testSynthFilterTanCalls(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);
    auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());

    if (starter == nullptr) {
        check("PerfDsp_Synth_Filter_Tan_Per_Block", false);
        return;
    }

    // Drum kick: its voice path has no filter of its own, so every tan call comes
    // from the master filter, whose cutoff is constant here.
    starter->setPreset(3);
    setParameter(*plugin, "cutoffHz", 800.0f);
    setParameter(*plugin, "resonance", 0.0f);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> buffer(2, kBlockSize);
    te::MidiMessageArray midi;
    midi.addMidiMessage(juce::MidiMessage::noteOn(1, 36, static_cast<juce::uint8>(100)), 0.0, {});

    buffer.clear();
    renderBlock(*plugin, buffer, &midi, 0);
    const auto warmUpTanCalls = dspOpCounters().tanCalls.load(std::memory_order_relaxed);

    dspOpCounters().reset();
    buffer.clear();
    te::MidiMessageArray none;
    renderBlock(*plugin, buffer, &none, kBlockSize);

    const auto tanCalls = dspOpCounters().tanCalls.load(std::memory_order_relaxed);
    plugin->baseClassDeinitialise();

    std::cout << "PerfDsp: synth tan calls in the first block: " << warmUpTanCalls
              << ", in a steady state block of " << kBlockSize << " samples: " << tanCalls
              << " (limit 2, and the first block must show the probe works)\n";
    std::cout.flush();

    check("PerfDsp_Synth_Filter_Tan_Per_Block", warmUpTanCalls > 0u && tanCalls <= 2u);
}

void testSynthDriveTanhCalls(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);
    auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());

    if (starter == nullptr) {
        check("PerfDsp_Synth_Drive_Tanh_Per_Block", false);
        return;
    }

    starter->setPreset(0);
    setParameter(*plugin, "drive", 50.0f);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> buffer(2, kBlockSize);
    te::MidiMessageArray midi;
    midi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0.0, {});

    buffer.clear();
    renderBlock(*plugin, buffer, &midi, 0);

    dspOpCounters().reset();
    buffer.clear();
    te::MidiMessageArray none;
    renderBlock(*plugin, buffer, &none, kBlockSize);

    const auto tanhCalls = dspOpCounters().tanhCalls.load(std::memory_order_relaxed);
    plugin->baseClassDeinitialise();

    // Two tanh per sample for the left and right transfer curves are legitimate.
    const auto allowed = 2u * static_cast<std::uint64_t>(kBlockSize);
    std::cout << "PerfDsp: synth drive tanh calls in a steady state block of " << kBlockSize
              << " samples: " << tanhCalls << " (limit " << allowed << ")\n";
    std::cout.flush();

    check("PerfDsp_Synth_Drive_Tanh_Per_Block", tanhCalls <= allowed);
}

void testSynthLfoSineSkipped(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);
    auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());

    if (starter == nullptr) {
        check("PerfDsp_Synth_Lfo_Sin_Skipped", false);
        return;
    }

    // Electric piano with no LFO depth and no mod wheel: every vibrato consumer
    // multiplies the sine by zero, so it must not run.
    starter->setPreset(0);
    setParameter(*plugin, "lfoDepth", 0.0f);
    setParameter(*plugin, "lfoTarget", 0.0f);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> buffer(2, kBlockSize);
    te::MidiMessageArray midi;
    midi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0.0, {});

    buffer.clear();
    renderBlock(*plugin, buffer, &midi, 0);

    dspOpCounters().reset();
    buffer.clear();
    te::MidiMessageArray none;
    renderBlock(*plugin, buffer, &none, kBlockSize);

    const auto lfoSinCalls = dspOpCounters().lfoSinCalls.load(std::memory_order_relaxed);
    plugin->baseClassDeinitialise();

    std::cout << "PerfDsp: LFO sine calls in a steady state block of " << kBlockSize
              << " samples with a zero depth: " << lfoSinCalls << " (limit 0)\n";
    std::cout.flush();

    check("PerfDsp_Synth_Lfo_Sin_Skipped", lfoSinCalls == 0u);
}

// D-04: the lookahead minimum is a sliding window, not an O(lookahead) rescan
// per sample, and the gain-reduction meter dB is computed once per block.
void testLimiterSlidingWindowAndMeter(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, MasterLimiterPlugin::xmlTypeName);
    auto* limiter = dynamic_cast<MasterLimiterPlugin*>(plugin.get());

    if (limiter == nullptr) {
        check("PerfDsp_Limiter_MinScanBounded", false);
        check("PerfDsp_Limiter_MeterLog10OncePerBlock", false);
        return;
    }

    limiter->setCeilingDb(-6.0f);
    limiter->setLookaheadMs(5.0f);
    limiter->setReleaseMs(80.0f);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> buffer(2, kBlockSize);
    fillSine(buffer, 220.0f, 0.9f);
    renderBlock(*plugin, buffer, nullptr, 0);

    dspOpCounters().reset();
    fillSine(buffer, 220.0f, 0.9f);
    renderBlock(*plugin, buffer, nullptr, kBlockSize);

    const auto scanSteps = dspOpCounters().minScanSteps.load(std::memory_order_relaxed);
    const auto logCalls = dspOpCounters().log10Calls.load(std::memory_order_relaxed);
    plugin->baseClassDeinitialise();

    std::cout << "PerfDsp: limiter min scan steps in one " << kBlockSize
              << " sample block: " << scanSteps << " (limit " << 4 * kBlockSize
              << "), meter log10 calls: " << logCalls << " (limit 1)\n";
    std::cout.flush();

    // The monotonic window examines each queued value once, so the total work per block is
    // bounded even though the window is instrumented (plan 22 item 2H-B10).
    check("PerfDsp_Limiter_MinScanBounded",
          scanSteps > 0u && scanSteps <= 4u * static_cast<std::uint64_t>(kBlockSize));
    check("PerfDsp_Limiter_MeterLog10OncePerBlock", logCalls <= 1u);
}

void testLimiterProcessAllocatesNothing(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, MasterLimiterPlugin::xmlTypeName);
    auto* limiter = dynamic_cast<MasterLimiterPlugin*>(plugin.get());

    if (limiter == nullptr) {
        check("PerfDsp_Limiter_ProcessAllocatesNothing", false);
        return;
    }

    limiter->setCeilingDb(-6.0f);
    limiter->setLookaheadMs(2.0f);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> buffer(2, kBlockSize);

    for (int block = 0; block < 4; ++block) {
        fillSine(buffer, 440.0f, 0.7f);
        renderBlock(*plugin, buffer, nullptr, block * kBlockSize);
    }

    std::uint64_t allocations = 0;

    {
        ScopedAllocationCounter counter;

        for (int block = 0; block < 32; ++block) {
            fillSine(buffer, 440.0f, 0.7f);
            renderBlock(*plugin, buffer, nullptr, (4 + block) * kBlockSize);
        }

        allocations = counter.getCount();
    }

    plugin->baseClassDeinitialise();

    std::cout << "PerfDsp: limiter heap allocations over 32 processed blocks: "
              << allocations << " (limit 0)\n";
    std::cout.flush();

    check("PerfDsp_Limiter_ProcessAllocatesNothing", allocations == 0u);
}

// D-05: the P08 tolerance item. The new linear-threshold gate and the
// knee-skipping compressor must match the old per-sample dB path sample by
// sample, within -120 dBFS peak, at every supported rate and block size.
void testDynamicsToleranceAgainstLegacyPath(te::Edit& edit, const CheckFn& check)
{
    constexpr int kRates[] = { 44100, 48000, 96000 };
    constexpr int kBlockSizes[] = { 64, 128, 512 };
    constexpr int kBlocksPerRun = 16;

    for (const int rate : kRates) {
        for (const int blockSize : kBlockSizes) {
            auto oldPtr = createPlugin(edit, ChannelDynamicsPlugin::xmlTypeName);
            auto newPtr = createPlugin(edit, ChannelDynamicsPlugin::xmlTypeName);
            auto* oldDyn = dynamic_cast<ChannelDynamicsPlugin*>(oldPtr.get());
            auto* newDyn = dynamic_cast<ChannelDynamicsPlugin*>(newPtr.get());
            const juce::String name = "PerfDsp_Dynamics_P08ResidualBelowMinus120dBFS_"
                                      + juce::String(rate) + "_" + juce::String(blockSize);

            if (oldDyn == nullptr || newDyn == nullptr) {
                check(name, false);
                continue;
            }

            for (auto* dynamics : { oldDyn, newDyn }) {
                dynamics->setGateEnabled(true);
                dynamics->setGateThresholdDb(-30.0f);
                dynamics->setCompEnabled(true);
                dynamics->setThresholdDb(-24.0f);
                dynamics->setRatio(4.0f);
                dynamics->setAttackMs(5.0f);
                dynamics->setReleaseMs(80.0f);
                dynamics->setMakeupDb(0.0f);
                dynamics->setLimiterEnabled(false);
            }

            oldDyn->setLegacyMeteringPathForTest(true);
            newDyn->setLegacyMeteringPathForTest(false);

            const te::PluginInitialisationInfo info {
                te::TimePosition::fromSeconds(0.0), static_cast<double>(rate), blockSize
            };
            oldPtr->baseClassInitialise(info);
            newPtr->baseClassInitialise(info);

            juce::AudioBuffer<float> oldBuffer(2, blockSize);
            juce::AudioBuffer<float> newBuffer(2, blockSize);
            double maxDifference = 0.0;
            bool finite = true;

            auto render = [&](te::Plugin& plugin, juce::AudioBuffer<float>& buffer, int block) {
                te::MidiMessageArray midi;
                const auto start = static_cast<double>(block * blockSize) / static_cast<double>(rate);
                const te::TimeRange range(
                    te::TimePosition::fromSeconds(start),
                    te::TimePosition::fromSeconds(start + static_cast<double>(blockSize)
                                                              / static_cast<double>(rate)));
                te::PluginRenderContext context(&buffer, 0, blockSize, &midi, 0.0, range,
                                                true, false, false, false);
                plugin.applyToBuffer(context);
            };

            for (int block = 0; block < kBlocksPerRun; ++block) {
                // Loud passages open the gate and drive the compressor; the quiet
                // passages sit below both the gate close threshold and the knee.
                const double amplitude = (block % 8 < 4) ? 0.5 : 0.0005;

                for (int i = 0; i < blockSize; ++i) {
                    const double t = static_cast<double>(block * blockSize + i)
                                     / static_cast<double>(rate);
                    const auto left = static_cast<float>(
                        amplitude * std::sin(juce::MathConstants<double>::twoPi * 220.0 * t));
                    const auto right = static_cast<float>(
                        amplitude * 0.9 * std::sin(juce::MathConstants<double>::twoPi * 330.0 * t));
                    oldBuffer.setSample(0, i, left);
                    oldBuffer.setSample(1, i, right);
                    newBuffer.setSample(0, i, left);
                    newBuffer.setSample(1, i, right);
                }

                render(*oldPtr, oldBuffer, block);
                render(*newPtr, newBuffer, block);

                for (int channel = 0; channel < 2; ++channel) {
                    for (int i = 0; i < blockSize; ++i) {
                        const float a = oldBuffer.getSample(channel, i);
                        const float b = newBuffer.getSample(channel, i);
                        finite = finite && std::isfinite(a) && std::isfinite(b);
                        maxDifference = std::max(maxDifference,
                                                 static_cast<double>(std::abs(a - b)));
                    }
                }
            }

            oldPtr->baseClassDeinitialise();
            newPtr->baseClassDeinitialise();

            const double residualDb = maxDifference > 0.0 ? 20.0 * std::log10(maxDifference) : -200.0;
            std::cout << "PerfDsp: dynamics P08 residual at " << rate << " Hz, block "
                      << blockSize << ": " << residualDb << " dBFS (limit -120)\n";
            std::cout.flush();

            check(name, finite && maxDifference < 1.0e-6);
        }
    }
}

void testDynamicsQuietBlockSkipsLog10(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, ChannelDynamicsPlugin::xmlTypeName);
    auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());

    if (dynamics == nullptr) {
        check("PerfDsp_Dynamics_QuietBlockSkipsLog10", false);
        return;
    }

    dynamics->setGateEnabled(false);
    dynamics->setCompEnabled(true);
    dynamics->setThresholdDb(-24.0f);
    dynamics->setRatio(4.0f);
    dynamics->setAttackMs(5.0f);
    dynamics->setReleaseMs(80.0f);
    dynamics->setMakeupDb(0.0f);
    dynamics->setLimiterEnabled(false);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> buffer(2, kBlockSize);

    for (int block = 0; block < 4; ++block) {
        fillSine(buffer, 220.0f, 0.0005f);
        renderBlock(*plugin, buffer, nullptr, block * kBlockSize);
    }

    dspOpCounters().reset();
    fillSine(buffer, 220.0f, 0.0005f);
    renderBlock(*plugin, buffer, nullptr, 4 * kBlockSize);

    const auto logCalls = dspOpCounters().log10Calls.load(std::memory_order_relaxed);
    plugin->baseClassDeinitialise();

    std::cout << "PerfDsp: dynamics log10 calls in a quiet " << kBlockSize
              << " sample block: " << logCalls << " (limit 0)\n";
    std::cout.flush();

    check("PerfDsp_Dynamics_QuietBlockSkipsLog10", logCalls == 0u);
}

// D-08: one process-wide decoded bank cache; two instances on one file share
// the bank, and a restore of an unchanged path decodes nothing.
void testDecodedBankCacheSharing(te::Edit& edit, const CheckFn& check)
{
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("KantusBankCache_"
                                          + juce::String(juce::Time::currentTimeMillis()));
    const auto sfz = writeBankCacheTestSfz(folder);
    const bool wrote = sfz != juce::File();

    StarterInstrumentPlugin::clearBankCacheForTest();
    const auto decodesBefore = StarterInstrumentPlugin::getBankDecodeCountForTest();

    auto pluginA = wrote ? createPlugin(edit, StarterInstrumentPlugin::xmlTypeName)
                         : te::Plugin::Ptr {};
    auto* a = dynamic_cast<StarterInstrumentPlugin*>(pluginA.get());
    const bool loadedA = a != nullptr && a->loadSfzFile(sfz);
    const int useCountA = a != nullptr ? a->getLoadedBankUseCountForTest() : 0;

    auto pluginB = wrote ? createPlugin(edit, StarterInstrumentPlugin::xmlTypeName)
                         : te::Plugin::Ptr {};
    auto* b = dynamic_cast<StarterInstrumentPlugin*>(pluginB.get());
    const bool loadedB = b != nullptr && b->loadSfzFile(sfz);
    const int useCountAfterB = a != nullptr ? a->getLoadedBankUseCountForTest() : 0;
    const auto decodesAfterLoads = StarterInstrumentPlugin::getBankDecodeCountForTest();
    const auto cacheSize = StarterInstrumentPlugin::getBankCacheSizeForTest();

    bool restoreSkippedDecode = false;
    bool restoreKeptBank = false;

    if (a != nullptr && loadedA) {
        const auto savedState = a->state.createCopy();
        const auto decodesBeforeRestore = StarterInstrumentPlugin::getBankDecodeCountForTest();
        a->restorePluginStateFromValueTree(savedState);
        restoreSkippedDecode = StarterInstrumentPlugin::getBankDecodeCountForTest() == decodesBeforeRestore;
        restoreKeptBank = a->isSfzLoaded();
    }

    std::cout << "PerfDsp: bank cache decodes for two instances: "
              << (decodesAfterLoads - decodesBefore) << " (target 1), use count after second load: "
              << useCountAfterB << " (target 2), cache entries: " << cacheSize
              << ", unchanged restore decoded again: " << (restoreSkippedDecode ? "no" : "yes") << "\n";
    std::cout.flush();

    check("PerfDsp_BankCache_TwoInstancesShareOneBank",
          wrote && loadedA && loadedB && useCountA >= 1 && useCountAfterB >= 2
              && decodesAfterLoads - decodesBefore == 1 && cacheSize == 1);
    check("PerfDsp_BankCache_UnchangedRestoreSkipsDecode",
          loadedA && restoreSkippedDecode && restoreKeptBank);

    if (pluginA != nullptr)
        pluginA->deleteFromParent();
    if (pluginB != nullptr)
        pluginB->deleteFromParent();
    folder.deleteRecursively();
}

// 2H-B02: Layer B at the default octave 0 takes the note's frequency, not the 440 Hz
// note-on fallback, and clearing a running SFZ load clears the loading flag.
void testLayerBFrequencyAndClearedLoad(te::Edit& edit, const CheckFn& check)
{
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("KantusLayerB_" + juce::String(juce::Time::currentTimeMillis()));
    const auto sfz = writeBankCacheTestSfz(folder);

    constexpr int kLayerRate = 48000;
    constexpr int kLayerBlock = 1024;
    constexpr int kLayerBlocks = 12;

    auto measureLayerBHz = [&](int midiNote) {
        auto plainPtr = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);
        auto mixedPtr = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);
        auto* plain = dynamic_cast<StarterInstrumentPlugin*>(plainPtr.get());
        auto* mixed = dynamic_cast<StarterInstrumentPlugin*>(mixedPtr.get());

        if (plain == nullptr || mixed == nullptr)
            return 0.0;

        plain->setPreset(2);
        mixed->setPreset(2);
        setParameter(*mixedPtr, "layerBMode", 1.0f); // Sine
        setParameter(*mixedPtr, "layerBMix", 100.0f);

        const te::PluginInitialisationInfo info {
            te::TimePosition::fromSeconds(0.0), static_cast<double>(kLayerRate), kLayerBlock
        };
        plainPtr->baseClassInitialise(info);
        mixedPtr->baseClassInitialise(info);

        juce::AudioBuffer<float> plainBuffer(2, kLayerBlock);
        juce::AudioBuffer<float> mixedBuffer(2, kLayerBlock);
        std::vector<float> layerOnly;
        layerOnly.reserve(static_cast<std::size_t>(kLayerBlocks * kLayerBlock));

        for (int block = 0; block < kLayerBlocks; ++block) {
            plainBuffer.clear();
            mixedBuffer.clear();

            te::MidiMessageArray plainMidi;
            te::MidiMessageArray mixedMidi;

            if (block == 0) {
                plainMidi.addMidiMessage(juce::MidiMessage::noteOn(1, midiNote,
                                                                  static_cast<juce::uint8>(100)), 0.0, {});
                mixedMidi.addMidiMessage(juce::MidiMessage::noteOn(1, midiNote,
                                                                  static_cast<juce::uint8>(100)), 0.0, {});
            }

            const auto start = static_cast<double>(block * kLayerBlock) / static_cast<double>(kLayerRate);
            const te::TimeRange range(te::TimePosition::fromSeconds(start),
                                      te::TimePosition::fromSeconds(start
                                                                    + static_cast<double>(kLayerBlock)
                                                                          / static_cast<double>(kLayerRate)));
            te::PluginRenderContext plainContext(&plainBuffer, 0, kLayerBlock, &plainMidi, 0.0, range,
                                                 true, false, false, false);
            te::PluginRenderContext mixedContext(&mixedBuffer, 0, kLayerBlock, &mixedMidi, 0.0, range,
                                                 true, false, false, false);
            plainPtr->applyToBuffer(plainContext);
            mixedPtr->applyToBuffer(mixedContext);

            for (int i = 0; i < kLayerBlock; ++i)
                layerOnly.push_back(mixedBuffer.getSample(0, i) - plainBuffer.getSample(0, i));
        }

        plainPtr->baseClassDeinitialise();
        mixedPtr->baseClassDeinitialise();
        plainPtr->deleteFromParent();
        mixedPtr->deleteFromParent();

        int crossings = 0;
        for (std::size_t i = 1; i < layerOnly.size(); ++i)
            if (layerOnly[i - 1] <= 0.0f && layerOnly[i] > 0.0f)
                ++crossings;

        const double seconds = static_cast<double>(layerOnly.size()) / static_cast<double>(kLayerRate);
        return seconds > 0.0 ? static_cast<double>(crossings) / seconds : 0.0;
    };

    const double hz48 = measureLayerBHz(48);
    const double hz60 = measureLayerBHz(60);
    const bool octaveApart = hz48 > 100.0 && hz48 < 170.0
                             && hz60 > 220.0 && hz60 < 300.0
                             && hz60 > hz48 * 1.8;

    bool clearedFlag = false;
    bool started = false;
    if (sfz != juce::File()) {
        auto loadPtr = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(loadPtr.get());
        started = starter != nullptr && starter->loadSfzFileAsync(sfz, {});
        if (starter != nullptr) {
            starter->clearSfz();
            juce::Thread::sleep(300);
            clearedFlag = !starter->isBankLoading();
        }
        loadPtr->deleteFromParent();
    }

    std::cout << "PerfDsp: layer B frequency at MIDI 48: " << hz48 << " Hz, at MIDI 60: "
              << hz60 << " Hz, clearing a running SFZ cleared the flag: "
              << (clearedFlag ? "yes" : "no") << "\n";
    std::cout.flush();

    check("2H-B02 Layer B at octave 0 follows the note and a cleared load stops loading",
          octaveApart && started && clearedFlag);

    folder.deleteRecursively();
}

// 2H-B10: the limiter meter reports deep reductions, the EQ analyzer stays off until a view
// asks for it, and StudioDrive hoists the bitcrush pow out of the sample loop.
void testB10MeterAnalyzerAndPow(te::Edit& edit, const CheckFn& check)
{
    // (1) Master limiter meter: a huge transient needs more than the old 60 dB clamp.
    float meterGr = 0.0f;
    {
        auto limiterPtr = createPlugin(edit, MasterLimiterPlugin::xmlTypeName);
        auto* limiter = dynamic_cast<MasterLimiterPlugin*>(limiterPtr.get());
        if (limiter != nullptr) {
            limiter->setCeilingDb(-1.0f);
            limiter->setLookaheadMs(1.0f);
            limiter->setReleaseMs(10.0f);
            limiterPtr->baseClassInitialise(kInitInfo);

            juce::AudioBuffer<float> buffer(2, kBlockSize);
            for (int i = 0; i < kBlockSize; ++i) {
                const float value = (i == 0) ? 20000.0f : 0.00001f;
                buffer.setSample(0, i, value);
                buffer.setSample(1, i, value);
            }
            renderBlock(*limiterPtr, buffer, nullptr, 0);
            // The meter reports the block that carried the transient; later blocks are
            // silent and would overwrite it with 0 dB.
            meterGr = limiter->getGainReductionDb();

            for (int block = 1; block < 6; ++block) {
                for (int i = 0; i < kBlockSize; ++i) {
                    buffer.setSample(0, i, 0.00001f);
                    buffer.setSample(1, i, 0.00001f);
                }
                renderBlock(*limiterPtr, buffer, nullptr, block * kBlockSize);
            }
            limiterPtr->baseClassDeinitialise();
            limiterPtr->deleteFromParent();
        }
    }

    std::cout << "PerfDsp: limiter meter for a 20000 peak: " << meterGr << " dB (target over 80)\n";
    std::cout.flush();
    check("2H-B10 the master limiter meter reports more than 80 dB of gain reduction", meterGr > 80.0f);

    // (2) The EQ analyzer ring is off until a view enables it.
    bool analyzerDefaultOff = false;
    {
        auto eqPtr = createPlugin(edit, ChannelEqPlugin::xmlTypeName);
        if (auto* eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get()))
            analyzerDefaultOff = ! eq->isAnalyzerActive();
        if (eqPtr != nullptr)
            eqPtr->deleteFromParent();
    }
    check("2H-B10 the EQ analyzer ring is off until a view enables it", analyzerDefaultOff);

    // (3) StudioDrive bitcrush takes one pow per block, not one per sample.
    std::uint64_t crushPows = 0;
    {
        auto drivePtr = createPlugin(edit, StudioDrivePlugin::xmlTypeName);
        if (drivePtr != nullptr) {
            setParameter(*drivePtr, "mode", 3.0f); // Bitcrush
            setParameter(*drivePtr, "drive", 100.0f);
            drivePtr->baseClassInitialise(kInitInfo);

            juce::AudioBuffer<float> buffer(2, kBlockSize);
            fillSine(buffer, 220.0f, 0.5f);
            dspOpCounters().reset();
            renderBlock(*drivePtr, buffer, nullptr, 0);
            crushPows = dspOpCounters().powCalls.load(std::memory_order_relaxed);

            drivePtr->baseClassDeinitialise();
            drivePtr->deleteFromParent();
        }
    }

    std::cout << "PerfDsp: StudioDrive bitcrush pow calls in one block: " << crushPows
              << " (limit 2)\n";
    std::cout.flush();
    check("2H-B10 StudioDrive hoists the bitcrush pow out of the sample loop",
          crushPows > 0u && crushPows <= 2u);

    // (4) The synth dynamic cutoff skips its pow when the modulation octaves are zero.
    std::uint64_t dynPows = 0;
    std::uint64_t activePows = 0;
    {
        auto synthPtr = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(synthPtr.get());
        if (starter != nullptr) {
            starter->setPreset(2);
            setParameter(*synthPtr, "cutoffHz", 800.0f);
            setParameter(*synthPtr, "lfoTarget", 0.0f);
            setParameter(*synthPtr, "lfoDepth", 0.0f);
            setParameter(*synthPtr, "filterEnv", 0.0f);
            synthPtr->baseClassInitialise(kInitInfo);

            juce::AudioBuffer<float> buffer(2, kBlockSize);
            te::MidiMessageArray note;
            note.addMidiMessage(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0.0, {});
            renderBlock(*synthPtr, buffer, &note, 0);

            dspOpCounters().reset();
            buffer.clear();
            te::MidiMessageArray none;
            renderBlock(*synthPtr, buffer, &none, kBlockSize);
            dynPows = dspOpCounters().powCalls.load(std::memory_order_relaxed);

            // A modulated cutoff still takes the pow; the counter proves it is real.
            setParameter(*synthPtr, "lfoDepth", 50.0f);
            dspOpCounters().reset();
            buffer.clear();
            renderBlock(*synthPtr, buffer, &none, 2 * kBlockSize);
            activePows = dspOpCounters().powCalls.load(std::memory_order_relaxed);

            synthPtr->baseClassDeinitialise();
            synthPtr->deleteFromParent();
        }
    }

    std::cout << "PerfDsp: synth pow calls with a static cutoff: " << dynPows
              << ", with a modulated cutoff: " << activePows << "\n";
    std::cout.flush();
    check("2H-B10 the synth dynamic cutoff skips its pow at zero modulation",
          dynPows == 0u && activePows > 0u);
}

// P1 DSP fast-path null & contract checks:
// D-03 (ChannelEq flat skip), D-17 (UtilityTuner reader gate), D-09 (tremolo LFO gate),
// MasterLimiter true-peak L1 unity skip + clamp, and StudioReverb per-sample cutoff/mod smoothing.
void testP1DspSkipsAndNulls(te::Edit& edit, const CheckFn& check)
{
    // D-03: flat default ChannelEq outputs bit-identical samples.
    {
        auto eqPtr = createPlugin(edit, ChannelEqPlugin::xmlTypeName);
        float maxDiff = -1.0f;
        if (eqPtr != nullptr) {
            eqPtr->baseClassInitialise(kInitInfo);
            const auto orig = makeSine(kBlockSize, 440.0f, 0.5f);
            juce::AudioBuffer<float> buf(orig);
            renderBlock(*eqPtr, buf, nullptr, 0);
            maxDiff = 0.0f;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < kBlockSize; ++i)
                    maxDiff = std::max(maxDiff, std::abs(buf.getSample(ch, i) - orig.getSample(ch, i)));
            eqPtr->baseClassDeinitialise();
            eqPtr->deleteFromParent();
        }
        check("P1 D-03 ChannelEq flat identity block is bit-identical (maxDiff="
                  + juce::String(maxDiff, 6) + ")",
              maxDiff == 0.0f);
    }

    // D-17: UtilityTuner skips pitchRing writes when 0 readers active, and tracks when acquired.
    {
        auto tunerPtr = createPlugin(edit, UtilityTunerPlugin::xmlTypeName);
        auto* tuner = dynamic_cast<UtilityTunerPlugin*>(tunerPtr.get());
        bool ok = false;
        if (tuner != nullptr) {
            tuner->baseClassInitialise(kInitInfo);
            auto fillContinuousSine = [](juce::AudioBuffer<float>& buffer, std::int64_t startSample) {
                const double inc = juce::MathConstants<double>::twoPi * 440.0 / kSampleRate;
                for (int i = 0; i < kBlockSize; ++i) {
                    const float s = static_cast<float>(0.5 * std::sin(inc * static_cast<double>(startSample + i)));
                    buffer.setSample(0, i, s);
                    buffer.setSample(1, i, s);
                }
            };
            juce::AudioBuffer<float> sine(2, kBlockSize);
            for (int b = 0; b < 8; ++b) {
                const auto first = static_cast<std::int64_t>(b * kBlockSize);
                fillContinuousSine(sine, first);
                renderBlock(*tunerPtr, sine, nullptr, first);
            }
            const auto idleWrites = tuner->getPitchWritePosForTest();

            tuner->acquireTunerReader();
            const bool activeDuringRead = tuner->isTunerActive();
            for (int b = 0; b < 16; ++b) {
                const auto first = static_cast<std::int64_t>((8 + b) * kBlockSize);
                fillContinuousSine(sine, first);
                renderBlock(*tunerPtr, sine, nullptr, first);
            }
            const auto activeWrites = tuner->getPitchWritePosForTest();
            const auto reading = tuner->getTunerReading();
            tuner->releaseTunerReader();
            const bool inactiveAfterRelease = ! tuner->isTunerActive();

            tuner->baseClassDeinitialise();
            tuner->deleteFromParent();

            ok = idleWrites == 0u && activeDuringRead && activeWrites > 0u
                 && reading.valid && std::abs(reading.freqHz - 440.0f) < 1.5f
                 && inactiveAfterRelease;
        }
        check("P1 D-17 UtilityTuner reader gate skips inactive writes and tracks 440 Hz", ok);
    }

    // D-09: StarterInstrument non-tremolo preset runs cleanly and wurliReed modulates with modWheel.
    {
        auto synthPtr = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(synthPtr.get());
        bool ok = false;
        if (starter != nullptr) {
            starter->setPreset(1); // acousticKeys
            setParameter(*synthPtr, "lfoDepth", 0.0f);
            setParameter(*synthPtr, "lfoTarget", 0.0f);
            synthPtr->baseClassInitialise(kInitInfo);
            juce::AudioBuffer<float> buf(2, kBlockSize);
            buf.clear();
            te::MidiMessageArray midi;
            midi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0.0, {});
            renderBlock(*synthPtr, buf, &midi, 0);
            const float acousticMag = buf.getMagnitude(0, 0, kBlockSize);
            synthPtr->baseClassDeinitialise();

            starter->setPreset(5); // wurliReed
            synthPtr->baseClassInitialise(kInitInfo);
            te::MidiMessageArray modMidi;
            modMidi.addMidiMessage(juce::MidiMessage::controllerEvent(1, 1, 127), 0.0, {});
            modMidi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0.0, {});
            buf.clear();
            renderBlock(*synthPtr, buf, &modMidi, 0);
            const float wurliMag = buf.getMagnitude(0, 0, kBlockSize);
            synthPtr->baseClassDeinitialise();
            synthPtr->deleteFromParent();
            ok = acousticMag > 0.05f && wurliMag > 0.05f;
        }
        check("P1 D-09 StarterInstrument tremolo gate renders acousticKeys and wurliReed", ok);
    }

    // MasterLimiter true-peak L1 window bound: quiet signal passes untouched; hot signal still clamps.
    {
        auto limPtr = createPlugin(edit, MasterLimiterPlugin::xmlTypeName);
        auto* lim = dynamic_cast<MasterLimiterPlugin*>(limPtr.get());
        bool quietUnityOk = false;
        bool hotClampOk = false;
        if (lim != nullptr) {
            lim->setCeilingDb(-1.0f);
            lim->setLookaheadMs(2.0f);
            lim->setReleaseMs(80.0f);
            limPtr->baseClassInitialise(kInitInfo);

            const int latencySamples = juce::roundToInt(lim->getLatencySeconds() * kSampleRate);
            const int totalSamples = 4 * kBlockSize;
            const auto inputAll = makeSine(totalSamples, 220.0f, 0.25f); // -12 dBFS << -1 dBFS
            juce::AudioBuffer<float> outAll(2, totalSamples);
            for (int b = 0; b < 4; ++b) {
                juce::AudioBuffer<float> blk(2, kBlockSize);
                for (int ch = 0; ch < 2; ++ch)
                    blk.copyFrom(ch, 0, inputAll, ch, b * kBlockSize, kBlockSize);
                renderBlock(*limPtr, blk, nullptr, static_cast<std::int64_t>(b * kBlockSize));
                for (int ch = 0; ch < 2; ++ch)
                    outAll.copyFrom(ch, b * kBlockSize, blk, ch, 0, kBlockSize);
            }
            float maxDiff = 0.0f;
            for (int i = latencySamples + kBlockSize; i < totalSamples; ++i)
                for (int ch = 0; ch < 2; ++ch)
                    maxDiff = std::max(maxDiff, std::abs(outAll.getSample(ch, i) - inputAll.getSample(ch, i - latencySamples)));
            quietUnityOk = (maxDiff == 0.0f) && (lim->getGainReductionDb() == 0.0f);

            lim->setCeilingDb(-6.0f);
            float hotPeak = 0.0f;
            for (int b = 0; b < 4; ++b) {
                auto hot = makeSine(kBlockSize, 220.0f, 0.99f);
                renderBlock(*limPtr, hot, nullptr, static_cast<std::int64_t>((4 + b) * kBlockSize));
                if (b >= 2)
                    hotPeak = std::max(hotPeak, MasterLimiterPlugin::estimateTruePeak4x(
                                                    hot.getReadPointer(0), hot.getReadPointer(1), kBlockSize));
            }
            const float limitLin = juce::Decibels::decibelsToGain(-5.9f);
            hotClampOk = hotPeak > 0.1f && hotPeak <= limitLin;

            limPtr->baseClassDeinitialise();
            limPtr->deleteFromParent();
        }
        check("P1 MasterLimiter L1 skip exact unity below ceiling and still clamps above", quietUnityOk && hotClampOk);
    }

    // StudioReverb per-sample cutoff & modDepth smoothing (spec §3): step changes stay smooth.
    {
        auto revPtr = createPlugin(edit, StudioReverbPlugin::xmlTypeName);
        bool smoothOk = false;
        if (revPtr != nullptr) {
            setParameter(*revPtr, "mode", 0.0f);
            setParameter(*revPtr, "wetPct", 60.0f);
            setParameter(*revPtr, "dryPct", 40.0f);
            setParameter(*revPtr, "dampingHz", 1500.0f);
            setParameter(*revPtr, "lowCutHz", 40.0f);
            setParameter(*revPtr, "highCutHz", 4000.0f);
            setParameter(*revPtr, "modDepth", 5.0f);
            revPtr->baseClassInitialise(kInitInfo);

            auto blk0 = makeSine(kBlockSize, 220.0f, 0.25f);
            renderBlock(*revPtr, blk0, nullptr, 0);

            setParameter(*revPtr, "dampingHz", 14000.0f);
            setParameter(*revPtr, "lowCutHz", 400.0f);
            setParameter(*revPtr, "highCutHz", 16000.0f);
            setParameter(*revPtr, "modDepth", 90.0f);

            auto blk1 = makeSine(kBlockSize, 220.0f, 0.25f);
            renderBlock(*revPtr, blk1, nullptr, kBlockSize);

            float maxJump = 0.0f;
            bool finite = true;
            for (int ch = 0; ch < 2; ++ch) {
                float prev = blk0.getSample(ch, kBlockSize - 1);
                for (int i = 0; i < kBlockSize; ++i) {
                    const float cur = blk1.getSample(ch, i);
                    if (! std::isfinite(cur))
                        finite = false;
                    maxJump = std::max(maxJump, std::abs(cur - prev));
                    prev = cur;
                }
            }
            revPtr->baseClassDeinitialise();
            revPtr->deleteFromParent();
            smoothOk = finite && maxJump < 0.25f;
        }
        check("P1 StudioReverb per-sample damping/cut/mod smoothing has no step clicks", smoothOk);
    }
}

} // namespace

void runPerfDspSelfTests(AudioSession& session, const CheckFn& check)
{
    KANTUS_ZONE("PerfDsp self-test");
    KANTUS_FRAME_MARK();

    check("Z4 profiling macros compile out in the default build", true);

    auto& edit = session.getEdit();
    testSynthPowCallsPerBlock(edit, check);
    testSynthFilterTanCalls(edit, check);
    testSynthDriveTanhCalls(edit, check);
    testSynthLfoSineSkipped(edit, check);

    // D-04: master limiter sliding minimum, meter update and audio-thread allocation.
    testLimiterSlidingWindowAndMeter(edit, check);
    testLimiterProcessAllocatesNothing(edit, check);

    // 2H-B10: deep limiter meter, analyzer default, pow hoists.
    testB10MeterAnalyzerAndPow(edit, check);

    // D-05: P08 tolerance against the legacy per-sample dB path.
    testDynamicsToleranceAgainstLegacyPath(edit, check);
    testDynamicsQuietBlockSkipsLog10(edit, check);

    // D-08: process-wide decoded bank cache.
    testDecodedBankCacheSharing(edit, check);

    // 2H-B02: Layer B at the default octave and a cleared running SFZ load.
    testLayerBFrequencyAndClearedLoad(edit, check);

    // P1 fast-path skips and StudioReverb smoothing.
    testP1DspSkipsAndNulls(edit, check);
}

} // namespace kantus::tests
