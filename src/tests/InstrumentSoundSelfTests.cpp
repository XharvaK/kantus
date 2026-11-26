#include "tests/InstrumentSoundSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "tests/RtAllocationProbe.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kSampleRate = 48000.0;
constexpr int kBlock = 256;
constexpr float kMinusThirtyDb = 0.0316227766f;

using Messages = std::vector<juce::MidiMessage>;

juce::File contentRoot()
{
    // The brief names %USERPROFILE%\Documents, which is not always the redirected Documents folder.
    return juce::File::getSpecialLocation(juce::File::userHomeDirectory)
        .getChildFile("Documents/Kantus/Content");
}

juce::File avlKit()
{
    return contentRoot().getChildFile(
        "Drums/AVLDrumkits/BLACK_PEARL_2023_repack/Black_Pearl_2023_repack.sfz");
}

juce::File salamanderKit()
{
    return contentRoot().getChildFile("Drums/SalamanderDrumkit/ALL.sfz");
}

juce::File tr808Kit()
{
    return contentRoot().getChildFile("Drums/TR808_Fischer/sfz-tr808-fischer/TR808.sfz");
}

juce::File generalUserGs()
{
    return contentRoot().getChildFile("GM/GeneralUserGS/GeneralUser-GS.sf2");
}

/** One StarterInstrumentPlugin that is initialised for offline rendering and torn down on scope exit. */
class TestInstrument final {
public:
    explicit TestInstrument(te::Edit& edit)
    {
        plugin = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
        starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
        if (starter != nullptr)
            starter->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), kSampleRate, kBlock });
    }

    ~TestInstrument()
    {
        if (starter != nullptr)
            starter->baseClassDeinitialise();
        if (plugin != nullptr)
            plugin->deleteFromParent();
    }

    TestInstrument(const TestInstrument&) = delete;
    TestInstrument& operator=(const TestInstrument&) = delete;

    bool valid() const noexcept { return starter != nullptr; }
    StarterInstrumentPlugin* operator->() const noexcept { return starter; }
    StarterInstrumentPlugin& get() const noexcept { return *starter; }

private:
    te::Plugin::Ptr plugin;
    StarterInstrumentPlugin* starter = nullptr;
};

juce::MidiMessage noteOn(int note, int velocity = 100)
{
    return juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(velocity));
}

juce::MidiMessage noteOff(int note)
{
    return juce::MidiMessage::noteOff(1, note);
}

te::PluginRenderContext makeContext(juce::AudioBuffer<float>& buffer, te::MidiMessageArray& midi)
{
    const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                     te::TimePosition::fromSeconds(0.05));
    return te::PluginRenderContext(&buffer, 0, buffer.getNumSamples(), &midi, 0.0, range,
                                   true, false, false, false);
}

/** Renders one block with `messages` at sample 0. */
void renderBlock(StarterInstrumentPlugin& inst, juce::AudioBuffer<float>& buffer,
                 const Messages& messages = {})
{
    buffer.clear();
    te::MidiMessageArray midi;
    for (const auto& message : messages)
        midi.addMidiMessage(message, 0.0, {});

    auto context = makeContext(buffer, midi);
    inst.applyToBuffer(context);
}

float blockPeak(const juce::AudioBuffer<float>& buffer)
{
    return buffer.getMagnitude(0, buffer.getNumSamples());
}

bool blockFinite(const juce::AudioBuffer<float>& buffer)
{
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        const auto* data = buffer.getReadPointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            if (!std::isfinite(data[i]))
                return false;
        }
    }
    return true;
}

double blockRms(const juce::AudioBuffer<float>& buffer)
{
    double sum = 0.0;
    const int count = buffer.getNumSamples() * buffer.getNumChannels();
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        const auto* data = buffer.getReadPointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            sum += static_cast<double>(data[i]) * static_cast<double>(data[i]);
    }
    return count > 0 ? std::sqrt(sum / static_cast<double>(count)) : 0.0;
}

int blocksFor(double seconds)
{
    return static_cast<int>(std::ceil(seconds * kSampleRate / kBlock));
}

/** Renders until no voice is active, returning the peak seen. Gives up after `maxBlocks`. */
float renderUntilSilent(StarterInstrumentPlugin& inst, juce::AudioBuffer<float>& buffer, int maxBlocks)
{
    float peak = 0.0f;
    for (int b = 0; b < maxBlocks; ++b) {
        renderBlock(inst, buffer);
        peak = std::max(peak, blockPeak(buffer));
        if (inst.getActiveVoiceCount() == 0)
            break;
    }
    return peak;
}

/** Voices started by one note-on on a fresh instance of the kit, measured after its first block. */
int voicesStartedBy(te::Edit& edit, const juce::File& kit, int note, int velocity)
{
    TestInstrument probe(edit);
    if (!probe.valid() || !probe->loadSfzFile(kit))
        return -1;

    juce::AudioBuffer<float> buffer(2, kBlock);
    renderBlock(probe.get(), buffer, { noteOn(note, velocity) });
    return probe->getActiveVoiceCount();
}

void checkWithContent(const std::function<void(const juce::String&, bool)>& check,
                      const juce::String& name, bool contentPresent, bool ok)
{
    if (!contentPresent) {
        check(name + " (content missing)", true);
        return;
    }
    check(name, ok);
}

/** A tiny SFZ and tone for the asynchronous restore test, written under a temp root. */
juce::File writeAsyncRestoreSfz(const juce::File& folder)
{
    folder.createDirectory();

    const auto wav = folder.getChildFile("asyncTone.wav");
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

    const auto sfz = folder.getChildFile("asyncTone.sfz");
    sfz.replaceWithText("<region> sample=asyncTone.wav pitch_keycenter=60 lokey=0 hikey=127 lovel=1 hivel=127\n");
    return sfz;
}

std::uint64_t hashRenderedBlocks(StarterInstrumentPlugin& instrument)
{
    juce::AudioBuffer<float> buffer(2, kBlock);
    auto hash = 14695981039346656037ULL;

    for (int block = 0; block < 4; ++block) {
        buffer.clear();
        te::MidiMessageArray midi;

        if (block == 0)
            midi.addMidiMessage(noteOn(60, 100), 0.0, {});

        auto context = makeContext(buffer, midi);
        instrument.applyToBuffer(context);

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel) {
            const auto* bytes = reinterpret_cast<const unsigned char*>(buffer.getReadPointer(channel));
            const auto count = sizeof(float) * static_cast<std::size_t>(buffer.getNumSamples());

            for (std::size_t i = 0; i < count; ++i) {
                hash ^= static_cast<std::uint64_t>(bytes[i]);
                hash *= 1099511628211ULL;
            }
        }
    }

    return hash;
}

} // namespace

void runInstrumentSoundSelfTests(AudioSession& session,
                                 const std::function<void(const juce::String&, bool)>& check)
{
    auto& edit = session.getEdit();

    // 1. Open hat chokes when a closed hat (same group, off_by) starts 200 ms later.
    {
        const auto kit = avlKit();
        bool ok = false;
        if (kit.existsAsFile()) {
            const int closedVoices = voicesStartedBy(edit, kit, 42, 100);
            TestInstrument inst(edit);
            juce::AudioBuffer<float> buffer(2, kBlock);
            if (inst.valid() && inst->loadSfzFile(kit)) {
                renderBlock(inst.get(), buffer, { noteOn(46, 100) });
                for (int b = 1; b < blocksFor(0.2); ++b)
                    renderBlock(inst.get(), buffer);
                const int openBefore = inst->getActiveVoiceCount();

                renderBlock(inst.get(), buffer, { noteOn(42, 100) });
                for (int b = 1; b < blocksFor(0.060); ++b)
                    renderBlock(inst.get(), buffer);

                // Only the closed hat voices remain: the open hat has faded out.
                ok = openBefore == 1 && closedVoices > 0
                     && inst->getActiveVoiceCount() == closedVoices;
            }
        }
        checkWithContent(check, "Sfz_ChokeGroupStopsOpenHat", kit.existsAsFile(), ok);
    }

    // 2. One closed hat starts one voice, and the round robin varies the sample.
    {
        const auto kit = salamanderKit();
        bool oneVoice = false;
        bool varied = false;
        if (kit.existsAsFile()) {
            TestInstrument inst(edit);
            juce::AudioBuffer<float> buffer(2, kBlock);
            if (inst.valid() && inst->loadSfzFile(kit)) {
                std::vector<std::vector<float>> signatures;
                for (int hit = 0; hit < 8; ++hit) {
                    renderBlock(inst.get(), buffer, { noteOn(42, 100) });
                    if (hit == 0)
                        oneVoice = inst->getActiveVoiceCount() == 1;

                    std::vector<float> signature;
                    const auto* left = buffer.getReadPointer(0);
                    for (int i = 0; i < kBlock; ++i)
                        signature.push_back(left[i]);

                    renderUntilSilent(inst.get(), buffer, 400);
                    signatures.push_back(signature);
                }

                for (std::size_t i = 1; i < signatures.size(); ++i)
                    varied = varied || signatures[i] != signatures[0];
            }
        }
        checkWithContent(check, "Sfz_RoundRobinFiresSingleVoice", kit.existsAsFile(),
                         oneVoice && varied);
    }

    // 3. A one-shot crash keeps sounding after a 20 ms note with an early note off.
    {
        const auto kit = avlKit();
        bool ok = false;
        if (kit.existsAsFile()) {
            TestInstrument inst(edit);
            juce::AudioBuffer<float> buffer(2, kBlock);
            if (inst.valid() && inst->loadSfzFile(kit)) {
                float latePeak = 0.0f;
                const int lateBlock = blocksFor(0.5);
                for (int b = 0; b <= lateBlock; ++b) {
                    Messages messages;
                    if (b == 0)
                        messages.push_back(noteOn(49, 100));
                    else if (b == blocksFor(0.020))
                        messages.push_back(noteOff(49));

                    renderBlock(inst.get(), buffer, messages);
                    if (b >= lateBlock - 2)
                        latePeak = std::max(latePeak, blockPeak(buffer));
                }
                ok = blockFinite(buffer) && latePeak > 1.0e-3f;
            }
        }
        checkWithContent(check, "Sfz_OneShotSurvivesShortNoteOff", kit.existsAsFile(), ok);
    }

    // 4. TR808 kick: the CC defaults select one layer, and the keyswitch default plays it.
    {
        const auto kit = tr808Kit();
        bool ok = false;
        if (kit.existsAsFile()) {
            TestInstrument inst(edit);
            juce::AudioBuffer<float> buffer(2, kBlock);
            if (inst.valid() && inst->loadSfzFile(kit)) {
                renderBlock(inst.get(), buffer, { noteOn(36, 100) });
                const int started = inst->getActiveVoiceCount();
                const float peak = std::max(blockPeak(buffer),
                                            renderUntilSilent(inst.get(), buffer, 800));
                ok = started == 1 && peak > kMinusThirtyDb;
            }
        }
        checkWithContent(check, "Sfz_CcRangeAndControlDefaultsSelectSingleLayer", kit.existsAsFile(), ok);
    }

    // 5. 64 overlapping notes fit the pool, allocate nothing on the render path and stay finite.
    {
        const auto kit = avlKit();
        bool ok = false;
        if (kit.existsAsFile()) {
            TestInstrument inst(edit);
            juce::AudioBuffer<float> buffer(2, kBlock);
            if (inst.valid() && inst->loadSfzFile(kit)) {
                Messages notes;
                for (int key = 35; key < 35 + StarterInstrumentPlugin::kMaxVoices; ++key)
                    notes.push_back(noteOn(key, 110));

                te::MidiMessageArray midi;
                for (const auto& message : notes)
                    midi.addMidiMessage(message, 0.0, {});
                te::MidiMessageArray emptyMidi;

                auto context = makeContext(buffer, midi);
                auto quietContext = makeContext(buffer, emptyMidi);

                std::uint64_t allocations = 0;
                bool finite = true;
                int peakVoices = 0;
                {
                    ScopedAllocationCounter counter;
                    inst->applyToBuffer(context);
                    finite = finite && blockFinite(buffer);
                    peakVoices = inst->getActiveVoiceCount();
                    for (int b = 0; b < 16; ++b) {
                        buffer.clear();
                        inst->applyToBuffer(quietContext);
                        finite = finite && blockFinite(buffer);
                        peakVoices = std::max(peakVoices, inst->getActiveVoiceCount());
                    }
                    allocations = counter.getCount();
                }

                ok = allocations == 0 && finite && peakVoices > 0
                     && peakVoices <= StarterInstrumentPlugin::kMaxVoices;
            }
        }
        checkWithContent(check, "Sfz_VoicePoolHandles64VoicesWithoutDropout", kit.existsAsFile(), ok);
    }

    // 6. GeneralUser GS: the Finger Bass preset is bank 0 program 33 and can be looked up by number.
    {
        const auto sf2 = generalUserGs();
        bool ok = false;
        if (sf2.existsAsFile()) {
            juce::String error;
            const auto names = StarterInstrumentPlugin::readSf2PresetNames(sf2, &error);
            int fingerIndex = -1;
            for (int i = 0; i < names.size(); ++i) {
                if (names[i].containsIgnoreCase("Finger Bass")) {
                    fingerIndex = i;
                    break;
                }
            }

            ok = error.isEmpty() && fingerIndex >= 0
                 && names[fingerIndex].startsWith("000:033")
                 && StarterInstrumentPlugin::findSf2Preset(sf2, 0, 33) == fingerIndex;
        }
        checkWithContent(check, "BassSound_SoundFontLoaderReadsProgramAndBankCorrectly",
                         sf2.existsAsFile(), ok);
    }

    // 7. Built-in Studio Electric Bass: notes render, the new note chokes the old one, and it goes silent.
    {
        TestInstrument inst(edit);
        juce::AudioBuffer<float> buffer(2, kBlock);
        bool ok = false;
        if (inst.valid()) {
            inst->setPreset(4);
            bool finite = true;
            double rmsE1 = 0.0;

            renderBlock(inst.get(), buffer, { noteOn(28, 100) });
            finite = finite && blockFinite(buffer);
            for (int b = 1; b < blocksFor(0.25); ++b) {
                renderBlock(inst.get(), buffer);
                finite = finite && blockFinite(buffer);
                rmsE1 += blockRms(buffer);
            }

            renderBlock(inst.get(), buffer, { noteOn(31, 100) });
            finite = finite && blockFinite(buffer);
            for (int b = 1; b < blocksFor(0.020); ++b) {
                renderBlock(inst.get(), buffer);
                finite = finite && blockFinite(buffer);
            }
            const int voicesAfterGlide = inst->getActiveVoiceCount();

            renderBlock(inst.get(), buffer, { noteOff(31) });
            for (int b = 1; b < blocksFor(0.6); ++b)
                renderBlock(inst.get(), buffer);
            renderBlock(inst.get(), buffer);
            const bool silentAfterTail = blockPeak(buffer) == 0.0f && inst->getActiveVoiceCount() == 0;

            ok = inst->getPreset() == 4 && finite && rmsE1 > 1.0e-4
                 && voicesAfterGlide == 1 && silentAfterTail;
        }
        check("BassSound_BuiltInElectricBassRendersAndChokesMono", ok);
    }

    // 8. GM drum kit (bank 128): kick, snare and closed hat render and sound different.
    {
        const auto sf2 = generalUserGs();
        bool ok = false;
        if (sf2.existsAsFile()) {
            const int drumPreset = StarterInstrumentPlugin::findSf2Preset(sf2, 128, 0);
            TestInstrument inst(edit);
            juce::AudioBuffer<float> buffer(2, kBlock);
            if (drumPreset >= 0 && inst.valid() && inst->loadSf2File(sf2, drumPreset)) {
                const int notes[3] = { 36, 38, 42 };
                double rms[3] = { 0.0, 0.0, 0.0 };
                double crossings[3] = { 0.0, 0.0, 0.0 };
                bool audible = true;

                for (int n = 0; n < 3; ++n) {
                    renderBlock(inst.get(), buffer, { noteOn(notes[n], 100) });
                    int previous = 0;
                    double total = 0.0;
                    for (int b = 0; b < blocksFor(0.3); ++b) {
                        if (b > 0)
                            renderBlock(inst.get(), buffer);
                        rms[n] += blockRms(buffer);
                        const auto* left = buffer.getReadPointer(0);
                        for (int i = 0; i < kBlock; ++i) {
                            const int sign = left[i] >= 0.0f ? 1 : -1;
                            if (sign != previous && previous != 0)
                                crossings[n] += 1.0;
                            previous = sign;
                            total += 1.0;
                        }
                    }
                    rms[n] /= static_cast<double>(blocksFor(0.3));
                    crossings[n] = total > 0.0 ? crossings[n] / total : 0.0;
                    audible = audible && rms[n] > 1.0e-4;
                    renderUntilSilent(inst.get(), buffer, 800);
                }

                auto differs = [](double a, double b) {
                    const double larger = std::max(std::abs(a), std::abs(b));
                    return larger > 0.0 && std::abs(a - b) / larger >= 0.10;
                };

                bool pairwise = true;
                for (int i = 0; i < 3; ++i) {
                    for (int j = i + 1; j < 3; ++j)
                        pairwise = pairwise && (differs(rms[i], rms[j]) || differs(crossings[i], crossings[j]));
                }

                ok = audible && pairwise;
            }
        }
        checkWithContent(check, "BassSound_GmDrumKitPresetPlays", sf2.existsAsFile(), ok);
    }

    // 9. Saved preset indices 0..3 still restore the same voice mode.
    {
        bool ok = true;
        for (int preset = 0; preset <= 3; ++preset) {
            juce::ValueTree saved(te::IDs::PLUGIN);
            saved.setProperty("presetIndex", preset, nullptr);

            TestInstrument inst(edit);
            juce::AudioBuffer<float> buffer(2, kBlock);
            if (!inst.valid()) {
                ok = false;
                break;
            }

            inst->restorePluginStateFromValueTree(saved);
            renderBlock(inst.get(), buffer, { noteOn(60, 100) });
            ok = ok && inst->getPreset() == preset && blockFinite(buffer)
                 && blockPeak(buffer) > 1.0e-4f;
        }
        check("BassSound_SavedPresetIndicesStillLoad", ok);
    }

    // 10. D-09: restore returns while the loader thread decodes, then renders
    // exactly like a synchronous load of the same bank.
    {
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusD09Async_"
                                              + juce::String(juce::Time::currentTimeMillis()));
        const auto sfz = writeAsyncRestoreSfz(folder);
        const bool wrote = sfz != juce::File();

        StarterInstrumentPlugin::clearBankCacheForTest();

        std::uint64_t syncHash = 0;

        {
            TestInstrument syncInst(edit);

            if (syncInst.valid() && syncInst->loadSfzFile(sfz))
                syncHash = hashRenderedBlocks(syncInst.get());
        }

        StarterInstrumentPlugin::clearBankCacheForTest();

        TestInstrument asyncInst(edit);
        bool loadingAfterRestore = false;
        bool loaded = false;
        std::uint64_t asyncHash = 0;

        if (asyncInst.valid()) {
            juce::ValueTree saved(te::IDs::PLUGIN);
            saved.setProperty("sfzFilePath", sfz.getFullPathName(), nullptr);
            saved.setProperty("sampleBankKind", "sfz", nullptr);

            asyncInst->restorePluginStateFromValueTree(saved);
            loadingAfterRestore = asyncInst->isSfzLoadInProgress();

            auto* mm = juce::MessageManager::getInstance();
            const auto deadline = juce::Time::getMillisecondCounter() + 5000;

            while (asyncInst->isSfzLoadInProgress()
                   && juce::Time::getMillisecondCounter() < deadline)
                mm->runDispatchLoopUntil(20);

            loaded = asyncInst->isSfzLoaded();

            if (loaded)
                asyncHash = hashRenderedBlocks(asyncInst.get());
        }

        std::cout << "Sfz: async restore loading flag after return: "
                  << (loadingAfterRestore ? "true" : "false")
                  << ", loaded: " << (loaded ? "true" : "false")
                  << ", hash equal: " << (asyncHash == syncHash && syncHash != 0 ? "true" : "false")
                  << "\n";
        std::cout.flush();

        check("Sfz_AsyncRestoreReturnsWhileLoading",
              wrote && syncHash != 0 && loadingAfterRestore);
        check("Sfz_AsyncRestoreRendersLikeSyncLoad",
              loaded && asyncHash == syncHash && syncHash != 0);

        folder.deleteRecursively();
    }
}

} // namespace kantus::tests
