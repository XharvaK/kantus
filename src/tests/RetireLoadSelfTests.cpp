#include "tests/RetireLoadSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/KomitesController.h"
#include "engine/LegacyPlayerRegions.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <tuple>
#include <vector>

namespace kantus::tests {

namespace {

/** Suite filter name: --self-test-suite=retire-load. */
constexpr const char* kRetireLoadSuiteName = "retire-load";

namespace te = tracktion;

using NoteShape = std::tuple<int, double, double, int>;

std::vector<NoteShape> noteShapesOf(const te::MidiClip& clip)
{
    std::vector<NoteShape> notes;

    for (const auto* note : clip.getSequence().getNotes())
        if (note != nullptr)
            notes.emplace_back(note->getNoteNumber(),
                               note->getStartBeat().inBeats(),
                               note->getLengthBeats().inBeats(),
                               note->getVelocity());

    std::sort(notes.begin(), notes.end());
    return notes;
}

te::MidiClip* findClipNamed(te::Edit& edit, const juce::String& name)
{
    for (auto* track : te::getAudioTracks(edit))
        for (auto* clip : track->getClips())
            if (auto* midi = dynamic_cast<te::MidiClip*>(clip))
                if (midi->getName() == name)
                    return midi;

    return nullptr;
}

juce::File writeHumWav(const juce::File& dir)
{
    const auto file = dir.getChildFile("hum.wav");
    file.deleteFile();

    juce::WavAudioFormat format;
    std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());

    if (stream == nullptr)
        return {};

    auto writer = format.createWriterFor(
        stream,
        juce::AudioFormatWriter::Options {}
            .withSampleRate(48000.0)
            .withNumChannels(1)
            .withBitsPerSample(16));

    if (writer == nullptr)
        return {};

    juce::AudioBuffer<float> buffer(1, 4800);
    auto* samples = buffer.getWritePointer(0);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
        samples[i] = 0.2f * std::sin(juce::MathConstants<float>::twoPi * 220.0f
                                     * static_cast<float>(i) / 48000.0f);

    writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
    return file;
}

void addLegacyPlayerState(te::MidiClip& clip, const juce::String& type)
{
    juce::ValueTree player(juce::Identifier("PLAYER"));
    player.setProperty(juce::Identifier("type"), type, nullptr);
    player.setProperty(juce::Identifier("generatorVersion"), 3, nullptr);
    player.setProperty(juce::Identifier("generatorRevision"), 6, nullptr);
    player.setProperty(juce::Identifier("style"), "rock", nullptr);
    clip.state.addChild(player, -1, nullptr);
}

} // namespace

void runRetireLoadSelfTests(AudioSession& session,
                            const std::function<void(const juce::String&, bool)>& check)
{
    // 1. A project written by the old players opens with its notes and no player state.
    {
        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusRetireLoad_"
                                               + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const auto editFile = tempDir.getChildFile("LegacyProject.tracktionedit");

        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        edit->ensureNumberOfAudioTracks(1);
        auto* track = te::getAudioTracks(*edit)[0];

        const auto start = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
        const auto end = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
        auto legacyPtr = track->insertMIDIClip("Legacy Player Region", { start, end }, nullptr);
        auto plainPtr = track->insertMIDIClip("Plain MIDI Region", { start, end }, nullptr);
        auto* legacy = legacyPtr.get();
        auto* plain = plainPtr.get();

        const std::vector<NoteShape> legacyNotes {
            { 36, 0.0, 0.5, 110 }, { 38, 1.0, 0.25, 96 }, { 42, 2.5, 0.125, 80 }
        };
        const std::vector<NoteShape> plainNotes {
            { 60, 0.0, 1.0, 100 }, { 64, 2.0, 1.0, 90 }
        };

        auto& legacySeq = legacy->getSequence();
        for (const auto& [pitch, beat, length, velocity] : legacyNotes)
            legacySeq.addNote(pitch, te::BeatPosition::fromBeats(beat),
                              te::BeatDuration::fromBeats(length), velocity, 0, nullptr);

        auto& plainSeq = plain->getSequence();
        for (const auto& [pitch, beat, length, velocity] : plainNotes)
            plainSeq.addNote(pitch, te::BeatPosition::fromBeats(beat),
                             te::BeatDuration::fromBeats(length), velocity, 0, nullptr);

        addLegacyPlayerState(*legacy, "drummer");
        check("RetireLoad_FixtureHasPlayerState",
              legacy->state.getChildWithName(juce::Identifier("PLAYER")).isValid()
                  && ! plain->state.getChildWithName(juce::Identifier("PLAYER")).isValid());

        te::EditFileOperations fileOps(*edit);
        const bool saved = fileOps.writeToFile(editFile, false);

        // The recognition test the old player code used reports exactly the one player clip.
        const int convertedBeforeLoad = LegacyPlayerRegions::convertToPlainMidi(*edit);

        ProjectController controller(session.getEngine(), *edit);
        auto loaded = controller.loadProjectBundle(editFile);

        check("RetireLoad_FileLoads", saved && loaded != nullptr);

        if (loaded != nullptr) {
            auto* loadedLegacy = findClipNamed(*loaded, "Legacy Player Region");
            auto* loadedPlain = findClipNamed(*loaded, "Plain MIDI Region");

            check("RetireLoad_ClipKeepsNotesAndName",
                  loadedLegacy != nullptr && noteShapesOf(*loadedLegacy) == legacyNotes);

            check("RetireLoad_PlayerStateRemoved",
                  loadedLegacy != nullptr
                      && ! loadedLegacy->state.getChildWithName(juce::Identifier("PLAYER")).isValid());

            check("RetireLoad_PlainClipUntouched",
                  loadedPlain != nullptr
                      && ! loadedPlain->state.getChildWithName(juce::Identifier("PLAYER")).isValid()
                      && noteShapesOf(*loadedPlain) == plainNotes);

            check("RetireLoad_ConvertReportsOne", convertedBeforeLoad == 1);
        }

        tempDir.deleteRecursively();
    }

    // 2. Hum to Band with Bass and Drums on: two Komites players listening to the hum track,
    // one undo step.
    {
        AudioSession local(false);
        auto& edit = local.getEdit();

        auto* humTrack = local.getProjectController().addAudioTrack("Hum");
        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusRetireHum_"
                                               + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const auto wav = writeHumWav(tempDir);

        auto* humClip = humTrack != nullptr && wav.existsAsFile()
                            ? dynamic_cast<te::WaveAudioClip*>(
                                  local.getProjectController().importAudioFile(*humTrack, wav, 0.0))
                            : nullptr;

        const int tracksBefore = te::getAudioTracks(edit).size();

        AudioToMidiResult result;
        result.ok = true;
        result.audioDurationSeconds = 0.1;
        result.beatGrid.ok = true;
        result.beatGrid.bpm = 120.0;
        result.beatGrid.numerator = 4;
        result.beatGrid.denominator = 4;

        AudioToMidiApplyOptions options;
        options.writeMidi = false;
        options.applyTempo = false;
        options.applyChords = false;
        options.buildBackingBand = true;
        options.bandInstruments = { "bass", "drums" };
        options.asyncInstrumentLoad = false;
        options.undoLabel = "Hum to Band";

        const auto receipt = AudioToMidiWorkflow::applyToEdit(local, humClip, result, options);
        undo::sealOpenTransaction(edit);

        auto* controller = local.getKomitesController();
        const auto players = controller != nullptr ? controller->getPlayerTracks()
                                                   : juce::Array<te::AudioTrack*>();

        bool listensToHum = ! players.isEmpty();
        for (auto* player : players) {
            const auto state = controller->getState(*player);
            listensToHum = listensToHum && state.has_value() && state->listensTo.contains(humTrack->itemID.toString());
        }

        check("RetireLoad_HumToBandCreatesTwoPlayers",
              receipt.ok && receipt.bandTrackIds.size() == 2 && players.size() == 2
                  && listensToHum);

        check("RetireLoad_HumToBandIsOneUndoStep",
              edit.getUndoManager().getUndoDescription() == "Hum to Band");

        edit.getUndoManager().undo();
        local.flushPendingDocumentChanges();

        check("RetireLoad_HumToBandUndoRemovesPlayers",
              te::getAudioTracks(edit).size() == tracksBefore
                  && (controller == nullptr || controller->getPlayerTracks().isEmpty()));

        tempDir.deleteRecursively();
    }
}

} // namespace kantus::tests
