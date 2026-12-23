#include "tests/NextStepsSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/HeardTempo.h"
#include "engine/PatternRegion.h"
#include "ui/AskLineComponent.h"
#include "ui/AurisSettings.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"
#include "ui/NextSteps.h"
#include "ui/RecordingDialog.h"
#include "ui/RightPaneHost.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/PianoRollComponent.h"

#include <cmath>
#include <memory>

namespace te = tracktion;

namespace kantus::tests {

namespace {

using Do = NextStep::Do;

juce::String bars(double startBeat, double endBeat)
{
    return "Bars " + juce::String(static_cast<int>(startBeat / 4.0) + 1) + " to " + juce::String(static_cast<int>(endBeat / 4.0));
}

/** A song made by hand: an own track, and players on request. */
struct Song {
    Song() { addTrack("1", "Guitar", false); }

    void addTrack(const juce::String& id, const juce::String& name, bool player)
    {
        SongPicture::Track track;
        track.name = name;
        track.player = player;
        picture.tracks[id] = track;
    }

    void addRegion(const juce::String& id, const juce::String& trackId, double start, double end, int takes = 0,
                   bool notes = false, bool recording = true)
    {
        SongPicture::Region region;
        region.trackId = trackId;
        region.startBeat = start;
        region.endBeat = end;
        region.takes = takes;
        region.notes = notes;
        region.recording = recording;
        picture.regions[id] = region;
    }

    void addSection(const juce::String& name, double start, double end) { picture.sections.push_back({ start, end, name }); }

    SongPicture picture;
};

bool writeTone(const juce::File& file, double seconds)
{
    juce::AudioBuffer<float> tone(1, static_cast<int>(48000.0 * seconds));
    for (int i = 0; i < tone.getNumSamples(); ++i)
        tone.setSample(0, i, 0.2f * std::sin(static_cast<float>(i) * 0.05f));

    std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
    if (stream == nullptr)
        return false;

    juce::WavAudioFormat format;
    auto writer = format.createWriterFor(stream, juce::AudioFormatWriterOptions {}.withSampleRate(48000.0)
                                                     .withNumChannels(1)
                                                     .withBitsPerSample(16));
    return writer != nullptr && writer->writeFromAudioSampleBuffer(tone, 0, tone.getNumSamples());
}

juce::StringArray labelsOf(const std::vector<NextStep>& steps)
{
    juce::StringArray labels;
    for (const auto& step : steps)
        labels.add(step.label);
    return labels;
}

} // namespace

int runNextStepsSelfTests(AudioSession& session, const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;
    const auto report = [&](const juce::String& what, bool ok, const juce::StringArray& got = {}) {
        failures += ok ? 0 : 1;
        check("Next steps: " + what + (ok || got.isEmpty() ? juce::String() : " (" + got.joinIntoString(" | ") + ")"), ok);
    };
    const auto after = [](const Song& before, const Song& now, bool aurisHere = true) {
        return nextStepsAfter(before.picture, now.picture, aurisHere, bars);
    };

    {
        const Song before;
        auto now = before;
        now.addRegion("10", "1", 16.0, 48.0);
        const auto steps = after(before, now);
        report("a first recording offers a band, another sound and notes",
               labelsOf(steps) == juce::StringArray("Add bass and drums", "Play it on another instrument", "Turn it into notes"), labelsOf(steps));
        report("the band needs no Auris, and the others open that recording",
               steps.size() == 3 && steps[0].what == Do::band
                   && steps[1].what == Do::otherSound && steps[1].regionId == "10"
                   && steps[2].what == Do::toNotes && steps[2].regionId == "10");
        auto oneTake = before;
        oneTake.addRegion("1/a", "1", 16.0, 48.0, 1);
        report("a single take has no region to open, so nothing offers to",
               labelsOf(after(before, oneTake, false)) == juce::StringArray("Add bass and drums"));
        const auto alone = after(before, now, false);
        report("without Auris only what works without Auris is offered",
               labelsOf(alone) == labelsOf(steps), labelsOf(alone));
    }

    {
        // A MIDI file with a whole band in it.
        const Song before;
        auto now = before;
        now.addTrack("2", "Bass", false);
        now.addTrack("3", "Drums", false);
        now.addTrack("4", "Piano", false);
        for (const auto* id : { "2", "3", "4" })
            now.addRegion("1" + juce::String(id), id, 0.0, 64.0, 0, true, false);
        now.picture.regions["13"].chords = true; // a kick, a hat and a crash
        now.picture.regions["14"].chords = true;
        const auto steps = after(before, now);
        report("a band from a file needs no other band, and its chords come from the piano",
               labelsOf(steps) == juce::StringArray("Write down the chords", "Play them with Magenta") && steps[0].what == Do::chords && steps[0].regionId == "14",
               labelsOf(steps));

        report("and Magenta can play all three", steps.size() == 2 && steps[1].what == Do::playParts && steps[1].trackIds == juce::StringArray("2", "3", "4"));

        now.picture.chords.push_back({ 0.0, 4.0, "Am" });
        report("a song that has chords keeps them", ! labelsOf(after(before, now)).contains("Write down the chords"), labelsOf(after(before, now)));

        now = before;
        now.addTrack("2", "Bass", false);
        now.addRegion("12", "2", 0.0, 32.0);
        report("a bass you recorded yourself needs drums, not another bass",
               labelsOf(after(before, now))[0] == "Add drums", labelsOf(after(before, now)));
    }

    {
        Song before;
        before.addRegion("10", "1", 16.0, 48.0);
        Song now;
        now.addRegion("1/7", "1", 16.0, 48.0, 2);
        const auto steps = after(before, now);
        report("a second take offers to compare the takes",
               ! steps.empty() && steps[0].label == "Compare the 2 takes" && steps[0].what == Do::compareTakes
                   && steps[0].regionId == "1/7",
               labelsOf(steps));

        auto more = now;
        more.picture.regions["1/7"].takes = 3;
        report("and so does the third", labelsOf(after(now, more)).contains("Compare the 3 takes"), labelsOf(after(now, more)));
    }

    {
        Song before;
        before.addTrack("2", "Bass", true);
        before.addTrack("3", "Drums", true);
        before.addRegion("30", "3", 0.0, 32.0, 0, false, false);
        auto now = before;
        now.addRegion("10", "1", 0.0, 32.0, 0, true);
        const auto steps = after(before, now);
        report("players that are silent there can play along",
               labelsOf(steps) == juce::StringArray("Let Bass play along", "Tighten the timing", "Play it with Magenta"), labelsOf(steps));
        report("and only they", ! steps.empty() && steps[0].what == Do::write && steps[0].trackIds == juce::StringArray("2")
                                    && steps[0].startBeat == 0.0 && steps[0].endBeat == 32.0);
    }

    {
        Song before;
        before.addTrack("2", "Bass", true);
        before.addSection("Verse", 0.0, 32.0);
        before.addSection("Chorus", 32.0, 64.0);
        auto now = before;
        now.addRegion("20", "2", 0.0, 32.0, 0, false, false);
        const auto steps = after(before, now);
        report("a first part by Magenta offers another take, the other half of the rhythm section and the next section",
               labelsOf(steps) == juce::StringArray("Write another take", "Add drums", "Write Chorus too"), labelsOf(steps));
        report("the other take goes to the same place",
               steps.size() == 3 && steps[0].startBeat == 0.0 && steps[0].endBeat == 32.0 && steps[2].startBeat == 32.0);

        auto over = before, played = now;
        over.addRegion("10", "1", 0.0, 32.0);
        played.addRegion("10", "1", 0.0, 32.0);
        report("a part under something else offers a calmer one last",
               labelsOf(after(over, played)) == juce::StringArray("Write another take", "Write Chorus too", "Try it calmer"),
               labelsOf(after(over, played)));

        now.addTrack("3", "Drums", true);
        before.addTrack("3", "Drums", true);
        now.addRegion("30", "3", 0.0, 32.0, 0, false, false);
        const auto band = after(before, now);
        report("a band that wrote offers new takes and the next section, for all of its players",
               labelsOf(band) == juce::StringArray("Write new takes", "Write Chorus too")
                   && band[0].trackIds.size() == 2 && band[0].startBeat == 0.0 && band[0].endBeat == 32.0
                   && band[1].trackIds.size() == 2 && band[1].startBeat == 32.0 && band[1].endBeat == 64.0,
               labelsOf(band));
    }

    {
        Song before;
        before.addRegion("10", "1", 0.0, 32.0);
        auto now = before;
        now.addTrack("2", "Bass", true);
        now.addTrack("3", "Drums", true);
        const auto steps = after(before, now);
        report("a new band offers to write its parts",
               steps.size() == 1 && steps[0].label == "Write all their parts" && steps[0].trackIds.size() == 2
                   && steps[0].endBeat == 32.0,
               labelsOf(steps));

        auto longer = now;
        longer.addRegion("20", "2", 0.0, 32.0000001, 0, false, false);
        longer.addSection("Bridge", 32.0, 64.0);
        auto base = longer;
        base.picture.sections.clear();
        const auto section = after(base, longer);
        report("a new section offers its parts",
               section.size() == 1 && section[0].label == "Write the parts for Bridge" && section[0].trackIds.size() == 2,
               labelsOf(section));
    }

    {
        Song before;
        before.addTrack("2", "Acoustic Kit", true);
        before.picture.tracks["2"].role = "drums";
        auto now = before;
        now.addRegion("20", "2", 0.0, 32.0, 1, false, false);
        report("drums alone ask for a bass", labelsOf(after(before, now, false)) == juce::StringArray("Write another take", "Add a bass"),
               labelsOf(after(before, now, false)));

        auto sung = now;
        sung.picture.tracks["1"].armed = true;
        sung.addRegion("1/a", "1", 0.0, 32.0, 1);
        const auto steps = after(now, sung, false);
        report("a take over a beat offers one more, and the bass that is missing",
               labelsOf(steps) == juce::StringArray("Record another take", "Add a bass") && steps[0].what == Do::recordAgain
                   && steps[0].startBeat == 0.0 && steps[1].what == Do::plain,
               labelsOf(steps));
    }

    {
        Song before;
        before.addRegion("10", "1", 0.0, 32.0);
        auto now = before;
        now.picture.chords = { { 0.0, 4.0, "Am" }, { 4.0, 8.0, "F" }, { 8.0, 12.0, "C" }, { 12.0, 16.0, "G" } };
        const auto steps = after(before, now);
        report("four chords in a longer song can go on",
               labelsOf(steps) == juce::StringArray("Repeat the chords in bars 5 to 8") && steps[0].words == "repeat the chords", labelsOf(steps));
        auto withSection = now;
        withSection.addSection("Verse", 0.0, 24.0);
        auto base = before;
        base.addSection("Verse", 0.0, 24.0);
        report("but not past their section", labelsOf(after(base, withSection)) == juce::StringArray("Repeat the chords in bars 5 to 6"),
               labelsOf(after(base, withSection)));
        auto whole = now;
        whole.picture.chords.push_back({ 16.0, 32.0, "Am" });
        report("and nothing when they fill it", after(before, whole).empty(), labelsOf(after(before, whole)));
    }

    {
        Song before;
        before.addRegion("10", "1", 0.0, 32.0);
        auto cut = before;
        cut.picture.regions["10"].endBeat = 16.0;
        cut.addRegion("11", "1", 16.0, 32.0);
        auto moved = before;
        moved.picture.regions["10"].startBeat = 64.0;
        moved.picture.regions["10"].endBeat = 96.0;
        auto louder = before;
        louder.picture.tracks["1"].volumeDb = -6.0f;
        report("cutting, moving, mixing and undoing offer nothing",
               after(before, cut).empty() && after(before, moved).empty() && after(before, louder).empty()
                   && after(before, Song {}).empty());
    }

    {
        Song song;
        juce::String signature = "a";
        bool busy = false, talking = false, here = true;
        int changes = 0;
        NextSteps::Studio studio;
        studio.signature = [&signature] { return signature; };
        studio.picture = [&song] { return song.picture; };
        studio.isBusy = [&busy] { return busy; };
        studio.isAurisTalking = [&talking] { return talking; };
        studio.isAurisHere = [&here] { return here; };
        studio.barsFor = bars;
        juce::String update;
        studio.partsToUpdate = [&update] { return update; };
        studio.changed = [&changes] { ++changes; };
        NextSteps next(std::move(studio));

        song.addRegion("10", "1", 0.0, 32.0);
        next.tick();
        report("opening a song offers nothing", next.getShown().empty() && changes == 0);

        busy = true;
        song.addRegion("11", "1", 32.0, 64.0);
        signature = "b";
        next.tick();
        report("nothing while the song plays or records", next.getShown().empty());

        busy = false;
        next.tick();
        report("after Stop the steps are there", next.getShown().size() == 3 && changes == 1);
        next.tick();
        report("looking again changes nothing", next.getShown().size() == 3 && changes == 1);

        busy = true;
        next.tick();
        const bool gone = next.getShown().empty();
        busy = false;
        next.tick();
        report("Play hides them and Stop brings them back", gone && next.getShown().size() == 3 && changes == 3);

        song.addRegion("16", "1", 200.0, 232.0, 0, true);
        signature = "b2";
        next.tick();
        const bool both = labelsOf(next.getShown()) == juce::StringArray("Add bass and drums", "Tighten the timing", "Play it with Magenta");
        here = false;
        next.tick();
        report("when Auris leaves, only what works without Auris stays",
               both && labelsOf(next.getShown()) == juce::StringArray("Add bass and drums", "Play it with Magenta"), labelsOf(next.getShown()));

        here = true;
        talking = true;
        song.addRegion("12", "1", 64.0, 96.0);
        signature = "c";
        next.tick();
        talking = false;
        next.tick();
        report("what Auris did offers nothing, since it has a card of its own", next.getShown().empty());

        song.addRegion("13", "1", 96.0, 128.0);
        signature = "d";
        next.tick();
        next.choose(next.getShown().front());
        next.tick();
        report("a chosen step takes the others away", next.getShown().empty());

        next.setEnabled(false);
        song.addRegion("14", "1", 128.0, 160.0);
        signature = "e";
        next.tick();
        report("switched off, there are none", next.getShown().empty());
        next.setEnabled(true);
        next.tick();
        report("and switching on starts from the song as it is", next.getShown().empty());

        // What no longer fits stays offered, before anything else and whatever else happens.
        update = "Update Bass";
        next.tick();
        next.tick();
        const bool offered = labelsOf(next.getShown()) == juce::StringArray("Update Bass")
                             && next.getShown()[0].what == NextStep::Do::update;
        song.addRegion("15", "1", 160.0, 192.0);
        signature = "f";
        next.tick();
        const bool first = next.getShown().size() == 3 && next.getShown()[0].label == "Update Bass";
        next.choose(next.getShown()[1]);
        next.tick();
        report("a part that no longer fits is offered first, until it fits",
               offered && first && labelsOf(next.getShown()) == juce::StringArray("Update Bass"), labelsOf(next.getShown()));
        update.clear();
        next.tick();
        report("and not after that", next.getShown().empty());
    }

    {
        // The only recording in a song may bring its own tempo.
        Song song;
        juce::String signature = "a", tempo;
        NextSteps::Studio studio;
        studio.signature = [&signature] { return signature; };
        studio.picture = [&song] { return song.picture; };
        studio.isBusy = [] { return false; };
        studio.isAurisTalking = [] { return false; };
        studio.isAurisHere = [] { return false; };
        studio.barsFor = bars;
        studio.tempoLabel = [&tempo](const juce::String& id) { return id == "10" ? tempo : juce::String(); };
        NextSteps next(std::move(studio));
        next.tick();
        song.addRegion("10", "1", 0.0, 40.0);
        signature = "b";
        next.tick();
        const bool before = next.getShown().size() == 3 && next.getShown()[0].what == Do::band;
        tempo = "Set the song to its tempo, 96";
        next.tick();
        report("a lone recording's tempo is offered first, once it is known",
               before && labelsOf(next.getShown()) == juce::StringArray(tempo, "Add bass and drums", "Play it on another instrument")
                   && next.getShown()[0].what == Do::tempo && next.getShown()[0].regionId == "10", labelsOf(next.getShown()));

        next.choose(next.getShown().front());
        tempo.clear();
        song.picture.regions["10"].endBeat = 32.0;
        signature = "c";
        next.tick();
        report("after the tempo the rest is offered again", next.getShown().size() == 3 && next.getShown()[0].what == Do::band,
               labelsOf(next.getShown()));

        tempo = "Set the song to its tempo, 96";
        song.addRegion("11", "1", 32.0, 64.0);
        signature = "d";
        next.tick();
        report("with something else in the song it isn't", next.getShown().empty() || next.getShown()[0].what != Do::tempo,
               labelsOf(next.getShown()));
    }

    {
        // Five seconds of nothing, a pickup beat, and then clicks at 96 with a strong first beat.
        juce::AudioBuffer<float> audio(2, 48000 * 45);
        audio.clear();
        const double beat = 60.0 / 96.0;
        for (int i = -1; 5.0 + beat * (i + 2) < 45.0; ++i)
            for (int s = 0; s < 4800; ++s) {
                const float level = (i % 4 == 0 ? 0.8f : 0.35f) * std::exp(-static_cast<float>(s) / 900.0f);
                const float wave = level * std::sin(static_cast<float>(s) * (i % 4 == 0 ? 0.02f : 0.12f));
                for (int ch = 0; ch < 2; ++ch)
                    audio.setSample(ch, static_cast<int>(48000.0 * (5.0 + beat * (i + 1))) + s, wave);
            }

        AudioSession own(false);
        auto& project = own.getProjectController();
        project.resetToEmptyProject(own.getPluginHostManager());
        auto& edit = own.getEdit();
        auto* guitar = project.addAudioTrack("Guitar");
        const juce::TemporaryFile file(".wav");
        juce::WavAudioFormat wav;
        if (auto stream = file.getFile().createOutputStream())
            if (std::unique_ptr<juce::AudioFormatWriter> writer { wav.createWriterFor(stream.release(), 48000.0, 2, 24, {}, 0) })
                writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());
        auto* clip = guitar != nullptr ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*guitar, file.getFile(), 0.0)) : nullptr;
        const auto tempo = findHeardTempo(audio, 48000.0, 4, false);
        report("the tempo of a recording is heard", tempo.has_value() && std::abs(tempo->bpm - 96.0) < 0.5 && tempo->beatsPerBar == 4,
               { tempo.has_value() ? juce::String(tempo->bpm, 2) + ", first bar " + juce::String(tempo->firstBarSeconds, 3) : juce::String("none") });

        if (clip != nullptr && tempo.has_value()) {
            const auto end = clip->getPosition().getEnd();
            const bool fitted = fitSongToRecording(*clip, *tempo);
            const auto place = clip->getPosition();
            // Where the clicks are now, in beats.
            const double click = edit.tempoSequence.toBeats(place.getStart() + te::TimeDuration::fromSeconds(5.0 + beat - place.getOffset().inSeconds())).inBeats();
            report("the song takes its tempo, its beats fall on the song's, and the silence before it is gone",
                   fitted && std::abs(edit.tempoSequence.getBpmAt(te::TimePosition()) - tempo->bpm) < 0.01
                       && std::abs(click - std::round(click)) < 0.08 && place.getStart().inSeconds() < 2.6 && place.getEnd() < end
                       && place.getOffset().inSeconds() > 2.0,
                   { "click at beat " + juce::String(click, 3) + ", start " + juce::String(place.getStart().inSeconds(), 3) + ", offset "
                     + juce::String(place.getOffset().inSeconds(), 3) });
            edit.getUndoManager().undo();
            report("one Undo takes it back", std::abs(edit.tempoSequence.getBpmAt(te::TimePosition()) - 120.0) < 0.01
                                                 && clip->getPosition().getOffset().inSeconds() < 0.001);
        }
    }

    {
        // Clicks that slow down and speed up, by four in a hundred.
        juce::AudioBuffer<float> audio(2, 48000 * 50);
        audio.clear();
        std::vector<double> clicks;
        for (double at = 1.0; at < 48.0; at += 60.0 / (96.0 * (1.0 + 0.04 * std::sin(at * 0.2))))
            clicks.push_back(at);
        for (std::size_t i = 0; i < clicks.size(); ++i)
            for (int s = 0; s < 4800; ++s)
                for (int ch = 0; ch < 2; ++ch)
                    audio.setSample(ch, static_cast<int>(48000.0 * clicks[i]) + s,
                                    (i % 4 == 0 ? 0.8f : 0.35f) * std::exp(-static_cast<float>(s) / 900.0f) * std::sin(static_cast<float>(s) * (i % 4 == 0 ? 0.02f : 0.12f)));

        AudioSession own(false);
        auto& project = own.getProjectController();
        project.resetToEmptyProject(own.getPluginHostManager());
        auto& edit = own.getEdit();
        auto* guitar = project.addAudioTrack("Guitar");
        const juce::TemporaryFile file(".wav");
        juce::WavAudioFormat wav;
        if (auto stream = file.getFile().createOutputStream())
            if (std::unique_ptr<juce::AudioFormatWriter> writer { wav.createWriterFor(stream.release(), 48000.0, 2, 24, {}, 0) })
                writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());
        auto* clip = guitar != nullptr ? dynamic_cast<te::WaveAudioClip*>(project.importAudioFile(*guitar, file.getFile(), 0.0)) : nullptr;
        const auto tempo = findHeardTempo(audio, 48000.0, 4, false);
        report("a player who wanders is heard bar by bar", tempo.has_value() && tempo->barSeconds.size() > 15,
               { tempo.has_value() ? juce::String(tempo->bpm, 2) + ", " + juce::String(static_cast<int>(tempo->barSeconds.size())) + " bars" : juce::String("none") });

        if (clip != nullptr && tempo.has_value()) {
            const auto length = clip->getPosition().getLength();
            const bool fitted = fitSongToRecording(*clip, *tempo);
            const auto place = clip->getPosition();
            double worst = 0.0;
            for (std::size_t i = 0; i < clicks.size(); ++i) {
                const double beat = edit.tempoSequence.toBeats(place.getStart() + te::TimeDuration::fromSeconds(clicks[i] - place.getOffset().inSeconds())).inBeats();
                worst = std::max(worst, std::abs(std::remainder(beat - static_cast<double>(i), 4.0)));
            }
            report("the song's beats stay under the player's to the end, and the recording keeps its speed",
                   fitted && worst < 0.1 && std::abs(clip->getSpeedRatio() - 1.0) < 1.0e-6 && std::abs((place.getLength() + place.getOffset() - length).inSeconds()) < 0.01,
                   { "the worst is " + juce::String(worst, 3) + " beats off, " + juce::String(edit.tempoSequence.getNumTempos()) + " tempos" });
            report("the offer goes once the song follows", isTempoOf(edit.tempoSequence.getBpmAt(place.getStart()), *tempo));
            edit.getUndoManager().undo();
            report("one Undo takes all of it back", edit.tempoSequence.getNumTempos() == 1 && std::abs(edit.tempoSequence.getBpmAt(te::TimePosition()) - 120.0) < 0.01);
        }
    }

    {
        // Chords in free time: each one longer or shorter than the last. The beat model hears an even
        // pulse in a few of them all the same.
        juce::StringArray heard;
        for (int seed = 1; seed <= 8; ++seed) {
            juce::AudioBuffer<float> audio(2, 48000 * 30);
            audio.clear();
            juce::Random random(seed);
            double at = 0.5, gap = 0.7;
            while (at < 28.0) {
                for (int s = 0; s < 24000 && static_cast<int>(48000.0 * at) + s < audio.getNumSamples(); ++s)
                    for (const float hz : { 220.0f, 277.2f, 329.6f })
                        for (int ch = 0; ch < 2; ++ch)
                            audio.addSample(ch, static_cast<int>(48000.0 * at) + s,
                                            0.2f * std::exp(-static_cast<float>(s) / 12000.0f) * std::sin(juce::MathConstants<float>::twoPi * hz * static_cast<float>(s) / 48000.0f));
                at += gap;
                gap = juce::jlimit(0.4, 1.3, gap * std::exp(0.7 * (random.nextDouble() - 0.5)));
            }
            if (const auto tempo = findHeardTempo(audio, 48000.0, 4, false))
                heard.add(juce::String(seed) + ": " + juce::String(tempo->bpm, 2));
        }
        report("music in free time gets no tempo, seven times in eight", heard.size() <= 1, heard);
    }

    {
        commands::CommandRegistry registry;
        NormaLookAndFeel laf;
        AskLineComponent line(session, registry, laf);
        line.setBounds(0, 0, 1440, AskLineComponent::preferredHeight());
        const int whole = line.getPillBounds().getWidth();
        line.setNextSteps({ "Compare the 4 takes", "Add bass and drums", "Tighten the timing" });
        report("three buttons fit beside the line at 1440",
               line.getNumNextStepsShown() == 3 && line.getPillBounds().getWidth() < whole
                   && line.getPillBounds().getRight() < line.getNextStepButton(0).getX()
                   && line.getNextStepButton(2).getRight() <= line.getWidth());

        line.setSize(900, AskLineComponent::preferredHeight());
        report("a narrow window shows fewer, and the line keeps its room",
               line.getNumNextStepsShown() < 3 && line.getPillBounds().getWidth() >= 500);

        line.setNextSteps({});
        report("without steps the line takes the room back", line.getNumNextStepsShown() == 0 && line.getPillBounds().getRight() > 880);
    }

    {
        AudioSession own(false);
        auto& project = own.getProjectController();
        project.resetToEmptyProject(own.getPluginHostManager());
        auto* guitar = project.addAudioTrack("Guitar");
        MainComponent view(own);
        view.setHeadlessDialogMode(true);
        view.setSize(1440, 900);
        auto& next = view.getNextSteps();
        next.setEnabled(true);
        next.tick();

        const juce::TemporaryFile tone(".wav");
        const bool wrote = writeTone(tone.getFile(), 8.0);
        auto* clip = guitar != nullptr && wrote ? project.importAudioFile(*guitar, tone.getFile(), 0.0) : nullptr;
        next.tick();
        auto& line = view.getAskLine();
        report("in the window, a new recording puts its buttons beside the line",
               clip != nullptr && line.getNumNextStepsShown() == 3
                   && line.getNextStepButton(1).getButtonText() == "Play it on another instrument",
               labelsOf(next.getShown()));

        if (line.getNumNextStepsShown() == 3 && line.onNextStep) {
            line.onNextStep(1);
            const auto* dialog = view.getRecordingDialogForTest();
            report("pressing it opens Convert Audio, and the buttons go",
                   dialog != nullptr && dialog->getSection() == RecordingDialog::Section::generatedAudio
                       && line.getNumNextStepsShown() == 0);
            view.closeRecordingWindow();
        }
    }

    {
        // The note editors follow the region that is selected, and never show a pattern as loose notes.
        AudioSession own(false);
        auto& project = own.getProjectController();
        project.resetToEmptyProject(own.getPluginHostManager());
        juce::Array<te::Clip*> regions;
        for (const auto* name : { "Keys", "Bass", "Lead", "Pads" })
            if (auto* track = project.addMidiTrack(name)) {
                const auto clip = track->insertMIDIClip(name, own.getEdit().tempoSequence.toTime({ te::BeatPosition(), te::BeatPosition::fromBeats(8.0) }), nullptr);
                clip->getSequence().addNote(60 + regions.size(), te::BeatPosition(), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
                regions.add(clip.get());
            }
        auto* drums = project.addMidiTrack("Drums");
        auto* pattern = drums != nullptr ? PatternRegion::createClip(own.getEdit(), *drums, 0.0, 4.0, "Beat", PatternRegion::defaultPattern()) : nullptr;

        MainComponent view(own);
        view.setHeadlessDialogMode(true);
        view.setSize(1200, 700);
        auto* arrange = view.getArrangeViewForTest();
        auto* roll = dynamic_cast<PianoRollComponent*>(view.getPianoRollViewForTest());
        report("the window has regions to select", arrange != nullptr && roll != nullptr && regions.size() == 4 && pattern != nullptr);
        if (arrange != nullptr && roll != nullptr && regions.size() == 4 && pattern != nullptr) {
            const auto select = [&](te::Clip& clip) {
                const int index = te::getAudioTracks(own.getEdit()).indexOf(dynamic_cast<te::AudioTrack*>(clip.getTrack()));
                view.selectTrackForTest(index);
                arrange->scrollToTrack(index);
                const auto at = arrange->getClipBoundsInCanvas(clip, index).withWidth(40).getCentre().toFloat();
                const auto source = juce::Desktop::getInstance().getMainMouseSource();
                const auto now = juce::Time::getCurrentTime();
                arrange->mouseDown({ source, at, juce::ModifierKeys::leftButtonModifier, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, arrange, arrange, now, at, now, 1, false });
                arrange->mouseUp({ source, at, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, arrange, arrange, now, at, now, 1, false });
                view.tickForTest();
                return arrange->getSelectedClipsSnapshot().contains(&clip);
            };
            const bool keys = select(*regions[0]) && roll->getTargetClip() == regions[0];
            const bool bass = select(*regions[1]) && roll->getTargetClip() == regions[1];
            report("the Piano Roll shows the region you select", keys && bass);
            view.getRightPaneForTest()->openPane(RightPaneHost::Pane::lists);
            report("and the event list its notes", view.getRightPaneForTest()->getListEditorRowCountForTest() == 1
                                                       && view.getRightPaneForTest()->getRowTextForTest(0, 4).contains("61"),
                   { view.getRightPaneForTest()->getRowTextForTest(0, 4) });
            view.getRightPaneForTest()->closePane();
            const bool beat = select(*pattern);
            report("a pattern stays in its own editor", beat && roll->getTargetClip() == nullptr);

            const int last = te::getAudioTracks(own.getEdit()).indexOf(drums);
            arrange->scrollToTrack(0);
            view.selectTrackForTest(last);
            const auto inView = [&] {
                const auto lane = arrange->getTrackLaneBounds(last);
                return lane.getY() >= 0 && lane.getBottom() <= arrange->getHeight() - 8;
            };
            const bool before = inView();
            view.getCommandRegistry().invoke("kantus.view.togglePianoRoll");
            report("a pane that opens below keeps the selected track in sight", before && inView());
        }
    }

    {
        const juce::TemporaryFile settings(".xml");
        const bool first = auris_settings::suggestsNext(settings.getFile());
        auris_settings::setMayChange(settings.getFile(), false);
        auris_settings::setSuggestsNext(settings.getFile(), false);
        report("the switch is on at first, is remembered, and leaves the other one alone",
               first && ! auris_settings::suggestsNext(settings.getFile()) && ! auris_settings::mayChange(settings.getFile()));
    }

    return failures;
}

} // namespace kantus::tests
