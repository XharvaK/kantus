#include "tests/SoundFontSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/ProjectController.h"

#include <cmath>
#include <cstring>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kTestSampleRate = 48000.0;
constexpr int kTestBlockSize = 256;

void appendU16(std::vector<juce::uint8>& out, int value)
{
    out.push_back(static_cast<juce::uint8>(value & 0xFF));
    out.push_back(static_cast<juce::uint8>((value >> 8) & 0xFF));
}

void appendU32(std::vector<juce::uint8>& out, juce::uint32 value)
{
    out.push_back(static_cast<juce::uint8>(value & 0xFF));
    out.push_back(static_cast<juce::uint8>((value >> 8) & 0xFF));
    out.push_back(static_cast<juce::uint8>((value >> 16) & 0xFF));
    out.push_back(static_cast<juce::uint8>((value >> 24) & 0xFF));
}

void appendFixedName(std::vector<juce::uint8>& out, const char* name, int length = 20)
{
    const int nameLength = static_cast<int>(std::strlen(name));
    for (int i = 0; i < length; ++i)
        out.push_back(i < nameLength ? static_cast<juce::uint8>(name[i]) : ' ');
}

std::vector<juce::uint8> makeChunk(const char* id, const std::vector<juce::uint8>& body)
{
    std::vector<juce::uint8> out;
    out.reserve(body.size() + 9);
    out.insert(out.end(), id, id + 4);
    appendU32(out, static_cast<juce::uint32>(body.size()));
    out.insert(out.end(), body.begin(), body.end());
    if ((body.size() & 1u) != 0)
        out.push_back(0);
    return out;
}

std::vector<juce::uint8> makeList(const char* type,
                                  std::initializer_list<std::vector<juce::uint8>> chunks)
{
    std::vector<juce::uint8> body;
    body.insert(body.end(), type, type + 4);
    for (const auto& chunk : chunks)
        body.insert(body.end(), chunk.begin(), chunk.end());
    return makeChunk("LIST", body);
}

/** Builds one mono preset with a single looping sample. The sample is a
    440 Hz sine, 100 ms long, so a held note must survive past its end. */
bool writeTestSf2(const juce::File& file, bool looped)
{
    constexpr int kFrames = 4800;
    constexpr int kLoopStart = 200;
    constexpr int kLoopEnd = kFrames - 200;

    std::vector<juce::uint8> pcm;
    pcm.reserve(static_cast<std::size_t>(kFrames) * 2);
    for (int i = 0; i < kFrames; ++i) {
        const double phase = 2.0 * juce::MathConstants<double>::pi * 440.0
                             * static_cast<double>(i) / kTestSampleRate;
        const auto sample = static_cast<int>(std::sin(phase) * 16000.0);
        appendU16(pcm, sample);
    }

    std::vector<juce::uint8> sampleHeaders;
    appendFixedName(sampleHeaders, "Test Tone");
    appendU32(sampleHeaders, 0);
    appendU32(sampleHeaders, kFrames);
    appendU32(sampleHeaders, kLoopStart);
    appendU32(sampleHeaders, kLoopEnd);
    appendU32(sampleHeaders, static_cast<juce::uint32>(kTestSampleRate));
    sampleHeaders.push_back(60);   // original pitch
    sampleHeaders.push_back(0);    // pitch correction
    appendU16(sampleHeaders, 0);   // sample link
    appendU16(sampleHeaders, 1);   // mono

    appendFixedName(sampleHeaders, "EOS");
    sampleHeaders.resize(sampleHeaders.size() + 26, 0);

    std::vector<juce::uint8> inst;
    appendFixedName(inst, "Test Instrument");
    appendU16(inst, 0);

    appendFixedName(inst, "EOI");
    inst.resize(inst.size() + 2, 0);

    std::vector<juce::uint8> ibag;
    appendU16(ibag, 0);
    appendU16(ibag, 0);
    appendU16(ibag, 2);
    appendU16(ibag, 0);

    std::vector<juce::uint8> igen;
    appendU16(igen, 53);       // sampleID
    appendU16(igen, 0);
    appendU16(igen, 54);       // sampleModes
    appendU16(igen, looped ? 1 : 0);
    appendU16(igen, 0);
    appendU16(igen, 0);

    std::vector<juce::uint8> pbag;
    appendU16(pbag, 0);
    appendU16(pbag, 0);
    appendU16(pbag, 1);
    appendU16(pbag, 0);

    std::vector<juce::uint8> pgen;
    appendU16(pgen, 41);       // instrument
    appendU16(pgen, 0);
    appendU16(pgen, 0);
    appendU16(pgen, 0);

    std::vector<juce::uint8> phdr;
    appendFixedName(phdr, "Test Piano");
    appendU16(phdr, 0);        // preset
    appendU16(phdr, 0);        // bank
    appendU16(phdr, 0);        // preset bag index
    appendU32(phdr, 0);
    appendU32(phdr, 0);
    appendU32(phdr, 0);

    appendFixedName(phdr, "EOP");
    phdr.resize(phdr.size() + 18, 0);

    auto body = std::vector<juce::uint8> { 's', 'f', 'b', 'k' };
    auto sdta = makeList("sdta", { makeChunk("smpl", pcm) });
    auto pdta = makeList("pdta",
                         {
                             makeChunk("phdr", phdr),
                             makeChunk("pbag", pbag),
                             makeChunk("pgen", pgen),
                             makeChunk("inst", inst),
                             makeChunk("ibag", ibag),
                             makeChunk("igen", igen),
                             makeChunk("shdr", sampleHeaders),
                         });
    body.insert(body.end(), sdta.begin(), sdta.end());
    body.insert(body.end(), pdta.begin(), pdta.end());

    std::vector<juce::uint8> riff;
    riff.insert(riff.end(), { 'R', 'I', 'F', 'F' });
    appendU32(riff, static_cast<juce::uint32>(body.size()));
    riff.insert(riff.end(), body.begin(), body.end());

    file.deleteFile();
    return file.replaceWithData(riff.data(), riff.size());
}

bool renderBlock(StarterInstrumentPlugin& instrument,
                 const juce::MidiMessage* message,
                 juce::AudioBuffer<float>& buffer)
{
    buffer.clear();
    te::MidiMessageArray midi;
    if (message != nullptr)
        midi.addMidiMessage(*message, 0.0, {});

    const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                     te::TimePosition::fromSeconds(0.05));
    te::PluginRenderContext context(&buffer, 0, buffer.getNumSamples(), &midi,
                                    0.0, range, true, false, false, false);
    instrument.applyToBuffer(context);
    return true;
}

te::Plugin::Ptr makeInstrument(te::Edit& edit)
{
    auto plugin = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
    if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get()))
        starter->baseClassInitialise({ te::TimePosition::fromSeconds(0.0),
                                       kTestSampleRate, kTestBlockSize });

    return plugin;
}

bool rendersAudibleNote(StarterInstrumentPlugin& instrument)
{
    juce::AudioBuffer<float> buffer(2, kTestBlockSize);
    const auto noteOn = juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100));
    renderBlock(instrument, &noteOn, buffer);
    return buffer.getMagnitude(0, buffer.getNumSamples()) > 1.0e-4f;
}

juce::File findGeneralUserGs()
{
    const auto documents = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    const auto candidates = {
        documents.getChildFile("Kantus/Content/GM/GeneralUserGS/GeneralUser-GS.sf2"),
        juce::File::getSpecialLocation(juce::File::userHomeDirectory)
            .getChildFile("Documents/Kantus/Content/GM/GeneralUserGS/GeneralUser-GS.sf2"),
    };

    for (const auto& candidate : candidates)
        if (candidate.existsAsFile())
            return candidate;

    return {};
}

} // namespace

void runSoundFontSelfTests(AudioSession& session,
                           const juce::File& testRoot,
                           const std::function<void(const juce::String&, bool)>& check)
{
    testRoot.createDirectory();
    auto& edit = session.getEdit();

    const auto loopedFile = testRoot.getChildFile("TestLoop.sf2");
    const auto oneShotFile = testRoot.getChildFile("TestOneShot.sf2");
    const bool wrote = writeTestSf2(loopedFile, true) && writeTestSf2(oneShotFile, false);

    // 1. Preset names come from phdr without decoding samples.
    {
        juce::String error;
        const auto names = StarterInstrumentPlugin::readSf2PresetNames(loopedFile, &error);
        check("Sf2_ReadsPresetNames",
              wrote && error.isEmpty() && names.size() == 1
                  && names[0].containsIgnoreCase("Test Piano"));
    }

    // 2. A preset loads into regions with its name and index recorded.
    {
        auto plugin = makeInstrument(edit);
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
        const bool loaded = starter != nullptr && wrote && starter->loadSf2File(loopedFile, 0);
        const bool identified = loaded && starter->isSf2Loaded()
                                && starter->isSfzLoaded()
                                && starter->getLoadedSf2Preset() == 0
                                && starter->getLoadedSf2PresetName().containsIgnoreCase("Test Piano")
                                && starter->getLoadedSfzFile() == loopedFile;

        check("Sf2_LoadsPresetAndReportsIt", identified);

        if (plugin != nullptr) {
            starter->baseClassDeinitialise();
            plugin->deleteFromParent();
        }
    }

    // 3. A held note renders audio and keeps looping past the sample end.
    {
        auto plugin = makeInstrument(edit);
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
        bool loaded = false;
        bool audible = false;
        bool stillLooping = false;

        if (starter != nullptr && wrote) {
            loaded = starter->loadSf2File(loopedFile, 0);
            audible = rendersAudibleNote(*starter);

            juce::AudioBuffer<float> buffer(2, kTestBlockSize);

            // 0.1 s sample looped; render 0.5 s while the note is held.
            for (int block = 0; block < 94; ++block)
                renderBlock(*starter, nullptr, buffer);

            stillLooping = starter->getActiveVoiceCount() > 0
                           && buffer.getMagnitude(0, buffer.getNumSamples()) > 1.0e-4f;
        }

        check("Sf2_HeldNoteLoops", loaded && audible && stillLooping);

        if (plugin != nullptr) {
            starter->baseClassDeinitialise();
            plugin->deleteFromParent();
        }
    }

    // 4. A one-shot sample releases its voice at the end instead of looping.
    {
        auto plugin = makeInstrument(edit);
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
        bool loaded = false;
        bool silentAfterEnd = false;

        if (starter != nullptr && wrote) {
            loaded = starter->loadSf2File(oneShotFile, 0);
            rendersAudibleNote(*starter);

            juce::AudioBuffer<float> buffer(2, kTestBlockSize);
            for (int block = 0; block < 94; ++block)
                renderBlock(*starter, nullptr, buffer);

            silentAfterEnd = starter->getActiveVoiceCount() == 0;
        }

        check("Sf2_OneShotEnds", loaded && silentAfterEnd);

        if (plugin != nullptr) {
            starter->baseClassDeinitialise();
            plugin->deleteFromParent();
        }
    }

    // 5. MIDI note output name and state round-trip keep the SF2 identity.
    {
        auto plugin = makeInstrument(edit);
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
        bool stateOk = false;

        if (starter != nullptr && wrote && starter->loadSf2File(loopedFile, 0)) {
            const auto state = starter->state.createCopy();
            stateOk = state.getProperty("sampleBankKind").toString() == "sf2"
                      && static_cast<int>(state.getProperty("sf2PresetIndex")) == 0
                      && state.getProperty("sfzFilePath").toString() == loopedFile.getFullPathName();
        }

        check("Sf2_StateRecordsKindAndPreset", stateOk);

        if (plugin != nullptr) {
            starter->baseClassDeinitialise();
            plugin->deleteFromParent();
        }
    }

    // Audit32 1.3: a saved SF2 instrument reloads as SF2 with its preset index.
    {
        auto bundleEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController pc(session.getEngine(), *bundleEdit);
        StarterInstrumentPlugin* starter = nullptr;

        if (auto* track = te::getAudioTracks(*bundleEdit).getFirst()) {
            auto plugin = bundleEdit->getPluginCache().createNewPlugin(
                StarterInstrumentPlugin::xmlTypeName, {});
            starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
            track->pluginList.insertPlugin(plugin, -1, nullptr);
        }

        const bool loaded = starter != nullptr && wrote && starter->loadSf2File(loopedFile, 0);
        const auto bundle = testRoot.getChildFile("Sf2Bundle");
        bundle.deleteRecursively();
        const bool saved = loaded && pc.saveProjectBundle(bundle);
        std::unique_ptr<te::Edit> reloadedEdit;

        if (saved)
            reloadedEdit = pc.loadProjectBundle(bundle);

        StarterInstrumentPlugin* reloaded = nullptr;

        if (reloadedEdit != nullptr)
            if (auto* track = te::getAudioTracks(*reloadedEdit).getFirst())
                for (auto* plugin : track->pluginList)
                    if (auto* candidate = dynamic_cast<StarterInstrumentPlugin*>(plugin))
                        reloaded = candidate;

        const bool ok = saved && reloaded != nullptr
                        && reloaded->state.getProperty("sampleBankKind").toString() == "sf2"
                        && static_cast<int>(reloaded->state.getProperty("sf2PresetIndex")) == 0
                        && reloaded->isSf2Loaded();
        check("Audit32 1.3 saved SF2 instrument reloads as SF2", ok);
    }

    // 6. The real GeneralUser GS bank, when present, lists and plays preset 0.
    {
        const auto bank = findGeneralUserGs();
        if (bank.existsAsFile()) {
            juce::String error;
            const auto names = StarterInstrumentPlugin::readSf2PresetNames(bank, &error);
            const bool listed = error.isEmpty() && names.size() > 100
                                && names[0].containsIgnoreCase("Grand Piano");

            auto plugin = makeInstrument(edit);
            auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
            const bool loaded = starter != nullptr && starter->loadSf2File(bank, 0);
            const bool audible = loaded && rendersAudibleNote(*starter);

            check("Sf2_GeneralUserGsPresetPlays",
                  listed && loaded && audible
                      && starter->getLoadedSf2PresetName().containsIgnoreCase("Piano"));

            if (plugin != nullptr) {
                starter->baseClassDeinitialise();
                plugin->deleteFromParent();
            }
        }
    }
}

} // namespace kantus::tests
