#include "engine/PlainRequest.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/KomitesPresets.h"
#include "engine/LeadIns.h"
#include "engine/MarkerController.h"
#include "engine/PartWriter.h"
#include "engine/PatchLibrary.h"
#include "engine/PlainReaders.h"
#include "engine/ProjectController.h"
#include "engine/SongKey.h"
#include "engine/TempoGrid.h"
#include "engine/UndoScope.h"
#include "engine/MixSnapshotController.h"
#include "engine/VolumeShape.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>

namespace kantus {

namespace te = tracktion;

namespace {

using commands::makeObject;
using commands::setProp;
using namespace plain;

//==============================================================================
Request tempo(const juce::String& s, const SongFacts& facts)
{
    double bpm = 0.0;
    if (const auto to = fits(s, "(?:set |change |put |make )?(?:song )?(?:tempo|bpm|speed)(?: to| at| is)? (\\d+(?:\\.\\d+)?)(?: bpm)?"))
        bpm = to[1].getDoubleValue();
    else if (const auto bare = fits(s, "(?:set |make |play |go |change )?(?:it |song )?(?:to |at )?(\\d+(?:\\.\\d+)?) (?:bpm|beats per minute)"))
        bpm = bare[1].getDoubleValue();
    else if (const auto by = fits(s, "(?:tempo |speed )?(up|down|faster|slower|speed up|slow down)(?: by)? (\\d+)(?: bpm)?");
             by && (s.contains("tempo") || s.contains("bpm") || s.contains("speed") || s.contains("faster") || s.contains("slow")))
        bpm = facts.tempo + (by[1] == "up" || by[1] == "faster" || by[1] == "speed up" ? 1.0 : -1.0) * by[2].getDoubleValue();
    else if (const auto feel = fits(s, "(?:make |play |go |song |tempo )?(?:it |song )?(?:(bit|little|slightly|much|lot|way) )?"
                                       "(faster|slower|speed it up|speed up|slow it down|slow down)(?: (bit|little|slightly|lot))?")) {
        const auto amount = feel[1] + feel[3];
        const double share = juce::StringArray { "bit", "little", "slightly" }.contains(amount) ? 0.03
                             : amount.isNotEmpty()                                              ? 0.12
                                                                                                : 0.06;
        const double step = juce::jmax(1.0, std::round(facts.tempo * share));
        bpm = std::round(facts.tempo) + (feel[2] == "faster" || feel[2].startsWith("speed") ? step : -step);
    }

    if (bpm < 20.0 || bpm > 300.0)
        return {};
    const auto number = plainNumber(bpm);
    auto args = object({ { "bpm", bpm } });
    const auto from = facts.tempoFromBar > 1 ? " from bar " + juce::String(facts.tempoFromBar) : juce::String();
    if (facts.tempoIndex > 0)
        setProp(args, "index", facts.tempoIndex);
    return change("Set the tempo" + from + " to " + number, "The tempo" + from + " is " + number + ".", { { "tempo.set", args } });
}

Request timeSignature(const juce::String& s)
{
    auto caught = fits(s, "(?:set |change |use )?(?:time signature |meter |time )?(?:to |in )?(\\d+)/(2|4|8|16)(?: time)?");
    if (! caught)
        caught = fits(s, "(?:set |change |use )?(?:time signature |meter )(?:to |in )?(\\d+) (4|8)(?: time)?");
    if (! caught)
        caught = fits(s, "(?:set |change |use )?(?:to |in )?(\\d+) (4|8) time");
    if (! caught || caught[1].getIntValue() < 1 || caught[1].getIntValue() > 32)
        return {};
    const auto text = caught[1] + "/" + caught[2];
    return change("Set the time signature to " + text, "The time signature is " + text + ".",
                  { { "tempo.signatureAdd", object({ { "numerator", caught[1].getIntValue() },
                                                     { "denominator", caught[2].getIntValue() },
                                                     { "bar", 1 } }) } });
}

//==============================================================================
Request rename(const juce::String& typed, const juce::String& s, const SongFacts& facts)
{
    const auto caught = fits(s, "(?:rename|call|name) (.+?)(?: (?:to|as))? (.+)");
    if (! caught || ! (s.startsWith("rename") || s.contains(" it ") || s.contains("this ") || s.contains("track")))
        return {};
    for (const auto& pattern : { "(?:rename) (.+?) (?:to|as) (.+)", "(?:call|name) (this track|track|it|this) (.+)" }) {
        const auto parts = fits(s, pattern);
        if (! parts)
            continue;
        // The new name keeps its capitals.
        const auto last = juce::jmax(0, typed.length() - parts[2].length());
        auto name = typed.substring(last).equalsIgnoreCase(parts[2]) ? typed.substring(last) : parts[2];
        const auto tracks = Finder(facts).tracksFor(parts[1]);
        if (const auto section = Finder(facts).sectionFor(parts[1]); tracks.empty() && section.has_value())
            return change("Rename " + section->name + " at bar " + juce::String(facts.barForBeat(section->startBeat)) + " to " + capital(name),
                          "It is called " + capital(name) + " now.",
                          { { "marker.rename", object({ { "markerId", section->id }, { "name", capital(name) } }) } });
        if (tracks.size() != 1)
            return {};
        return change("Rename " + tracks[0].name + " to " + capital(name), "It is called " + capital(name) + " now.",
                      { { "track.rename", object({ { "trackId", tracks[0].id }, { "name", capital(name) } }) } });
    }
    return {};
}

//==============================================================================
Request menuCommand(const juce::String& typed, const juce::String& s, const SongFacts& facts)
{
    struct Phrase { const char* pattern; const char* command; const char* says; };
    static const Phrase phrases[] {
        { "play|start|start playing|play it|play song|play music|start music|start song|hit play", "kantus.transport.togglePlay", "Play" },
        { "stop|pause|stop playing|stop it|stop music|stop song|stop playback|stop here|pause it|pause music|pause song|pause playback|pause here", "kantus.transport.stop", "Stop" },
        { "record|start recording|rec|hit record", "kantus.transport.toggleRecord", "Record" },
        { "undo|undo that|undo it|take that back|take it back|go back one step", "kantus.edit.undo", "Undo" },
        { "redo|redo that|redo it", "kantus.edit.redo", "Redo" },
        { "save|save it|save song|save this", "kantus.file.save", "Save the song" },
        { "save as|save copy|save song as|save under another name|save as new song", "kantus.file.saveAs", "Save the song under another name" },
        { "new song|start new song|start over", "kantus.file.newProject", "Start a new song" },
        { "open|open song|open another song|load song", "kantus.file.openProject", "Open a song" },
        { "import|import audio|import file|import midi|add file|open file", "kantus.file.import", "Import audio or MIDI" },
        { "bounce|bounce it|bounce song|export|export it|export song|render|render it|render song|make wav|save as wav|export wav|export as wav|export to wav|"
          "export it for spotify|export it for streaming|export it for youtube|export song for spotify|export stems|bounce stems|export tracks|bounce tracks|export all tracks|export each track|export stems as wav", "kantus.file.exportWav", "Bounce the song" },
        { "mp3|make mp3|quick mp3|bounce mp3|export mp3|bounce to mp3|export to mp3|export as mp3|export song as mp3|bounce as mp3|bounce song as mp3|save as mp3|save it as mp3|save song as mp3|send me mp3|make mp3 of song|mp3 of song|send it to phone|send song to phone|send this to phone|put it on phone|put song on phone|get it on phone|share it|share song|send it to friend|send it to band", "kantus.file.roughMix", "Make a quick MP3 of the song" },
        { "master|master it|master song|master this|finish song|make song louder|make everything louder|turn everything up|turn song up|everything louder", "kantus.mix.finishSong", "Balance and master the song" },
        { "balance|balance levels|balance mix|balance it|level tracks|mix it|mix song|fix mix|clean up mix|"
          "mix sounds bad|mix sounds muddy|mix sounds boomy|mix sounds thin|mix sounds harsh|mix sounds dull|mix is muddy|mix is bad|is mix good|is mix ok|is mix balanced|"
          "is song too loud|is mix too loud|is song loud enough|is mix loud enough|is it loud enough", "kantus.mix.finishSong", "Balance and master the song" },
        { "cut here|cut it here|cut this here|split here|split it here|split this here|split region|split region here|split this region|split this region here|cut region|cut region here|cut this region|"
          "cut this region here|split at playhead|cut at playhead", "kantus.edit.splitAtPlayhead", "Split at the playhead" },
        { "open last song|open recent song|open previous song|open recent", "kantus.file.openProject", "Open a song" },
        { "tune|tune up|tune guitar|tune bass|tuner|open tuner", "kantus.view.toggleTuner", "Open the tuner" },
        { "hum|hum song|hum it|hum tune|hum melody|i have tune|i have melody|i have idea|i have song idea|let me hum", "kantus.record.sketch", "Hum a song" },
        { "jam|jam with me|start jam|start jamming|open jam", "kantus.komites.jam", "Jam with Magenta" },
        { "split stems|split into stems|separate stems|remove vocals|take out vocals|take vocals out|split audio|separate vocals", "kantus.mix.separateStems", "Split the audio into stems" },
        { "keep that|keep it|keep what i played|keep what i just played|capture that|capture it|save that take", "kantus.record.captureLastTake", "Keep what you just played" },
        { "try another|try another version|another version|another 1|different 1|something else|try something else", "kantus.komites.vary", "Try another version" },
        { "change sound|change its sound|other sound|another sound|different sound|try another sound|show sounds|sounds", "kantus.komites.sound", "Change the sound of the Magenta track" },
        { "new pattern|add pattern|make pattern|drum pattern|add drum pattern|new drum pattern|make drum pattern|step sequencer|open step sequencer|drum grid|drum machine|program drums|write drums", "kantus.pattern.new", "Make a new pattern" },
        { "rewind|go back|back|back to top|from top", "kantus.navigate.returnToStart", "Go to the start" },
        { "show everything|show whole song|show all|zoom to fit|zoom out all way|fit song|fit everything|zoom to song|see whole song|see everything", "kantus.navigate.zoomToSong", "Show the whole song" },
        { "zoom in|closer|zoom in more", "kantus.navigate.zoomIn", "Zoom in" },
        { "zoom out|zoom out more", "kantus.navigate.zoomOut", "Zoom out" },
        { "audio settings|sound settings|midi settings|change audio interface", "kantus.window.audioMidiSettings", "Open the audio settings" },
        { "no sound|i hear nothing|i cant hear anything|there is no sound|why is there no sound", "kantus.window.audioMidiSettings", "Check the audio settings" },
        { "show mixer|open mixer|hide mixer|close mixer", "kantus.view.toggleMixer", "Show or hide the mixer" },
        { "show library|open library|hide library|close library", "kantus.view.toggleLibrary", "Show or hide the Library" },
        { "show piano roll|open piano roll|close piano roll|edit notes", "kantus.view.togglePianoRoll", "Show or hide the piano roll" },
        { "add comment|leave comment|leave note|write comment", "kantus.comment.addAtSelection", "Add a comment here" },
        { "shortcuts|show shortcuts|keyboard shortcuts|which keys are there", "kantus.help.keyboardShortcuts", "Show the shortcuts" },
        { "rehearse|let me rehearse|practise|practice", "kantus.record.rehearse", "Rehearse the cycle" },
    };

    // With a vocal track in the song these words are about that one.
    const bool aboutTrack = nameWords(s).contains("vocal") && ! Finder(facts).tracksFor("vocals").empty() && ! s.contains("separate");
    for (const auto& phrase : phrases)
        if (juce::StringArray::fromTokens(phrase.pattern, "|", {}).contains(s) && ! aboutTrack)
            return action(phrase.says, { { phrase.command, {}, true } });

    if (fits(s, "(?:join|merge|glue|combine)(?: (?:these|them|this|regions|region|these regions|selected regions|both regions|2 regions))?(?: together)?|(?:put|stick) (?:these|them) together"))
        return facts.selectedRegions.has_value() && facts.selectedRegions->size() < 2
                   ? Request(nothingToDo("Select the regions first: hold Shift and click each of them."))
                   : Request(action("Join the selected regions", { { "kantus.edit.joinRegions", {}, true } }));

    auto named = fits(s, "save (?:it |song |this |this song )?(?:as|under) (.+)");
    if (! named)
        named = fits(s, "(?:call|name|title|rename) (?:this |whole )?song (?:(?:to|as|it) )?(.+)|(?:song name|name of (?:this )?song|title of (?:this )?song|song title) (?:is|should be) (.+)|"
                        "(?:this )?song (?:is called|is named|should be called) (.+)");
    if (named) {
        // The name keeps its capitals.
        const auto words = named.parts.back().isNotEmpty() ? named.parts.back() : named.parts.size() > 2 && named.has(2) ? named[2] : named[1];
        const auto plain = typed.trim().trimCharactersAtEnd(".!");
        const auto asTyped = plain.substring(juce::jmax(0, plain.length() - words.length()));
        const auto name = capital(asTyped.equalsIgnoreCase(words) ? asTyped : words);
        return action("Save the song as \"" + name + "\"", { { "kantus.file.saveAs", object({ { "name", name } }), true } });
    }

    if (const auto count = fits(s, "(?:turn |switch )?(?:(on|off|no) )?(?:count in|count me in|count off|countin)(?: (on|off))?(?: please)?")) {
        const bool on = count[1] != "off" && count[1] != "no" && count[2] != "off";
        if (on == facts.countInOn)
            return nothingToDo(on ? "Kantus counts you in already." : "The count-in is off already.");
        return action(on ? "Count me in before recording" : "Turn the count-in off", { { "kantus.record.toggleCountIn", {}, true } });
    }

    if (const auto low = fits(s, "(?:turn |switch )?(?:(on|off) )?low latency(?: mode)?(?: (on|off))?")) {
        const auto wanted = low[1] + low[2];
        if (wanted == (facts.lowLatencyOn ? "on" : "off"))
            return nothingToDo("Low Latency Mode is " + wanted + " already.");
        return action(facts.lowLatencyOn ? "Turn Low Latency Mode off" : "Turn Low Latency Mode on", { { "kantus.transport.toggleLowLatency", {}, true } });
    }

    if (fits(s, "(?:save|keep|remember|store) (?:(?:this|current) )?mix(?: as it is)?|save mix as .+")) {
        const bool b = facts.hasMixA && ! facts.hasMixB;
        return action(b ? "Save as Mix B" : "Save as Mix A", { { b ? "kantus.mix.snapshotSaveB" : "kantus.mix.snapshotSaveA", {}, true } });
    }
    if (fits(s, "(?:compare|switch|swap) (?:(?:2|both|my|saved) )*mix(?:es)?|(?:hear|play) (?:other|mix a|mix b)(?: mix)?|other mix"))
        return facts.hasMixA && facts.hasMixB
                   ? Request(action("Switch between Mix A and Mix B", { { "kantus.mix.snapshotToggleAb", {}, true } }))
                   : Request(nothingToDo("Save two mixes first: \"save this mix\", change something, and save it again."));
    if (fits(s, "(?:(?:add|put) )?(?:master )?limiter(?: (?:on|to|in) (?:(?:master|stereo out|song|whole song|mix|output)))?"))
        return action("Add a limiter to the Stereo Out", { { "kantus.mix.insertMasterLimiter", {}, true } });

    if (const auto click = fits(s, "(?:turn |switch )?(?:(on|off) )?(?:metronome|click|click track)(?: (on|off))?")) {
        const auto wanted = click[1] + click[2];
        if (wanted == "on" || wanted == "off")
            return (wanted == "on") != facts.metronomeOn
                       ? Request(action(wanted == "on" ? "Turn the metronome on" : "Turn the metronome off", { { "kantus.transport.toggleMetronome", {}, true } }))
                       : Request(nothingToDo(wanted == "on" ? "The metronome is on already." : "The metronome is off already."));
    }
    return {};
}

/** The kind of instrument on a track: the player's, or that of the sound it was given. */
juce::String whatItPlays(AudioSession& session, te::AudioTrack& track)
{
    if (auto* players = session.getKomitesController())
        if (const auto state = players->getState(track)) {
            const auto* preset = komites::KomitesPresets::find(state->presetId);
            return (preset != nullptr ? juce::String(preset->family) + " " : juce::String()) + (state->role == "other" ? juce::String() : state->role);
        }
    const auto sound = PatchLibrary::soundOnTrack(track);
    const auto* patch = sound.isNotEmpty() ? PatchLibrary::shared().findPatch(sound) : nullptr;
    return patch != nullptr ? patch->category + " " + patch->subcategory : juce::String();
}

void addWhatPlaysWhere(AudioSession& session, SongFacts& facts)
{
    if (facts.sections.empty())
        return;

    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    const auto markers = MarkerController::getSectionMarkers(edit);
    std::size_t index = 0;

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;
        auto& entry = facts.tracks[index++];
        entry.inSections.resize(facts.sections.size());
        entry.live = entry.player && project.isTrackMonitoring(*track);
        const auto mark = [&](double startBeat, double endBeat, bool sounds) {
            for (std::size_t i = 0; i < facts.sections.size(); ++i)
                if (std::min(endBeat, facts.sections[i].endBeat) - std::max(startBeat, facts.sections[i].startBeat) > 0.01) {
                    entry.inSections[i].hasMusic = true;
                    entry.inSections[i].sounds = entry.inSections[i].sounds || sounds;
                }
        };

        for (auto* clip : track->getClips())
            if (clip != nullptr && ! ProjectController::isTakeCompClip(*clip))
                mark(edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats(),
                     edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats(), ! clip->isMuted());
        for (const auto& folder : project.getTakeFolders(*track)) {
            for (const auto& take : folder.takes)
                mark(take.startBeat, take.startBeat + take.lengthBeats, false);
            for (const auto& segment : folder.compSegments)
                mark(segment.startBeat, segment.endBeat, true);
        }

        if (! entry.player)
            continue;
        const auto state = komites::KomitesController::PlayerState::fromValueTree(
            track->state.getChildWithName(komites::KomitesController::kStateNode));
        for (std::size_t i = 0; i < markers.size() && i < entry.inSections.size(); ++i) {
            entry.inSections[i].energy = komites::KomitesController::energyAt(state, markers[i]);
            for (const auto& section : state.sections)
                if (section.markerId == markers[i].markerId)
                    entry.inSections[i].rests = section.tacet;
        }
    }
}

void addSoundAndMusic(AudioSession& session, te::AudioTrack& track, SongFacts::Track& entry)
{
    auto& project = session.getProjectController();
    const auto& sequence = track.edit.tempoSequence;
    entry.volumeDrawn = VolumeShape::isDrawn(track.edit, &track);
    entry.trimDb = project.getTrackTrimDb(track);
    for (auto* plugin : track.pluginList) {
        if (plugin == nullptr)
            continue;
        entry.hasSends = entry.hasSends || dynamic_cast<te::AuxSendPlugin*>(plugin) != nullptr;
        if (plugin->isEnabled())
            entry.effects.addIfNotAlreadyThere(plugin->getPluginType());
    }

    bool any = false;
    const auto reach = [&entry, &any](double startBeat, double endBeat) {
        entry.startBeat = any ? juce::jmin(entry.startBeat, startBeat) : startBeat;
        entry.endBeat = any ? juce::jmax(entry.endBeat, endBeat) : endBeat;
        any = true;
    };
    for (auto* clip : track.getClips()) {
        if (clip == nullptr || ProjectController::isTakeCompClip(*clip))
            continue;
        if (dynamic_cast<te::MidiClip*>(clip) != nullptr) {
            entry.hasNotes = true;
            if (entry.notesRegionId.isEmpty() || clip->getPosition().time.contains(track.edit.getTransport().getPosition()))
                entry.notesRegionId = clip->itemID.toString();
        }
        entry.hasAudio = entry.hasAudio || dynamic_cast<te::WaveAudioClip*>(clip) != nullptr;
        reach(sequence.toBeats(clip->getPosition().getStart()).inBeats(), sequence.toBeats(clip->getPosition().getEnd()).inBeats());
    }
    for (const auto& folder : project.getTakeFolders(track)) {
        entry.hasTakes = true;
        reach(folder.startBeat, folder.endBeat);
        entry.hasAudio = entry.hasAudio || std::any_of(folder.takes.begin(), folder.takes.end(), [](const auto& take) { return take.audioFile != juce::File(); });
    }

    if (auto* players = session.getKomitesController(); players != nullptr && entry.player)
        if (const auto state = players->getState(track)) {
            const auto* preset = komites::KomitesPresets::find(state->presetId);
            entry.style = state->styleText.isNotEmpty() ? state->styleText : preset != nullptr ? juce::String(preset->prompt) : juce::String();
        }
}

} // namespace

//==============================================================================
SongFacts SongFacts::of(AudioSession& session, const juce::String& selectedTrackId)
{
    SongFacts facts;
    auto& edit = session.getEdit();
    const auto& sequence = edit.tempoSequence;
    facts.selectedTrackId = selectedTrackId;
    facts.playheadBeat = sequence.toBeats(edit.getTransport().getPosition()).inBeats();
    for (int i = 0; i < sequence.getNumTempos(); ++i)
        if (const double from = sequence.getTempo(i)->getStartBeat().inBeats(); from <= facts.playheadBeat + 0.001) {
            facts.tempo = sequence.getTempo(i)->getBpm();
            facts.tempoIndex = i;
            facts.tempoFromBar = tempoGrid::barNumberForBeat(sequence, from + 0.001);
        }
    facts.metronomeOn = session.isMetronomeEnabled();
    facts.countInOn = session.isCountInEnabled();
    facts.masterTrimDb = session.getProjectController().getMasterTrimDb();
    facts.songFades = VolumeShape::isDrawn(edit, nullptr);
    if (auto master = edit.getMasterVolumePlugin())
        facts.masterVolumeDb = master->getVolumeDb();
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && ProjectController::isAuxBusTrack(*track))
            if (auto* from = track->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>())
                facts.buses.push_back({ track->getName(), from->busNumber.get() });
    facts.lowLatencyOn = session.isLowLatencyEnabled();
    const MixSnapshotController mixes(edit);
    facts.hasMixA = mixes.has("A");
    facts.hasMixB = mixes.has("B");
    if (const auto* writer = session.getPartWriter())
        facts.magentaWrites = writer->canWrite();
    facts.cycleOn = edit.getTransport().looping;
    if (facts.cycleOn) {
        const auto range = edit.getTransport().getLoopRange();
        facts.cycleStartBeat = sequence.toBeats(range.getStart()).inBeats();
        facts.cycleEndBeat = sequence.toBeats(range.getEnd()).inBeats();
    }

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;
        Track entry;
        entry.id = track->itemID.toString();
        entry.name = track->getName();
        entry.player = komites::KomitesController::isPlayerTrack(*track);
        entry.takesNotes = ! entry.player && ProjectController::isMidiTrack(*track);
        entry.muted = track->isMuted(false);
        entry.soloed = track->isSolo(false);
        if (auto* volume = track->getVolumePlugin()) {
            entry.volumeDb = volume->getVolumeDb();
            entry.pan = volume->getPan();
        }
        entry.plays = whatItPlays(session, *track);
        addSoundAndMusic(session, *track, entry);
        facts.tracks.push_back(std::move(entry));
    }

    for (const auto& marker : MarkerController::getSectionMarkers(edit)) {
        const auto leadIn = LeadIns::get(edit, marker.markerId);
        juce::StringArray parts;
        for (const auto part : kLeadInParts)
            if (leadIn.has(part))
                parts.add(LeadIns::idOf(part));
        facts.sections.push_back({ marker.markerId, marker.name, marker.startBeat, marker.startBeat + marker.lengthBeats, parts });
    }
    addWhatPlaysWhere(session, facts);

    for (const auto& chord : ChordController::getChords(edit))
        facts.chords.push_back({ chord.clipId.toString(), chord.name, chord.startBeat, chord.lengthBeats });
    std::stable_sort(facts.chords.begin(), facts.chords.end(), [](const Chord& a, const Chord& b) { return a.startBeat < b.startBeat; });
    if (const auto heard = SongKey::heardIn(edit)) {
        facts.keyRoot = heard->key.rootPc;
        facts.keyIsMinor = heard->isMinor();
    }
    const auto chordRow = ChordController::lastRow(edit);
    facts.chordRowBeat = chordRow.first;
    facts.nextChordBeat = chordRow.second;
    auto& controller = session.getProjectController();
    for (const auto* track : te::getAudioTracks(edit)) {
        for (const auto* clip : track->getClips())
            if (! ProjectController::isTakeCompClip(*clip))
                facts.musicEndBeat = juce::jmax(facts.musicEndBeat, sequence.toBeats(clip->getPosition().getEnd()).inBeats());
        for (const auto& folder : controller.getTakeFolders(*track))
            facts.musicEndBeat = juce::jmax(facts.musicEndBeat, folder.endBeat);
    }
    facts.hasMusic = [&edit, &controller](double from, double to) { return ArrangementController::hasMusic(edit, controller, from, to); };
    facts.beatsPerBar = juce::jmax(1.0, tempoGrid::beatForBarNumber(sequence, 2) - tempoGrid::beatForBarNumber(sequence, 1));

    facts.secondsForBeat = [&sequence](double beat) { return sequence.toTime(te::BeatPosition::fromBeats(beat)).inSeconds(); };
    facts.beatForBar = [&sequence](int bar) { return tempoGrid::beatForBarNumber(sequence, bar); };
    facts.barForBeat = [&sequence](double beat) { return tempoGrid::barNumberForBeat(sequence, beat); };
    facts.findSound = [](const juce::String& words) -> std::optional<Sound> {
        const auto wanted = nameWords(words);
        const PatchInfo* best = nullptr;
        int bestScore = 0;
        for (const auto& patch : PatchLibrary::shared().allPatches()) {
            if (patch.trackType == "audio")
                continue;
            const auto name = nameWords(patch.name);
            auto wide = name;
            wide.addArray(nameWords(patch.category));
            wide.addArray(nameWords(patch.subcategory));
            const int score = containsAll(name, wanted) ? 100 - name.size() : containsAll(wide, wanted) ? 50 - name.size() : 0;
            if (score > bestScore) {
                bestScore = score;
                best = &patch;
            }
        }
        return best != nullptr ? std::optional<Sound>(Sound { best->id, best->name }) : std::nullopt;
    };
    return facts;
}

namespace {

Request readSentence(const juce::String& typed, const juce::String& s, const SongFacts& facts)
{
    auto withoutLibrary = facts;
    withoutLibrary.findSound = nullptr;

    // From the narrowest to the widest reading.
    const auto first = [](std::initializer_list<std::function<Request()>> readers) -> Request {
        for (const auto& reader : readers)
            if (auto request = reader())
                return request;
        return {};
    };
    return first({
        [&] { return menuCommand(typed, s, facts); },
        [&] { return tempo(s, facts); },
        [&] { return timeSignature(s); },
        [&] { return questions(s, facts); },
        [&] { return copyBars(s, facts); },
        [&] { return moreOrFewerBars(s, facts); },
        [&] { return leadIn(s, facts); },
        [&] { return repeatChords(s, facts); },
        [&] { return oneChord(typed, facts); },
        [&] { return chords(typed, facts); },
        [&] { return otherKey(typed, s, facts); },
        [&] { return chordIdea(typed, s, facts); },
        [&] { return loop(s, facts); },
        [&] { return fade(s, facts); },
        [&] { return effectAmount(s, facts); },
        [&] { return effect(s, facts); },
        [&] { return moveRegions(s, facts); },
        [&] { return section(s, facts); },
        [&] { return arrange(s, facts); },
        [&] { return whoPlays(typed, s, facts); },
        [&] { return whoPlaysInBars(s, facts); },
        [&] { return loudnessInSections(s, facts); },
        [&] { return makeRoom(s, facts); },
        [&] { return pan(s, facts); },
        [&] { return muteOrSolo(s, facts); },
        [&] { return playDifferently(s, facts); },
        [&] { return tone(s, facts); },
        [&] { return loudness(s, facts); },
        [&] { return goSomewhere(s, facts); },
        [&] { return wholeTrack(s, facts); },
        [&] { return otherSound(s, facts); },
        [&] { return rename(typed, s, facts); },
        [&] { return newTrack(typed, s, withoutLibrary); },
        [&] { return players(s, facts); },
        [&] { return newTrack(typed, s, facts); },
    });
}

} // namespace

std::optional<PlainRequest> PlainRequest::understand(const juce::String& words, const SongFacts& facts)
{
    const auto typed = words.trim();
    if (typed.isEmpty() || typed.length() > 120)
        return {};
    const auto s = readable(typed);
    if (s.isEmpty())
        return {};
    if (auto request = readSentence(typed, s, facts))
        return request;
    return whatIsMissing(s, facts, [&](const SongFacts& others) { return readSentence(typed, s, others); },
                         [&](const juce::String& others) { return readSentence(others, readable(others), facts).has_value(); });
}

juce::String PlainRequest::run(AudioSession& session, const std::function<bool(const juce::String&, const juce::var&)>& runMenuCommand) const
{
    auto& edit = session.getEdit();
    const bool changesSong = undoName.isNotEmpty();
    std::unique_ptr<undo::BatchScope> batch;
    if (changesSong) {
        undo::beginBatchTransaction(edit, undoName);
        batch = std::make_unique<undo::BatchScope>();
    }

    juce::String problem;
    juce::var made;
    for (const auto& step : steps) {
        if (step.isMenuCommand) {
            if (runMenuCommand == nullptr || ! runMenuCommand(step.id, step.args))
                problem = "This does not work right now.";
        } else {
            auto args = step.args.clone();
            for (const auto* id : { "trackId", "markerId" })
                if (args[id].toString() == "$new")
                    setProp(args, id, made);
            CommandService service(session);
            const auto result = service.execute(step.id, args, {}, std::nullopt, false, true);
            if (result.status == "rejected" || result.status == "needs_confirmation")
                problem = result.errorMessage.isNotEmpty() ? result.errorMessage : juce::String("This does not work right now.");
            if (step.id == "track.create")
                made = result.readback["trackId"];
            else if (step.id == "section.insert")
                made = result.readback["markerId"];
        }
        if (problem.isNotEmpty())
            break;
    }

    batch.reset();
    if (changesSong) {
        if (problem.isNotEmpty())
            session.getProjectController().undoCurrentTransactionOnly();
        undo::beginUnnamedTransaction(edit);
    }
    return problem;
}

juce::StringArray PlainRequest::examplesFor(const SongFacts& facts, int howMany, int turn)
{
    juce::StringArray wanted;
    const auto canDo = [&facts](const juce::String& words) {
        const auto request = understand(words, facts);
        return request.has_value() && ! request->nothingToDo;
    };

    if (facts.tracks.empty()) {
        wanted = { "Make me a chill beat", "A slow funk groove at 92 BPM", "Chords Am F C G", "Record vocals", "Tempo 92", "Add a piano", "Let me hum a tune" };
    } else {
        const auto sounds = [](const Track& track, std::size_t place) { return place < track.inSections.size() && track.inSections[place].sounds; };
        const auto isShort = [](const juce::String& name) { return name.isNotEmpty() && name.length() <= 24; };
        const auto firstOf = [&](const std::function<bool(const Track&)>& matches) -> juce::String {
            for (const auto& track : facts.tracks)
                if (isShort(track.name) && matches(track))
                    return track.name;
            return {};
        };
        const auto named = [&](const Section& section) {
            return (section.name.containsAnyOf("0123456789") ? "" : "the ") + section.name;
        };
        const auto player = firstOf([](const Track& track) { return track.player; });
        const auto recording = firstOf([](const Track& track) { return ! track.player; });
        const auto anyone = recording.isNotEmpty() ? recording : player;

        if (player.isEmpty() && anyone.isNotEmpty())
            wanted.add("Add a bass that follows " + anyone);

        // Who could rest, where others go on: from the start of the song.
        for (std::size_t place = 0; place < facts.sections.size() && wanted.size() < 2; ++place) {
            const auto playing = std::count_if(facts.tracks.begin(), facts.tracks.end(), [&](const Track& track) { return sounds(track, place); });
            const auto who = firstOf([&](const Track& track) { return sounds(track, place); });
            if (playing > 1 && who.isNotEmpty() && isShort(facts.sections[place].name)) {
                wanted.add("No " + who + " in " + named(facts.sections[place]));
                break;
            }
        }
        // Bigger where it can still grow, from the end of the song, where choruses are.
        juce::String size;
        for (const auto* way : { "bigger", "calmer" })
            for (auto section = facts.sections.rbegin(); section != facts.sections.rend() && size.isEmpty(); ++section)
                if (const auto words = "Make " + named(*section) + " " + way; isShort(section->name) && canDo(words))
                    size = words;
        if (size.isNotEmpty())
            wanted.add(size);
        // Into a chorus or a drop if there is one, else into the last section.
        juce::String into;
        for (const bool anyOne : { false, true })
            for (auto section = facts.sections.rbegin(); section != facts.sections.rend() && into.isEmpty(); ++section)
                if (section->startBeat > 0.01 && section->leadIn.isEmpty() && isShort(section->name)
                    && (anyOne || section->name.containsIgnoreCase("chorus") || section->name.containsIgnoreCase("drop")))
                    into = named(*section);
        if (into.isNotEmpty())
            wanted.add("Build up to " + into);
        if (facts.sections.empty())
            wanted.add("The verse starts here");
        if (facts.nextChordBeat <= 0.0)
            wanted.add("Chords Am F C G");
        if (player.isNotEmpty())
            wanted.add("Make " + player + " play simpler");
        if (anyone.isNotEmpty()) {
            wanted.add(anyone + " a bit louder" + (facts.sections.size() > 1 ? " in " + named(facts.sections.back()) : juce::String()));
            wanted.add("Add reverb to " + anyone);
        }
        if (player.isNotEmpty())
            wanted.add("Another take of " + player);
        if (! facts.songFades)
            wanted.add("Fade out at the end");
        if (! facts.sections.empty()) {
            wanted.add("Loop " + named(facts.sections.front()));
            wanted.add("Copy " + named(facts.sections.back()) + " to the end");
        } else {
            wanted.add("Loop bars 1 to 4");
        }
        if (facts.keyRoot >= 0)
            wanted.add("Move the song up 2 semitones");
        wanted.add("Tempo " + plainNumber(std::round(facts.tempo) + 4.0));
        wanted.add("Master my song");
    }

    juce::StringArray works;
    for (const auto& words : wanted)
        if (canDo(words))
            works.addIfNotAlreadyThere(words);

    constexpr int alwaysThere = 2;
    juce::StringArray result;
    for (int i = 0; i < works.size() && result.size() < howMany; ++i) {
        const int others = works.size() - alwaysThere;
        result.add(works[i < alwaysThere || others <= 0 ? i : alwaysThere + (i - alwaysThere + turn * juce::jmax(1, howMany - alwaysThere)) % others]);
    }
    return result;
}

} // namespace kantus
