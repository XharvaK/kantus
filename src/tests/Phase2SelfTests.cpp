#include "tests/Phase2SelfTests.h"

#include "app/CommandLineMain.h"
#include "app/McpServerMain.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/LoopbackServer.h"
#include "engine/McpToolCatalog.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "ui/CommandPaletteOverlay.h"
#include "ui/CommandRegistry.h"
#include "ui/ControlBarModel.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <cmath>
#include <memory>
#include <optional>
#include <thread>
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

juce::var property(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

bool hasProperty(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->hasProperty(name);

    return false;
}

int undoDepthOf(AudioSession& session)
{
    return session.getEdit().getUndoManager().getUndoDescriptions().size();
}

int redoDepthOf(AudioSession& session)
{
    return session.getEdit().getUndoManager().getRedoDescriptions().size();
}

te::AudioTrack* findTrackById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID == wanted)
            return track;

    return nullptr;
}

te::AudioTrack* findTrackByName(te::Edit& edit, const juce::String& name)
{
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->getName() == name)
            return track;

    return nullptr;
}

int countMarkers(te::Edit& edit)
{
    int count = 0;

    if (auto* markerTrack = edit.getMarkerTrack())
        count = markerTrack->getClips().size();

    return count;
}

juce::var makeOp(const char* op, const juce::var& args)
{
    auto entry = makeObject();
    setProp(entry, "op", op);
    setProp(entry, "args", args);
    return entry;
}

juce::var makeOps(std::initializer_list<juce::var> ops)
{
    juce::Array<juce::var> array;

    for (const auto& op : ops)
        array.add(op);

    return juce::var(array);
}

juce::var makeBatch(const char* label, const juce::var& ops)
{
    auto args = makeObject();
    setProp(args, "label", label);
    setProp(args, "ops", ops);
    return args;
}

juce::var makeClipArgs(const juce::String& trackId, const char* name, int lengthBars)
{
    auto args = makeObject();
    setProp(args, "trackId", trackId);
    setProp(args, "name", name);

    auto start = makeObject();
    setProp(start, "bar", 1);
    setProp(args, "start", start);
    setProp(args, "lengthBars", lengthBars);
    return args;
}

juce::var makeNoteArgs(const juce::String& clipId, int pitch, double startBeat)
{
    auto note = makeObject();
    setProp(note, "pitch", pitch);
    setProp(note, "startBeat", startBeat);
    setProp(note, "lengthBeats", 1.0);
    setProp(note, "velocity", 100);

    juce::Array<juce::var> notes;
    notes.add(note);

    auto args = makeObject();
    setProp(args, "clipId", clipId);
    setProp(args, "notes", juce::var(notes));
    return args;
}

juce::String uniqueName(const juce::String& base)
{
    return base + " " + juce::String(juce::Time::currentTimeMillis() % 100000);
}

bool writeSineWav(const juce::File& file, double seconds = 0.5)
{
    constexpr double sampleRate = 48000.0;
    const int numSamples = static_cast<int>(sampleRate * seconds);
    juce::AudioBuffer<float> buffer(2, numSamples);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto sample = 0.2f * static_cast<float>(
            std::sin(juce::MathConstants<double>::twoPi * 440.0 * static_cast<double>(i) / sampleRate));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    file.deleteFile();
    std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());

    if (stream == nullptr)
        return false;

    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(sampleRate)
                             .withNumChannels(2)
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);

    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

te::Clip* findClipById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        for (auto* clip : track->getClips())
            if (clip != nullptr && clip->itemID == wanted)
                return clip;

    return nullptr;
}

struct NoteSummary {
    int pitch = 0;
    double startBeat = 0.0;
    double lengthBeats = 0.0;
    int velocity = 0;
};

std::vector<NoteSummary> listedNotes(CommandService& service, const juce::String& clipId)
{
    auto args = makeObject();
    setProp(args, "clipId", clipId);
    const auto result = service.execute("midi.list", args);
    std::vector<NoteSummary> notes;

    if (auto* array = property(result.readback, "notes").getArray())
    {
        for (const auto& value : *array)
        {
            NoteSummary note;
            note.pitch = static_cast<int>(property(value, "pitch"));
            note.startBeat = static_cast<double>(property(value, "startBeat"));
            note.lengthBeats = static_cast<double>(property(value, "lengthBeats"));
            note.velocity = static_cast<int>(property(value, "velocity"));
            notes.push_back(note);
        }
    }

    return notes;
}

juce::var rpc(AudioSession& session, int id, const juce::String& method, const juce::var& params)
{
    auto request = makeObject();
    setProp(request, "jsonrpc", "2.0");
    setProp(request, "id", id);
    setProp(request, "method", method);

    if (! params.isVoid())
        setProp(request, "params", params);

    return processLine(juce::JSON::toString(request, true), session, false);
}

juce::var toolCall(AudioSession& session,
                   int id,
                   const juce::String& toolName,
                   const juce::var& arguments)
{
    auto params = makeObject();
    setProp(params, "name", toolName);
    setProp(params, "arguments", arguments);
    return rpc(session, id, "tools/call", params);
}

juce::var envelopeOf(const juce::var& response)
{
    auto* content = property(property(response, "result"), "content").getArray();

    if (content == nullptr || content->isEmpty())
        return {};

    juce::var envelope;
    juce::JSON::parse(property(content->getFirst(), "text").toString(), envelope);
    return envelope;
}

struct HttpResult {
    int status = 0;
    juce::String body;
};

// Blocking HTTP exchange with no message loop pumping and no shared state, so
// it is safe to call from worker threads while the test thread is blocked.
HttpResult httpExchange(int port,
                        const juce::String& method,
                        const juce::String& path,
                        const juce::String& body = {},
                        const juce::String& token = {},
                        const juce::String& origin = {})
{
    HttpResult result;
    juce::StreamingSocket socket;

    if (! socket.connect("127.0.0.1", port, 1500))
        return result;

    auto request = method + " " + path + " HTTP/1.1\r\n"
                   "Host: 127.0.0.1\r\n"
                   "Connection: close\r\n";

    if (token.isNotEmpty())
        request += "Authorization: Bearer " + token + "\r\n";

    if (origin.isNotEmpty())
        request += "Origin: " + origin + "\r\n";

    if (body.isNotEmpty())
        request += "Content-Type: application/json\r\n"
                   "Content-Length: " + juce::String(body.getNumBytesAsUTF8()) + "\r\n";

    request += "\r\n";

    if (body.isNotEmpty())
        request += body;

    socket.write(request.toRawUTF8(), static_cast<int>(request.getNumBytesAsUTF8()));

    juce::MemoryOutputStream received;
    const auto deadline = juce::Time::getMillisecondCounter() + 8000;

    while (juce::Time::getMillisecondCounter() < deadline)
    {
        if (! socket.waitUntilReady(true, 100))
        {
            if (! socket.isConnected())
                break;

            continue;
        }

        char buffer[4096] {};
        const int bytes = socket.read(buffer, static_cast<int>(sizeof(buffer)), false);

        if (bytes <= 0)
            break;

        received.write(buffer, static_cast<std::size_t>(bytes));
    }

    const auto text = juce::String::fromUTF8(
        static_cast<const char*>(received.getData()),
        static_cast<int>(received.getDataSize()));
    const auto headerEnd = text.indexOf("\r\n\r\n");

    if (headerEnd >= 0)
    {
        const auto statusLine = text.substring(0, text.indexOf("\r\n"));
        const auto statusText = statusLine.fromFirstOccurrenceOf(" ", false, false);
        result.status = statusText.upToFirstOccurrenceOf(" ", false, false).getIntValue();
        result.body = text.substring(headerEnd + 4);
    }

    socket.close();
    return result;
}

HttpResult httpRequest(int port,
                       const juce::String& method,
                       const juce::String& path,
                       const juce::String& body = {},
                       const juce::String& token = {},
                       const juce::String& origin = {})
{
    HttpResult result;
    std::atomic<bool> finished { false };

    std::thread worker([&] {
        result = httpExchange(port, method, path, body, token, origin);
        finished.store(true, std::memory_order_release);
    });

    auto* messageManager = juce::MessageManager::getInstance();
    const auto deadline = juce::Time::getMillisecondCounter() + 12000;

    while (! finished.load(std::memory_order_acquire)
           && juce::Time::getMillisecondCounter() < deadline)
        messageManager->runDispatchLoopUntil(20);

    worker.join();
    return result;
}

void pumpMessageThread(int milliseconds)
{
    auto* messageManager = juce::MessageManager::getInstance();
    const auto deadline = juce::Time::getMillisecondCounter()
                          + static_cast<juce::uint32>(milliseconds);

    while (juce::Time::getMillisecondCounter() < deadline)
        messageManager->runDispatchLoopUntil(10);
}

bool isBoolValue(const juce::var& value, bool expected)
{
    return value.isBool() && static_cast<bool>(value) == expected;
}

juce::String makeCommandBody(const juce::String& op, const juce::var& args)
{
    auto body = makeObject();
    setProp(body, "id", op);
    setProp(body, "args", args);
    return juce::JSON::toString(body, false);
}

juce::String stuckTrackBody(const juce::String& trackName)
{
    auto createArgs = makeObject();
    setProp(createArgs, "name", trackName);
    setProp(createArgs, "kind", "midi");
    return makeCommandBody("track.create", createArgs);
}

} // namespace

void runPhase2SelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    CommandService service(session);

    // 2A. A batch of independent mutations is exactly one undo step, and a
    // failing step rolls the already applied steps back with no stray entries.
    {
        const auto trackName = uniqueName("Batch Track");
        auto createArgs = makeObject();
        setProp(createArgs, "name", trackName);
        setProp(createArgs, "kind", "midi");
        const auto createResult = service.execute("track.create", createArgs);
        const auto trackId = property(createResult.readback, "trackId").toString();

        const auto clipArgs = makeClipArgs(trackId, "Batch Clip", 1);
        const auto clipResult = service.execute("clip.createMidi", clipArgs);
        const auto clipId = property(clipResult.readback, "clipId").toString();

        const int undoBefore = undoDepthOf(session);
        const int markersBefore = countMarkers(edit);

        auto markerArgs = makeObject();
        setProp(markerArgs, "name", "Batch Marker");
        setProp(markerArgs, "beat", 2.0);

        const auto batch = makeBatch("Batch Two Steps",
                                     makeOps({ makeOp("midi.addNotes", makeNoteArgs(clipId, 60, 0.0)),
                                               makeOp("marker.add", markerArgs) }));
        const auto batchResult = service.execute("batch.apply", batch);

        const bool oneUndo = batchResult.status == "applied_verified"
                             && undoDepthOf(session) == undoBefore + 1
                             && countMarkers(edit) == markersBefore + 1;

        const auto undoResult = service.execute("history.undo", juce::var());
        const bool reverted = undoResult.status == "applied"
                              && undoDepthOf(session) == undoBefore
                              && countMarkers(edit) == markersBefore;

        check("Phase2_2A_BatchApplyAtomicOneUndo_OneStep", oneUndo && reverted);

        int noteCount = -1;

        if (auto* track = findTrackById(edit, trackId))
            if (auto* clip = dynamic_cast<te::MidiClip*>(track->getClips().getFirst()))
                noteCount = clip->getSequence().getNumNotes();

        check("Phase2_2A_BatchApplyAtomicOneUndo_NotesReverted", noteCount == 0);

        // A runtime failure after the first step must roll the first step back.
        const auto renameTo = uniqueName("Batch Renamed");
        auto renameArgs = makeObject();
        setProp(renameArgs, "trackId", trackId);
        setProp(renameArgs, "name", renameTo);

        const int undoBeforeFailure = undoDepthOf(session);
        const auto revisionBeforeFailure = service.execute("state.summary", juce::var()).revision;

        const auto failingBatch = makeBatch(
            "Batch Fails",
            makeOps({ makeOp("track.rename", renameArgs),
                      makeOp("midi.addNotes", makeNoteArgs("00000000-0000-0000-0000-000000000000", 62, 0.0)) }));
        const auto failingResult = service.execute("batch.apply", failingBatch);

        auto* trackAfterFailure = findTrackById(edit, trackId);
        const bool rolledBack = failingResult.status == "rejected"
                                && trackAfterFailure != nullptr
                                && trackAfterFailure->getName() == trackName
                                && undoDepthOf(session) == undoBeforeFailure
                                && service.execute("state.summary", juce::var()).revision == revisionBeforeFailure;

        check("Phase2_2A_BatchApplyAtomicOneUndo_Rollback", rolledBack);
    }

    // 2A. Dry run previews and the destructive confirmation gate.
    {
        const int tracksBefore = te::getAudioTracks(edit).size();
        const int undoBefore = undoDepthOf(session);
        const auto revisionBefore = service.execute("state.summary", juce::var()).revision;

        auto createArgs = makeObject();
        setProp(createArgs, "name", uniqueName("Dry Run Track"));
        setProp(createArgs, "kind", "audio");

        const auto dryBatch = makeBatch("Dry Run", makeOps({ makeOp("track.create", createArgs) }));
        const auto dryResult = service.execute("batch.apply", dryBatch, {}, std::nullopt, true, false);

        const bool dryOk = dryResult.status == "applied"
                           && dryResult.applied.size() == 1
                           && te::getAudioTracks(edit).size() == tracksBefore
                           && undoDepthOf(session) == undoBefore
                           && service.execute("state.summary", juce::var()).revision == revisionBefore;

        check("Phase2_2A_BatchDryRunAndConfirmGate_DryRun", dryOk);

        auto trackArgs = makeObject();
        setProp(trackArgs, "name", uniqueName("Delete Me"));
        setProp(trackArgs, "kind", "audio");
        const auto createResult = service.execute("track.create", trackArgs);
        const auto trackId = property(createResult.readback, "trackId").toString();

        auto deleteArgs = makeObject();
        setProp(deleteArgs, "trackId", trackId);
        const auto deleteBatch = makeBatch("Delete Track", makeOps({ makeOp("track.delete", deleteArgs) }));

        const auto gated = service.execute("batch.apply", deleteBatch, {}, std::nullopt, false, false);
        const bool gatedOk = gated.status == "needs_confirmation"
                             && findTrackById(edit, trackId) != nullptr;

        const auto confirmed = service.execute("batch.apply", deleteBatch, {}, std::nullopt, false, true);
        const bool confirmedOk = confirmed.status == "applied_verified"
                                 && findTrackById(edit, trackId) == nullptr;

        check("Phase2_2A_BatchDryRunAndConfirmGate_Confirm", gatedOk && confirmedOk);
    }

    // 2A. history.undo and history.redo take a step count and move the revision.
    {
        auto createTrack = [&](const juce::String& name) {
            auto args = makeObject();
            setProp(args, "name", name);
            setProp(args, "kind", "audio");
            return property(service.execute("track.create", args).readback, "trackId").toString();
        };

        const auto first = createTrack(uniqueName("History A"));
        const auto second = createTrack(uniqueName("History B"));

        const int undoBefore = undoDepthOf(session);
        const auto revisionBefore = service.execute("state.summary", juce::var()).revision;

        auto undoArgs = makeObject();
        setProp(undoArgs, "steps", 2);
        const auto undoResult = service.execute("history.undo", undoArgs);
        const bool undoOk = undoResult.status == "applied"
                            && findTrackById(edit, first) == nullptr
                            && findTrackById(edit, second) == nullptr
                            && undoDepthOf(session) == undoBefore - 2
                            && redoDepthOf(session) >= 2
                            && undoResult.revision > revisionBefore;

        auto redoArgs = makeObject();
        setProp(redoArgs, "steps", 2);
        const auto redoResult = service.execute("history.redo", redoArgs);
        const bool redoOk = redoResult.status == "applied"
                            && findTrackById(edit, first) != nullptr
                            && findTrackById(edit, second) != nullptr
                            && undoDepthOf(session) == undoBefore;

        check("Phase2_2A_HistoryUndoRedo", undoOk && redoOk);
    }

    // 2A. state.summary is concise and still identifies tracks, clips and markers.
    {
        const auto fullState = service.execute("state.get", juce::var());
        const auto summaryState = service.execute("state.summary", juce::var());

        const auto fullText = juce::JSON::toString(fullState.readback, false);
        const auto summaryText = juce::JSON::toString(summaryState.readback, false);

        auto* summary = summaryState.readback.getDynamicObject();
        auto* tracks = summary != nullptr ? summary->getProperty("tracks").getArray() : nullptr;
        auto* markers = summary != nullptr ? summary->getProperty("markers").getArray() : nullptr;

        const bool ok = summaryState.status == "applied"
                        && summary != nullptr
                        && hasProperty(summaryState.readback, "revision")
                        && hasProperty(summaryState.readback, "undoDepth")
                        && hasProperty(summaryState.readback, "redoDepth")
                        && hasProperty(summaryState.readback, "tempo")
                        && hasProperty(summaryState.readback, "cycle")
                        && tracks != nullptr
                        && markers != nullptr
                        && tracks->size() == te::getAudioTracks(edit).size()
                        && summaryText.length() * 2 < fullText.length();

        check("Phase2_2A_StateSummaryCompact", ok);
    }

    // 2A. Every timed op accepts bar.beat.tick, beat and seconds through one resolver.
    {
        session.setBpm(120.0);

        auto barArgs = makeObject();
        setProp(barArgs, "bar", 2);
        setProp(barArgs, "beat", 1);
        setProp(barArgs, "tick", 0);
        const auto barResult = service.execute("transport.setPosition", barArgs);

        auto beatArgs = makeObject();
        setProp(beatArgs, "beat", 4.0);
        const auto beatResult = service.execute("transport.setPosition", beatArgs);

        auto secondsArgs = makeObject();
        setProp(secondsArgs, "seconds", 2.0);
        const auto secondsResult = service.execute("transport.setPosition", secondsArgs);

        auto badArgs = makeObject();
        setProp(badArgs, "bar", 0);
        const auto badResult = service.execute("transport.setPosition", badArgs);

        const auto positionBeat = [&](const CommandResult& result) {
            return static_cast<double>(property(result.readback, "positionBeat"));
        };

        const bool ok = barResult.status == "runtime"
                        && beatResult.status == "runtime"
                        && secondsResult.status == "runtime"
                        && std::abs(positionBeat(barResult) - 4.0) < 0.001
                        && std::abs(positionBeat(beatResult) - 4.0) < 0.001
                        && std::abs(positionBeat(secondsResult) - 4.0) < 0.001
                        && badResult.status == "rejected";

        check("Phase2_2A_PositionUnionParsing", ok);
    }

    // 2A. session.checkout returns editable XML and session.commit applies it
    // as one undoable step while malformed XML is rejected.
    {
        const auto checkout = service.execute("session.checkout", juce::var());
        const auto xml = property(checkout.readback, "xml").toString();

        juce::XmlDocument document(xml);
        std::unique_ptr<juce::XmlElement> parsed(document.getDocumentElement());

        auto* trackToRename = te::getAudioTracks(edit).getLast();
        const auto originalName = trackToRename != nullptr ? trackToRename->getName() : juce::String();
        const auto newName = uniqueName("Checkout Renamed");

        juce::String modifiedXml = xml;

        if (originalName.isNotEmpty() && newName.isNotEmpty())
            modifiedXml = xml.replaceFirstOccurrenceOf(originalName, newName);

        auto commitArgs = makeObject();
        setProp(commitArgs, "xml", modifiedXml);
        const auto commit = service.execute("session.commit", commitArgs, {}, checkout.revision);

        auto* renamed = findTrackById(edit, trackToRename != nullptr ? trackToRename->itemID.toString() : juce::String());
        const bool commitOk = checkout.status == "applied"
                              && parsed != nullptr
                              && parsed->hasTagName("EDIT")
                              && commit.status == "applied_verified"
                              && renamed != nullptr
                              && renamed->getName() == newName;

        const auto undoResult = service.execute("history.undo", juce::var());
        auto* restored = findTrackById(edit, trackToRename != nullptr ? trackToRename->itemID.toString() : juce::String());
        const bool undoOk = undoResult.status == "applied"
                            && restored != nullptr
                            && restored->getName() == originalName;

        const int undoBeforeBad = undoDepthOf(session);
        auto badCommitArgs = makeObject();
        setProp(badCommitArgs, "xml", "<EDIT><BROKEN>");
        const auto badCommit = service.execute("session.commit", badCommitArgs, {}, service.getRevision());
        const bool badOk = badCommit.status == "rejected"
                           && undoDepthOf(session) == undoBeforeBad;

        check("Phase2_2A_SessionCheckoutAndCommit", commitOk && undoOk && badOk);
    }

    // 2A. Coerced values surface structured warnings instead of silently clamping.
    {
        auto trackArgs = makeObject();
        setProp(trackArgs, "name", uniqueName("Warning Track"));
        setProp(trackArgs, "kind", "audio");
        const auto createResult = service.execute("track.create", trackArgs);
        const auto trackId = property(createResult.readback, "trackId").toString();

        auto mixerArgs = makeObject();
        setProp(mixerArgs, "trackId", trackId);
        setProp(mixerArgs, "volumeDb", -80.0);
        setProp(mixerArgs, "pan", 3.0);
        const auto mixerResult = service.execute("mixer.set", mixerArgs);

        bool warningShapeOk = ! mixerResult.warnings.isEmpty();

        for (const auto& warning : mixerResult.warnings)
        {
            warningShapeOk = warningShapeOk
                             && hasProperty(warning, "code")
                             && hasProperty(warning, "message")
                             && hasProperty(warning, "path")
                             && hasProperty(warning, "severity");
        }

        const bool valuesClamped = static_cast<double>(property(mixerResult.readback, "volumeDb")) >= -60.1
                                   && std::abs(static_cast<double>(property(mixerResult.readback, "pan"))) <= 1.001;

        check("Phase2_2A_WarningsChannelPopulated", mixerResult.status == "applied_verified"
                                                       && warningShapeOk
                                                       && valuesClamped);
    }

    // 2B. Clip and MIDI domain operations round trip through the service.
    {
        auto midiTrackArgs = makeObject();
        setProp(midiTrackArgs, "name", uniqueName("Domain MIDI"));
        setProp(midiTrackArgs, "kind", "midi");
        const auto midiTrackId = property(service.execute("track.create", midiTrackArgs).readback,
                                          "trackId").toString();

        auto audioTrackArgs = makeObject();
        setProp(audioTrackArgs, "name", uniqueName("Domain Audio"));
        setProp(audioTrackArgs, "kind", "audio");
        const auto audioTrackId = property(service.execute("track.create", audioTrackArgs).readback,
                                           "trackId").toString();

        const auto clipArgs = makeClipArgs(midiTrackId, "Domain Clip", 2);
        const auto clipId = property(service.execute("clip.createMidi", clipArgs).readback,
                                     "clipId").toString();

        auto notes = makeObject();
        juce::Array<juce::var> noteList;
        auto noteA = makeObject();
        setProp(noteA, "pitch", 60);
        setProp(noteA, "startBeat", 0.3);
        setProp(noteA, "lengthBeats", 0.5);
        setProp(noteA, "velocity", 90);
        noteList.add(noteA);
        auto noteB = makeObject();
        setProp(noteB, "pitch", 64);
        setProp(noteB, "startBeat", 1.1);
        setProp(noteB, "lengthBeats", 0.5);
        setProp(noteB, "velocity", 90);
        noteList.add(noteB);
        setProp(notes, "clipId", clipId);
        setProp(notes, "notes", juce::var(noteList));
        service.execute("midi.addNotes", notes);

        auto transposeArgs = makeObject();
        setProp(transposeArgs, "clipId", clipId);
        setProp(transposeArgs, "semitones", 12);
        const auto transpose = service.execute("midi.transpose", transposeArgs);

        auto quantizeArgs = makeObject();
        setProp(quantizeArgs, "clipId", clipId);
        setProp(quantizeArgs, "gridBeats", 1.0);
        const auto quantize = service.execute("midi.quantize", quantizeArgs);

        auto removeArgs = makeObject();
        setProp(removeArgs, "clipId", clipId);
        juce::Array<juce::var> pitches;
        pitches.add(72);
        setProp(removeArgs, "pitches", juce::var(pitches));
        const auto removeNotes = service.execute("midi.removeNotes", removeArgs);

        const auto remaining = listedNotes(service, clipId);
        const bool midiOk = transpose.status == "applied_verified"
                            && quantize.status == "applied_verified"
                            && removeNotes.status == "applied_verified"
                            && remaining.size() == 1
                            && remaining.front().pitch == 76
                            && std::abs(remaining.front().startBeat - 1.0) < 0.001;

        auto moveArgs = makeObject();
        setProp(moveArgs, "clipId", clipId);
        auto moveStart = makeObject();
        setProp(moveStart, "beat", 4.0);
        setProp(moveArgs, "start", moveStart);
        const auto move = service.execute("clip.move", moveArgs);

        auto trimArgs = makeObject();
        setProp(trimArgs, "clipId", clipId);
        setProp(trimArgs, "lengthBeats", 6.0);
        const auto trim = service.execute("clip.trim", trimArgs);

        auto splitArgs = makeObject();
        setProp(splitArgs, "clipId", clipId);
        setProp(splitArgs, "atBeat", 6.0);
        const auto split = service.execute("clip.split", splitArgs);
        const auto rightClipId = property(split.readback, "rightClipId").toString();
        const auto leftClipId = property(split.readback, "leftClipId").toString();

        auto deleteArgs = makeObject();
        setProp(deleteArgs, "clipId", leftClipId);
        const auto gated = service.execute("clip.delete", deleteArgs);
        const auto confirmed = service.execute("clip.delete", deleteArgs, {}, std::nullopt, false, true);

        const bool clipOk = move.status == "applied_verified"
                            && std::abs(static_cast<double>(property(move.readback, "startBeat")) - 4.0) < 0.001
                            && trim.status == "applied_verified"
                            && std::abs(static_cast<double>(property(trim.readback, "lengthBeats")) - 6.0) < 0.001
                            && split.status == "applied_verified"
                            && rightClipId.isNotEmpty()
                            && leftClipId.isNotEmpty()
                            && gated.status == "needs_confirmation"
                            && confirmed.status == "applied_verified"
                            && findClipById(edit, leftClipId) == nullptr
                            && findClipById(edit, rightClipId) != nullptr;

        const juce::File wav = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("KantusPhase2_" + juce::String(juce::Time::currentTimeMillis())
                                                 + ".wav");
        const bool wavOk = writeSineWav(wav);

        auto createAudioArgs = makeObject();
        setProp(createAudioArgs, "trackId", audioTrackId);
        setProp(createAudioArgs, "file", wav.getFullPathName());
        auto audioStart = makeObject();
        setProp(audioStart, "beat", 0.0);
        setProp(createAudioArgs, "start", audioStart);
        const auto createAudio = service.execute("clip.createAudio", createAudioArgs);
        const auto audioClipId = property(createAudio.readback, "clipId").toString();

        const bool audioOk = wavOk
                             && createAudio.status == "applied_verified"
                             && audioClipId.isNotEmpty()
                             && dynamic_cast<te::WaveAudioClip*>(findClipById(edit, audioClipId)) != nullptr;

        check("Phase2_2B_ClipAndMidiDomains", midiOk && clipOk && audioOk);

        wav.deleteFile();
    }

    // 2B. Tempo, cycle and marker domains.
    {
        auto tempoAdd = makeObject();
        setProp(tempoAdd, "bpm", 140.0);
        auto tempoAt = makeObject();
        setProp(tempoAt, "beat", 8.0);
        setProp(tempoAdd, "at", tempoAt);
        const auto added = service.execute("tempo.add", tempoAdd);

        auto tempoSet = makeObject();
        setProp(tempoSet, "bpm", 150.0);
        setProp(tempoSet, "at", tempoAt);
        const auto set = service.execute("tempo.set", tempoSet);

        auto tempoRemove = makeObject();
        setProp(tempoRemove, "at", tempoAt);
        const auto removed = service.execute("tempo.remove", tempoRemove);

        auto signatureAdd = makeObject();
        setProp(signatureAdd, "numerator", 3);
        setProp(signatureAdd, "denominator", 4);
        auto signatureAt = makeObject();
        setProp(signatureAt, "bar", 2);
        setProp(signatureAdd, "at", signatureAt);
        const auto signature = service.execute("tempo.signatureAdd", signatureAdd);

        const bool tempoOk = added.status == "applied_verified"
                             && std::abs(static_cast<double>(property(added.readback, "bpm")) - 140.0) < 0.001
                             && set.status == "applied_verified"
                             && std::abs(static_cast<double>(property(set.readback, "bpm")) - 150.0) < 0.001
                             && removed.status == "applied_verified"
                             && signature.status == "applied_verified"
                             && static_cast<int>(property(signature.readback, "numerator")) == 3;

        auto cycleSet = makeObject();
        auto cycleStart = makeObject();
        setProp(cycleStart, "bar", 1);
        auto cycleEnd = makeObject();
        setProp(cycleEnd, "bar", 2);
        setProp(cycleSet, "start", cycleStart);
        setProp(cycleSet, "end", cycleEnd);
        setProp(cycleSet, "enabled", true);
        const auto cycleOn = service.execute("cycle.set", cycleSet);

        auto cycleToggle = makeObject();
        setProp(cycleToggle, "enabled", false);
        const auto cycleOff = service.execute("cycle.toggle", cycleToggle);

        const bool cycleOk = cycleOn.status == "applied"
                             && static_cast<bool>(property(cycleOn.readback, "enabled"))
                             && cycleOff.status == "applied"
                             && ! static_cast<bool>(property(cycleOff.readback, "enabled"));

        auto markerA = makeObject();
        setProp(markerA, "name", "Domain Marker A");
        setProp(markerA, "beat", 1.0);
        const auto markerAResult = service.execute("marker.add", markerA);
        const auto markerAId = static_cast<int>(property(markerAResult.readback, "markerId"));

        auto markerB = makeObject();
        setProp(markerB, "name", "Domain Marker B");
        setProp(markerB, "beat", 5.0);
        const auto markerBResult = service.execute("marker.add", markerB);
        const auto markerBId = static_cast<int>(property(markerBResult.readback, "markerId"));

        auto renameArgs = makeObject();
        setProp(renameArgs, "markerId", markerAId);
        setProp(renameArgs, "name", "Renamed Marker");
        const auto renamed = service.execute("marker.rename", renameArgs);

        auto moveMarker = makeObject();
        setProp(moveMarker, "markerId", markerAId);
        setProp(moveMarker, "startBeat", 2.0);
        const auto moved = service.execute("marker.move", moveMarker);

        auto resizeMarker = makeObject();
        setProp(resizeMarker, "markerId", markerAId);
        setProp(resizeMarker, "lengthBeats", 2.0);
        const auto resized = service.execute("marker.resize", resizeMarker);

        const auto list = service.execute("marker.list", juce::var());

        const auto gotoNext = service.execute("marker.gotoNext", juce::var());
        const auto gotoPrevious = service.execute("marker.gotoPrevious", juce::var());

        auto cycleToMarker = makeObject();
        setProp(cycleToMarker, "markerId", markerBId);
        const auto cycled = service.execute("marker.cycleToMarker", cycleToMarker);

        auto removeMarker = makeObject();
        setProp(removeMarker, "markerId", markerAId);
        const auto removedMarker = service.execute("marker.remove", removeMarker);

        const bool markerOk = markerAId > 0
                              && markerBId > 0
                              && renamed.status == "applied_verified"
                              && moved.status == "applied_verified"
                              && resized.status == "applied_verified"
                              && list.status == "applied"
                              && property(list.readback, "markers").getArray() != nullptr
                              && gotoNext.status == "applied"
                              && gotoPrevious.status == "applied"
                              && cycled.status == "applied_verified"
                              && removedMarker.status == "applied_verified";

        check("Phase2_2B_TempoCycleMarkerDomains", tempoOk && cycleOk && markerOk);
    }

    // 2B. Chord track and the Drummer player domain.
    {
        auto chordAdd = makeObject();
        setProp(chordAdd, "name", "Cmaj7");
        auto chordStart = makeObject();
        setProp(chordStart, "bar", 1);
        setProp(chordAdd, "start", chordStart);
        setProp(chordAdd, "lengthBeats", 4.0);
        const auto added = service.execute("chord.add", chordAdd);
        const auto chordId = property(added.readback, "chordId").toString();

        auto chordSet = makeObject();
        setProp(chordSet, "chordId", chordId);
        setProp(chordSet, "name", "Dm7");
        const auto set = service.execute("chord.set", chordSet);

        const auto list = service.execute("chord.list", juce::var());

        auto playerArgs = makeObject();
        setProp(playerArgs, "name", uniqueName("Domain Drummer"));
        setProp(playerArgs, "kind", "audio");
        const auto playerTrackId = property(service.execute("track.create", playerArgs).readback,
                                            "trackId").toString();

        auto drummerArgs = makeObject();
        setProp(drummerArgs, "trackId", playerTrackId);
        auto drummerStart = makeObject();
        setProp(drummerStart, "bar", 1);
        setProp(drummerArgs, "start", drummerStart);
        setProp(drummerArgs, "bars", 2);
        setProp(drummerArgs, "style", "rock");
        setProp(drummerArgs, "seed", 42);
        const auto drummer = service.execute("player.insertDrummer", drummerArgs);
        const auto drummerClipId = property(drummer.readback, "clipId").toString();

        auto paramArgs = makeObject();
        setProp(paramArgs, "clipId", drummerClipId);
        setProp(paramArgs, "name", "complexity");
        setProp(paramArgs, "value", 0.7);
        const auto param = service.execute("player.setParam", paramArgs);

        auto regenerateArgs = makeObject();
        setProp(regenerateArgs, "clipId", drummerClipId);
        const auto regenerated = service.execute("player.regenerate", regenerateArgs);

        const auto notesBeforeConvert = listedNotes(service, drummerClipId);

        auto unconfirmedArgs = makeObject();
        setProp(unconfirmedArgs, "clipId", drummerClipId);
        const auto refused = service.execute("player.convertToMidi", unconfirmedArgs);

        auto convertArgs = makeObject();
        setProp(convertArgs, "clipId", drummerClipId);
        setProp(convertArgs, "confirm", true);
        const auto converted = service.execute("player.convertToMidi", convertArgs);

        auto chordRemove = makeObject();
        setProp(chordRemove, "chordId", chordId);
        const auto removed = service.execute("chord.remove", chordRemove);

        const bool chordOk = added.status == "applied_verified"
                             && chordId.isNotEmpty()
                             && set.status == "applied_verified"
                             && list.status == "applied"
                             && property(list.readback, "chords").getArray() != nullptr
                             && removed.status == "applied_verified";
        const bool playerOk = drummer.status == "applied_verified"
                              && drummerClipId.isNotEmpty()
                              && param.status == "applied_verified"
                              && regenerated.status == "applied_verified"
                              && ! notesBeforeConvert.empty()
                              && converted.status == "applied_verified";

        check("Phase2_2B_ChordAndPlayerDomains", chordOk && playerOk);
        check("4M-01 an unconfirmed player.convertToMidi is refused",
              refused.status == "needs_confirmation");
    }

    // 2B. Mixer mute, solo, arm, monitor and send controls.
    {
        auto trackArgs = makeObject();
        setProp(trackArgs, "name", uniqueName("Mixer Expanded"));
        setProp(trackArgs, "kind", "audio");
        const auto trackId = property(service.execute("track.create", trackArgs).readback,
                                      "trackId").toString();

        auto mixerArgs = makeObject();
        setProp(mixerArgs, "trackId", trackId);
        setProp(mixerArgs, "mute", true);
        setProp(mixerArgs, "solo", true);
        setProp(mixerArgs, "arm", true);
        setProp(mixerArgs, "monitor", true);
        setProp(mixerArgs, "sendIndex", 1);
        setProp(mixerArgs, "sendDb", -6.0);
        const auto mixer = service.execute("mixer.set", mixerArgs);

        const bool ok = mixer.status == "applied_verified"
                        && static_cast<bool>(property(mixer.readback, "muted"))
                        && static_cast<bool>(property(mixer.readback, "soloed"))
                        && static_cast<bool>(property(mixer.readback, "armed"))
                        && static_cast<bool>(property(mixer.readback, "monitoring"))
                        && std::abs(static_cast<double>(property(mixer.readback, "sendDb")) + 6.0) < 0.01;

        check("Phase2_2B_MixerExpanded", ok);

        // The track was soloed, armed and set to monitor; a solo left on it silences every other track
        // in later renders (it made S1b render silence in the full run). Remove it.
        auto deleteTrackArgs = makeObject();
        setProp(deleteTrackArgs, "trackId", trackId);
        service.execute("track.delete", deleteTrackArgs, {}, std::nullopt, false, true);
    }

    // 2B. Plugin catalog, insertion, parameter readback and lifecycle.
    {
        auto trackArgs = makeObject();
        setProp(trackArgs, "name", uniqueName("Plugin Track"));
        setProp(trackArgs, "kind", "audio");
        const auto trackId = property(service.execute("track.create", trackArgs).readback,
                                      "trackId").toString();

        const auto catalog = service.execute("plugin.listCatalog", juce::var());
        const auto* builtins = property(catalog.readback, "builtIns").getArray();
        const auto* vst3s = property(catalog.readback, "vst3").getArray();

        auto insertArgs = makeObject();
        setProp(insertArgs, "trackId", trackId);
        setProp(insertArgs, "type", "builtin");
        setProp(insertArgs, "xmlTypeName", te::DelayPlugin::xmlTypeName);
        const auto inserted = service.execute("plugin.insert", insertArgs);
        const auto pluginId = property(inserted.readback, "pluginId").toString();

        auto listArgs = makeObject();
        setProp(listArgs, "pluginId", pluginId);
        const auto params = service.execute("plugin.listParams", listArgs);
        const auto* paramArray = property(params.readback, "parameters").getArray();

        juce::String continuousParamId;
        double continuousValue = 0.0;
        double originalValue = 0.0;

        if (paramArray != nullptr)
        {
            for (const auto& param : *paramArray)
            {
                if (! static_cast<bool>(property(param, "isDiscrete")))
                {
                    continuousParamId = property(param, "id").toString();
                    originalValue = static_cast<double>(property(param, "value"));
                    const double minimum = static_cast<double>(property(param, "minimum"));
                    const double maximum = static_cast<double>(property(param, "maximum"));
                    continuousValue = (minimum + maximum) * 0.5;

                    if (std::abs(continuousValue - originalValue) < 0.05)
                        continuousValue = minimum + (maximum - minimum) * 0.25;

                    break;
                }
            }
        }

        auto setParamsArgs = makeObject();
        setProp(setParamsArgs, "pluginId", pluginId);
        juce::Array<juce::var> setList;
        auto setEntry = makeObject();
        setProp(setEntry, "id", continuousParamId);
        setProp(setEntry, "value", continuousValue);
        setList.add(setEntry);
        setProp(setParamsArgs, "params", juce::var(setList));
        const auto setParams = service.execute("plugin.setParams", setParamsArgs);

        const auto paramValueNow = [&](const char* paramId) {
            auto args = makeObject();
            setProp(args, "pluginId", pluginId);
            const auto listing = service.execute("plugin.listParams", args);
            auto* values = property(listing.readback, "parameters").getArray();

            if (values != nullptr)
                for (const auto& value : *values)
                    if (property(value, "id").toString() == paramId)
                        return static_cast<double>(property(value, "value"));

            return -9999.0;
        };

        const bool setOneStep = setParams.status == "applied_verified"
                                && continuousParamId.isNotEmpty()
                                && std::abs(paramValueNow(continuousParamId.toRawUTF8()) - continuousValue) < 0.001
                                && edit.getUndoManager().getUndoDescription() == "Set Plugin Parameters";

        const auto undoSet = service.execute("history.undo", juce::var());
        const double afterUndo = paramValueNow(continuousParamId.toRawUTF8());
        const bool undoSingleStep = undoSet.status == "applied"
                                    && std::abs(afterUndo - originalValue) < 0.001;

        const auto redoSet = service.execute("history.redo", juce::var());
        const double afterRedo = paramValueNow(continuousParamId.toRawUTF8());
        const bool redoSingleStep = redoSet.status == "applied"
                                    && std::abs(afterRedo - continuousValue) < 0.001;

        auto bypassArgs = makeObject();
        setProp(bypassArgs, "pluginId", pluginId);
        setProp(bypassArgs, "enabled", false);
        const auto bypassed = service.execute("plugin.bypass", bypassArgs);

        auto removeArgs = makeObject();
        setProp(removeArgs, "pluginId", pluginId);
        const auto removeGated = service.execute("plugin.remove", removeArgs);
        const auto removed = service.execute("plugin.remove", removeArgs, {}, std::nullopt, false, true);

        const bool ok = catalog.status == "applied"
                        && builtins != nullptr
                        && builtins->size() >= 16
                        && vst3s != nullptr
                        && inserted.status == "applied_verified"
                        && pluginId.isNotEmpty()
                        && params.status == "applied"
                        && paramArray != nullptr
                        && ! paramArray->isEmpty()
                        && setOneStep
                        && undoSingleStep
                        && redoSingleStep
                        && bypassed.status == "applied_verified"
                        && static_cast<bool>(property(bypassed.readback, "bypassed"))
                        && removeGated.status == "needs_confirmation"
                        && removed.status == "applied_verified";

        check("Phase2_2B_PluginLifecycleAndParamReadback", ok);
    }

    // Audit32 1.9: setParams resolves the plugin and parameter by ID, so delete, undo-delete and
    // undo-set cannot touch a freed parameter.
    {
        auto trackArgs = makeObject();
        setProp(trackArgs, "name", uniqueName("Audit32 Param Undo"));
        setProp(trackArgs, "kind", "midi");
        const auto trackId = property(service.execute("track.create", trackArgs).readback,
                                      "trackId").toString();

        auto insertArgs = makeObject();
        setProp(insertArgs, "trackId", trackId);
        setProp(insertArgs, "type", "builtin");
        setProp(insertArgs, "xmlTypeName", te::DelayPlugin::xmlTypeName);
        const auto inserted = service.execute("plugin.insert", insertArgs);
        const auto pluginId = property(inserted.readback, "pluginId").toString();

        auto listArgs = makeObject();
        setProp(listArgs, "pluginId", pluginId);
        const auto listing = service.execute("plugin.listParams", listArgs);
        auto* paramArray = property(listing.readback, "parameters").getArray();

        juce::String paramId;
        double originalValue = 0.0;
        double targetValue = 0.0;

        if (paramArray != nullptr)
            for (const auto& param : *paramArray)
                if (! static_cast<bool>(property(param, "isDiscrete"))) {
                    paramId = property(param, "id").toString();
                    originalValue = static_cast<double>(property(param, "value"));
                    const double minimum = static_cast<double>(property(param, "minimum"));
                    const double maximum = static_cast<double>(property(param, "maximum"));
                    targetValue = (minimum + maximum) * 0.5;
                    if (std::abs(targetValue - originalValue) < 0.05)
                        targetValue = minimum + (maximum - minimum) * 0.25;
                    break;
                }

        const auto valueNow = [&]() {
            auto args = makeObject();
            setProp(args, "pluginId", pluginId);
            const auto values = service.execute("plugin.listParams", args);
            auto* entries = property(values.readback, "parameters").getArray();

            if (entries != nullptr)
                for (const auto& entry : *entries)
                    if (property(entry, "id").toString() == paramId)
                        return static_cast<double>(property(entry, "value"));

            return -9999.0;
        };

        auto setArgs = makeObject();
        setProp(setArgs, "pluginId", pluginId);
        juce::Array<juce::var> setList;
        auto setEntry = makeObject();
        setProp(setEntry, "id", paramId);
        setProp(setEntry, "value", targetValue);
        setList.add(setEntry);
        setProp(setArgs, "params", juce::var(setList));
        const auto set = service.execute("plugin.setParams", setArgs);
        const bool setOk = set.status == "applied_verified"
                           && std::abs(valueNow() - targetValue) < 0.001;

        auto removeArgs = makeObject();
        setProp(removeArgs, "pluginId", pluginId);
        const auto removed = service.execute("plugin.remove", removeArgs, {}, std::nullopt, false, true);
        const auto undoRemove = service.execute("history.undo", juce::var());
        const bool restoredPlugin = undoRemove.status == "applied"
                                    && std::abs(valueNow() - targetValue) < 0.001;

        const auto undoSet = service.execute("history.undo", juce::var());
        const bool restoredValue = undoSet.status == "applied"
                                   && std::abs(valueNow() - originalValue) < 0.001;

        check("Audit32 1.9 setParams undo survives delete and undo-delete",
              inserted.status == "applied_verified" && paramId.isNotEmpty() && setOk
                  && removed.status == "applied_verified" && restoredPlugin && restoredValue);

        // A bad item is rejected before the transaction opens, so the history does not move.
        undo::beginTransaction(edit, "Audit32 pending");
        const auto depthBefore = edit.getUndoManager().getUndoDescriptions().size();
        const auto redoBefore = edit.getUndoManager().getRedoDescriptions().size();

        auto badArgs = makeObject();
        setProp(badArgs, "pluginId", pluginId);
        juce::Array<juce::var> badList;
        auto goodEntry = makeObject();
        setProp(goodEntry, "id", paramId);
        setProp(goodEntry, "value", targetValue);
        badList.add(goodEntry);
        auto badEntry = makeObject();
        setProp(badEntry, "id", "definitely-not-a-parameter");
        setProp(badEntry, "value", 1.0);
        badList.add(badEntry);
        setProp(badArgs, "params", juce::var(badList));

        const auto bad = service.execute("plugin.setParams", badArgs);
        const bool badOk = bad.status == "rejected"
                           && edit.getUndoManager().getUndoDescriptions().size() == depthBefore
                           && edit.getUndoManager().getRedoDescriptions().size() == redoBefore
                           && edit.getUndoManager().getNumActionsInCurrentTransaction() == 0;
        check("Audit32 1.9 a bad parameter item leaves the undo history alone", badOk);

        auto deleteTrackArgs = makeObject();
        setProp(deleteTrackArgs, "trackId", trackId);
        service.execute("track.delete", deleteTrackArgs, {}, std::nullopt, false, true);
    }

    // 2B. The MCP surface stays compact and routes the new ops.
    {
        const auto list = rpc(session, 900, "tools/list", juce::var());
        const auto* tools = property(property(list, "result"), "tools").getArray();
        juce::StringArray names;

        if (tools != nullptr)
            for (const auto& tool : *tools)
                names.add(property(tool, "name").toString());

        const juce::StringArray required {
            "kantus.state", "kantus.transport", "kantus.track", "kantus.clip",
            "kantus.region", "kantus.midi", "kantus.mixer", "kantus.plugin",
            "kantus.marker", "kantus.player", "kantus.tempo", "kantus.render",
            "kantus.analysis", "kantus.project", "kantus.batch", "kantus.automation", "kantus.ui",
            "kantus.compose", "kantus.smart"
        };

        bool toolsOk = names.size() == static_cast<int>(mcp::toolDefinitions().size());

        for (const auto& requiredName : required)
            toolsOk = toolsOk && names.contains(requiredName);

        auto midiTrackArgs = makeObject();
        setProp(midiTrackArgs, "name", uniqueName("MCP Track"));
        setProp(midiTrackArgs, "kind", "midi");
        const auto trackId = property(service.execute("track.create", midiTrackArgs).readback,
                                      "trackId").toString();
        const auto clipArgs = makeClipArgs(trackId, "MCP Clip", 1);
        const auto clipId = property(service.execute("clip.createMidi", clipArgs).readback,
                                     "clipId").toString();

        auto regionArgs = makeObject();
        setProp(regionArgs, "op", "region.read");
        auto regionInner = makeObject();
        setProp(regionInner, "clipId", clipId);
        setProp(regionArgs, "args", regionInner);
        const auto regionResponse = toolCall(session, 901, "kantus.region", regionArgs);
        const auto regionEnvelope = envelopeOf(regionResponse);

        auto historyArgs = makeObject();
        setProp(historyArgs, "op", "history.undo");
        // The MCP bridge runs each call on its own service, which did not make the undo step, so the
        // agent undo needs force (audit L7). This check is about the tool surface, not attribution.
        auto historyInner = makeObject();
        setProp(historyInner, "force", true);
        setProp(historyArgs, "args", historyInner);
        const auto historyResponse = toolCall(session, 902, "kantus.state", historyArgs);
        const auto historyEnvelope = envelopeOf(historyResponse);

        auto batchArgs = makeObject();
        setProp(batchArgs, "op", "batch.apply");
        auto batchInner = makeObject();
        juce::Array<juce::var> ops;
        auto renameOp = makeObject();
        setProp(renameOp, "op", "track.rename");
        auto renameInner = makeObject();
        setProp(renameInner, "trackId", trackId);
        setProp(renameInner, "name", uniqueName("MCP Renamed"));
        setProp(renameOp, "args", renameInner);
        ops.add(renameOp);
        setProp(batchInner, "ops", juce::var(ops));
        setProp(batchArgs, "args", batchInner);
        const auto batchResponse = toolCall(session, 903, "kantus.batch", batchArgs);
        const auto batchEnvelope = envelopeOf(batchResponse);

        auto pluginArgs = makeObject();
        setProp(pluginArgs, "op", "plugin.listCatalog");
        const auto pluginResponse = toolCall(session, 904, "kantus.plugin", pluginArgs);
        const auto pluginEnvelope = envelopeOf(pluginResponse);

        const bool dispatchOk = property(regionEnvelope, "status").toString() == "applied"
                                && property(historyEnvelope, "status").toString() == "applied"
                                && property(batchEnvelope, "status").toString() == "applied_verified"
                                && property(pluginEnvelope, "status").toString() == "applied";

        check("Phase2_2B_McpCompactToolSurface", toolsOk && dispatchOk);
    }

    // 2C. The loopback server publishes an authenticated discovery file,
    // enforces bearer auth and origin checks, and removes its file on stop.
    {
        const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusPhase2Run_"
                                              + juce::String(juce::Time::currentTimeMillis()));
        runDir.createDirectory();
        const auto stale = runDir.getChildFile("instance-999999.json");
        stale.replaceWithText("{\"pid\":999999,\"port\":1,\"token\":\"dead\"}");

        LoopbackServer server(session, runDir);
        const bool started = server.start();
        const auto discovery = server.getDiscoveryFile();
        juce::var metadata;
        juce::JSON::parse(discovery.loadFileAsString(), metadata);

        const bool discoveryOk = started
                                 && server.isRunning()
                                 && discovery.existsAsFile()
                                 && ! stale.existsAsFile()
                                 && static_cast<int>(property(metadata, "pid")) > 0
                                 && static_cast<int>(property(metadata, "port")) == server.getPort()
                                 && property(metadata, "token").toString().length() == 64
                                 && static_cast<int>(property(metadata, "schemaVersion")) == 1
                                 && server.getPort() > 0;

        const auto health = httpRequest(server.getPort(), "GET", "/health");
        juce::var healthEnvelope;
        juce::JSON::parse(health.body, healthEnvelope);
        const bool healthOk = health.status == 200
                              && property(healthEnvelope, "status").toString() == "ok";

        const int port = server.getPort();
        juce::ignoreUnused(port);
        server.stop();
        const bool stoppedOk = ! server.isRunning() && ! discovery.existsAsFile();

        check("Phase2_2C_DiscoveryFileLifecycleAndToken", discoveryOk && healthOk && stoppedOk);

        // Bearer auth and origin rejection.
        LoopbackServer guarded(session, runDir);
        guarded.start();
        const int guardedPort = guarded.getPort();
        const auto body = makeCommandBody("state.summary", juce::var());
        const auto noToken = httpRequest(guardedPort, "POST", "/command", body);
        const auto wrongToken = httpRequest(guardedPort, "POST", "/command", body, "wrong-token");
        const auto evilOrigin = httpRequest(guardedPort, "POST", "/command", body,
                                            guarded.getToken(), "https://evil.example");
        const auto nestedOrigin = httpRequest(guardedPort, "POST", "/command", body,
                                              guarded.getToken(), "http://localhost.evil.com");
        bool tooLargeOk = false;

        {
            juce::StreamingSocket raw;

            if (raw.connect("127.0.0.1", guardedPort, 1500)) {
                const auto request = "POST /command HTTP/1.1\r\nHost: 127.0.0.1\r\n"
                                     "Authorization: Bearer " + guarded.getToken()
                                     + "\r\nContent-Length: 5000000\r\n\r\n";
                raw.write(request.toRawUTF8(),
                          static_cast<int>(request.getNumBytesAsUTF8()));
                char reply[512] {};

                if (raw.waitUntilReady(true, 3000)
                    && raw.read(reply, static_cast<int>(sizeof(reply)) - 1, false) > 0)
                    tooLargeOk = juce::String::fromUTF8(reply).contains("413");
            }
        }

        const int tracksBefore = te::getAudioTracks(edit).size();
        guarded.stop();

        check("Phase2_2C_BearerAuthAndOriginCheck",
              noToken.status == 401
                  && wrongToken.status == 401
                  && evilOrigin.status == 403
                  && nestedOrigin.status == 403
                  && tooLargeOk
                  && te::getAudioTracks(edit).size() == tracksBefore);
    }

    // 2C. Read-only by default, and a write grant allows a command through the
    // message thread, plus the MCP route, the stop switch and SSE events.
    {
        const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusPhase2Live_"
                                              + juce::String(juce::Time::currentTimeMillis()));
        LoopbackServer server(session, runDir);
        const bool started = server.start();
        const int port = server.getPort();
        const auto token = server.getToken();

        const auto summary = httpRequest(port, "POST", "/command",
                                         makeCommandBody("state.summary", juce::var()), token);
        juce::var summaryEnvelope;
        juce::JSON::parse(summary.body, summaryEnvelope);

        auto createArgs = makeObject();
        const auto newName = uniqueName("Loopback Track");
        setProp(createArgs, "name", newName);
        setProp(createArgs, "kind", "midi");
        const auto readOnlyCreate = httpRequest(port, "POST", "/command",
                                                makeCommandBody("track.create", createArgs), token);
        juce::var readOnlyEnvelope;
        juce::JSON::parse(readOnlyCreate.body, readOnlyEnvelope);

        server.setWriteGrant(true);
        const auto writeCreate = httpRequest(port, "POST", "/command",
                                             makeCommandBody("track.create", createArgs), token);
        juce::var writeEnvelope;
        juce::JSON::parse(writeCreate.body, writeEnvelope);

        // UTF-8 in the JSON body must survive the byte-based HTTP reader.
        const auto utf8Name = juce::String::fromUTF8("Kanal R\xc3\x98" "DE \xc4\x9e");
        auto renameArgs = makeObject();
        setProp(renameArgs, "trackId",
                property(property(writeEnvelope, "readback"), "trackId"));
        setProp(renameArgs, "name", utf8Name);
        const auto renameResult = httpRequest(port, "POST", "/command",
                                              makeCommandBody("track.rename", renameArgs), token);
        juce::var renameEnvelope;
        juce::JSON::parse(renameResult.body, renameEnvelope);
        const bool utf8Ok = property(property(renameEnvelope, "readback"), "name").toString()
                            == utf8Name;

        auto rpcBody = makeObject();
        setProp(rpcBody, "jsonrpc", "2.0");
        setProp(rpcBody, "id", 77);
        setProp(rpcBody, "method", "initialize");
        setProp(rpcBody, "params", makeObject());
        const auto mcp = httpRequest(port, "POST", "/mcp", juce::JSON::toString(rpcBody, false), token);
        juce::var mcpEnvelope;
        juce::JSON::parse(mcp.body, mcpEnvelope);

        // SSE: connect, then mutate and wait for one event.
        juce::StreamingSocket sse;
        const bool sseConnected = sse.connect("127.0.0.1", port, 1500);
        const auto sseRequest = "GET /events HTTP/1.1\r\nHost: 127.0.0.1\r\n"
                                "Authorization: Bearer " + token + "\r\n\r\n";
        sse.write(sseRequest.toRawUTF8(), static_cast<int>(sseRequest.getNumBytesAsUTF8()));

        juce::String sseBuffer;
        const auto readSse = [&] {
            char buffer[4096] {};
            const int bytes = sse.read(buffer, static_cast<int>(sizeof(buffer)), false);

            if (bytes > 0)
                sseBuffer += juce::String::fromUTF8(buffer, bytes);
        };

        const auto sseDeadline = juce::Time::getMillisecondCounter() + 2000;

        while (sseBuffer.indexOf("\r\n\r\n") < 0 && juce::Time::getMillisecondCounter() < sseDeadline)
            readSse();

        auto markerArgs = makeObject();
        setProp(markerArgs, "name", uniqueName("SSE Marker"));
        setProp(markerArgs, "beat", 3.0);
        service.execute("marker.add", markerArgs);
        session.notifySessionMutated();

        auto* messageManager = juce::MessageManager::getInstance();
        const auto eventDeadline = juce::Time::getMillisecondCounter() + 4000;

        while (sseBuffer.indexOf("session.mutated") < 0
               && juce::Time::getMillisecondCounter() < eventDeadline)
        {
            messageManager->runDispatchLoopUntil(20);
            readSse();
        }

        const bool sseOk = sseConnected && sseBuffer.contains("session.mutated");

        const auto stop = httpRequest(port, "POST", "/stop", "{}", token);
        juce::var stopEnvelope;
        juce::JSON::parse(stop.body, stopEnvelope);

        check("Phase2_2C_McpHttpAndCommandAndSseEvents",
              started
                  && summary.status == 200
                  && property(summaryEnvelope, "status").toString() == "applied"
                  && readOnlyCreate.status == 200
                  && property(readOnlyEnvelope, "errorCode").toString() == "rejected.permission_denied"
                  && writeCreate.status == 200
                  && property(writeEnvelope, "status").toString() == "applied_verified"
                  && findTrackByName(edit, utf8Name) != nullptr
                  && utf8Ok
                  && mcp.status == 200
                  && property(property(mcpEnvelope, "result"), "protocolVersion").toString()
                         == "2025-06-18"
                  && sseOk
                  && stop.status == 200
                  && static_cast<bool>(property(stopEnvelope, "stopped"))
                  && ! server.hasWriteGrant());

        sse.close();
        server.stop();
    }

    // 2C-stuck. The message thread is wedged here: worker threads do the HTTP
    // work and this thread blocks in join() without pumping. A write that cannot
    // run in time must be answered with rejected.timeout, and must never run once
    // it has been cancelled.
    {
        const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusPhase2Stuck_"
                                              + juce::String(juce::Time::currentTimeMillis()));
        runDir.createDirectory();

        LoopbackServer server(session, runDir);
        const bool started = server.start();
        server.setWriteGrant(true);
        server.setDispatchTimeoutsForTests(600, 300);

        const auto port = server.getPort();
        const auto token = server.getToken();
        const auto trackName = uniqueName("Stuck Track");
        const auto body = stuckTrackBody(trackName);

        HttpResult stuck;
        int elapsedMs = 0;

        std::thread worker([&] {
            const auto startedAt = juce::Time::getMillisecondCounter();
            stuck = httpExchange(port, "POST", "/command", body, token);
            elapsedMs = static_cast<int>(juce::Time::getMillisecondCounter() - startedAt);
        });
        worker.join();

        juce::var stuckEnvelope;
        juce::JSON::parse(stuck.body, stuckEnvelope);

        pumpMessageThread(300);
        const bool neverRan = findTrackByName(edit, trackName) == nullptr;

        check("Phase2_LoopbackStuckCommandTimesOutWithoutRunning",
              started
                  && stuck.status == 503
                  && property(stuckEnvelope, "errorCode").toString() == "rejected.timeout"
                  && isBoolValue(property(stuckEnvelope, "executed"), false)
                  && elapsedMs < 3000
                  && neverRan);
    }

    // 2C-stop. A STOP that arrives behind a wedged write must not wait for it. It
    // revokes the grant at once, cancels the queued write, and answers 202 when the
    // message thread does not reply in time.
    {
        const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusPhase2StopRace_"
                                              + juce::String(juce::Time::currentTimeMillis()));
        runDir.createDirectory();

        LoopbackServer server(session, runDir);
        const bool started = server.start();
        server.setWriteGrant(true);
        server.setDispatchTimeoutsForTests(2000, 300);

        const auto port = server.getPort();
        const auto token = server.getToken();
        const auto trackName = uniqueName("Stop Race Track");
        const auto body = stuckTrackBody(trackName);

        session.togglePlay();
        const bool playingBefore = session.isPlaying();

        HttpResult writer;
        HttpResult stopper;
        int writerMs = 0;
        int stopperMs = 0;

        std::thread writerThread([&] {
            const auto startedAt = juce::Time::getMillisecondCounter();
            writer = httpExchange(port, "POST", "/command", body, token);
            writerMs = static_cast<int>(juce::Time::getMillisecondCounter() - startedAt);
        });

        juce::Thread::sleep(100);

        std::thread stopThread([&] {
            const auto startedAt = juce::Time::getMillisecondCounter();
            stopper = httpExchange(port, "POST", "/stop", "{}", token);
            stopperMs = static_cast<int>(juce::Time::getMillisecondCounter() - startedAt);
        });

        writerThread.join();
        stopThread.join();

        const bool grantRevoked = ! server.hasWriteGrant();

        juce::var writerEnvelope;
        juce::JSON::parse(writer.body, writerEnvelope);
        juce::var stopEnvelope;
        juce::JSON::parse(stopper.body, stopEnvelope);

        pumpMessageThread(300);
        const bool writeNeverRan = findTrackByName(edit, trackName) == nullptr;
        const bool transportStopped = ! session.isPlaying();

        check("Phase2_LoopbackStopNotBlockedByStuckCommand",
              started
                  && playingBefore
                  && stopper.status == 202
                  && isBoolValue(property(stopEnvelope, "stopQueued"), true)
                  && isBoolValue(property(stopEnvelope, "writeGrant"), false)
                  && stopperMs < 1500
                  && writer.status == 503
                  && property(writerEnvelope, "errorCode").toString() == "rejected.stopped"
                  && isBoolValue(property(writerEnvelope, "executed"), false)
                  && writerMs < 1000
                  && grantRevoked
                  && writeNeverRan
                  && transportStopped);
    }

    // 2C-health. One wedged request must not block the accept loop or the
    // connection pool, so GET /health still answers promptly.
    {
        const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusPhase2Health_"
                                              + juce::String(juce::Time::currentTimeMillis()));
        runDir.createDirectory();

        LoopbackServer server(session, runDir);
        const bool started = server.start();
        server.setWriteGrant(true);
        server.setDispatchTimeoutsForTests(1500, 300);

        const auto port = server.getPort();
        const auto token = server.getToken();
        const auto body = stuckTrackBody(uniqueName("Health Track"));

        HttpResult writer;
        HttpResult health;
        int healthMs = 0;

        std::thread writerThread([&] {
            writer = httpExchange(port, "POST", "/command", body, token);
        });

        juce::Thread::sleep(100);

        std::thread healthThread([&] {
            const auto startedAt = juce::Time::getMillisecondCounter();
            health = httpExchange(port, "GET", "/health");
            healthMs = static_cast<int>(juce::Time::getMillisecondCounter() - startedAt);
        });

        healthThread.join();
        writerThread.join();

        juce::var healthEnvelope;
        juce::JSON::parse(health.body, healthEnvelope);

        check("Phase2_LoopbackHealthServedWhileCommandStuck",
              started
                  && health.status == 200
                  && property(healthEnvelope, "status").toString() == "ok"
                  && healthMs < 1000
                  && writer.status == 503);
    }

    // 2D. The headless CLI and MCP attach to a live instance instead of opening
    // a throwaway session, and --offline stays local.
    {
        const auto runDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusPhase2Attach_"
                                              + juce::String(juce::Time::currentTimeMillis()));
        LoopbackServer server(session, runDir);
        server.start();
        server.setWriteGrant(true);
        const auto live = LoopbackServer::readLiveDiscovery(runDir, server.getPid());

        const auto proxyName = uniqueName("Proxy Track");
        AudioSession fallback(false);
        const int tracksBefore = te::getAudioTracks(edit).size();

        juce::StringArray commandArgs;
        commandArgs.add("--command");
        commandArgs.add("track.create");
        commandArgs.add("{\"name\":\"" + proxyName + "\",\"kind\":\"midi\"}");
        commandArgs.add("--run-dir");
        commandArgs.add(runDir.getFullPathName());
        commandArgs.add("--pid");
        commandArgs.add(juce::String(server.getPid()));

        std::atomic<int> commandExit { -1 };
        std::thread commandThread([&] {
            commandExit.store(runCommandLine(fallback, commandArgs), std::memory_order_release);
        });

        auto* messageManager = juce::MessageManager::getInstance();
        const auto deadline = juce::Time::getMillisecondCounter() + 8000;

        while (commandExit.load(std::memory_order_acquire) < 0
               && juce::Time::getMillisecondCounter() < deadline)
            messageManager->runDispatchLoopUntil(20);

        commandThread.join();

        const bool proxyOk = commandExit.load(std::memory_order_acquire) == 0
                             && findTrackByName(edit, proxyName) != nullptr
                             && te::getAudioTracks(edit).size() == tracksBefore + 1
                             && findTrackByName(fallback.getEdit(), proxyName) == nullptr;

        // MCP proxy through the same live discovery record.
        bool mcpOk = false;

        if (live.has_value())
        {
            auto initialize = makeObject();
            setProp(initialize, "jsonrpc", "2.0");
            setProp(initialize, "id", 51);
            setProp(initialize, "method", "initialize");
            setProp(initialize, "params", makeObject());
            const auto initializeLine = juce::JSON::toString(initialize, false);

            juce::var mcpResponse;
            std::atomic<bool> mcpDone { false };
            std::thread mcpThread([&] {
                mcpResponse = LoopbackServer::proxyMcpLine(*live, initializeLine);
                mcpDone.store(true, std::memory_order_release);
            });

            while (! mcpDone.load(std::memory_order_acquire)
                   && juce::Time::getMillisecondCounter() < deadline)
                messageManager->runDispatchLoopUntil(20);

            mcpThread.join();
            mcpOk = property(property(mcpResponse, "result"), "protocolVersion").toString()
                    == "2025-06-18";
        }

        server.stop();

        // Offline fallback with no discovery file stays local.
        const auto emptyRunDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                     .getChildFile("KantusPhase2Empty_"
                                                   + juce::String(juce::Time::currentTimeMillis()));
        emptyRunDir.createDirectory();
        const auto offlineName = uniqueName("Offline Track");

        juce::StringArray offlineArgs;
        offlineArgs.add("--command");
        offlineArgs.add("track.create");
        offlineArgs.add("{\"name\":\"" + offlineName + "\",\"kind\":\"midi\"}");
        offlineArgs.add("--offline");
        offlineArgs.add("--run-dir");
        offlineArgs.add(emptyRunDir.getFullPathName());

        const auto offlineExit = runCommandLine(fallback, offlineArgs);
        const bool offlineOk = offlineExit == 0
                               && findTrackByName(fallback.getEdit(), offlineName) != nullptr
                               && findTrackByName(edit, offlineName) == nullptr;

        check("Phase2_2D_SelfProcessAlive", LoopbackServer::isProcessAlive(server.getPid()));
        check("Phase2_2D_LiveDiscoveryReadable", live.has_value());

        check("Phase2_2D_CommandLineProxiesToLiveLoopback", proxyOk);
        check("Phase2_2D_McpStdioProxiesToLiveLoopback", mcpOk);
        check("Phase2_2D_OfflineFallbackWorksWhenNoLiveGui", offlineOk);
    }

    // 2E. Ctrl+K palette fuzzy search, navigation, activation and focus restore.
    {
        commands::CommandRegistry registry;
        int invokedCount = 0;

        auto addCommand = [&registry](const char* id, const char* label, const char* description) {
            commands::CommandSpec spec;
            spec.id = id;
            spec.label = label;
            spec.category = "Test";
            spec.description = description;
            spec.execute = [] {};
            registry.add(std::move(spec));
        };

        addCommand("test.paletteOne", "Palette Test One", "First test command");
        addCommand("test.paletteTwo", "Palette Test Two", "Second test command");
        addCommand("test.mute", "Mute Selected Track", "Mute or unmute the selected track.");
        addCommand("test.bounce", "Export WAV...", "Bounce the project to a stereo WAV file.");

        registry.bind("test.paletteOne", [&invokedCount] { ++invokedCount; });
        registry.bind("test.paletteTwo", [&invokedCount] { ++invokedCount; });

        const auto trackName = uniqueName("Palette Guitar");
        auto trackArgs = makeObject();
        setProp(trackArgs, "name", trackName);
        setProp(trackArgs, "kind", "audio");
        service.execute("track.create", trackArgs);

        auto markerArgs = makeObject();
        setProp(markerArgs, "name", "Palette Chorus");
        setProp(markerArgs, "beat", 6.0);
        service.execute("marker.add", markerArgs);

        CommandPaletteOverlay palette(session, registry);
        palette.rebuildItems();

        const auto hasKind = [&palette](const juce::String& query,
                                        CommandPaletteOverlay::Kind kind,
                                        const juce::String& labelPart) {
            palette.setQueryForTest(query);

            for (const auto& item : palette.filteredItems())
                if (item.kind == kind && item.label.containsIgnoreCase(labelPart))
                    return true;

            return false;
        };

        const bool searchOk = hasKind("Bounce", CommandPaletteOverlay::Kind::command, "Export WAV")
                              && hasKind("Mute Track", CommandPaletteOverlay::Kind::command,
                                         "Mute Selected Track")
                              && hasKind("Palette Guitar", CommandPaletteOverlay::Kind::track,
                                         "Palette Guitar")
                              && hasKind("Palette Chorus", CommandPaletteOverlay::Kind::marker,
                                         "Palette Chorus")
                              && hasKind("Delay", CommandPaletteOverlay::Kind::plugin, "Delay")
                              && CommandPaletteOverlay::fuzzyScore("bnc", "Bounce") >= 0
                              && CommandPaletteOverlay::fuzzyScore("zzz", "Bounce") < 0;

        palette.setQueryForTest("Palette Test");
        const int beforeIndex = palette.getSelectedIndex();
        palette.moveSelection(1);
        const int afterIndex = palette.getSelectedIndex();
        palette.activateSelectedForTest();
        const bool navigationOk = afterIndex != beforeIndex
                                  && invokedCount == 1
                                  && ! palette.isOpen();

        juce::Component focusStub;
        palette.open();
        palette.setPreviousFocusForTest(&focusStub);
        const bool blockedSingleKeys = palette.shouldBlockSingleKeyShortcuts();
        const auto escape = juce::KeyPress(juce::KeyPress::escapeKey);
        const bool escapeHandled = palette.keyPressed(escape, nullptr);
        const bool escapeOk = escapeHandled
                              && ! palette.isOpen()
                              && palette.getPreviousFocus() == &focusStub;

        check("Phase2_2E_CommandPaletteFuzzySearchAndInvoke",
              searchOk && navigationOk && blockedSingleKeys && escapeOk);
    }

    // 2E. The control bar reserves an agent presence slot at 1440 and still
    // keeps the LCD centred and the layout fitting at 1024.
    {
        const auto config = ControlBarModel::Config::defaults();
        const auto wide = ControlBarModel::layout(1440, 40, config);
        const auto narrow = ControlBarModel::layout(1024, 40, config);
        const auto* wideSlot = wide.find("agentPresence");
        const auto* narrowSlot = narrow.find("agentPresence");

        const bool lcdNotOverlapped = ! wide.lcdBounds.isEmpty()
                                      && (wideSlot == nullptr || wideSlot->bounds.isEmpty()
                                          || ! wide.lcdBounds.intersects(wideSlot->bounds));

        const bool ok = wide.fits
                        && wide.lcdCentred
                        && wideSlot != nullptr
                        && wideSlot->visible
                        && ! wideSlot->bounds.isEmpty()
                        && lcdNotOverlapped
                        && narrow.fits
                        && narrow.lcdCentred
                        && (narrowSlot == nullptr || ! narrowSlot->bounds.isEmpty()
                            || ! narrowSlot->visible);

        check("Phase2_2E_ControlBarAgentPillLayout", ok);
    }
}

} // namespace kantus::tests
