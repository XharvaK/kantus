#include "tests/RegionSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/RegionController.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kTol = 1.0e-3;

bool near(double a, double b, double tol = kTol) noexcept
{
    return std::abs(a - b) <= tol;
}

bool writeTestWav(const juce::File& file, double durationSec = 1.0)
{
    constexpr double kSampleRate = 48000.0;
    const int numSamples = static_cast<int>(kSampleRate * durationSec);
    juce::AudioBuffer<float> buffer(2, numSamples);

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.2f * static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * 220.0 * static_cast<double>(i) / kSampleRate));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    file.deleteFile();
    auto output = file.createOutputStream();
    if (output == nullptr || !output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(kSampleRate)
                             .withNumChannels(2)
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

class EditFixture {
public:
    explicit EditFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine))
        , controller(engine, *edit)
    {
        edit->ensureNumberOfAudioTracks(2);
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }
    ProjectController& getController() { return controller; }

private:
    std::unique_ptr<te::Edit> edit;
    ProjectController controller;
};

} // namespace

void runRegionSelfTests(AudioSession& session,
                        const std::function<void(const juce::String&, bool)>& check)
{
    const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusRegionSelfTest_"
                                           + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    // 1. Region_ReadDefaults
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        tempDir.createDirectory();
        const auto wav = tempDir.getChildFile("region_defaults.wav");
        const bool wrote = writeTestWav(wav);

        auto* track = te::getAudioTracks(edit)[0];
        te::Clip* clip = nullptr;

        if (wrote && track != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            clip = track->insertWaveClip("Verse", wav, te::ClipPosition{ { start, end }, {} }, false).get();
        }

        const auto info = clip != nullptr ? RegionController::read(*clip) : RegionController::Info {};

        check("Region_ReadDefaults",
              clip != nullptr
                  && info.name == "Verse"
                  && !info.isMidi
                  && info.canGain
                  && info.canFade
                  && info.canTranspose
                  && info.canLoop
                  && !info.loopEnabled
                  && near(info.gainDb, 0.0)
                  && near(info.fadeInSeconds, 0.0)
                  && near(info.fadeOutSeconds, 0.0)
                  && info.transposeSemitones == 0
                  && near(info.startBeat, 0.0)
                  && near(info.lengthBeats, 4.0, 1.0e-2));
    }

    // 2. Region_GainUndoAndClamp
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        const auto wav = tempDir.getChildFile("region_gain.wav");
        const bool wrote = writeTestWav(wav);

        auto* track = te::getAudioTracks(edit)[0];
        te::Clip* clip = nullptr;

        if (wrote && track != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            clip = track->insertWaveClip("Vocal", wav, te::ClipPosition{ { start, end }, {} }, false).get();
            edit.getUndoManager().clearUndoHistory();
        }

        bool setOk = false;
        bool labelOk = false;
        bool readBack = false;
        bool clamped = false;
        bool undoOk = false;

        if (clip != nullptr) {
            const auto result = RegionController::setGainDb(*clip, -6.0f);
            setOk = result.ok;
            labelOk = edit.getUndoManager().getUndoDescription() == "Set Region Gain";
            readBack = near(RegionController::read(*clip).gainDb, -6.0, 0.01);

            const auto clampedResult = RegionController::setGainDb(*clip, -100.0f);
            clamped = clampedResult.ok
                      && near(RegionController::read(*clip).gainDb,
                              RegionController::minGainDb, 0.01);

            edit.getUndoManager().undo();
            undoOk = near(RegionController::read(*clip).gainDb, -6.0, 0.01);
        }

        check("Region_GainUndoAndClamp", setOk && labelOk && readBack && clamped && undoOk);
    }

    // 3. Region_FadesClampToRegionLength
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        const auto wav = tempDir.getChildFile("region_fades.wav");
        const bool wrote = writeTestWav(wav);

        auto* track = te::getAudioTracks(edit)[0];
        te::Clip* clip = nullptr;

        if (wrote && track != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(2.0));
            clip = track->insertWaveClip("Take", wav, te::ClipPosition{ { start, end }, {} }, false).get();
            edit.getUndoManager().clearUndoHistory();
        }

        bool normalOk = false;
        bool labelOk = false;
        bool clampOk = false;
        bool undoOk = false;

        if (clip != nullptr) {
            const auto result = RegionController::setFades(*clip, 0.25, 0.5);
            const auto info = RegionController::read(*clip);
            normalOk = result.ok && near(info.fadeInSeconds, 0.25) && near(info.fadeOutSeconds, 0.5);
            labelOk = edit.getUndoManager().getUndoDescription() == "Set Region Fades";

            const auto clamped = RegionController::setFades(*clip, 10.0, 10.0);
            const auto clampedInfo = RegionController::read(*clip);
            clampOk = clamped.ok
                      && near(clampedInfo.fadeInSeconds, 0.5, 0.01)
                      && near(clampedInfo.fadeOutSeconds, 0.5, 0.01);

            edit.getUndoManager().undo();
            undoOk = near(RegionController::read(*clip).fadeInSeconds, 0.25);
        }

        check("Region_FadesClampToRegionLength", normalOk && labelOk && clampOk && undoOk);
    }

    // 4. Region_TransposeUndoAndClamp
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        const auto wav = tempDir.getChildFile("region_transpose.wav");
        const bool wrote = writeTestWav(wav);

        auto* track = te::getAudioTracks(edit)[0];
        te::Clip* clip = nullptr;

        if (wrote && track != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            clip = track->insertWaveClip("Guitar", wav, te::ClipPosition{ { start, end }, {} }, false).get();
            edit.getUndoManager().clearUndoHistory();
        }

        bool setOk = false;
        bool labelOk = false;
        bool readBack = false;
        bool clamped = false;
        bool undoOk = false;

        if (clip != nullptr) {
            const auto result = RegionController::setTranspose(*clip, 3);
            setOk = result.ok;
            labelOk = edit.getUndoManager().getUndoDescription() == "Transpose Region";
            readBack = RegionController::read(*clip).transposeSemitones == 3;

            const auto high = RegionController::setTranspose(*clip, 99);
            clamped = high.ok
                      && RegionController::read(*clip).transposeSemitones
                             == RegionController::maxTransposeSemitones;

            edit.getUndoManager().undo();
            undoOk = RegionController::read(*clip).transposeSemitones == 3;
        }

        check("Region_TransposeUndoAndClamp", setOk && labelOk && readBack && clamped && undoOk);
    }

    // 5. Region_LoopToggleKeepsOneCopy
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        const auto wav = tempDir.getChildFile("region_loop.wav");
        const bool wrote = writeTestWav(wav);

        auto* track = te::getAudioTracks(edit)[0];
        te::Clip* clip = nullptr;

        if (wrote && track != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(2.0));
            clip = track->insertWaveClip("Drums", wav, te::ClipPosition{ { start, end }, {} }, false).get();
            edit.getUndoManager().clearUndoHistory();
        }

        bool enableOk = false;
        bool labelOk = false;
        bool loopOn = false;
        bool disableOk = false;
        bool loopOff = false;

        if (clip != nullptr) {
            const auto enabled = RegionController::setLoop(*clip, true);
            enableOk = enabled.ok;
            labelOk = edit.getUndoManager().getUndoDescription() == "Enable Region Looping";
            loopOn = RegionController::read(*clip).loopEnabled;

            const auto disabled = RegionController::setLoop(*clip, false);
            disableOk = disabled.ok;
            loopOff = !RegionController::read(*clip).loopEnabled;
        }

        check("Region_LoopToggleKeepsOneCopy", enableOk && labelOk && loopOn && disableOk && loopOff);
    }

    // 6. Region_MidiParameters
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();

        auto* midiTrack = fixture.getController().addMidiTrack("Region MIDI");
        te::MidiClip* midiClip = nullptr;

        if (midiTrack != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            midiClip = midiTrack->insertMIDIClip("Chords", { start, end }, nullptr).get();

            if (midiClip != nullptr)
                midiClip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.07),
                                                te::BeatDuration::fromBeats(0.5), 100, 0, nullptr);

            edit.getUndoManager().clearUndoHistory();
        }

        bool readOk = false;
        bool gainRejected = false;
        bool transposeOk = false;
        bool notesUntouched = false;
        bool paramsOk = false;
        bool undoOneStep = false;
        bool jsonOk = false;
        bool loopOk = false;
        bool reloadOk = false;

        if (midiClip != nullptr) {
            const auto info = RegionController::read(*midiClip);
            readOk = info.isMidi && !info.canGain && !info.canFade && info.canTranspose
                     && info.canMidiParams && info.quantize == "Off" && info.quantizeStrength == 0
                     && info.velocityOffset == 0 && info.delayTicks == 0
                     && info.canLoop && near(info.lengthBeats, 4.0, 1.0e-2);

            gainRejected = RegionController::setGainDb(*midiClip, -3.0f).errorCode == "not_audio";

            const int undoBefore = edit.getUndoManager().getUndoDescriptions().size();
            transposeOk = RegionController::setTranspose(*midiClip, 2).ok
                          && RegionController::read(*midiClip).transposeSemitones == 2
                          && edit.getUndoManager().getUndoDescriptions().size() == undoBefore + 1;

            notesUntouched = midiClip->getSequence().getNumNotes() == 1
                             && midiClip->getSequence().getNotes().getFirst()->getNoteNumber() == 60;

            const auto midiResult = RegionController::setMidiParams(
                { midiClip }, juce::String("1/16"), 100, -99, 480);
            const auto after = RegionController::read(*midiClip);

            paramsOk = midiResult.ok && after.quantize == "1/16" && after.quantizeStrength == 100
                       && after.velocityOffset == -99 && after.delayTicks == 480
                       && after.transposeSemitones == 2;

            const auto json = RegionController::toJson(*midiClip);
            jsonOk = static_cast<int>(json.getProperty("quantizeStrength", 0)) == 100
                     && static_cast<int>(json.getProperty("velocityOffset", 0)) == -99
                     && static_cast<int>(json.getProperty("delayTicks", 0)) == 480
                     && json.getProperty("quantize", {}).toString() == "1/16";

            // One undo reverts every MIDI parameter set in that call (the transpose was its own).
            edit.undo();
            undoOneStep = RegionController::read(*midiClip).quantize == "Off"
                          && RegionController::read(*midiClip).quantizeStrength == 0
                          && RegionController::read(*midiClip).velocityOffset == 0
                          && RegionController::read(*midiClip).delayTicks == 0
                          && RegionController::read(*midiClip).transposeSemitones == 2;

            const auto looped = RegionController::setLoop(*midiClip, true);
            loopOk = looped.ok && RegionController::read(*midiClip).loopEnabled;

            // Every change re-applies for the save/reload check below.
            RegionController::setMidiParams({ midiClip }, juce::String("1/16"), 50, -99, 480);

            const auto bundle = tempDir.getChildFile("RegionMidiParams.kantus");
            const bool saved = fixture.getController().saveProjectBundle(bundle);
            auto loaded = saved ? fixture.getController().loadProjectBundle(bundle) : nullptr;
            reloadOk = false;

            if (loaded != nullptr) {
                for (auto* track : te::getAudioTracks(*loaded)) {
                    for (auto* clip : track->getClips()) {
                        auto* midi = dynamic_cast<te::MidiClip*>(clip);
                        if (midi == nullptr || midi->getName() != "Chords")
                            continue;

                        const auto restored = RegionController::read(*midi);
                        reloadOk = restored.quantize == "1/16" && restored.quantizeStrength == 50
                                   && restored.velocityOffset == -99 && restored.delayTicks == 480
                                   && restored.transposeSemitones == 2;
                    }
                }
            }
        }

        check("Region_MidiParameters",
              readOk && gainRejected && transposeOk && notesUntouched && paramsOk && undoOneStep
                  && jsonOk && loopOk && reloadOk);
    }

    // 7. Region_RenameAndJson
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        const auto wav = tempDir.getChildFile("region_json.wav");
        const bool wrote = writeTestWav(wav);

        auto* track = te::getAudioTracks(edit)[0];
        te::Clip* clip = nullptr;

        if (wrote && track != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            clip = track->insertWaveClip("Old Name", wav, te::ClipPosition{ { start, end }, {} }, false).get();
            edit.getUndoManager().clearUndoHistory();
        }

        bool renameOk = false;
        bool labelOk = false;
        bool emptyRejected = false;
        bool jsonOk = false;

        if (clip != nullptr) {
            const auto renamed = RegionController::rename(*clip, "  New Name  ");
            renameOk = renamed.ok && clip->getName() == "New Name";
            labelOk = edit.getUndoManager().getUndoDescription() == "Rename Region";
            emptyRejected = RegionController::rename(*clip, "   ").errorCode == "empty_name";

            const auto json = RegionController::toJson(*clip);
            jsonOk = json.isObject()
                     && json.getProperty("name", {}).toString() == "New Name"
                     && json.getProperty("type", {}).toString() == "audio"
                     && static_cast<bool>(json.getProperty("canGain", {}));
        }

        check("Region_RenameAndJson", renameOk && labelOk && emptyRejected && jsonOk);
    }

    // 8. Region_MultiSelectionIsOneUndoStep
    {
        EditFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        const auto wav = tempDir.getChildFile("region_multi.wav");
        const bool wrote = writeTestWav(wav);

        auto* track = te::getAudioTracks(edit)[0];
        te::Clip* first = nullptr;
        te::Clip* second = nullptr;

        if (wrote && track != nullptr) {
            const auto startA = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto endA = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(2.0));
            const auto startB = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            const auto endB = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(6.0));
            first = track->insertWaveClip("A", wav, te::ClipPosition{ { startA, endA }, {} }, false).get();
            second = track->insertWaveClip("B", wav, te::ClipPosition{ { startB, endB }, {} }, false).get();
            edit.getUndoManager().clearUndoHistory();
        }

        bool applied = false;
        bool firstUndone = false;
        bool bothSet = false;
        bool bothUndone = false;

        if (first != nullptr && second != nullptr) {
            const auto result = RegionController::setGainDb({ first, second }, -3.0f);
            applied = result.ok;
            bothSet = near(RegionController::read(*first).gainDb, -3.0, 0.01)
                      && near(RegionController::read(*second).gainDb, -3.0, 0.01);

            edit.getUndoManager().undo();
            firstUndone = near(RegionController::read(*first).gainDb, 0.0, 0.01);
            bothUndone = near(RegionController::read(*second).gainDb, 0.0, 0.01);
        }

        check("Region_MultiSelectionIsOneUndoStep", applied && bothSet && firstUndone && bothUndone);
    }

    tempDir.deleteRecursively();
}

} // namespace kantus::tests


