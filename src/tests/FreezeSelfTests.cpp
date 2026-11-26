#include "tests/FreezeSelfTests.h"

#include "engine/FreezeController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

constexpr double kTestSampleRate = 48000.0;

bool writeSineWav(const juce::File& file, double freqHz, double seconds)
{
    const int numSamples = static_cast<int>(kTestSampleRate * seconds);
    if (numSamples <= 0)
        return false;

    juce::AudioBuffer<float> buffer(2, numSamples);
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.2f * static_cast<float>(
            std::sin(twoPi * freqHz * static_cast<double>(i) / kTestSampleRate));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    file.deleteFile();
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr || ! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(kTestSampleRate)
                                          .withNumChannels(buffer.getNumChannels())
                                          .withBitsPerSample(32));
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
}

} // namespace

void runFreezeSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& host = session.getPluginHostManager();

    const auto tempDir = session.getEngine().getTemporaryFileManager().getTempDirectory()
                             .getChildFile("FreezeSelfTests");
    tempDir.createDirectory();

    //==============================================================================
    // H-04 (Owner Q10 a): a plugin parameter change makes a frozen track stale.
    {
        auto* track = controller.addAudioTrack("H04 Freeze Parameter");

        const auto sourceWav = tempDir.getChildFile("H04Source.wav");
        const bool wroteWav = writeSineWav(sourceWav, 220.0, 1.0);
        const bool imported = track != nullptr && wroteWav
                              && controller.importAudioFile(*track, sourceWav, 0.0) != nullptr;

        auto compressorPtr = (track != nullptr)
                                 ? host.insertBuiltInOnTrack(*track, te::CompressorPlugin::xmlTypeName)
                                 : te::Plugin::Ptr{};
        auto* compressor = dynamic_cast<te::CompressorPlugin*>(compressorPtr.get());

        FreezeController freeze(edit);
        juce::String error;
        const bool frozen = imported && compressor != nullptr
                            && freeze.freezeTrack(*track, true, false, &error);

        const bool staleBefore = frozen && ! freeze.isStale(*track);

        // The freeze bypasses the plugin, but the value it had while the audio was rendered
        // still describes the frozen sound. Changing it afterwards must mark the track stale.
        if (compressor != nullptr)
            compressor->setThreshold(0.62f);

        const bool staleAfter = frozen && freeze.isStale(*track);

        juce::File frozenFile;
        if (frozen)
            frozenFile = FreezeController::getState(*track).file;

        if (frozen)
            freeze.unfreezeTrack(*track);

        if (frozenFile.existsAsFile())
            frozenFile.deleteFile();

        if (track != nullptr && te::getAllTracks(edit).contains(track))
            controller.deleteTrack(*track);

        sourceWav.deleteFile();

        check("H-04 a plugin parameter change makes a frozen track stale"
                  + (frozen && staleBefore && staleAfter
                         ? juce::String()
                         : juce::String(" frozen=") + juce::String(static_cast<int>(frozen))
                               + " staleBefore=" + juce::String(static_cast<int>(staleBefore))
                               + " staleAfter=" + juce::String(static_cast<int>(staleAfter))
                               + " error=" + error),
              frozen && staleBefore && staleAfter);
    }

    tempDir.deleteRecursively();
}

} // namespace kantus::tests
