#include "tests/Phase6SelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/ExportController.h"
#include "engine/LibraryManifest.h"
#include "engine/ProjectController.h"
#include "engine/ScreensetStore.h"
#include "engine/ToolSettings.h"

#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/UndoHistoryWindow.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <cmath>
#include <cstring>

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

juce::var property(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

int counter = 0;

juce::String uniqueName(const juce::String& prefix)
{
    return prefix + " " + juce::String(juce::Time::currentTimeMillis() % 100000)
           + juce::String(++counter);
}

int undoDepth(te::Edit& edit)
{
    return static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());
}

bool nearly(double a, double b, double tolerance = 1.0e-3)
{
    return std::abs(a - b) <= tolerance;
}

bool writeTestWav(const juce::File& file, float frequency, double seconds)
{
    file.deleteFile();
    juce::WavAudioFormat format;
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream>(file);
    std::unique_ptr<juce::AudioFormatWriter> writer(
        format.createWriterFor(stream,
                               juce::AudioFormatWriterOptions {}
                                   .withSampleRate(48000.0)
                                   .withNumChannels(1)
                                   .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    const int numSamples = static_cast<int>(48000.0 * seconds);
    juce::AudioBuffer<float> buffer(1, numSamples);

    for (int i = 0; i < numSamples; ++i)
        buffer.setSample(0, i, 0.25f * static_cast<float>(std::sin(
                                                   2.0 * juce::MathConstants<double>::pi
                                                        * static_cast<double>(frequency)
                                                        * static_cast<double>(i) / 48000.0)));

    const bool ok = writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
    writer.reset();
    return ok;
}

te::MidiClip* createMidiClip(te::Edit& edit,
                             te::AudioTrack& track,
                             double startBeat,
                             double lengthBeats)
{
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));
    edit.getUndoManager().beginNewTransaction("Phase6 Test Clip");
    auto clip = track.insertMIDIClip("Tool Clip", { start, end }, nullptr);
    return clip.get();
}

bool addNoteToClip(CommandService& service,
                   te::MidiClip& clip,
                   int pitch,
                   double startBeat,
                   double lengthBeats,
                   int velocity)
{
    auto note = makeObject();
    setProp(note, "pitch", pitch);
    setProp(note, "startBeat", startBeat);
    setProp(note, "lengthBeats", lengthBeats);
    setProp(note, "velocity", velocity);

    juce::Array<juce::var> notes;
    notes.add(note);

    auto args = makeObject();
    setProp(args, "clipId", clip.itemID.toString());
    setProp(args, "notes", juce::var(notes));
    return service.execute("midi.addNotes", args).status == "applied_verified";
}

} // namespace

void testAudit32LibraryBrowserRules(const CheckFn& check)
{
    const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("KantusLibraryRules_"
                                        + juce::String(juce::Time::currentTimeMillis()));
    auto touch = [](const juce::File& file) {
        file.getParentDirectory().createDirectory();
        file.replaceWithText("x");
    };

    touch(root.getChildFile("Drums/Salamander Drumkit/ALL.sfz"));
    touch(root.getChildFile("Drums/Salamander Drumkit/kick.sfz"));
    touch(root.getChildFile("Drums/Salamander Drumkit/snare.sfz"));
    touch(root.getChildFile("Drums/Salamander Drumkit/hihat.sfz"));
    touch(root.getChildFile("Drums/Salamander Drumkit/ride.sfz"));
    touch(root.getChildFile("Drums/AVL Kit One/ALL.sfz"));
    touch(root.getChildFile("Drums/AVL Kit One/kick.sfz"));
    touch(root.getChildFile("Drums/AVL Kit Two/ALL.sfz"));
    touch(root.getChildFile("Drums/AVL Kit Two/kick.sfz"));
    touch(root.getChildFile("Drums/TR808/TR808.sfz"));
    touch(root.getChildFile("Drums/TR808/TR808_xfades.sfz"));
    touch(root.getChildFile("Groove/rock/beat 1.mid"));
    touch(root.getChildFile("Pianos/Salamander Grand/Black Pearl 2023 repack.sfz"));
    touch(root.getChildFile("GM/GeneralUser GS.sf2"));

    LibraryManifest manifest;
    manifest.scanContentRoot(root);
    const auto rows = LibraryManifest::visibleLibraryItems(manifest.items());

    int salamanderKits = 0;
    int avlKits = 0;
    int tr808Rows = 0;
    int grooveRows = 0;
    int pianoRows = 0;
    int gmRows = 0;
    bool tr808KindsOk = true;

    for (const auto& row : rows) {
        if (row.kind == LibraryItemKind::drumKit && row.name == "Salamander Drumkit")
            ++salamanderKits;
        if (row.kind == LibraryItemKind::drumKit
            && (row.relativePath.startsWithIgnoreCase("Drums/AVL Kit One")
                || row.relativePath.startsWithIgnoreCase("Drums/AVL Kit Two")))
            ++avlKits;
        if (row.relativePath.startsWithIgnoreCase("Drums/TR808/")) {
            ++tr808Rows;
            tr808KindsOk = tr808KindsOk && row.kind == LibraryItemKind::drumKit;
        }
        if (row.relativePath.startsWithIgnoreCase("Groove/"))
            ++grooveRows;
        if (row.relativePath.startsWithIgnoreCase("Pianos/")) {
            ++pianoRows;
            if (row.kind != LibraryItemKind::instrument)
                pianoRows = -100;
        }
        if (row.relativePath.startsWithIgnoreCase("GM/")) {
            ++gmRows;
            if (row.kind != LibraryItemKind::instrument)
                gmRows = -100;
        }
    }

    const bool scanOk = salamanderKits == 1 && avlKits == 2 && tr808Rows == 2 && tr808KindsOk
                        && grooveRows == 0 && pianoRows == 1 && gmRows == 1;

    check("Audit32 8.1 the Library shows kits whole, hides Groove and keeps instruments"
              + (scanOk ? juce::String()
                        : juce::String(" salamander=") + juce::String(salamanderKits)
                              + " avl=" + juce::String(avlKits)
                              + " tr808=" + juce::String(tr808Rows)
                              + " groove=" + juce::String(grooveRows)
                              + " piano=" + juce::String(pianoRows)
                              + " gm=" + juce::String(gmRows)),
          scanOk);

    root.deleteRecursively();

    using View = LibraryManifest::LibraryView;
    using Row = LibraryManifest::LibraryRowView;

    const std::vector<Row> browserRows {
        { "Bright Vocal", "Vocal Chains", "Vocal chain", LibraryItemKind::patch, false, false },
        { "Warm Electric Piano", "Pianos", "Starter", LibraryItemKind::instrument, true, false },
        { "Salamander Drumkit", "Drums", "Drums", LibraryItemKind::drumKit, true, false },
        { "Loop A", "Groove", "MIDI", LibraryItemKind::loop, false, false }
    };

    const auto effects = LibraryManifest::filterLibraryRows(browserRows, View::effects, "All", {});
    const auto instruments = LibraryManifest::filterLibraryRows(browserRows, View::instruments, "All", {});
    const auto loops = LibraryManifest::filterLibraryRows(browserRows, View::loops, "All", {});
    const auto searched = LibraryManifest::filterLibraryRows(browserRows, View::effects, "All", "warm");
    const auto searchedInView = LibraryManifest::filterLibraryRows(browserRows, View::instruments, "All", "warm");
    const auto categories = LibraryManifest::libraryCategories(browserRows, View::instruments);

    const bool effectsOk = effects.size() == 1 && effects[0] == 0;
    const bool instrumentsOk = instruments.size() == 2 && instruments[0] == 1 && instruments[1] == 2;
    const bool loopsOk = loops.size() == 1 && loops[0] == 3;
    const bool searchOk = searched.empty() && searchedInView.size() == 1 && searchedInView[0] == 1;
    const bool categoriesOk = categories.size() == 2
                              && categories[0] == "Pianos" && categories[1] == "Drums";

    const auto audioLink = LibraryManifest::libraryViewForTrack(false, false);
    const auto midiLink = LibraryManifest::libraryViewForTrack(true, false);
    const auto kitLink = LibraryManifest::libraryViewForTrack(true, true);
    const bool linkOk = audioLink.view == View::effects
                        && midiLink.view == View::instruments && midiLink.category == "All"
                        && kitLink.view == View::instruments && kitLink.category == "Drums";

    check("Audit32 8.2 the Library view filter, search and Link to Selection are typed"
              + (effectsOk && instrumentsOk && loopsOk && searchOk && categoriesOk && linkOk
                     ? juce::String()
                     : juce::String(" effects=") + juce::String(static_cast<int>(effects.size()))
                           + " instruments=" + juce::String(static_cast<int>(instruments.size()))
                           + " loops=" + juce::String(static_cast<int>(loops.size()))
                           + " search=" + juce::String(static_cast<int>(searched.size()))
                           + "/" + juce::String(static_cast<int>(searchedInView.size()))
                           + " cats=" + categories.joinIntoString("+")),
          effectsOk && instrumentsOk && loopsOk && searchOk && categoriesOk && linkOk);
}

void runPhase6SelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    CommandService service(session);

    testAudit32LibraryBrowserRules(check);

    // 6A. Primary and secondary tools act on clicks, persist in the Edit state
    // and are reachable through the command service.
    {
        NormaLookAndFeel laf;
        ArrangeTimelineComponent view(edit, controller, laf);
        view.setSize(1400, 900);

        auto* midiTrack = controller.addMidiTrack(uniqueName("Phase6 Tools"));
        bool pencilOk = false;
        bool eraserOk = false;
        bool scissorsOk = false;
        bool muteOk = false;
        bool joinOk = false;
        bool fadeOk = false;
        bool commandOk = false;
        bool persistOk = false;
        bool menuOk = false;

        if (midiTrack != nullptr) {
            view.refreshFromEdit();
            const int trackIndex = te::getAudioTracks(edit).indexOf(midiTrack);
            view.scrollToTrack(trackIndex);
            const auto lane = view.getTrackLaneBounds(trackIndex);

            // Pencil creates a MIDI region on an empty lane point in one undo step.
            view.setPrimaryTool(ArrangeTool::pencil);
            const int pencilClipsBefore = midiTrack->getClips().size();
            const int pencilUndoBefore = undoDepth(edit);
            const int pencilX = juce::roundToInt(view.getBeatXInCanvas(12.0));
            const bool pencilApplied = view.applyToolAtForTest(ArrangeTool::pencil,
                                                               { pencilX, lane.getCentreY() });
            pencilOk = pencilApplied && midiTrack->getClips().size() == pencilClipsBefore + 1
                       && undoDepth(edit) == pencilUndoBefore + 1;

            // Eraser deletes that region in one undo step.
            if (pencilOk) {
                auto* pencilClip = midiTrack->getClips().getLast();
                const auto clipRect = view.getClipBoundsInCanvas(*pencilClip, trackIndex);
                const int eraserUndoBefore = undoDepth(edit);
                const bool erased = view.applyToolAtForTest(ArrangeTool::eraser, clipRect.getCentre());
                eraserOk = erased && midiTrack->getClips().size() == pencilClipsBefore
                           && undoDepth(edit) == eraserUndoBefore + 1;
            }

            // Scissors splits the clicked region at the snapped beat.
            if (auto* splitClip = createMidiClip(edit, *midiTrack, 0.0, 4.0)) {
                view.refreshFromEdit();
                view.scrollToTrack(trackIndex);
                const int before = midiTrack->getClips().size();
                const int undoBefore = undoDepth(edit);
                const int splitX = juce::roundToInt(view.getBeatXInCanvas(2.0));
                const auto splitRect = view.getClipBoundsInCanvas(*splitClip, trackIndex);
                const bool split = view.applyToolAtForTest(ArrangeTool::scissors,
                                                           { splitX, splitRect.getCentreY() });
                scissorsOk = split && midiTrack->getClips().size() == before + 1
                             && undoDepth(edit) == undoBefore + 1;

                // Mute toggles the clicked region.
                auto* left = midiTrack->getClips().getFirst();
                if (left != nullptr) {
                    const auto muteRect = view.getClipBoundsInCanvas(*left, trackIndex);
                    const bool muted = view.applyToolAtForTest(ArrangeTool::mute, muteRect.getCentre());
                    muteOk = muted && left->isMuted();
                }
            }

            // Join glues the clicked region to its next neighbour.
            createMidiClip(edit, *midiTrack, 20.0, 4.0);
            auto* joinFirst = createMidiClip(edit, *midiTrack, 24.0, 4.0);
            view.refreshFromEdit();
            view.scrollToTrack(trackIndex);

            if (joinFirst != nullptr) {
                const int before = midiTrack->getClips().size();
                const auto joinRect = view.getClipBoundsInCanvas(*joinFirst, trackIndex);
                const bool joined = view.applyToolAtForTest(ArrangeTool::join, joinRect.getCentre());
                joinOk = joined && midiTrack->getClips().size() == before - 1;
            }

            // Fade pulls a fade curve across the dragged span in one undo step.
            const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                     .getChildFile("KantusPhase6");
            tempDir.createDirectory();
            const auto wav = tempDir.getChildFile("fade_440.wav");

            if (writeTestWav(wav, 440.0f, 2.0)) {
                if (auto* audioTrack = controller.addAudioTrack(uniqueName("Phase6 Fade"))) {
                    auto clipPtr = audioTrack->insertWaveClip(
                        "Fade", wav,
                        te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                             te::TimePosition::fromSeconds(2.0) },
                                           {} },
                        false);
                    auto* fadeClip = clipPtr.get();

                    if (fadeClip != nullptr) {
                        view.refreshFromEdit();
                        const int undoBefore = undoDepth(edit);
                        const bool faded = view.dragFadeForTest(*fadeClip, true, 0.0, 2.0);
                        fadeOk = faded && fadeClip->getFadeIn().inSeconds() > 0.4
                                 && undoDepth(edit) == undoBefore + 1;
                    }
                }
            }

            tempDir.deleteRecursively();

            // Command service surface and persistence across a fresh component.
            auto setArgs = makeObject();
            setProp(setArgs, "primary", "scissors");
            setProp(setArgs, "secondary", "fade");
            const auto setResult = service.execute("tool.set", setArgs);
            const auto getResult = service.execute("tool.get", juce::var());
            commandOk = setResult.status == "applied"
                        && property(getResult.readback, "primary").toString() == "scissors"
                        && property(getResult.readback, "secondary").toString() == "fade";

            ArrangeTimelineComponent reloaded(edit, controller, laf);
            reloaded.setSize(1400, 900);
            persistOk = reloaded.getPrimaryTool() == ArrangeTool::scissors
                        && reloaded.getSecondaryTool() == ArrangeTool::fade;
            menuOk = reloaded.selectToolForMenuTest(false, 2)
                     && reloaded.getPrimaryTool() == ArrangeTool::pencil;
        }

        check("Phase6_6A_PrimaryAndSecondaryToolSwitchingAndPersistence",
              pencilOk && eraserOk && scissorsOk && muteOk && joinOk && fadeOk && commandOk
                  && persistOk && menuOk);
    }

    // 6B. Drag modes trim, crossfade and shuffle clips, and the expanded snap
    // grid persists across reloads.
    {
        bool overlapOk = false;
        bool noOverlapOk = false;
        bool xFadeOk = false;
        bool shuffleLeftOk = false;
        bool shuffleRightOk = false;

        auto startBeatOf = [](const te::Clip& clip) { return clip.getStartBeat().inBeats(); };
        auto lengthBeatOf = [](const te::Clip& clip) { return clip.getLengthInBeats().inBeats(); };

        // Overlap leaves the neighbour untouched.
        if (auto* track = controller.addMidiTrack(uniqueName("Phase6 Drag Overlap"))) {
            auto* a = createMidiClip(edit, *track, 0.0, 4.0);
            auto* b = createMidiClip(edit, *track, 4.0, 4.0);
            controller.setDragModePolicy(DragModePolicy::overlap);
            overlapOk = controller.moveClipByPolicy(*a, 2.0)
                        && nearly(startBeatOf(*a), 2.0) && nearly(startBeatOf(*b), 4.0)
                        && nearly(lengthBeatOf(*b), 4.0);
        }

        // No overlap trims the neighbour to the moved region's end.
        if (auto* track = controller.addMidiTrack(uniqueName("Phase6 Drag NoOverlap"))) {
            auto* a = createMidiClip(edit, *track, 0.0, 4.0);
            auto* b = createMidiClip(edit, *track, 4.0, 4.0);
            controller.setDragModePolicy(DragModePolicy::noOverlap);
            noOverlapOk = controller.moveClipByPolicy(*a, 2.0)
                          && nearly(startBeatOf(*a), 2.0)
                          && nearly(startBeatOf(*b), 6.0) && nearly(lengthBeatOf(*b), 2.0);
        }

        // Shuffle left closes the gap after a delete.
        if (auto* track = controller.addMidiTrack(uniqueName("Phase6 Drag ShuffleL"))) {
            auto* a = createMidiClip(edit, *track, 0.0, 4.0);
            auto* b = createMidiClip(edit, *track, 4.0, 4.0);
            controller.setDragModePolicy(DragModePolicy::shuffleLeft);
            shuffleLeftOk = controller.deleteClipByPolicy(*a)
                            && nearly(startBeatOf(*b), 0.0) && nearly(lengthBeatOf(*b), 4.0);
        }

        // Shuffle right pushes the neighbour to the moved region's end.
        if (auto* track = controller.addMidiTrack(uniqueName("Phase6 Drag ShuffleR"))) {
            auto* a = createMidiClip(edit, *track, 0.0, 4.0);
            auto* b = createMidiClip(edit, *track, 4.0, 4.0);
            controller.setDragModePolicy(DragModePolicy::shuffleRight);
            shuffleRightOk = controller.moveClipByPolicy(*a, 2.0)
                             && nearly(startBeatOf(*a), 2.0)
                             && nearly(startBeatOf(*b), 6.0) && nearly(lengthBeatOf(*b), 4.0);
        }

        // Crossfade sets symmetric fades across the overlap of two audio clips.
        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusPhase6");
        tempDir.createDirectory();
        const auto lowWav = tempDir.getChildFile("cross_a.wav");
        const auto highWav = tempDir.getChildFile("cross_b.wav");
        const bool wavsOk = writeTestWav(lowWav, 220.0f, 2.0) && writeTestWav(highWav, 440.0f, 2.0);

        if (wavsOk) {
            if (auto* audioTrack = controller.addAudioTrack(uniqueName("Phase6 Drag XFade"))) {
                auto aPtr = audioTrack->insertWaveClip(
                    "A", lowWav,
                    te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                         te::TimePosition::fromSeconds(2.0) },
                                       {} },
                    false);
                auto bPtr = audioTrack->insertWaveClip(
                    "B", highWav,
                    te::ClipPosition { { te::TimePosition::fromSeconds(2.0),
                                         te::TimePosition::fromSeconds(4.0) },
                                       {} },
                    false);
                auto* a = aPtr.get();
                auto* b = bPtr.get();

                if (a != nullptr && b != nullptr) {
                    controller.setDragModePolicy(DragModePolicy::xFade);
                    const bool moved = controller.moveClipByPolicy(*a, 2.0);
                    const double fadeOut = a->getFadeOut().inSeconds();
                    const double fadeIn = b->getFadeIn().inSeconds();
                    xFadeOk = moved && fadeOut > 0.4 && fadeIn > 0.4
                              && std::abs(fadeOut - fadeIn) < 0.05;
                }
            }
        }

        tempDir.deleteRecursively();

        bool snapOk = false;
        bool commandOk = false;

        {
            NormaLookAndFeel laf;
            ArrangeTimelineComponent view(edit, controller, laf);
            view.setSize(1400, 900);
            view.setSnapDivision(SnapDivision::sixteenth, false);

            const double snapped = view.snapBeatForTest(0.62);
            const double delta = view.snapDeltaForTest(0.62);
            const bool valuesOk = nearly(snapped, 0.5) && nearly(delta, 0.5);

            view.setSnapDivision(SnapDivision::eighthTriplet, true);
            const bool tripletOk = nearly(view.snapBeatForTest(0.40), 1.0 / 3.0);

            view.setSnapDivision(SnapDivision::smart, false);
            ArrangeTimelineComponent reloaded(edit, controller, laf);
            reloaded.setSize(1400, 900);
            snapOk = valuesOk && tripletOk
                     && reloaded.getSnapDivision() == SnapDivision::smart
                     && ! reloaded.isSnapRelative();

            auto args = makeObject();
            setProp(args, "division", "1/32");
            setProp(args, "relative", true);
            const auto set = service.execute("arrange.setSnap", args);
            const auto get = service.execute("arrange.getState", juce::var());
            commandOk = set.status == "applied"
                        && property(get.readback, "snapDivision").toString() == "1/32"
                        && static_cast<bool>(property(get.readback, "snapRelative"));
        }

        check("Phase6_6B_DragModesNoOverlapXFadeShuffle",
              overlapOk && noOverlapOk && xFadeOk && shuffleLeftOk && shuffleRightOk);
        check("Phase6_6B_ExpandedSnapDivisionsAndRelativePersistence", snapOk && commandOk);
    }

    // 6C. Alias clips share notes and detach cleanly; rolling capture recovers
    // the last MIDI and audio take.
    {
        bool aliasOk = false;
        bool detachOk = false;
        bool midiCaptureOk = false;
        bool audioCaptureOk = false;

        if (auto* track = controller.addMidiTrack(uniqueName("Phase6 Alias"))) {
            auto* source = createMidiClip(edit, *track, 0.0, 4.0);

            if (source != nullptr) {
                addNoteToClip(service, *source, 60, 0.0, 1.0, 100);

                auto aliasArgs = makeObject();
                setProp(aliasArgs, "clipId", source->itemID.toString());
                const auto aliasResult = service.execute("clip.createAlias", aliasArgs);
                auto* alias = dynamic_cast<te::MidiClip*>(te::findClipForID(
                    edit, te::EditItemID::fromString(
                              property(aliasResult.readback, "aliasClipId").toString())));

                if (alias != nullptr) {
                    addNoteToClip(service, *source, 64, 1.0, 1.0, 100);
                    aliasOk = aliasResult.status == "applied_verified"
                              && source->getSequence().getNumNotes() == 2
                              && alias->getSequence().getNumNotes() == 2
                              && ProjectController::isAliasClip(*alias);

                    auto convertArgs = makeObject();
                    setProp(convertArgs, "clipId", alias->itemID.toString());
                    const auto converted = service.execute("clip.convertAliasToReal", convertArgs);
                    addNoteToClip(service, *source, 67, 2.0, 1.0, 100);
                    detachOk = converted.status == "applied_verified"
                               && ! ProjectController::isAliasClip(*alias)
                               && alias->getSequence().getNumNotes() == 2;
                }
            }
        }

        // Rolling MIDI capture: a note-on and note-off inside the last minute.
        if (auto* track = controller.addMidiTrack(uniqueName("Phase6 Retro MIDI"))) {
            session.clearRetrospectiveCapture();
            session.pushRetrospectiveMidiForTest(72, 110, true, 1.0);
            session.pushRetrospectiveMidiForTest(72, 0, false, 0.5);
            edit.getTransport().setPosition(
                edit.tempoSequence.toTime(te::BeatPosition::fromBeats(8.0)));

            const int before = track->getClips().size();
            auto captureArgs = makeObject();
            setProp(captureArgs, "trackId", track->itemID.toString());
            const auto captured = service.execute("record.captureLastTake", captureArgs);
            auto* clip = track->getClips().isEmpty() ? nullptr : track->getClips().getLast();
            midiCaptureOk = captured.status == "applied_verified"
                            && track->getClips().size() == before + 1
                            && clip != nullptr
                            && dynamic_cast<te::MidiClip*>(clip) != nullptr
                            && dynamic_cast<te::MidiClip*>(clip)->getSequence().getNumNotes() == 1;
        }

        // Rolling audio capture: a short burst inside the last minute.
        if (auto* track = controller.addAudioTrack(uniqueName("Phase6 Retro Audio"))) {
            session.clearRetrospectiveCapture();
            session.pushRetrospectiveAudioForTest(4800, 0.2f);

            const int before = track->getClips().size();
            auto captureArgs = makeObject();
            setProp(captureArgs, "trackId", track->itemID.toString());
            const auto captured = service.execute("record.captureLastTake", captureArgs);
            audioCaptureOk = captured.status == "applied_verified"
                             && track->getClips().size() == before + 1
                             && property(captured.readback, "kind").toString() == "audio";
        }

        check("Phase6_6C_AliasClipsPropagateEditsAndConvertToReal", aliasOk && detachOk);
        check("Phase6_6C_RetroactiveMidiAndAudioCapture", midiCaptureOk && audioCaptureOk);
    }

    // 6D. Track header state, catch playhead, undo history and screensets.
    {
        bool headerOk = false;
        bool hiddenOk = false;
        bool catchOk = false;
        bool undoWindowOk = false;
        bool screensetOk = false;

        if (auto* track = controller.addMidiTrack(uniqueName("Phase6 Header"))) {
            controller.setTrackPowered(*track, false);
            const bool poweredOff = ! controller.isTrackPowered(*track);
            controller.undo();
            const bool poweredBack = controller.isTrackPowered(*track);

            controller.setTrackProtected(*track, true);
            const bool protectedOn = controller.isTrackProtected(*track);
            controller.undo();
            const bool protectedOff = ! controller.isTrackProtected(*track);

            controller.setTrackColour(*track, 0xff3366aau);
            const bool colourSet = controller.getTrackColour(*track, 0) == 0xff3366aau;
            controller.undo();
            const bool colourBack = controller.getTrackColour(*track, 0) == 0;

            controller.setTrackPan(*track, -0.5f);
            const bool panSet = nearly(static_cast<double>(controller.getTrackPan(*track)), -0.5);
            controller.setTrackPan(*track, 0.0f);
            const bool panBack = nearly(static_cast<double>(controller.getTrackPan(*track)), 0.0);

            controller.setTrackHidden(*track, true);
            const bool hiddenSet = controller.isTrackHidden(*track)
                                   && ! controller.areHiddenTracksShown();
            controller.setShowHiddenTracks(true);
            hiddenOk = hiddenSet && controller.areHiddenTracksShown();
            controller.setShowHiddenTracks(false);

            headerOk = poweredOff && poweredBack && protectedOn && protectedOff && colourSet
                       && colourBack && panSet && panBack;
        }

        {
            NormaLookAndFeel laf;
            ArrangeTimelineComponent view(edit, controller, laf);
            view.setSize(1400, 900);
            view.setCatchPlayhead(false);
            const bool catchOff = ! view.isCatchPlayheadEnabled();
            view.setCatchPlayhead(true);
            catchOk = catchOff && view.isCatchPlayheadEnabled();

            UndoHistoryWindow history(edit, laf);
            const int rows = history.getRowCount();
            const int current = history.getCurrentRow();
            const bool jumped = current > 0 ? history.jumpToIndex(current - 1) : true;
            const bool restored = history.jumpToIndex(current);
            undoWindowOk = rows > 0 && jumped && restored && history.getRowText(0).isNotEmpty();
        }

        Screenset saved;
        saved.inspectorOpen = true;
        saved.mixerOpen = true;
        saved.pianoRollOpen = false;
        saved.rightPane = "visible";
        saved.zoom = 48.0;
        saved.scrollBeats = 12.0;
        ScreensetStore::save(edit, 4, saved);
        const auto loaded = ScreensetStore::load(edit, 4);
        screensetOk = loaded.has_value() && loaded->inspectorOpen && loaded->mixerOpen
                      && ! loaded->pianoRollOpen && loaded->rightPane == "visible"
                      && nearly(loaded->zoom, 48.0) && nearly(loaded->scrollBeats, 12.0);

        check("Phase6_6D_TrackHeaderControlsComplete", headerOk && hiddenOk);
        check("Phase6_6D_CatchPlayheadToggleAndUndoHistoryWindowAndScreensets",
              catchOk && undoWindowOk && screensetOk);
    }

    // 6E. Library names are cleaned for display, the raw id stays stable, the
    // category filter narrows rows and preview adds no undo.
    {
        LibraryManifest manifest;
        LibraryItem blackPearl;
        blackPearl.id = "black.pearl";
        blackPearl.name = "Black_Pearl_2023_repack";
        blackPearl.category = "Pianos";
        blackPearl.kind = LibraryItemKind::patch;
        manifest.addItem(blackPearl);

        LibraryItem redZeppelin;
        redZeppelin.id = "red.zeppelin";
        redZeppelin.name = "Red_Zeppelin_4x_sfz";
        redZeppelin.category = "Synths";
        redZeppelin.kind = LibraryItemKind::patch;
        manifest.addItem(redZeppelin);

        const auto* stored = manifest.findById("black.pearl");
        const bool namesOk = LibraryManifest::cleanDisplayName("Black_Pearl_2023_repack")
                                 == "Black Pearl"
                             && LibraryManifest::cleanDisplayName("Red_Zeppelin_4x_sfz")
                                    == "Red Zeppelin"
                             && stored != nullptr && stored->name == "Black_Pearl_2023_repack"
                             && manifest.search("pianos").size() == 1;

        MainComponent view(session);
        view.setSize(1280, 800);
        view.setLibraryViewForTest("All");
        const int allRows = view.getVisibleLibraryRowCountForTest();
        view.setLibraryCategoryFilterForTest("Acoustic Pianos");
        const int instrumentRows = view.getVisibleLibraryRowCountForTest();
        view.setLibraryCategoryFilterForTest("All");
        const int undoBefore = undoDepth(edit);
        const bool previewed = view.previewLibraryRowForTest(0);
        const bool previewOk = previewed && undoDepth(edit) == undoBefore;

        check("Phase6_6E_LibraryDisplayNamesCleanedAndCategorizedWithPreview",
              namesOk && allRows > 0 && instrumentRows > 0 && instrumentRows <= allRows
                  && previewOk);
    }

    // A.7. Link to Selection applies as the browser opens, and kit names read as words.
    {
        AudioSession linkSession(false);
        MainComponent view(linkSession);
        view.setSize(1280, 800);

        auto& linkEdit = linkSession.getEdit();
        auto& linkProject = linkSession.getProjectController();
        auto* audioTrack = te::getAudioTracks(linkEdit).isEmpty() ? nullptr
                                                                 : te::getAudioTracks(linkEdit)[0];
        auto* midiTrack = linkProject.addMidiTrack("UI34 Link MIDI");

        bool audioOpensEffects = false;
        bool midiOpensInstruments = false;

        if (audioTrack != nullptr && midiTrack != nullptr) {
            view.selectTrackForTest(te::getAudioTracks(linkEdit).indexOf(midiTrack));
            view.toggleLibraryPane();
            midiOpensInstruments = view.getLibraryViewForTest() == "Instruments";

            view.toggleLibraryPane();
            view.selectTrackForTest(te::getAudioTracks(linkEdit).indexOf(audioTrack));
            view.toggleLibraryPane();
            audioOpensEffects = view.getLibraryViewForTest() == "Effects";
        }

        check("UI34 A.7 Link to Selection opens the Library on the selected track's view",
              view.isLibraryLinkToSelectionForTest() && audioOpensEffects && midiOpensInstruments);

        LibraryItem namedKit;
        namedKit.id = "ui34.named.kit";
        namedKit.name = "Salamander Drumkit";
        namedKit.category = "Drums";
        namedKit.kind = LibraryItemKind::drumKit;
        namedKit.relativePath = "Drums/SalamanderDrumkit/ALL.sfz";

        LibraryManifest kitManifest;
        kitManifest.addItem(namedKit);
        const auto kitRows = LibraryManifest::visibleLibraryItems(kitManifest.items());
        const bool ownNameWins = kitRows.size() == 1 && kitRows[0].name == "Salamander Drumkit";
        const bool camelCaseReads = LibraryManifest::cleanDisplayName("SalamanderDrumkit")
                                        == "Salamander Drumkit"
                                    && LibraryManifest::cleanDisplayName("TR808") == "TR808";

        check("UI34 A.7 kit names come from the manifest, and CamelCase folders read as words",
              ownNameWins && camelCaseReads);
    }

    // 6F. Bounce completeness: numeric selection, the full delivery matrix,
    // deterministic noise shaping and MP3 plus M4A delivery.
    {
        auto exportEditPtr = te::Edit::createSingleTrackEdit(session.getEngine());
        auto& exportEdit = *exportEditPtr;
        auto* exportTrack = te::getAudioTracks(exportEdit).getFirst();

        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusPhase6Bounce_"
                                               + juce::String::toHexString(juce::File::getSpecialLocation(
                                                     juce::File::currentExecutableFile).getFullPathName().hashCode64()));
        tempDir.deleteRecursively();
        tempDir.createDirectory();
        const auto tone = tempDir.getChildFile("bounce_tone.wav");
        bool filesOk = exportTrack != nullptr && writeTestWav(tone, 440.0f, 2.0);

        if (filesOk) {
            auto clip = exportTrack->insertWaveClip(
                "Bounce Tone", tone,
                te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                     te::TimePosition::fromSeconds(2.0) },
                                   {} },
                false);
            filesOk = clip != nullptr;
        }

        ExportController exporter(exportEdit);
        bool rangeOk = false;
        bool matrixOk = false;
        bool ditherOk = false;
        bool lossyOk = false;
        bool m4aOk = false;

        if (filesOk) {
            ExportSettings selection;
            selection.format = ExportSettings::Format::wav;
            selection.bitDepth = 24;
            selection.sampleRate = 48000.0;
            selection.rangeMode = ExportSettings::RangeMode::selection;
            selection.useNumericRange = true;
            selection.rangeStartBeat = 2.0;
            selection.rangeEndBeat = 6.0;
            const auto selectionFile = tempDir.getChildFile("selection.wav");
            const auto selectionOutcome = exporter.exportTo(selectionFile, selection);

            double selectionSeconds = 0.0;

            if (selectionOutcome.success) {
                juce::AudioFormatManager formats;
                formats.registerBasicFormats();

                auto reader = std::unique_ptr<juce::AudioFormatReader>(
                    formats.createReaderFor(selectionFile));
                if (reader != nullptr)
                    selectionSeconds = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
            }

            rangeOk = selectionOutcome.success && std::abs(selectionSeconds - 2.0) < 0.05;

            const int depths[4] { 8, 16, 24, 32 };
            const double rates[5] { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 };
            matrixOk = true;

            for (const int depth : depths) {
                for (const double rate : rates) {
                    ExportSettings settings;
                    settings.format = ExportSettings::Format::wav;
                    settings.bitDepth = depth;
                    settings.sampleRate = rate;
                    settings.useNumericRange = true;
                    settings.rangeStartBeat = 0.0;
                    settings.rangeEndBeat = 1.0;
                    const auto file = tempDir.getChildFile("matrix_" + juce::String(depth) + "_"
                                                           + juce::String(static_cast<int>(rate))
                                                           + ".wav");
                    const auto outcome = exporter.exportTo(file, settings);
                    juce::AudioFormatManager formats;
                    formats.registerBasicFormats();
                    std::unique_ptr<juce::AudioFormatReader> reader(
                        formats.createReaderFor(file));
                    const bool headerOk = reader != nullptr
                                          && static_cast<int>(reader->bitsPerSample) == depth
                                          && std::abs(reader->sampleRate - rate) < 1.0
                                          && (depth == 32 ? reader->usesFloatingPointData
                                                          : ! reader->usesFloatingPointData);
                    matrixOk = matrixOk && outcome.success && headerOk;

                    if (! matrixOk)
                        break;
                }

                if (! matrixOk)
                    break;
            }

            // Noise shaping: each mode must differ, and 24 bit stays untouched.
            const auto ditherFile = [&tempDir](const juce::String& name) {
                return tempDir.getChildFile("dither_" + name + ".wav");
            };
            juce::MemoryBlock rendered[5];
            bool ditherRendered = true;

            for (int mode = 0; mode < 5; ++mode) {
                ExportSettings settings;
                settings.format = ExportSettings::Format::wav;
                settings.bitDepth = 16;
                settings.sampleRate = 48000.0;
                settings.useNumericRange = true;
                settings.rangeStartBeat = 0.0;
                settings.rangeEndBeat = 2.0;
                settings.ditherMode = static_cast<ExportSettings::DitherMode>(mode);
                const auto file = ditherFile(juce::String(mode));
                const auto outcome = exporter.exportTo(file, settings);
                ditherRendered = ditherRendered && outcome.success && file.loadFileAsData(rendered[mode]);
            }

            if (ditherRendered) {
                bool allDiffer = true;

                for (int a = 0; a < 5; ++a)
                    for (int b = a + 1; b < 5; ++b)
                        allDiffer = allDiffer
                                    && (rendered[a].getSize() != rendered[b].getSize()
                                        || std::memcmp(rendered[a].getData(), rendered[b].getData(),
                                                       rendered[a].getSize()) != 0);

                ExportSettings plain24;
                plain24.format = ExportSettings::Format::wav;
                plain24.bitDepth = 24;
                plain24.sampleRate = 48000.0;
                plain24.useNumericRange = true;
                plain24.rangeStartBeat = 0.0;
                plain24.rangeEndBeat = 2.0;
                const auto plainFile = ditherFile("plain24");
                const auto shaped24File = ditherFile("shaped24");
                const bool plainOk = exporter.exportTo(plainFile, plain24).success;
                plain24.ditherMode = ExportSettings::DitherMode::powr3;
                const bool shapedOk = exporter.exportTo(shaped24File, plain24).success;
                juce::MemoryBlock plainBytes;
                juce::MemoryBlock shapedBytes;
                const bool readOk = plainFile.loadFileAsData(plainBytes)
                                    && shaped24File.loadFileAsData(shapedBytes);
                const bool untouched = readOk && plainBytes == shapedBytes;
                ditherOk = allDiffer && plainOk && shapedOk && untouched;
            }

            // MP3 bitrates plus VBR, then M4A through Media Foundation.
            bool mp3Ok = true;
            juce::int64 lastSize = 0;

            for (const int bitrate : { 128, 320 }) {
                ExportSettings settings;
                settings.format = ExportSettings::Format::mp3;
                settings.mp3BitrateKbps = bitrate;
                settings.sampleRate = 48000.0;
                settings.useNumericRange = true;
                settings.rangeStartBeat = 0.0;
                settings.rangeEndBeat = 4.0;
                const auto file = tempDir.getChildFile("lossy_" + juce::String(bitrate) + ".mp3");
                const auto outcome = exporter.exportTo(file, settings);
                mp3Ok = mp3Ok && outcome.success && file.existsAsFile()
                        && file.getSize() > 512 && file.getSize() > lastSize;
                lastSize = file.getSize();
            }

            ExportSettings vbr;
            vbr.format = ExportSettings::Format::mp3;
            vbr.vbr = true;
            vbr.sampleRate = 48000.0;
            vbr.useNumericRange = true;
            vbr.rangeStartBeat = 0.0;
            vbr.rangeEndBeat = 4.0;
            const auto vbrFile = tempDir.getChildFile("lossy_vbr.mp3");
            mp3Ok = mp3Ok && exporter.exportTo(vbrFile, vbr).success
                    && vbrFile.existsAsFile();

            ExportSettings aac;
            aac.format = ExportSettings::Format::aacM4a;
            aac.bitDepth = 16;
            aac.mp3BitrateKbps = 256;
            aac.sampleRate = 48000.0;
            aac.useNumericRange = true;
            aac.rangeStartBeat = 0.0;
            aac.rangeEndBeat = 4.0;
            const auto m4aFile = tempDir.getChildFile("lossy.m4a");
            const auto m4aOutcome = exporter.exportTo(m4aFile, aac);
            bool m4aHeaderOk = false;

            if (m4aOutcome.success && m4aFile.existsAsFile() && m4aFile.getSize() > 1024) {
                juce::MemoryBlock header;
                m4aFile.loadFileAsData(header);
                const auto* bytes = static_cast<const char*>(header.getData());
                m4aHeaderOk = header.getSize() > 8u
                              && std::memcmp(bytes + 4, "ftyp", 4) == 0;
            }

            lossyOk = mp3Ok;
            m4aOk = m4aOutcome.success && m4aHeaderOk;
        }

        tempDir.deleteRecursively();

        check("Phase6_6F_BounceSelectionAndNumericRange", rangeOk);
        check("Phase6_6F_BitDepthAndSampleRateCompleteness", matrixOk);
        check("Phase6_6F_NoiseShapedPowRDitherDiffersDeterministically", ditherOk);
        check("Phase6_6F_Mp3BitratesAndVbr", lossyOk);
        check("Phase6_6F_AacM4aExport", m4aOk);
        juce::ignoreUnused(rangeOk);
    }

    // Audit32 8.3: typed loading, Return and Ctrl+Return, and one-step undo.
    {
        AudioSession libSession(false);
        MainComponent view(libSession);
        view.setSize(1280, 800);
        view.setHeadlessDialogMode(true);

        auto& libEdit = libSession.getEdit();
        auto& libProject = libSession.getProjectController();
        const auto tracks = te::getAudioTracks(libEdit);
        auto* audioTrack = tracks.isEmpty() ? nullptr : tracks[0];
        auto* midiTrack = tracks.size() > 1 ? tracks[1] : nullptr;

        if (audioTrack != nullptr && midiTrack != nullptr
            && ProjectController::isMidiTrack(*midiTrack)) {
            view.setLibraryViewForTest("All");

            // A vocal chain on a MIDI track changes nothing and says why.
            view.selectTrackForTest(1);
            const int midiPluginsBefore = midiTrack->pluginList.size();
            view.selectLibraryRowForTest(0);
            const bool chainRefused = ! view.applyLibrarySelectionForTest();
            const bool midiUnchanged = midiTrack->pluginList.size() == midiPluginsBefore;
            const bool audioReason = view.getLastNoticeForTest().containsIgnoreCase("audio track");

            check("Audit32 8.3 a vocal chain on a MIDI track changes nothing and reports why",
                  chainRefused && midiUnchanged && audioReason);

            // An instrument on an audio track changes nothing.
            view.selectTrackForTest(0);
            view.selectLibraryRowForTest(3);
            const bool instrumentRefused = ! view.applyLibrarySelectionForTest();
            const bool audioUnchanged =
                audioTrack->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() == nullptr;
            const bool instrumentReason = view.getLastNoticeForTest()
                                              .containsIgnoreCase("instrument track");

            check("Audit32 8.3 an instrument patch on an audio track changes nothing",
                  instrumentRefused && audioUnchanged && instrumentReason);

            // The notice's button adds the track the sound needs, with the sound on it, in one step.
            {
                const int before = te::getAudioTracks(libEdit).size();
                const bool offered = view.runNoticeActionForTest();
                const auto after = te::getAudioTracks(libEdit);
                auto* added = after.size() == before + 1 ? after.getLast() : nullptr;
                const bool hasSound = added != nullptr
                                      && added->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() != nullptr;
                const bool oneUndo = libProject.undo() && te::getAudioTracks(libEdit).size() == before;
                check("Library: a sound for the other kind of track can bring its own track",
                      offered && hasSound && oneUndo);
            }

            // The chain on a fresh audio track loads as one undo step.
            auto* chainTrack = libProject.addAudioTrack("Audit32 Chain");
            const auto tracksWithChain = te::getAudioTracks(libEdit);
            view.selectTrackForTest(tracksWithChain.indexOf(chainTrack));
            view.selectLibraryRowForTest(0);

            const int pluginsBeforeLoad = chainTrack != nullptr ? chainTrack->pluginList.size() : -1;
            const int undoBefore = libEdit.getUndoManager().getUndoDescriptions().size();
            const bool chainLoaded = chainTrack != nullptr && view.applyLibrarySelectionForTest();
            const int pluginsAfterLoad = chainTrack != nullptr ? chainTrack->pluginList.size() : -1;
            const int undoAfter = libEdit.getUndoManager().getUndoDescriptions().size();
            const bool undone = libProject.undo();
            const bool undoSingle = undone
                                    && chainTrack != nullptr
                                    && chainTrack->pluginList.size() == pluginsBeforeLoad
                                    && libEdit.getUndoManager().getUndoDescriptions().size()
                                           == undoBefore;

            check("Audit32 8.3 one Undo removes a loaded patch completely"
                      + (chainLoaded && pluginsAfterLoad > pluginsBeforeLoad && undoAfter == undoBefore + 1
                             && undoSingle
                         ? juce::String()
                         : juce::String(" loaded=") + juce::String(static_cast<int>(chainLoaded))
                               + " plugins=" + juce::String(pluginsBeforeLoad) + "/"
                               + juce::String(pluginsAfterLoad)
                               + " undo=" + juce::String(undoBefore) + "/" + juce::String(undoAfter)),
                  chainLoaded && pluginsAfterLoad > pluginsBeforeLoad && undoAfter == undoBefore + 1
                      && undoSingle);

            // Return makes a new MIDI track carrying the selected instrument, in one step.
            if (! view.isLibraryVisible())
                view.getCommandRegistry().invoke("kantus.view.toggleLibrary");

            view.selectTrackForTest(1);
            view.setLibraryViewForTest("All");
            view.selectLibraryRowForTest(3);
            const int trackCountBefore = te::getAudioTracks(libEdit).size();
            const bool returnHandled =
                view.handleLibraryListKeyForTest(juce::KeyPress(juce::KeyPress::returnKey));
            const auto afterReturn = te::getAudioTracks(libEdit);
            auto* newTrack = afterReturn.size() == trackCountBefore + 1 ? afterReturn.getLast() : nullptr;
            const bool newTrackOk = returnHandled && newTrack != nullptr
                                    && ProjectController::isMidiTrack(*newTrack)
                                    && newTrack->pluginList
                                           .findFirstPluginOfType<StarterInstrumentPlugin>()
                                           != nullptr;
            const bool returnUndone = libProject.undo()
                                      && te::getAudioTracks(libEdit).size() == trackCountBefore;

            check("Audit32 8.3 Return creates an instrument track with the patch and one Undo reverts",
                  newTrackOk && returnUndone);
        } else {
            check("Audit32 8.3 typed Library loads need one audio and one MIDI track", false);
        }
    }
}

} // namespace kantus::tests
