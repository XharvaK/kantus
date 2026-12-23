#include "tests/RecordOverSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/CycleController.h"
#include "engine/EngineMessages.h"
#include "engine/ExportController.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "engine/RecordController.h"
#include "engine/RehearsalController.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

namespace kantus::tests {
namespace {

namespace te = tracktion;
using Mode = ProjectController::OverlapRecordingMode;

constexpr double kRate = 48000.0;
constexpr int kBlock = 256;
constexpr double kBeat = 0.5; // seconds, at 120 BPM

struct TempDir
{
    TempDir() : dir(juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("KantusRecordOver", {}))
    {
        dir.createDirectory();
    }
    ~TempDir() { dir.deleteRecursively(); }

    /** A file of so many seconds in which every sample is the level. */
    juce::File makeLevel(const juce::String& name, double seconds, float level) const
    {
        const auto file = dir.getChildFile(name + ".wav");
        juce::AudioBuffer<float> audio(1, juce::roundToInt(seconds * kRate));
        juce::FloatVectorOperations::fill(audio.getWritePointer(0), level, audio.getNumSamples());
        std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());
        juce::WavAudioFormat wav;
        auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions().withSampleRate(kRate).withNumChannels(1).withBitsPerSample(24));
        if (writer == nullptr || ! writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples()))
            return {};
        return file;
    }

    juce::File dir;
};

te::TimePosition beatTime(double beat) { return te::TimePosition::fromSeconds(beat * kBeat); }

te::WaveAudioClip::Ptr addWave(te::AudioTrack& track, const juce::File& file, double startBeat, double endBeat, double offset = 0.0)
{
    return track.insertWaveClip(file.getFileNameWithoutExtension(), file,
                                { { beatTime(startBeat), beatTime(endBeat) }, te::TimeDuration::fromSeconds(offset) }, false);
}

/** What sounds at a beat: "file@seconds into it" for each region that plays there. */
juce::StringArray heardAt(te::AudioTrack& track, double beat)
{
    juce::StringArray heard;
    const auto time = beatTime(beat);
    for (auto* clip : track.getClips())
        if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip); wave != nullptr && ! wave->isMuted()) {
            const auto position = wave->getPosition();
            if (! position.time.contains(time))
                continue;
            double source = (time - position.getStart()).inSeconds() + position.getOffset().inSeconds();
            if (wave->isLooping())
                source = std::fmod(source, wave->getLoopRange().getLength().inSeconds());
            heard.add(wave->getOriginalFile().getFileNameWithoutExtension() + "@" + juce::String(source, 2)
                      + (wave->getGainDB() != 0.0f ? "g" + juce::String(wave->getGainDB(), 1) : juce::String()));
        }
    return heard;
}

juce::String heardLine(te::AudioTrack& track, std::initializer_list<double> beats)
{
    juce::StringArray line;
    for (const auto beat : beats)
        line.add(heardAt(track, beat).joinIntoString("+"));
    return line.joinIntoString(" | ");
}

/** The notes that sound, as pitch@beat, from every region that plays. */
juce::String notesLine(te::AudioTrack& track)
{
    juce::Array<std::pair<double, int>> notes;
    for (auto* clip : track.getClips())
        if (auto* midi = dynamic_cast<te::MidiClip*>(clip); midi != nullptr && ! midi->isMuted())
            for (auto* note : midi->getSequenceLooped().getNotes()) {
                const double beat = midi->getStartBeat().inBeats()
                                    + note->getPlaybackBeats(te::MidiNote::startEdge, *midi, nullptr).inBeats();
                if (beat > midi->getStartBeat().inBeats() - 1.0e-6 && beat < midi->getEndBeat().inBeats() - 1.0e-6)
                    notes.add({ beat, note->getNoteNumber() });
            }
    std::sort(notes.begin(), notes.end());
    juce::StringArray line;
    for (const auto& [beat, pitch] : notes)
        line.add(juce::String(pitch) + "@" + juce::String(beat, 2));
    return line.joinIntoString(" ");
}

struct Song
{
    Song()
    {
        auto& project = session.getProjectController();
        project.resetToEmptyProject(session.getPluginHostManager());
        track = project.addAudioTrack("Voice");
        session.getEdit().getUndoManager().clearUndoHistory();
    }

    te::Edit& edit() { return session.getEdit(); }
    ProjectController& project() { return session.getProjectController(); }
    bool undo() { return undo::step(edit(), [this] { return edit().getUndoManager().undo(); }); }

    AudioSession session { false };
    te::AudioTrack* track = nullptr;
};

void testTakesFromRegions(const TempDir& temp, const CheckFn& check)
{
    const auto old = temp.makeLevel("old", 8.0, 0.25f);
    const auto other = temp.makeLevel("other", 8.0, 0.25f);
    const auto fresh = temp.makeLevel("new", 4.0, 0.5f);
    const auto lap1 = temp.makeLevel("lap1", 2.0, 0.5f);
    const auto lap2 = temp.makeLevel("lap2", 2.0, 0.5f);

    const auto say = [&check](const juce::String& name, const juce::String& got, const juce::String& wanted) {
        check("record-over: " + name + (got == wanted ? juce::String() : " (" + got + ", wanted " + wanted + ")"), got == wanted);
    };

    // A trimmed region under a shorter recording.
    {
        Song song;
        auto region = addWave(*song.track, old, 4.0, 8.0, 1.0);
        region->setGainDB(-6.0f);
        auto recorded = addWave(*song.track, fresh, 5.0, 6.0, 0.25);
        song.edit().getUndoManager().clearUndoHistory();
        const bool ok = song.project().ingestRecordedClips(*song.track, { recorded.get() }, false);
        const juce::String wanted = "old@1.25g-6.0 | new@0.50 | old@2.25g-6.0";
        say("a trimmed region becomes a take that sounds as it did", ok ? heardLine(*song.track, { 4.5, 5.5, 6.5 }) : "refused", wanted);

        const auto folders = song.project().getTakeFolders(*song.track);
        say("the takes carry the region's name", folders.size() == 1 && folders[0].takes.size() == 2 ? folders[0].takes[0].name + ", " + folders[0].takes[1].name : juce::String((int) folders.size()),
            "old, Take 2");
        song.project().flattenTakeFolder(*song.track);
        say("and so do the regions the takes turn into", heardLine(*song.track, { 4.5, 5.5, 6.5 }), wanted);
        song.undo();
        song.undo();
        say("undo brings the old region back", heardLine(*song.track, { 4.5, 5.5 }) + ", " + juce::String((int) song.project().getTakeFolders(*song.track).size()),
            "old@1.25g-6.0 | old@1.75g-6.0+new@0.50, 0");
    }

    // Recording on where the last one stopped, and up to the next region: they touch, and stay regions.
    {
        Song song;
        auto before = addWave(*song.track, old, 0.0, 4.02);
        auto behind = addWave(*song.track, other, 8.0, 12.0);
        auto recorded = addWave(*song.track, fresh, 4.0, 8.02);
        song.project().ingestRecordedClips(*song.track, { recorded.get() }, false);
        const auto touch = [](const te::Clip& a, const te::Clip& b) {
            return std::abs((a.getPosition().getEnd() - b.getPosition().getStart()).inSeconds()) < 1.0e-4;
        };
        check("record-over: a recording that touches its neighbours makes no takes",
              song.project().getTakeFolders(*song.track).empty() && touch(*before, *recorded) && touch(*recorded, *behind));

        auto third = addWave(*song.track, lap1, 3.0, 5.0);
        song.project().ingestRecordedClips(*song.track, { third.get() }, false);
        check("record-over: and one that really lies over them does", song.project().getTakeFolders(*song.track).size() == 1);
    }

    // Right after a take folder it stays a region too.
    {
        Song song;
        addWave(*song.track, old, 0.0, 4.02);
        auto over = addWave(*song.track, lap1, 0.0, 4.02);
        song.project().ingestRecordedClips(*song.track, { over.get() }, false);
        auto recorded = addWave(*song.track, fresh, 4.0, 8.0);
        song.project().ingestRecordedClips(*song.track, { recorded.get() }, false);
        const auto folders = song.project().getTakeFolders(*song.track);
        check("record-over: a recording right after a take folder isn't one of its takes", folders.size() == 1 && folders[0].takes.size() == 2);
    }

    // A recording across a take folder and a region behind it.
    {
        Song song;
        addWave(*song.track, old, 0.0, 4.0);
        auto first = addWave(*song.track, lap1, 0.0, 4.0);
        song.project().ingestRecordedClips(*song.track, { first.get() }, false);
        addWave(*song.track, other, 4.0, 8.0, 3.0);
        auto recorded = addWave(*song.track, fresh, 2.0, 6.0);
        const bool ok = song.project().ingestRecordedClips(*song.track, { recorded.get() }, false);
        say("a region behind a take folder is kept too", ok ? heardLine(*song.track, { 1.0, 3.0, 5.0, 7.0 }) : "refused",
            "lap1@0.50 | new@0.50 | new@1.50 | other@4.50");
        const auto folders = song.project().getTakeFolders(*song.track);
        check("record-over: all four are takes of one folder", folders.size() == 1 && folders[0].takes.size() == 4);
    }

    // A recording across two take folders, in each mode.
    for (const auto mode : { Mode::takeFolder, Mode::replace, Mode::newTrack }) {
        Song song;
        for (const double start : { 0.0, 4.0 }) {
            addWave(*song.track, old, start, start + 4.0);
            auto first = addWave(*song.track, lap1, start, start + 4.0);
            song.project().ingestRecordedClips(*song.track, { first.get() }, false);
        }
        song.project().setOverlapAudioMode(mode);
        auto recorded = addWave(*song.track, fresh, 2.0, 6.0);
        const bool ok = song.project().ingestRecordedClips(*song.track, { recorded.get() }, false);
        const auto tracks = te::getAudioTracks(song.edit());
        const auto at = tracks.indexOf(song.track);
        juce::String got = ok ? heardLine(*song.track, { 1.0, 3.0, 5.0, 7.0 }) : "refused";
        if (mode == Mode::newTrack)
            got << " / " << (juce::isPositiveAndBelow(at + 1, tracks.size()) ? heardLine(*tracks[at + 1], { 1.0, 3.0, 5.0, 7.0 }) : juce::String("no track"));
        say("across two take folders " + juce::String(static_cast<int>(mode)), got,
            mode == Mode::newTrack ? "lap1@0.50 | lap1@1.50 | lap1@0.50 | lap1@1.50 /  | new@0.50 | new@1.50 | "
                                   : "lap1@0.50 | new@0.50 | new@1.50 | lap1@1.50");
    }

    // A loop holds no take: it is cut where the recording plays.
    {
        Song song;
        auto loop = addWave(*song.track, lap1, 0.0, 16.0);
        loop->setLoopRange({ te::TimePosition(), te::TimeDuration::fromSeconds(2.0) });
        auto recorded = addWave(*song.track, fresh, 4.0, 8.0);
        const bool ok = song.project().ingestRecordedClips(*song.track, { recorded.get() }, false);
        say("a loop is cut where the recording plays", ok ? heardLine(*song.track, { 1.0, 5.0, 9.0 }) : "refused", "lap1@0.50 | new@0.50 | lap1@0.50");
        const auto cut = song.project().consumeCutRegionName();
        check("record-over: and the cut is told once (" + cut + ")", cut == loop->getName() && song.project().consumeCutRegionName().isEmpty());

        auto plain = addWave(*song.track, old, 20.0, 28.0);
        auto over = addWave(*song.track, fresh, 22.0, 26.0);
        song.project().ingestRecordedClips(*song.track, { over.get() }, false);
        check("record-over: a region that becomes a take is not cut", song.project().consumeCutRegionName().isEmpty());
    }

    // The window hears of it.
    {
        Song song;
        auto loop = addWave(*song.track, lap1, 0.0, 16.0);
        loop->setLoopRange({ te::TimePosition(), te::TimeDuration::fromSeconds(2.0) });
        auto recorded = addWave(*song.track, fresh, 4.0, 8.0);
        juce::ReferenceCountedArray<te::Clip> clips;
        clips.add(recorded.get());
        song.session.simulateRecordingFinishedForTest(song.track->itemID, clips);
        const auto notice = song.session.consumeAudioNotice();
        check("record-over: a cut loop is announced (" + notice + ")", notice.contains("repeats or is stretched"));
    }

    // Laps of a cycle over a longer region.
    for (const auto mode : { Mode::takeFolder, Mode::replace }) {
        Song song;
        song.project().setOverlapAudioMode(mode);
        addWave(*song.track, old, 0.0, 8.0, 1.0);
        auto recorded = addWave(*song.track, lap1, 0.0, 4.0);
        recorded->addTake(lap1);
        recorded->addTake(lap2);
        const bool ok = song.project().ingestRecordedClips(*song.track, { recorded.get() }, true);
        const juce::String name = mode == Mode::replace ? " (replacing)" : "";
        say("laps do not play on top of the old region" + name, ok ? heardLine(*song.track, { 1.0, 5.0 }) : "refused", "lap2@0.50 | old@3.50");
        const auto folders = song.project().getTakeFolders(*song.track);
        juce::StringArray takes;
        if (folders.size() == 1)
            for (const auto& take : folders[0].takes)
                takes.add(take.audioFile.getFileNameWithoutExtension() + take.metadataJson);
        say("the takes know their laps" + name, takes.joinIntoString(" "),
            juce::String(mode == Mode::replace ? "" : "old ") + "lap1{\"lap\": 0} lap2{\"lap\": 1}");
    }

    // A new part over a region on a player's track.
    {
        Song song;
        addWave(*song.track, old, 0.0, 8.0, 1.0);
        ProjectController::TakeInfo part;
        part.name = "Part";
        part.audioFile = fresh;
        part.startBeat = 2.0;
        part.lengthBeats = 2.0;
        song.project().addTakeInPlace(*song.track, part, ProjectController::TakeFolderKind::audio);
        say("a written part does not play on top of a region", heardLine(*song.track, { 1.0, 3.0, 5.0 }), "old@1.50 | new@0.50 | old@3.50");
    }
}

void testMidiTakesFromRegions(const CheckFn& check)
{
    const auto addNotes = [](te::MidiClip& clip, std::initializer_list<std::pair<double, int>> notes) {
        for (const auto& [beat, pitch] : notes)
            clip.getSequence().addNote(pitch, te::BeatPosition::fromBeats(beat), te::BeatDuration::fromBeats(0.5), 100, 0, nullptr);
    };

    for (const auto mode : { Mode::takeFolder, Mode::merge }) {
        for (const bool looped : { false, true }) {
            Song song;
            auto* keys = song.project().addMidiTrack("Keys");
            song.project().setOverlapMidiMode(mode);
            auto region = keys->insertMIDIClip("old", { beatTime(4.0), beatTime(12.0) }, nullptr);
            addNotes(*region, { { 0.0, 40 }, { 1.0, 41 }, { 2.0, 42 }, { 3.0, 43 }, { 4.0, 44 }, { 5.0, 45 }, { 6.0, 46 }, { 7.0, 47 }, { 8.0, 48 } });
            if (looped)
                region->setLoopRangeBeats({ te::BeatPosition::fromBeats(1.0), te::BeatPosition::fromBeats(3.0) });
            else
                region->setOffset(te::TimeDuration::fromSeconds(kBeat)); // one beat trimmed off the front
            region->state.setProperty("kantusMidiTranspose", 12, nullptr);
            const auto before = notesLine(*keys);

            auto recorded = keys->insertMIDIClip("new", { beatTime(6.0), beatTime(8.0) }, nullptr);
            addNotes(*recorded, { { 0.5, 70 } });
            const bool ok = song.project().ingestRecordedClips(*keys, { recorded.get() }, false);

            juce::StringArray wanted;
            for (const auto& token : juce::StringArray::fromTokens(before, " ", "")) {
                const double beat = token.fromFirstOccurrenceOf("@", false, false).getDoubleValue();
                const auto up = juce::String(token.getIntValue() + 12) + "@" + juce::String(beat, 2);
                if (mode == Mode::merge || beat < 6.0 || beat >= 8.0)
                    wanted.add(up);
                if (beat >= 6.0 && beat < 7.0)
                    wanted.add("70@6.50");
            }
            const auto got = ok ? notesLine(*keys) : juce::String("refused");
            check(juce::String("record-over: notes of a ") + (looped ? "looped" : "trimmed") + " region stay where they sounded ("
                      + (mode == Mode::merge ? "added to" : "as a take") + ": " + got + (got == wanted.joinIntoString(" ") ? "" : ", wanted " + wanted.joinIntoString(" ")) + ")",
                  before.isNotEmpty() && got == wanted.joinIntoString(" "));
        }
    }
}

/** Notes and pedal of a region as text, in beats of the song. */
juce::String eventsLine(const juce::MidiMessageSequence& events, double beatsPerUnit, double startBeat)
{
    juce::StringArray line;
    for (const auto* event : events) {
        const auto& message = event->message;
        const auto at = "@" + juce::String(startBeat + message.getTimeStamp() * beatsPerUnit, 2);
        if (message.isNoteOn())
            line.add(juce::String(message.getNoteNumber()) + at);
        else if (message.isController())
            line.add(juce::String(message.getControllerValue() > 63 ? "down" : "up") + at);
    }
    line.sort(false);
    return line.joinIntoString(" ");
}

/** A looped or trimmed region plays, is exported and becomes a take with its notes and its pedal in the
    same places. */
void testLoopedAndTrimmedNotes(const TempDir& temp, const CheckFn& check)
{
    struct Case
    {
        const char* name;
        double loopStart, loopLength, trimmed;
        const char* wanted;
    };
    // The region is at beats 4 to 8. Its list: notes on beats 0 to 7, pedal down on 0.5, up on 1.25 and down on 2.5.
    const Case cases[] = {
        { "looped from its second beat", 1.0, 2.0, 0.0,
          "41@4.00 41@6.00 42@5.00 42@7.00 down@5.50 down@7.50 up@4.25 up@6.25" },
        { "with two beats trimmed off", 0.0, 0.0, 2.0, "42@4.00 43@5.00 44@6.00 45@7.00 down@4.50 up@4.00" },
    };

    for (const auto& c : cases) {
        Song song;
        auto* keys = song.project().addMidiTrack("Keys");
        auto region = keys->insertMIDIClip("keys", { beatTime(4.0), beatTime(8.0) }, nullptr);
        auto& list = region->getSequence();
        for (int i = 0; i < 8; ++i)
            list.addNote(40 + i, te::BeatPosition::fromBeats(i), te::BeatDuration::fromBeats(0.5), 100, 0, nullptr);
        for (const auto& [beat, value] : { std::pair { 0.5, 127 }, { 1.25, 0 }, { 2.5, 127 } })
            list.addControllerEvent(te::BeatPosition::fromBeats(beat), 64, value << 7, nullptr);
        if (c.loopLength > 0.0)
            region->setLoopRangeBeats({ te::BeatPosition::fromBeats(c.loopStart), te::BeatPosition::fromBeats(c.loopStart + c.loopLength) });
        region->setOffset(te::TimeDuration::fromSeconds(c.trimmed * kBeat));

        const auto say = [&](const char* what, const juce::String& got) {
            check(juce::String("record-over: a region ") + c.name + " " + what + " (" + got + (got == c.wanted ? juce::String() : ", wanted " + juce::String(c.wanted)) + ")",
                  got == c.wanted);
        };

        // Playback sends what lies in the region; what follows its end is never reached.
        auto played = region->getSequenceLooped().exportToPlaybackMidiSequence(*region, te::MidiList::TimeBase::seconds, false);
        for (int i = played.getNumEvents(); --i >= 0;)
            if (played.getEventTime(i) >= 4.0 * kBeat - 1.0e-4)
                played.deleteEvent(i, false);
        say("plays in time", eventsLine(played, 1.0 / kBeat, 4.0));

        const auto file = temp.dir.getChildFile(juce::String(c.loopLength) + ".mid");
        juce::MidiFile midi;
        juce::MidiMessageSequence exported;
        if (ExportController(song.edit()).exportMidi(file)) {
            juce::FileInputStream input(file);
            if (input.openedOk() && midi.readFrom(input))
                for (int i = 0; i < midi.getNumTracks(); ++i)
                    exported.addSequence(*midi.getTrack(i), 0.0);
        }
        say("is exported as it plays", eventsLine(exported, 1.0 / juce::jmax(1, static_cast<int>(midi.getTimeFormat())), 0.0));

        auto recorded = keys->insertMIDIClip("new", { beatTime(8.0), beatTime(12.0) }, nullptr);
        recorded->setStart(beatTime(7.5), false, true);
        song.project().ingestRecordedClips(*keys, { recorded.get() }, false);
        const auto folders = song.project().getTakeFolders(*keys);
        juce::MidiMessageSequence taken;
        if (folders.size() == 1 && ! folders[0].takes.empty()) {
            te::MidiList takeList(folders[0].takes[0].midiSequence.createCopy(), nullptr);
            for (auto* note : takeList.getNotes())
                taken.addEvent(juce::MidiMessage::noteOn(1, note->getNoteNumber(), juce::uint8(100)), note->getStartBeat().inBeats());
            for (auto* event : takeList.getControllerEvents())
                taken.addEvent(juce::MidiMessage::controllerEvent(1, 64, event->getControllerValue() >> 7), event->getBeatPosition().inBeats());
        }
        say("becomes a take that sounds the same", eventsLine(taken, 1.0, 4.0));
    }
}

/** "On a new track" keeps the sound you played. */
void testNewTrackKeepsTheInstrument(const CheckFn& check)
{
    Song song;
    auto* keys = song.project().addMidiTrack("Keys");
    if (auto plugin = song.edit().getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {}))
        keys->pluginList.insertPlugin(plugin, 0, nullptr);
    song.project().setOverlapMidiMode(Mode::newTrack);
    keys->insertMIDIClip("old", { beatTime(0.0), beatTime(8.0) }, nullptr);
    auto recorded = keys->insertMIDIClip("new", { beatTime(2.0), beatTime(6.0) }, nullptr);
    recorded->getSequence().addNote(60, te::BeatPosition::fromBeats(1.0), te::BeatDuration::fromBeats(0.5), 100, 0, nullptr);
    recorded->setOffset(te::TimeDuration::fromSeconds(0.5 * kBeat));
    song.edit().getUndoManager().clearUndoHistory();
    const int before = te::getAudioTracks(song.edit()).size();
    const bool ok = song.project().ingestRecordedClips(*keys, { recorded.get() }, false);

    const auto tracks = te::getAudioTracks(song.edit());
    auto* added = ok && tracks.size() == before + 1 ? tracks[tracks.indexOf(keys) + 1] : nullptr;
    check("record-over: a new track has the instrument you played (" + (added != nullptr ? added->getName() + ": " + notesLine(*added) : juce::String("none")) + ")",
          added != nullptr && added->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() != nullptr
              && notesLine(*added) == "60@2.50" && notesLine(*keys).isEmpty());
    song.undo();
    check("record-over: and one Undo takes it away", te::getAudioTracks(song.edit()).size() == before);
}

/** Runs a session's audio by hand. */
struct Player
{
    explicit Player(AudioSession& s) : session(s) {}

    /** Plays on to a beat and returns the loudest sample of each beat on the way. */
    std::vector<float> playTo(double beat)
    {
        std::vector<float> peaks;
        juce::AudioBuffer<float> buffer(2, kBlock);
        juce::MidiBuffer midi;
        auto& edit = session.getEdit();
        for (int i = 0; i < 20000; ++i) {
            // The playhead itself: the transport reports it a few blocks late.
            auto* context = edit.getTransport().getCurrentPlaybackContext();
            if (context == nullptr)
                break;
            const double now = edit.tempoSequence.toBeats(context->getPosition()).inBeats();
            if (now >= beat)
                break;
            buffer.clear();
            midi.clear();
            session.processHostedBlock(buffer, midi);
            const auto index = static_cast<std::size_t>(std::max(0.0, now));
            peaks.resize(std::max(peaks.size(), index + 1), 0.0f);
            // The first tenth of a beat may still ring from the one before it.
            if (now - std::floor(now) > 0.1 && now - std::floor(now) < 0.9)
                peaks[index] = std::max(peaks[index], buffer.getMagnitude(0, 0, kBlock));
            juce::MessageManager::getInstance()->runDispatchLoopUntil(2);
        }
        return peaks;
    }

    AudioSession& session;
};

void testSilentWhileRecording(const TempDir& temp, const CheckFn& check)
{
    const auto old = temp.makeLevel("tone", 8.0, 0.25f);

    struct Case
    {
        const char* name;
        Mode mode;
        bool punch;
        const char* during; // beat by beat: is the old region heard?
        const char* after;
    };
    const Case cases[] = {
        { "a take", Mode::takeFolder, false, ".........", "........xx" },
        { "on a new track", Mode::newTrack, false, "..xxxxxx", "..xxxxxxxx" },
        { "a punch from beat 5 to 7", Mode::takeFolder, true, "..xx..xx", "..xx..xxxx" },
    };

    for (const auto& c : cases) {
        Song song;
        auto& session = song.session;
        auto& edit = song.edit();
        song.project().setOverlapAudioMode(c.mode);
        addWave(*song.track, old, 2.0, 10.0);
        edit.clickTrackEnabled = false;
        session.setCountInMode({});
        juce::String error;
        if (! session.startHostedAudio(kRate, kBlock, &error)) {
            check(juce::String("record-over: ") + c.name + ": hosted audio (" + error + ")", false);
            continue;
        }
        if (c.punch) {
            PunchController::setRange(edit, nullptr, 4.0, 6.0);
            PunchController::setEnabled(edit, nullptr, true);
        }

        const auto line = [](const std::vector<float>& peaks, int count) {
            juce::String text;
            for (int i = 0; i < count; ++i)
                text << (i < static_cast<int>(peaks.size()) && peaks[static_cast<std::size_t>(i)] > 0.01f ? "x" : ".");
            return text;
        };

        Player player(session);
        edit.getTransport().setPosition(te::TimePosition());
        session.toggleRecord(te::getAudioTracks(edit).indexOf(song.track));
        const juce::String wantedDuring(c.during);
        const auto during = line(player.playTo(8.0), 8);
        session.stop();
        edit.getTransport().setPosition(te::TimePosition());
        song.project().setTrackArmed(*song.track, false);
        session.togglePlay();
        const auto after = line(player.playTo(10.0), 10);
        session.stop();
        session.stopHostedAudio();

        check(juce::String("record-over: ") + c.name + ": the old region while recording (" + during + ")",
              during == wantedDuring.substring(0, 8));
        check(juce::String("record-over: ") + c.name + ": and afterwards (" + after + ", " + session.getLastRecordStartError() + ")",
              after == c.after);
    }
}

/** The region starts where the playhead was, whether the track was armed before or Record armed it. */
void testStartsAfterTheCountIn(const CheckFn& check)
{
    for (const bool armed : { false, true })
        for (const double from : { 0.0, 8.0 }) {
            Song song;
            auto& session = song.session;
            auto& edit = song.edit();
            session.setCountInMode(RecordController::CountInMode::barCount(1));
            juce::String error;
            const juce::String name = juce::String("record-over: ") + (armed ? "armed before" : "armed by Record") + ", from beat " + juce::String(from);
            if (! session.startHostedAudio(kRate, kBlock, &error)) {
                check(name + ": hosted audio (" + error + ")", false);
                continue;
            }
            Player player(session);
            if (armed) {
                song.project().setTrackArmed(*song.track, true);
                juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
            }
            edit.getTransport().setPosition(beatTime(from));
            session.toggleRecord(te::getAudioTracks(edit).indexOf(song.track));
            player.playTo(from + 4.0);
            session.stop();
            const auto& clips = song.track->getClips();
            const double start = clips.size() == 1 ? edit.tempoSequence.toBeats(clips.getFirst()->getPosition().getStart()).inBeats() : -100.0;
            session.stopHostedAudio();
            check(name + ": the count-in isn't in the region (" + juce::String(clips.size()) + ", " + juce::String(start, 3) + ")",
                  clips.size() == 1 && std::abs(start - from) < 0.01);
        }
}

/** A rehearsal over a section in which the selected track already has a part, such as the hum a
    song was made from: the band must hear it, and silence must never take its place. */
void testRehearsalOverAPart(const TempDir& temp, const CheckFn& check)
{
    const auto hum = temp.makeLevel("hum", 4.0, 0.25f);
    struct Case
    {
        const char* name;
        bool armed;
        std::vector<int> singsIn; // laps, from 1
        const char* during;       // lap by lap: is the hum heard?
        int takes;
        bool humAfter;
    };
    const Case cases[] = {
        { "selected, and you listen", false, {}, "xx", 0, true },
        { "selected, and you sing in lap 2", false, { 2 }, "xx", 2, false },
        { "selected, and you sing in lap 1", false, { 1 }, "xx", 2, false },
        { "armed", true, { 1, 2 }, "..", 4, false },
    };

    for (const auto& c : cases) {
        Song song;
        auto& session = song.session;
        auto& edit = song.edit();
        addWave(*song.track, hum, 0.0, 8.0);
        edit.clickTrackEnabled = false;
        session.setCountInMode({});
        const auto name = juce::String("record-over: rehearsal, the track is ") + c.name + ": ";
        juce::String error;
        auto* rehearsal = session.getRehearsalController();
        if (rehearsal == nullptr || ! session.startHostedAudio(kRate, kBlock, &error)) {
            check(name + "hosted audio (" + error + ")", false);
            continue;
        }
        song.project().setTrackInput(*song.track, { 0, false });
        song.project().setTrackArmed(*song.track, c.armed);

        RehearsalController::SpanRequest request;
        request.startBeat = 0.0;
        request.endBeat = 8.0;
        request.preferredTrackIndex = te::getAudioTracks(edit).indexOf(song.track);
        const auto started = rehearsal->start(request);
        const bool playsOn = rehearsal->playsOn(*song.track);

        // Two laps of four seconds and a little of the third.
        juce::AudioBuffer<float> buffer(2, kBlock);
        juce::MidiBuffer midi;
        std::array<float, 3> loudest {};
        const int blocks = static_cast<int>(9.0 * kRate / kBlock);
        for (int i = 0; i < blocks; ++i) {
            const double at = i * static_cast<double>(kBlock) / kRate;
            const int lap = 1 + static_cast<int>(at / 4.0);
            const bool sings = std::find(c.singsIn.begin(), c.singsIn.end(), lap) != c.singsIn.end()
                               && at - 4.0 * (lap - 1) > 1.0 && at - 4.0 * (lap - 1) < 3.0;
            juce::FloatVectorOperations::fill(buffer.getWritePointer(0), sings ? 0.5f : 0.0f, kBlock);
            juce::FloatVectorOperations::fill(buffer.getWritePointer(1), sings ? 0.5f : 0.0f, kBlock);
            midi.clear();
            session.processHostedBlock(buffer, midi);
            if (at - 4.0 * (lap - 1) > 0.5 && at - 4.0 * (lap - 1) < 3.5)
                loudest[static_cast<std::size_t>(lap - 1)] = std::max(loudest[static_cast<std::size_t>(lap - 1)], buffer.getMagnitude(0, 0, kBlock));
            juce::MessageManager::getInstance()->runDispatchLoopUntil(2);
        }
        session.stop();
        juce::MessageManager::getInstance()->runDispatchLoopUntil(400);
        rehearsal->tick();
        const auto status = rehearsal->getStatus();

        juce::String during;
        for (int lap = 0; lap < 2; ++lap)
            during << (loudest[static_cast<std::size_t>(lap)] > 0.01f ? "x" : ".");
        int takes = 0;
        for (const auto& folder : song.project().getTakeFolders(*song.track))
            takes += static_cast<int>(folder.takes.size());
        const auto after = heardAt(*song.track, 4.0);
        session.stopHostedAudio();

        check(name + "it starts" + (started.ok ? juce::String() : " (" + started.message + ")"),
              started.ok && playsOn != c.armed && ! rehearsal->isActive() && status.last.has_value());
        check(name + "the band hears " + (c.armed ? "you alone" : "its part") + " (" + during + ")", during == c.during);
        check(name + "only laps with sound are takes (" + juce::String(takes) + ")", takes == c.takes);
        check(name + "what plays afterwards (" + after.joinIntoString("+") + ")",
              after.size() == 1 && after[0].startsWith("hum") == c.humAfter);
    }
}

/** Records for real and does something else than Stop in the middle of it. */
void testEndedAnotherWay(const TempDir& temp, const CheckFn& check)
{
    const auto old = temp.makeLevel("old", 2.0, 0.25f);

    struct Recording
    {
        Song song;
        juce::String error;
        bool runs = false;

        explicit Recording(const juce::File& file, bool cycle)
        {
            addWave(*song.track, file, 12.0, 16.0); // a region far behind, which stays
            auto& edit = song.edit();
            edit.getUndoManager().clearUndoHistory();
            edit.getUndoManager().beginNewTransaction("Before");
            song.session.setCountInMode(RecordController::CountInMode::off());
            song.track->setName("Singer");
            CycleController::setRange(edit, nullptr, 0.0, 4.0, cycle);
            if (! song.session.startHostedAudio(kRate, kBlock, &error))
                return;
            song.project().setTrackArmed(*song.track, true);
            juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
            song.session.toggleRecord(te::getAudioTracks(edit).indexOf(song.track));
            runs = true;
        }
        ~Recording() { song.session.stopHostedAudio(); }

        void hear(double seconds)
        {
            juce::AudioBuffer<float> buffer(2, kBlock);
            juce::MidiBuffer midi;
            for (int i = 0; i < static_cast<int>(seconds * kRate / kBlock); ++i) {
                for (int channel = 0; channel < 2; ++channel)
                    juce::FloatVectorOperations::fill(buffer.getWritePointer(channel), 0.5f, kBlock);
                midi.clear();
                song.session.processHostedBlock(buffer, midi);
                if (i % 8 == 0)
                    juce::MessageManager::getInstance()->runDispatchLoopUntil(1);
            }
        }
        void settle() { juce::MessageManager::getInstance()->runDispatchLoopUntil(300); }
        bool recording() { return song.edit().getTransport().isRecording(); }
        int regions() { return song.track->getClips().size(); }
        int takes()
        {
            int count = 0;
            for (const auto& folder : song.project().getTakeFolders(*song.track))
                count += static_cast<int>(folder.takes.size());
            return count;
        }
        juce::String steps() { return song.edit().getUndoManager().getUndoDescriptions().joinIntoString("|"); }
    };

    {
        Recording take(old, false);
        take.hear(2.0);
        const bool wasRecording = take.recording();
        const bool could = take.song.project().canUndo() && ! take.song.project().canRedo();
        take.song.project().undo();
        const int afterUndo = take.regions();
        const bool stopped = ! take.recording() && ! take.song.edit().getTransport().isPlaying();
        const double at = take.song.edit().getTransport().getPosition().inSeconds();
        take.settle();
        const auto steps = take.steps();
        check("record-over: Undo while recording ends it and takes back that alone (" + take.error + juce::String(afterUndo) + " region, " + steps + ")",
              wasRecording && could && stopped && afterUndo == 1 && steps == "Before" && take.song.track->getName() == "Singer");
        check("record-over: ... and the playhead is back where it began (" + juce::String(at, 2) + " s)", std::abs(at) < 0.01);
        const bool redone = take.song.project().redo();
        take.settle();
        check("record-over: ... and Redo brings the take back (" + juce::String(take.regions()) + " regions, " + take.steps() + ")",
              redone && take.regions() == 2 && take.steps().startsWith("Record") && take.steps().endsWith("|Before"));
    }
    {
        Recording take(old, true);
        take.hear(1.5);
        const bool refused = ! take.song.session.toggleCycle() && ! take.song.session.setCycleEnabled(false)
                             && CycleController::setRange(take.song.edit(), nullptr, 0.0, 8.0, true).errorCode == "recording"
                             && CycleController::moveRange(take.song.edit(), nullptr, 4.0).errorCode == "recording"
                             && TempoMapController(take.song.edit()).setTempoAtBeat(0.0, 90.0).errorCode == "recording"
                             && ! take.song.session.setBpm(90.0);
        const bool goesOn = take.recording() && take.song.session.isCycleEnabled();
        take.hear(3.0);
        take.song.session.stop();
        take.settle();
        check("record-over: the cycle and the tempo wait until the recording has stopped", refused && goesOn);
        check("record-over: ... and its laps are takes (" + juce::String(take.takes()) + ")", take.takes() >= 2);
        const auto steps = take.steps();
        take.song.project().undo();
        check("record-over: ... one Undo takes them back (" + steps + ")", take.takes() == 0 && take.regions() == 1 && take.steps() == "Before");
        check("record-over: ... and then the cycle can be switched", take.song.session.toggleCycle() && ! take.song.session.isCycleEnabled());
    }
    {
        Recording take(old, false);
        take.hear(1.0);
        auto& edit = take.song.edit();
        edit.getUndoManager().beginNewTransaction("Rename Track");
        take.song.track->setName("Choir");
        take.hear(1.0);
        edit.getTransport().setPosition(beatTime(8.0)); // the engine ends the recording by itself
        take.settle();
        const auto steps = take.steps();
        const int recorded = take.regions();
        take.song.project().undo();
        check("record-over: a recording that the engine ends has a step of its own (" + juce::String(recorded) + " regions, " + steps + ")",
              ! take.recording() && recorded == 2 && steps.startsWith("Record") && steps.endsWith("|Rename Track|Before")
                  && take.regions() == 1 && take.song.track->getName() == "Choir");
    }
}

/** Undo just after a region has moved past another: the engine has not sorted them yet. */
void testUndoBeforeTheSort(const TempDir& temp, const CheckFn& check)
{
    const auto file = temp.makeLevel("part", 1.0, 0.25f);
    Song song;
    auto& edit = song.edit();
    auto first = addWave(*song.track, file, 0.0, 2.0);
    addWave(*song.track, file, 4.0, 6.0);
    juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
    edit.getUndoManager().clearUndoHistory();
    edit.getUndoManager().beginNewTransaction("Rename Track");
    song.track->setName("Singer");
    edit.getUndoManager().beginNewTransaction("Move Region");
    first->setStart(beatTime(8.0), false, true);
    song.project().undo();
    juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
    const bool back = first->getPosition().getStart() == beatTime(0.0);
    const bool canRedo = song.project().redo();
    song.project().undo();
    first->setStart(beatTime(8.0), false, true); // in no step yet, and not sorted yet
    song.project().undo();
    juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
    const auto steps = edit.getUndoManager().getUndoDescriptions();
    check("record-over: Undo right after a move keeps Redo and leaves no step without a name (" + steps.joinIntoString("|") + ")",
          back && canRedo && ! steps.contains(juce::String()) && edit.getUndoManager().canRedo());
}

/** One bar at a fast tempo, or a single beat, is a cycle like any other: each time round is a take
    with what was played in it. A shorter one is refused in plain words. */
void testShortCycles(const CheckFn& check)
{
    for (const bool notes : { false, true })
        for (const double beats : { 4.0, 2.0, 1.0, 0.5 }) {
            const auto name = juce::String("record-over: ") + (notes ? "notes" : "sound") + " in a cycle of " + juce::String(beats, 1) + " beats: ";
            Song song;
            auto& session = song.session;
            auto& edit = song.edit();
            auto* track = notes ? song.project().addMidiTrack("Keys") : song.track;
            edit.clickTrackEnabled = false;
            session.setCountInMode({});
            juce::String error, said;
            session.onProblem = [&said](const juce::String& message) { said = message; };
            if (! session.startHostedAudio(kRate, kBlock, &error)) {
                check(name + "hosted audio (" + error + ")", false);
                continue;
            }
            const double lapSeconds = beats * kBeat;
            session.setCycleRangeBeats(0.0, beats);
            session.setCycleEnabled(true);
            // The test's sound card has a keyboard of its own.
            bool hasKeys = ! notes;
            if (notes)
                session.getEngine().getDeviceManager().rescanMidiDeviceList();
            for (int i = 0; i < 100 && ! hasKeys; ++i) {
                juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
                for (auto* instance : edit.getAllInputDevices())
                    if (auto* keys = dynamic_cast<te::MidiInputDevice*>(&instance->getInputDevice());
                        keys != nullptr && te::HostedAudioDeviceInterface::isHostedMidiInputDevice(*keys))
                        hasKeys = instance->setTarget(track->itemID, true, nullptr, 0).has_value();
            }
            if (! hasKeys) {
                check(name + "the test's keyboard is there", false);
                continue;
            }
            song.project().setTrackArmed(*track, true);
            juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
            edit.getTransport().setPosition(te::TimePosition());
            session.toggleRecord(te::getAudioTracks(edit).indexOf(track));

            if (lapSeconds < CycleController::kShortestRecordedLapSeconds) {
                check(name + "Kantus says why not (" + said + ")",
                      ! session.isRecording() && said.startsWith("The cycle is too short to record in.") && said == session.getLastRecordStartError());
                session.stop();
                session.stopHostedAudio();
                continue;
            }

            // Three laps and most of a fourth. Each has its own level, or its own note in the middle.
            juce::AudioBuffer<float> buffer(2, kBlock);
            juce::MidiBuffer midi;
            const int blocks = static_cast<int>(3.8 * lapSeconds * kRate / kBlock);
            for (int i = 0; i < blocks; ++i) {
                const int lapSamples = juce::roundToInt(lapSeconds * kRate);
                const int lap = i * kBlock / lapSamples;
                const auto startsHere = [&](double partOfLap) { // whole samples, so that no note falls into two blocks
                    const int sample = lap * lapSamples + juce::roundToInt(partOfLap * lapSamples);
                    return sample >= i * kBlock && sample < (i + 1) * kBlock;
                };
                const float level = notes ? 0.0f : 0.1f * static_cast<float>(lap + 1);
                for (int ch = 0; ch < 2; ++ch)
                    juce::FloatVectorOperations::fill(buffer.getWritePointer(ch), level, kBlock);
                midi.clear();
                if (notes && startsHere(0.4))
                    midi.addEvent(juce::MidiMessage::noteOn(1, 60 + lap, 0.8f), 0);
                if (notes && startsHere(0.6))
                    midi.addEvent(juce::MidiMessage::noteOff(1, 60 + lap), 0);
                session.processHostedBlock(buffer, midi);
                juce::MessageManager::getInstance()->runDispatchLoopUntil(1);
            }
            session.stop();
            juce::MessageManager::getInstance()->runDispatchLoopUntil(200);

            juce::StringArray played;
            const auto folders = song.project().getTakeFolders(*track);
            for (const auto& folder : folders)
                for (const auto& take : folder.takes) {
                    if (notes) {
                        juce::StringArray pitches;
                        for (const auto& note : take.midiSequence)
                            if (note.hasType(te::IDs::NOTE))
                                pitches.add(note[te::IDs::p].toString() + "@" + juce::String(static_cast<double>(note[te::IDs::b]) / beats, 1));
                        played.add(pitches.joinIntoString("+"));
                    } else {
                        juce::AudioFormatManager formats;
                        formats.registerBasicFormats();
                        const std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(take.audioFile));
                        float level = 0.0f;
                        if (reader != nullptr) {
                            juce::AudioBuffer<float> middle(static_cast<int>(reader->numChannels), 64);
                            reader->read(&middle, 0, 64, static_cast<juce::int64>((take.sourceOffsetSeconds + 0.5 * lapSeconds) * reader->sampleRate), true, true);
                            level = middle.getMagnitude(0, 0, 64);
                        }
                        played.add(juce::String(level, 1));
                    }
                }
            const auto ends = folders.size() == 1 ? juce::String(folders[0].startBeat, 2) + "-" + juce::String(folders[0].endBeat, 2) : juce::String(static_cast<int>(folders.size())) + " folders";
            const juce::String wanted = notes ? "60@0.4 61@0.4 62@0.4 63@0.4" : "0.1 0.2 0.3 0.4";
            check(name + "each lap is a take (" + played.joinIntoString(" ") + ", " + ends + said + ")",
                  played.joinIntoString(" ") == wanted && ends == "0.00-" + juce::String(beats, 2) && said.isEmpty());
            session.stopHostedAudio();
        }

    check("record-over: the engine's own words are not shown",
          EngineMessages::inPlainWords("Recording error - disk space is getting dangerously low!").startsWith("The disk is almost full")
              && EngineMessages::inPlainWords("Couldn't open the MIDI port") == "Couldn't open the MIDI port");
}

} // namespace

void runRecordOverSelfTests(const CheckFn& check)
{
    const TempDir temp;
    testTakesFromRegions(temp, check);
    testMidiTakesFromRegions(check);
    testLoopedAndTrimmedNotes(temp, check);
    testNewTrackKeepsTheInstrument(check);
    testSilentWhileRecording(temp, check);
    testStartsAfterTheCountIn(check);
    testRehearsalOverAPart(temp, check);
    testEndedAnotherWay(temp, check);
    testUndoBeforeTheSort(temp, check);
    testShortCycles(check);
}

} // namespace kantus::tests
