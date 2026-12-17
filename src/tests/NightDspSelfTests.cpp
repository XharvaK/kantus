#include "tests/NightDspSelfTests.h"

#include "dsp/KitPadSourcePlugin.h"
#include "dsp/MidiFxPlugins.h"
#include "dsp/QuickSamplerPlugin.h"
#include "engine/AudioSession.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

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
}

} // namespace kantus::tests
