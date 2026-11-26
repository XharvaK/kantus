#include "tests/FreezeSelfTests.h"

#include "engine/AutomationController.h"
#include "engine/FreezeController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"

#include <cmath>
#include <iostream>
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

    // 2H-B03: the freeze hash covers the whole source (MIDI notes, automation curves,
    // sample rate), ignores the playhead, keeps VolumeAndPan live and honours sourceOnly.
    {
        auto* track = controller.addAudioTrack("B03 Freeze");
        const auto sourceWav = tempDir.getChildFile("B03Source.wav");
        const bool wroteWav = writeSineWav(sourceWav, 220.0, 0.4);
        const bool imported = track != nullptr && wroteWav
                              && controller.importAudioFile(*track, sourceWav, 0.0) != nullptr;

        te::MidiClip* midiClip = nullptr;
        if (track != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            midiClip = track->insertMIDIClip("B03 Midi", { start, end }, nullptr).get();
            if (midiClip != nullptr)
                midiClip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                                te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
        }

        auto* volumePlugin = track != nullptr ? track->getVolumePlugin() : nullptr;
        te::AutomatableParameter::Ptr volumeParam = volumePlugin != nullptr ? volumePlugin->volParam : nullptr;

        // A compressor sits before the fader, so its automation is part of a pre-fader
        // freeze; the fader curve deliberately is not.
        auto compressorPtr = track != nullptr
                                 ? host.insertBuiltInOnTrack(*track, te::CompressorPlugin::xmlTypeName)
                                 : te::Plugin::Ptr{};
        auto compressorParam = compressorPtr != nullptr
                                   ? compressorPtr->getAutomatableParameterByID("threshold")
                                   : te::AutomatableParameter::Ptr{};

        if (compressorParam != nullptr) {
            compressorParam->getCurve().clear(nullptr);
            AutomationController automation(edit);
            automation.addPoint(*compressorParam, 2.0, 0.65f);
        }

        FreezeController freeze(edit);
        juce::String error;
        const bool frozen = imported && freeze.freezeTrack(*track, true, false, &error);

        const bool fresh = frozen && ! freeze.isStale(*track);
        const bool volumePanLive = volumePlugin != nullptr && volumePlugin->isEnabled();

        // A playhead move is not a source change.
        edit.getTransport().setPosition(te::TimePosition::fromSeconds(0.5));
        const bool playheadIgnored = frozen && ! freeze.isStale(*track);

        // An automation curve edit is.
        bool automationMarksStale = false;
        bool automationUndoClean = false;
        if (compressorParam != nullptr) {
            AutomationController automation(edit);
            automation.addPoint(*compressorParam, 6.0, 0.25f);
            automationMarksStale = freeze.isStale(*track);
            edit.undo();
            automationUndoClean = ! freeze.isStale(*track);
        }

        // A MIDI note edit is.
        bool noteMarksStale = false;
        bool noteUndoClean = false;
        if (midiClip != nullptr) {
            auto& notes = midiClip->getSequence().getNotes();
            if (!notes.isEmpty()) {
                notes.getUnchecked(0)->setVelocity(40, nullptr);
                noteMarksStale = freeze.isStale(*track);
                notes.getUnchecked(0)->setVelocity(100, nullptr);
                noteUndoClean = ! freeze.isStale(*track);
            }
        }

        juce::File frozenFile;
        if (frozen)
            frozenFile = FreezeController::getState(*track).file;
        if (frozen)
            freeze.unfreezeTrack(*track);
        if (frozenFile.existsAsFile())
            frozenFile.deleteFile();

        if (volumeParam != nullptr)
            volumeParam->getCurve().clear(nullptr);

        if (track != nullptr && te::getAllTracks(edit).contains(track))
            controller.deleteTrack(*track);

        std::cout << "Freeze: B03 frozen=" << (frozen ? 1 : 0)
                  << " fresh=" << (fresh ? 1 : 0)
                  << " volumeLive=" << (volumePanLive ? 1 : 0)
                  << " playheadIgnored=" << (playheadIgnored ? 1 : 0)
                  << " automationStale=" << (automationMarksStale ? 1 : 0)
                  << " automationUndoClean=" << (automationUndoClean ? 1 : 0)
                  << " noteStale=" << (noteMarksStale ? 1 : 0)
                  << " noteUndoClean=" << (noteUndoClean ? 1 : 0)
                  << " error=" << error << "\n";
        std::cout.flush();

        check("2H-B03 freeze hashing ignores the playhead and follows notes, automation and the volume plugin",
              frozen && fresh && volumePanLive && playheadIgnored
                  && automationMarksStale && automationUndoClean
                  && noteMarksStale && noteUndoClean);

        // sourceOnly keeps the plugin chain live and only replaces the source.
        auto* sourceTrack = controller.addAudioTrack("B03 Source Only");
        const auto sourceWav2 = tempDir.getChildFile("B03Source2.wav");
        const bool wroteWav2 = writeSineWav(sourceWav2, 330.0, 0.3);
        const bool imported2 = sourceTrack != nullptr && wroteWav2
                               && controller.importAudioFile(*sourceTrack, sourceWav2, 0.0) != nullptr;
        auto sourceCompressorPtr = sourceTrack != nullptr
                                       ? host.insertBuiltInOnTrack(*sourceTrack, te::CompressorPlugin::xmlTypeName)
                                       : te::Plugin::Ptr{};
        auto* sourceVolume = sourceTrack != nullptr ? sourceTrack->getVolumePlugin() : nullptr;

        FreezeController freeze2(edit);
        juce::String error2;
        const bool frozen2 = imported2 && sourceCompressorPtr != nullptr
                             && freeze2.freezeTrack(*sourceTrack, true, true, &error2);
        const bool chainStaysLive = frozen2 && sourceCompressorPtr != nullptr && sourceCompressorPtr->isEnabled()
                                    && sourceVolume != nullptr && sourceVolume->isEnabled();

        juce::File frozenFile2;
        if (frozen2)
            frozenFile2 = FreezeController::getState(*sourceTrack).file;
        if (frozen2)
            freeze2.unfreezeTrack(*sourceTrack);
        if (frozenFile2.existsAsFile())
            frozenFile2.deleteFile();

        if (sourceTrack != nullptr && te::getAllTracks(edit).contains(sourceTrack))
            controller.deleteTrack(*sourceTrack);

        sourceWav.deleteFile();
        sourceWav2.deleteFile();

        check("2H-B03 a sourceOnly freeze leaves the plugin chain enabled", frozen2 && chainStaysLive);
    }

    tempDir.deleteRecursively();
}

} // namespace kantus::tests
