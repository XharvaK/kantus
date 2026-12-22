#include "tests/UxAuditParityArrangeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/DrumMachineKitController.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <memory>

namespace kantus::tests {
namespace {

namespace te = tracktion;

class ParityArrangeFixture {
public:
    explicit ParityArrangeFixture(te::Engine& engine)
        : edit(te::Edit::createSingleTrackEdit(engine)),
          controller(engine, *edit)
    {
        edit->getUndoManager().clearUndoHistory();
    }

    te::Edit& get() { return *edit; }
    ProjectController& getController() { return controller; }

private:
    std::unique_ptr<te::Edit> edit;
    ProjectController controller;
};

juce::MouseEvent makeMouseEvent(juce::Component& target, juce::Point<int> pos, juce::Point<int> downPos)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos.toFloat(), {}, 1.0f,
                            0.0f, 0.0f, 0.0f, 0.0f, &target, &target, now, downPos.toFloat(), now, 1, false);
}

juce::File makeTempDir(const juce::String& tag)
{
    const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                         .getChildFile("KantusParityArrange_" + tag + "_" + juce::String(juce::Time::currentTimeMillis()));
    dir.createDirectory();
    return dir;
}

bool writeAuditTone(const juce::File& file, float freqHz, double durationSec)
{
    constexpr double kSampleRate = 48000.0;
    const int numSamples = static_cast<int>(kSampleRate * durationSec);
    juce::AudioBuffer<float> buf(2, numSamples);
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.25f * static_cast<float>(std::sin(
            twoPi * static_cast<double>(freqHz) * static_cast<double>(i) / kSampleRate));
        buf.setSample(0, i, sample);
        buf.setSample(1, i, sample);
    }

    file.deleteFile();
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr || !fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    const auto writerOptions = juce::AudioFormatWriterOptions()
                                   .withSampleRate(kSampleRate)
                                   .withNumChannels(2)
                                   .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, writerOptions);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buf, 0, numSamples);
}

te::MidiClip* createAuditClip(te::Edit& edit, te::AudioTrack& track, double startBeat, double lengthBeats)
{
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));
    edit.getUndoManager().beginNewTransaction("UX audit parity arrange clip");
    auto clip = track.insertMIDIClip("Parity Clip", { start, end }, nullptr);
    return clip.get();
}

struct TakeSetup {
    te::AudioTrack* track = nullptr;
    juce::String folderId;
    int trackIndex = -1;
    bool ok = false;
};

// An audio track with a folder of two takes, expanded so that each take has a lane.
TakeSetup addExpandedTakeFolder(ProjectController& controller, te::Edit& edit, const juce::String& name,
                                const juce::File& dir)
{
    TakeSetup setup;
    const auto w1 = dir.getChildFile(name + "_take1.wav");
    const auto w2 = dir.getChildFile(name + "_take2.wav");
    const bool wavsOk = writeAuditTone(w1, 220.0f, 4.0) && writeAuditTone(w2, 440.0f, 4.0);

    setup.track = controller.addAudioTrack(name);
    if (setup.track == nullptr || !wavsOk)
        return setup;

    setup.folderId = controller.addTakeToRegionFolder(
        *setup.track, {}, { "Take 1", w1, {}, 0, 0.0, 4.0 }, ProjectController::TakeFolderKind::audio);
    controller.addTakeToRegionFolder(
        *setup.track, setup.folderId, { "Take 2", w2, {}, 0, 0.0, 4.0 }, ProjectController::TakeFolderKind::audio);
    controller.setTakeFolderExpanded(*setup.track, setup.folderId, true);

    setup.trackIndex = te::getAudioTracks(edit).indexOf(setup.track);
    setup.ok = setup.trackIndex >= 0 && setup.folderId.isNotEmpty();
    return setup;
}

bool nearly(double a, double b) noexcept
{
    return std::abs(a - b) < 1.0e-3;
}

} // namespace

int runUxAuditParityArrangeSelfTests(AudioSession& session,
                                     const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;
    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    const auto tempDir = makeTempDir("Arrange");

    // 1. A click on a take lane without a drag adds no undo step.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        const auto takes = addExpandedTakeFolder(controller, edit, "UX audit parity click", tempDir);
        view.refreshFromEdit();
        const auto lane = takes.ok ? view.getTakeLaneBoundsForTest(takes.trackIndex, 0) : juce::Rectangle<int>();

        if (takes.ok && !lane.isEmpty()) {
            const auto undoBefore = undo::makeHistoryPositionSignature(edit.getUndoManager());
            const auto descriptionBefore = edit.getUndoManager().getUndoDescription();
            const auto centre = lane.getCentre();

            view.mouseDown(makeMouseEvent(view, centre, centre));
            view.mouseUp(makeMouseEvent(view, centre, centre));

            const bool unchanged = undo::makeHistoryPositionSignature(edit.getUndoManager()) == undoBefore
                                   && edit.getUndoManager().getUndoDescription() == descriptionBefore;
            report("UX audit parity arrange: A click on a take lane without a drag adds no undo step", unchanged);
        } else {
            report("UX audit parity arrange: A click on a take lane without a drag adds no undo step", false);
        }
    }

    // 2. A drag across a take lane still comps.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        const auto takes = addExpandedTakeFolder(controller, edit, "UX audit parity drag", tempDir);
        view.refreshFromEdit();
        const auto lane = takes.ok ? view.getTakeLaneBoundsForTest(takes.trackIndex, 0) : juce::Rectangle<int>();

        if (takes.ok && !lane.isEmpty()) {
            const auto undoBefore = undo::makeHistoryPositionSignature(edit.getUndoManager());
            // Drag inside the takes (they are 4 seconds long from bar 1); the lane centre can lie past them.
            const int laneY = lane.getCentreY();
            const juce::Point<int> start(juce::roundToInt(view.getBeatXInCanvas(1.0)), laneY);
            const juce::Point<int> end(juce::roundToInt(view.getBeatXInCanvas(3.0)), laneY);

            view.mouseDown(makeMouseEvent(view, start, start));
            view.mouseDrag(makeMouseEvent(view, end, start));
            view.mouseUp(makeMouseEvent(view, end, start));

            report("UX audit parity arrange: A drag across a take lane comps and adds an undo step",
                   undo::makeHistoryPositionSignature(edit.getUndoManager()) != undoBefore);
        } else {
            report("UX audit parity arrange: A drag across a take lane comps and adds an undo step", false);
        }
    }

    // 3. The take lane menu has the takes and the folder actions.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        const auto takes = addExpandedTakeFolder(controller, edit, "UX audit parity menu", tempDir);
        juce::StringArray entries;
        if (takes.ok) {
            const auto menu = view.buildTakeLaneMenuForTest(*takes.track, takes.folderId);
            for (juce::PopupMenu::MenuItemIterator item(menu); item.next();)
                entries.add(item.getItem().text);
        }
        report("UX audit parity arrange: The take lane menu lists the takes and the folder actions",
               entries.size() >= 4 && entries.contains("Flatten Takes into Regions") && entries.contains("Delete All Takes"));
        // A recording with takes is still a recording: what Kantus makes from one is here too.
        report("UX audit parity arrange: The take menu also offers the band, another instrument and the notes",
               entries.contains("Play It on Another Instrument...") && entries.contains("Make a Song from This...")
                   && entries.contains("Turn into Notes"));
    }

    // 4. Hovering with the Pointer tool does not draw the scissors line; the Scissors tool does.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        auto* track = controller.addMidiTrack("UX audit parity hover");
        auto* clip = track != nullptr ? createAuditClip(edit, *track, 0.0, 4.0) : nullptr;
        view.refreshFromEdit();

        if (track != nullptr && clip != nullptr) {
            const int trackIndex = te::getAudioTracks(edit).indexOf(track);
            const auto centre = view.getClipBoundsInCanvas(*clip, trackIndex).getCentre();

            view.setPrimaryTool(ArrangeTool::pointer);
            const bool pointerQuiet = !view.isScissorsLineShowingForTest(centre);

            view.setPrimaryTool(ArrangeTool::scissors);
            const bool scissorsShows = view.isScissorsLineShowingForTest(centre);

            report("UX audit parity arrange: Pointer tool hover does not report the scissors line", pointerQuiet);
            report("UX audit parity arrange: Scissors tool hover reports the scissors line", scissorsShows);
        } else {
            report("UX audit parity arrange: Pointer tool hover does not report the scissors line", false);
            report("UX audit parity arrange: Scissors tool hover reports the scissors line", false);
        }
    }

    // 5. A region 12 px wide moves by its body.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();
        controller.setDragModePolicy(DragModePolicy::overlap);
        view.setViewState(100.0, 0.0);
        view.setSnapDivisionBeats(0.0);

        auto* track = controller.addMidiTrack("UX audit parity narrow");
        auto* clip = track != nullptr ? createAuditClip(edit, *track, 2.0, 0.12) : nullptr;
        view.refreshFromEdit();

        bool moved = false;
        if (track != nullptr && clip != nullptr) {
            const int trackIndex = te::getAudioTracks(edit).indexOf(track);
            const auto bounds = view.getClipBoundsInCanvas(*clip, trackIndex);
            const bool narrow = bounds.getWidth() >= 11 && bounds.getWidth() <= 13;
            const auto start = bounds.getCentre();
            const auto end = start + juce::Point<int>(30, 0);

            view.mouseDown(makeMouseEvent(view, start, start));
            view.mouseDrag(makeMouseEvent(view, end, start));
            view.mouseUp(makeMouseEvent(view, end, start));

            moved = narrow && nearly(clip->getStartBeat().inBeats(), 2.3);
        }

        report("UX audit parity arrange: A 12 px region body drag moves it", moved);
    }

    // 6. A fade drag ends on the snap grid, as a trim does.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        const auto wav = tempDir.getChildFile("UX audit parity fade.wav");
        auto* track = controller.addAudioTrack("UX audit parity fade");
        const bool wavOk = writeAuditTone(wav, 440.0f, 2.0);
        auto* clip = (track != nullptr && wavOk) ? controller.importAudioFile(*track, wav, 0.0) : nullptr;
        auto* audio = dynamic_cast<te::AudioClipBase*>(clip);
        view.refreshFromEdit();

        bool onGrid = false;
        if (audio != nullptr) {
            const double snapped = view.snapBeatForTest(1.3);
            const double expected = (edit.tempoSequence.toTime(te::BeatPosition::fromBeats(snapped))
                                     - edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0))).inSeconds();
            const bool faded = view.dragFadeForTest(*audio, true, 0.0, 1.3);
            onGrid = faded && !nearly(snapped, 1.3) && nearly(audio->getFadeIn().inSeconds(), expected);
        }

        report("UX audit parity arrange: A fade drag end lands on the snap grid", onGrid);
    }

    // 7. A marker press selects the marker and leaves the playhead where it was.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        MarkerController::setGlobalTracksVisible(edit, true);
        view.setSize(1024, 680);
        view.resized();

        const auto marker = MarkerController::add(edit, "UX audit parity marker", 8.0, 0.0,
                                                   MarkerController::Kind::flag);
        view.refreshFromEdit();
        view.resized();
        auto* markerClip = marker.ok ? MarkerController::findMarker(edit, marker.markerId) : nullptr;

        bool unchanged = false;
        if (markerClip != nullptr) {
            edit.getTransport().setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(1.0)));
            const double playheadBefore = edit.getTransport().getPosition().inSeconds();
            const auto centre = view.getMarkerChipRect(*markerClip).getCentre();

            view.mouseDown(makeMouseEvent(view, centre, centre));
            view.mouseUp(makeMouseEvent(view, centre, centre));

            unchanged = nearly(edit.getTransport().getPosition().inSeconds(), playheadBefore)
                        && view.getSelectedMarkerIdForTest() == marker.markerId;
        }

        report("UX audit parity arrange: A marker press leaves the playhead where it was", unchanged);
    }

    // 8. A track name that does not fit gets its full name as a tooltip.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        const juce::String longName = "UX audit parity arrange a track name far too long to fit in any header strip";
        auto* track = controller.addAudioTrack(longName);
        view.refreshFromEdit();
        const int trackIndex = track != nullptr ? te::getAudioTracks(edit).indexOf(track) : -1;
        const auto centre = view.getTrackNameCentreInHeaderForTest(trackIndex);

        const auto tooltip = view.getHeaderTooltipAtForTest(centre);
        // Track names are capped in length, so compare with the name the track actually has.
        const bool tooltipOk = track != nullptr && tooltip == track->getName() && tooltip.isNotEmpty();
        // On failure the name carries what was found, since the runner prints names only.
        report("UX audit parity arrange: A long track name yields a tooltip with the full name"
                   + (tooltipOk ? juce::String()
                                : " [index " + juce::String(trackIndex) + ", point " + centre.toString()
                                      + ", got \"" + tooltip + "\"]"),
               tooltipOk);
    }

    // 9. A rejected tempo change is reported through onNotice.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        juce::String notice;
        view.onNotice = [&notice](const juce::String& message) { notice = message; };
        view.removeTempoPointForTest(0);

        report("UX audit parity arrange: A rejected tempo change goes to onNotice", notice.isNotEmpty());
    }

    // 10. A file that cannot be imported is listed in failedFiles.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);
        view.resized();

        const juce::String missing = tempDir.getChildFile("UX audit parity missing.wav").getFullPathName();
        juce::StringArray files;
        files.add(missing);
        juce::StringArray failed;
        const int accepted = view.handleFileDrop(files, { 10, 10 }, failed);

        report("UX audit parity arrange: A missing file drop is listed in failedFiles",
               accepted == 0 && failed.size() == 1 && failed[0] == missing);
    }

    // 11. Selecting a kit folder row aims live MIDI at the conductor.
    {
        ParityArrangeFixture fixture(session.getEngine());
        auto& edit = fixture.get();
        auto& controller = fixture.getController();
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1024, 680);

        const std::vector<KitPad> pads {
            KitPad{ 36, "Kick", 0, DrumPiece::kick },
            KitPad{ 38, "Snare", 0, DrumPiece::snare }
        };
        auto* kit = DrumMachineKitController::createKit(edit, "UI34 Folder Kit", pads);
        auto* conductor = kit != nullptr ? DrumMachineKitController::findConductor(*kit) : nullptr;
        view.refreshFromEdit();

        bool routed = false;
        if (kit != nullptr && conductor != nullptr) {
            routed = view.selectHeaderRowForTest(*kit)
                     && view.getLiveMidiTargetForTest() == conductor->itemID
                     && conductor->getMidiInputDevice().isEnabled();
        }

        report("UI34 A.8 selecting a kit folder row aims live MIDI at its conductor", routed);
    }

    return failures;
}

} // namespace kantus::tests
