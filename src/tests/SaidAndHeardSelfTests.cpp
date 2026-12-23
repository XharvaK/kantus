#include "tests/SaidAndHeardSelfTests.h"

#include "dsp/ChannelEqProcessor.h"
#include "dsp/StudioReverbPlugin.h"
#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/ChordController.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/PlainRequest.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/RegionController.h"
#include "engine/SongKey.h"
#include "engine/UndoScope.h"
#include "engine/VolumeShape.h"
#include "engine/WavFiles.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace kantus::tests {

namespace {

namespace te = tracktion;

struct TempFolder {
    TempFolder()
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("KantusSaid_" + juce::Uuid().toString()))
    {
        dir.createDirectory();
    }
    ~TempFolder() { dir.deleteRecursively(); }
    juce::File dir;
};

constexpr double kRate = 48000.0;
constexpr int kBars = 8;
constexpr double kBarSeconds = 2.0; // four beats at 120 BPM

struct Mix {
    juce::AudioBuffer<float> audio { 2, 1 };
    double rate = kRate;
};

double decibels(double amplitude) { return 20.0 * std::log10(std::max(amplitude, 1.0e-7)); }

/** The level of one tone in a stretch of a mix. */
double toneIn(const Mix& mix, double hz, double fromSeconds, double seconds)
{
    const auto& audio = mix.audio;
    const int from = juce::roundToInt(fromSeconds * mix.rate), length = juce::roundToInt(seconds * mix.rate);
    double re = 0.0, im = 0.0;
    for (int i = 0; i < length && from + i < audio.getNumSamples(); ++i) {
        const double phase = juce::MathConstants<double>::twoPi * hz * i / mix.rate;
        re += audio.getSample(0, from + i) * std::cos(phase);
        im += audio.getSample(0, from + i) * std::sin(phase);
    }
    return decibels(2.0 * std::sqrt(re * re + im * im) / length);
}

struct Song {
    explicit Song(const juce::File& folder)
        : dir(folder), session(false), edit(session.getEdit()), project(session.getProjectController())
    {
        project.resetToEmptyProject(session.getPluginHostManager(), ProjectController::FirstTracks::none);
        edit.tempoSequence.getTempo(0)->setBpm(120.0);
        // The guitar has a low, a middle and a high tone, the bass one of its own.
        guitar = track("Guitar", { 80.0, 1000.0, 12000.0 });
        bass = track("Bass", { 50.0, 50.0, 50.0 });
        for (const auto& [name, bar, bars] : { std::tuple { "Intro", 0, 2 }, { "Verse", 2, 4 }, { "Chorus", 6, 2 } })
            MarkerController::add(edit, name, bar * 4.0, bars * 4.0);
        const char* chords[] { "Am", "F", "C/E", "G7" };
        for (int bar = 0; bar < 4; ++bar)
            ChordController::addChord(edit, chords[bar], bar * 4.0, 4.0);
        undo::clearHistory(edit);
    }

    te::AudioTrack* track(const juce::String& name, std::array<double, 3> tones)
    {
        juce::AudioBuffer<float> audio(2, juce::roundToInt(kBars * kBarSeconds * kRate));
        for (int i = 0; i < audio.getNumSamples(); ++i) {
            double sum = 0.0;
            for (const double hz : tones)
                sum += 0.05 * std::sin(juce::MathConstants<double>::twoPi * hz * i / kRate);
            for (int channel = 0; channel < 2; ++channel)
                audio.setSample(channel, i, static_cast<float>(sum));
        }
        const auto wav = dir.getChildFile(name + ".wav");
        writeFloatWav(wav, audio, kRate);
        auto* made = project.addAudioTrack(name);
        made->insertWaveClip(name, wav, { { te::TimePosition(), te::TimePosition::fromSeconds(kBars * kBarSeconds) }, {} }, false);
        return made;
    }

    /** Says it, and returns what went wrong. */
    juce::String say(const juce::String& words)
    {
        const auto request = PlainRequest::understand(words, SongFacts::of(session, {}));
        if (! request.has_value())
            return "not understood";
        if (request->nothingToDo)
            return request->says;
        last = request->says;
        return request->run(session, [](const juce::String&, const juce::String&) { return true; });
    }

    Mix mix(double endSeconds = kBars * kBarSeconds)
    {
        const auto wav = dir.getChildFile("Mix.wav");
        ProjectController::ExportOptions options;
        options.range = te::TimeRange(te::TimePosition(), te::TimePosition::fromSeconds(endSeconds));
        Mix result;
        if (project.exportWav(wav, options).success)
            readWav(wav, result.audio, result.rate);
        return result;
    }

    juce::StringArray chordNames() const
    {
        juce::StringArray names;
        for (const auto& chord : ChordController::getChords(edit))
            names.add(chord.name);
        return names;
    }

    juce::String sections() const
    {
        juce::StringArray all;
        for (const auto& section : ArrangementController::getSections(edit))
            all.add(section.name + " " + juce::String(section.startBeat, 0) + "-" + juce::String(section.endBeat, 0));
        return all.joinIntoString(", ");
    }

    juce::File dir;
    AudioSession session;
    te::Edit& edit;
    ProjectController& project;
    te::AudioTrack* guitar = nullptr;
    te::AudioTrack* bass = nullptr;
    juce::String last;
};

/** A tone in the middle of a bar, counted from 1. */
double inBar(const Mix& mix, double hz, int bar) { return toneIn(mix, hz, (bar - 0.75) * kBarSeconds, kBarSeconds * 0.5); }

bool near(double a, double b, double by) { return std::abs(a - b) <= by; }

} // namespace

void runSaidAndHeardSelfTests(const CheckFn& check)
{
    const auto report = [&check](const juce::String& name, bool ok) { check("said and heard: " + name, ok); };
    TempFolder folder;
    Song song(folder.dir);
    const auto before = song.mix();
    juce::StringArray levels;
    for (int bar = 1; bar <= kBars; ++bar)
        levels.add(juce::String(inBar(before, 1000.0, bar), 1) + "/" + juce::String(inBar(before, 50.0, bar), 1));
    report("the song plays (" + levels.joinIntoString(" ") + ")", inBar(before, 1000.0, 1) > -45.0 && inBar(before, 50.0, 8) > -45.0);
    const auto db = [](double value) { return juce::String(value, 1) + " dB"; };
    const auto undo = [&song] { song.project.undo(); };
    const auto steps = [&song] { return song.edit.getUndoManager().getUndoDescriptions().size(); };

    // Louder in one section, and only there.
    {
        const int was = steps();
        const auto problem = song.say("make the guitar 4 db louder in the chorus");
        const auto after = song.mix();
        const double chorus = inBar(after, 1000.0, 7) - inBar(before, 1000.0, 7), verse = inBar(after, 1000.0, 6) - inBar(before, 1000.0, 6);
        report("\"" + song.last + "\": " + db(chorus) + " there, " + db(verse) + " before it" + problem, near(chorus, 4.0, 0.2) && near(verse, 0.0, 0.1) && steps() == was + 1);
        report("the bass stays as it was", near(inBar(after, 50.0, 7), inBar(before, 50.0, 7), 0.1));
        // The fader moves the drawn volume as a whole now.
        song.say("make the guitar 2 db quieter");
        const auto lower = song.mix();
        report("the whole track goes down with its curve: " + db(inBar(lower, 1000.0, 7) - inBar(after, 1000.0, 7)) + " and " + db(inBar(lower, 1000.0, 3) - inBar(after, 1000.0, 3)),
               near(inBar(lower, 1000.0, 7) - inBar(after, 1000.0, 7), -2.0, 0.2) && near(inBar(lower, 1000.0, 3) - inBar(after, 1000.0, 3), -2.0, 0.2));
        undo();
        undo();
        report("undo leaves no curve behind", ! VolumeShape::isDrawn(song.edit, song.guitar) && near(inBar(song.mix(), 1000.0, 7), inBar(before, 1000.0, 7), 0.1));
    }

    // A fade at the end.
    {
        const auto problem = song.say("fade out over the last 4 bars");
        const auto after = song.mix();
        const auto change = [&](int bar) { return inBar(after, 1000.0, bar) - inBar(before, 1000.0, bar); };
        const double end = toneIn(after, 1000.0, kBars * kBarSeconds - 0.05, 0.05) - inBar(before, 1000.0, 8);
        report("\"" + song.last + "\": " + db(change(4)) + ", " + db(change(5)) + ", " + db(change(6)) + ", " + db(change(7)) + ", " + db(change(8)) + ", at the end " + db(end) + problem,
               near(change(4), 0.0, 0.1) && change(5) < -0.5 && change(5) > -4.0 && change(6) < change(5) - 1.0 && change(7) < change(6) - 1.0 && change(8) < change(7) - 3.0 && end < -30.0);
        const auto off = song.say("remove the fade");
        report("\"" + song.last + "\"" + off, near(inBar(song.mix(), 1000.0, 8), inBar(before, 1000.0, 8), 0.1) && ! VolumeShape::isDrawn(song.edit, nullptr));
        undo();
        report("undo brings the fade back", near(inBar(song.mix(), 1000.0, 8) - inBar(before, 1000.0, 8), change(8), 0.2));
        undo();
        song.say("fade in the bass");
        const auto rising = song.mix();
        report("\"" + song.last + "\": " + db(inBar(rising, 50.0, 1) - inBar(before, 50.0, 1)) + " in bar 1",
               inBar(rising, 50.0, 1) < inBar(before, 50.0, 1) - 8.0 && near(inBar(rising, 50.0, 5), inBar(before, 50.0, 5), 0.1) && near(inBar(rising, 1000.0, 1), inBar(before, 1000.0, 1), 0.1));
        song.say("no fade in on the bass");
        report("\"" + song.last + "\"", near(inBar(song.mix(), 50.0, 1), inBar(before, 50.0, 1), 0.1));
        undo();
        undo();
    }

    // Tone.
    {
        const auto changes = [&](const juce::String& words) {
            const auto problem = song.say(words);
            const auto after = song.mix();
            const std::array<double, 3> result { inBar(after, 80.0, 3) - inBar(before, 80.0, 3), inBar(after, 1000.0, 3) - inBar(before, 1000.0, 3), inBar(after, 12000.0, 3) - inBar(before, 12000.0, 3) };
            return std::pair { result, "\"" + song.last + "\": low " + db(result[0]) + ", middle " + db(result[1]) + ", high " + db(result[2]) + problem };
        };
        const auto [bright, brightText] = changes("make the guitar brighter");
        report(brightText, bright[2] > 1.5 && near(bright[0], 0.0, 0.5) && near(bright[1], 0.0, 0.7));
        const auto [brighter, brighterText] = changes("make the guitar brighter");
        report("asked again, more of it: " + db(brighter[2]), brighter[2] > bright[2] + 1.5);
        undo();
        undo();
        const auto [thin, thinText] = changes("cut the lows on the guitar");
        report(thinText, thin[0] < -2.0 && near(thin[1], 0.0, 0.4) && near(thin[2], 0.0, 0.4));
        ChannelEqPlugin* eq = nullptr;
        for (auto* plugin : song.guitar->pluginList)
            if (auto* one = dynamic_cast<ChannelEqPlugin*>(plugin))
                eq = one;
        if (eq != nullptr) {
            auto byHand = eq->getBand(0);
            byHand.freqHz = 420.0f;
            eq->setBand(0, byHand);
            song.say("cut the lows on the guitar");
        }
        report("asked again, a cut set higher by hand stays", eq != nullptr && near(eq->getBand(0).freqHz, 420.0, 0.5));
        undo(); // by hand
        undo();
        const auto [warm, warmText] = changes("make the guitar warmer");
        report(warmText, warm[2] < -0.8);
        undo();
        const auto [full, fullText] = changes("make the guitar fuller");
        report(fullText, full[0] > 1.0 && near(full[2], 0.0, 0.4));
        undo();
        report("undo takes the EQ away again", near(inBar(song.mix(), 12000.0, 3), inBar(before, 12000.0, 3), 0.1));
    }

    // Effects: more, less, gone.
    {
        const auto wet = [&]() -> double {
            for (auto* plugin : song.guitar->pluginList)
                if (plugin != nullptr && plugin->getPluginType() == StudioReverbPlugin::xmlTypeName)
                    if (const auto knob = plugin->getAutomatableParameterByID("wetPct"))
                        return knob->getCurrentValue();
            return -1.0;
        };
        song.say("add reverb to the guitar");
        const double first = wet();
        const auto more = song.say("more reverb on the guitar");
        const double second = wet();
        const auto less = song.say("less reverb on the guitar");
        const double third = wet();
        report("reverb " + juce::String(first) + ", more " + juce::String(second) + ", less " + juce::String(third) + more + less, first > 0.0 && second > first + 3.0 && third < second - 3.0);
        song.say("take the reverb off the guitar");
        report("and gone", wet() < 0.0);
        report("nothing left to take off", song.say("no reverb on the guitar") == "Guitar has no reverb.");
        const auto problem = song.say("make room for the guitar in the bass");
        bool ducks = false;
        for (auto* plugin : song.bass->pluginList)
            ducks = ducks || (plugin != nullptr && PluginHostManager::getPluginSidechainSourceId(*plugin) == song.guitar->itemID.toString());
        const auto after = song.mix();
        report("\"" + song.last + "\": " + db(inBar(after, 50.0, 3) - inBar(before, 50.0, 3)) + problem, ducks && inBar(after, 50.0, 3) < inBar(before, 50.0, 3) - 1.0);
        undo();
    }

    // Keys.
    {
        const auto heard = SongKey::heardIn(song.edit);
        report("the key of Am F C/E G7 is " + (heard.has_value() ? heard->getName() : juce::String("unknown")), heard.has_value() && heard->getName() == "A minor");
        struct Known { const char* chords; const char* key; };
        for (const auto& [chords, key] : { Known { "C G Am F", "C major" }, { "Am F C G", "A minor" }, { "Dm7 G7 Cmaj7 Am7", "C major" }, { "E7 E7 A7 E7 B7 A7 E7", "E major" }, { "Em C G D", "E minor" },
                                           { "G D Em C", "G major" }, { "Am Dm E Am", "A minor" }, { "Dm Gm A7 Dm", "D minor" }, { "C Bb F C", "C major" }, { "F#m D A E", "F# minor" }, { "Bb Eb F Bb", "Bb major" },
                                           { "Cm Ab Eb Bb", "C minor" }, { "D A Bm G", "D major" }, { "Am7 D7 Am7 D7", "A minor" }, { "Fm Db Ab Eb", "F minor" }, { "Em Am B7 Em", "E minor" } }) {
            std::vector<std::pair<juce::String, double>> line;
            for (const auto& chord : juce::StringArray::fromTokens(chords, " ", {}))
                line.emplace_back(chord, 4.0);
            const auto one = SongKey::heardFrom(line);
            report(juce::String(chords) + " is in " + key + (one.has_value() && one->getName() == key ? juce::String() : " (got " + (one.has_value() ? one->getName() : juce::String("nothing")) + ")"),
                   one.has_value() && one->getName() == key);
        }
        const auto problem = song.say("transpose the song up 3 semitones");
        report("\"" + song.last + "\": " + song.chordNames().joinIntoString(" ") + problem, song.chordNames() == juce::StringArray { "Cm", "Ab", "Eb/G", "Bb7" });
        report("the recordings move too", RegionController::read(*song.guitar->getClips()[0]).transposeSemitones == 3 && RegionController::read(*song.bass->getClips()[0]).transposeSemitones == 3);
        song.say("transpose the song down 3 semitones");
        report("and back: " + song.chordNames().joinIntoString(" "), song.chordNames() == juce::StringArray { "Am", "F", "C/E", "G7" } && RegionController::read(*song.guitar->getClips()[0]).transposeSemitones == 0);
        song.say("move the guitar up an octave");
        report("one track alone leaves the chords", RegionController::read(*song.guitar->getClips()[0]).transposeSemitones == 12 && RegionController::read(*song.bass->getClips()[0]).transposeSemitones == 0
                   && song.chordNames()[0] == "Am");
        undo();
    }

    // Bars.
    {
        const auto was = song.sections();
        const auto end = [&] { return song.edit.tempoSequence.toBeats(song.guitar->getClips().getLast()->getPosition().getEnd()).inBeats(); };
        auto problem = song.say("add 2 bars to the verse");
        report("\"" + song.last + "\": " + song.sections() + problem, song.sections() == "Intro 0-8, Verse 8-32, Chorus 32-40" && near(end(), 40.0, 0.01));
        const auto after = song.mix(20.0);
        report("the new bars are empty and the chorus plays after them", inBar(after, 1000.0, 7) < -80.0 && inBar(after, 1000.0, 8) < -80.0 && near(inBar(after, 1000.0, 9), inBar(before, 1000.0, 7), 0.2));
        undo();
        report("undo: " + song.sections(), song.sections() == was && near(end(), 32.0, 0.01));
        problem = song.say("delete bars 3 to 4");
        report("\"" + song.last + "\": " + song.sections() + problem, song.sections() == "Intro 0-8, Verse 8-16, Chorus 16-24" && near(end(), 24.0, 0.01) && song.chordNames() == juce::StringArray { "Am", "F" });
        undo();
        problem = song.say("delete the verse");
        report("\"" + song.last + "\": " + song.sections() + problem, song.sections() == "Intro 0-8, Chorus 8-16" && near(end(), 16.0, 0.01));
        undo();
        problem = song.say("end the song after the verse");
        report("\"" + song.last + "\": " + song.sections() + problem, song.sections() == "Intro 0-8, Verse 8-24" && near(end(), 24.0, 0.01));
        undo();
        problem = song.say("insert 1 bar at bar 1");
        report("\"" + song.last + "\": " + song.sections() + problem, near(end(), 36.0, 0.01) && song.chordNames().size() == 4 && near(ChordController::getChords(song.edit)[0].startBeat, 4.0, 0.01));
        undo();
        report("everything is back: " + song.sections(), song.sections() == was && song.chordNames().size() == 4 && near(end(), 32.0, 0.01));
    }

    // Copies.
    {
        song.say("make the guitar 4 db louder in the chorus");
        const auto problem = song.say("duplicate the guitar");
        const auto tracks = te::getAudioTracks(song.edit);
        auto* copy = tracks.size() == 3 ? tracks[1] : nullptr;
        report("\"" + song.last + "\": " + (copy != nullptr ? copy->getName() : juce::String("nothing")) + problem,
               copy != nullptr && copy->getName() == "Guitar Copy" && copy->getClips().size() == 1 && VolumeShape::isDrawn(song.edit, copy));
        const auto muted = song.say("mute the guitar");
        const auto after = song.mix();
        report("the copy sounds the same, with its volume curve: " + db(inBar(after, 1000.0, 7) - inBar(before, 1000.0, 7)) + muted + " in the chorus",
               near(inBar(after, 1000.0, 7) - inBar(before, 1000.0, 7), 4.0, 0.2) && near(inBar(after, 1000.0, 3), inBar(before, 1000.0, 3), 0.1));
        song.say("unmute the guitar");
        const auto gone = song.say("delete the guitar copy");
        report("and it goes again" + gone, te::getAudioTracks(song.edit).size() == 2);
    }

    // Where a track goes, and what else a copy keeps.
    {
        auto* bus = song.project.addAuxBusTrack("Room", song.project.allocateNextAuxBusNumber());
        const auto goesTo = [&](te::AudioTrack* track) {
            auto* there = track != nullptr ? track->getOutput().getDestinationTrack() : nullptr;
            return there != nullptr ? there->getName() : juce::String("Stereo Out");
        };
        undo::beginTransaction(song.edit, "Change Output");
        song.guitar->getOutput().setOutputToTrack(bus);
        report("the guitar goes to a bus", bus != nullptr && goesTo(song.guitar) == "Room");
        song.project.setTrackInput(*song.guitar, { 1, false });
        song.project.setTrackColour(*song.guitar, 0xff336699);
        AutomationController(song.edit).setTrackMode(*song.guitar, AutomationController::Mode::off);

        const int was = te::getAudioTracks(song.edit).size();
        song.say("duplicate the guitar");
        auto* copy = te::getAudioTracks(song.edit)[te::getAudioTracks(song.edit).indexOf(song.guitar) + 1];
        const auto input = song.project.getTrackInput(*copy);
        report("so does its copy (" + goesTo(copy) + "), with its input, its colour and its automation switched off",
               te::getAudioTracks(song.edit).size() == was + 1 && goesTo(copy) == "Room" && input.channel == 1 && ! input.stereo
                   && song.project.getTrackColour(*copy, 0) == 0xff336699
                   && AutomationController(song.edit).getTrackMode(*copy) == AutomationController::Mode::off);

        // The engine keeps the number of the track it goes to, and a save writes the new one.
        song.edit.flushState();
        report("after a save it still goes there", goesTo(song.guitar) == "Room" && goesTo(copy) == "Room");
        undo();
        report("and after undoing the copy (" + goesTo(song.guitar) + ")", te::getAudioTracks(song.edit).size() == was && goesTo(song.guitar) == "Room");
        song.project.redo();
        report("and after doing it again (" + goesTo(song.guitar) + ")", te::getAudioTracks(song.edit).size() == was + 1 && goesTo(song.guitar) == "Room");
        // The bus itself goes and comes back.
        const auto heard = inBar(song.mix(), 1000.0, 3);
        song.say("delete the room");
        report("without the bus it is still heard (" + goesTo(song.guitar) + ")",
               te::getAudioTracks(song.edit).size() == was && near(inBar(song.mix(), 1000.0, 3), heard, 0.2));
        undo();
        report("undo sends it there again", te::getAudioTracks(song.edit).size() == was + 1 && goesTo(song.guitar) == "Room");
        while (te::getAudioTracks(song.edit).size() > was - 1)
            undo();
        report("everything is back", te::getAudioTracks(song.edit).size() == 2 && goesTo(song.guitar) == "Stereo Out");

        // A longer chord doesn't lie on top of the next one: the players would follow either.
        const auto row = [&] {
            auto chords = ChordController::getChords(song.edit);
            std::sort(chords.begin(), chords.end(), [](const auto& a, const auto& b) { return a.startBeat < b.startBeat; });
            juce::StringArray all;
            for (const auto& chord : chords)
                all.add(chord.name + " " + juce::String(chord.startBeat, 0) + "-" + juce::String(chord.startBeat + chord.lengthBeats, 0));
            return all.joinIntoString(", ");
        };
        const auto before = row();
        for (const auto& chord : ChordController::getChords(song.edit))
            if (chord.startBeat < 0.001)
                ChordController::setChord(song.edit, chord.clipId, "Am", 10.0);
        report("a longer chord takes the room of the next ones: " + row(), row() == "Am 0-10, C/E 10-12, G7 12-16");
        song.project.undo();
        report("undo gives it back: " + row(), row() == before);
    }

    // Players.
    {
        auto problem = song.say("add claps in the chorus");
        auto& players = *song.session.getKomitesController();
        const auto all = players.getPlayerTracks();
        auto* claps = all.isEmpty() ? nullptr : all.getFirst();
        const auto restsIn = [&](te::AudioTrack& track) {
            juce::StringArray names;
            if (const auto state = players.getState(track))
                for (const auto& section : ArrangementController::getSections(song.edit))
                    for (const auto& one : state->sections)
                        if (one.markerId == section.markerId && one.tacet)
                            names.add(section.name);
            return names.joinIntoString(", ");
        };
        report("\"" + song.last + "\" rests in " + (claps != nullptr ? restsIn(*claps) : juce::String("nothing")) + problem,
               claps != nullptr && restsIn(*claps) == "Intro, Verse" && players.getState(*claps)->styleText == "crisp hand claps" && claps->getName() == "Claps");
        if (claps == nullptr)
            return;
        const auto style = [&] { return players.getState(*claps)->styleText; };
        const auto name = claps->getName();
        problem = song.say("make the " + name + " busier");
        const auto busy = style();
        song.say("make the " + name + " simpler");
        report("busier is \"" + busy + "\", simpler \"" + style() + "\"" + problem, busy.contains("busy") && ! style().contains("busy") && style().contains("simple") && style().contains("hand claps"));

        // A take, so there is something to copy.
        ProjectController::TakeInfo take;
        take.name = "Magenta Take 1";
        take.audioFile = song.dir.getChildFile("Guitar.wav");
        take.startBeat = 24.0;
        take.lengthBeats = 8.0;
        song.project.addTakeInPlace(*claps, take, ProjectController::TakeFolderKind::audio);
        song.say("duplicate the " + name);
        const auto now = players.getPlayerTracks();
        auto* copy = now.size() == 2 ? now[1] : nullptr;
        report("the copy of a player is a player with its takes and its rests",
               copy != nullptr && song.project.getTakeFolders(*copy).size() == 1 && restsIn(*copy) == "Intro, Verse" && players.getState(*copy)->styleText == style());
        report("the song still says where its players are (" + juce::String(SongFacts::of(song.session, {}).tracks.size()) + " tracks)", SongFacts::of(song.session, {}).tracks.size() == 4);
    }
}

} // namespace kantus::tests
