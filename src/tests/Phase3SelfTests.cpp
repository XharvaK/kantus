#include "tests/Phase3SelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/CommentStore.h"
#include "engine/LoopbackServer.h"
#include "engine/ArrangementController.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "engine/TempoMapController.h"
#include "app/McpServerMain.h"
#include "ui/NotesPaneComponent.h"
#include "ui/RightPaneHost.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <cmath>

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

void removeAllMarkers(te::Edit& edit)
{
    for (const auto& marker : MarkerController::getMarkers(edit))
        MarkerController::remove(edit, marker.markerId);
}

const MarkerController::MarkerInfo* findMarkerByName(const std::vector<MarkerController::MarkerInfo>& markers,
                                                      const juce::String& name)
{
    for (const auto& marker : markers)
        if (marker.name == name)
            return &marker;

    return nullptr;
}

bool writePhase3Wav(const juce::File& file, double seconds, double sampleRate)
{
    file.deleteFile();
    juce::WavAudioFormat wav;
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);

    if (! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(sampleRate)
                                .withNumChannels(1)
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    const int samples = static_cast<int>(std::lround(seconds * sampleRate));
    juce::AudioBuffer<float> buffer(1, samples);

    for (int i = 0; i < samples; ++i)
        buffer.setSample(0, i,
                         0.2f * std::sin(juce::MathConstants<float>::twoPi * 440.0f
                                         * static_cast<float>(i) / static_cast<float>(sampleRate)));

    return writer->writeFromAudioSampleBuffer(buffer, 0, samples);
}

double phase3FileSeconds(const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

    if (reader == nullptr || reader->sampleRate <= 0.0)
        return 0.0;

    return static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
}

// Reads the first `samples` mono samples of a file and returns their value range.
// Mono 24 bit file of one constant value. A take head of 0.5 continues a ring whose post-punch blocks are 0.5.
bool writePhase3ConstantWav(const juce::File& file, double seconds, double sampleRate, float value)
{
    file.deleteFile();
    juce::WavAudioFormat wav;
    auto fileStream = std::make_unique<juce::FileOutputStream>(file);

    if (! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream,
                            juce::AudioFormatWriterOptions()
                                .withSampleRate(sampleRate)
                                .withNumChannels(1)
                                .withBitsPerSample(24)));

    if (writer == nullptr)
        return false;

    const int samples = static_cast<int>(std::lround(seconds * sampleRate));
    juce::AudioBuffer<float> buffer(1, samples);

    for (int i = 0; i < samples; ++i)
        buffer.setSample(0, i, value);

    return writer->writeFromAudioSampleBuffer(buffer, 0, samples);
}

juce::Range<float> phase3LeadingRange(const juce::File& file, int samples)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

    if (reader == nullptr || reader->lengthInSamples < samples)
        return {};

    juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels), samples);
    reader->read(&buffer, 0, samples, 0, true, true);
    return buffer.findMinMax(0, 0, samples);
}

// A section lasts until the next one, for the lane and for whoever follows it (the players, Write a
// Part). One added without a length gets eight bars, or the rest of the section it stands in.
void testSectionLengths(const CheckFn& check)
{
    AudioSession own(false); // in 4/4 throughout
    auto& edit = own.getEdit();
    CommandService service(own);
    MarkerController::setGlobalTracksVisible(edit, false);
    const auto addSection = [&](const juce::String& name, double beat) {
        auto args = makeObject();
        setProp(args, "name", name);
        setProp(args, "kind", "section");
        setProp(args, "beat", beat);
        return service.execute("marker.add", args).status == "applied_verified";
    };
    const auto lengths = [&edit] {
        juce::StringArray text;
        for (const auto& section : MarkerController::getSectionMarkers(edit))
            text.add(juce::String(juce::roundToInt(section.lengthBeats)));
        return text.joinIntoString(",");
    };
    const bool verse = addSection("Verse", 0.0) && lengths() == "32";
    const bool chorus = addSection("Chorus", 16.0) && lengths() == "16,16";
    const bool bridge = addSection("Bridge", 32.0) && lengths() == "16,16,32";
    const bool same = [&] {
        const auto drawn = ArrangementController::getSections(edit);
        const auto stored = MarkerController::getSectionMarkers(edit);
        bool equal = drawn.size() == stored.size();
        for (std::size_t i = 0; equal && i < drawn.size(); ++i)
            equal = std::abs(drawn[i].endBeat - drawn[i].startBeat - stored[i].lengthBeats) < 0.001;
        return equal;
    }();
    // Auris makes the Verse two bars shorter: the Chorus starts there, and nothing is left between them.
    auto shorter = makeObject();
    setProp(shorter, "markerId", MarkerController::getSectionMarkers(edit).front().markerId);
    setProp(shorter, "lengthBeats", 8.0);
    const bool resized = service.execute("marker.resize", shorter).status == "applied_verified" && lengths() == "8,24,32";
    edit.getUndoManager().undo();
    check("Sections: a new length moves the start of the next section, and one Undo brings both back",
          resized && lengths() == "16,16,32");

    check("Sections: a section lasts until the next one for everybody" + (verse && chorus && bridge && same ? juce::String() : " " + lengths()),
          verse && chorus && bridge && same && MarkerController::areGlobalTracksVisible(edit));
}

} // namespace

void runPhase3SelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    CommandService service(session);

    const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("KantusPhase3_"
                                                 + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();

    // 3A. Marker colour and multi-line text survive a save and reload, and each
    // change is one undo step. The Text column is exposed by the model too.
    {
        removeAllMarkers(edit);
        const auto added = MarkerController::add(edit, "Colour Marker", 1.0, 0.0, MarkerController::Kind::flag);
        const int markerId = added.markerId;
        const juce::uint32 colour = 0xff3b82f6u;
        const juce::String notes = "First line\nSecond line";

        const auto colourResult = MarkerController::setColor(edit, markerId, colour);
        const bool oneStep = edit.getUndoManager().getUndoDescription() == "Set Marker Colour";
        const auto notesResult = MarkerController::setNotes(edit, markerId, notes);

        const auto markers = MarkerController::getMarkers(edit);
        const auto* marker = findMarkerByName(markers, "Colour Marker");
        const bool inMemory = colourResult.ok
                              && notesResult.ok
                              && oneStep
                              && marker != nullptr
                              && marker->colorArgb == colour
                              && marker->text == notes;

        const auto json = MarkerController::toJson(edit);
        const auto* markerArray = property(json, "markers").getArray();
        bool jsonOk = false;

        if (markerArray != nullptr)
        {
            for (const auto& entry : *markerArray)
            {
                if (property(entry, "name").toString() == "Colour Marker")
                {
                    jsonOk = static_cast<juce::uint32>(static_cast<juce::int64>(property(entry, "color")))
                                 == colour
                             && property(entry, "text").toString() == notes;
                }
            }
        }

        const auto bundle = tempDir.getChildFile("MarkerRoundTrip.kantus");
        const bool saved = session.getProjectController().writeProjectBundle(bundle, false);
        auto reloaded = session.getProjectController().loadProjectBundle(bundle);
        bool persisted = false;

        if (reloaded != nullptr)
        {
            const auto loadedMarkers = MarkerController::getMarkers(*reloaded);
            const auto* loadedMarker = findMarkerByName(loadedMarkers, "Colour Marker");
            persisted = loadedMarker != nullptr
                        && loadedMarker->colorArgb == colour
                        && loadedMarker->text == notes
                        && loadedMarker->kind == MarkerController::Kind::flag;
        }

        // The marker edits above are direct (human) changes, so the agent undo needs force (audit L7).
        auto undoArgs = makeObject();
        setProp(undoArgs, "force", true);
        const bool undoOk = service.execute("history.undo", undoArgs).status == "applied";

        check("Phase3_3A_MarkerColorAndNotesPersist",
              inMemory && jsonOk && saved && persisted && undoOk);
    }

    testSectionLengths(check);

    // 3A. Number jump and lane visibility persist in the Edit state.
    {
        removeAllMarkers(edit);
        MarkerController::add(edit, "One", 2.0);
        MarkerController::add(edit, "Two", 4.0);
        MarkerController::add(edit, "Three", 6.0);

        session.setPositionBeats(0.0);
        const auto jump = service.execute("marker.gotoByNumber",
                                          [&] {
                                              auto args = makeObject();
                                              setProp(args, "number", 2);
                                              return args;
                                          }());
        const double playhead = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();

        auto badArgs = makeObject();
        setProp(badArgs, "number", 10);
        const auto badJump = service.execute("marker.gotoByNumber", badArgs);

        const bool jumpOk = jump.status == "applied"
                            && std::abs(playhead - 4.0) < 0.001
                            && badJump.status == "rejected";

        std::atomic<bool> laneValue { true };
        auto laneArgs = makeObject();
        setProp(laneArgs, "visible", false);
        const auto laneSet = service.execute("marker.setLaneVisible", laneArgs);
        const bool hidden = ! MarkerController::isLaneVisible(edit);
        laneValue.store(hidden);

        const auto bundle = tempDir.getChildFile("MarkerLane.kantus");
        const bool saved = session.getProjectController().writeProjectBundle(bundle, false);
        auto reloaded = session.getProjectController().loadProjectBundle(bundle);
        const bool persisted = reloaded != nullptr && ! MarkerController::isLaneVisible(*reloaded);

        check("Phase3_3A_MarkerGotoNumberAndLaneToggle",
              jumpOk && laneSet.status == "applied_verified" && laneValue.load() && saved && persisted);
        check("Phase3_3A_MarkerGotoNumber", jumpOk);
        check("Phase3_3A_MarkerLaneCommand", laneSet.status == "applied_verified" && hidden);
        check("Phase3_3A_MarkerLanePersist", saved && persisted);

        // Restore the lane for the following UI tests.
        MarkerController::setLaneVisible(edit, true);
    }

    // 3B. Marker flags stand in the Sections lane: chip selection, inline rename, delete and hide.
    {
        removeAllMarkers(edit);
        MarkerController::setGlobalTracksVisible(edit, true);
        MarkerController::setLaneVisible(edit, true);
        const auto section = MarkerController::add(edit, "Lane Section", 0.0, 32.0);

        NormaLookAndFeel look;
        ArrangeTimelineComponent arrange(edit, session.getProjectController(), look);
        arrange.setSize(1440, 800);
        arrange.refreshFromEdit();

        const int plainHeight = arrange.getArrangementLaneBounds().getHeight();
        const bool noStrip = plainHeight > 0 && arrange.getMarkerFlagStripBounds().isEmpty();

        const auto added = MarkerController::add(edit, "Lane Marker", 3.0, 0.0, MarkerController::Kind::flag);
        const int markerId = added.markerId;
        arrange.refreshFromEdit();

        const auto lane = arrange.getArrangementLaneBounds();
        const auto strip = arrange.getMarkerFlagStripBounds();
        const auto blocks = arrange.getSectionBlocksBounds();
        const bool stripOk = ! strip.isEmpty() && lane.contains(strip) && lane.contains(blocks)
                             && ! strip.intersects(blocks) && blocks.getHeight() == plainHeight;

        auto* marker = MarkerController::findMarker(edit, markerId);
        const auto chip = marker != nullptr ? arrange.getMarkerChipRect(*marker)
                                            : juce::Rectangle<int>{};
        auto* sectionClip = MarkerController::findMarker(edit, section.markerId);
        const auto block = sectionClip != nullptr ? arrange.getMarkerChipRect(*sectionClip)
                                                  : juce::Rectangle<int>{};
        arrange.setSelectedMarkerIdForTest(markerId);
        const bool chipOk = strip.contains(chip) && blocks.contains(block.getCentre())
                            && arrange.getSelectedMarkerIdForTest() == markerId;

        arrange.beginMarkerRenameForTest(markerId);
        const bool editing = arrange.isMarkerRenameActiveForTest();
        arrange.commitMarkerRenameForTest("Renamed Lane Marker");
        const auto renamed = MarkerController::findMarker(edit, markerId);
        const bool renameOk = editing && renamed != nullptr
                              && renamed->getName() == "Renamed Lane Marker";

        MarkerController::setLaneVisible(edit, false);
        arrange.refreshFromEdit();
        const bool hiddenOk = arrange.getMarkerFlagStripBounds().isEmpty()
                              && arrange.getArrangementLaneBounds().getHeight() == plainHeight;
        MarkerController::setLaneVisible(edit, true);
        arrange.refreshFromEdit();
        const bool shownOk = ! arrange.getMarkerFlagStripBounds().isEmpty();

        arrange.deleteSelectedMarkerForTest();
        const bool deleteOk = MarkerController::findMarker(edit, markerId) == nullptr
                              && MarkerController::findMarker(edit, section.markerId) != nullptr;

        check("Phase3_3B_MarkerFlagsStandInTheSectionsLaneAndHide",
              noStrip && stripOk && chipOk && hiddenOk && shownOk);
        check("Phase3_3B_MarkerSelectRenameDelete",
              chipOk && renameOk && deleteOk);
    }

    // 7.14. Global Tracks are hidden by default; G shows the Tempo, Signature and Sections lanes.
    // The Autopunch strip takes height only while Autopunch is on.
    {
        auto localEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController localController(session.getEngine(), *localEdit);
        MarkerController::setLaneVisible(*localEdit, true);
        MarkerController::add(*localEdit, "Intro", 0.0);
        TempoMapController localMap(*localEdit);
        localMap.setSignatureAtBeat(localMap.getBeatForBarNumber(2), 3, 4);
        localMap.setTempoAtBeat(localMap.getBeatForBarNumber(2), 100.0);

        NormaLookAndFeel look;
        ArrangeTimelineComponent arrange(*localEdit, localController, look);
        arrange.setSize(1440, 800);
        arrange.resized();

        const int baseRulerH = static_cast<int>(norma::core::space::s20 + norma::core::space::s2
                                                + norma::core::space::s20);
        const bool hiddenByDefault = ! MarkerController::areGlobalTracksVisible(*localEdit)
                                     && arrange.getTempoLaneBoundsForTest().isEmpty()
                                     && arrange.getSignatureLaneBoundsForTest().isEmpty()
                                     && arrange.getArrangementLaneBounds().isEmpty()
                                     && arrange.getRulerHeightForTest() == baseRulerH;

        MarkerController::setGlobalTracksVisible(*localEdit, true);
        arrange.refreshFromEdit();
        const bool shown = ! arrange.getTempoLaneBoundsForTest().isEmpty()
                           && ! arrange.getSignatureLaneBoundsForTest().isEmpty()
                           && ! arrange.getArrangementLaneBounds().isEmpty()
                           && arrange.getRulerHeightForTest()
                                  == baseRulerH + static_cast<int>(norma::core::space::s20 * 2.0f);

        const bool punchOff = arrange.getPunchStripBounds().isEmpty();
        PunchController::setRange(*localEdit, nullptr, 2.0, 6.0);
        PunchController::setEnabled(*localEdit, nullptr, true);
        arrange.refreshFromEdit();
        const bool punchOn = arrange.getPunchStripBounds().getHeight()
                             == static_cast<int>(norma::core::space::s20);
        PunchController::setEnabled(*localEdit, nullptr, false);
        arrange.refreshFromEdit();
        const bool punchOffAgain = arrange.getPunchStripBounds().isEmpty();

        check("Audit32 7.14 Global Tracks are hidden by default and show Tempo, Signature and Sections",
              hiddenByDefault && shown);
        check("Audit32 7.14 the Autopunch strip takes height only while Autopunch is on",
              punchOff && punchOn && punchOffAgain);
    }

    // 3C. A note anchor reports exact, then moved after the note moves, then
    // lost after the note is deleted. The comments file also lives inside a
    // saved .kantus bundle.
    {
        CommentStore::setOverridePathForTests({});

        auto anchorEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController anchorController(session.getEngine(), *anchorEdit);
        auto* anchorTrack = anchorController.addMidiTrack("Comment Anchor");
        te::MidiClip* midi = nullptr;
        te::EditItemID clipItemId;

        if (anchorTrack != nullptr) {
            auto clip = anchorTrack->insertMIDIClip(
                "Line",
                te::TimeRange(te::TimePosition::fromSeconds(0.0),
                              te::TimePosition::fromSeconds(4.0)),
                nullptr);
            midi = dynamic_cast<te::MidiClip*>(clip.get());

            if (midi != nullptr) {
                clipItemId = midi->itemID;
                midi->getSequence().addNote(60,
                                            te::BeatPosition::fromBeats(1.0),
                                            te::BeatDuration::fromBeats(1.0),
                                            100,
                                            0,
                                            nullptr);
            }
        }

        const auto commentsPath = tempDir.getChildFile("anchor-comments.jsonl");
        commentsPath.deleteFile();
        CommentStore store(*anchorEdit, commentsPath);

        CommentStore::Anchor anchor;
        anchor.kind = "notes";
        anchor.trackId = anchorTrack != nullptr ? anchorTrack->itemID.toString() : juce::String();
        anchor.clipId = clipItemId.toString();
        anchor.startBeat = 1.0;
        anchor.endBeat = 2.0;

        if (midi != nullptr) {
            for (auto* note : midi->getSequence().getNotes()) {
                if (note == nullptr)
                    continue;

                anchor.noteTuples.push_back({
                    juce::roundToInt(note->getStartBeat().inBeats() * 960.0),
                    juce::roundToInt(note->getLengthBeats().inBeats() * 960.0),
                    note->getNoteNumber()
                });
            }
        }

        const auto commentId = store.add("Tighten this line", "Owner", anchor);
        const auto* exact = store.find(commentId);
        const bool exactOk = midi != nullptr
                             && exact != nullptr
                             && exact->anchorState == "exact"
                             && std::abs(exact->anchor.startBeat - 1.0) < 0.01
                             && std::abs(exact->anchor.endBeat - 2.0) < 0.01;

        if (midi != nullptr && midi->getSequence().getNumNotes() > 0)
            midi->getSequence().getNote(0)->setStartAndLength(
                te::BeatPosition::fromBeats(5.0),
                te::BeatDuration::fromBeats(1.0),
                &anchorEdit->getUndoManager());

        store.resolveAnchors();
        const auto* moved = store.find(commentId);
        const bool movedOk = midi != nullptr
                             && moved != nullptr
                             && moved->anchorState == "moved"
                             && std::abs(moved->anchor.startBeat - 5.0) < 0.01
                             && std::abs(moved->anchor.endBeat - 6.0) < 0.01;

        if (midi != nullptr && midi->getSequence().getNumNotes() > 0)
            midi->getSequence().removeNote(*midi->getSequence().getNote(0),
                                           &anchorEdit->getUndoManager());

        store.resolveAnchors();
        const auto* lost = store.find(commentId);
        CommentStore reloaded(*anchorEdit, commentsPath);
        reloaded.resolveAnchors();
        const auto* reloadedLost = reloaded.find(commentId);
        const bool lostOk = lost != nullptr
                            && lost->anchorState == "lost"
                            && reloadedLost != nullptr
                            && reloadedLost->anchorState == "lost";

        const auto bundle = tempDir.getChildFile("AnchorBundle.kantus");
        const bool saved = anchorController.writeProjectBundle(bundle, true);
        const auto expectedBundleFile = bundle.getChildFile("comments.jsonl");
        const bool bundlePathOk = saved
                                  && CommentStore::pathForEdit(*anchorEdit)
                                         == expectedBundleFile;
        CommentStore bundleStore(*anchorEdit, expectedBundleFile);
        bundleStore.add("Bundle note", "Owner", CommentStore::Anchor {});
        const bool bundleFileOk = expectedBundleFile.existsAsFile();

        check("Phase3_3C_CommentAnchorResolutionExactMovedLost",
              exactOk && movedOk && lostOk && bundlePathOk && bundleFileOk);
    }

    // 3C. Every comment command applies, the JSONL store reflects it, the MCP
    // marker tool exposes the ops and SSE carries added and resolved.
    {
        const auto commandPath = tempDir.getChildFile("command-comments.jsonl");
        commandPath.deleteFile();
        CommentStore::setOverridePathForTests(commandPath);
        LoopbackServer::takeQueuedEventsForTests();

        auto addArgs = makeObject();
        setProp(addArgs, "body", "Automation pass");
        auto anchor = makeObject();
        setProp(anchor, "kind", "timeline");
        setProp(anchor, "startBeat", 2.0);
        setProp(anchor, "endBeat", 4.0);
        setProp(addArgs, "anchor", anchor);

        const auto add = service.execute("comment.add", addArgs);
        const auto commentId = property(add.readback, "id").toString();
        const auto addEvents = LoopbackServer::takeQueuedEventsForTests();
        bool addedEvent = false;

        for (const auto& event : addEvents)
            addedEvent = addedEvent
                         || (event.first == "comment.added"
                             && property(event.second, "id").toString() == commentId);

        auto listArgs = makeObject();
        setProp(listArgs, "filter", "all");
        const auto list = service.execute("comment.list", listArgs);
        bool listed = false;

        if (const auto* comments = property(list.readback, "comments").getArray()) {
            for (const auto& entry : *comments) {
                if (property(entry, "id").toString() == commentId)
                    listed = static_cast<bool>(property(entry, "body").toString()
                                                   == "Automation pass");
            }
        }

        auto replyArgs = makeObject();
        setProp(replyArgs, "id", commentId);
        setProp(replyArgs, "body", "One more listen");
        const auto replyResult = service.execute("comment.reply", replyArgs);

        auto idArgs = makeObject();
        setProp(idArgs, "id", commentId);
        const auto resolve = service.execute("comment.resolve", idArgs);
        const auto resolveEvents = LoopbackServer::takeQueuedEventsForTests();
        bool resolvedEvent = false;

        for (const auto& event : resolveEvents)
            resolvedEvent = resolvedEvent
                            || (event.first == "comment.resolved"
                                && property(event.second, "id").toString() == commentId);

        const auto reopen = service.execute("comment.reopen", idArgs);

        CommentStore commandStore(session.getEdit(), commandPath);
        const auto* stored = commandStore.find(commentId);
        const bool storeOk = stored != nullptr
                             && stored->replies.size() == 1
                             && stored->status == "open";

        const auto deleteResult = service.execute("comment.delete", idArgs);
        CommentStore afterDelete(session.getEdit(), commandPath);

        const auto mcpResponse = processLine(
            R"({"jsonrpc":"2.0","id":770,"method":"tools/list","params":{}})", session, false);
        const auto mcpText = juce::JSON::toString(mcpResponse, false);
        const bool mcpExposed = mcpText.contains("comment.add")
                                && mcpText.contains("comment.resolve")
                                && mcpText.contains("comment.reopen");

        check("Phase3_3C_CommentCommandsAndResolve",
              add.status == "applied_verified"
                  && commentId.isNotEmpty()
                  && addedEvent
                  && listed
                  && replyResult.status == "applied_verified"
                  && resolve.status == "applied_verified"
                  && resolvedEvent
                  && reopen.status == "applied_verified"
                  && storeOk
                  && deleteResult.status == "applied_verified"
                  && afterDelete.find(commentId) == nullptr
                  && mcpExposed);
    }

    // 3C. The Notes pane lists and filters comments, replies, resolves and
    // reopens, and the arrange comment pins jump and select the anchored clip.
    {
        const auto uiPath = tempDir.getChildFile("ui-comments.jsonl");
        uiPath.deleteFile();
        CommentStore::setOverridePathForTests(uiPath);

        auto uiEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController uiController(session.getEngine(), *uiEdit);
        auto* uiTrack = uiController.addMidiTrack("Notes UI");
        te::MidiClip* uiClip = nullptr;

        if (uiTrack != nullptr) {
            auto clip = uiTrack->insertMIDIClip(
                "Comp",
                te::TimeRange(te::TimePosition::fromSeconds(0.0),
                              te::TimePosition::fromSeconds(4.0)),
                nullptr);
            uiClip = dynamic_cast<te::MidiClip*>(clip.get());

            if (uiClip != nullptr)
                uiClip->getSequence().addNote(64,
                                              te::BeatPosition::fromBeats(0.0),
                                              te::BeatDuration::fromBeats(2.0),
                                              100,
                                              0,
                                              nullptr);
        }

        CommentStore uiStore(*uiEdit, uiPath);
        CommentStore::Anchor openAnchor;
        openAnchor.kind = "timeline";
        openAnchor.startBeat = 2.0;
        openAnchor.endBeat = 4.0;
        const auto openId = uiStore.add("First note", "Owner", openAnchor);

        CommentStore::Anchor resolvedAnchor;
        resolvedAnchor.kind = "timeline";
        resolvedAnchor.startBeat = 8.0;
        resolvedAnchor.endBeat = 10.0;
        const auto resolvedId = uiStore.add("Second note", "Owner", resolvedAnchor);
        uiStore.resolve(resolvedId);
        uiStore.reply(openId, "Owner", "Initial reply");

        CommentStore::Anchor clipAnchor;
        clipAnchor.kind = "clip";
        clipAnchor.trackId = uiTrack != nullptr ? uiTrack->itemID.toString() : juce::String();
        clipAnchor.clipId = uiClip != nullptr ? uiClip->itemID.toString() : juce::String();
        clipAnchor.startBeat = 0.0;
        clipAnchor.endBeat = 8.0;
        const auto clipCommentId = uiStore.add("Comp note", "Owner", clipAnchor);

        NormaLookAndFeel look;
        RightPaneHost host(*uiEdit, uiController, look);
        host.setSize(360, 720);
        host.openPane(RightPaneHost::Pane::notes);

        auto* notes = host.getNotesPane();
        const int openCount = static_cast<int>(uiStore.list("open").size());
        const int resolvedCount = static_cast<int>(uiStore.list("resolved").size());
        const int allCount = static_cast<int>(uiStore.list("all").size());

        notes->setFilter(NotesPaneComponent::Filter::open);
        const bool openFilterOk = notes->getVisibleCommentCount() == openCount;
        notes->setFilter(NotesPaneComponent::Filter::resolved);
        const bool resolvedFilterOk = notes->getVisibleCommentCount() == resolvedCount;
        notes->setFilter(NotesPaneComponent::Filter::all);
        const bool allFilterOk = notes->getVisibleCommentCount() == allCount;

        const bool selected = notes->selectCommentById(openId);
        const bool replied = notes->replySelected("Second reply");
        const bool resolved = notes->resolveSelected();
        const bool reopened = notes->reopenSelected();

        CommentStore uiReloaded(*uiEdit, uiPath);
        const auto* storedOpen = uiReloaded.find(openId);
        const bool replyOk = storedOpen != nullptr && storedOpen->replies.size() == 2;
        const bool resolveOk = storedOpen != nullptr && storedOpen->status == "open";

        check("Phase3_3C_RightPaneNotesHostsCommentsUi",
              host.getActivePane() == RightPaneHost::Pane::notes
                  && notes != nullptr
                  && notes->isVisible()
                  && openFilterOk
                  && resolvedFilterOk
                  && allFilterOk
                  && selected
                  && replied
                  && resolved
                  && reopened
                  && replyOk
                  && resolveOk);

        double jumpedBeat = -1.0;
        juce::String jumpedClipId;
        host.onJumpToComment = [&jumpedBeat, &jumpedClipId](double startBeat,
                                                             const juce::String& clipId) {
            jumpedBeat = startBeat;
            jumpedClipId = clipId;
        };

        int openRow = -1;

        for (int row = 0; row < notes->getVisibleCommentCount(); ++row) {
            if (notes->getCommentIdAt(row) == openId) {
                openRow = row;
                break;
            }
        }

        const bool jumped = notes->selectRowForTest(openRow);
        uiEdit->getTransport().setPosition(te::TimePosition::fromSeconds(0.0));

        ArrangeTimelineComponent arrange(*uiEdit, uiController, look);
        arrange.setSize(1440, 800);
        arrange.refreshFromEdit();

        juce::String pinClicked;
        arrange.onCommentPinClicked = [&pinClicked](const juce::String& id) { pinClicked = id; };

        const auto openPin = arrange.getCommentPinRect(openId);
        const auto clipPin = arrange.getCommentPinRect(clipCommentId);
        const bool pinsOk = arrange.getCommentPinCount() == allCount
                            && ! openPin.isEmpty()
                            && ! clipPin.isEmpty()
                            && arrange.findCommentPinAt(openPin.getCentre()) == openId
                            && arrange.activateCommentPinForTest(clipCommentId)
                            && pinClicked == clipCommentId;

        arrange.revealCommentAnchor(clipAnchor.startBeat, clipAnchor.clipId);
        const bool clipSelected = uiClip != nullptr
                                  && arrange.isClipSelectedForTest(uiClip->itemID);
        const double transportBeat = uiEdit->tempoSequence
                                         .toBeats(uiEdit->getTransport().getPosition())
                                         .inBeats();

        check("Phase3_3C_TimelinePinsJumpAndSelectClip",
              jumped
                  && std::abs(jumpedBeat - 2.0) < 0.01
                  && std::abs(transportBeat - clipAnchor.startBeat) < 0.01
                  && jumpedClipId.isEmpty()
                  && pinsOk
                  && clipSelected);
    }

    // 3D. Quick Punch-In is a record setting, independent of Autopunch, and the
    // rolling ring keeps the pre-roll before the punch-in beat.
    {
        auto& transport = edit.getTransport();
        PunchController::setAllowQuickPunchIn(edit, nullptr, true);

        const auto settings = PunchController::getSettings(edit);
        const bool settingOk = PunchController::getAllowQuickPunchIn(edit)
                               && settings.allowQuickPunchIn
                               && PunchController::shouldQuickPunch(settings, true)
                               && ! PunchController::shouldQuickPunch(settings, false);

        const auto recordState = edit.state.getChildWithName(
            juce::Identifier("kantusRecordSettings"));
        const bool persisted = recordState.isValid()
                               && static_cast<bool>(
                                   recordState.getProperty("allowQuickPunchIn", false));

        auto* armedTrack = te::getAudioTracks(edit).getFirst();

        if (armedTrack == nullptr)
            armedTrack = session.getProjectController().addMidiTrack("Quick Punch");

        if (armedTrack != nullptr)
            session.getProjectController().setTrackArmed(*armedTrack, true);

        session.resetQuickPunchCapture();
        transport.setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0)));
        transport.play(false);
        const bool playing = transport.isPlaying();

        for (int block = 0; block < 20; ++block)
            session.pushQuickPunchBlockForTest(4800, 0.25f);

        session.beginQuickPunchCapture(4.0);
        const auto atPunch = session.getQuickPunchCaptureInfo();

        for (int block = 0; block < 20; ++block)
            session.pushQuickPunchBlockForTest(4800, 0.25f);

        session.endQuickPunchCapture();
        const auto afterPunch = session.getQuickPunchCaptureInfo();
        const bool ringOk = playing
                            && atPunch.captureActive
                            && atPunch.retainedSeconds > 1.9
                            && atPunch.captureStartBeat < atPunch.punchInBeat
                            && afterPunch.capturedSamples == 96000
                            && ! afterPunch.captureActive;

        PunchController::setRange(edit, nullptr, 4.0, 6.0);
        PunchController::setEnabled(edit, nullptr, true);
        const auto gatedSettings = PunchController::getSettings(edit);
        const bool gateOk = PunchController::gate(4.0, gatedSettings, false)
                                == PunchController::GateAction::beginRecording
                            && PunchController::gate(5.5, gatedSettings, true)
                                   == PunchController::GateAction::none
                            && PunchController::gate(6.0, gatedSettings, true)
                                   == PunchController::GateAction::stopRecording;
        const bool stillPlaying = transport.isPlaying();

        check("Phase3_3D_QuickPunchToggleAndRollingPreCapture",
              settingOk && persisted && ringOk && gateOk && stillPlaying);

        transport.stop(false, false);
        session.resetQuickPunchCapture();
        PunchController::setEnabled(edit, nullptr, false);
        PunchController::setAllowQuickPunchIn(edit, nullptr, false);

        if (armedTrack != nullptr)
            session.getProjectController().setTrackArmed(*armedTrack, false);
    }

    // 3D. The retained ring is actually merged into the take on punch-out.
    {
        auto* punchAudio = session.getProjectController().addAudioTrack("Phase3 Punch Audio");
        bool mergedOk = false;

        if (punchAudio != nullptr) {
            session.getProjectController().setTrackArmed(*punchAudio, true);
            PunchController::setAllowQuickPunchIn(edit, nullptr, true);
            edit.getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
            edit.getTransport().play(false);
            const auto takeFile = tempDir.getChildFile("punch_take.wav");
            const auto punchTime = edit.tempoSequence.toTime(
                te::BeatPosition::fromBeats(4.0));
            const auto endTime = punchTime + te::TimeDuration::fromSeconds(1.0);

            // The take head continues the post-punch ring blocks (0.5), so the seam matches the punch.
            if (writePhase3ConstantWav(takeFile, 1.0, 48000.0, 0.5f)) {
                auto clipPtr = punchAudio->insertWaveClip(
                    "Punch Take", takeFile, te::ClipPosition { { punchTime, endTime }, {} }, false);

                session.resetQuickPunchCapture();

                for (int block = 0; block < 20; ++block)
                    session.pushQuickPunchBlockForTest(4800, 0.25f);

                session.beginQuickPunchCapture(4.0);

                for (int block = 0; block < 20; ++block)
                    session.pushQuickPunchBlockForTest(4800, 0.5f);

                session.endQuickPunchCapture();
                if (clipPtr != nullptr)
                    session.addQuickPunchPassClipForTest(*clipPtr);
                const int clipsBefore = punchAudio->getClips().size();
                const bool sourceOk = clipPtr != nullptr;
                const double retainedSeconds = session.getQuickPunchCaptureInfo().retainedSeconds;
                const bool merged = session.applyQuickPunchPreRoll();

                // The take keeps its own start and end; the pre-roll sits hidden behind the left edge.
                auto* mergedClip = punchAudio->getClips().isEmpty() ? nullptr : punchAudio->getClips().getLast();
                const bool startOk = mergedClip != nullptr
                                     && std::abs(mergedClip->getPosition().getStart().inSeconds()
                                                 - punchTime.inSeconds()) < 0.001;
                const bool endOk = mergedClip != nullptr
                                   && std::abs(mergedClip->getPosition().getEnd().inSeconds()
                                               - endTime.inSeconds()) < 0.001;
                const double offsetSeconds = mergedClip != nullptr
                                                 ? mergedClip->getPosition().getOffset().inSeconds()
                                                 : 0.0;
                const bool offsetOk = std::abs(offsetSeconds - retainedSeconds) < 0.05
                                      && offsetSeconds > 1.9;
                const auto* mergedWave = dynamic_cast<te::WaveAudioClip*>(mergedClip);
                const bool sourceLongerOk = mergedWave != nullptr
                                            && phase3FileSeconds(mergedWave->getOriginalFile())
                                                   >= 1.0 + retainedSeconds - 0.05;

                mergedOk = sourceOk && merged
                           && punchAudio->getClips().size() == clipsBefore
                           && startOk && endOk && offsetOk && sourceLongerOk;
            }

            session.getProjectController().setTrackArmed(*punchAudio, false);
            PunchController::setAllowQuickPunchIn(edit, nullptr, false);
            edit.getTransport().stop(false, false);
        }

        session.resetQuickPunchCapture();
        check("Phase3_3D_QuickPunchMergesRetainedPreRollIntoTake", mergedOk);
    }

    // 3D. A take longer than the ten second ring must not erase the pre-roll.
    {
        auto* longAudio = session.getProjectController().addAudioTrack("Phase3 Long Punch Audio");
        bool survivedOk = false;

        if (longAudio != nullptr) {
            session.getProjectController().setTrackArmed(*longAudio, true);
            PunchController::setAllowQuickPunchIn(edit, nullptr, true);
            edit.getTransport().setPosition(te::TimePosition::fromSeconds(0.0));
            edit.getTransport().play(false);
            const auto takeFile = tempDir.getChildFile("punch_long_take.wav");
            const auto punchTime = edit.tempoSequence.toTime(
                te::BeatPosition::fromBeats(4.0));
            const auto endTime = punchTime + te::TimeDuration::fromSeconds(1.0);

            // The take head continues the post-punch ring blocks (0.5).
            if (writePhase3ConstantWav(takeFile, 1.0, 48000.0, 0.5f)) {
                auto longClip = longAudio->insertWaveClip(
                    "Long Punch Take", takeFile, te::ClipPosition { { punchTime, endTime }, {} }, false);

                session.resetQuickPunchCapture();

                for (int block = 0; block < 20; ++block)
                    session.pushQuickPunchBlockForTest(4800, 0.25f);

                session.beginQuickPunchCapture(4.0);
                const auto atPunch = session.getQuickPunchCaptureInfo();

                // Fifteen seconds of different audio, longer than the ring holds.
                for (int block = 0; block < 150; ++block)
                    session.pushQuickPunchBlockForTest(4800, 0.5f);

                session.endQuickPunchCapture();
                const auto afterPunch = session.getQuickPunchCaptureInfo();
                if (longClip != nullptr)
                    session.addQuickPunchPassClipForTest(*longClip);
                const bool merged = session.applyQuickPunchPreRoll();

                auto* mergedClip = longAudio->getClips().isEmpty() ? nullptr : longAudio->getClips().getLast();
                const auto* mergedWave = dynamic_cast<te::WaveAudioClip*>(mergedClip);
                const double offsetSeconds = mergedClip != nullptr
                                                 ? mergedClip->getPosition().getOffset().inSeconds()
                                                 : 0.0;
                const bool offsetOk = std::abs(offsetSeconds - atPunch.retainedSeconds) < 0.05
                                      && atPunch.retainedSeconds > 1.9;

                // The pre-roll region of the merged file must hold the pre-roll value only.
                const auto preRollSamples = static_cast<int>(std::lround(offsetSeconds * 48000.0));
                const auto range = mergedWave != nullptr
                                       ? phase3LeadingRange(mergedWave->getOriginalFile(), preRollSamples)
                                       : juce::Range<float> {};
                const bool contentOk = range.getStart() > 0.24f && range.getEnd() < 0.26f;

                survivedOk = merged && offsetOk && contentOk
                             && afterPunch.capturedSamples == 720000
                             && ! afterPunch.captureActive;
            }

            session.getProjectController().setTrackArmed(*longAudio, false);
            PunchController::setAllowQuickPunchIn(edit, nullptr, false);
            edit.getTransport().stop(false, false);
        }

        session.resetQuickPunchCapture();
        check("Phase3_3D_QuickPunchPreRollSurvivesLongTake", survivedOk);
    }

    // 3D. The ruler splits into Cycle and Autopunch strips; punch drags stay
    // independent of cycle and the selection command fills the locators.
    {
        auto punchEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController punchController(session.getEngine(), *punchEdit);
        auto* punchTrack = punchController.addMidiTrack("Punch UI");
        te::MidiClip* punchClip = nullptr;

        if (punchTrack != nullptr) {
            auto clip = punchTrack->insertMIDIClip(
                "Range",
                te::TimeRange(te::TimePosition::fromSeconds(0.0),
                              te::TimePosition::fromSeconds(4.0)),
                nullptr);
            punchClip = dynamic_cast<te::MidiClip*>(clip.get());
        }

        auto& transport = punchEdit->getTransport();
        transport.setLoopRange({
            punchEdit->tempoSequence.toTime(te::BeatPosition::fromBeats(12.0)),
            punchEdit->tempoSequence.toTime(te::BeatPosition::fromBeats(20.0))
        });
        transport.looping = true;

        PunchController::setRange(*punchEdit, nullptr, 4.0, 8.0);
        PunchController::setEnabled(*punchEdit, nullptr, true);

        NormaLookAndFeel look;
        ArrangeTimelineComponent arrange(*punchEdit, punchController, look);
        arrange.setSize(1440, 800);
        arrange.refreshFromEdit();
        arrange.onPunchRangeChanged = [&punchEdit](double startBeat,
                                                   double endBeat,
                                                   std::optional<bool> enabled) {
            PunchController::setRange(*punchEdit, nullptr, startBeat, endBeat);

            if (enabled.has_value())
                PunchController::setEnabled(*punchEdit, nullptr, *enabled);
        };

        const auto cycleStrip = arrange.getCycleStripBounds();
        const auto punchStrip = arrange.getPunchStripBounds();
        const auto punchRect = arrange.getPunchRangeRect();
        const bool geometryOk = ! cycleStrip.isEmpty()
                                && ! punchStrip.isEmpty()
                                && cycleStrip.getBottom() == punchStrip.getY()
                                && punchStrip.getHeight() > 0
                                && ! punchRect.isEmpty()
                                && punchStrip.getBottom() <= arrange.getTimelineCanvasBounds().getY()
                                && arrange.hitTestPunchStrip(punchRect.getTopLeft())
                                       == ArrangeTimelineComponent::PunchHit::leftEdge
                                && arrange.hitTestPunchStrip(punchRect.getTopRight())
                                       == ArrangeTimelineComponent::PunchHit::rightEdge
                                && arrange.hitTestPunchStrip(punchRect.getCentre())
                                       == ArrangeTimelineComponent::PunchHit::body;

        const juce::Point<int> emptyPoint(
            punchStrip.getRight() - juce::roundToInt(norma::core::space::s2),
            punchStrip.getCentreY());
        const bool emptyOk = arrange.hitTestPunchStrip(emptyPoint)
                             == ArrangeTimelineComponent::PunchHit::empty;

        arrange.dragPunchLocatorsForTest(ArrangeTimelineComponent::PunchHit::body, 5.0, 9.0);
        const auto moved = PunchController::getSettings(*punchEdit);
        const bool moveOk = std::abs(moved.startBeat - 8.0) < 0.01
                            && std::abs(moved.endBeat - 12.0) < 0.01;

        arrange.dragPunchLocatorsForTest(ArrangeTimelineComponent::PunchHit::leftEdge,
                                         8.0, 10.0);
        const auto trimmedLeft = PunchController::getSettings(*punchEdit);
        const bool leftOk = std::abs(trimmedLeft.startBeat - 10.0) < 0.01
                            && std::abs(trimmedLeft.endBeat - 12.0) < 0.01;

        arrange.dragPunchLocatorsForTest(ArrangeTimelineComponent::PunchHit::rightEdge,
                                         12.0, 18.0);
        const auto trimmedRight = PunchController::getSettings(*punchEdit);
        const bool rightOk = std::abs(trimmedRight.startBeat - 10.0) < 0.01
                             && std::abs(trimmedRight.endBeat - 18.0) < 0.01;

        arrange.dragPunchLocatorsForTest(ArrangeTimelineComponent::PunchHit::empty,
                                         20.0, 24.0);
        const auto created = PunchController::getSettings(*punchEdit);
        const auto cycleRange = transport.getLoopRange();
        const bool createOk = std::abs(created.startBeat - 20.0) < 0.01
                              && std::abs(created.endBeat - 24.0) < 0.01
                              && created.enabled;

        const double cycleStartBeat = punchEdit->tempoSequence.toBeats(cycleRange.getStart()).inBeats();
        const double cycleEndBeat = punchEdit->tempoSequence.toBeats(cycleRange.getEnd()).inBeats();
        const bool cycleIndependent = std::abs(cycleStartBeat - 12.0) < 0.01
                                      && std::abs(cycleEndBeat - 20.0) < 0.01;

        bool selectionOk = false;

        if (punchClip != nullptr) {
            arrange.revealCommentAnchor(0.0, punchClip->itemID.toString());
            arrange.setPunchToSelection();
            const auto selected = PunchController::getSettings(*punchEdit);
            const double clipStart = punchEdit->tempoSequence
                                         .toBeats(punchClip->getPosition().getStart()).inBeats();
            const double clipEnd = punchEdit->tempoSequence
                                       .toBeats(punchClip->getPosition().getEnd()).inBeats();
            selectionOk = std::abs(selected.startBeat - clipStart) < 0.01
                          && std::abs(selected.endBeat - clipEnd) < 0.01;
        }

        check("Phase3_3D_AutopunchRulerGeometryAndDrag",
              geometryOk && emptyOk && moveOk && leftOk && rightOk && createOk
                  && cycleIndependent && selectionOk);
    }

    CommentStore::setOverridePathForTests({});
    tempDir.deleteRecursively();
}

} // namespace kantus::tests
