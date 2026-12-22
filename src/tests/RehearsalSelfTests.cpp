#include "tests/RehearsalSelfTests.h"

#include "engine/AppPaths.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/McpToolCatalog.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/RehearsalController.h"
#include "engine/UndoScope.h"
#include "ui/MainComponent.h"
#include "ui/MainMenuModel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <tracktion_engine/testing/tracktion_EnginePlayer.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var makeArgsObject(std::initializer_list<std::pair<const char*, juce::var>> properties)
{
    auto object = makeObject();
    for (const auto& [name, value] : properties)
        setProp(object, name, value);
    return object;
}

juce::var property(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty(name);
    return {};
}

juce::String stringProperty(const juce::var& object, const char* name)
{
    return property(object, name).toString();
}

int intProperty(const juce::var& object, const char* name)
{
    return static_cast<int>(property(object, name));
}

double numberProperty(const juce::var& object, const char* name)
{
    return static_cast<double>(property(object, name));
}

bool boolProperty(const juce::var& object, const char* name)
{
    return static_cast<bool>(property(object, name));
}

bool arrayContainsString(const juce::var& array, const juce::String& value)
{
    if (auto* items = array.getArray())
        for (const auto& item : *items)
            if (item.toString() == value)
                return true;
    return false;
}

bool nearly(double a, double b, double tolerance = 1.0e-3)
{
    return std::abs(a - b) <= tolerance;
}

double beatOf(const te::Edit& edit, te::TimePosition time)
{
    return edit.tempoSequence.toBeats(time).inBeats();
}

struct FakeHooks {
    int startCalls = 0;
    int stopCalls = 0;
    int playCalls = 0;
    bool recording = false;
    bool playing = false;
    double position = 16.0;
};

RehearsalController::Hooks makeHooks(FakeHooks& fake)
{
    RehearsalController::Hooks hooks;
    hooks.startRecording = [&fake](int) {
        ++fake.startCalls;
        fake.recording = true;
        return true;
    };
    hooks.stop = [&fake] {
        ++fake.stopCalls;
        fake.recording = false;
    };
    hooks.play = [&fake] { ++fake.playCalls; };
    hooks.isRecording = [&fake] { return fake.recording; };
    hooks.isPlaying = [&fake] { return fake.playing; };
    hooks.positionBeats = [&fake] { return fake.position; };
    return hooks;
}

class RehearsalFixture final {
public:
    RehearsalFixture(AudioSession& sessionIn, bool withSections = true)
        : session(sessionIn),
          project(sessionIn.getProjectController()),
          edit(sessionIn.getEdit())
    {
        project.resetToEmptyProject(session.getPluginHostManager());

        for (auto* track : te::getAudioTracks(edit)) {
            if (track == nullptr || komites::KomitesController::isPlayerTrack(*track))
                continue;
            if (project.isTrackArmed(*track))
                project.setTrackArmed(*track, false);
        }

        if (withSections) {
            introId = MarkerController::add(edit, "Intro", 0.0, 16.0).markerId;
            verseId = MarkerController::add(edit, "Verse", 16.0, 32.0).markerId;
        }

        input = project.addAudioTrack("Rehearsal Input");

        if (auto* komites = session.getKomitesController()) {
            player1 = komites->createPlayer("bass_slap", "Rehearsal Bass");
            player2 = komites->createPlayer("drums_funk", "Rehearsal Drums");
        }

        if (player1 != nullptr)
            project.setTrackMonitoring(*player1, true);
        if (player2 != nullptr) {
            project.setTrackArmed(*player2, false);
            project.setTrackMonitoring(*player2, false);
        }

        rehearsal = session.getRehearsalController();
        if (rehearsal != nullptr)
            rehearsal->setHooksForTest(makeHooks(fake));

        edit.getUndoManager().clearUndoHistory();
    }

    ~RehearsalFixture()
    {
        if (rehearsal != nullptr) {
            if (rehearsal->isActive()) {
                fake.recording = false;
                fake.playing = false;
                for (int i = 0; i < 220 && rehearsal->isActive(); ++i)
                    rehearsal->tick();
            }
            rehearsal->setHooksForTest(RehearsalController::Hooks {});
        }
    }

    RehearsalFixture(const RehearsalFixture&) = delete;
    RehearsalFixture& operator=(const RehearsalFixture&) = delete;

    bool valid() const
    {
        return rehearsal != nullptr && input != nullptr && player1 != nullptr && player2 != nullptr;
    }

    int inputIndex() const
    {
        return te::getAudioTracks(edit).indexOf(input);
    }

    juce::String addTake(te::AudioTrack& track, int zeroBasedLap, bool withMetadata,
                         double startBeat = 16.0, double lengthBeats = 32.0)
    {
        ProjectController::TakeInfo take;
        take.name = "Lap " + juce::String(zeroBasedLap + 1);
        take.audioFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("kantus_rehearsal_take.wav");
        take.startBeat = startBeat;
        take.lengthBeats = lengthBeats;
        if (withMetadata)
            take.metadataJson = "{\"lap\": " + juce::String(zeroBasedLap) + "}";

        const auto folderId = project.findOverlappingTakeFolderId(track, startBeat,
                                                                  startBeat + lengthBeats);
        return project.addTakeToRegionFolder(track, folderId, take,
                                             ProjectController::TakeFolderKind::audio);
    }

    bool startVerse()
    {
        RehearsalController::SpanRequest request;
        request.section = "Verse";
        request.preferredTrackIndex = inputIndex();
        return rehearsal->start(request).ok;
    }

    bool beginRehearsing()
    {
        fake.recording = true;
        fake.position = 16.0;
        rehearsal->tick();
        return rehearsal->getStatus().state == RehearsalController::State::rehearsing;
    }

    void tickAt(double position)
    {
        fake.position = position;
        rehearsal->tick();
    }

    bool driveToLap(int targetLap, double targetFraction)
    {
        if (rehearsal->getStatus().state != RehearsalController::State::rehearsing)
            return false;

        tickAt(16.5);
        int guard = 0;
        while (rehearsal->getStatus().lap < targetLap && guard < 20) {
            tickAt(47.9);
            tickAt(16.1);
            ++guard;
        }

        tickAt(16.0 + 32.0 * targetFraction);
        return rehearsal->getStatus().lap == targetLap;
    }

    void tickFinishing(int ticks = 10)
    {
        for (int i = 0; i < ticks; ++i)
            rehearsal->tick();
    }

    void stopRecordingThenTicks()
    {
        fake.recording = false;
        tickFinishing(10);
    }

    int activeTakeIndex(te::AudioTrack& track) const
    {
        const auto folderId = project.findOverlappingTakeFolderId(track, 16.0, 48.0);
        if (folderId.isEmpty())
            return -1;
        const auto folder = project.getTakeFolder(track, folderId);
        return folder.has_value() ? folder->activeTakeIndex : -1;
    }

    juce::String snapshotText() const
    {
        const auto& transport = edit.getTransport();
        const auto range = transport.getLoopRange();
        const auto status = rehearsal->getStatus();

        auto flag = [](bool value) { return value ? 1 : 0; };

        juce::String text;
        text << static_cast<int>(status.state)
             << "|" << flag(session.isCycleEnabled())
             << "|" << juce::String::formatted("%.4f", beatOf(edit, range.getStart()))
             << "|" << juce::String::formatted("%.4f", beatOf(edit, range.getEnd()))
             << "|" << juce::String::formatted("%.4f", beatOf(edit, transport.getPosition()))
             << "|" << flag(session.isPlaying())
             << "|" << flag(session.isRecording())
             << "|" << flag(project.isTrackArmed(*input))
             << "|" << flag(project.isTrackMonitoring(*input))
             << "|" << flag(project.isTrackArmed(*player1))
             << "|" << flag(project.isTrackMonitoring(*player1))
             << "|" << flag(project.isTrackArmed(*player2))
             << "|" << flag(project.isTrackMonitoring(*player2))
             << "|" << fake.startCalls
             << "|" << fake.stopCalls
             << "|" << fake.playCalls
             << "|" << flag(fake.recording)
             << "|" << undo::makeHistoryPositionSignature(edit.getUndoManager());
        return text;
    }

    AudioSession& session;
    ProjectController& project;
    te::Edit& edit;
    int introId = 0;
    int verseId = 0;
    te::AudioTrack* input = nullptr;
    te::AudioTrack* player1 = nullptr;
    te::AudioTrack* player2 = nullptr;
    RehearsalController* rehearsal = nullptr;
    FakeHooks fake;
};

juce::KeyPress shiftLKey()
{
    return juce::KeyPress('L', juce::ModifierKeys::shiftModifier, 0);
}

juce::KeyPress shiftRKey()
{
    return juce::KeyPress('R', juce::ModifierKeys::shiftModifier, 0);
}

juce::KeyPress altShiftRKey()
{
    const auto mods = static_cast<juce::ModifierKeys::Flags>(
        juce::ModifierKeys::altModifier | juce::ModifierKeys::shiftModifier);
    return juce::KeyPress('R', mods, 0);
}

juce::String middleDotText()
{
    return juce::String::fromUTF8(" \xc2\xb7 ");
}

/** Records four laps on a MIDI track with a device of its own, with a note in the first
    and the third. Returns the laps Kantus' takes say they are from. */
juce::String recordLapsWithKeys()
{
    constexpr double rate = 48000.0;
    constexpr int block = 480;
    te::Engine engine(AppPaths::createPropertyStorage("Kantus Lap Test"), nullptr, nullptr);
    PluginHostManager::registerBuiltInPluginTypes(engine);
    te::test_utilities::EnginePlayer player(engine, { .sampleRate = rate, .blockSize = block, .inputChannels = 1,
                                                      .outputChannels = 2, .inputNames = {}, .outputNames = {} });
    const auto pump = [](int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil(ms); };
    auto edit = te::Edit::createSingleTrackEdit(engine);
    ProjectController project(engine, *edit);
    auto* keys = project.addMidiTrack("Keys");
    pump(50);

    auto& transport = edit->getTransport();
    transport.ensureContextAllocated();
    te::InputDeviceInstance* hosted = nullptr;

    for (auto* instance : edit->getAllInputDevices())
        if (auto* midi = dynamic_cast<te::MidiInputDevice*>(&instance->getInputDevice()))
            if (te::HostedAudioDeviceInterface::isHostedMidiInputDevice(*midi))
                hosted = instance;

    if (keys == nullptr || hosted == nullptr || ! hosted->setTarget(keys->itemID, true, nullptr, 0).has_value())
        return "no input";

    hosted->setRecordingEnabled(keys->itemID, true);

    if (auto* device = dynamic_cast<te::MidiInputDevice*>(&hosted->getInputDevice()))
        device->mergeRecordings = device->replaceExistingClips = false;

    edit->dispatchPendingUpdatesSynchronously();
    transport.setLoopRange({ te::TimePosition(), te::TimePosition::fromSeconds(2.5) }); // Tracktion wants over 2 s
    transport.looping = true;
    transport.setPosition(te::TimePosition());
    transport.record(false, true);

    juce::AudioBuffer<float> input(1, block);
    input.clear();

    for (int i = 0; i < 4 * 250; ++i)
    {
        juce::MidiBuffer midi;

        for (const int lap : { 0, 2 })
        {
            if (i == lap * 250 + 30)
                midi.addEvent(juce::MidiMessage::noteOn(1, 60 + lap, (juce::uint8) 100), 0);
            if (i == lap * 250 + 50)
                midi.addEvent(juce::MidiMessage::noteOff(1, 60 + lap), 0);
        }

        player.process(input, midi);
    }

    transport.stop(false, false);
    pump(20);
    juce::Array<te::Clip*> clips;

    for (auto* clip : keys->getClips())
        clips.add(clip);

    project.ingestRecordedClips(*keys, clips, true, true);
    juce::StringArray laps;

    for (const auto& folder : project.getTakeFolders(*keys))
        for (const auto& take : folder.takes)
            laps.add(juce::JSON::parse(take.metadataJson)["lap"].toString());

    transport.freePlaybackContext();
    return laps.isEmpty() ? juce::String(clips.size()) + " clips, no takes" : laps.joinIntoString(" ");
}

} // namespace

void runRehearsalSelfTests(AudioSession& session, const CheckFn& check)
{
    using State = RehearsalController::State;

    // R1-1
    {
        RehearsalFixture f(session);
        bool setup = f.valid() && f.inputIndex() >= 0;
        bool started = false;
        bool cycleOk = false;
        bool armedOk = false;
        bool untouchedOk = false;
        bool stateOk = false;
        bool recordedOk = false;

        if (setup) {
            started = f.startVerse();
            const auto& transport = f.edit.getTransport();
            const auto loop = transport.getLoopRange();

            cycleOk = session.isCycleEnabled()
                      && nearly(beatOf(f.edit, loop.getStart()), 16.0)
                      && nearly(beatOf(f.edit, loop.getEnd()), 48.0)
                      && nearly(beatOf(f.edit, transport.getPosition()), 16.0);
            armedOk = f.project.isTrackArmed(*f.input) && f.project.isTrackArmed(*f.player1);
            untouchedOk = ! f.project.isTrackArmed(*f.player2)
                          && ! f.project.isTrackMonitoring(*f.player2);

            const auto before = f.rehearsal->getStatus();
            stateOk = before.state == State::starting && before.lap == 0
                      && f.fake.startCalls == 1;

            f.fake.recording = true;
            f.rehearsal->tick();
            recordedOk = f.rehearsal->getStatus().state == State::rehearsing;
        }

        check("R1-1 start arms the input and live players, cycles the section and records",
              setup && started && cycleOk && armedOk && untouchedOk && stateOk && recordedOk);
    }

    // R1-2
    {
        RehearsalFixture f(session);
        bool ok = f.valid() && f.startVerse() && f.beginRehearsing();

        if (ok) {
            f.tickAt(15.0);
            const int at15 = f.rehearsal->getStatus().lap;
            f.tickAt(16.5);
            const int at16 = f.rehearsal->getStatus().lap;
            f.tickAt(40.0);
            const int at40 = f.rehearsal->getStatus().lap;
            f.tickAt(47.9);
            const int at47 = f.rehearsal->getStatus().lap;
            f.tickAt(16.2);
            const int wrapped = f.rehearsal->getStatus().lap;
            ok = at15 == 0 && at16 == 1 && at40 == 1 && at47 == 1 && wrapped == 2;
        }

        check("R1-2 laps count from the span's start and on each wrap", ok);
    }

    // R1-3
    {
        RehearsalFixture f(session);
        bool ok = f.valid() && f.startVerse() && f.beginRehearsing() && f.driveToLap(3, 0.1);

        if (ok) {
            for (int lap = 0; lap < 3; ++lap) {
                f.addTake(*f.input, lap, false);
                f.addTake(*f.player1, lap, true);
            }

            int lapOut = -1;
            bool pendingOut = true;
            const auto kept = f.rehearsal->keep(false, &lapOut, &pendingOut);
            const auto afterKeep = f.rehearsal->getStatus();

            ok = kept.ok && lapOut == 2 && ! pendingOut
                 && f.fake.stopCalls == 1
                 && afterKeep.state == State::finishing;

            f.tickFinishing(10);

            const auto status = f.rehearsal->getStatus();
            const bool finalised = status.state == State::idle
                                   && status.last.has_value()
                                   && status.last->reason == "keep"
                                   && status.last->keptLap == 2
                                   && status.last->tracksSelected == 2;
            const bool activeTakes = f.activeTakeIndex(*f.input) == 1
                                     && f.activeTakeIndex(*f.player1) == 1;
            const bool undoOk = f.edit.getUndoManager().getUndoDescription()
                                == "Keep Rehearsal Lap 2";
            const bool inputRestored = ! f.project.isTrackArmed(*f.input)
                                       && ! f.project.isTrackMonitoring(*f.input);
            const bool playerOff = ! f.project.isTrackArmed(*f.player1)
                                   && ! f.project.isTrackMonitoring(*f.player1);
            const bool playbackOk = nearly(beatOf(f.edit, f.edit.getTransport().getPosition()), 16.0)
                                    && f.fake.playCalls == 1;

            ok = ok && finalised && activeTakes && undoOk && inputRestored && playerOff
                 && playbackOk;
        }

        check("R1-3 Keep early in a lap keeps the lap before, stops and plays it back", ok);
    }

    // R1-4
    {
        RehearsalFixture f(session);
        bool ok = f.valid() && f.startVerse() && f.beginRehearsing() && f.driveToLap(2, 0.5);

        if (ok) {
            for (int lap = 0; lap < 2; ++lap) {
                f.addTake(*f.input, lap, false);
                f.addTake(*f.player1, lap, true);
            }

            int lapOut = -1;
            bool pendingOut = false;
            const auto keepResult = f.rehearsal->keep(false, &lapOut, &pendingOut);
            const auto pendingStatus = f.rehearsal->getStatus();

            const bool waited = keepResult.ok && lapOut == 0 && pendingOut
                                && pendingStatus.pendingKeep && f.fake.stopCalls == 0
                                && pendingStatus.state == State::rehearsing;

            f.tickAt(47.9);
            f.tickAt(16.1);

            const bool wrapped = f.fake.stopCalls == 1
                                 && f.rehearsal->getStatus().state == State::finishing;

            f.fake.recording = false;
            f.tickFinishing(10);

            const auto status = f.rehearsal->getStatus();
            ok = waited && wrapped && status.state == State::idle && status.last.has_value()
                 && status.last->reason == "keep" && status.last->keptLap == 2
                 && f.activeTakeIndex(*f.input) == 1 && f.activeTakeIndex(*f.player1) == 1;
        }

        check("R1-4 Keep mid-lap waits for the lap to end", ok);
    }

    // R1-5
    {
        RehearsalFixture f(session);
        bool ok = f.valid() && f.startVerse() && f.beginRehearsing() && f.driveToLap(2, 0.5);

        if (ok) {
            for (int lap = 0; lap < 2; ++lap) {
                f.addTake(*f.input, lap, false);
                f.addTake(*f.player1, lap, true);
            }

            int lapOut = -1;
            bool pendingOut = false;
            const auto first = f.rehearsal->keep(false, &lapOut, &pendingOut);
            const bool firstWaited = first.ok && pendingOut && f.fake.stopCalls == 0;

            lapOut = -1;
            pendingOut = true;
            const auto second = f.rehearsal->keep(false, &lapOut, &pendingOut);
            const bool secondKeptNow = second.ok && lapOut == 2 && ! pendingOut
                                       && f.fake.stopCalls == 1
                                       && f.rehearsal->getStatus().state == State::finishing;

            f.fake.recording = false;
            f.tickFinishing(10);

            const auto status = f.rehearsal->getStatus();
            ok = firstWaited && secondKeptNow && status.state == State::idle
                 && status.last.has_value() && status.last->reason == "keep"
                 && status.last->keptLap == 2
                 && f.activeTakeIndex(*f.input) == 1 && f.activeTakeIndex(*f.player1) == 1;
        }

        check("R1-5 a second Keep while waiting keeps the current lap at once", ok);
    }

    // R1-6
    {
        RehearsalFixture f(session);
        bool ok = f.valid() && f.startVerse() && f.beginRehearsing() && f.driveToLap(2, 0.6);

        if (ok) {
            for (int lap = 0; lap < 4; ++lap) {
                f.addTake(*f.input, lap, false);
                f.addTake(*f.player1, lap, true);
            }

            int lapOut = 0;
            bool pendingOut = true;
            const auto mark = f.rehearsal->keep(true, &lapOut, &pendingOut);
            const auto markedStatus = f.rehearsal->getStatus();
            const bool marked = mark.ok && lapOut == 2 && ! pendingOut
                                && markedStatus.markedLap == 2
                                && markedStatus.state == State::rehearsing
                                && f.fake.stopCalls == 0;

            f.tickAt(47.9);
            f.tickAt(16.1);
            f.tickAt(47.9);
            f.tickAt(16.1);
            const bool rolledOn = f.rehearsal->getStatus().lap == 4
                                  && f.fake.stopCalls == 0;

            f.stopRecordingThenTicks();

            const auto status = f.rehearsal->getStatus();
            const bool stoppedOk = status.state == State::idle && status.last.has_value()
                                   && status.last->reason == "stop" && status.last->keptLap == 2
                                   && status.last->tracksSelected == 2;
            const bool activeTakes = f.activeTakeIndex(*f.input) == 1
                                     && f.activeTakeIndex(*f.player1) == 1;
            const bool playerRestored = ! f.project.isTrackArmed(*f.player1)
                                        && f.project.isTrackMonitoring(*f.player1);
            const bool inputRestored = ! f.project.isTrackArmed(*f.input);
            const bool notPlayed = f.fake.playCalls == 0 && f.fake.stopCalls == 0;

            ok = marked && rolledOn && stoppedOk && activeTakes && playerRestored
                 && inputRestored && notPlayed;
        }

        check("R1-6 Mark keeps rolling; a plain stop selects the marked lap and restores the players",
              ok);
    }

    // R1-7
    {
        bool halfOk = false;
        {
            RehearsalFixture f(session);
            bool ok = f.valid() && f.startVerse() && f.beginRehearsing()
                      && f.driveToLap(3, 0.5);

            if (ok) {
                for (int lap = 0; lap < 3; ++lap) {
                    f.addTake(*f.input, lap, false);
                    f.addTake(*f.player1, lap, true);
                }

                f.stopRecordingThenTicks();
                const auto status = f.rehearsal->getStatus();
                halfOk = status.state == State::idle && status.last.has_value()
                         && status.last->reason == "stop" && status.last->keptLap == 2
                         && f.activeTakeIndex(*f.input) == 1
                         && f.activeTakeIndex(*f.player1) == 1;
            }
        }

        bool lateOk = false;
        {
            RehearsalFixture f(session);
            bool ok = f.valid() && f.startVerse() && f.beginRehearsing()
                      && f.driveToLap(3, 0.95);

            if (ok) {
                for (int lap = 0; lap < 3; ++lap) {
                    f.addTake(*f.input, lap, false);
                    f.addTake(*f.player1, lap, true);
                }

                f.stopRecordingThenTicks();
                const auto status = f.rehearsal->getStatus();
                lateOk = status.state == State::idle && status.last.has_value()
                         && status.last->reason == "stop" && status.last->keptLap == 3
                         && f.activeTakeIndex(*f.input) == 2
                         && f.activeTakeIndex(*f.player1) == 2;
            }
        }

        check("R1-7 a plain stop selects the last complete lap", halfOk && lateOk);
    }

    // R1-8
    {
        RehearsalFixture f(session);
        bool ok = f.valid();

        if (ok) {
            for (int lap = 0; lap < 2; ++lap) {
                f.addTake(*f.input, lap, false);
                f.addTake(*f.player1, lap, false);
            }

            ok = f.startVerse() && f.beginRehearsing() && f.driveToLap(2, 0.1);

            if (ok) {
                for (int lap = 0; lap < 3; ++lap) {
                    f.addTake(*f.input, lap, false);
                    f.addTake(*f.player1, lap, true);
                }

                int lapOut = -1;
                bool pendingOut = true;
                const auto kept = f.rehearsal->keep(false, &lapOut, &pendingOut);
                f.fake.recording = false;
                f.tickFinishing(10);

                const auto status = f.rehearsal->getStatus();
                ok = kept.ok && lapOut == 1 && ! pendingOut
                     && status.state == State::idle && status.last.has_value()
                     && status.last->keptLap == 1
                     && f.activeTakeIndex(*f.input) == 2
                     && f.activeTakeIndex(*f.player1) == 2;
            }
        }

        check("R1-8 takes after an existing folder map by the count before", ok);
    }

    // R1-8b: keys. A lap in which nothing was played has no take, so takes are found by lap.
    {
        RehearsalFixture f(session);
        auto* keys = f.project.addMidiTrack("Rehearsal Keys");
        RehearsalController::SpanRequest request;
        request.section = "Verse";
        request.preferredTrackIndex = te::getAudioTracks(f.edit).indexOf(keys);
        using Overlap = ProjectController::OverlapRecordingMode;
        const auto before = f.project.getOverlapMidiMode();
        f.project.setOverlapMidiMode(Overlap::merge);
        const bool merges = session.mergesMidiRecordings();
        const auto started = f.rehearsal->start(request);
        check("R1-8a while rehearsing every lap of keys is a take, also when recordings merge",
              merges && started.ok && ! session.mergesMidiRecordings());
        f.project.setOverlapMidiMode(before);
        bool ok = f.valid() && keys != nullptr && started.ok && f.beginRehearsing() && f.driveToLap(4, 0.1);
        int active = -1, takes = 0;

        if (ok) {
            // Laps 1, 3 and 4 hold notes.
            auto& tempo = f.edit.tempoSequence;
            auto clip = keys->insertMIDIClip("Keys", { tempo.toTime(te::BeatPosition::fromBeats(16.0)),
                                                       tempo.toTime(te::BeatPosition::fromBeats(48.0)) }, nullptr);
            auto& um = f.edit.getUndoManager();
            clip->getSequence().addNote(60, te::BeatPosition(), te::BeatDuration::fromBeats(1.0), 100, 0, &um);
            clip->getSequence().state.setProperty("kantusLap", 0, nullptr);

            for (const int lap : { 2, 3 }) {
                juce::MidiMessageSequence notes;
                notes.addEvent(juce::MidiMessage::noteOn(1, 60 + lap, (juce::uint8) 100),
                               clip->getPosition().getStart().inSeconds());
                notes.addEvent(juce::MidiMessage::noteOff(1, 60 + lap),
                               clip->getPosition().getStart().inSeconds() + 0.5);
                notes.updateMatchedPairs();
                clip->addTake(notes, te::MidiList::NoteAutomationType::none);
                auto list = clip->state.getChildWithName(te::IDs::TAKES);
                list.getChild(list.getNumChildren() - 1).setProperty("kantusLap", lap, nullptr);
            }

            ok = f.project.ingestRecordedClips(*keys, { clip.get() }, true, true);
            const auto kept = f.rehearsal->keep(false); // early in lap 4: lap 3
            f.fake.recording = false;
            f.tickFinishing(10);
            active = f.activeTakeIndex(*keys);

            if (const auto folder = f.project.getTakeFolder(*keys, f.project.findOverlappingTakeFolderId(*keys, 16.0, 48.0)))
                takes = static_cast<int>(folder->takes.size());

            ok = ok && kept.ok && f.rehearsal->getStatus().last->keptLap == 3 && takes == 3 && active == 1;
        }

        check("R1-8b a keys track rehearses, and Keep finds its lap among the laps with notes (take "
                  + juce::String(active + 1) + " of " + juce::String(takes) + started.message.fromFirstOccurrenceOf("Arm", true, false) + ")",
              ok);
    }

    // R1-8c: keys really recorded over four laps, the second and fourth in silence.
    {
        const auto laps = recordLapsWithKeys();
        check("R1-8c a recorded keys take knows its lap (" + laps + ")", laps == "0 2");
    }

    // R1-9
    {
        bool ok = true;

        // Keep when idle.
        {
            RehearsalFixture f(session);
            const auto before = f.snapshotText();
            int lap = -1;
            bool pending = true;
            const auto result = f.rehearsal->keep(false, &lap, &pending);
            ok = ok && f.valid() && ! result.ok && result.error == "not_rehearsing"
                 && result.message == "No rehearsal is running."
                 && lap == 0 && ! pending && f.snapshotText() == before;
        }

        // Unknown section.
        {
            RehearsalFixture f(session);
            const auto before = f.snapshotText();
            RehearsalController::SpanRequest request;
            request.section = "Chorus";
            request.preferredTrackIndex = f.inputIndex();
            const auto result = f.rehearsal->start(request);
            ok = ok && f.valid() && ! result.ok && result.error == "no_such_section"
                 && result.message == "No section matches 'Chorus'."
                 && f.snapshotText() == before;
        }

        // Too short explicit span.
        {
            RehearsalFixture f(session);
            const auto before = f.snapshotText();
            RehearsalController::SpanRequest request;
            request.startBeat = 16.0;
            request.endBeat = 16.5;
            request.preferredTrackIndex = f.inputIndex();
            const auto result = f.rehearsal->start(request);
            ok = ok && f.valid() && ! result.ok && result.error == "bad_range"
                 && result.message == "The span must be at least one beat long."
                 && f.snapshotText() == before;
        }

        // No input track.
        {
            RehearsalFixture f(session);
            const auto before = f.snapshotText();
            RehearsalController::SpanRequest request;
            request.section = "Verse";
            const auto result = f.rehearsal->start(request);
            ok = ok && f.valid() && ! result.ok && result.error == "no_input_track"
                 && result.message == "Arm or select the track you play on."
                 && f.snapshotText() == before;
        }

        // Bad trackIds values.
        {
            RehearsalFixture f(session);
            const auto before = f.snapshotText();
            RehearsalController::SpanRequest request;
            request.section = "Verse";
            request.trackIds.add("no-such-track");
            const auto missing = f.rehearsal->start(request);
            const bool missingOk = ! missing.ok && missing.error == "bad_value"
                                   && missing.message
                                          == "Track 'no-such-track' cannot be a rehearsal input.";

            request.trackIds.clear();
            request.trackIds.add(f.player1 != nullptr ? f.player1->itemID.toString() : juce::String());
            const auto player = f.rehearsal->start(request);
            const bool playerOk = ! player.ok && player.error == "bad_value"
                                  && player.message.startsWith("Track '")
                                  && player.message.endsWith("' cannot be a rehearsal input.");

            ok = ok && f.valid() && missingOk && playerOk && f.snapshotText() == before;
        }

        // Recording already running.
        {
            RehearsalFixture f(session);
            f.fake.recording = true;
            const auto before = f.snapshotText();
            RehearsalController::SpanRequest request;
            request.section = "Verse";
            request.preferredTrackIndex = f.inputIndex();
            const auto result = f.rehearsal->start(request);
            ok = ok && f.valid() && ! result.ok && result.error == "recording"
                 && result.message == "Stop recording first."
                 && f.fake.startCalls == 0 && f.snapshotText() == before;
            f.fake.recording = false;
        }

        // Busy while a rehearsal is running.
        {
            RehearsalFixture f(session);
            const bool started = f.valid() && f.startVerse() && f.beginRehearsing();
            const auto before = f.snapshotText();
            RehearsalController::SpanRequest request;
            request.section = "Intro";
            request.preferredTrackIndex = f.inputIndex();
            const auto result = f.rehearsal->start(request);
            ok = ok && started && ! result.ok && result.error == "busy"
                 && result.message == "A rehearsal is already running."
                 && f.fake.startCalls == 1 && f.snapshotText() == before;
        }

        // Keep during starting.
        {
            RehearsalFixture f(session);
            const bool started = f.valid() && f.startVerse();
            const auto before = f.snapshotText();
            int lap = -1;
            bool pending = true;
            const auto result = f.rehearsal->keep(false, &lap, &pending);
            ok = ok && started && ! result.ok && result.error == "not_rehearsing"
                 && result.message == "The rehearsal has not reached its first lap yet."
                 && lap == 0 && ! pending && f.snapshotText() == before;
        }

        // No span at all.
        {
            RehearsalFixture f(session, false);
            const auto before = f.snapshotText();
            RehearsalController::SpanRequest request;
            request.preferredTrackIndex = f.inputIndex();
            const auto result = f.rehearsal->start(request);
            ok = ok && f.valid() && ! result.ok && result.error == "no_span"
                 && result.message == "Pick a section or set a cycle range first."
                 && f.snapshotText() == before;
        }

        check("R1-9 start and keep refuse what they cannot do", ok);
    }

    // R1-9b with nothing picked: the section under the playhead, else the next one, else the last
    {
        juce::StringArray wrong;
        const auto tryAt = [&](double playheadBeat, double startBeat, double endBeat) {
            RehearsalFixture f(session, false);
            MarkerController::add(f.edit, "Verse", 4.0, 8.0);
            MarkerController::add(f.edit, "Chorus", 16.0, 8.0);
            f.edit.getTransport().setPosition(f.edit.tempoSequence.toTime(te::BeatPosition::fromBeats(playheadBeat)));
            RehearsalController::SpanRequest request;
            request.preferredTrackIndex = f.inputIndex();
            const auto result = f.rehearsal->start(request);
            const auto status = f.rehearsal->getStatus();
            if (! result.ok || std::abs(status.startBeat - startBeat) > 1.0e-3 || std::abs(status.endBeat - endBeat) > 1.0e-3)
                wrong.add("at " + juce::String(playheadBeat) + ": " + juce::String(status.startBeat) + " to " + juce::String(status.endBeat));
        };
        tryAt(0.0, 4.0, 16.0);
        tryAt(5.0, 4.0, 16.0);
        tryAt(16.0, 16.0, 24.0);
        tryAt(60.0, 16.0, 24.0);
        session.getEdit().getTransport().setPosition(te::TimePosition());
        check("R1-9b the loop takes the section at the playhead or the next one" + (wrong.isEmpty() ? juce::String() : " (" + wrong.joinIntoString("; ") + ")"),
              wrong.isEmpty());
    }

    // R1-10
    {
        RehearsalFixture f(session);
        bool ok = f.valid();

        if (ok) {
            CommandService service(session);

            const auto idleResult = service.execute("rehearse.status", makeObject());
            const auto idleStatus = f.rehearsal->getStatus();
            const bool idleOk = idleResult.status == "runtime"
                                && idleResult.stateClass == "runtime"
                                && stringProperty(idleResult.readback, "state") == "idle"
                                && intProperty(idleResult.readback, "lap") == idleStatus.lap
                                && nearly(numberProperty(idleResult.readback, "startBeat"),
                                          idleStatus.startBeat);

            juce::Array<juce::var> trackIds;
            if (f.input != nullptr)
                trackIds.add(f.input->itemID.toString());

            const auto startResult = service.execute(
                "rehearse.start",
                makeArgsObject({ { "section", juce::var("Verse") },
                                 { "trackIds", juce::var(trackIds) } }));
            const auto startedStatus = f.rehearsal->getStatus();

            const bool startOk = startResult.status == "runtime"
                                 && startResult.stateClass == "runtime"
                                 && stringProperty(startResult.readback, "state") == "starting"
                                 && nearly(numberProperty(startResult.readback, "startBeat"), 16.0)
                                 && nearly(numberProperty(startResult.readback, "endBeat"), 48.0)
                                 && intProperty(startResult.readback, "lap") == 0
                                 && arrayContainsString(property(startResult.readback, "inputTrackIds"),
                                                        f.input->itemID.toString())
                                 && arrayContainsString(property(startResult.readback, "playerTrackIds"),
                                                        f.player1->itemID.toString())
                                 && startedStatus.state == State::starting
                                 && f.fake.startCalls == 1;

            f.beginRehearsing();
            f.driveToLap(2, 0.1);
            for (int lap = 0; lap < 3; ++lap) {
                f.addTake(*f.input, lap, false);
                f.addTake(*f.player1, lap, true);
            }

            const auto keepResult = service.execute(
                "rehearse.keep", makeArgsObject({ { "keepRolling", juce::var(false) } }));
            const auto keptStatus = f.rehearsal->getStatus();
            const bool keepOk = keepResult.status == "runtime"
                                && keepResult.stateClass == "runtime"
                                && stringProperty(keepResult.readback, "state") == "finishing"
                                && intProperty(keepResult.readback, "lap") == 1
                                && ! boolProperty(keepResult.readback, "pending")
                                && nearly(numberProperty(keepResult.readback, "startBeat"),
                                          keptStatus.startBeat)
                                && f.fake.stopCalls == 1;

            f.fake.recording = false;
            f.tickFinishing(10);

            const auto finalResult = service.execute("rehearse.status", makeObject());
            const auto finalStatus = f.rehearsal->getStatus();
            const auto last = property(finalResult.readback, "last");
            const bool finalOk = finalResult.status == "runtime"
                                 && stringProperty(finalResult.readback, "state") == "idle"
                                 && stringProperty(last, "reason") == "keep"
                                 && intProperty(last, "keptLap") == 1
                                 && intProperty(last, "tracksSelected") == 2
                                 && finalStatus.last.has_value()
                                 && finalStatus.last->keptLap == 1
                                 && intProperty(last, "laps") == finalStatus.last->laps;

            const auto rejected = service.execute("rehearse.keep", makeObject());
            const bool rejectedOk = rejected.status == "rejected"
                                    && rejected.errorCode == "rejected.not_rehearsing"
                                    && rejected.errorMessage == "No rehearsal is running.";

            const auto* tool = mcp::findTool("kantus.rehearse");
            const bool toolOk = tool != nullptr
                                && tool->name == "kantus.rehearse"
                                && tool->title == "Rehearse"
                                && tool->ops.size() == 3
                                && tool->ops.contains("rehearse.start")
                                && tool->ops.contains("rehearse.keep")
                                && tool->ops.contains("rehearse.status");

            const auto& specs = CommandService::specs();
            auto findSpec = [&specs](const char* id) -> const CommandSpec* {
                for (const auto& spec : specs)
                    if (spec.id == id)
                        return &spec;
                return nullptr;
            };
            const auto* startSpec = findSpec("rehearse.start");
            const auto* keepSpec = findSpec("rehearse.keep");
            const auto* statusSpec = findSpec("rehearse.status");
            const bool specsOk = startSpec != nullptr && startSpec->label == "Start Rehearsal"
                                 && startSpec->safetyClass == "runtime"
                                 && startSpec->stateClass == "runtime"
                                 && keepSpec != nullptr && keepSpec->label == "Keep Rehearsal Lap"
                                 && keepSpec->safetyClass == "runtime"
                                 && keepSpec->stateClass == "runtime"
                                 && statusSpec != nullptr && statusSpec->label == "Rehearsal Status"
                                 && statusSpec->safetyClass == "read"
                                 && statusSpec->stateClass == "runtime";

            ok = idleOk && startOk && keepOk && finalOk && rejectedOk && toolOk && specsOk;
        }

        check("R1-10 the rehearse commands and the MCP tool", ok);
    }

    // R2-1
    {
        RehearsalFixture f(session);
        bool ok = f.valid();

        if (ok) {
            MainComponent mainView(session);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);
            mainView.selectTrackForTest(f.inputIndex());

            auto* arrange = mainView.getArrangeViewForTest();
            ok = arrange != nullptr;

            if (ok) {
                arrange->setSelectedSectionIdForTest(f.verseId);
                const bool handled = mainView.keyPressed(shiftLKey());
                const auto status = f.rehearsal->getStatus();
                ok = handled && status.state == State::starting
                     && nearly(status.startBeat, 16.0) && nearly(status.endBeat, 48.0)
                     && f.fake.startCalls == 1;
            }

            if (ok)
                ok = f.beginRehearsing();

            if (ok) {
                session.setPositionBeats(20.0);
                const bool stopped = mainView.keyPressed(shiftLKey());
                ok = stopped
                     && nearly(beatOf(f.edit, f.edit.getTransport().getPosition()), 0.0);

                if (ok) {
                    f.fake.recording = false;
                    f.rehearsal->tick();
                    ok = f.rehearsal->getStatus().state == State::finishing;
                }
            }
        }

        check("R2-1 Shift+L rehearses the selected section; Shift+L again stops", ok);
    }

    // R2-2
    {
        bool ok = true;

        {
            RehearsalFixture f(session);
            ok = f.valid() && f.startVerse() && f.beginRehearsing() && f.driveToLap(2, 0.5);

            if (ok) {
                MainComponent mainView(session);
                mainView.setHeadlessDialogMode(true);
                mainView.setSize(1600, 1000);
                mainView.selectTrackForTest(te::getAudioTracks(f.edit).indexOf(f.player1));

                const auto foldersBefore = f.project.getTakeFolders(*f.player1);
                const bool handled = mainView.keyPressed(shiftRKey());
                const auto status = f.rehearsal->getStatus();
                ok = handled && status.state == State::rehearsing && status.pendingKeep
                     && f.fake.stopCalls == 0
                     && f.project.getTakeFolders(*f.player1).size() == foldersBefore.size()
                     && mainView.getNoticeTextForTest()
                            == "Keeping this lap when it ends. Press Shift+R again to keep it now.";
            }
        }

        {
            RehearsalFixture f(session);
            ok = ok && f.valid();

            if (ok) {
                MainComponent mainView(session);
                mainView.setHeadlessDialogMode(true);
                mainView.setSize(1600, 1000);
                mainView.selectTrackForTest(te::getAudioTracks(f.edit).indexOf(f.player1));

                const bool handled = mainView.keyPressed(shiftRKey());
                ok = handled && mainView.getNoticeTextForTest() == "Nothing played yet.";
            }
        }

        check("R2-2 Shift+R keeps during a rehearsal even with a player selected", ok);
    }

    // R2-3
    {
        RehearsalFixture f(session);
        bool ok = f.valid() && f.startVerse() && f.beginRehearsing() && f.driveToLap(2, 0.5);

        if (ok) {
            MainComponent mainView(session);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);

            const bool handled = mainView.keyPressed(altShiftRKey());
            const auto status = f.rehearsal->getStatus();
            ok = handled && status.state == State::rehearsing && status.markedLap == 2
                 && f.fake.stopCalls == 0
                 && mainView.getNoticeTextForTest()
                        == "Marked lap 2. Play on. When you stop, this lap is the take.";
        }

        check("R2-3 Alt+Shift+R marks the lap", ok);
    }

    // R2-4
    {
        RehearsalFixture f(session);
        bool ok = f.valid();

        if (ok) {
            MainComponent mainView(session);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);
            mainView.selectTrackForTest(f.inputIndex());
            const auto dot = middleDotText();

            ok = f.startVerse();

            if (ok) {
                mainView.runRehearsalStripTickForTest();
                ok = mainView.getNoticeTextForTest() == "Counting in.";
            }

            if (ok) {
                f.fake.recording = true;
                f.fake.position = 16.0;
                f.rehearsal->tick();
                mainView.runRehearsalStripTickForTest();
                ok = mainView.getNoticeTextForTest() == "Rehearsing Verse. Count-in.";
            }

            if (ok) {
                ok = f.driveToLap(3, 0.5);
                mainView.runRehearsalStripTickForTest();
                ok = ok
                     && mainView.getNoticeTextForTest()
                            == "Rehearsing Verse" + dot + "lap 3" + dot
                               + "Shift+R keeps, Alt+Shift+R marks";
            }

            if (ok) {
                f.tickAt(16.0 + 32.0 * 0.1);
                int lap = 0;
                const auto marked = f.rehearsal->keep(true, &lap);
                mainView.runRehearsalStripTickForTest();
                ok = marked.ok && lap == 2
                     && f.rehearsal->getStatus().markedLap == 2
                     && mainView.getNoticeTextForTest()
                            == "Rehearsing Verse" + dot + "lap 3" + dot
                               + "Shift+R keeps, Alt+Shift+R marks" + dot + "lap 2 marked";
            }

            if (ok) {
                f.tickAt(16.0 + 32.0 * 0.5);
                const bool handled = mainView.keyPressed(shiftRKey());
                mainView.runRehearsalStripTickForTest();
                ok = handled && f.rehearsal->getStatus().pendingKeep
                     && mainView.getNoticeTextForTest()
                            == "Rehearsing Verse" + dot + "keeping lap 3 when it ends";
            }

            if (ok) {
                f.tickAt(47.9);
                f.tickAt(16.1);
                ok = f.rehearsal->getStatus().state == State::finishing;
                mainView.runRehearsalStripTickForTest();
                ok = ok && mainView.getNoticeTextForTest() == "Keeping the take.";
                f.tickFinishing(10);
                mainView.runRehearsalStripTickForTest();
                const auto status = f.rehearsal->getStatus();
                ok = ok && status.state == State::idle && status.last.has_value()
                     && status.last->reason == "keep"
                     && status.last->keptLap == 3 && status.last->laps == 4
                     && mainView.getNoticeTextForTest() == "Kept lap 3 of 4. Playing it back.";
            }

            if (ok) {
                ok = f.startVerse() && f.beginRehearsing() && f.driveToLap(3, 0.1);

                if (ok) {
                    const bool handled = mainView.keyPressed(shiftRKey());
                    mainView.runRehearsalStripTickForTest();
                    ok = handled
                         && f.rehearsal->getStatus().state == State::finishing
                         && mainView.getNoticeTextForTest() == "Keeping the take.";
                }

                if (ok) {
                    f.tickFinishing(10);
                    mainView.runRehearsalStripTickForTest();
                    const auto status = f.rehearsal->getStatus();
                    ok = status.state == State::idle && status.last.has_value()
                         && status.last->reason == "keep"
                         && status.last->keptLap == 2 && status.last->laps == 3
                         && mainView.getNoticeTextForTest()
                                == "Kept lap 2 of 3. Playing it back.";
                }
            }
        }

        check("R2-4 the strip follows the rehearsal", ok);
    }

    // R2-5
    {
        RehearsalFixture f(session);
        bool ok = f.valid();

        if (ok) {
            MainComponent mainView(session);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);
            mainView.selectTrackForTest(f.inputIndex());

            auto* arrange = mainView.getArrangeViewForTest();
            ok = arrange != nullptr;

            if (ok) {
                const auto menu = arrange->buildArrangementSectionMenuForTest(f.verseId);
                bool found = false;
                int rehearseItemId = 0;
                juce::PopupMenu::MenuItemIterator it(menu);

                while (it.next()) {
                    const auto& item = it.getItem();
                    if (item.text == "Rehearse Section") {
                        found = true;
                        rehearseItemId = item.itemID;
                    }
                }

                ok = found && rehearseItemId == 5;

                if (ok) {
                    arrange->handleArrangementSectionMenuResultForTest(f.verseId, rehearseItemId);
                    const auto status = f.rehearsal->getStatus();
                    ok = status.state == State::starting
                         && nearly(status.startBeat, 16.0)
                         && nearly(status.endBeat, 48.0)
                         && f.fake.startCalls == 1;
                }
            }
        }

        check("R2-5 the section menu rehearses that section", ok);
    }

    // R2-6
    {
        MainComponent mainView(session);
        mainView.setHeadlessDialogMode(true);
        const auto& registry = mainView.getCommandRegistry();
        const auto* rehearse = registry.find("kantus.record.rehearse");
        const auto* mark = registry.find("kantus.record.markRehearsalLap");

        auto hasShortcut = [](const commands::CommandSpec* spec, int keyCode, bool alt, bool shift) {
            if (spec == nullptr || spec->shortcuts.size() != 1)
                return false;

            const auto& shortcut = spec->shortcuts.front();
            const auto mods = shortcut.getModifiers();
            return shortcut.getKeyCode() == keyCode
                   && mods.isShiftDown() == shift
                   && mods.isAltDown() == alt
                   && !mods.isCtrlDown() && !mods.isCommandDown();
        };

        bool noClashes = true;
        for (const auto& spec : registry.all()) {
            for (const auto& shortcut : spec.shortcuts) {
                for (const auto& other : registry.all()) {
                    if (other.id == spec.id)
                        continue;
                    for (const auto& otherShortcut : other.shortcuts)
                        if (shortcut == otherShortcut)
                            noClashes = false;
                }
            }
        }

        const auto menuIds = menus::menuCommandIds();
        auto inMenu = [&menuIds](const char* id) {
            return std::find(menuIds.begin(), menuIds.end(), juce::String(id)) != menuIds.end();
        };

        const bool specsOk = rehearse != nullptr && mark != nullptr
            && rehearse->label == "Rehearse the Cycle" && rehearse->category == "Magenta"
            && mark->label == "Mark This Lap" && mark->category == "Magenta"
            && hasShortcut(rehearse, 'L', false, true)
            && hasShortcut(mark, 'R', true, true);
        const bool menuOk = inMenu("kantus.record.rehearse")
                            && inMenu("kantus.record.markRehearsalLap");

        check("R2-6 the commands are catalogued and in the Record menu",
              specsOk && noClashes && menuOk);
    }

    // Leave the session clean for the suites that follow.
    session.getProjectController().resetToEmptyProject(session.getPluginHostManager());
}

} // namespace kantus::tests
