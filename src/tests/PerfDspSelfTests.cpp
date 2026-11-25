#include "tests/PerfDspSelfTests.h"

#include "dsp/MasterLimiterProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/Profiling.h"
#include "tests/RtAllocationProbe.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>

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
        check("PerfDsp_Limiter_MinScanRemoved", false);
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
              << " sample block: " << scanSteps << " (limit 0), meter log10 calls: "
              << logCalls << " (limit 1)\n";
    std::cout.flush();

    check("PerfDsp_Limiter_MinScanRemoved", scanSteps == 0u);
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
}

} // namespace kantus::tests
