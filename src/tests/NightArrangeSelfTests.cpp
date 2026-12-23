#include "tests/NightArrangeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/ProjectController.h"
#include "engine/RegionController.h"
#include "engine/TempoMapController.h"
#include "engine/TrackStacks.h"
#include "ui/ListEditorModel.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/tokens/norma_core.hpp"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/AudioTrackEditorView.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kBeatTolerance = 1.0e-3;

bool nearBeat(double a, double b) noexcept
{
    return std::abs(a - b) <= kBeatTolerance;
}

juce::MouseEvent makeMouseEvent(juce::Component& target,
                                juce::Point<int> pos,
                                juce::Point<int> downPos,
                                juce::ModifierKeys mods = {})
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos.toFloat(), mods,
                            1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &target, &target, now,
                            downPos.toFloat(), now, 1, false);
}

te::MidiClip* addMidiClip(te::Edit& edit, te::AudioTrack& track,
                          double startBeat, double lengthBeats, bool withNote = true)
{
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));
    auto clip = track.insertMIDIClip("Night Clip", { start, end }, nullptr);

    if (clip == nullptr)
        return nullptr;

    if (withNote)
        clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                    te::BeatDuration::fromBeats(0.25), 100, 0, nullptr);

    return clip.get();
}

bool writeToneWav(const juce::File& file, double sampleRate, int seconds)
{
    const int blockSamples = static_cast<int>(sampleRate);
    juce::AudioBuffer<float> buffer(1, blockSamples);
    buffer.clear();

    for (int i = 0; i < blockSamples; ++i)
        buffer.setSample(0, i, static_cast<float>(
            0.20 * std::sin(2.0 * juce::MathConstants<double>::pi
                            * 220.0 * static_cast<double>(i) / sampleRate)));

    file.deleteFile();
    auto stream = file.createOutputStream();
    if (stream == nullptr || ! stream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> output(std::move(stream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(output,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(sampleRate)
                                          .withNumChannels(1)
                                          .withBitsPerSample(16));
    if (writer == nullptr)
        return false;

    for (int second = 0; second < seconds; ++second)
        if (! writer->writeFromAudioSampleBuffer(buffer, 0, blockSamples))
            return false;

    return true;
}

/** A recording of one level, a second for each two beats at 120. */
te::WaveAudioClip* addLevel(te::AudioTrack& track, const juce::File& folder, const juce::String& name,
                            double startBeat, double beats, float level)
{
    auto& edit = track.edit;
    const auto file = folder.getChildFile(name + ".wav");
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + beats));
    juce::AudioBuffer<float> audio(1, static_cast<int>(std::lround((end - start).inSeconds() * 48000.0)));
    juce::FloatVectorOperations::fill(audio.getWritePointer(0), level, audio.getNumSamples());

    juce::WavAudioFormat wav;
    file.deleteFile();
    std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());
    if (auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions().withSampleRate(48000.0)
                                                      .withNumChannels(1).withBitsPerSample(24)))
        writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples());

    return dynamic_cast<te::WaveAudioClip*>(track.insertWaveClip(name, file, te::ClipPosition { { start, end }, {} }, false).get());
}

void testJoinAndLoop(AudioSession& session, const std::function<void(const juce::String&, bool)>& check)
{
    const juce::TemporaryFile place;
    const auto folder = place.getFile();
    folder.createDirectory();

    const auto endOf = [](const te::Clip& clip) { return clip.getStartBeat().inBeats() + clip.getLengthInBeats().inBeats(); };

    // Two recordings with a gap become one file that sounds the same, whatever the track does to it.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        auto* track = controller.addAudioTrack("Voice");
        auto* first = addLevel(*track, folder, "One", 0.0, 4.0, 0.5f);
        auto* second = addLevel(*track, folder, "Two", 6.0, 4.0, 0.5f);
        second->setGainDB(-6.0206f);
        controller.setTrackVolumeNormalized(*track, 0.2f);
        edit->getUndoManager().clearUndoHistory();

        const auto joined = controller.joinClips({ second, first });
        auto* one = joined.regions.empty() ? nullptr : dynamic_cast<te::WaveAudioClip*>(te::findClipForID(*edit, joined.regions.front()));
        bool sounds = false;
        int channels = 0;

        if (one != nullptr) {
            const te::AudioFile file(session.getEngine(), one->getOriginalFile());
            channels = file.getNumChannels();
            std::unique_ptr<juce::AudioFormatReader> reader(file.getFormat() != nullptr
                ? file.getFormat()->createReaderFor(one->getOriginalFile().createInputStream().release(), true) : nullptr);
            if (reader != nullptr) {
                const auto at = [&reader](double seconds) {
                    juce::AudioBuffer<float> sample(static_cast<int>(reader->numChannels), 1);
                    reader->read(&sample, 0, 1, static_cast<juce::int64>(seconds * reader->sampleRate), true, true);
                    return sample.getSample(0, 0);
                };
                sounds = std::abs(at(1.0) - 0.5f) < 0.01f && std::abs(at(2.5)) < 0.001f && std::abs(at(4.0) - 0.25f) < 0.01f
                         && std::abs(reader->lengthInSamples / reader->sampleRate - 5.0) < 0.01;
            }
        }

        check("Join makes one recording of two, with their gain and the gap between them", one != nullptr && sounds
              && track->getClips().size() == 1 && one->getName() == "One" && nearBeat(one->getStartBeat().inBeats(), 0.0)
              && nearBeat(endOf(*one), 10.0));
        check("Join keeps a mono recording mono (" + juce::String(channels) + ")", channels == 1);

        const auto undoName = edit->getUndoManager().getUndoDescription();
        controller.undo();
        const bool back = track->getClips().size() == 2;
        controller.redo();
        check("Join is one step to undo", undoName == "Join Regions" && back && track->getClips().size() == 1);
    }

    // What stands in the way is said, and nothing changes.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        auto* track = controller.addAudioTrack("Voice");
        auto* other = controller.addAudioTrack("Guitar");
        auto* first = addLevel(*track, folder, "Three", 0.0, 4.0, 0.5f);
        auto* second = addLevel(*track, folder, "Four", 4.0, 4.0, 0.5f);
        auto* apart = addLevel(*other, folder, "Five", 0.0, 4.0, 0.5f);

        const bool twoTracks = controller.joinClips({ first, apart }).problem == "Select two or more regions of one track to join them.";
        second->setMuted(true);
        const bool muted = controller.joinClips({ first, second }).problem == "Four is muted. Unmute it first, or leave it out.";
        second->setMuted(false);
        AutomationController::setRegionPoints(*second, "volume", { { 0.0, 0.2f, 0.0f }, { 2.0, 0.6f, 0.0f } }, "Set Region Automation");
        const bool curved = controller.joinClips({ first, second }).problem == "Four has a volume curve of its own, which joining would lose.";
        AutomationController::setRegionPoints(*second, "volume", {}, "Clear Region Automation");
        track->setMute(true);
        juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
        const bool silent = controller.joinClips({ first, second }).problem.startsWith("Voice is silent now.");
        check("Join says why it can't: one region a track, a muted one, a curve of its own, a silent track",
              twoTracks && muted && curved && silent && track->getClips().size() == 2);
    }

    // Notes are joined as they play: a loop's rounds, a transposed region.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        auto* track = controller.addMidiTrack("Keys");
        auto* loop = addMidiClip(*edit, *track, 0.0, 4.0, false);
        loop->getSequence().addNote(60, te::BeatPosition::fromBeats(1.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
        auto* higher = addMidiClip(*edit, *track, 12.0, 4.0, false);
        higher->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(8.0), 100, 0, nullptr);
        RegionController::setTranspose({ higher }, 12);
        const bool looped = RegionController::setLoop(*loop, true).ok && nearBeat(endOf(*loop), 12.0);

        const auto joined = controller.joinClips({ loop, higher });
        auto* one = joined.regions.empty() ? nullptr : dynamic_cast<te::MidiClip*>(te::findClipForID(*edit, joined.regions.front()));
        juce::StringArray notes;
        if (one != nullptr)
            for (auto* note : one->getSequence().getNotes())
                notes.add(juce::String(note->getNoteNumber()) + "@" + juce::String(note->getStartBeat().inBeats(), 1)
                          + "+" + juce::String(note->getLengthBeats().inBeats(), 1));
        check("Join keeps a loop's rounds and what the region's own settings do (" + notes.joinIntoString(" ") + ")",
              looped && notes.joinIntoString(" ") == "60@1.0+1.0 60@5.0+1.0 60@9.0+1.0 72@12.0+4.0");
    }

    // A loop runs to the next region, else to the end of the song, else a second round.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        auto* voice = controller.addAudioTrack("Voice");
        auto* guitar = controller.addAudioTrack("Guitar");
        auto* a = addLevel(*voice, folder, "A", 0.0, 4.0, 0.5f);
        auto* b = addLevel(*voice, folder, "B", 4.0, 4.0, 0.5f);
        auto* c = addLevel(*voice, folder, "C", 14.0, 4.0, 0.5f);

        const auto none = RegionController::setLoop(*a, true);
        check("A loop with another region right after it has no room, and says so",
              ! none.ok && none.message == "A has no room to loop: another region follows at once." && ! a->isLooping());

        const auto some = RegionController::setLoop({ a, b, c }, true);
        check("Loops stop at the next region, and the last one plays a second round",
              some.ok && some.message.contains("Join them first") && ! a->isLooping()
                  && nearBeat(endOf(*b), 14.0) && nearBeat(endOf(*c), 22.0));

        RegionController::setLoop({ b, c }, false);
        check("Switched off, one round is left", nearBeat(endOf(*b), 8.0) && nearBeat(endOf(*c), 18.0));

        auto* d = addLevel(*guitar, folder, "D", 0.0, 4.0, 0.5f);
        RegionController::setLoop(*d, true);
        check("With nothing after it a loop runs to the end of the song", nearBeat(endOf(*d), 18.0));
    }

    // Notes keep their beats when they go to where the song is slower; a trimmed region too.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        TempoMapController tempo(*edit);
        tempo.setTempoAtBeat(0.0, 120.0);
        tempo.setTempoAtBeat(8.0, 60.0);
        auto* track = controller.addMidiTrack("Keys");
        auto* clip = addMidiClip(*edit, *track, 0.0, 8.0, false);
        clip->getSequence().addNote(64, te::BeatPosition::fromBeats(7.0), te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
        clip->setStart(edit->tempoSequence.toTime(te::BeatPosition::fromBeats(2.0)), true, false); // two beats off its front

        const auto place = [&](te::Clip* region) {
            auto* midi = dynamic_cast<te::MidiClip*>(region);
            if (midi == nullptr || midi->getSequence().getNumNotes() == 0)
                return juce::String("none");
            return juce::String(midi->getStartBeat().inBeats(), 2) + "+" + juce::String(midi->getLengthInBeats().inBeats(), 2) + " note "
                   + juce::String(midi->getContentStartBeat().inBeats() + midi->getSequence().getNote(0)->getStartBeat().inBeats(), 2);
        };
        const auto pasted = [&] {
            controller.copyClips({ clip });
            const auto ids = controller.pasteClipsAtPlayhead(*track, 10.0);
            return place(ids.empty() ? nullptr : te::findClipForID(*edit, ids.front()));
        }();
        const auto repeated = [&] {
            const auto ids = controller.repeatClips({ clip });
            return place(ids.empty() ? nullptr : te::findClipForID(*edit, ids.front()));
        }();
        const auto before = place(clip);
        controller.moveClipByPolicy(*clip, 20.0);
        const auto moved = place(clip);
        controller.nudgeClips({ clip }, -18.0);
        check("Regions keep their beats across a tempo change (" + before + ", " + pasted + ", " + repeated + ", " + moved + ")",
              before == "2.00+6.00 note 7.00" && pasted == "10.00+6.00 note 15.00" && repeated == "8.00+6.00 note 13.00"
                  && moved == "20.00+6.00 note 25.00" && place(clip) == before);

        // What is heard follows the same rule as what is drawn: cut after the tempo change, the second half plays on.
        auto* whole = addMidiClip(*edit, *track, 40.0, 12.0, false);
        tempo.setTempoAtBeat(44.0, 180.0);
        auto* rest = dynamic_cast<te::MidiClip*>(track->splitClip(*whole, edit->tempoSequence.toTime(te::BeatPosition::fromBeats(48.0))));
        const double skipped = rest != nullptr ? rest->getOffsetInBeats().inBeats() : -1.0;
        const double drawn = rest != nullptr ? rest->getContentStartBeat().inBeats() : -1.0;
        check("A region cut after a tempo change plays what it shows (skips " + juce::String(skipped, 2) + ", starts at " + juce::String(drawn, 2) + ")",
              std::abs(skipped - 8.0) < 0.001 && std::abs(drawn - 40.0) < 0.001);
    }

    // Regions with a gap keep their place in the bar from a bar line on, and start at the playhead elsewhere.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        auto* track = controller.addMidiTrack("Keys");
        auto* a = addMidiClip(*edit, *track, 3.0, 1.0);
        auto* b = addMidiClip(*edit, *track, 4.0, 4.0);
        controller.copyClips({ a, b });
        const auto startOf = [&](const std::vector<te::EditItemID>& ids) {
            auto* clip = ids.empty() ? nullptr : te::findClipForID(*edit, ids.front());
            return clip != nullptr ? clip->getStartBeat().inBeats() : -1.0;
        };
        const double atBar = startOf(controller.pasteClipsAtPlayhead(*track, 16.0));
        const double inBar = startOf(controller.pasteClipsAtPlayhead(*track, 33.5));
        check("Paste keeps the pickup before the bar line, or starts at a playhead inside a bar",
              nearBeat(atBar, 19.0) && nearBeat(inBar, 33.5));
    }

    folder.deleteRecursively();
}

} // namespace

void runNightArrangeSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    testJoinAndLoop(session, check);

    // U2-01: Escape rolls back a live clip move and leaves no undo or redo step.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        auto* track = controller.addMidiTrack("Night move");
        auto* clip = track != nullptr ? addMidiClip(*edit, *track, 0.0, 4.0) : nullptr;

        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1024, 680);
        view.setPrimaryTool(ArrangeTool::pointer);
        view.setSnapDivision(SnapDivision::beat, true);
        view.refreshFromEdit();
        edit->getUndoManager().clearUndoHistory();

        bool ok = false;
        if (clip != nullptr && track != nullptr) {
            const int trackIndex = te::getAudioTracks(*edit).indexOf(track);
            const auto bounds = view.getClipBoundsInCanvas(*clip, trackIndex);
            const auto start = bounds.getCentre();
            const auto end1 = start + juce::Point<int>(30, 0);
            const auto end2 = start + juce::Point<int>(60, 0);

            view.mouseDown(makeMouseEvent(view, start, start));
            view.mouseDrag(makeMouseEvent(view, end1, start));
            view.mouseDrag(makeMouseEvent(view, end2, start));
            const bool moved = ! nearBeat(clip->getStartBeat().inBeats(), 0.0);

            const bool escaped = view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
            const auto& undoManager = edit->getUndoManager();
            ok = moved && escaped && nearBeat(clip->getStartBeat().inBeats(), 0.0)
                 && undoManager.getUndoDescriptions().isEmpty()
                 && undoManager.getRedoDescriptions().isEmpty();
        }

        check("U2-01 Escape during a clip move restores the clip and leaves no undo or redo entry",
              ok);
    }

    // U2-01: Escape also rolls back a live cycle range drag.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        auto& transport = edit->getTransport();
        const auto loopStart = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
        const auto loopEnd = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(8.0));
        transport.setLoopRange({ loopStart, loopEnd });
        transport.looping = true;

        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1024, 680);
        view.setSnapDivision(SnapDivision::beat, true);
        view.refreshFromEdit();

        const auto strip = view.getCycleStripBounds();
        const auto timeline = view.getTimelineCanvasBounds();
        const juce::Point<int> start(timeline.getX() + 6 * 24, strip.getCentreY());
        const juce::Point<int> end(start.x + 24, start.y);

        view.mouseDown(makeMouseEvent(view, start, start));
        view.mouseDrag(makeMouseEvent(view, end, start));
        const auto draggedRange = transport.getLoopRange();
        const double draggedStart = edit->tempoSequence.toBeats(draggedRange.getStart()).inBeats();
        const bool moved = std::abs(draggedStart - 6.0) > 0.1;

        const bool escaped = view.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
        const auto restoredRange = transport.getLoopRange();
        const double restoredStart = edit->tempoSequence.toBeats(restoredRange.getStart()).inBeats();
        const double restoredEnd = edit->tempoSequence.toBeats(restoredRange.getEnd()).inBeats();
        const bool ok = moved && escaped && nearBeat(restoredStart, 4.0)
                        && nearBeat(restoredEnd, 8.0) && transport.looping.get();

        check("U2-01 Escape during a cycle range drag restores the cycle range", ok);
    }

    // U2-05: a MIDI summing stack conductor's clip can be selected and edited.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        auto* first = controller.addMidiTrack("Night MIDI One");
        auto* second = controller.addMidiTrack("Night MIDI Two");
        juce::Array<te::Track*> members;
        if (first != nullptr)
            members.add(first);
        if (second != nullptr)
            members.add(second);
        auto* stack = members.isEmpty()
                          ? nullptr
                          : TrackStacks::createStack(*edit, members, TrackStacks::Kind::midiSumming,
                                                     "Night MIDI Stack");
        auto* conductor = stack != nullptr ? TrackStacks::findConductor(*stack) : nullptr;
        auto* clip = conductor != nullptr ? addMidiClip(*edit, *conductor, 0.0, 4.0) : nullptr;

        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1400, 800);
        view.refreshFromEdit();

        bool selected = false;
        bool toolEdited = false;

        if (clip != nullptr && conductor != nullptr) {
            const int conductorIndex = te::getAudioTracks(*edit).indexOf(conductor);
            auto clipBounds = view.getClipBoundsInCanvas(*clip, conductorIndex);

            if (clipBounds.isEmpty()) {
                const auto lane = view.getMidiConductorLaneBoundsForTest(*stack);
                clipBounds = lane.withTrimmedTop(4).withTrimmedBottom(4);
            }

            const auto pos = clipBounds.getCentre();
            view.mouseDown(makeMouseEvent(view, pos, pos));
            selected = view.isClipSelectedForTest(clip->itemID);
            view.mouseUp(makeMouseEvent(view, pos, pos));

            toolEdited = view.applyToolAtForTest(ArrangeTool::mute, pos) && clip->isMuted();
        }

        check("U2-05 a click on a MIDI summing stack conductor's clip selects it", selected);
        check("U2-05 arrange tools edit a MIDI summing stack conductor's clip", toolEdited);
    }

    // The conductor feeds its stack, so its destructor frees the playback graph. After an undo the
    // graph could be the last to hold it, and clearing the graph then never ended.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        juce::Array<te::Track*> members { controller.addMidiTrack("Undone Stack One"), controller.addMidiTrack("Undone Stack Two") };
        auto* stack = TrackStacks::createStack(*edit, members, TrackStacks::Kind::midiSumming, "Undone Stack");
        auto* conductor = stack != nullptr ? TrackStacks::findConductor(*stack) : nullptr;
        const bool listenedTo = conductor != nullptr && conductor->getMidiInputDevice().isEnabled();
        const auto id = conductor != nullptr ? conductor->itemID : te::EditItemID();

        auto& transport = edit->getTransport();
        transport.ensureContextAllocated();
        const bool hadSound = transport.isPlayContextActive();
        const bool undone = controller.undo() && te::findAudioTrackForID(*edit, id) == nullptr;
        const bool soundIsBack = transport.isPlayContextActive();
        if (auto* context = edit->getCurrentPlaybackContext())
            const te::EditPlaybackContext::ScopedDeviceListReleaser soundCardChanges(*context, false);
        transport.freePlaybackContext();
        const bool redone = controller.redo() && te::findAudioTrackForID(*edit, id) != nullptr;

        check("Undoing a stack while its sound is ready neither hangs nor leaves the song silent",
              listenedTo && hadSound && undone && soundIsBack && redone);
    }

    // U2-06: bar snapping and bar nudging follow the real bar length in 5/4 and 7/8.
    {
        auto nudgeInMeter = [&session](int numerator, int denominator, double expectedStep) {
            auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
            ProjectController controller(session.getEngine(), *edit);
            TempoMapController map(*edit);
            map.setSignatureAtIndex(0, numerator, denominator);
            auto* track = controller.addMidiTrack("Night meter nudge");
            auto* clip = track != nullptr ? addMidiClip(*edit, *track, 0.0, 2.0) : nullptr;

            NormaLookAndFeel laf;
            ArrangeTimelineComponent view(*edit, controller, laf);
            view.setSize(1024, 680);
            view.setSnapDivision(SnapDivision::bar, true);
            view.refreshFromEdit();

            if (clip == nullptr)
                return false;

            view.selectSingleClip(clip->itemID);
            const bool pressed = view.keyPressed(
                juce::KeyPress(juce::KeyPress::rightKey, juce::ModifierKeys::altModifier, 0));
            return pressed && nearBeat(clip->getStartBeat().inBeats(), expectedStep);
        };

        const bool five = nudgeInMeter(5, 4, 5.0);
        const bool seven = nudgeInMeter(7, 8, 7.0);
        check("U2-06 bar nudge moves a clip 5 beats in 5/4 and 7 beats in 7/8", five && seven);
    }
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        TempoMapController map(*edit);
        map.setSignatureAtIndex(0, 5, 4);
        auto* track = controller.addMidiTrack("Night meter drag");
        auto* clip = track != nullptr ? addMidiClip(*edit, *track, 0.0, 2.0) : nullptr;

        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1024, 680);
        view.setSnapDivision(SnapDivision::bar, true);
        view.setPrimaryTool(ArrangeTool::pointer);
        view.refreshFromEdit();

        bool movedOneBar = false;
        if (clip != nullptr && track != nullptr) {
            const int trackIndex = te::getAudioTracks(*edit).indexOf(track);
            const auto bounds = view.getClipBoundsInCanvas(*clip, trackIndex);
            const auto start = bounds.getCentre();
            const auto end = start + juce::Point<int>(5 * 24, 0);
            view.mouseDown(makeMouseEvent(view, start, start));
            view.mouseDrag(makeMouseEvent(view, end, start));
            view.mouseUp(makeMouseEvent(view, end, start));
            movedOneBar = nearBeat(clip->getStartBeat().inBeats(), 5.0);
        }

        check("U2-06 dragging a clip one bar in 5/4 moves it 5 beats", movedOneBar);
    }

    // U2-07 and U2-09: audio editor peaks load asynchronously and external refreshes stay silent.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        NormaLookAndFeel laf;
        auto* track = controller.addAudioTrack("Night audio editor");
        const auto tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile("KantusNightArrange_"
                                                + juce::String(juce::Time::currentTimeMillis())
                                                + ".wav");
        const bool wroteFile = writeToneWav(tempFile, 48000.0, 30);
        auto* clip = (track != nullptr && wroteFile)
                         ? controller.importAudioFile(*track, tempFile, 0.0)
                         : nullptr;

        if (clip != nullptr) {
            {
                AudioTrackEditorView view(*edit, *clip, laf);
                view.setSize(800, 400);

                const bool startsWithoutPeaks = ! view.hasPeaksForTest()
                                                 && view.getPeakRebuildCountForTest() >= 1;

                bool peaksArrived = false;
                auto* messageManager = juce::MessageManager::getInstance();
                const double deadline = juce::Time::getMillisecondCounterHiRes() + 5000.0;

                while (juce::Time::getMillisecondCounterHiRes() < deadline) {
                    if (view.hasPeaksForTest()) {
                        peaksArrived = true;
                        break;
                    }

                    if (messageManager != nullptr)
                        messageManager->runDispatchLoopUntil(10);
                    else
                        juce::Thread::sleep(5);
                }

                const int rebuildsBeforeGain = view.getPeakRebuildCountForTest();
                view.setRegionGainDbForTest(-6.0f);
                const bool gainDidNotRebuild = view.getPeakRebuildCountForTest() == rebuildsBeforeGain
                                               && view.hasPeaksForTest();

                check("U2-07 opening the audio editor returns before peaks exist and they arrive later",
                      startsWithoutPeaks && peaksArrived);
                check("U2-07 a gain change redraws from cached peaks without a rebuild",
                      gainDidNotRebuild);

                int regionChangedCalls = 0;
                view.onRegionChanged = [&regionChangedCalls] { ++regionChangedCalls; };

                const auto gainResult = RegionController::setGainDb(*clip, -12.0f);
                const auto fadeResult = RegionController::setFades({ clip }, 0.25, 0.5, true);
                view.refreshFromClip();

                const bool synced = gainResult.ok && fadeResult.ok
                                    && std::abs(view.getGainSliderValueForTest() + 12.0) < 0.15
                                    && std::abs(view.getFadeInSliderValueForTest() - 250.0) < 2.0
                                    && regionChangedCalls == 0;

                check("U2-09 refreshFromClip re-reads external changes without notifications",
                      synced);
            }

            tempFile.deleteFile();
        } else {
            check("U2-07 opening the audio editor returns before peaks exist and they arrive later",
                  false);
            check("U2-07 a gain change redraws from cached peaks without a rebuild", false);
            check("U2-09 refreshFromClip re-reads external changes without notifications", false);
            tempFile.deleteFile();
        }
    }

    // U2-10: relative snapping keeps an off-grid clip's offset; absolute snapping lands on the grid.
    {
        auto moveClip = [&session](bool relative, double& startOut) {
            auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
            ProjectController controller(session.getEngine(), *edit);
            auto* track = controller.addMidiTrack("Night relative snap");
            auto* clip = track != nullptr ? addMidiClip(*edit, *track, 0.4, 2.0) : nullptr;

            NormaLookAndFeel laf;
            ArrangeTimelineComponent view(*edit, controller, laf);
            view.setSize(1024, 680);
            view.setSnapDivision(SnapDivision::beat, relative);
            view.setPrimaryTool(ArrangeTool::pointer);
            view.refreshFromEdit();

            if (clip == nullptr || track == nullptr)
                return false;

            const int trackIndex = te::getAudioTracks(*edit).indexOf(track);
            const auto bounds = view.getClipBoundsInCanvas(*clip, trackIndex);
            const auto start = bounds.getCentre();
            const auto end = start + juce::Point<int>(29, 0);

            view.mouseDown(makeMouseEvent(view, start, start));
            view.mouseDrag(makeMouseEvent(view, end, start));
            view.mouseUp(makeMouseEvent(view, end, start));
            startOut = clip->getStartBeat().inBeats();
            return true;
        };

        double relativeStart = 0.0;
        double absoluteStart = 0.0;
        const bool relativeRan = moveClip(true, relativeStart);
        const bool absoluteRan = moveClip(false, absoluteStart);
        const bool relativeKeptOffset = std::abs(relativeStart - 1.4) < 0.05
                                        && std::abs(relativeStart - std::round(relativeStart)) > 0.1;
        const bool absoluteOnGrid = std::abs(absoluteStart - 2.0) < 0.05;

        check("U2-10 relative snap keeps the off-grid offset and absolute snap lands on the grid",
              relativeRan && absoluteRan && relativeKeptOffset && absoluteOnGrid);
    }

    // U2-13: a narrow repaint of a long looped MIDI clip only paints repetitions in the strip.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController controller(session.getEngine(), *edit);
        auto* track = controller.addMidiTrack("Night loop paint");
        te::MidiClip* clip = nullptr;
        bool looped = false;

        if (track != nullptr) {
            const auto start = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            auto holder = track->insertMIDIClip("Night Loop", { start, end }, nullptr);
            clip = holder.get();

            if (clip != nullptr) {
                clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                            te::BeatDuration::fromBeats(0.5), 100, 0, nullptr);
                const auto totalStart = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
                const auto totalEnd = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(400.0));
                controller.setClipLooping(*clip, true, totalEnd - totalStart);
                looped = clip->isLooping()
                         && nearBeat(clip->getLoopLengthBeats().inBeats(), 4.0)
                         && nearBeat(clip->getLengthInBeats().inBeats(), 400.0);
            }
        }

        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(*edit, controller, laf);
        view.setSize(1200, 680);
        view.setViewState(2.0, 0.0);
        view.refreshFromEdit();

        bool ok = false;
        if (clip != nullptr && track != nullptr) {
            const int trackIndex = te::getAudioTracks(*edit).indexOf(track);
            const auto clipBounds = view.getClipBoundsInCanvas(*clip, trackIndex);
            const auto timeline = view.getTimelineCanvasBounds();
            const auto strip = juce::Rectangle<int>(timeline.getX() + 394, clipBounds.getY(),
                                                    24, std::max(1, clipBounds.getHeight()));
            juce::Image image(juce::Image::ARGB, std::max(1, view.getWidth()),
                              std::max(1, view.getHeight()), true);
            juce::Graphics g(image);
            g.reduceClipRegion(strip);

            auto& counters = arrangeMidiPaintCounters();
            counters.reset();
            counters.enable();
            view.paint(g);
            counters.disable();

            ok = looped && counters.clipPaints >= 1 && counters.repetitionIterations >= 1
                 && counters.repetitionIterations <= 6 && counters.noteRects <= 6;
        }

        check("U2-13 a strip repaint of a long looped MIDI clip paints only the repetitions in the strip",
              ok);
    }

    // U2-17: list editor column widths come from the spacing token.
    {
        const int unit = static_cast<int>(norma::core::space::s8);
        const std::array<ListEditorModel::Tab, 4> tabs {
            ListEditorModel::Tab::events, ListEditorModel::Tab::markers,
            ListEditorModel::Tab::tempo, ListEditorModel::Tab::signature
        };
        const std::array<ListEditorModel::EventLevel, 2> levels {
            ListEditorModel::EventLevel::regions, ListEditorModel::EventLevel::events
        };

        bool ok = unit > 0;
        for (const auto tab : tabs) {
            for (const auto level : levels) {
                const auto titles = ListEditorModel::columnTitles(tab, level);
                const auto widths = ListEditorModel::columnWidths(tab, level);
                ok = ok && widths.size() == titles.size() && ! widths.isEmpty();
                for (const int width : widths)
                    ok = ok && width > 0 && (width % unit) == 0;
            }
        }

        check("U2-17 list editor column widths are derived from spacing tokens", ok);
    }
}

} // namespace kantus::tests
