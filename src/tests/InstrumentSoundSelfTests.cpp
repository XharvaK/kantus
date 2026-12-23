#include "tests/InstrumentSoundSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/EditWorker.h"
#include "engine/ProjectController.h"
#include "engine/WavFiles.h"
#include "tests/RtAllocationProbe.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <algorithm>
#include <array>
#include <atomic>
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

/** Writes a 440 Hz tone at half scale and an SFZ whose one region carries `opcodes`. */
juce::File writeToneSfz(const juce::File& folder, const juce::String& name, const juce::String& opcodes,
                        const juce::String& control = {})
{
    folder.createDirectory();

    const auto wav = folder.getChildFile("tone.wav");
    if (! wav.existsAsFile()) {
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

        juce::AudioBuffer<float> tone(1, 44100);
        for (int i = 0; i < tone.getNumSamples(); ++i)
            tone.setSample(0, i, static_cast<float>(0.5 * std::sin(
                juce::MathConstants<double>::twoPi * 440.0 * static_cast<double>(i) / 44100.0)));

        if (!writer->writeFromAudioSampleBuffer(tone, 0, tone.getNumSamples()))
            return {};
        writer.reset();
    }

    const auto sfz = folder.getChildFile(name);
    sfz.replaceWithText((control.isNotEmpty() ? "<control> " + control + "\n" : juce::String())
                        + "<region> sample=tone.wav pitch_keycenter=60 lokey=0 hikey=127 " + opcodes + "\n");
    return sfz;
}

/** Writes `text` as an SFZ file in `folder`, for tests that need an exact region layout. */
juce::File writeSfzText(const juce::File& folder, const juce::String& name, const juce::String& text)
{
    folder.createDirectory();
    const auto sfz = folder.getChildFile(name);
    sfz.replaceWithText(text);
    return sfz;
}

/** Peak of one note on a fresh instance of `sfz`, or -1 when the file does not load. */
float sfzNotePeak(te::Edit& edit, const juce::File& sfz, int note, int velocity)
{
    TestInstrument inst(edit);
    juce::AudioBuffer<float> buffer(2, kBlock);
    if (!inst.valid() || !inst->loadSfzFile(sfz))
        return -1.0f;

    renderBlock(inst.get(), buffer, { noteOn(note, velocity) });
    const float first = blockPeak(buffer);
    return std::max(first, renderUntilSilent(inst.get(), buffer, 400));
}

/** Peak of one note on a fresh built-in preset, or -1 when the preset will not restore. */
float presetNotePeak(te::Edit& edit, int preset, int note, int velocity)
{
    juce::ValueTree saved(te::IDs::PLUGIN);
    saved.setProperty("presetIndex", preset, nullptr);

    TestInstrument inst(edit);
    juce::AudioBuffer<float> buffer(2, kBlock);
    if (!inst.valid())
        return -1.0f;

    inst->restorePluginStateFromValueTree(saved);
    renderBlock(inst.get(), buffer, { noteOn(note, velocity) });
    const float first = blockPeak(buffer);
    return std::max(first, renderUntilSilent(inst.get(), buffer, 400));
}

/** Level in dB of `peak` against `reference`, or -200 when either is not positive. */
double decibelsAgainst(float peak, float reference)
{
    if (peak <= 0.0f || reference <= 0.0f)
        return -200.0;
    return 20.0 * std::log10(static_cast<double>(peak) / static_cast<double>(reference));
}

/** Writes 2 s of a 220 Hz sine at -6 dBFS with a little noise as a mono WAV at the given depth. */
juce::File writePcmTestWav(const juce::File& folder, const juce::String& name,
                           int bitsPerSample, bool floatingPoint, double hz = 220.0, float noiseLevel = 0.02f)
{
    folder.createDirectory();
    const auto wav = folder.getChildFile(name);
    wav.deleteFile();
    auto output = wav.createOutputStream();
    if (output == nullptr || ! output->openedOk())
        return {};

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wavFormat;
    auto options = juce::AudioFormatWriterOptions()
                       .withSampleRate(kSampleRate)
                       .withNumChannels(1)
                       .withBitsPerSample(bitsPerSample);
    if (floatingPoint)
        options = options.withSampleFormat(juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);
    auto writer = wavFormat.createWriterFor(stream, options);
    if (writer == nullptr)
        return {};

    const int frames = static_cast<int>(kSampleRate * 2.0);
    const double amplitude = std::pow(10.0, -6.0 / 20.0);
    std::uint32_t rng = 0x12345678u;
    juce::AudioBuffer<float> tone(1, frames);
    for (int i = 0; i < frames; ++i) {
        rng = rng * 1664525u + 1013904223u;
        const float noise = (static_cast<float>((rng >> 8) & 0xffffu) / 65535.0f - 0.5f) * noiseLevel;
        const float sine = static_cast<float>(amplitude * std::sin(
            juce::MathConstants<double>::twoPi * hz * static_cast<double>(i) / kSampleRate));
        tone.setSample(0, i, std::clamp(sine + noise, -1.0f, 1.0f));
    }

    if (! writer->writeFromAudioSampleBuffer(tone, 0, tone.getNumSamples()))
        return {};
    writer.reset();
    return wav;
}

/** One-region SFZ over a mono sample; `extra` holds more region opcodes. */
juce::File writePcmTestSfz(const juce::File& folder, const juce::String& name,
                           const juce::String& sampleName, const juce::String& extra = {})
{
    folder.createDirectory();
    const auto sfz = folder.getChildFile(name);
    sfz.replaceWithText("<region> sample=" + sampleName
                        + " pitch_keycenter=60 lokey=0 hikey=127 lovel=1 hivel=127 "
                        + extra + "\n");
    return sfz;
}

/** Renders a note on at block 0 and returns every output sample, channel by channel per block. */
std::vector<float> renderSfzCapture(StarterInstrumentPlugin& inst, int note, int totalBlocks)
{
    juce::AudioBuffer<float> buffer(2, kBlock);
    std::vector<float> out;
    out.reserve(static_cast<std::size_t>(totalBlocks) * 2u * static_cast<std::size_t>(kBlock));
    for (int b = 0; b < totalBlocks; ++b) {
        if (b == 0)
            renderBlock(inst, buffer, { noteOn(note, 100) });
        else
            renderBlock(inst, buffer);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
            const float* data = buffer.getReadPointer(ch);
            out.insert(out.end(), data, data + buffer.getNumSamples());
        }
    }
    return out;
}

struct RenderedSfz {
    bool loaded = false;
    bool pcm16 = false;
    bool scaled = false;
    std::size_t bankBytes = 0;
    std::vector<float> samples;
};

/** Loads `sfz` with 16-bit storage enabled or forced to float, then renders a note. */
RenderedSfz loadAndRenderSfz(te::Edit& edit, const juce::File& sfz, int note, int totalBlocks,
                             bool forceFloat)
{
    StarterInstrumentPlugin::setForceFloatSfzSamplesForTest(forceFloat);
    StarterInstrumentPlugin::clearBankCacheForTest();
    RenderedSfz result;
    {
        TestInstrument inst(edit);
        if (inst.valid() && inst->loadSfzFile(sfz)) {
            result.loaded = true;
            result.pcm16 = inst->isLoadedRegionPcm16ForTest(0);
            result.scaled = inst->isLoadedRegionScaledForTest(0);
            result.bankBytes = inst->getLoadedBankBytesForTest();
            result.samples = renderSfzCapture(inst.get(), note, totalBlocks);
        }
    }
    StarterInstrumentPlugin::setForceFloatSfzSamplesForTest(false);
    StarterInstrumentPlugin::clearBankCacheForTest();
    return result;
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

        // Saved, or copied, before the bank is read: the copy still knows its sound.
        StarterInstrumentPlugin::clearBankCacheForTest();
        TestInstrument early(edit), later(edit);
        bool kept = false;
        if (early.valid() && later.valid()) {
            const bool started = early->loadSfzFileAsync(sfz);
            const bool still = early->isSfzLoadInProgress();
            const auto saved = early->state.createCopy();
            later->restorePluginStateFromValueTree(saved);
            const auto deadline = juce::Time::getMillisecondCounter() + 5000;
            while ((early->isSfzLoadInProgress() || later->isSfzLoadInProgress()) && juce::Time::getMillisecondCounter() < deadline)
                juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
            kept = started && still && later->isSfzLoaded() && later->getLoadedSfzFile() == sfz;
        }
        check("Sfz_ASongSavedWhileASoundLoadsKeepsTheSound", kept);

        // Exported before the bank is read: the render waits for it, on a worker as on the message thread.
        if (auto* track = session.getProjectController().addMidiTrack("Still Loading")) {
            const te::TimeRange range(te::TimePosition(), te::TimePosition::fromSeconds(1.0));
            auto clip = track->insertMIDIClip("Note", range, nullptr);
            clip->getSequence().addNote(60, te::BeatPosition(), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
            auto plugin = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::create());
            track->pluginList.insertPlugin(plugin, 0, nullptr);
            auto* synth = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
            const auto render = [&](const juce::String& name, bool onWorker) -> juce::AudioBuffer<float> {
                const auto file = folder.getChildFile(name);
                std::atomic<bool> done { false };
                const auto run = [&] { analysis::renderRangeToWav(edit, { track }, false, range, file); done = true; };
                if (onWorker) {
                    EditWorker worker("Test render", run);
                    const auto until = juce::Time::getMillisecondCounter() + 10000;
                    while (! done && juce::Time::getMillisecondCounter() < until)
                        juce::MessageManager::getInstance()->runDispatchLoopUntil(10);
                } else {
                    run();
                }
                juce::AudioBuffer<float> audio;
                double rate = 0.0;
                readWav(file, audio, rate);
                return audio;
            };
            /** How far two renders are apart, against how loud the first is. */
            const auto apart = [](const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b) {
                if (a.getNumSamples() == 0 || a.getNumSamples() != b.getNumSamples())
                    return 1.0f;
                auto rest = a;
                rest.addFrom(0, 0, b, 0, 0, b.getNumSamples(), -1.0f);
                return rest.getRMSLevel(0, 0, rest.getNumSamples()) / juce::jmax(1.0e-6f, a.getRMSLevel(0, 0, a.getNumSamples()));
            };
            const auto whileLoading = [&](const juce::String& name, bool onWorker) {
                synth->clearSfz();
                StarterInstrumentPlugin::clearBankCacheForTest();
                StarterInstrumentPlugin::setLoadDelayForTest(300);
                synth->loadSfzFileAsync(sfz);
                const bool loading = synth->isBankLoading();
                const auto data = render(name, onWorker);
                StarterInstrumentPlugin::setLoadDelayForTest(0);
                const auto until = juce::Time::getMillisecondCounter() + 5000;
                while (synth->isBankLoading() && juce::Time::getMillisecondCounter() < until)
                    juce::MessageManager::getInstance()->runDispatchLoopUntil(10);
                return loading ? data : juce::AudioBuffer<float>();
            };

            synth->loadSfzFile(sfz);
            const auto wanted = render("loaded.wav", false);
            synth->clearSfz();
            const auto without = render("without.wav", false);
            const float other = apart(wanted, without), here = apart(wanted, whileLoading("here.wav", false)),
                        worker = apart(wanted, whileLoading("worker.wav", true));
            check("Sfz_TheRenderTestHearsTheSound (" + juce::String(other, 3) + ")", other > 0.3f);
            check("Sfz_ARenderWaitsForASoundThatStillLoads (" + juce::String(here, 3) + ")", here < 0.01f);
            check("Sfz_ARenderOnAWorkerWaitsToo (" + juce::String(worker, 3) + ")", worker < 0.01f);
            session.getProjectController().deleteTrack(*track);
        }

        folder.deleteRecursively();
    }

    // N6b: SFZ velocity gain follows the SFZ spec (squared curve), amp_velcurve, amplitude.
    // Every level is measured against the same region at velocity 127, where the gain is 1.
    {
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusN6b_" + juce::Uuid().toString());
        const auto plain = writeToneSfz(folder, "plain.sfz", "");
        const auto veltrack50 = writeToneSfz(folder, "veltrack50.sfz", "amp_veltrack=50");
        const auto velcurve = writeToneSfz(folder, "velcurve.sfz", "amp_velcurve_64=0.8");
        const auto amplitude50 = writeToneSfz(folder, "amplitude50.sfz", "amplitude=50");
        const bool wrote = plain.existsAsFile() && veltrack50.existsAsFile()
                           && velcurve.existsAsFile() && amplitude50.existsAsFile();

        const float reference = wrote ? sfzNotePeak(edit, plain, 60, 127) : -1.0f;

        {
            const double want = 20.0 * std::log10(std::pow(64.0 / 127.0, 2.0));
            const double got = decibelsAgainst(wrote ? sfzNotePeak(edit, plain, 60, 64) : -1.0f, reference);
            check("Sfz_VelocityGainIsSquaredCurveByDefault (vel 64 renders "
                      + juce::String(got, 2) + " dB, spec " + juce::String(want, 2) + " dB)",
                  wrote && std::abs(got - want) <= 0.5);
        }

        {
            const double want = 20.0 * std::log10(1.0 - 0.5 * (1.0 - std::pow(64.0 / 127.0, 2.0)));
            const double got = decibelsAgainst(wrote ? sfzNotePeak(edit, veltrack50, 60, 64) : -1.0f, reference);
            check("Sfz_AmpVeltrack50GivesSpecGainAtVel64 (vel 64 renders "
                      + juce::String(got, 2) + " dB, spec " + juce::String(want, 2) + " dB)",
                  wrote && std::abs(got - want) <= 0.5);
        }

        {
            const double want = 20.0 * std::log10(0.8);
            const double got = decibelsAgainst(wrote ? sfzNotePeak(edit, velcurve, 60, 64) : -1.0f, reference);
            check("Sfz_AmpVelcurvePointSetsGainAtVel64 (vel 64 renders "
                      + juce::String(got, 2) + " dB, want " + juce::String(want, 2) + " dB)",
                  wrote && std::abs(got - want) <= 0.5);
        }

        {
            const double want = 20.0 * std::log10(0.5);
            const double got = decibelsAgainst(wrote ? sfzNotePeak(edit, amplitude50, 60, 127) : -1.0f, reference);
            check("Sfz_AmplitudeOpcodeHalvesRegionGain (renders "
                      + juce::String(got, 2) + " dB, want " + juce::String(want, 2) + " dB)",
                  wrote && std::abs(got - want) <= 0.5);
        }

        folder.deleteRecursively();
    }

    // N6b: amp_veltrack_oncc with its curve, velocity crossfades, and banks made only of generators.
    {
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusN6bCc_" + juce::Uuid().toString());
        const auto plain = writeToneSfz(folder, "plain.sfz", "");
        const auto cc99 = writeToneSfz(folder, "cc99.sfz", "amp_veltrack_oncc99=-100 amp_veltrack_curvecc99=2",
                                       "set_hdcc99=0.73");
        const bool wrote = plain.existsAsFile() && cc99.existsAsFile();

        // set_hdcc99=0.73 starts CC 99 near 93. The inverted curve takes 1 - 0.73 = 27% of the -100
        // mod, so the veltrack is 100 - 27 = 73%, not the 27% the linear reading gives.
        const float reference = wrote ? sfzNotePeak(edit, plain, 60, 127) : -1.0f;
        const double want = 20.0 * std::log10(1.0 - 0.73 * (1.0 - std::pow(64.0 / 127.0, 2.0)));
        const double got = decibelsAgainst(wrote ? sfzNotePeak(edit, cc99, 60, 64) : -1.0f, reference);
        check("Sfz_AmpVeltrackOnCcWithInvertedCurveGivesSpecGainAtVel64 (vel 64 renders "
                  + juce::String(got, 2) + " dB, spec " + juce::String(want, 2) + " dB)",
              wrote && std::abs(got - want) <= 0.5);
        folder.deleteRecursively();
    }

    {
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusN6bXfade_" + juce::Uuid().toString());
        const auto plain = writeToneSfz(folder, "plain.sfz", "");
        // Both regions cover velocity 1 to 127. The first fades out from 40 to 90, the second fades in
        // over the same span. Only one sounds at 30 and 110; at 65 the two half gains sum back to one.
        const auto pair = writeSfzText(folder, "pair.sfz",
            "<region> sample=tone.wav pitch_keycenter=60 lokey=0 hikey=127 lovel=1 hivel=127"
            " xfout_lovel=40 xfout_hivel=90 xf_velcurve=gain\n"
            "<region> sample=tone.wav pitch_keycenter=60 lokey=0 hikey=127 lovel=1 hivel=127"
            " xfin_lovel=40 xfin_hivel=90 xf_velcurve=gain\n");
        const bool wrote = plain.existsAsFile() && pair.existsAsFile();

        for (const int velocity : { 30, 65, 110 }) {
            const float single = wrote ? sfzNotePeak(edit, plain, 60, velocity) : -1.0f;
            const float both = wrote ? sfzNotePeak(edit, pair, 60, velocity) : -1.0f;
            const double diff = decibelsAgainst(both, single);
            check("Sfz_VelocityCrossfadeAtVel" + juce::String(velocity)
                      + "MatchesOneRegionLevel (pair minus single region " + juce::String(diff, 2) + " dB)",
                  wrote && std::abs(diff) <= 0.5);
        }

        folder.deleteRecursively();
    }

    {
        // A bank whose only region is a generator (`*sine`) has no sample to play. The loader refuses it
        // so the patch resolver moves on to the next candidate. A generator beside a sample still plays.
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusN6bStub_" + juce::Uuid().toString());
        const auto tone = writeToneSfz(folder, "tone.sfz", "");
        const auto stub = writeSfzText(folder, "stub.sfz", "<region> sample=*sine\n");
        const auto mixed = writeSfzText(folder, "mixed.sfz",
            "<region> sample=*sine\n<region> sample=tone.wav pitch_keycenter=60 lokey=0 hikey=127\n");
        const bool wrote = tone.existsAsFile() && stub.existsAsFile() && mixed.existsAsFile();

        bool syncLoaded = true;
        bool asyncStarted = false;
        bool asyncFailed = false;
        bool notLoading = false;
        bool noActiveBank = false;
        bool errorSaysNoRegions = false;

        if (wrote) {
            TestInstrument inst(edit);
            if (inst.valid()) {
                syncLoaded = inst->loadSfzFile(stub);
                asyncStarted = inst->loadSfzFileAsync(stub, {});

                auto* mm = juce::MessageManager::getInstance();
                const auto deadline = juce::Time::getMillisecondCounter() + 5000;
                while (inst->isSfzLoadInProgress() && juce::Time::getMillisecondCounter() < deadline)
                    mm->runDispatchLoopUntil(20);

                asyncFailed = asyncStarted && !inst->isSfzLoadInProgress();
                notLoading = !inst->isBankLoading();
                noActiveBank = !inst->isSfzLoaded() && inst->getLoadedSfzFile() != stub;
                errorSaysNoRegions = inst->getLastSfzError().contains("SFZ has no sample regions");
            }
        }

        check("Sfz_GeneratorOnlyBankIsRefusedByLoader (sync loaded " + juce::String(syncLoaded ? "yes" : "no")
                  + ", async failed " + juce::String(asyncFailed ? "yes" : "no") + ")",
              wrote && !syncLoaded && asyncFailed && notLoading && noActiveBank && errorSaysNoRegions);

        const float mixedPeak = wrote ? sfzNotePeak(edit, mixed, 60, 100) : -1.0f;
        check("Sfz_BankWithGeneratorAndSampleStillPlaysTheSample (peak " + juce::String(mixedPeak, 4) + ")",
              wrote && mixedPeak > 0.0f);

        folder.deleteRecursively();
    }

    // N6d: a bank's `<control>` note_offset and octave_offset move every incoming note, and the
    // plugin's kpatch offset adds to them. The key layout helper reports sample and keyswitch keys.
    {
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusN6d_" + juce::Uuid().toString());
        const auto noteOffsetSfz = writeToneSfz(folder, "note_offset.sfz",
                                                "lokey=52 hikey=52 pitch_keycenter=52", "note_offset=12");
        const auto octaveOffsetSfz = writeToneSfz(folder, "octave_offset.sfz",
                                                  "lokey=52 hikey=52 pitch_keycenter=52", "octave_offset=1");
        const auto plainSfz = writeToneSfz(folder, "plain.sfz", "lokey=52 hikey=52 pitch_keycenter=52");

        const float noteOffset40 = noteOffsetSfz.existsAsFile() ? sfzNotePeak(edit, noteOffsetSfz, 40, 100) : -1.0f;
        const float noteOffset52 = noteOffsetSfz.existsAsFile() ? sfzNotePeak(edit, noteOffsetSfz, 52, 100) : -1.0f;
        check("Sfz_NoteOffset12MakesNote40SoundTheKey52Region (peak " + juce::String(noteOffset40, 4) + ")",
              noteOffset40 > 0.0f);
        check("Sfz_NoteOffset12SilencesNote52OnTheKey52Region (peak " + juce::String(noteOffset52, 4) + ")",
              noteOffset52 == 0.0f);

        const float octave40 = octaveOffsetSfz.existsAsFile() ? sfzNotePeak(edit, octaveOffsetSfz, 40, 100) : -1.0f;
        const float octave52 = octaveOffsetSfz.existsAsFile() ? sfzNotePeak(edit, octaveOffsetSfz, 52, 100) : -1.0f;
        check("Sfz_OctaveOffset1MakesNote40SoundTheKey52Region (peak " + juce::String(octave40, 4) + ")",
              octave40 > 0.0f);
        check("Sfz_OctaveOffset1SilencesNote52OnTheKey52Region (peak " + juce::String(octave52, 4) + ")",
              octave52 == 0.0f);

        // The plugin's kpatch offset, with no offset in the bank's own control section.
        float pluginOffset40 = -1.0f;
        float pluginOffset52 = -1.0f;
        if (plainSfz.existsAsFile()) {
            {
                TestInstrument inst(edit);
                juce::AudioBuffer<float> buffer(2, kBlock);
                if (inst.valid() && inst->loadSfzFile(plainSfz)) {
                    inst->setSfzNoteOffset(12);
                    renderBlock(inst.get(), buffer, { noteOn(40, 100) });
                    pluginOffset40 = std::max(blockPeak(buffer), renderUntilSilent(inst.get(), buffer, 400));
                }
            }
            {
                TestInstrument inst(edit);
                juce::AudioBuffer<float> buffer(2, kBlock);
                if (inst.valid() && inst->loadSfzFile(plainSfz)) {
                    inst->setSfzNoteOffset(12);
                    renderBlock(inst.get(), buffer, { noteOn(52, 100) });
                    pluginOffset52 = std::max(blockPeak(buffer), renderUntilSilent(inst.get(), buffer, 400));
                }
            }
        }
        check("Sfz_PluginKpatchOffset12MakesNote40SoundTheKey52Region (peak "
                  + juce::String(pluginOffset40, 4) + ")",
              pluginOffset40 > 0.0f);
        check("Sfz_PluginKpatchOffset12SilencesNote52OnTheKey52Region (peak "
                  + juce::String(pluginOffset52, 4) + ")",
              pluginOffset52 == 0.0f);

        // The big libraries have ten thousand regions and a megabyte of text. Reading that took 45 seconds, twice.
        juce::MemoryOutputStream big;
        big << "#define $KEY lokey\n#define $LEVEL hivel\n";
        for (int i = 0; i < 9000; ++i)
            big << "<region> sample=gone_" << i << ".wav $KEY=40 hikey=41 lovel=" << (1 + i % 100) << " $LEVEL=127 volume=-6 // tuned later\n";
        big << "<region> sample=tone.wav lokey=72 hikey=73";
        const auto many = writeSfzText(folder, "many_regions.sfz", big.toString());
        const auto from = juce::Time::getMillisecondCounterHiRes();
        const auto keys = StarterInstrumentPlugin::sfzFileKeyLayout(many);
        const auto took = juce::Time::getMillisecondCounterHiRes() - from;
        check("Sfz_ReadsAMegabyteOfRegionsQuickly (" + juce::String(took, 0) + " ms, keys " + juce::String(keys.lowKey) + " to "
                  + juce::String(keys.highKey) + ")",
              keys.lowKey == 72 && keys.highKey == 73 && took < 6000.0);

        // The bank file beside the folder says where the samples are.
        const auto programs = folder.getChildFile("Programs");
        programs.createDirectory();
        folder.getChildFile("Shiny.bank.xml").replaceWithText("<Key>12</Key>\n<AriaBank name=\"Shiny\">\n <Define name=\"$from\" value=\"..\"/>\n"
                                                              " <Define name=\"$own\" value=\"bank\"/>\n</AriaBank>");
        const auto shiny = writeSfzText(programs, "main.sfz", "#define $own tone\n<control> default_path=$from/\n<region> sample=$own.wav lokey=50 hikey=51");
        const auto shinyKeys = StarterInstrumentPlugin::sfzFileKeyLayout(shiny);
        check("Sfz_BankFileNamesTheSampleFolder (keys " + juce::String(shinyKeys.lowKey) + " to " + juce::String(shinyKeys.highKey) + ")",
              shinyKeys.valid && shinyKeys.lowKey == 50 && shinyKeys.highKey == 51);

        // A Black And Blue shaped bank: sample keys 35 to 84, keyswitches 27 to 31 in a global section.
        const auto blackAndBlue = writeSfzText(folder, "black_and_blue_shape.sfz",
            "<global> sw_lokey=27 sw_hikey=31 sw_default=31\n<group>\n"
            "<region> sample=tone.wav lokey=35 hikey=84 pitch_keycenter=35\n");
        const auto layout = blackAndBlue.existsAsFile() ? StarterInstrumentPlugin::sfzFileKeyLayout(blackAndBlue)
                                                        : StarterInstrumentPlugin::SfzKeyLayout {};
        check("Sfz_KeyLayoutReportsSampleKeys35To84AndKeyswitches27To31 (valid "
                  + juce::String(layout.valid ? "yes" : "no") + ", keys " + juce::String(layout.lowKey)
                  + " to " + juce::String(layout.highKey) + ", keyswitches " + juce::String(layout.swLow)
                  + " to " + juce::String(layout.swHigh) + ")",
              layout.valid && layout.lowKey == 35 && layout.highKey == 84
                  && layout.swLow == 27 && layout.swHigh == 31);

        folder.deleteRecursively();
    }

    // N6b: the built-in presets that pack players fall back to get louder with velocity, and
    // velocity 127 keeps its level. The 127 reference is the peak in dBFS measured on the build
    // before card N6b, where velocity 127 is unchanged (the amp law a + b * v is 1 there). The
    // render is deterministic, so the reference is the measured level, to 0.01 dB.
    // Re-pinned in RB (report 71): batch A removed the output tanh(x * 0.92) (spec section 2), so each
    // preset's velocity-127 peak rose 0.9 to 1.7 dB. Were -5.51, -13.48, -11.24 and -8.02.
    {
        struct PresetCase {
            int preset;
            int note;
            const char* name;
            double referencePeakDb;
        };
        const std::array<PresetCase, 4> cases { {
            { 4, 40, "Bass", -3.85 },
            { 1, 60, "Keys", -12.62 },
            { 2, 60, "Pad", -10.30 },
            { 3, 36, "Drums", -6.80 },
        } };

        for (const auto& c : cases) {
            const float peak70 = presetNotePeak(edit, c.preset, c.note, 70);
            const float peak100 = presetNotePeak(edit, c.preset, c.note, 100);
            const float peak127 = presetNotePeak(edit, c.preset, c.note, 127);

            const double louder = decibelsAgainst(peak100, peak70);
            check(juce::String("BuiltInVelocity_") + c.name
                      + "_Vel100AtLeast2p5DbLouderThanVel70 (measured " + juce::String(louder, 2) + " dB)",
                  louder >= 2.5);

            const double level127 = decibelsAgainst(peak127, 1.0f);
            check(juce::String("BuiltInVelocity_") + c.name
                      + "_Vel127LevelUnchangedWithin0p1Db (measured " + juce::String(level127, 2)
                      + " dB, reference " + juce::String(c.referencePeakDb, 2) + " dB)",
                  std::abs(level127 - c.referencePeakDb) <= 0.1);
        }
    }

    // K2: the SFZ opcodes the player now reads. ampeg_delay, ampeg_hold, ampeg_decay with
    // ampeg_sustain, tune and transpose, offset, fil_type with cutoff, note_polyphony and bend_up.
    // The tone is one second of 440 Hz at half scale, played at its key centre.
    {
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusK2_" + juce::Uuid().toString());
        const auto plain = writeToneSfz(folder, "plain.sfz", "");
        const auto delayed = writeToneSfz(folder, "delay.sfz", "ampeg_delay=0.1");
        const auto decaying = writeToneSfz(folder, "decay.sfz", "ampeg_decay=0.05 ampeg_sustain=25");
        const auto held = writeToneSfz(folder, "hold.sfz", "ampeg_hold=0.2 ampeg_decay=0.02 ampeg_sustain=0");
        const auto transposed = writeToneSfz(folder, "transpose.sfz", "transpose=12");
        const auto tuned = writeToneSfz(folder, "tune.sfz", "tune=1200");
        const auto offsetSfz = writeToneSfz(folder, "offset.sfz", "offset=22050");
        const auto lowPass = writeToneSfz(folder, "lpf.sfz", "cutoff=150");
        const auto highPass = writeToneSfz(folder, "hpf.sfz", "fil_type=hpf_2p cutoff=150");
        const auto polyphonyOne = writeToneSfz(folder, "polyphony.sfz", "note_polyphony=1");
        const auto bendOctave = writeToneSfz(folder, "bend.sfz", "bend_up=1200");
        const auto tuneOnCc = writeToneSfz(folder, "tune_oncc.sfz", "tune_oncc1=1200");
        const auto modulatedCutoff = writeToneSfz(folder, "cutoff_mod.sfz", "cutoff=150 var02_cutoff=9000 var02_oncc90=1");

        // Peak of a held note 60 between fromSec and toSec after its note-on, on a fresh instance.
        const auto windowPeak = [&edit](const juce::File& sfz, double fromSec, double toSec) -> float {
            TestInstrument inst(edit);
            juce::AudioBuffer<float> buffer(2, kBlock);
            if (!sfz.existsAsFile() || !inst.valid() || !inst->loadSfzFile(sfz))
                return -1.0f;
            const int fromBlock = static_cast<int>(fromSec * kSampleRate / kBlock);
            const int toBlock = blocksFor(toSec);
            float peak = 0.0f;
            for (int b = 0; b < toBlock; ++b) {
                if (b == 0)
                    renderBlock(inst.get(), buffer, { noteOn(60, 100) });
                else
                    renderBlock(inst.get(), buffer);
                if (b >= fromBlock)
                    peak = std::max(peak, blockPeak(buffer));
            }
            return peak;
        };

        // Seconds a held note 60 sounds before its voice ends, or -1.
        const auto lifetime = [&edit](const juce::File& sfz, const Messages& before = {}) -> double {
            TestInstrument inst(edit);
            juce::AudioBuffer<float> buffer(2, kBlock);
            if (!sfz.existsAsFile() || !inst.valid() || !inst->loadSfzFile(sfz))
                return -1.0;
            auto first = before;
            first.push_back(noteOn(60, 100));
            renderBlock(inst.get(), buffer, first);
            for (int b = 1; b < blocksFor(3.0); ++b) {
                renderBlock(inst.get(), buffer);
                if (inst->getActiveVoiceCount() == 0)
                    return static_cast<double>(b + 1) * kBlock / kSampleRate;
            }
            return -1.0;
        };

        const float plainEarly = windowPeak(plain, 0.15, 0.3);
        const float plainMid = windowPeak(plain, 0.5, 0.6);
        const float plainHold = windowPeak(plain, 0.1, 0.18);

        const float delayFirst = windowPeak(delayed, 0.0, 0.08);
        const float delayLater = windowPeak(delayed, 0.15, 0.3);
        check("SfzK2_AmpegDelayKeepsTheFirst80msSilent (peak " + juce::String(delayFirst, 4) + ")",
              delayFirst == 0.0f);
        check("SfzK2_AmpegDelaySoundsAfterTheDelay (peak " + juce::String(delayLater, 4) + ", plain "
                  + juce::String(plainEarly, 4) + ")",
              plainEarly > 0.0f && delayLater > 0.5f * plainEarly);

        const double sustainDb = decibelsAgainst(windowPeak(decaying, 0.5, 0.6), plainMid);
        check("SfzK2_AmpegSustain25SettlesNear-12dB (measured " + juce::String(sustainDb, 2) + " dB)",
              std::abs(sustainDb + 12.04) <= 1.0);

        const double holdDb = decibelsAgainst(windowPeak(held, 0.1, 0.18), plainHold);
        const float holdAfter = windowPeak(held, 0.5, 0.6);
        check("SfzK2_AmpegHoldKeepsFullLevelFor200ms (measured " + juce::String(holdDb, 2) + " dB)",
              std::abs(holdDb) <= 1.0);
        check("SfzK2_AmpegHoldThenSustain0IsSilentAfterwards (peak " + juce::String(holdAfter, 5) + ")",
              holdAfter >= 0.0f && holdAfter < 0.01f * plainMid);

        const double plainLife = lifetime(plain);
        const double transposeLife = lifetime(transposed);
        const double tuneLife = lifetime(tuned);
        const double offsetLife = lifetime(offsetSfz);
        check("SfzK2_PlainToneLastsAboutOneSecond (" + juce::String(plainLife, 3) + " s)",
              plainLife >= 0.95 && plainLife <= 1.06);
        check("SfzK2_Transpose12PlaysAnOctaveUp (" + juce::String(transposeLife, 3) + " s)",
              transposeLife >= 0.45 && transposeLife <= 0.56);
        check("SfzK2_Tune1200PlaysAnOctaveUp (" + juce::String(tuneLife, 3) + " s)",
              tuneLife >= 0.45 && tuneLife <= 0.56);
        check("SfzK2_OffsetHalfTheSampleStartsHalfwayIn (" + juce::String(offsetLife, 3) + " s)",
              offsetLife >= 0.45 && offsetLife <= 0.56);

        const double lowPassDb = decibelsAgainst(windowPeak(lowPass, 0.2, 0.4), windowPeak(plain, 0.2, 0.4));
        const double highPassDb = decibelsAgainst(windowPeak(highPass, 0.2, 0.4), windowPeak(plain, 0.2, 0.4));
        check("SfzK2_Cutoff150LowPassesA440HzToneBy12dBOrMore (measured " + juce::String(lowPassDb, 2) + " dB)",
              lowPassDb <= -12.0 && lowPassDb > -60.0);
        check("SfzK2_HighPass150KeepsA440HzToneWithin1dB (measured " + juce::String(highPassDb, 2) + " dB)",
              std::abs(highPassDb) <= 1.0);
        const double modulatedDb = decibelsAgainst(windowPeak(modulatedCutoff, 0.2, 0.4), windowPeak(plain, 0.2, 0.4));
        check("SfzK2_CutoffWithModulationThePlayerCannotFollowIsBypassed (measured " + juce::String(modulatedDb, 2)
                  + " dB)",
              std::abs(modulatedDb) <= 0.5);

        int polyVoices = -1;
        int plainVoices = -1;
        for (int pass = 0; pass < 2; ++pass) {
            TestInstrument inst(edit);
            juce::AudioBuffer<float> buffer(2, kBlock);
            const auto& sfz = pass == 0 ? polyphonyOne : plain;
            if (!sfz.existsAsFile() || !inst.valid() || !inst->loadSfzFile(sfz))
                continue;
            renderBlock(inst.get(), buffer, { noteOn(60, 100) });
            for (int b = 0; b < blocksFor(0.05); ++b)
                renderBlock(inst.get(), buffer);
            renderBlock(inst.get(), buffer, { noteOn(60, 100) });
            for (int b = 0; b < blocksFor(0.3); ++b)
                renderBlock(inst.get(), buffer);
            (pass == 0 ? polyVoices : plainVoices) = inst->getActiveVoiceCount();
        }
        check("SfzK2_NotePolyphony1LeavesOneVoiceAfterARepeatedNote (voices " + juce::String(polyVoices)
                  + ", without the opcode " + juce::String(plainVoices) + ")",
              polyVoices == 1);

        const Messages fullBend { juce::MidiMessage::pitchWheel(1, 16383) };
        const double bendOctaveLife = lifetime(bendOctave, fullBend);
        const double bendPlainLife = lifetime(plain, fullBend);
        check("SfzK2_BendUp1200MakesFullBendAnOctave (" + juce::String(bendOctaveLife, 3) + " s)",
              bendOctaveLife >= 0.45 && bendOctaveLife <= 0.58);
        check("SfzK2_WithoutBendUpFullBendIsTwoSemitones (" + juce::String(bendPlainLife, 3) + " s)",
              bendPlainLife >= 0.85 && bendPlainLife <= 0.97);

        const double tuneCcUp = lifetime(tuneOnCc, { juce::MidiMessage::controllerEvent(1, 1, 127) });
        const double tuneCcRest = lifetime(tuneOnCc);
        check("SfzK2_TuneOncc1At127PlaysAnOctaveUp (" + juce::String(tuneCcUp, 3) + " s, at 0 "
                  + juce::String(tuneCcRest, 3) + " s)",
              tuneCcUp >= 0.45 && tuneCcUp <= 0.56 && tuneCcRest >= 0.95 && tuneCcRest <= 1.06);

        folder.deleteRecursively();
    }

    // I16: SFZ samples whose file is 16-bit integer PCM stay packed as int16 in memory and
    // render bit for bit like the float buffer they replace.
    {
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusI16_" + juce::Uuid().toString());
        const auto wav16 = writePcmTestWav(folder, "tone16.wav", 16, false);
        const auto sfz16 = writePcmTestSfz(folder, "tone16.sfz", "tone16.wav");
        const bool wrote16 = wav16.existsAsFile() && sfz16.existsAsFile();

        const auto packed = wrote16 ? loadAndRenderSfz(edit, sfz16, 60, 4, false) : RenderedSfz {};
        const auto floats = wrote16 ? loadAndRenderSfz(edit, sfz16, 60, 4, true) : RenderedSfz {};
        const double byteRatio = floats.bankBytes > 0
                                     ? static_cast<double>(packed.bankBytes) / static_cast<double>(floats.bankBytes)
                                     : 0.0;
        check("I16-1 a 16-bit SFZ sample is kept as 16-bit",
              wrote16 && packed.loaded && floats.loaded && packed.pcm16 && ! floats.pcm16
                  && ! packed.scaled && byteRatio >= 0.45 && byteRatio <= 0.55);

        auto comparePackedAndFloat = [&](const juce::File& sfz, int note, int blocks) {
            if (! sfz.existsAsFile())
                return false;
            const auto packedRender = loadAndRenderSfz(edit, sfz, note, blocks, false);
            const auto floatRender = loadAndRenderSfz(edit, sfz, note, blocks, true);
            float peak = 0.0f;
            for (const float s : packedRender.samples)
                peak = std::max(peak, std::abs(s));
            return packedRender.loaded && floatRender.loaded && packedRender.pcm16
                   && ! floatRender.pcm16 && ! packedRender.samples.empty()
                   && packedRender.samples == floatRender.samples && peak > 0.01f;
        };
        const auto looped16 = writePcmTestSfz(folder, "tone16loop.sfz", "tone16.wav",
                                              "loop_mode=loop_continuous loop_start=1000 loop_end=6000");
        const bool rootSame = comparePackedAndFloat(sfz16, 60, 32);
        const bool upSame = comparePackedAndFloat(sfz16, 67, 32);
        const bool loopSame = comparePackedAndFloat(looped16, 60, 120);
        check("I16-2 16-bit playback is unchanged", wrote16 && rootSame && upSame && loopSame);

        const auto wav24 = writePcmTestWav(folder, "tone24.wav", 24, false);
        const auto wav32 = writePcmTestWav(folder, "tone32f.wav", 32, true);
        const auto sfz32 = writePcmTestSfz(folder, "tone32f.sfz", "tone32f.wav");
        auto floatSampleUnchanged = [&](const juce::File& wav, const juce::File& sfz) {
            if (! wav.existsAsFile() || ! sfz.existsAsFile())
                return false;
            const auto stored = loadAndRenderSfz(edit, sfz, 60, 16, false);
            const auto forced = loadAndRenderSfz(edit, sfz, 60, 16, true);
            float peak = 0.0f;
            for (const float s : stored.samples)
                peak = std::max(peak, std::abs(s));
            return stored.loaded && forced.loaded && ! stored.pcm16 && ! forced.pcm16
                   && stored.bankBytes == forced.bankBytes && stored.bankBytes > 0
                   && ! stored.samples.empty() && stored.samples == forced.samples
                   && peak > 0.01f;
        };
        check("I16-3 floating-point samples stay float", floatSampleUnchanged(wav32, sfz32));

        // A 24-bit sample is held in 16 bits with a scale for each short block: half the memory, and
        // what the rounding adds stays far below the note, also where the note is quiet.
        for (const auto& [name, extra] : { std::pair { "", "" }, std::pair { ", looped", "loop_mode=loop_continuous loop_start=1000 loop_end=6000" } }) {
            const auto sfz = writePcmTestSfz(folder, "tone24b.sfz", "tone24.wav", extra);
            const auto small = loadAndRenderSfz(edit, sfz, 63, 40, false);
            const auto full = loadAndRenderSfz(edit, sfz, 63, 40, true);
            double worst = 0.0, peak = 0.0;
            for (std::size_t i = 0; i < juce::jmin(small.samples.size(), full.samples.size()); ++i) {
                worst = juce::jmax(worst, static_cast<double>(std::abs(small.samples[i] - full.samples[i])));
                peak = juce::jmax(peak, static_cast<double>(std::abs(full.samples[i])));
            }
            const double below = juce::Decibels::gainToDecibels(worst / juce::jmax(1.0e-9, peak), -200.0);
            const double share = static_cast<double>(small.bankBytes) / static_cast<double>(juce::jmax<std::size_t>(1, full.bankBytes));
            check("I16-4 a 24-bit sample takes half the memory and sounds the same" + juce::String(name) + " (" + juce::String(share, 2) + " of it, "
                      + juce::String(below, 1) + " dB)",
                  wav24.existsAsFile() && small.scaled && ! full.pcm16 && small.samples.size() == full.samples.size() && peak > 0.01
                      && share > 0.48 && share < 0.56 && below < -90.0);
        }

        // Played three semitones up, a 6 kHz tone keeps its level and gets little beside itself.
        {
            const auto wav = writePcmTestWav(folder, "high.wav", 24, false, 6000.0, 0.0f);
            const auto high = writePcmTestSfz(folder, "high.sfz", "high.wav");
            const auto toneOf = [&](int note) {
                const auto rendered = loadAndRenderSfz(edit, high, note, 40, false);
                const double hz = 6000.0 * std::pow(2.0, (note - 60) / 12.0);
                double sine = 0.0, cosine = 0.0, all = 0.0;
                int count = 0;
                for (int block = 20; block < 40; ++block)
                    for (int i = 0; i < kBlock; ++i, ++count) {
                        const auto at = static_cast<std::size_t>(block * 2 * kBlock + i);
                        const double value = at < rendered.samples.size() ? rendered.samples[at] : 0.0;
                        const double phase = juce::MathConstants<double>::twoPi * hz * (block * kBlock + i) / kSampleRate;
                        sine += value * std::sin(phase);
                        cosine += value * std::cos(phase);
                        all += value * value;
                    }
                const double tone = 2.0 * (sine * sine + cosine * cosine) / count;
                return std::pair { 10.0 * std::log10(juce::jmax(1.0e-20, tone)), 10.0 * std::log10(juce::jmax(1.0e-20, all - tone) / juce::jmax(1.0e-20, tone)) };
            };
            const auto own = toneOf(60), up = toneOf(63);
            check("I16-5 a high tone keeps its level and stays clean when it is played higher (" + juce::String(up.first - own.first, 2) + " dB, the rest "
                      + juce::String(up.second, 1) + " dB)",
                  wav.existsAsFile() && std::abs(up.first - own.first) < 0.15 && up.second < -35.0);
        }
        folder.deleteRecursively();
    }
}

} // namespace kantus::tests
