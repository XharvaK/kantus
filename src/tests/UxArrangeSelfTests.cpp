#include "tests/UxArrangeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/MarkerController.h"
#include "engine/PlayerController.h"
#include "engine/TempoGrid.h"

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

void vset(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(juce::Identifier(name), value);
}

juce::var vget(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty(juce::Identifier(name));

    return {};
}

juce::var objectOf(std::initializer_list<std::pair<const char*, juce::var>> entries)
{
    auto object = makeObject();

    for (const auto& entry : entries)
        vset(object, entry.first, entry.second);

    return object;
}

te::MidiClip* midiClipById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    for (auto* track : te::getAudioTracks(edit))
        for (auto* clip : track->getClips())
            if (clip->itemID == wanted)
                return dynamic_cast<te::MidiClip*>(clip);

    return nullptr;
}

double clipStartBeatOf(const te::Edit& edit, const te::Clip& clip)
{
    return edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
}

double clipEndBeatOf(const te::Edit& edit, const te::Clip& clip)
{
    return edit.tempoSequence.toBeats(clip.getPosition().getEnd()).inBeats();
}

std::vector<te::MidiClip*> midiClipsOnTrack(te::Edit& edit, const juce::String& trackId)
{
    std::vector<te::MidiClip*> result;
    const auto wanted = te::EditItemID::fromString(trackId);

    for (auto* track : te::getAudioTracks(edit)) {
        if (track->itemID != wanted)
            continue;

        for (auto* clip : track->getClips())
            if (auto* midi = dynamic_cast<te::MidiClip*>(clip))
                result.push_back(midi);
    }

    std::sort(result.begin(), result.end(), [&edit](te::MidiClip* a, te::MidiClip* b) {
        return clipStartBeatOf(edit, *a) < clipStartBeatOf(edit, *b);
    });
    return result;
}

struct NoteAt {
    int pitch = 0;
    double absoluteBeat = 0.0;
};

std::vector<NoteAt> notesOf(const te::Edit& edit, const te::MidiClip& clip)
{
    std::vector<NoteAt> notes;
    const double contentStart = edit.tempoSequence.toBeats(clip.getPosition().getStartOfSource()).inBeats();

    for (const auto* note : clip.getSequence().getNotes())
        if (note != nullptr)
            notes.push_back({ note->getNoteNumber(), contentStart + note->getStartBeat().inBeats() });

    std::sort(notes.begin(), notes.end(), [](const NoteAt& a, const NoteAt& b) {
        if (a.pitch != b.pitch)
            return a.pitch < b.pitch;
        return a.absoluteBeat < b.absoluteBeat;
    });
    return notes;
}

std::vector<NoteAt> notesOf(const te::Edit& edit, const std::vector<te::MidiClip*>& clips)
{
    std::vector<NoteAt> notes;

    for (const auto* clip : clips)
        if (clip != nullptr) {
            const auto part = notesOf(edit, *clip);
            notes.insert(notes.end(), part.begin(), part.end());
        }

    std::sort(notes.begin(), notes.end(), [](const NoteAt& a, const NoteAt& b) {
        if (a.pitch != b.pitch)
            return a.pitch < b.pitch;
        return a.absoluteBeat < b.absoluteBeat;
    });
    return notes;
}

bool sameNotes(const std::vector<NoteAt>& a, const std::vector<NoteAt>& b)
{
    if (a.size() != b.size())
        return false;

    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].pitch != b[i].pitch || std::abs(a[i].absoluteBeat - b[i].absoluteBeat) > 1.0e-3)
            return false;

    return true;
}

juce::String createMidiTrack(CommandService& service, const juce::String& name)
{
    const auto result = service.execute("track.create", objectOf({ { "name", name }, { "kind", "midi" } }));
    return vget(result.readback, "trackId").toString();
}

juce::var insertKeysRegion(CommandService& service, const juce::String& trackId, int bar, int bars, int seed)
{
    return service.execute("player.insert",
                           objectOf({ { "type", "keys" }, { "trackId", trackId }, { "bar", bar },
                                      { "bars", bars }, { "instrument", "keep" },
                                      { "params", objectOf({ { "seed", seed } }) } }))
        .readback;
}

} // namespace

void runUxArrangeSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    CommandService service(session);

    edit.getUndoManager().clearUndoHistory();

    // 1. The middle bar of a four bar region becomes plain MIDI; the pieces either side stay live,
    // every note keeps its pitch and absolute time, and one undo brings the whole region back.
    {
        const auto trackId = createMidiTrack(service, "UX Arrange Convert Middle");
        const auto inserted = insertKeysRegion(service, trackId, 1, 4, 71);
        const auto clipId = vget(inserted, "clipId").toString();
        auto* clip = midiClipById(edit, clipId);

        check("ux-arrange convert middle: region inserted",
              clip != nullptr && PlayerController::isPlayerRegion(*clip));

        if (clip != nullptr) {
            const auto before = notesOf(edit, *clip);
            juce::String error;
            const bool converted = PlayerController::convertBarToMidi(*clip, 1, &error);

            check("ux-arrange convert middle: bar 1 converts (" + error + ")", converted);

            auto clips = midiClipsOnTrack(edit, trackId);
            const bool layoutOk = clips.size() == 3
                                  && std::abs(clipStartBeatOf(edit, *clips[0]) - 0.0) < 1.0e-3
                                  && std::abs(clipEndBeatOf(edit, *clips[0]) - 4.0) < 1.0e-3
                                  && std::abs(clipStartBeatOf(edit, *clips[1]) - 4.0) < 1.0e-3
                                  && std::abs(clipEndBeatOf(edit, *clips[1]) - 8.0) < 1.0e-3
                                  && std::abs(clipStartBeatOf(edit, *clips[2]) - 8.0) < 1.0e-3
                                  && std::abs(clipEndBeatOf(edit, *clips[2]) - 16.0) < 1.0e-3;
            check("ux-arrange convert middle: three clips cover bars 0, 1 and 2-3", layoutOk);

            const bool playerFlags = clips.size() == 3
                                     && PlayerController::isPlayerRegion(*clips[0])
                                     && ! PlayerController::isPlayerRegion(*clips[1])
                                     && PlayerController::isPlayerRegion(*clips[2]);
            check("ux-arrange convert middle: only the middle bar is plain MIDI", playerFlags);
            check("ux-arrange convert middle: every note keeps pitch and time",
                  sameNotes(before, notesOf(edit, clips)));

            edit.getUndoManager().undo();
            auto restored = midiClipsOnTrack(edit, trackId);
            const bool restoredOk = restored.size() == 1
                                    && PlayerController::isPlayerRegion(*restored[0])
                                    && std::abs(clipStartBeatOf(edit, *restored[0])) < 1.0e-3
                                    && std::abs(clipEndBeatOf(edit, *restored[0]) - 16.0) < 1.0e-3
                                    && sameNotes(before, notesOf(edit, restored));
            check("ux-arrange convert middle: one undo restores the four bar player region", restoredOk);
        }
    }

    // 2. A one bar region converts whole; bar 0 of a four bar region leaves a one bar MIDI clip and a
    // three bar live piece.
    {
        const auto trackId = createMidiTrack(service, "UX Arrange Convert Edge");
        const auto inserted = insertKeysRegion(service, trackId, 1, 1, 72);
        const auto clipId = vget(inserted, "clipId").toString();
        auto* clip = midiClipById(edit, clipId);
        check("ux-arrange convert edge: one bar region inserted", clip != nullptr);

        if (clip != nullptr) {
            const auto before = notesOf(edit, *clip);
            const bool converted = PlayerController::convertBarToMidi(*clip, 0);
            auto clips = midiClipsOnTrack(edit, trackId);
            check("ux-arrange convert edge: a one bar region becomes plain MIDI whole",
                  converted && clips.size() == 1
                      && ! PlayerController::isPlayerRegion(*clips[0])
                      && sameNotes(before, notesOf(edit, clips)));
        }

        const auto trackId2 = createMidiTrack(service, "UX Arrange Convert First");
        const auto inserted2 = insertKeysRegion(service, trackId2, 1, 4, 73);
        const auto clipId2 = vget(inserted2, "clipId").toString();
        auto* clip2 = midiClipById(edit, clipId2);
        check("ux-arrange convert edge: four bar region inserted", clip2 != nullptr);

        if (clip2 != nullptr) {
            const auto before = notesOf(edit, *clip2);
            const bool converted = PlayerController::convertBarToMidi(*clip2, 0);
            auto clips = midiClipsOnTrack(edit, trackId2);
            const bool layoutOk = converted && clips.size() == 2
                                  && std::abs(clipStartBeatOf(edit, *clips[0])) < 1.0e-3
                                  && std::abs(clipEndBeatOf(edit, *clips[0]) - 4.0) < 1.0e-3
                                  && std::abs(clipStartBeatOf(edit, *clips[1]) - 4.0) < 1.0e-3
                                  && std::abs(clipEndBeatOf(edit, *clips[1]) - 16.0) < 1.0e-3;
            check("ux-arrange convert edge: bar 0 leaves one MIDI bar and three live bars", layoutOk);
            check("ux-arrange convert edge: the live piece is still a player region",
                  clips.size() == 2 && ! PlayerController::isPlayerRegion(*clips[0])
                      && PlayerController::isPlayerRegion(*clips[1]));
            check("ux-arrange convert edge: every note keeps pitch and time",
                  sameNotes(before, notesOf(edit, clips)));
        }
    }

    // 3. The command converts an inside bar and rejects a bar past the end.
    {
        const auto trackId = createMidiTrack(service, "UX Arrange Convert Command");
        const auto inserted = insertKeysRegion(service, trackId, 1, 4, 74);
        const auto clipId = vget(inserted, "clipId").toString();

        const auto applied = service.execute("player.convertBarToMidi",
                                             objectOf({ { "clipId", clipId }, { "bar", 2 } }));
        auto clips = midiClipsOnTrack(edit, trackId);
        const bool convertedOk = applied.status == "applied_verified" && clips.size() == 3
                                 && std::abs(clipStartBeatOf(edit, *clips[0]) - 0.0) < 1.0e-3
                                 && std::abs(clipEndBeatOf(edit, *clips[0]) - 8.0) < 1.0e-3
                                 && std::abs(clipStartBeatOf(edit, *clips[1]) - 8.0) < 1.0e-3
                                 && std::abs(clipEndBeatOf(edit, *clips[1]) - 12.0) < 1.0e-3
                                 && ! PlayerController::isPlayerRegion(*clips[1])
                                 && PlayerController::isPlayerRegion(*clips[0])
                                 && PlayerController::isPlayerRegion(*clips[2]);
        check("ux-arrange command: bar 2 converts", convertedOk);

        const auto trackId2 = createMidiTrack(service, "UX Arrange Convert Reject");
        const auto inserted2 = insertKeysRegion(service, trackId2, 1, 4, 75);
        const auto clipId2 = vget(inserted2, "clipId").toString();
        const auto rejected = service.execute("player.convertBarToMidi",
                                              objectOf({ { "clipId", clipId2 }, { "bar", 9 } }));
        check("ux-arrange command: bar 9 on a four bar region is rejected with an error",
              rejected.status != "applied" && rejected.status != "applied_verified"
                  && rejected.errorMessage.isNotEmpty());
    }

    // 4. Arrangement sections: two appends, a boundary move, a refusal at the first bar, a rename
    // and one undo.
    {
        for (const auto& marker : MarkerController::getMarkers(edit))
            MarkerController::remove(edit, marker.markerId);

        edit.getUndoManager().clearUndoHistory();

        const auto first = MarkerController::appendSection(edit);
        const auto second = MarkerController::appendSection(edit);
        auto markers = MarkerController::getMarkers(edit);
        const bool appended = first.ok && second.ok && markers.size() == 2
                              && markers[0].name == "Intro" && markers[1].name == "Verse"
                              && std::abs(markers[0].startBeat) < 1.0e-3
                              && std::abs(markers[0].lengthBeats - 32.0) < 1.0e-3
                              && std::abs(markers[1].startBeat - 32.0) < 1.0e-3
                              && std::abs(markers[1].lengthBeats - 32.0) < 1.0e-3;
        check("ux-arrange arrangement: two appends make Intro at bar 0 and Verse at bar 8", appended);

        const int verseId = markers.size() > 1 ? markers[1].markerId : 0;
        const auto moved = MarkerController::moveBoundary(edit, verseId, 24.0);
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: moving the boundary to bar 6 gives 6 and 10 bar sections",
              moved.ok && markers.size() == 2
                  && std::abs(markers[0].lengthBeats - 24.0) < 1.0e-3
                  && std::abs(markers[1].startBeat - 24.0) < 1.0e-3
                  && std::abs(markers[1].lengthBeats - 40.0) < 1.0e-3);

        const auto refused = MarkerController::moveBoundary(edit, verseId, 0.0);
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: moving the boundary to bar 0 is refused",
              ! refused.ok
                  || (markers.size() == 2 && std::abs(markers[0].lengthBeats - 4.0) < 1.0e-3));

        const auto renamed = MarkerController::rename(edit, verseId, "Chorus");
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: renaming Verse to Chorus sticks",
              renamed.ok && markers.size() == 2 && markers[1].name == "Chorus");

        edit.getUndoManager().undo();
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: one undo reverts the rename",
              markers.size() == 2 && markers[1].name == "Verse");
    }

}

} // namespace kantus::tests
