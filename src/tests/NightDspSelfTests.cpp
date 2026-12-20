#include "tests/NightDspSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/KitPadSourcePlugin.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/MidiFxPlugins.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "engine/AppPaths.h"
#include "engine/AudioSession.h"
#include "engine/BankCache.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>
#include <tracktion_engine/testing/tracktion_EnginePlayer.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kSampleRate = 48000.0;
constexpr int kBlockSize = 512;
constexpr int kMiddleC = 60;

const te::PluginInitialisationInfo kInitInfo {
    te::TimePosition::fromSeconds(0.0), kSampleRate, kBlockSize
};

void setParameter(te::Plugin& plugin, const char* parameterID, float value)
{
    if (auto parameter = plugin.getAutomatableParameterByID(parameterID))
        parameter->setParameter(value, juce::sendNotificationSync);
}

te::Plugin::Ptr createPlugin(te::Edit& edit, const char* xmlTypeName)
{
    return edit.getPluginCache().createNewPlugin(xmlTypeName, {});
}

void renderMidiBlock(te::Plugin& plugin, te::MidiMessageArray& midi, int numSamples, double startSeconds)
{
    juce::AudioBuffer<float> audio(2, numSamples);
    audio.clear();
    const te::TimeRange range(te::TimePosition::fromSeconds(startSeconds),
                              te::TimePosition::fromSeconds(startSeconds
                                                            + static_cast<double>(numSamples) / kSampleRate));
    te::PluginRenderContext context(&audio, 0, numSamples, &midi, 0.0, range,
                                    true, false, false, false);
    plugin.applyToBuffer(context);
}

class QuickSamplerUnderTest {
public:
    explicit QuickSamplerUnderTest(te::Edit& editToUse,
                                   juce::ValueTree initialState = QuickSamplerPlugin::create())
        : state(std::move(initialState)),
          plugin(std::make_unique<QuickSamplerPlugin>(te::PluginCreationInfo { editToUse, state, true }))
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

    juce::ValueTree state;
    std::unique_ptr<QuickSamplerPlugin> plugin;
    const te::PluginInitialisationInfo initInfo {
        te::TimePosition::fromSeconds(0.0), kSampleRate, kBlockSize
    };
};

struct FixedDelayLatencyPlugin final : public te::Plugin {
    static constexpr int kDelaySamples = 960; // 20 ms at 48 kHz
    static constexpr const char* xmlTypeName = "kantusTestFixedDelayLatency";

    explicit FixedDelayLatencyPlugin(te::PluginCreationInfo info) : te::Plugin(info) {}
    static const char* getPluginName() noexcept { return "Test Fixed Delay"; }
    static juce::String getPluginTypeName() { return xmlTypeName; }
    juce::String getName() const override { return "Test Fixed Delay"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "DelayTest"; }
    juce::String getVendor() override { return "KantusTest"; }
    juce::String getSelectableDescription() override { return "Test Fixed Delay"; }
    int getNumOutputChannelsGivenInputs(int n) override { return juce::jlimit(1, 2, n); }
    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    bool canProcessBypassedInternally() const noexcept override { return true; }
    double getLatencySeconds() override { return static_cast<double>(kDelaySamples) / 48000.0; }

    void initialise(const te::PluginInitialisationInfo&) override
    {
        for (auto& ch : delayLine)
            ch.assign(static_cast<std::size_t>(kDelaySamples), 0.0f);
        writePos = 0;
    }
    void deinitialise() override {}
    void reset() override
    {
        for (auto& ch : delayLine)
            std::fill(ch.begin(), ch.end(), 0.0f);
        writePos = 0;
    }
    void applyToBuffer(const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0)
            return;
        const int numCh = std::min(fc.destBuffer->getNumChannels(), 2);
        for (int i = 0; i < fc.bufferNumSamples; ++i) {
            const int s = fc.bufferStartSample + i;
            for (int ch = 0; ch < numCh; ++ch) {
                const float in = fc.destBuffer->getSample(ch, s);
                const float delayed = delayLine[static_cast<std::size_t>(ch)][static_cast<std::size_t>(writePos)];
                delayLine[static_cast<std::size_t>(ch)][static_cast<std::size_t>(writePos)] = in;
                fc.destBuffer->setSample(ch, s, delayed);
            }
            writePos = (writePos + 1) % kDelaySamples;
        }
    }
    void flushPluginStateToValueTree() override {}
    void restorePluginStateFromValueTree(const juce::ValueTree&) override {}

    std::array<std::vector<float>, 2> delayLine;
    int writePos = 0;
};

struct ImpulseSourceTestPlugin final : public te::Plugin {
    static constexpr const char* xmlTypeName = "kantusTestImpulseSource";

    explicit ImpulseSourceTestPlugin(te::PluginCreationInfo info) : te::Plugin(info) {}
    static const char* getPluginName() noexcept { return "Test Impulse Source"; }
    static juce::String getPluginTypeName() { return xmlTypeName; }
    juce::String getName() const override { return "Test Impulse Source"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "ImpTest"; }
    juce::String getVendor() override { return "KantusTest"; }
    juce::String getSelectableDescription() override { return "Test Impulse Source"; }
    int getNumOutputChannelsGivenInputs(int n) override { return juce::jlimit(1, 2, n); }
    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    bool producesAudioWhenNoAudioInput() override { return true; }

    void initialise(const te::PluginInitialisationInfo&) override {}
    void deinitialise() override {}
    void reset() override {}
    void applyToBuffer(const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0)
            return;
        const juce::int64 startSampleIdx = te::toSamples(fc.editTime.getStart(), 48000.0);
        constexpr juce::int64 kImpulseSample = 100;
        const juce::int64 rel = kImpulseSample - startSampleIdx;
        if (rel >= 0 && rel < fc.bufferNumSamples) {
            const int numCh = std::min(fc.destBuffer->getNumChannels(), 2);
            for (int ch = 0; ch < numCh; ++ch)
                fc.destBuffer->addSample(ch, fc.bufferStartSample + static_cast<int>(rel), 0.9f);
        }
    }
    void flushPluginStateToValueTree() override {}
    void restorePluginStateFromValueTree(const juce::ValueTree&) override {}
};

void renderSamplerBlock(QuickSamplerPlugin& plugin,
                        int numSamples,
                        te::MidiMessageArray& midi,
                        juce::AudioBuffer<float>& output)
{
    output.setSize(2, numSamples);
    output.clear();

    const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                              te::TimePosition::fromSeconds(static_cast<double>(numSamples) / kSampleRate));
    te::PluginRenderContext context(&output, 0, numSamples, &midi, 0.0, range,
                                    true, false, false, false);
    plugin.applyToBuffer(context);
}

juce::AudioBuffer<float> makeConstantBuffer(int numFrames, float value)
{
    juce::AudioBuffer<float> buffer(2, numFrames);
    for (int channel = 0; channel < 2; ++channel)
        for (int i = 0; i < numFrames; ++i)
            buffer.setSample(channel, i, value);

    return buffer;
}

void pumpMessages()
{
    for (int i = 0; i < 6; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
}

bool writeTestWav(const juce::File& file, int numSamples)
{
    file.deleteFile();
    auto output = file.createOutputStream();
    if (output == nullptr || ! output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(44100.0)
                             .withNumChannels(1)
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);
    if (writer == nullptr)
        return false;

    juce::AudioBuffer<float> buffer(1, numSamples);
    for (int i = 0; i < numSamples; ++i)
        buffer.setSample(0, i, 0.25f);

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

bool hasNoteOn(const te::MidiMessageArray& midi, int note)
{
    for (const auto& message : midi)
        if (message.isNoteOn(false) && message.getNoteNumber() == note)
            return true;

    return false;
}

bool hasNoteOff(const te::MidiMessageArray& midi, int note)
{
    for (const auto& message : midi)
        if (message.isNoteOff(true) && message.getNoteNumber() == note)
            return true;

    return false;
}

struct P0TestBank {
    int id = 0;
};

using P0TestBankCache = DecodedBankCache<P0TestBank>;

BankCacheKey p0TestBankKey(const char* name)
{
    BankCacheKey key;
    key.canonicalPath = juce::String(name).toLowerCase();
    key.fileSize = 1;
    key.modificationTimeMs = 1;
    key.sf2PresetIndex = -1;
    key.loop = false;
    return key;
}

void storeP0TestBank(P0TestBankCache& cache, const BankCacheKey& key, int id, std::size_t bytes)
{
    auto bank = std::make_shared<P0TestBank>();
    bank->id = id;
    cache.store(key, bank, bytes);
}

juce::File writeToneSfzForNightTest(const juce::File& folder)
{
    folder.createDirectory();
    const auto wav = folder.getChildFile("tone.wav");
    if (! writeTestWav(wav, 11025))
        return {};

    const auto sfz = folder.getChildFile("tone.sfz");
    sfz.replaceWithText("<region> sample=tone.wav pitch_keycenter=60 lokey=0 hikey=127 lovel=1 hivel=127\n");
    return sfz.existsAsFile() ? sfz : juce::File {};
}

} // namespace

void runNightDspSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());

    // A2-01: Ping-Pong reflects at the loop end and moves backward, then forward after the loop start.
    {
        QuickSamplerUnderTest test(*edit);

        juce::AudioBuffer<float> sample(2, 4800);
        for (int channel = 0; channel < 2; ++channel)
            for (int i = 0; i < sample.getNumSamples(); ++i)
                sample.setSample(channel, i, static_cast<float>(i) / 1000.0f);

        test->setSampleForTest(sample, kSampleRate, 60);
        test->setPlayMode(static_cast<int>(QuickSamplerPlugin::PlayMode::classic));
        test->setLoopMode(static_cast<int>(QuickSamplerPlugin::LoopMode::pingPong));
        setParameter(test.get(), "loopStart", 100.0f);
        setParameter(test.get(), "loopEnd", 200.0f);

        te::MidiMessageArray midi;
        midi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, 1.0f), 0.0, {});
        juce::AudioBuffer<float> output;
        renderSamplerBlock(test.get(), 512, midi, output);

        const float afterEndEarly = output.getSample(0, 210);
        const float afterEndLater = output.getSample(0, 250);
        const float afterStartEarly = output.getSample(0, 305);
        const float afterStartLater = output.getSample(0, 330);

        check("A2-01 ping-pong moves backward after the loop end and forward after the loop start",
              afterEndLater < afterEndEarly - 0.02f
                  && afterStartLater > afterStartEarly + 0.01f);
    }

    // A2-03: An all-notes-off block releases latched Arpeggiator notes and the flag reaches the output.
    {
        auto plugin = createPlugin(*edit, KantusArpeggiatorPlugin::xmlTypeName);
        auto* arp = dynamic_cast<KantusArpeggiatorPlugin*>(plugin.get());
        bool ok = false;

        if (arp != nullptr) {
            arp->baseClassInitialise(kInitInfo);
            setParameter(*arp, "mode", 0.0f);
            setParameter(*arp, "rate", 5.0f);          // 1/16
            setParameter(*arp, "octaveRange", 1.0f);
            setParameter(*arp, "gatePct", 50.0f);
            setParameter(*arp, "swingPct", 50.0f);
            setParameter(*arp, "velocityMode", 0.0f);
            setParameter(*arp, "latch", 1.0f);
            arp->reset();

            te::MidiMessageArray first;
            first.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC, static_cast<juce::uint8>(100)),
                                 0.0, {});
            renderMidiBlock(*arp, first, kBlockSize, 0.0);
            const bool played = hasNoteOn(first, kMiddleC);

            te::MidiMessageArray release;
            release.isAllNotesOff = true;
            renderMidiBlock(*arp, release, kBlockSize, static_cast<double>(kBlockSize) / kSampleRate);
            const bool released = hasNoteOff(release, kMiddleC) && release.isAllNotesOff;

            bool noMoreNotes = true;
            for (int block = 2; block < 14; ++block) {
                te::MidiMessageArray later;
                renderMidiBlock(*arp, later, kBlockSize,
                                static_cast<double>(block * kBlockSize) / kSampleRate);
                if (hasNoteOn(later, kMiddleC))
                    noMoreNotes = false;
            }

            ok = played && released && noMoreNotes;
            arp->baseClassDeinitialise();
        }

        check("A2-03 an all-notes-off block releases latched Arpeggiator notes and keeps the flag", ok);
    }

    // A2-04: The second pass of a forward loop does not restart the start fade.
    {
        QuickSamplerUnderTest test(*edit);
        test->setSampleForTest(makeConstantBuffer(4800, 0.5f), kSampleRate, 60);
        test->setPlayMode(static_cast<int>(QuickSamplerPlugin::PlayMode::classic));
        test->setLoopMode(static_cast<int>(QuickSamplerPlugin::LoopMode::forward));
        setParameter(test.get(), "loopStart", 0.0f);
        setParameter(test.get(), "loopEnd", 200.0f);

        te::MidiMessageArray midi;
        midi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, 1.0f), 0.0, {});
        juce::AudioBuffer<float> output;
        renderSamplerBlock(test.get(), 512, midi, output);

        check("A2-04 the second pass of a forward loop does not start from silence",
              output.getSample(0, 200) > 0.2f);
    }

    // A2-09: A sounding pad note survives an unrelated conductor edit at the same playhead position.
    {
        auto kitEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto conductor = kitEdit->insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(*kitEdit), nullptr, true);
        bool built = conductor != nullptr;

        if (built) {
            auto clip = conductor->insertMIDIClip(
                "Kit Notes",
                te::TimeRange(te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(2.0)),
                nullptr);
            built = clip != nullptr;

            if (built) {
                auto& undo = kitEdit->getUndoManager();
                const auto& tempo = kitEdit->tempoSequence;
                const double startBeat = tempo.toBeats(te::TimePosition::fromSeconds(0.0)).inBeats();
                const double endBeat = tempo.toBeats(te::TimePosition::fromSeconds(1.0)).inBeats();
                clip->getSequence().addNote(36,
                                            te::BeatPosition::fromBeats(startBeat),
                                            te::BeatDuration::fromBeats(endBeat - startBeat),
                                            100,
                                            0,
                                            &undo);
            }
        }

        te::Plugin::Ptr plugin;
        KitPadSourcePlugin* kitPad = nullptr;
        if (built) {
            plugin = kitEdit->getPluginCache().createNewPlugin(
                KitPadSourcePlugin::create(conductor->itemID, 36, {}));
            kitPad = dynamic_cast<KitPadSourcePlugin*>(plugin.get());
            built = kitPad != nullptr;
        }

        bool ok = false;
        if (built) {
            kitPad->baseClassInitialise(kInitInfo);
            pumpMessages();

            auto renderBlock = [&](double startSeconds, te::MidiMessageArray& midi) {
                juce::AudioBuffer<float> audio(2, kBlockSize);
                audio.clear();
                const te::TimeRange range(
                    te::TimePosition::fromSeconds(startSeconds),
                    te::TimePosition::fromSeconds(startSeconds
                                                  + static_cast<double>(kBlockSize) / kSampleRate));
                te::PluginRenderContext context(&audio, 0, kBlockSize, &midi, 0.0, range,
                                                true, false, false, false);
                kitPad->applyToBuffer(context);
            };

            te::MidiMessageArray first;
            renderBlock(0.0, first);
            const bool started = hasNoteOn(first, 36);

            te::MidiMessageArray second;
            renderBlock(static_cast<double>(kBlockSize) / kSampleRate, second);
            const bool noEarlyOff = ! hasNoteOff(second, 36);

            // Add a note for another pad while pad 36 is sounding. The snapshot rebuilds at the same position.
            if (auto* clip = dynamic_cast<te::MidiClip*>(conductor->getClips().getFirst())) {
                auto& undo = kitEdit->getUndoManager();
                const auto& tempo = kitEdit->tempoSequence;
                const double startBeat = tempo.toBeats(te::TimePosition::fromSeconds(1.2)).inBeats();
                const double endBeat = tempo.toBeats(te::TimePosition::fromSeconds(1.3)).inBeats();
                clip->getSequence().addNote(38,
                                            te::BeatPosition::fromBeats(startBeat),
                                            te::BeatDuration::fromBeats(endBeat - startBeat),
                                            100,
                                            0,
                                            &undo);
            }
            pumpMessages();

            te::MidiMessageArray third;
            renderBlock(static_cast<double>(2 * kBlockSize) / kSampleRate, third);
            const bool survived = ! hasNoteOff(third, 36);

            ok = started && noEarlyOff && survived;
            kitPad->baseClassDeinitialise();
        }

        check("A2-09 a sounding pad note survives an unrelated conductor edit", ok);
    }

    // A2-10: Voicing Off hold switched to Major while held forwards the note-off on release.
    {
        auto plugin = createPlugin(*edit, KantusChordTriggerPlugin::xmlTypeName);
        auto* chords = dynamic_cast<KantusChordTriggerPlugin*>(plugin.get());
        bool ok = false;

        if (chords != nullptr) {
            chords->baseClassInitialise(kInitInfo);
            setParameter(*chords, "voicing", 0.0f);    // Off
            setParameter(*chords, "strumMs", 0.0f);
            chords->reset();

            te::MidiMessageArray on;
            on.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC, static_cast<juce::uint8>(100)),
                              0.0, {});
            renderMidiBlock(*chords, on, kBlockSize, 0.0);

            setParameter(*chords, "voicing", 1.0f);    // Major

            te::MidiMessageArray off;
            off.addMidiMessage(juce::MidiMessage::noteOff(1, kMiddleC), 0.0, {});
            renderMidiBlock(*chords, off, kBlockSize, static_cast<double>(kBlockSize) / kSampleRate);

            ok = hasNoteOn(on, kMiddleC) && hasNoteOff(off, kMiddleC);
            chords->baseClassDeinitialise();
        }

        check("A2-10 a held note released after voicing changes from off to a chord outputs a note off", ok);
    }

    // A2-15: Six hundred notes in one block keep their sample offsets (well above the old 256 queue).
    {
        QuickSamplerUnderTest test(*edit);
        test->setSampleForTest(makeConstantBuffer(48000, 0.5f), kSampleRate, 60);
        test->setPlayMode(static_cast<int>(QuickSamplerPlugin::PlayMode::classic));

        te::MidiMessageArray midi;
        for (int i = 0; i < 600; ++i) {
            const double offsetSeconds = static_cast<double>(4000 + i * 2) / kSampleRate;
            midi.addMidiMessage(juce::MidiMessage::noteOn(1, 48 + (i % 24), 0.8f), offsetSeconds, {});
        }

        juce::AudioBuffer<float> output;
        renderSamplerBlock(test.get(), 6000, midi, output);

        const float beforeFirst = output.getMagnitude(0, 0, 3900);
        const float atFirst = output.getMagnitude(0, 4050, 200);

        check("A2-15 six hundred notes in one block keep their sample offsets",
              beforeFirst < 1.0e-4f && atFirst > 0.01f);
    }

    // A2-18: A retriggered Note Repeater note keeps its full gate; the stale earlier note-off is removed.
    {
        auto plugin = createPlugin(*edit, KantusNoteRepeaterPlugin::xmlTypeName);
        auto* repeater = dynamic_cast<KantusNoteRepeaterPlugin*>(plugin.get());
        bool ok = false;

        if (repeater != nullptr) {
            constexpr int blockSamples = 4800; // 100 ms at 48 kHz
            repeater->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), kSampleRate, blockSamples });
            setParameter(*repeater, "rate", 0.0f);      // 1/4
            setParameter(*repeater, "repeats", 2.0f);
            setParameter(*repeater, "gate", 50.0f);
            setParameter(*repeater, "decay", 0.0f);
            repeater->reset();

            bool earlyOff = false;
            bool fullGateOff = false;

            for (int block = 0; block < 4; ++block) {
                te::MidiMessageArray midi;

                if (block == 0) {
                    midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC,
                                                                  static_cast<juce::uint8>(100)),
                                        0.0, {});
                } else if (block == 1) {
                    midi.addMidiMessage(juce::MidiMessage::noteOff(1, kMiddleC), 0.0, {});
                    midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC,
                                                                  static_cast<juce::uint8>(100)),
                                        0.0, {});
                }

                renderMidiBlock(*repeater, midi, blockSamples,
                                static_cast<double>(block * blockSamples) / kSampleRate);

                for (const auto& message : midi) {
                    if (! message.isNoteOff(true) || message.getNoteNumber() != kMiddleC)
                        continue;

                    const int absoluteSample = block * blockSamples
                                               + juce::roundToInt(message.getTimeStamp() * kSampleRate);
                    if (absoluteSample < 16000)
                        earlyOff = true;
                    if (absoluteSample >= 16000 && absoluteSample <= 17600)
                        fullGateOff = true;
                }
            }

            ok = ! earlyOff && fullGateOff;
            repeater->baseClassDeinitialise();
        }

        check("A2-18 a retriggered repeat lasts its full gate", ok);
    }

    // A2-21: The async sample loader uses the same ordered, unique slice filtering as the sync loader.
    {
        auto wavFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                           .getChildFile("KantusNightAsyncSlices_"
                                         + juce::String(juce::Time::currentTimeMillis())
                                         + ".wav");
        const bool wrote = writeTestWav(wavFile, 11025); // 0.25 s at 44.1 kHz

        juce::ValueTree state = QuickSamplerPlugin::create();
        state.setProperty(juce::Identifier("samplePath"), wavFile.getFullPathName(), nullptr);
        state.setProperty(juce::Identifier("slices"), juce::String("5000,100,3000"), nullptr);

        QuickSamplerUnderTest test(*edit, state);
        test->waitForPendingLoadForTest();

        const bool ok = wrote && test->hasSample() && ! test->isSampleMissing()
                        && test->getDetectedSliceCount() == 1
                        && test->getSliceStartSample(0) == 5000;
        wavFile.deleteFile();

        check("A2-21 the async sample loader rejects unsorted slice starts", ok);
    }

    // A2-22: Loop interpolation near the loop end reads the loop start, not the sample after the loop.
    {
        QuickSamplerUnderTest test(*edit);
        juce::AudioBuffer<float> sample(2, 4000);
        sample.clear();
        sample.setSample(0, 2000, 1.0f);
        sample.setSample(1, 2000, 1.0f);

        test->setSampleForTest(sample, 12000.0, 60); // 0.25 S&H steps per output sample
        test->setPlayMode(static_cast<int>(QuickSamplerPlugin::PlayMode::classic));
        test->setLoopMode(static_cast<int>(QuickSamplerPlugin::LoopMode::forward));
        setParameter(test.get(), "loopStart", 1000.0f);
        setParameter(test.get(), "loopEnd", 2000.0f);

        te::MidiMessageArray midi;
        midi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, 1.0f), 0.0, {});
        juce::AudioBuffer<float> output;
        renderSamplerBlock(test.get(), 8200, midi, output);

        // Output sample 7999 reads position 1999.75, which must interpolate towards sample 1000 (zero).
        check("A2-22 loop interpolation near the loop end reads the loop start",
              std::abs(output.getSample(0, 7999)) < 1.0e-5f
                  && std::abs(output.getSample(1, 7999)) < 1.0e-5f);
    }

    //==============================================================================
    // Step 1.3: Internal bypass crossfades, constant PDC on normal bypass,
    // Low Latency Mode graph removal + rendered latency drop, and 44.1 kHz limiter exemption.
    //==============================================================================

    // 1. Mid-render bypass toggle has no step larger than the 10 ms crossfade allows.
    {
        auto verifyCrossfadeSmoothness = [](te::Plugin& plugin,
                                            double sampleRate,
                                            float freqHz,
                                            float amplitude) -> bool {
            constexpr int blockSamples = 512;
            const te::PluginInitialisationInfo init { te::TimePosition::fromSeconds(0.0), sampleRate, blockSamples };
            plugin.setEnabled(true);
            plugin.baseClassInitialise(init);

            std::vector<float> outSamples;
            std::vector<float> drySamples;
            outSamples.reserve(blockSamples * 6);
            drySamples.reserve(blockSamples * 6);

            double phase = 0.0;
            const double phaseInc = 2.0 * juce::MathConstants<double>::pi * static_cast<double>(freqHz) / sampleRate;
            const double maxSignalStep = static_cast<double>(amplitude) * phaseInc;
            int timeSamples = 0;

            auto runBlocks = [&](int numBlocks, bool enabledState) {
                plugin.setEnabled(enabledState);
                for (int b = 0; b < numBlocks; ++b) {
                    juce::AudioBuffer<float> buf(2, blockSamples);
                    for (int i = 0; i < blockSamples; ++i) {
                        const float s = amplitude * static_cast<float>(std::sin(phase));
                        phase += phaseInc;
                        buf.setSample(0, i, s);
                        buf.setSample(1, i, s);
                        drySamples.push_back(s);
                    }
                    te::MidiMessageArray midi;
                    const auto editRange = te::TimeRange(
                        te::TimePosition::fromSamples(timeSamples, sampleRate),
                        te::TimePosition::fromSamples(timeSamples + blockSamples, sampleRate));
                    te::PluginRenderContext rc(&buf, 0, blockSamples, &midi, 0.0, editRange, true, false, false, false);
                    plugin.applyToBuffer(rc);
                    for (int i = 0; i < blockSamples; ++i)
                        outSamples.push_back(buf.getSample(0, i));
                    timeSamples += blockSamples;
                }
            };

            runBlocks(2, true);  // settled active (1024 samples)
            runBlocks(2, false); // bypass toggle + 21.3 ms fade out
            runBlocks(2, true);  // re-enable toggle + 21.3 ms fade in

            const int latSamples = std::max(0, juce::roundToInt(plugin.getLatencySeconds() * sampleRate));
            plugin.baseClassDeinitialise();

            if (! plugin.canProcessBypassedInternally() || outSamples.size() != drySamples.size())
                return false;

            // Verify there was a clear wet vs dry difference while active, dry parity after bypass fade,
            // and no click at either toggle boundary (compensated for internal plugin latency).
            float maxDiffActive = 0.0f;
            float maxDiffBypassedSettled = 0.0f;
            float maxBoundaryStep = 0.0f;

            const std::size_t lat = static_cast<std::size_t>(latSamples);
            for (std::size_t i = std::max<std::size_t>(512, lat + 16); i < 1024; ++i)
                maxDiffActive = std::max(maxDiffActive, std::abs(outSamples[i] - drySamples[i - lat]));

            for (std::size_t i = std::max<std::size_t>(1600, 1024 + lat + 500); i < 2048; ++i)
                maxDiffBypassedSettled = std::max(maxDiffBypassedSettled, std::abs(outSamples[i] - drySamples[i - lat]));

            for (const std::size_t boundary : { std::size_t(1024) + lat, std::size_t(2048) + lat }) {
                for (std::size_t i = boundary - 2; i <= boundary + 8 && i < outSamples.size(); ++i)
                    maxBoundaryStep = std::max(maxBoundaryStep, std::abs(outSamples[i] - outSamples[i - 1]));
            }

            // At 48 kHz over 10 ms (480 samples), a linear crossfade changes by at most peak/480 (~0.002)
            // plus the carrier signal slope; a hard cut would jump by ~maxDiffActive (>0.15).
            const float stepCeiling = static_cast<float>(maxSignalStep * 2.0 + 0.08);
            return maxDiffActive > 0.12f
                   && maxDiffBypassedSettled < 1.0e-5f
                   && maxBoundaryStep < stepCeiling;
        };

        bool crossfadeOk = true;

        // Latency-bearing: StudioDrive (+12 dB output, max drive -> strongly different wet/dry)
        if (auto p = edit->getPluginCache().createNewPlugin(StudioDrivePlugin::xmlTypeName, {})) {
            if (auto* drive = dynamic_cast<StudioDrivePlugin*>(p.get())) {
                setParameter(*drive, "drive", 100.0f);
                setParameter(*drive, "outputDb", 12.0f);
                setParameter(*drive, "mix", 100.0f);
                crossfadeOk &= verifyCrossfadeSmoothness(*drive, kSampleRate, 200.0f, 0.5f);
            } else {
                crossfadeOk = false;
            }
        }

        // Latency-bearing: MasterLimiter (-14 dB ceiling -> strongly compresses 0.85 amplitude)
        if (auto p = edit->getPluginCache().createNewPlugin(MasterLimiterPlugin::xmlTypeName, {})) {
            if (auto* lim = dynamic_cast<MasterLimiterPlugin*>(p.get())) {
                MasterLimiterPlugin::Params params;
                params.ceilingDb = -14.0f;
                params.lookaheadMs = 5.0f;
                params.releaseMs = 80.0f;
                lim->setParams(params);
                crossfadeOk &= verifyCrossfadeSmoothness(*lim, kSampleRate, 200.0f, 0.85f);
            } else {
                crossfadeOk = false;
            }
        }

        // Zero-latency: StudioFilter (LP 150 Hz strongly attenuates 3000 Hz sine)
        if (auto p = edit->getPluginCache().createNewPlugin(StudioFilterPlugin::xmlTypeName, {})) {
            if (auto* flt = dynamic_cast<StudioFilterPlugin*>(p.get())) {
                setParameter(*flt, "mode", 0.0f);
                setParameter(*flt, "cutoffHz", 150.0f);
                setParameter(*flt, "mix", 100.0f);
                crossfadeOk &= verifyCrossfadeSmoothness(*flt, kSampleRate, 3000.0f, 0.5f);
            } else {
                crossfadeOk = false;
            }
        }

        // Zero-latency: ChannelEq (-24 dB high shelf at 400 Hz attenuates 3000 Hz)
        if (auto p = edit->getPluginCache().createNewPlugin(ChannelEqPlugin::xmlTypeName, {})) {
            if (auto* eq = dynamic_cast<ChannelEqPlugin*>(p.get())) {
                ChannelEqPlugin::Band b = eq->getBand(0);
                b.enabled = true;
                b.type = ChannelEqPlugin::LowCut;
                b.freqHz = 8000.0f;
                eq->setBand(0, b);
                crossfadeOk &= verifyCrossfadeSmoothness(*eq, kSampleRate, 150.0f, 0.5f);
            } else {
                crossfadeOk = false;
            }
        }

        // Zero-latency: ChannelDynamics (comp -30 dB, 20:1, makeup -6 dB -> big attenuation)
        if (auto p = edit->getPluginCache().createNewPlugin(ChannelDynamicsPlugin::xmlTypeName, {})) {
            if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(p.get())) {
                ChannelDynamicsPlugin::Params dp;
                dp.compEnabled = true;
                dp.thresholdDb = -36.0f;
                dp.ratio = 20.0f;
                dp.attackMs = 0.5f;
                dp.releaseMs = 200.0f;
                dp.makeupDb = -6.0f;
                dyn->setParams(dp);
                crossfadeOk &= verifyCrossfadeSmoothness(*dyn, kSampleRate, 200.0f, 0.5f);
            } else {
                crossfadeOk = false;
            }
        }

        check("Step1.3 bypass toggle mid-render has smooth 10ms crossfade with no click", crossfadeOk);
    }

    // 1b. Switching an effect back on after a full bypass never replays the tail it held when it
    // was switched off: a loud burst fills the effect, it is bypassed until settled, and it comes
    // back on with silence going in. The tail must have been there before the bypass.
    {
        struct TailResult {
            float tailBefore = 0.0f;
            float peakAfterResume = 1.0f;
        };

        auto measureResumeTail = [](te::Plugin& plugin, double sampleRate) -> TailResult {
            constexpr int blockSamples = 512;
            const te::PluginInitialisationInfo init { te::TimePosition::fromSeconds(0.0), sampleRate, blockSamples };
            plugin.setEnabled(true);
            plugin.baseClassInitialise(init);

            juce::Random random(0x5eed);
            int timeSamples = 0;
            TailResult result;

            auto runBlocks = [&](int numBlocks, bool enabledState, bool burst) {
                plugin.setEnabled(enabledState);
                float peak = 0.0f;
                for (int b = 0; b < numBlocks; ++b) {
                    juce::AudioBuffer<float> buf(2, blockSamples);
                    for (int i = 0; i < blockSamples; ++i) {
                        const float s = burst ? 0.5f * (random.nextFloat() * 2.0f - 1.0f) : 0.0f;
                        buf.setSample(0, i, s);
                        buf.setSample(1, i, s);
                    }
                    te::MidiMessageArray midi;
                    const auto editRange = te::TimeRange(
                        te::TimePosition::fromSamples(timeSamples, sampleRate),
                        te::TimePosition::fromSamples(timeSamples + blockSamples, sampleRate));
                    te::PluginRenderContext rc(&buf, 0, blockSamples, &midi, 0.0, editRange, true, false, false, false);
                    plugin.applyToBuffer(rc);
                    peak = std::max(peak, buf.getMagnitude(0, blockSamples));
                    timeSamples += blockSamples;
                }
                return peak;
            };

            runBlocks(6, true, true);                          // loud burst fills the effect
            result.tailBefore = runBlocks(1, true, false);     // its tail rings into silence
            runBlocks(4, false, false);                        // 10 ms fade out, then fully bypassed
            result.peakAfterResume = runBlocks(8, true, false); // back on, silence in
            plugin.baseClassDeinitialise();
            return result;
        };

        bool tailsExisted = true;
        bool noOldTail = true;
        juce::String detail;

        auto runCase = [&](const char* name, te::Plugin& plugin) {
            const auto r = measureResumeTail(plugin, kSampleRate);
            tailsExisted &= r.tailBefore > 0.01f;
            noOldTail &= r.peakAfterResume < 1.0e-4f;
            detail << " " << name << " before=" << juce::String(r.tailBefore, 4)
                   << " after=" << juce::String(r.peakAfterResume, 6);
        };

        if (auto p = edit->getPluginCache().createNewPlugin(StudioReverbPlugin::xmlTypeName, {})) {
            setParameter(*p, "mode", 0.0f);
            setParameter(*p, "decaySec", 4.0f);
            setParameter(*p, "preDelayMs", 0.0f);
            setParameter(*p, "dryPct", 0.0f);
            setParameter(*p, "wetPct", 100.0f);
            runCase("reverb", *p);
        } else {
            tailsExisted = false;
        }

        if (auto p = edit->getPluginCache().createNewPlugin(TapeDelayPlugin::xmlTypeName, {})) {
            setParameter(*p, "syncDivision", 0.0f);
            setParameter(*p, "timeMs", 4.0f);
            setParameter(*p, "feedback", 90.0f);
            setParameter(*p, "ducking", 0.0f);
            setParameter(*p, "wowFlutter", 0.0f);
            setParameter(*p, "mix", 100.0f);
            runCase("delay", *p);
        } else {
            tailsExisted = false;
        }

        if (auto p = edit->getPluginCache().createNewPlugin(StudioModulationPlugin::xmlTypeName, {})) {
            setParameter(*p, "mode", 1.0f);
            setParameter(*p, "feedback", 90.0f);
            setParameter(*p, "mix", 100.0f);
            runCase("modulation", *p);
        } else {
            tailsExisted = false;
        }

        check(juce::String("Step1.3 effects held a tail before the bypass") + (tailsExisted ? juce::String() : detail),
              tailsExisted);
        check(juce::String("Step1.3 switching an effect back on after a full bypass replays no old tail")
                  + (noOldTail ? juce::String() : detail),
              noOldTail);
    }

    // 2 & 3. Constant latency across normal bypass; Low Latency Mode reports AND renders lower latency.
    {
        AudioSession llmSession(false);
        llmSession.getEngine().getPluginManager().createBuiltInType<ImpulseSourceTestPlugin>();
        llmSession.getEngine().getPluginManager().createBuiltInType<FixedDelayLatencyPlugin>();
        te::test_utilities::EnginePlayer player(
            llmSession.getEngine(),
            { .sampleRate = kSampleRate, .blockSize = kBlockSize, .inputChannels = 1,
              .outputChannels = 2, .inputNames = {}, .outputNames = {} });

        auto renderFirstPeakSample = [](AudioSession& sess,
                                        te::test_utilities::EnginePlayer& enginePlayer,
                                        int totalSamples) -> int {
            auto* ctx = sess.getEdit().getTransport().getCurrentPlaybackContext();
            if (ctx == nullptr)
                return -1;
            sess.getEdit().getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
            sess.getEdit().getTransport().play(false);
            const auto out = enginePlayer.process(totalSamples);
            sess.getEdit().getTransport().stop(false, false);

            int peakSample = -1;
            float best = 0.1f;
            for (int i = 0; i < out.getNumSamples(); ++i) {
                const float v = std::abs(out.getSample(0, i));
                if (v > best) {
                    best = v;
                    peakSample = i;
                }
            }
            return peakSample;
        };

        auto& llmEdit = llmSession.getEdit();
        auto& llmPc = llmSession.getProjectController();
        auto& llmHost = llmSession.getPluginHostManager();

        auto* track = llmPc.addAudioTrack("Latency Probe");
        if (track != nullptr)
            llmHost.insertBuiltInOnTrack(*track, ImpulseSourceTestPlugin::xmlTypeName);
        auto delayPtr = track != nullptr
                            ? llmHost.insertBuiltInOnTrack(*track, FixedDelayLatencyPlugin::xmlTypeName)
                            : te::Plugin::Ptr {};

        llmEdit.getTransport().ensureContextAllocated();
        auto* ctxActive = llmEdit.getTransport().getCurrentPlaybackContext();
        const int reportedActive = ctxActive != nullptr ? ctxActive->getLatencySamples() : -1;
        const int peakActive = renderFirstPeakSample(llmSession, player, 4096);

        // Normal bypass (LLM off): reported and rendered latency must stay constant!
        if (delayPtr != nullptr)
            delayPtr->setEnabled(false);
        llmEdit.getTransport().ensureContextAllocated(true);
        auto* ctxNormalBypass = llmEdit.getTransport().getCurrentPlaybackContext();
        const int reportedNormalBypass = ctxNormalBypass != nullptr ? ctxNormalBypass->getLatencySamples() : -1;
        const int peakNormalBypass = renderFirstPeakSample(llmSession, player, 4096);

        const bool normalBypassConstant = reportedActive >= 960
                                          && reportedNormalBypass == reportedActive
                                          && peakActive == 1060
                                          && peakNormalBypass == peakActive;
        check("Step1.3 latency stays constant across a normal bypass"
                  + juce::String(" (repActive=") + juce::String(reportedActive)
                  + " repByp=" + juce::String(reportedNormalBypass)
                  + " peakActive=" + juce::String(peakActive)
                  + " peakByp=" + juce::String(peakNormalBypass) + ")",
              normalBypassConstant);

        // Re-enable, then toggle Low Latency Mode ON: plugin is bypassed AND removed from graph,
        // dropping both reported and rendered latency!
        if (delayPtr != nullptr)
            delayPtr->setEnabled(true);
        llmHost.setLowLatencyMode(llmEdit, true, 0.005);
        auto* ctxLlmOn = llmEdit.getTransport().getCurrentPlaybackContext();
        const int reportedLlmOn = ctxLlmOn != nullptr ? ctxLlmOn->getLatencySamples() : -1;
        const int peakLlmOn = renderFirstPeakSample(llmSession, player, 4096);

        llmHost.setLowLatencyMode(llmEdit, false);
        auto* ctxLlmRestored = llmEdit.getTransport().getCurrentPlaybackContext();
        const int reportedLlmRestored = ctxLlmRestored != nullptr ? ctxLlmRestored->getLatencySamples() : -1;

        const bool llmDropOk = reportedActive >= 960
                               && reportedLlmOn == 0
                               && peakLlmOn == 100
                               && (peakActive - peakLlmOn) >= 900
                               && reportedLlmRestored == reportedActive;
        check("Step1.3 Low Latency Mode reports and renders the lower latency"
                  + juce::String(" (repLlm=") + juce::String(reportedLlmOn)
                  + " peakLlm=" + juce::String(peakLlmOn)
                  + " repRestored=" + juce::String(reportedLlmRestored) + ")",
              llmDropOk);
    }

    // 4. Safety limiter is explicitly exempt from Low Latency Mode at 44.1 kHz (5.011 ms rounding > 5 ms).
    {
        AudioSession rate441Session(false);
        auto& ed = rate441Session.getEdit();
        auto& pc = rate441Session.getProjectController();
        auto& host = rate441Session.getPluginHostManager();

        auto limPtr = ed.getPluginCache().createNewPlugin(MasterLimiterPlugin::xmlTypeName, {});
        if (limPtr != nullptr) {
            ed.getMasterPluginList().insertPlugin(limPtr, 0, nullptr);
            PluginHostManager::tagSafetyLimiter(*limPtr);
        }

        auto* audioTrack = pc.addAudioTrack("LLM 44.1k Track");
        auto drivePtr = audioTrack != nullptr
                            ? host.insertBuiltInOnTrack(*audioTrack, StudioDrivePlugin::xmlTypeName)
                            : te::Plugin::Ptr {};

        te::test_utilities::EnginePlayer player441(
            rate441Session.getEngine(),
            { .sampleRate = 44100.0, .blockSize = 512, .inputChannels = 1,
              .outputChannels = 2, .inputNames = {}, .outputNames = {} });
        ed.getTransport().ensureContextAllocated();

        const double limLatency441 = limPtr != nullptr ? limPtr->getLatencySeconds() : 0.0;
        host.setLowLatencyMode(ed, true, 0.005);

        const bool limiterKept = limPtr != nullptr && limPtr->isEnabled()
                                 && PluginHostManager::isSafetyLimiter(*limPtr)
                                 && limLatency441 > 0.005;
        const bool trackPluginBypassed = drivePtr == nullptr || drivePtr->getLatencySeconds() <= 0.005
                                         || ! drivePtr->isEnabled();

        host.setLowLatencyMode(ed, false);
        check("Step1.3 safety limiter stays enabled under Low Latency Mode at 44.1 kHz",
              limiterKept && trackPluginBypassed);
    }

    // Phase 0 D1: the async SFZ load checks sample regions on the loader thread, not the message thread.
    {
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusP0Sfz_" + juce::Uuid().toString());
        const auto sfz = writeToneSfzForNightTest(folder);
        bool started = false;
        bool done = false;
        bool loaded = false;
        bool scanHappened = false;
        bool scanRanOffMessageThread = false;
        bool loadedBank = false;
        bool notLoading = false;

        if (sfz.existsAsFile()) {
            auto plugin = createPlugin(*edit, StarterInstrumentPlugin::xmlTypeName);
            auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
            if (starter != nullptr) {
                starter->baseClassInitialise(kInitInfo);
                StarterInstrumentPlugin::resetSfzHasSamplesScanRecordForTest();
                auto* mm = juce::MessageManager::getInstance();
                started = starter->loadSfzFileAsync(sfz, [&](bool ok) {
                    done = true;
                    loaded = ok;
                });

                const auto deadline = juce::Time::getMillisecondCounter() + 5000;
                while ((! done || starter->isBankLoading())
                       && juce::Time::getMillisecondCounter() < deadline)
                    mm->runDispatchLoopUntil(20);

                scanHappened = StarterInstrumentPlugin::getSfzHasSamplesScanCountForTest() > 0;
                scanRanOffMessageThread =
                    scanHappened && ! StarterInstrumentPlugin::wasLastSfzHasSamplesScanOnMessageThreadForTest();
                loadedBank = starter->isSfzLoaded() && starter->getLastSfzDecodeRanOffMessageThread();
                notLoading = ! starter->isBankLoading();
                starter->baseClassDeinitialise();
            }
            if (plugin != nullptr)
                plugin->deleteFromParent();
        }

        check("P0-D1 the async load does not scan the SFZ on the message thread",
              sfz.existsAsFile() && started && done && loaded && notLoading
                  && scanHappened && scanRanOffMessageThread && loadedBank);
        folder.deleteRecursively();
    }

    // Phase 0 D2: the decoded bank cache keeps recent banks strongly and bounds total bytes.
    {
        auto& cache = P0TestBankCache::getInstance();
        cache.clear();
        const auto key = p0TestBankKey("stay");
        auto bank = std::make_shared<P0TestBank>();
        bank->id = 7;
        cache.store(key, bank, 4096u);
        bank.reset();
        const auto found = cache.find(key);
        const bool ok = found != nullptr && found->id == 7
                        && cache.strongCount() == 1 && cache.strongBytes() == 4096u;
        cache.clear();
        check("P0-D2 a bank stays cached after its last user lets go", ok);
    }

    {
        auto& cache = P0TestBankCache::getInstance();
        cache.clear();
        const std::size_t budget = P0TestBankCache::kStrongBudgetBytes;
        const std::size_t half = budget / 2u;
        const auto keyA = p0TestBankKey("evict-a");
        const auto keyB = p0TestBankKey("evict-b");
        const auto keyC = p0TestBankKey("evict-c");
        storeP0TestBank(cache, keyA, 1, half);
        storeP0TestBank(cache, keyB, 2, half);
        storeP0TestBank(cache, keyC, 3, half);
        const bool aGone = cache.find(keyA) == nullptr;
        const bool bKept = cache.find(keyB) != nullptr;
        const bool cKept = cache.find(keyC) != nullptr;
        const bool withinBudget = cache.strongBytes() <= budget && cache.strongCount() == 2;
        cache.clear();
        check("P0-D2 the cache evicts the oldest bank over its budget",
              aGone && bKept && cKept && withinBudget);
    }

    {
        auto& cache = P0TestBankCache::getInstance();
        cache.clear();
        const std::size_t budget = P0TestBankCache::kStrongBudgetBytes;
        const std::size_t quarter = budget / 4u;
        const auto keyA = p0TestBankKey("touch-a");
        const auto keyB = p0TestBankKey("touch-b");
        const auto keyC = p0TestBankKey("touch-c");
        const auto keyD = p0TestBankKey("touch-d");
        storeP0TestBank(cache, keyA, 1, quarter);
        storeP0TestBank(cache, keyB, 2, quarter);
        storeP0TestBank(cache, keyC, 3, quarter);
        cache.find(keyA);
        storeP0TestBank(cache, keyD, 4, quarter + 1u);
        const bool aKept = cache.find(keyA) != nullptr;
        const bool bGone = cache.find(keyB) == nullptr;
        const bool cKept = cache.find(keyC) != nullptr;
        const bool dKept = cache.find(keyD) != nullptr;
        const bool withinBudget = cache.strongBytes() <= budget && cache.strongCount() == 3;
        cache.clear();
        check("P0-D2 finding a bank makes it the newest",
              aKept && bGone && cKept && dKept && withinBudget);
    }

    {
        auto& cache = P0TestBankCache::getInstance();
        cache.clear();
        const std::size_t budget = P0TestBankCache::kStrongBudgetBytes;
        const auto key = p0TestBankKey("oversize");
        storeP0TestBank(cache, key, 5, budget * 2u);
        const bool kept = cache.find(key) != nullptr;
        const bool alone = cache.strongCount() == 1 && cache.strongBytes() == budget * 2u;

        const auto smallKey = p0TestBankKey("oversize-small");
        storeP0TestBank(cache, smallKey, 6, 64u);
        const bool replaced = cache.find(key) == nullptr && cache.find(smallKey) != nullptr
                              && cache.strongCount() == 1 && cache.strongBytes() == 64u;
        cache.clear();
        check("P0-D2 one bank over the budget stays alone", kept && alone && replaced);
    }

    {
        auto& cache = P0TestBankCache::getInstance();
        cache.clear();
        const auto key = p0TestBankKey("erase");
        auto bank = std::make_shared<P0TestBank>();
        bank->id = 8;
        cache.store(key, bank, 2048u);
        cache.erase(key);
        const bool goneFromBothWhileAlive = cache.find(key) == nullptr;
        const bool countsZero = cache.strongCount() == 0 && cache.strongBytes() == 0u;
        bank.reset();
        const bool stillGone = cache.find(key) == nullptr;
        cache.clear();
        check("P0-D2 erase drops a bank from both lists",
              goneFromBothWhileAlive && countsZero && stillGone);
    }

    // F101-6: turning the limiter off for a while clears its detector, so an old peak
    // does not duck the signal when the limiter comes back on.
    {
        auto plugin = createPlugin(*edit, ChannelDynamicsPlugin::xmlTypeName);
        auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(plugin.get());
        bool ok = false;

        if (dynamics != nullptr) {
            ChannelDynamicsPlugin::Params limiterOn;
            limiterOn.gateEnabled = false;
            limiterOn.compEnabled = false;
            limiterOn.limiterEnabled = true;
            limiterOn.ceilingDb = -1.0f;

            ChannelDynamicsPlugin::Params allOff;
            allOff.gateEnabled = false;
            allOff.compEnabled = false;
            allOff.limiterEnabled = false;
            allOff.ceilingDb = -1.0f;

            dynamics->setEnabled(true);
            dynamics->setParams(limiterOn);
            dynamics->baseClassInitialise(kInitInfo);

            const double twoPi = juce::MathConstants<double>::twoPi;
            int cursor = 0;
            auto runSine = [&](int totalSamples, double freqHz, float amplitude,
                               bool measureRms) {
                int remaining = totalSamples;
                double inSq = 0.0;
                double outSq = 0.0;
                while (remaining > 0) {
                    const int n = std::min(512, remaining);
                    juce::AudioBuffer<float> buf(2, n);
                    for (int i = 0; i < n; ++i) {
                        const float s = amplitude * static_cast<float>(
                            std::sin(twoPi * freqHz * static_cast<double>(cursor + i) / kSampleRate));
                        buf.setSample(0, i, s);
                        buf.setSample(1, i, s);
                        if (measureRms)
                            inSq += static_cast<double>(s) * s;
                    }
                    te::MidiMessageArray midi;
                    const auto editRange = te::TimeRange(
                        te::TimePosition::fromSamples(cursor, kSampleRate),
                        te::TimePosition::fromSamples(cursor + n, kSampleRate));
                    te::PluginRenderContext rc(&buf, 0, n, &midi, 0.0, editRange,
                                               true, false, false, false);
                    dynamics->applyToBuffer(rc);
                    if (measureRms) {
                        for (int i = 0; i < n; ++i) {
                            const float out = buf.getSample(0, i);
                            outSq += static_cast<double>(out) * out;
                        }
                    }
                    cursor += n;
                    remaining -= n;
                }
                if (!measureRms || inSq <= 0.0)
                    return 1.0f;
                return static_cast<float>(std::sqrt(outSq / inSq));
            };

            const float loudAmplitude = std::pow(10.0f, 12.0f / 20.0f);
            runSine(9600, 1000.0, loudAmplitude, false);
            dynamics->setParams(allOff);
            runSine(9600, 1000.0, 0.1f, false);
            dynamics->setParams(limiterOn);

            const float ceilingLinear = std::pow(10.0f, -1.0f / 20.0f);
            const float quietAmplitude = ceilingLinear * std::pow(10.0f, -12.0f / 20.0f);
            const float ratio = runSine(240, 1000.0, quietAmplitude, true);
            const float errorDb = 20.0f * std::log10(std::max(ratio, 1.0e-6f));
            ok = std::abs(errorDb) <= 0.1f;

            dynamics->baseClassDeinitialise();
        }

        if (plugin != nullptr)
            plugin->deleteFromParent();

        check("F101-6 the limiter forgets a peak while it is off", ok);
    }

    // F101-7: each 8-sample phaser control ramp ends on the next ramp's start coefficient.
    {
        bool ok = true;
        const double pi = juce::MathConstants<double>::pi;
        const float sweepOctaves = 2.0f;
        for (const double rateHz : { 0.5, 5.0 }) {
            const float increment = static_cast<float>(2.0 * pi * rateHz / kSampleRate);
            for (int i = 0; i < 16; ++i) {
                const float phase = static_cast<float>(2.0 * pi * static_cast<double>(i) / 16.0);
                const auto ramp = StudioModulationPlugin::makePhaserRamp(phase, increment,
                                                                         sweepOctaves, kSampleRate);
                const auto next = StudioModulationPlugin::makePhaserRamp(
                    phase + 8.0f * increment, increment, sweepOctaves, kSampleRate);
                if (std::abs(ramp.start + 8.0f * ramp.step - next.start) > 1.0e-5f)
                    ok = false;
            }
        }
        check("F101-7 a phaser step ends where the next one starts", ok);
    }
}

} // namespace kantus::tests
