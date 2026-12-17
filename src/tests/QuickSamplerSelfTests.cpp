#include "tests/QuickSamplerSelfTests.h"

#include "tests/M2SelfTests.h"

#include "dsp/QuickSamplerPlugin.h"
#include "engine/AppPaths.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kTestSampleRate = 48000.0;

/** The self-test suite runs without opening an audio device. */
class HeadlessEngineBehaviour final : public te::EngineBehaviour {
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

/**
    Borrows the running application engine when there is one (the self-test
    always constructs AudioSession first) and otherwise builds a headless engine
    of its own. Only the tests' own Edit is created; no device is opened.
*/
class QuickSamplerFixture {
public:
    QuickSamplerFixture()
    {
        if (auto* existingEngine = te::Engine::getEngines().getFirst()) {
            edit = te::Edit::createSingleTrackEdit(*existingEngine);
        } else {
            engine = std::make_unique<te::Engine>(AppPaths::createPropertyStorage("KantusQuickSamplerSelfTest"),
                                                  nullptr,
                                                  std::make_unique<HeadlessEngineBehaviour>());
            edit = te::Edit::createSingleTrackEdit(*engine);
        }
    }

    QuickSamplerFixture(const QuickSamplerFixture&) = delete;
    QuickSamplerFixture& operator=(const QuickSamplerFixture&) = delete;

    te::Edit& getEdit() { return *edit; }

private:
    std::unique_ptr<te::Engine> engine;
    std::unique_ptr<te::Edit> edit;
};

/** Constructs the plugin directly with a PluginCreationInfo and initialises it. */
class QuickSamplerUnderTest {
public:
    explicit QuickSamplerUnderTest(te::Edit& edit)
        : plugin(std::make_unique<QuickSamplerPlugin>(te::PluginCreationInfo { edit, state, true }))
    {
        plugin->baseClassInitialise(initInfo);
    }

    ~QuickSamplerUnderTest()
    {
        if (plugin != nullptr)
            plugin->baseClassDeinitialise();
    }

    QuickSamplerUnderTest(const QuickSamplerUnderTest&) = delete;
    QuickSamplerUnderTest& operator=(const QuickSamplerUnderTest&) = delete;

    QuickSamplerPlugin& get() { return *plugin; }
    QuickSamplerPlugin* operator->() { return plugin.get(); }

    juce::ValueTree state { QuickSamplerPlugin::create() };
    std::unique_ptr<QuickSamplerPlugin> plugin;
    const te::PluginInitialisationInfo initInfo {
        te::TimePosition::fromSeconds(0.0), kTestSampleRate, 512
    };
};

void renderBlock(QuickSamplerPlugin& plugin,
                 int numSamples,
                 const std::vector<juce::MidiMessage>& messages,
                 juce::AudioBuffer<float>& output)
{
    output.setSize(2, numSamples);
    output.clear();

    te::MidiMessageArray midi;
    for (const auto& message : messages)
        midi.addMidiMessage(message, 0.0, {});

    const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                              te::TimePosition::fromSeconds(static_cast<double>(numSamples)
                                                            / kTestSampleRate));

    te::PluginRenderContext context(&output, 0, numSamples, &midi, 0.0,
                                    range, true, false, false, false);
    plugin.applyToBuffer(context);
}

bool bufferIsFinite(const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            if (!std::isfinite(buffer.getSample(channel, i)))
                return false;

    return true;
}

float maximumAbs(const juce::AudioBuffer<float>& buffer)
{
    float maximum = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        maximum = juce::jmax(maximum, buffer.getMagnitude(channel, 0, buffer.getNumSamples()));

    return maximum;
}

juce::AudioBuffer<float> makeSine(int numFrames, double sampleRate, float frequency, float amplitude)
{
    juce::AudioBuffer<float> buffer(2, numFrames);
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numFrames; ++i) {
        const float value = amplitude
                            * static_cast<float>(std::sin(twoPi * static_cast<double>(frequency)
                                                          * static_cast<double>(i) / sampleRate));
        buffer.setSample(0, i, value);
        buffer.setSample(1, i, value);
    }

    return buffer;
}

void fillSine(juce::AudioBuffer<float>& buffer,
              int start,
              int numFrames,
              float frequency,
              float amplitude)
{
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numFrames; ++i) {
        const float value = amplitude
                            * static_cast<float>(std::sin(twoPi * static_cast<double>(frequency)
                                                          * static_cast<double>(i) / kTestSampleRate));
        buffer.setSample(0, start + i, value);
        buffer.setSample(1, start + i, value);
    }
}

} // namespace

//==============================================================================
void runQuickSamplerSelfTests(const CheckFn& check)
{
    QuickSamplerFixture fixture;

    // A 1 kHz stereo sample, note on at the root, first block is audible.
    {
        QuickSamplerUnderTest test(fixture.getEdit());
        test->setSampleForTest(makeSine(48000, kTestSampleRate, 1000.0f, 0.5f), kTestSampleRate, 60);

        juce::AudioBuffer<float> output;
        renderBlock(*test.plugin, 256, { juce::MidiMessage::noteOn(1, 60, 0.8f) }, output);

        check("QuickSampler_LoadsSampleAndPlaysNote",
              bufferIsFinite(output) && maximumAbs(output) > 1.0e-4f);
    }

    // One Shot ignores note off and keeps playing to the end of the sample.
    {
        QuickSamplerUnderTest test(fixture.getEdit());
        test->setSampleForTest(makeSine(96000, kTestSampleRate, 440.0f, 0.4f), kTestSampleRate, 60);
        test->setPlayMode(static_cast<int>(QuickSamplerPlugin::PlayMode::oneShot));

        juce::AudioBuffer<float> firstBlock;
        renderBlock(*test.plugin, 128, { juce::MidiMessage::noteOn(1, 60, 0.8f) }, firstBlock);

        juce::AudioBuffer<float> afterNoteOff;
        renderBlock(*test.plugin, 128, { juce::MidiMessage::noteOff(1, 60) }, afterNoteOff);

        check("QuickSampler_OneShotIgnoresNoteOff",
              bufferIsFinite(afterNoteOff) && maximumAbs(afterNoteOff) > 1.0e-4f);
    }

    // Audit32 5.2: All Sound Off silences a one-shot voice within 2 ms.
    {
        QuickSamplerUnderTest test(fixture.getEdit());
        test->setSampleForTest(makeSine(96000, kTestSampleRate, 440.0f, 0.5f), kTestSampleRate, 60);
        test->setPlayMode(static_cast<int>(QuickSamplerPlugin::PlayMode::oneShot));

        juce::AudioBuffer<float> playBlock;
        renderBlock(*test.plugin, 512, { juce::MidiMessage::noteOn(1, 60, 0.8f) }, playBlock);

        juce::AudioBuffer<float> chokeBlock;
        renderBlock(*test.plugin, 96, { juce::MidiMessage::allSoundOff(1) }, chokeBlock);

        juce::AudioBuffer<float> after;
        renderBlock(*test.plugin, 96, {}, after);

        check("Audit32 5.2 All Sound Off silences a one-shot voice within 2 ms",
              maximumAbs(after) < 2.0e-3f);
    }

    // Classic mode releases on note off, and the tail disappears.
    {
        QuickSamplerUnderTest test(fixture.getEdit());
        test->setSampleForTest(makeSine(96000, kTestSampleRate, 440.0f, 0.5f), kTestSampleRate, 60);
        test->setPlayMode(static_cast<int>(QuickSamplerPlugin::PlayMode::classic));

        if (auto release = test->getAutomatableParameterByID("release"))
            release->setParameter(10.0f, juce::sendNotificationSync);

        juce::AudioBuffer<float> firstBlock;
        renderBlock(*test.plugin, 128, { juce::MidiMessage::noteOn(1, 60, 0.8f) }, firstBlock);

        juce::AudioBuffer<float> releaseBlock;
        renderBlock(*test.plugin, 2000, { juce::MidiMessage::noteOff(1, 60) }, releaseBlock);

        juce::AudioBuffer<float> tailBlock;
        renderBlock(*test.plugin, 4800, {}, tailBlock);

        check("QuickSampler_ClassicReleasesOnNoteOff",
              bufferIsFinite(releaseBlock) && maximumAbs(tailBlock) < 1.0e-4f);
    }

    // Forward loop wraps inside [loopStart, loopEnd): the buffer is silent
    // outside that region, so any later audio proves the wrap happened.
    {
        QuickSamplerUnderTest test(fixture.getEdit());

        juce::AudioBuffer<float> sample(2, 48000);
        sample.clear();
        for (int i = 1000; i < 2000; ++i) {
            sample.setSample(0, i, 0.25f);
            sample.setSample(1, i, 0.25f);
        }

        test->setSampleForTest(sample, kTestSampleRate, 60);
        test->setPlayMode(static_cast<int>(QuickSamplerPlugin::PlayMode::classic));
        test->setLoopMode(static_cast<int>(QuickSamplerPlugin::LoopMode::forward));

        if (auto loopStart = test->getAutomatableParameterByID("loopStart"))
            loopStart->setParameter(1000.0f, juce::sendNotificationSync);
        if (auto loopEnd = test->getAutomatableParameterByID("loopEnd"))
            loopEnd->setParameter(2000.0f, juce::sendNotificationSync);

        juce::AudioBuffer<float> output;
        renderBlock(*test.plugin, 8192, { juce::MidiMessage::noteOn(1, 60, 0.8f) }, output);

        check("QuickSampler_LoopWrapsWithinLoopPoints",
              bufferIsFinite(output) && output.getMagnitude(0, 4000, 1024) > 0.1f);
    }

    // Two transients become two slices; consecutive keys play different regions.
    {
        QuickSamplerUnderTest test(fixture.getEdit());

        juce::AudioBuffer<float> sample(2, 48000);
        sample.clear();
        fillSine(sample, 1000, 1000, 500.0f, 0.15f);   // quiet, short first hit
        fillSine(sample, 20000, 3000, 800.0f, 0.6f);   // loud, long second hit

        test->setSampleForTest(sample, kTestSampleRate, 60);

        const int detected = test->detectTransients(6.0f, 30.0);
        const int secondStart = test->getSliceStartSample(1);

        test->setPlayMode(static_cast<int>(QuickSamplerPlugin::PlayMode::slice));

        juce::AudioBuffer<float> rootKeyOutput;
        renderBlock(*test.plugin, 4096, { juce::MidiMessage::noteOn(1, 60, 0.8f) }, rootKeyOutput);

        test->midiPanic();

        juce::AudioBuffer<float> nextKeyOutput;
        renderBlock(*test.plugin, 4096, { juce::MidiMessage::noteOn(1, 61, 0.8f) }, nextKeyOutput);

        const float rootKeyPeak = maximumAbs(rootKeyOutput);
        const float nextKeyPeak = maximumAbs(nextKeyOutput);

        check("QuickSampler_SliceMapsZonesAcrossKeys",
              detected == 2
                  && secondStart >= 19000
                  && secondStart <= 21000
                  && rootKeyPeak > 0.05f
                  && nextKeyPeak > rootKeyPeak * 2.0f);
    }

    // 33 note-ons on 32 voices: finite, bounded, and still 32 voices at most.
    {
        QuickSamplerUnderTest test(fixture.getEdit());
        test->setSampleForTest(makeSine(48000, kTestSampleRate, 1000.0f, 0.5f), kTestSampleRate, 60);

        std::vector<juce::MidiMessage> notes;
        notes.reserve(33);
        for (int i = 0; i < 33; ++i)
            notes.push_back(juce::MidiMessage::noteOn(1, 48 + i, 0.7f));

        juce::AudioBuffer<float> output;
        renderBlock(*test.plugin, 512, notes, output);

        bool bounded = bufferIsFinite(output);

        // The output has no soft clipper since DSP1 (dsp-spec 2: the master limiter is the only safety stage),
        // so the bound is the voice sum: 32 voices plus the stolen one fading in a spare, each at most the
        // 0.5 sample peak.
        const float sumBound = static_cast<float>(QuickSamplerPlugin::kMaxVoices + 1) * 0.5f;
        for (int channel = 0; channel < output.getNumChannels() && bounded; ++channel)
            for (int i = 0; i < output.getNumSamples(); ++i)
                if (std::abs(output.getSample(channel, i)) > sumBound + 1.0e-4f)
                    bounded = false;

        check("QuickSampler_VoiceLimitIs32",
              bounded
                  && maximumAbs(output) > 1.0e-4f
                  && test->getActiveVoiceCount() <= QuickSamplerPlugin::kMaxVoices);
    }

    // A missing file keeps its path, reports sampleMissing and stays silent.
    {
        QuickSamplerUnderTest test(fixture.getEdit());

        const auto missingPath = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                     .getChildFile(juce::String("KantusQuickSamplerMissing_")
                                                   + juce::String(juce::Time::currentTimeMillis())
                                                   + ".wav");

        const bool loaded = test->loadSampleFile(missingPath);

        juce::AudioBuffer<float> output;
        renderBlock(*test.plugin, 512, { juce::MidiMessage::noteOn(1, 60, 0.9f) }, output);

        const bool stateKept = test.state.getProperty(juce::Identifier("samplePath")).toString()
                                   == missingPath.getFullPathName()
                               && static_cast<bool>(test.state.getProperty(juce::Identifier("sampleMissing")));

        check("QuickSampler_MissingSampleStaysSilent",
              !loaded
                  && bufferIsFinite(output)
                  && maximumAbs(output) < 1.0e-6f
                  && test->isSampleMissing()
                  && test->getSamplePath() == missingPath.getFullPathName()
                  && stateKept);
    }
}

} // namespace kantus::tests
