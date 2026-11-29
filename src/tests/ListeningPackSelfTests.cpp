#include "tests/ListeningPackSelfTests.h"

#include "engine/BandContext.h"
#include "engine/ListeningPack.h"
#include "engine/PlayerBeatMap.h"
#include "engine/SessionPlayerPatch.h"

#include <juce_core/juce_core.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

/** The self-test suite runs without opening an audio device. */
class ListeningPackHeadlessBehaviour final : public te::EngineBehaviour
{
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

/** Borrows the running application engine, or builds a headless one for the pack. */
class ListeningPackEngine
{
public:
    ListeningPackEngine()
    {
        auto engines = te::Engine::getEngines();

        if (! engines.isEmpty()) {
            borrowed = engines.getFirst();
        } else {
            engine = std::make_unique<te::Engine>(juce::String("KantusListeningPackSelfTest"), nullptr,
                                                  std::make_unique<ListeningPackHeadlessBehaviour>());
        }
    }

    te::Engine& get()
    {
        return borrowed != nullptr ? *borrowed : *engine;
    }

private:
    te::Engine* borrowed = nullptr;
    std::unique_ptr<te::Engine> engine;
};

/** A note of one lane: the quarter beat it starts on and its MIDI note number. */
struct PackNote
{
    double quarter = 0.0;
    int pitch = 0;
};

/** Every note of one lane (lane index in song order), with its start in quarter beats. */
std::vector<PackNote> laneNotes(te::Edit& edit, std::size_t laneIndex)
{
    std::vector<PackNote> notes;
    const auto tracks = te::getAudioTracks(edit);

    if (static_cast<int>(laneIndex) >= tracks.size())
        return notes;

    for (auto* clip : tracks.getUnchecked(static_cast<int>(laneIndex))->getClips()) {
        auto* midi = dynamic_cast<te::MidiClip*>(clip);
        if (midi == nullptr)
            continue;

        const double clipStart = edit.tempoSequence.toBeats(midi->getPosition().getStart()).inBeats();
        for (auto* note : midi->getSequence().getNotes()) {
            const double engineBeat = clipStart + note->getStartBeat().inBeats();
            notes.push_back({ playerbeats::engineToQuarter(edit.tempoSequence, engineBeat), note->getNoteNumber() });
        }
    }

    return notes;
}

/** True when a note of the lane starts in the bar (1-based). */
bool startsInBar(const std::vector<PackNote>& notes, const std::vector<double>& starts, int bar)
{
    if (bar < 1 || static_cast<std::size_t>(bar) >= starts.size())
        return false;

    const double from = starts[static_cast<std::size_t>(bar - 1)];
    const double to = starts[static_cast<std::size_t>(bar)];

    for (const auto& note : notes)
        if (note.quarter >= from - 1.0e-6 && note.quarter < to - 1.0e-6)
            return true;

    return false;
}

/** The number of notes of the lane that start in the bar (1-based). */
int notesInBar(const std::vector<PackNote>& notes, const std::vector<double>& starts, int bar)
{
    int count = 0;
    if (bar < 1 || static_cast<std::size_t>(bar) >= starts.size())
        return count;

    const double from = starts[static_cast<std::size_t>(bar - 1)];
    const double to = starts[static_cast<std::size_t>(bar)];

    for (const auto& note : notes)
        if (note.quarter >= from - 1.0e-6 && note.quarter < to - 1.0e-6)
            ++count;

    return count;
}

/** The earliest note start of the lane in quarter beats, or a large value when it has no note. */
double firstNoteQuarter(const std::vector<PackNote>& notes)
{
    double first = 1.0e9;
    for (const auto& note : notes)
        first = juce::jmin(first, note.quarter);
    return first;
}

const ListeningPack::Song* songNumbered(const std::vector<ListeningPack::Song>& songs, int number)
{
    for (const auto& song : songs)
        if (song.number == number)
            return &song;
    return nullptr;
}

} // namespace

void runListeningPackSelfTests (const CheckFn& check)
{
    const auto& songs = ListeningPack::songs();

    check("ListeningPack lists the eight songs of spec 38 section 2 (found " + juce::String(songs.size()) + ")",
          songs.size() == 8);

    ListeningPackEngine engineHolder;
    auto& engine = engineHolder.get();

    for (const auto& song : songs) {
        const juce::String songName = "song " + juce::String(song.number) + " " + song.title;
        juce::String error;
        // The checks read notes only, so the lanes build without loading real instruments. That keeps
        // the suite quick where installed SFZ kits are big, and the notes are the same either way.
        auto edit = ListeningPack::buildSong(engine, song, &error, false);

        check("ListeningPack " + songName + " builds headless" + (edit != nullptr ? juce::String() : " (" + error + ")"),
              edit != nullptr);

        for (const auto& lane : ListeningPack::coverage(edit.get(), song)) {
            const juce::String empty = lane.firstEmptyBar > 0
                ? juce::String(lane.firstEmptyBar)
                : juce::String("none");

            check("ListeningPack " + songName + " " + lane.label + " has notes in every bar, first empty bar "
                      + empty + " (" + juce::String(lane.layOutBars) + " bars laid out by the band)",
                  lane.firstEmptyBar == 0);
        }
    }

    // W1-PC3: every player row of ratings.md names the sound its lane loaded. The rows come from
    // synthetic lane results (an SFZ kit, then a built-in preset), so the check needs no content.
    for (const auto& song : songs) {
        const juce::String songName = "song " + juce::String(song.number) + " " + song.title;
        std::vector<PlayerPatchResult> lanes;

        for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
            PlayerPatchResult lane;
            lane.kind = laneIndex % 2 == 0 ? "sfz" : "builtIn";
            lane.name = laneIndex % 2 == 0 ? "Test Kit" : "Test Preset";
            lanes.push_back(lane);
        }

        int playerRows = 0;
        int labelled = 0;
        for (const auto& line : juce::StringArray::fromLines(ListeningPack::playerRatingsRows(song, lanes))) {
            if (! line.startsWith("| ") || line.startsWith("| Player") || line.startsWith("| ---"))
                continue;

            ++playerRows;
            if (line.contains("sound: "))
                ++labelled;
        }

        check("ListeningPack " + songName + " ratings.md names the sound of every player row ("
                  + juce::String(labelled) + " of " + juce::String(playerRows) + ")",
              playerRows == static_cast<int>(song.players.size()) && labelled == playerRows);
    }

    // N1: the section names read as their roles, and each player rests as its role says. The
    // checks read the notes of buildSong (no instruments), the same notes the render plays.
    {
        using Role = SectionRole;
        const std::vector<std::pair<juce::String, Role>> roleCases {
            { "Intro", Role::intro }, { "Doom Intro", Role::intro },
            { "Verse", Role::verse }, { "Head A", Role::verse }, { "Theme A", Role::verse }, { "Doom Verse", Role::verse },
            { "Pre-Chorus", Role::preChorus }, { "Polymeter Build", Role::preChorus },
            { "Chorus", Role::chorus }, { "Chorus 2", Role::chorus }, { "Drop", Role::chorus }, { "Riff", Role::chorus },
            { "Fast Riff", Role::chorus }, { "Odd Riff", Role::chorus }, { "Blast Chorus", Role::chorus },
            { "Finale A'", Role::chorus },
            { "Bridge", Role::bridge }, { "Bridge B", Role::bridge }, { "Dance B", Role::bridge },
            { "Solo A'", Role::solo },
            { "Breakdown", Role::breakdown },
            { "Outro", Role::outro }, { "Doom Outro", Role::outro }, { "Tag", Role::outro },
            // The names that worked before the card keep their roles.
            { "Post-Chorus", Role::postChorus }, { "Interlude", Role::breakdown }, { "Ending", Role::outro },
            { "Build", Role::preChorus }, { "Hook", Role::chorus }, { "Refrain", Role::chorus },
            { "Middle 8", Role::bridge },
        };

        for (const auto& [name, expected] : roleCases) {
            const auto actual = BandContext::roleForName(name);
            check("N1 roleForName: section \"" + name + "\" reads as " + BandContext::roleId(expected)
                      + " (got " + BandContext::roleId(actual) + ")",
                  actual == expected);
        }

        int missing = 0;
        for (const auto& song : songs)
            for (const auto& section : song.sections) {
                bool known = false;
                for (const auto& entry : roleCases)
                    known = known || entry.first == section.name;
                missing += known ? 0 : 1;
            }

        check("N1 roleForName: every section name of the eight pack songs has an expected role (missing "
                  + juce::String(missing) + ")",
              missing == 0);
    }

    {
        const auto* glassSong = songNumbered(songs, 1);
        const auto* velvetSong = songNumbered(songs, 2);
        const auto* midnightSong = songNumbered(songs, 3);
        const auto* winterSong = songNumbered(songs, 4);

        juce::String error;
        auto glass = glassSong != nullptr ? ListeningPack::buildSong(engine, *glassSong, &error, false) : nullptr;
        auto velvet = velvetSong != nullptr ? ListeningPack::buildSong(engine, *velvetSong, &error, false) : nullptr;
        auto midnight = midnightSong != nullptr ? ListeningPack::buildSong(engine, *midnightSong, &error, false) : nullptr;
        auto winter = winterSong != nullptr ? ListeningPack::buildSong(engine, *winterSong, &error, false) : nullptr;

        check("N1 the pack songs 1 to 4 build headless for the rest checks (" + error + ")",
              glass != nullptr && velvet != nullptr && midnight != nullptr && winter != nullptr);

        if (glass != nullptr) {
            const auto starts = ListeningPack::barStartBeats(*glassSong);
            const double lastBeatOfBarTwo = starts[2] - 1.0;   // 4/4: beat 4 of bar 2
            const auto drums = laneNotes(*glass, 0);
            const auto bass = laneNotes(*glass, 1);

            check("N1 Glass Skyline keys (Elena) play a note in bar 1, the intro is not silent",
                  startsInBar(laneNotes(*glass, 2), starts, 1));
            check("N1 Glass Skyline keys (Sora) play a note in bar 1, the intro is not silent",
                  startsInBar(laneNotes(*glass, 3), starts, 1));
            check("N1 Glass Skyline pop drums rest bars 1 and 2 (first drum note at "
                      + juce::String(firstNoteQuarter(drums)) + " quarter beats, must be at or after the last beat of bar 2)",
                  firstNoteQuarter(drums) >= lastBeatOfBarTwo - 1.0e-6);
            check("N1 Glass Skyline bass rests bars 1 and 2 with the drums (first bass note at "
                      + juce::String(firstNoteQuarter(bass)) + " quarter beats)",
                  firstNoteQuarter(bass) >= lastBeatOfBarTwo - 1.0e-6);
        }

        if (midnight != nullptr) {
            const auto starts = ListeningPack::barStartBeats(*midnightSong);
            check("N1 Midnight Turnaround jazz drums play in bar 1, the jazz intro is not laid out",
                  startsInBar(laneNotes(*midnight, 0), starts, 1));
        }

        if (winter != nullptr) {
            const auto starts = ListeningPack::barStartBeats(*winterSong);
            const auto drums = laneNotes(*winter, 0);
            check("N1 Winter Window ballad drums rest bars 1 and 2 of the intro (notes in bars 1 and 2: "
                      + juce::String(notesInBar(drums, starts, 1) + notesInBar(drums, starts, 2)) + ")",
                  ! startsInBar(drums, starts, 1) && ! startsInBar(drums, starts, 2));
            check("N1 Winter Window keys (Elena) play in bar 1, the keys never rest in an intro",
                  startsInBar(laneNotes(*winter, 2), starts, 1));
        }

        if (velvet != nullptr) {
            const auto starts = ListeningPack::barStartBeats(*velvetSong);
            const auto drums = laneNotes(*velvet, 0);
            const auto bass = laneNotes(*velvet, 1);
            const auto keys = laneNotes(*velvet, 2);

            int keysMissing = 0;
            for (int bar = 21; bar <= 24; ++bar)
                keysMissing += startsInBar(keys, starts, bar) ? 0 : 1;
            check("N1 Velvet Pocket keys (Marcus) play a note in each breakdown bar 21 to 24 (bars without one: "
                      + juce::String(keysMissing) + ")",
                  keysMissing == 0);

            check("N1 Velvet Pocket breakdown drums rest bars 21 and 22 (notes in those bars: "
                      + juce::String(notesInBar(drums, starts, 21) + notesInBar(drums, starts, 22)) + ")",
                  ! startsInBar(drums, starts, 21) && ! startsInBar(drums, starts, 22));

            for (int bar = 23; bar <= 24; ++bar) {
                int kickOrRim = 0;
                int other = 0;
                for (const auto& note : drums) {
                    if (note.quarter < starts[static_cast<std::size_t>(bar - 1)] - 1.0e-6
                        || note.quarter >= starts[static_cast<std::size_t>(bar)] - 1.0e-6)
                        continue;
                    const bool kick = note.pitch == 35 || note.pitch == 36;
                    const bool rim = note.pitch == 37;
                    kickOrRim += (kick || rim) ? 1 : 0;
                    other += (kick || rim) ? 0 : 1;
                }

                check("N1 Velvet Pocket breakdown drums play a heartbeat in bar " + juce::String(bar)
                          + " of at most 4 kick or rim hits (" + juce::String(kickOrRim) + " kick or rim, "
                          + juce::String(other) + " other)",
                      kickOrRim >= 1 && kickOrRim <= 4 && other == 0);
            }

            int outside = 0;
            for (const auto& note : bass) {
                const bool inBreakdown = note.quarter >= starts[20] - 1.0e-6 && note.quarter < starts[24] - 1.0e-6;
                const bool pickup = note.quarter >= starts[23] + 3.0 - 1.0e-6 && note.quarter < starts[24] - 1.0e-6;
                outside += (inBreakdown && ! pickup) ? 1 : 0;
            }
            check("N1 Velvet Pocket bass rests through breakdown bars 21 to 24 (notes there other than a last beat pickup: "
                      + juce::String(outside) + ")",
                  outside == 0);
        }
    }

    // N0: the plan beside each WAV. Song 5 is 32 bars in four sections with three meters (11/8, 7/8, 11/8),
    // so bar 17 starts at 16 bars of 5.5 quarter beats, which is quarter beat 88. Each lane's midiTrack is its
    // index plus one, because the conductor is track 0 of the song's MIDI file.
    for (const auto& song : songs) {
        if (song.number != 5)
            continue;

        const auto plan = ListeningPack::planJson(song);
        const auto* chords = plan["chords"].getArray();
        const auto* sections = plan["sections"].getArray();
        const auto* meters = plan["meters"].getArray();
        const auto* barStarts = plan["barStarts"].getArray();
        const auto* lanes = plan["lanes"].getArray();

        const int chordCount = chords != nullptr ? chords->size() : 0;
        const int sectionCount = sections != nullptr ? sections->size() : 0;
        const int meterCount = meters != nullptr ? meters->size() : 0;
        const int startCount = barStarts != nullptr ? barStarts->size() : 0;
        const double bar17Start = (barStarts != nullptr && barStarts->size() > 16)
                                      ? static_cast<double>(barStarts->getReference(16))
                                      : -1.0;

        check("ListeningPack song 5 plan has 32 chords, one per bar (got " + juce::String(chordCount) + ")",
              chordCount == 32);
        check("ListeningPack song 5 plan has 4 sections (got " + juce::String(sectionCount) + ")",
              sectionCount == 4);
        check("ListeningPack song 5 plan has 3 meters, 11/8, 7/8 and 11/8 (got " + juce::String(meterCount) + ")",
              meterCount == 3);
        check("ListeningPack song 5 plan has 33 bar starts, totalBars + 1 (got " + juce::String(startCount) + ")",
              startCount == 33);
        check("ListeningPack song 5 plan puts bar 17 at quarter beat 88 (got " + juce::String(bar17Start, 3) + ")",
              std::abs(bar17Start - 88.0) < 1.0e-9);

        int laneCount = 0;
        int laneMatches = 0;
        if (lanes != nullptr) {
            for (int index = 0; index < lanes->size(); ++index) {
                const auto& lane = lanes->getReference(index);
                ++laneCount;
                if (static_cast<int>(lane["midiTrack"]) == index + 1)
                    ++laneMatches;
            }
        }

        check("ListeningPack song 5 plan: each lane's midiTrack is its lane index + 1 ("
                  + juce::String(laneMatches) + " of " + juce::String(laneCount) + " lanes, "
                  + juce::String(static_cast<int>(song.players.size())) + " expected)",
              laneCount == static_cast<int>(song.players.size()) && laneMatches == laneCount);
    }
}

} // namespace kantus::tests
