#include "tests/LiveGpuCheck.h"

#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesListenHub.h"
#include "engine/KomitesPlayerCore.h"
#include "engine/KomitesPresets.h"
#include "engine/UserSettingsStore.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

using namespace kantus::komites;

namespace te = tracktion;

bool writeFloatWav (const juce::File& file, const juce::AudioBuffer<float>& buffer,
                    double sampleRate)
{
    file.getParentDirectory().createDirectory();
    file.deleteFile();

    auto fileStream = std::make_unique<juce::FileOutputStream> (file);

    if (! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);

    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions{}
                             .withSampleRate (sampleRate)
                             .withNumChannels (juce::jmax (1, buffer.getNumChannels()))
                             .withBitsPerSample (32)
                             .withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);

    auto writer = wav.createWriterFor (stream, options);

    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
}

bool readBacking (const juce::File& file, juce::AudioBuffer<float>& buffer, double& sampleRate)
{
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (manager.createReaderFor (file));

    if (reader == nullptr)
        return false;

    if (reader->lengthInSamples <= 0 || reader->lengthInSamples > 200000000)
        return false;

    sampleRate = reader->sampleRate;

    juce::AudioBuffer<float> source ((int) reader->numChannels, (int) reader->lengthInSamples);

    if (! reader->read (&source, 0, source.getNumSamples(), 0, true, true))
        return false;

    buffer.setSize (2, source.getNumSamples());

    for (int channel = 0; channel < 2; ++channel)
    {
        const int sourceChannel = juce::jmin (channel, source.getNumChannels() - 1);
        buffer.copyFrom (channel, 0, source, sourceChannel, 0, source.getNumSamples());
    }

    return true;
}

double percentile (std::vector<float> values, double fraction)
{
    if (values.empty())
        return 0.0;

    std::sort (values.begin(), values.end());
    const auto index = (std::size_t) std::llround (fraction * (double) (values.size() - 1));
    return values[juce::jmin (index, values.size() - 1)];
}

juce::String argAfter (const juce::StringArray& args, const juce::String& name)
{
    const int index = args.indexOf (name);

    if (index >= 0 && index + 1 < args.size())
        return args[index + 1];

    return {};
}

} // namespace

int runLiveGpuCheck (const juce::StringArray& args)
{
    const auto settingsFile = UserSettingsStore::getDefaultFile();
    const auto settings = KomitesEngineService::Settings::load (settingsFile);

    juce::String missing;
    if (! settings.isComplete (missing)) {
        std::cout << "Komites Live is not set up: " << missing << " is missing."
                  << " Fill in the KomitesLive settings first." << std::endl;
        return 1;
    }

    const auto inputPath = argAfter (args, "--input");
    if (inputPath.isEmpty()) {
        std::cout << "A backing is required: pass --input <backing.wav>." << std::endl;
        return 1;
    }

    const auto input = juce::File::getCurrentWorkingDirectory().getChildFile (inputPath);
    juce::AudioBuffer<float> backing;
    double sampleRate = 48000.0;

    if (! readBacking (input, backing, sampleRate)) {
        std::cout << "Could not read the backing: " << input.getFullPathName() << std::endl;
        return 1;
    }

    const auto presetId = argAfter (args, "--preset").isNotEmpty()
                              ? argAfter (args, "--preset")
                              : juce::String ("bass_slap");
    const auto* preset = KomitesPresets::find (presetId);

    if (preset == nullptr) {
        std::cout << "Unknown preset: " << presetId << std::endl;
        return 1;
    }

    const auto seconds = argAfter (args, "--seconds").isNotEmpty()
                             ? argAfter (args, "--seconds").getDoubleValue()
                             : 20.0;
    const auto outFolder = argAfter (args, "--out").isNotEmpty()
                               ? juce::File::getCurrentWorkingDirectory().getChildFile (argAfter (args, "--out"))
                               : juce::File::getCurrentWorkingDirectory();
    outFolder.createDirectory();

    auto paths = settings.toPaths();
    paths.rows = 1;

    KomitesEngineClient client (1);
    juce::String error;
    const auto launchedAt = juce::Time::getMillisecondCounterHiRes();

    if (! client.start (paths, error, KomitesEngineClient::createWin32Launcher())) {
        std::cout << "The engine did not start: " << error << std::endl;
        return 1;
    }

    std::cout << "Waiting for the engine (a cold compile can take a while)..." << std::endl;

    const auto readyDeadline = juce::Time::getMillisecondCounterHiRes() + 900000.0;
    bool ready = false;

    while (juce::Time::getMillisecondCounterHiRes() < readyDeadline) {
        const auto status = client.getStatus();

        if (status.state == kStateReady) {
            ready = true;
            break;
        }

        if (status.state == kStateFailed) {
            std::cout << "The engine failed: " << status.message << std::endl;
            client.stop();
            return 1;
        }

        juce::Thread::sleep (100);
    }

    if (! ready) {
        std::cout << "The engine did not become ready within 900 s." << std::endl;
        client.stop();
        return 1;
    }

    const auto startSeconds = (juce::Time::getMillisecondCounterHiRes() - launchedAt) / 1000.0;
    std::cout << "Ready after " << startSeconds << " s." << std::endl;

    {
        auto* voice = new juce::DynamicObject();
        voice->setProperty ("op", "voice");
        voice->setProperty ("voice", 0);
        voice->setProperty ("active", true);
        client.sendControl (juce::var (voice));

        auto state = KomitesController::PlayerState::fromPreset (*preset);
        state.styleTokens.clear();
        client.sendControl (KomitesController::buildSetMessage (state, 0));
    }

    auto hub = std::make_shared<KomitesListenHub>();
    hub->setSampleRate (sampleRate);
    const auto source = hub->addSource ("backing", false);

    KomitesPlayerCore core (*hub);
    constexpr int kBlock = 512;
    core.prepare (sampleRate, kBlock);
    core.setClient (&client, 0);
    core.setLive (true);
    core.setAutoLevel (true);

    KomitesPlayerCore::Selection selection;
    selection.count = 1;
    selection.ids[0] = source;
    selection.gains[0] = 1.0f;
    core.setSources (selection);

    const auto totalSamples = (std::int64_t) std::llround (seconds * sampleRate);
    juce::AudioBuffer<float> playerOutput (2, (int) totalSamples);
    juce::AudioBuffer<float> mixOutput (2, (int) totalSamples);
    playerOutput.clear();
    mixOutput.clear();

    std::vector<float> sourceL ((std::size_t) kBlock, 0.0f);
    std::vector<float> sourceR ((std::size_t) kBlock, 0.0f);
    std::vector<float> playerL ((std::size_t) kBlock, 0.0f);
    std::vector<float> playerR ((std::size_t) kBlock, 0.0f);
    std::vector<float> frameTimes;

    const auto startedAt = juce::Time::getMillisecondCounterHiRes();
    std::int64_t position = 0;
    std::int64_t backingPosition = 0;

    while (position < totalSamples) {
        const auto dueMs = startedAt + 1000.0 * (double) position / sampleRate;
        const auto nowMs = juce::Time::getMillisecondCounterHiRes();

        if (nowMs < dueMs)
            juce::Thread::sleep ((int) std::ceil (dueMs - nowMs));

        const auto numSamples = (int) juce::jmin<std::int64_t> (kBlock, totalSamples - position);

        for (int i = 0; i < numSamples; ++i) {
            const auto index = (int) ((backingPosition + i) % backing.getNumSamples());
            sourceL[(std::size_t) i] = backing.getSample (0, index);
            sourceR[(std::size_t) i] = backing.getSample (1, index);
            playerL[(std::size_t) i] = 0.0f;
            playerR[(std::size_t) i] = 0.0f;
        }

        const auto stamp = hub->stamp (position, numSamples, true);
        float* sourceChannels[2] = { sourceL.data(), sourceR.data() };
        hub->write (source, stamp.stream, sourceChannels, 2, numSamples);

        float* playerChannels[2] = { playerL.data(), playerR.data() };
        core.process (playerChannels, 2,
                      KomitesPlayerCore::Block { position, numSamples, true, false });

        for (int i = 0; i < numSamples; ++i) {
            playerOutput.setSample (0, (int) position + i, playerL[(std::size_t) i]);
            playerOutput.setSample (1, (int) position + i, playerR[(std::size_t) i]);
            mixOutput.setSample (0, (int) position + i,
                                 sourceL[(std::size_t) i] + playerL[(std::size_t) i]);
            mixOutput.setSample (1, (int) position + i,
                                 sourceR[(std::size_t) i] + playerR[(std::size_t) i]);
        }

        frameTimes.push_back (client.getStatus().frameMs);
        position += numSamples;
        backingPosition += numSamples;
    }

    const auto status = client.getStatus();
    const auto& counters = core.getCounters();

    const auto playerFile = outFolder.getChildFile ("player.wav");
    const auto mixFile = outFolder.getChildFile ("mix.wav");
    writeFloatWav (playerFile, playerOutput, sampleRate);
    writeFloatWav (mixFile, mixOutput, sampleRate);

    auto* result = new juce::DynamicObject();
    result->setProperty ("startSeconds", startSeconds);
    result->setProperty ("frameMsP50", percentile (frameTimes, 0.50));
    result->setProperty ("frameMsP95", percentile (frameTimes, 0.95));
    result->setProperty ("frameMsMax", frameTimes.empty()
                                            ? 0.0
                                            : (double) *std::max_element (frameTimes.begin(),
                                                                          frameTimes.end()));
    result->setProperty ("engineP95FrameMs", (double) status.p95FrameMs);
    result->setProperty ("lateFrames", (double) counters.lateFrames.load());
    result->setProperty ("staleDropped", (double) counters.staleDropped.load());
    result->setProperty ("pushRefused", (double) counters.pushRefused.load());
    result->setProperty ("vramMb", (double) status.vramBytes / (1024.0 * 1024.0));
    result->setProperty ("seconds", seconds);

    const auto jsonFile = outFolder.getChildFile ("live-gpu-check.json");
    jsonFile.replaceWithText (juce::JSON::toString (juce::var (result), false));

    const auto frameP95 = percentile (frameTimes, 0.95);
    std::cout << "Wrote " << playerFile.getFullPathName() << ", "
              << mixFile.getFullPathName() << " and " << jsonFile.getFullPathName() << std::endl;
    std::cout << "frame ms p50 " << percentile (frameTimes, 0.50)
              << ", p95 " << frameP95
              << ", engine p95 " << status.p95FrameMs
              << ", late " << counters.lateFrames.load()
              << ", vram " << status.vramBytes / (1024.0 * 1024.0) << " MB" << std::endl;

    client.stop();

    return counters.lateFrames.load() == 0 ? (frameP95 < 35.0 ? 0 : 1) : 1;
}

} // namespace kantus::tests
