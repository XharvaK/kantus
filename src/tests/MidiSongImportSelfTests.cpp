#include "tests/MidiSongImportSelfTests.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/ExportController.h"
#include "engine/GeneralMidi.h"
#include "engine/MidiSongImport.h"
#include "engine/PatchLibrary.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"

#include <tracktion_engine/tracktion_engine.h>

#include <cmath>

namespace te = tracktion::engine;

namespace kantus::tests {
namespace {

constexpr int kTicks = 480;

void note(juce::MidiMessageSequence& track, int channel, int pitch, double at, double length, int velocity = 90)
{
    track.addEvent(juce::MidiMessage::noteOn(channel, pitch, static_cast<juce::uint8>(velocity)), at * kTicks);
    track.addEvent(juce::MidiMessage::noteOff(channel, pitch), (at + length) * kTicks);
}

juce::File write(const juce::File& file, const std::vector<juce::MidiMessageSequence>& tracks)
{
    juce::MidiFile midi;
    midi.setTicksPerQuarterNote(kTicks);
    for (const auto& track : tracks)
        midi.addTrack(track);
    file.deleteFile();
    juce::FileOutputStream out(file);
    midi.writeTo(out);
    return file;
}

/** Eight bars of 4/4 at 97, then 6/8 at 140. A piano with its pedal, a bass, a horn that fades, drums. */
juce::File bandFile(const juce::File& folder)
{
    juce::MidiMessageSequence conductor, piano, bass, horn, drums;
    conductor.addEvent(juce::MidiMessage::textMetaEvent(3, "My Song"), 0.0);
    conductor.addEvent(juce::MidiMessage::tempoMetaEvent(juce::roundToInt(60000000.0 / 97.0)), 0.0);
    conductor.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4, 4), 0.0);
    conductor.addEvent(juce::MidiMessage::textMetaEvent(6, "Verse"), 0.0);
    conductor.addEvent(juce::MidiMessage::textMetaEvent(6, "Chorus"), 16.0 * kTicks);
    conductor.addEvent(juce::MidiMessage::tempoMetaEvent(juce::roundToInt(60000000.0 / 140.0)), 32.0 * kTicks);
    conductor.addEvent(juce::MidiMessage::timeSignatureMetaEvent(6, 8), 32.0 * kTicks);

    piano.addEvent(juce::MidiMessage::textMetaEvent(3, "Piano RH"), 0.0);
    piano.addEvent(juce::MidiMessage::programChange(1, 0), 0.0);
    piano.addEvent(juce::MidiMessage::controllerEvent(1, 64, 127), 0.0);
    piano.addEvent(juce::MidiMessage::controllerEvent(1, 64, 0), 3.5 * kTicks);
    piano.addEvent(juce::MidiMessage::controllerEvent(1, 91, 40), 0.0);
    note(piano, 1, 60, 0.0, 1.0);
    note(piano, 1, 64, 1.0, 1.0);
    note(piano, 1, 67, 38.0, 1.5); // the third bar of 6/8 starts at 38

    bass.addEvent(juce::MidiMessage::programChange(2, 33), 0.0);
    bass.addEvent(juce::MidiMessage::controllerEvent(2, 7, 50), 0.0);
    bass.addEvent(juce::MidiMessage::controllerEvent(2, 10, 1), 0.0);
    note(bass, 2, 36, 17.0, 2.0);

    horn.addEvent(juce::MidiMessage::programChange(3, 56), 0.0);
    horn.addEvent(juce::MidiMessage::controllerEvent(3, 7, 100), 0.0);
    for (int i = 0; i < 8; ++i)
        horn.addEvent(juce::MidiMessage::controllerEvent(3, 7, 90 - 10 * i), (28.0 + i * 0.5) * kTicks);
    note(horn, 3, 72, 24.0, 8.0);

    note(drums, 10, 36, 0.0, 0.25);
    note(drums, 10, 38, 1.0, 0.25);
    return write(folder.getChildFile("Band.mid"), { conductor, piano, bass, horn, drums });
}

te::AudioTrack* trackNamed(te::Edit& edit, const juce::String& name)
{
    for (auto* track : te::getAudioTracks(edit))
        if (track->getName() == name)
            return track;
    return nullptr;
}

te::MidiClip* clipOf(te::AudioTrack* track)
{
    return track != nullptr && track->getClips().size() == 1 ? dynamic_cast<te::MidiClip*>(track->getClips().getFirst()) : nullptr;
}

/** Where a note is heard in the song, in beats, or -1 when it lies outside its region. */
double heardAt(te::MidiClip* clip, int index)
{
    if (clip == nullptr || index >= clip->getSequence().getNumNotes())
        return -1.0;
    const auto start = clip->getSequence().getNote(index)->getStartBeat().inBeats() - clip->getOffsetInBeats().inBeats();
    return start < -1.0e-6 || start >= clip->getLengthInBeats().inBeats() ? -1.0 : clip->getStartBeat().inBeats() + start;
}

bool near(double a, double b, double within = 0.01)
{
    return std::abs(a - b) <= within;
}

bool hasSound(te::AudioTrack* track)
{
    if (track == nullptr)
        return false;
    for (auto* plugin : track->pluginList)
        if (plugin->isSynth())
            return true;
    return false;
}

} // namespace

void runMidiSongImportSelfTests(const std::function<void(const juce::String&, bool)>& check)
{
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("KantusMidiImport_" + juce::Uuid().toString());
    folder.createDirectory();
    const auto file = bandFile(folder);

    // Into an empty song: the file is the song.
    {
        AudioSession session(false);
        auto& project = session.getProjectController();
        project.resetToEmptyProject(session.getPluginHostManager());
        auto& edit = session.getEdit();
        const int before = te::getAudioTracks(edit).size();
        const double bpm = edit.tempoSequence.getTempo(0)->getBpm();

        const auto result = MidiSongImport::import(project, file, nullptr, 7.0);
        auto* piano = trackNamed(edit, "Piano RH");
        auto* bass = trackNamed(edit, "Fingered Bass");
        auto* horn = trackNamed(edit, "Trumpet");
        auto* drums = trackNamed(edit, "Drums");
        check("MidiImport_GivesEachPartATrackWithItsNameAndASound (" + result.message + result.error + ")",
              result.ok && result.clips.size() == 4 && te::getAudioTracks(edit).size() == before + 4 && hasSound(piano) && hasSound(bass)
                  && hasSound(horn) && hasSound(drums));

        auto& tempo = edit.tempoSequence;
        check("MidiImport_AnEmptySongTakesTempoAndMeter",
              tempo.getNumTempos() == 2 && near(tempo.getTempo(0)->getBpm(), 97.0) && near(tempo.getTempo(1)->getBpm(), 140.0)
                  && near(tempo.getTempo(1)->getStartBeat().inBeats(), 32.0) && tempo.getNumTimeSigs() == 2
                  && tempo.getTimeSig(1)->numerator.get() == 6 && tempo.getTimeSig(1)->denominator.get() == 8
                  && near(tempo.getTimeSig(1)->getStartBeat().inBeats(), 32.0) && result.message.contains("97"));

        const auto sections = ArrangementController::getSections(edit);
        check("MidiImport_MarkersBecomeSections",
              sections.size() == 2 && sections[0].name == "Verse" && sections[1].name == "Chorus" && near(sections[1].startBeat, 16.0));

        // In 6/8 a beat of the engine is an eighth: 38 quarters are 32 + 12 beats.
        auto* played = clipOf(piano);
        check("MidiImport_NotesSoundWhereTheFileHasThem (" + juce::String(heardAt(played, 2)) + ")",
              near(heardAt(played, 0), 0.0) && near(heardAt(played, 1), 1.0) && near(heardAt(played, 2), 44.0) && near(heardAt(clipOf(bass), 0), 17.0)
                  && clipOf(bass) != nullptr && near(clipOf(bass)->getStartBeat().inBeats(), 16.0) && near(clipOf(bass)->getLengthInBeats().inBeats(), 4.0));

        int pedals = 0, others = 0;
        if (played != nullptr)
            for (auto* controller : played->getSequence().getControllerEvents())
                ++(controller->getType() == 64 ? pedals : others);
        check("MidiImport_KeepsThePedal", pedals == 2 && others == 0);

        const auto* fader = bass != nullptr ? bass->getVolumePlugin() : nullptr;
        auto* ride = horn != nullptr ? horn->getVolumePlugin() : nullptr;
        check("MidiImport_LevelsGoToTheFader",
              fader != nullptr && near(fader->getVolumeDb(), 40.0 * std::log10(0.5), 0.1) && fader->getPan() < -0.95f && ride != nullptr
                  && ride->volParam->getCurve().getNumPoints() >= 8 && fader->volParam->getCurve().getNumPoints() == 0);

        project.undo();
        check("MidiImport_IsOneUndoStep",
              te::getAudioTracks(edit).size() == before && near(edit.tempoSequence.getTempo(0)->getBpm(), bpm)
                  && edit.tempoSequence.getNumTimeSigs() == 1 && ArrangementController::getSections(edit).empty());
        project.redo();
        check("MidiImport_ComesBackWithRedo",
              near(heardAt(clipOf(trackNamed(edit, "Piano RH")), 2), 44.0) && near(edit.tempoSequence.getTempo(0)->getBpm(), 97.0));
    }

    // Out again, and nothing is lost on the way.
    {
        AudioSession session(false);
        auto& project = session.getProjectController();
        project.resetToEmptyProject(session.getPluginHostManager());
        auto& edit = session.getEdit();
        MidiSongImport::import(project, file, nullptr, 0.0);

        const auto before = MidiFileSong::read(file);
        const auto out = folder.getChildFile("Out.mid");
        juce::String error;
        const bool written = ExportController(edit).exportMidi(out, {}, {}, &error);
        const auto after = MidiFileSong::read(out, &error);
        juce::StringArray lost;
        if (! written || ! after.has_value() || after->parts.size() != before->parts.size())
            lost.add("parts " + error);
        else {
            for (std::size_t i = 0; i < before->parts.size(); ++i) {
                const auto& was = before->parts[i];
                const auto& is = after->parts[i];
                if (is.name != was.name)
                    lost.add("the name " + was.name + ", now " + is.name);
                if (is.drums != was.drums || (! was.drums && is.program != was.program))
                    lost.add("the sound of " + was.name + ", " + juce::String(was.program) + ", now " + juce::String(is.program));
                if (is.notes.size() != was.notes.size())
                    lost.add("notes of " + was.name);
                else
                    for (std::size_t n = 0; n < was.notes.size(); ++n)
                        if (is.notes[n].pitch != was.notes[n].pitch || ! near(is.notes[n].start, was.notes[n].start)
                            || ! near(is.notes[n].length, was.notes[n].length, 0.02) || is.notes[n].velocity != was.notes[n].velocity)
                            lost.add("note " + juce::String(n) + " of " + was.name);
                if (std::abs(is.pan - was.pan) > 1)
                    lost.add("the place of " + was.name + ", now " + juce::String(is.pan));
                const auto levelAt = [](const MidiFileSong::Part& part, double quarter) {
                    int level = 100;
                    for (const auto& [at, volume] : part.volumes)
                        if (at <= quarter + 0.001)
                            level = volume;
                    return level;
                };
                for (const double quarter : { 0.0, 27.0, 29.5, 40.0 })
                    if (std::abs(levelAt(is, quarter) - levelAt(was, quarter)) > 2)
                        lost.add("the volume of " + was.name + " at " + juce::String(quarter) + ", now " + juce::String(levelAt(is, quarter)));
                if (is.controllers.size() != was.controllers.size())
                    lost.add("controllers of " + was.name);
            }
            if (after->tempos.size() != 2 || ! near(after->tempos[1].second, 140.0) || ! near(after->tempos[1].first, 32.0))
                lost.add("the tempo");
            if (after->meters.size() != 2 || after->meters[1].denominator != 8 || ! near(after->meters[1].at, 32.0))
                lost.add("the meter");
            if (after->sections != before->sections)
                lost.add("the sections");
        }
        check("MidiImport_ExportWritesWhatImportReads" + (lost.isEmpty() ? juce::String() : " (lost: " + lost.joinIntoString("; ") + ")"), lost.isEmpty());

        juce::StringArray silent, wrong;
        for (const auto& patch : PatchLibrary::shared().allPatches())
            if (! patch.id.startsWith("mix.") && ! patch.id.startsWith("vox.") && GeneralMidi::of(patch).program < 0)
                silent.add(patch.id);
        for (int program = 0; program < 128; ++program)
            if (PatchLibrary::shared().findPatch(GeneralMidi::patchFor(program).id) == nullptr)
                wrong.add(GeneralMidi::nameOf(program));
        check("GeneralMidi_EveryPatchIsAnInstrumentAndEveryInstrumentHasOne" + juce::String((silent.isEmpty() && wrong.isEmpty()) ? "" : " (") + silent.joinIntoString(", ") + wrong.joinIntoString(", "), silent.isEmpty() && wrong.isEmpty());
    }

    // Into a song that has music: the song stays as it is, and the parts start where they were dropped.
    {
        AudioSession session(false);
        auto& project = session.getProjectController();
        project.resetToEmptyProject(session.getPluginHostManager());
        auto& edit = session.getEdit();
        edit.tempoSequence.getTempo(0)->setBpm(110.0);
        auto* mine = project.addMidiTrack("Mine");
        mine->insertMIDIClip("Music", { te::TimePosition(), te::TimePosition::fromSeconds(2.0) }, nullptr);

        const auto result = MidiSongImport::import(project, file, mine, 16.0);
        check("MidiImport_ASongWithMusicKeepsItsTempo (" + result.message + ")",
              result.ok && edit.tempoSequence.getNumTempos() == 1 && near(edit.tempoSequence.getTempo(0)->getBpm(), 110.0)
                  && ArrangementController::getSections(edit).empty() && result.message.contains("110") && result.message.contains("97")
                  && mine->getClips().size() == 1);
        check("MidiImport_StartsWhereItIsDropped",
              near(heardAt(clipOf(trackNamed(edit, "Piano RH")), 0), 16.0) && near(heardAt(clipOf(trackNamed(edit, "Piano RH")), 1), 17.0)
                  && near(heardAt(clipOf(trackNamed(edit, "Fingered Bass")), 0), 33.0));

        // One part goes onto the track it is dropped on. The same name twice gets a number.
        juce::MidiMessageSequence melody;
        note(melody, 1, 72, 0.0, 1.0);
        note(melody, 1, 74, 3.0, 0.5);
        const auto one = write(folder.getChildFile("Melody.mid"), { melody });
        const int tracks = te::getAudioTracks(edit).size();
        const auto onto = MidiSongImport::import(project, one, mine, 32.0);
        auto* added = onto.clips.size() == 1 ? dynamic_cast<te::MidiClip*>(te::findClipForID(edit, onto.clips.front())) : nullptr;
        check("MidiImport_OnePartGoesOntoTheTrack (" + onto.message + ")",
              onto.ok && te::getAudioTracks(edit).size() == tracks && mine->getClips().size() == 2 && near(heardAt(added, 1), 35.0) && hasSound(mine)
                  && onto.message.isEmpty());

        const auto again = MidiSongImport::import(project, file, nullptr, 0.0);
        check("MidiImport_ASecondPianoGetsANumber", again.ok && trackNamed(edit, "Piano RH 2") != nullptr);

        juce::String error;
        check("MidiImport_MergedNotesAreInsideTheirRegion",
              ExportController::importMidi(edit, *project.addMidiTrack("Merged"), file, 20.0, &error)
                  && near(heardAt(clipOf(trackNamed(edit, "Merged")), 0), 20.0));
    }

    // Everything on one track, as many files from the web are.
    {
        juce::MidiMessageSequence all;
        all.addEvent(juce::MidiMessage::textMetaEvent(3, "Some Song"), 0.0);
        all.addEvent(juce::MidiMessage::programChange(4, 24), 0.0);
        all.addEvent(juce::MidiMessage::programChange(5, 73), 0.0);
        note(all, 4, 55, 0.0, 1.0);
        note(all, 5, 79, 1.0, 1.0);
        note(all, 10, 42, 0.0, 0.25);
        const auto song = MidiFileSong::read(write(folder.getChildFile("One track.mid"), { all }));
        juce::StringArray names;
        if (song.has_value())
            for (const auto& part : song->parts)
                names.add(part.name);
        check("MidiImport_ChannelsOfOneTrackAreParts (" + names.joinIntoString(", ") + ")",
              names == juce::StringArray({ "Nylon Guitar", "Flute", "Drums" }) && song->parts[2].drums);

        juce::String error;
        const auto empty = folder.getChildFile("Not midi.mid");
        empty.replaceWithText("not a midi file");
        check("MidiImport_SaysWhenItCannotRead", ! MidiFileSong::read(empty, &error).has_value() && error.isNotEmpty());
    }

    folder.deleteRecursively();
}

} // namespace kantus::tests
