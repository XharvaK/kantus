#include "tests/PerfDspSelfTests.h"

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

} // namespace

void runPerfDspSelfTests(AudioSession& session, const CheckFn& check)
{
    KANTUS_ZONE("PerfDsp self-test");
    KANTUS_FRAME_MARK();

    check("Z4 profiling macros compile out in the default build", true);

    auto& edit = session.getEdit();
    testSynthPowCallsPerBlock(edit, check);
}

} // namespace kantus::tests
