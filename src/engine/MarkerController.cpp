#include "engine/MarkerController.h"

#include "engine/AudioSession.h"
#include "engine/CycleController.h"
#include "engine/SessionSafety.h"
#include "engine/TempoGrid.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

const juce::Identifier kMarkerColorProp { "kantusMarkerColor" };
const juce::Identifier kMarkerTextProp { "kantusMarkerText" };
const juce::Identifier kMarkerFlagProp { "kantusFlag" };
const juce::Identifier kMarkerLaneVisibleProp { "kantusShowMarkerLane" };
const juce::Identifier kGlobalTracksVisibleProp { "kantusShowGlobalTracks" };

std::vector<te::MarkerClip*> collectMarkerClips(const te::Edit& edit)
{
    std::vector<te::MarkerClip*> result;
    if (auto* track = edit.getMarkerTrack()) {
        for (auto* clip : track->getClips()) {
            if (auto* marker = dynamic_cast<te::MarkerClip*>(clip))
                result.push_back(marker);
        }
    }

    std::sort(result.begin(), result.end(), [](te::MarkerClip* a, te::MarkerClip* b) {
        const auto aPos = a->getPosition().getStart();
        const auto bPos = b->getPosition().getStart();
        if (aPos == bPos)
            return a->getMarkerID() < b->getMarkerID();
        return aPos < bPos;
    });
    return result;
}

constexpr int kDefaultSectionBars = 8;

double startBeatOf(const te::Edit& edit, const te::Clip& clip)
{
    return edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
}

bool isFlag(const te::MarkerClip& marker)
{
    return MarkerController::kindOf(marker) == MarkerController::Kind::flag;
}

std::vector<MarkerController::MarkerInfo> onlyKind(std::vector<MarkerController::MarkerInfo> markers,
                                                   MarkerController::Kind kind)
{
    std::erase_if(markers, [kind](const MarkerController::MarkerInfo& info) { return info.kind != kind; });
    return markers;
}

MarkerController::Kind kindFromArgs(const juce::var& args)
{
    return args.isObject() && args.getProperty("kind", {}).toString() == "marker"
               ? MarkerController::Kind::flag
               : MarkerController::Kind::section;
}

te::MarkerClip* resolveMarker(const te::Edit& edit, const juce::var& args)
{
    if (!args.isObject())
        return nullptr;

    if (args.hasProperty("markerId")) {
        const int id = static_cast<int>(args.getProperty("markerId", 0));
        return edit.getMarkerManager().getMarkerByID(id);
    }

    if (args.hasProperty("index")) {
        const int index = static_cast<int>(args.getProperty("index", -1));
        const auto clips = collectMarkerClips(edit);
        if (index >= 0 && index < static_cast<int>(clips.size()))
            return clips[static_cast<std::size_t>(index)];
    }

    return nullptr;
}

} // namespace

MarkerController::Result MarkerController::Result::success(const juce::String& id,
                                                          const juce::String& text,
                                                          int marker,
                                                          double beat)
{
    Result r;
    r.ok = true;
    r.commandId = id;
    r.message = text;
    r.markerId = marker;
    r.startBeat = beat;
    return r;
}

MarkerController::Result MarkerController::Result::failure(const juce::String& id,
                                                           const juce::String& code,
                                                           const juce::String& text)
{
    Result r;
    r.ok = false;
    r.commandId = id;
    r.errorCode = code;
    r.message = text;
    return r;
}

juce::StringArray MarkerController::getCommandIds()
{
    return {
        "kantus.marker.add",
        "kantus.marker.rename",
        "kantus.marker.move",
        "kantus.marker.resize",
        "kantus.marker.remove",
        "kantus.marker.gotoNext",
        "kantus.marker.gotoPrevious",
        "kantus.marker.cycleToMarker",
        "kantus.marker.setColor",
        "kantus.marker.setNotes",
        "kantus.marker.gotoByNumber"
    };
}

juce::var MarkerController::describeCommands()
{
    juce::Array<juce::var> list;
    auto addCmd = [&list](const juce::String& id, const juce::String& desc, const juce::StringArray& argNames) {
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("id", id);
        obj->setProperty("description", desc);
        juce::Array<juce::var> argsArr;
        for (const auto& a : argNames)
            argsArr.add(a);
        obj->setProperty("args", argsArr);
        list.add(juce::var(obj.release()));
    };

    addCmd("kantus.marker.add", "Add a section (kind: section) or a marker flag (kind: marker) at a beat, or at the playhead.",
           { "name", "startBeat", "lengthBeats", "kind" });
    addCmd("kantus.marker.rename", "Rename a marker. Arguments: markerId or index, name.", { "markerId", "index", "name" });
    addCmd("kantus.marker.move", "Move a marker to a beat. Arguments: markerId or index, startBeat.", { "markerId", "index", "startBeat" });
    addCmd("kantus.marker.resize", "Set a section's length in beats. Arguments: markerId or index, lengthBeats.", { "markerId", "index", "lengthBeats" });
    addCmd("kantus.marker.remove", "Delete a marker. Arguments: markerId or index.", { "markerId", "index" });
    addCmd("kantus.marker.gotoNext", "Move the playhead to the next marker.", {});
    addCmd("kantus.marker.gotoPrevious", "Move the playhead to the previous marker.", {});
    addCmd("kantus.marker.cycleToMarker", "Set the cycle range to a section, or from a marker to the next one.",
           { "markerId", "index" });
    addCmd("kantus.marker.setColor", "Set a marker colour. Arguments: markerId or index, argb.",
           { "markerId", "index", "argb" });
    addCmd("kantus.marker.setNotes", "Set multi-line marker notes. Arguments: markerId or index, text.",
           { "markerId", "index", "text" });
    addCmd("kantus.marker.gotoByNumber", "Move the playhead to marker 1..9 in start order.",
           { "number" });
    return juce::var(list);
}

std::vector<MarkerController::MarkerInfo> MarkerController::getMarkers(const te::Edit& edit)
{
    std::vector<MarkerInfo> result;
    for (auto* marker : collectMarkerClips(edit)) {
        if (marker == nullptr)
            continue;

        const auto position = marker->getPosition();
        MarkerInfo info;
        info.markerId = marker->getMarkerID();
        info.name = marker->getName();
        info.startBeat = edit.tempoSequence.toBeats(position.getStart()).inBeats();
        info.lengthBeats = std::max(0.0, edit.tempoSequence.toBeats(position.getEnd()).inBeats() - info.startBeat);
        info.startSeconds = position.getStart().inSeconds();
        info.colorArgb = static_cast<juce::uint32>(
            static_cast<juce::int64>(marker->state.getProperty(kMarkerColorProp, 0)));
        info.text = marker->state.getProperty(kMarkerTextProp).toString();
        info.kind = kindOf(*marker);
        result.push_back(std::move(info));
    }

    // A section lasts until the next one starts, however long its clip was made: the lane draws it
    // so, and the players and the parts have to follow what the lane shows.
    MarkerInfo* previous = nullptr;
    for (auto& info : result) {
        if (info.kind != Kind::section)
            continue;
        if (previous != nullptr)
            previous->lengthBeats = info.startBeat - previous->startBeat;
        previous = &info;
    }
    return result;
}

std::vector<MarkerController::MarkerInfo> MarkerController::getSectionMarkers(const te::Edit& edit)
{
    return onlyKind(getMarkers(edit), Kind::section);
}

std::vector<MarkerController::MarkerInfo> MarkerController::getFlags(const te::Edit& edit)
{
    return onlyKind(getMarkers(edit), Kind::flag);
}

MarkerController::Kind MarkerController::kindOf(const te::MarkerClip& marker)
{
    return static_cast<bool>(marker.state.getProperty(kMarkerFlagProp, false)) ? Kind::flag : Kind::section;
}

te::MarkerClip* MarkerController::findMarker(const te::Edit& edit, int markerId)
{
    return edit.getMarkerManager().getMarkerByID(markerId);
}

double MarkerController::endForNewSection(const te::Edit& edit, double startBeat)
{
    double endBeat = startBeat + defaultSectionLength(edit, startBeat);

    for (const auto& section : getSectionMarkers(edit)) {
        const double sectionEnd = section.startBeat + section.lengthBeats;
        if (section.startBeat < startBeat && startBeat < sectionEnd - 1.0e-6)
            endBeat = sectionEnd;
        else if (section.startBeat > startBeat)
            endBeat = std::min(endBeat, section.startBeat);
    }

    return endBeat;
}

MarkerController::Result MarkerController::add(te::Edit& edit,
                                               const juce::String& name,
                                               double startBeat,
                                               double lengthBeats,
                                               Kind kind)
{
    if (!std::isfinite(startBeat) || !std::isfinite(lengthBeats))
        return Result::failure("kantus.marker.add", "badBeat", "Marker position must be finite.");

    const bool flag = kind == Kind::flag;
    const juce::String action = flag ? "Add Marker" : "New Section";

    // One on top of the other would hide it.
    if (flag)
        for (const auto& other : getFlags(edit))
            if (std::abs(other.startBeat - std::max(0.0, startBeat)) < 1.0e-3)
                return Result::failure("kantus.marker.add", "markerThere", "\"" + other.name + "\" is already here.");

    // The transaction also covers the marker track, when the song has none yet.
    undo::beginTransaction(edit, action);
    edit.ensureMarkerTrack();
    if (edit.getMarkerTrack() == nullptr)
        return Result::failure("kantus.marker.add", "noMarkerTrack", "Could not create the marker track.");

    const double beat = std::max(0.0, startBeat);
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat));
    const double endBeat = lengthBeats > 0.0 ? beat + lengthBeats : endForNewSection(edit, beat);
    const auto length = ! flag ? edit.tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat)) - start : te::TimeDuration();
    const auto count = static_cast<int>((flag ? getFlags(edit) : getSectionMarkers(edit)).size());

    const int nextId = edit.getMarkerManager().getNextUniqueID();
    auto markerPtr = edit.getMarkerManager().createMarker(nextId, start, length, te::Clip::syncBarsBeats, nullptr);
    auto* marker = dynamic_cast<te::MarkerClip*>(markerPtr.get());
    if (marker == nullptr)
        return Result::failure("kantus.marker.add", "createFailed", "Could not create the marker clip.");

    marker->setName(name.isNotEmpty() ? name
                                      : flag ? "Marker " + juce::String(count + 1) : sectionNameFor(count));

    if (flag) {
        auto& um = edit.getUndoManager();
        marker->state.setProperty(kMarkerFlagProp, true, &um);

        if (! isLaneVisible(edit))
            edit.state.setProperty(kMarkerLaneVisibleProp, true, &um);
    }

    return Result::success("kantus.marker.add", action, marker->getMarkerID(), beat);
}

MarkerController::Result MarkerController::turnIntoSection(te::Edit& edit, int markerId)
{
    const juce::String command = "kantus.marker.turnIntoSection";
    auto* marker = findMarker(edit, markerId);
    if (marker == nullptr)
        return Result::failure(command, "unknownMarker", "No marker with id " + juce::String(markerId));
    if (! isFlag(*marker))
        return Result::failure(command, "alreadySection", "This is a section already.");

    const double beat = tempoGrid::snapToBar(edit.tempoSequence, startBeatOf(edit, *marker));
    double endBeat = beat + defaultSectionLength(edit, beat);
    te::MarkerClip* around = nullptr;
    const auto sections = getSectionMarkers(edit);

    for (std::size_t i = 0; i < sections.size(); ++i) {
        const auto& section = sections[i];
        const double sectionEnd = i + 1 < sections.size()
                                      ? sections[i + 1].startBeat
                                      : section.startBeat + (section.lengthBeats > 0.0
                                                                 ? section.lengthBeats
                                                                 : defaultSectionLength(edit, section.startBeat));

        if (std::abs(section.startBeat - beat) < 1.0e-6)
            return Result::failure(command, "sectionStartsHere", "A section already starts there.");

        if (section.startBeat < beat && beat < sectionEnd - 1.0e-6) {
            around = findMarker(edit, section.markerId);
            endBeat = sectionEnd;
        } else if (section.startBeat > beat) {
            endBeat = std::min(endBeat, section.startBeat);
        }
    }

    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat));
    undo::beginTransaction(edit, "Turn Marker into a Section");

    if (around != nullptr)
        around->setEnd(start, true);

    marker->state.removeProperty(kMarkerFlagProp, &edit.getUndoManager());
    marker->setStart(start, true, true);
    marker->setEnd(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat)), true);
    return Result::success(command, "Turn Marker into a Section", markerId, beat);
}

MarkerController::Result MarkerController::rename(te::Edit& edit, int markerId, const juce::String& name)
{
    auto* marker = findMarker(edit, markerId);
    if (marker == nullptr)
        return Result::failure("kantus.marker.rename", "unknownMarker", "No marker with id " + juce::String(markerId));

    const auto trimmed = name.trim();
    if (trimmed.isEmpty())
        return Result::failure("kantus.marker.rename", "emptyName", "The name must not be empty.");

    const juce::String action = isFlag(*marker) ? "Rename Marker" : "Rename Section";
    undo::beginTransaction(edit, action);
    marker->setName(trimmed);
    return Result::success("kantus.marker.rename", action, markerId, startBeatOf(edit, *marker));
}

MarkerController::Result MarkerController::setColor(te::Edit& edit, int markerId, juce::uint32 argb)
{
    auto* marker = findMarker(edit, markerId);
    if (marker == nullptr)
        return Result::failure("kantus.marker.setColor", "unknownMarker", "No marker with id " + juce::String(markerId));

    undo::beginTransaction(edit, "Set Marker Colour");
    marker->state.setProperty(kMarkerColorProp,
                              static_cast<juce::int64>(argb),
                              &edit.getUndoManager());
    return Result::success("kantus.marker.setColor", "Set Marker Colour", markerId,
                           edit.tempoSequence.toBeats(marker->getPosition().getStart()).inBeats());
}

MarkerController::Result MarkerController::setNotes(te::Edit& edit, int markerId, const juce::String& text)
{
    auto* marker = findMarker(edit, markerId);
    if (marker == nullptr)
        return Result::failure("kantus.marker.setNotes", "unknownMarker", "No marker with id " + juce::String(markerId));

    undo::beginTransaction(edit, "Set Marker Notes");
    marker->state.setProperty(kMarkerTextProp, text, &edit.getUndoManager());
    return Result::success("kantus.marker.setNotes", "Set Marker Notes", markerId,
                           edit.tempoSequence.toBeats(marker->getPosition().getStart()).inBeats());
}

MarkerController::Result MarkerController::gotoByNumber(te::Edit& edit, int oneBasedIndex)
{
    const auto markers = collectMarkerClips(edit);

    if (oneBasedIndex < 1 || oneBasedIndex > 9)
        return Result::failure("kantus.marker.gotoByNumber", "badNumber", "Marker number must be 1..9.");

    if (oneBasedIndex > static_cast<int>(markers.size()))
        return Result::failure("kantus.marker.gotoByNumber", "noSuchMarker",
                               "There are only " + juce::String(static_cast<int>(markers.size()))
                                   + " markers.");

    auto* marker = markers[static_cast<std::size_t>(oneBasedIndex - 1)];

    if (marker == nullptr)
        return Result::failure("kantus.marker.gotoByNumber", "noSuchMarker", "Marker not found.");

    if (edit.getTransport().isRecording())
        return Result::failure("kantus.marker.gotoByNumber", "recording", "Stop recording first.");

    const auto position = marker->getPosition().getStart();
    edit.getTransport().setPosition(position);
    return Result::success("kantus.marker.gotoByNumber", "Go to Marker " + juce::String(oneBasedIndex),
                           marker->getMarkerID(),
                           edit.tempoSequence.toBeats(position).inBeats());
}

MarkerController::Result MarkerController::setLaneVisible(te::Edit& edit, bool visible)
{
    undo::beginTransaction(edit, visible ? "Show Markers" : "Hide Markers");
    edit.state.setProperty(kMarkerLaneVisibleProp, visible, &edit.getUndoManager());
    return Result::success("kantus.view.toggleMarkerLane",
                           visible ? "Markers Shown" : "Markers Hidden",
                           0, 0.0);
}

bool MarkerController::isLaneVisible(const te::Edit& edit)
{
    return static_cast<bool>(edit.state.getProperty(kMarkerLaneVisibleProp, true));
}

void MarkerController::setGlobalTracksVisible(te::Edit& edit, bool visible)
{
    // View state: written without the UndoManager, so showing or hiding the lanes never
    // creates a history step and never touches markers, tempo or signatures.
    edit.state.setProperty(kGlobalTracksVisibleProp, visible, nullptr);
}

bool MarkerController::areGlobalTracksVisible(const te::Edit& edit)
{
    return static_cast<bool>(edit.state.getProperty(kGlobalTracksVisibleProp, false));
}

MarkerController::Result MarkerController::move(te::Edit& edit, int markerId, double startBeat)
{
    auto* marker = findMarker(edit, markerId);
    if (marker == nullptr)
        return Result::failure("kantus.marker.move", "unknownMarker", "No marker with id " + juce::String(markerId));
    if (!std::isfinite(startBeat) || startBeat < 0.0)
        return Result::failure("kantus.marker.move", "badBeat", "Marker position must be zero or greater.");

    const auto position = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const juce::String action = isFlag(*marker) ? "Move Marker" : "Move Section";
    undo::beginTransaction(edit, action);
    marker->setStart(position, true, true);
    return Result::success("kantus.marker.move", action, markerId, startBeat);
}

MarkerController::Result MarkerController::resize(te::Edit& edit, int markerId, double lengthBeats)
{
    auto* marker = findMarker(edit, markerId);
    if (marker == nullptr)
        return Result::failure("kantus.marker.resize", "unknownMarker", "No marker with id " + juce::String(markerId));
    if (!std::isfinite(lengthBeats) || lengthBeats < 0.0)
        return Result::failure("kantus.marker.resize", "badLength", "The length must be zero or greater.");
    if (isFlag(*marker))
        return Result::failure("kantus.marker.resize", "noLength", "A marker is a place, so it has no length. Sections have one.");

    const auto start = marker->getPosition().getStart();
    const double startBeat = edit.tempoSequence.toBeats(start).inBeats();

    // A zero length asks for the same default the marker track gives new markers.
    const double beats = lengthBeats <= 0.0
                             ? edit.tempoSequence.getTempoAt(start).getMatchingTimeSig().numerator.get()
                             : lengthBeats;

    // A section ends where the next one starts, so that one's start moves along.
    const auto sections = getSectionMarkers(edit);
    for (std::size_t i = 0; i + 1 < sections.size(); ++i)
        if (sections[i].markerId == markerId) {
            auto result = moveBoundary(edit, sections[i + 1].markerId, startBeat + beats);
            result.commandId = "kantus.marker.resize";
            result.markerId = markerId;
            result.startBeat = startBeat;
            return result;
        }

    undo::beginTransaction(edit, "Change Section Length");
    marker->setEnd(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + beats)), true);
    return Result::success("kantus.marker.resize", "Change Section Length", markerId, startBeat);
}

double MarkerController::defaultSectionLength(const te::Edit& edit, double startBeat)
{
    const int bar = tempoGrid::barNumberForBeat(edit.tempoSequence, startBeat);
    return tempoGrid::beatForBarNumber(edit.tempoSequence, bar + kDefaultSectionBars) - startBeat;
}

juce::String MarkerController::sectionNameFor(int index)
{
    static const char* names[] = { "Intro", "Verse", "Chorus", "Bridge", "Outro" };

    if (index >= 0 && index < 5)
        return names[index];

    return "Verse";
}

MarkerController::Result MarkerController::appendSection(te::Edit& edit)
{
    const auto markers = getSectionMarkers(edit);
    double startBeat = 0.0;

    if (! markers.empty()) {
        const auto& last = markers.back();
        const double length = last.lengthBeats > 0.0 ? last.lengthBeats
                                                     : defaultSectionLength(edit, last.startBeat);
        startBeat = last.startBeat + length;
    }

    const double lengthBeats = defaultSectionLength(edit, startBeat);
    const auto name = sectionNameFor(static_cast<int>(markers.size()));

    edit.ensureMarkerTrack();
    auto* track = edit.getMarkerTrack();
    if (track == nullptr)
        return Result::failure("kantus.marker.appendSection", "noMarkerTrack",
                               "Could not create the marker track.");

    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto length = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats)) - start;

    undo::beginTransaction(edit, "New Section");

    const int nextId = edit.getMarkerManager().getNextUniqueID();
    auto markerPtr = edit.getMarkerManager().createMarker(nextId, start, length, te::Clip::syncBarsBeats, nullptr);
    auto* marker = dynamic_cast<te::MarkerClip*>(markerPtr.get());
    if (marker == nullptr)
        return Result::failure("kantus.marker.appendSection", "createFailed",
                               "Could not create the marker clip.");

    marker->setName(name);
    return Result::success("kantus.marker.appendSection", "New Section",
                           marker->getMarkerID(), startBeat);
}

MarkerController::Result MarkerController::moveBoundary(te::Edit& edit, int rightMarkerId, double newStartBeat)
{
    const auto markers = getSectionMarkers(edit);
    int index = -1;

    for (int i = 0; i < static_cast<int>(markers.size()); ++i)
        if (markers[static_cast<std::size_t>(i)].markerId == rightMarkerId)
            index = i;

    if (index < 0)
        return Result::failure("kantus.marker.moveBoundary", "unknownMarker",
                               "No section with id " + juce::String(rightMarkerId));
    if (! std::isfinite(newStartBeat))
        return Result::failure("kantus.marker.moveBoundary", "badBeat", "Boundary position must be finite.");

    const auto* left = index > 0 ? &markers[static_cast<std::size_t>(index - 1)] : nullptr;
    const auto& right = markers[static_cast<std::size_t>(index)];
    const double rightEnd = static_cast<std::size_t>(index) + 1 < markers.size()
                                ? markers[static_cast<std::size_t>(index) + 1].startBeat
                                : right.startBeat
                                      + (right.lengthBeats > 0.0 ? right.lengthBeats
                                                                 : defaultSectionLength(edit, right.startBeat));
    const double snapped = tempoGrid::snapToBar(edit.tempoSequence, std::max(0.0, newStartBeat));

    const double leftMinEnd = left != nullptr
                                  ? tempoGrid::beatForBarNumber(
                                        edit.tempoSequence,
                                        tempoGrid::barNumberForBeat(edit.tempoSequence, left->startBeat) + 1)
                                  : 0.0;
    const int rightEndBar = tempoGrid::barNumberForBeat(edit.tempoSequence,
                                                        juce::jmax(right.startBeat, rightEnd - 0.001));
    const double rightMinStart = tempoGrid::beatForBarNumber(edit.tempoSequence, rightEndBar);

    if (snapped < leftMinEnd - 1.0e-6 || snapped > rightMinStart + 1.0e-6)
        return Result::failure("kantus.marker.moveBoundary", "tooShort",
                               "Each section must keep at least one bar.");

    auto* leftMarker = left != nullptr ? findMarker(edit, left->markerId) : nullptr;
    auto* rightMarker = findMarker(edit, right.markerId);
    if ((left != nullptr && leftMarker == nullptr) || rightMarker == nullptr)
        return Result::failure("kantus.marker.moveBoundary", "unknownMarker", "The boundary markers are gone.");

    const auto boundaryTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(snapped));
    undo::beginTransaction(edit, "Move Section Edge");
    if (leftMarker != nullptr)
        leftMarker->setEnd(boundaryTime, true);
    rightMarker->setStart(boundaryTime, true, false);

    return Result::success("kantus.marker.moveBoundary", "Move Section Edge",
                           right.markerId, snapped);
}

MarkerController::Result MarkerController::moveLastSectionEnd(te::Edit& edit, double newEndBeat)
{
    const juce::String command = "kantus.marker.moveLastSectionEnd";
    const auto sections = getSectionMarkers(edit);
    auto* marker = sections.empty() ? nullptr : findMarker(edit, sections.back().markerId);
    if (marker == nullptr)
        return Result::failure(command, "noSections", "This song has no sections yet.");
    if (! std::isfinite(newEndBeat))
        return Result::failure(command, "badBeat", "Boundary position must be finite.");

    const auto& last = sections.back();
    const double snapped = tempoGrid::snapToBar(edit.tempoSequence, newEndBeat);
    const double minEnd = tempoGrid::beatForBarNumber(
        edit.tempoSequence, tempoGrid::barNumberForBeat(edit.tempoSequence, last.startBeat) + 1);
    if (snapped < minEnd - 1.0e-6)
        return Result::failure(command, "tooShort", "Each section must keep at least one bar.");

    undo::beginTransaction(edit, "Move Section Edge");
    marker->setEnd(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(snapped)), true);
    return Result::success(command, "Move Section Edge", last.markerId, last.startBeat);
}

MarkerController::Result MarkerController::remove(te::Edit& edit, int markerId)
{
    auto* marker = findMarker(edit, markerId);
    if (marker == nullptr)
        return Result::failure("kantus.marker.remove", "unknownMarker", "No marker with id " + juce::String(markerId));

    // Removing a section here takes only its name and edges; the music stays.
    const double beat = startBeatOf(edit, *marker);
    const juce::String action = isFlag(*marker) ? "Delete Marker" : "Remove Section";
    undo::beginTransaction(edit, action);
    marker->removeFromParent();
    return Result::success("kantus.marker.remove", action, markerId, beat);
}

MarkerController::Result MarkerController::gotoNext(te::Edit& edit, double fromBeat)
{
    if (edit.getTransport().isRecording())
        return Result::failure("kantus.marker.gotoNext", "recording", "Stop recording first.");

    const auto from = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, fromBeat)));
    if (auto* marker = edit.getMarkerManager().getNextMarker(from)) {
        const double beat = edit.tempoSequence.toBeats(marker->getPosition().getStart()).inBeats();
        edit.getTransport().setPosition(marker->getPosition().getStart());
        return Result::success("kantus.marker.gotoNext", "Go to Next Marker", marker->getMarkerID(), beat);
    }

    return Result::failure("kantus.marker.gotoNext", "noNextMarker", "There is no marker after the playhead.");
}

MarkerController::Result MarkerController::gotoPrevious(te::Edit& edit, double fromBeat)
{
    if (edit.getTransport().isRecording())
        return Result::failure("kantus.marker.gotoPrevious", "recording", "Stop recording first.");

    const auto from = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, fromBeat)));
    if (auto* marker = edit.getMarkerManager().getPrevMarker(from)) {
        const double beat = edit.tempoSequence.toBeats(marker->getPosition().getStart()).inBeats();
        edit.getTransport().setPosition(marker->getPosition().getStart());
        return Result::success("kantus.marker.gotoPrevious", "Go to Previous Marker", marker->getMarkerID(), beat);
    }

    return Result::failure("kantus.marker.gotoPrevious", "noPreviousMarker", "There is no marker before the playhead.");
}

MarkerController::Result MarkerController::cycleToMarker(te::Edit& edit, SessionSafety* safety, int markerId)
{
    auto* marker = findMarker(edit, markerId);
    if (marker == nullptr)
        return Result::failure("kantus.marker.cycleToMarker", "unknownMarker", "No marker with id " + juce::String(markerId));

    const double startBeat = edit.tempoSequence.toBeats(marker->getPosition().getStart()).inBeats();
    double endBeat = startBeat;

    // A section ends where the next section starts, whatever flags stand in it. A flag has no end of
    // its own, so its cycle runs to the next flag or section.
    const bool flag = isFlag(*marker);
    for (const auto& next : flag ? getMarkers(edit) : getSectionMarkers(edit)) {
        if (next.startBeat > startBeat + CycleController::kMinRangeBeats) {
            endBeat = next.startBeat;
            break;
        }
    }

    if (! flag && endBeat <= startBeat + CycleController::kMinRangeBeats)
        endBeat = edit.tempoSequence.toBeats(marker->getPosition().getEnd()).inBeats();

    if (endBeat <= startBeat + CycleController::kMinRangeBeats) {
        const auto time = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
        const auto& sig = edit.tempoSequence.getTimeSigAt(time);
        endBeat = startBeat + std::max(1, sig.numerator.get());
    }

    const auto result = CycleController::setRange(edit, safety, startBeat, endBeat, true);
    if (!result.ok)
        return Result::failure("kantus.marker.cycleToMarker", result.errorCode, result.message);

    return Result::success("kantus.marker.cycleToMarker", "Cycle to Marker", markerId, startBeat);
}

MarkerController::Result MarkerController::applyCommand(AudioSession& session,
                                                        const juce::String& commandId,
                                                        const juce::var& args)
{
    auto result = applyCommand(session.getEdit(), &session.getSessionSafety(), commandId, args);
    if (result.ok)
        session.notifySessionMutated();
    return result;
}

MarkerController::Result MarkerController::applyCommand(te::Edit& edit,
                                                        SessionSafety* safety,
                                                        const juce::String& commandId,
                                                        const juce::var& args)
{
    const double playheadBeat = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();

    if (commandId == "kantus.marker.add") {
        const auto name = args.isObject() ? args.getProperty("name", "").toString() : juce::String{};
        const double beat = (args.isObject() && args.hasProperty("startBeat"))
                                ? static_cast<double>(args.getProperty("startBeat", playheadBeat))
                                : playheadBeat;
        const double length = (args.isObject() && args.hasProperty("lengthBeats"))
                                  ? static_cast<double>(args.getProperty("lengthBeats", 0.0))
                                  : 0.0;
        const auto result = add(edit, name, beat, length, kindFromArgs(args));
        if (result.ok && safety != nullptr)
            safety->markEdited();
        return result;
    }

    if (commandId == "kantus.marker.rename") {
        auto* marker = resolveMarker(edit, args);
        if (marker == nullptr)
            return Result::failure(commandId, "unknownMarker", "No marker selected.");
        const auto name = args.isObject() ? args.getProperty("name", "").toString() : juce::String{};
        auto result = rename(edit, marker->getMarkerID(), name);
        if (result.ok && safety != nullptr)
            safety->markEdited();
        return result;
    }

    if (commandId == "kantus.marker.move") {
        auto* marker = resolveMarker(edit, args);
        if (marker == nullptr)
            return Result::failure(commandId, "unknownMarker", "No marker selected.");
        if (!args.isObject() || !args.hasProperty("startBeat"))
            return Result::failure(commandId, "missingBeat", "move requires startBeat.");
        const double beat = static_cast<double>(args.getProperty("startBeat", 0.0));
        auto result = move(edit, marker->getMarkerID(), beat);
        if (result.ok && safety != nullptr)
            safety->markEdited();
        return result;
    }

    if (commandId == "kantus.marker.resize") {
        auto* marker = resolveMarker(edit, args);
        if (marker == nullptr)
            return Result::failure(commandId, "unknownMarker", "No marker selected.");
        if (!args.isObject() || !args.hasProperty("lengthBeats"))
            return Result::failure(commandId, "missingLength", "resize requires lengthBeats.");
        const double length = static_cast<double>(args.getProperty("lengthBeats", 0.0));
        auto result = resize(edit, marker->getMarkerID(), length);
        if (result.ok && safety != nullptr)
            safety->markEdited();
        return result;
    }

    if (commandId == "kantus.marker.remove") {
        auto* marker = resolveMarker(edit, args);
        if (marker == nullptr)
            return Result::failure(commandId, "unknownMarker", "No marker selected.");
        auto result = remove(edit, marker->getMarkerID());
        if (result.ok && safety != nullptr)
            safety->markEdited();
        return result;
    }

    if (commandId == "kantus.marker.gotoNext") {
        auto result = gotoNext(edit, playheadBeat);
        if (result.ok && safety != nullptr)
            safety->markEdited();
        return result;
    }

    if (commandId == "kantus.marker.gotoPrevious") {
        auto result = gotoPrevious(edit, playheadBeat);
        if (result.ok && safety != nullptr)
            safety->markEdited();
        return result;
    }

    if (commandId == "kantus.marker.cycleToMarker") {
        auto* marker = resolveMarker(edit, args);
        if (marker == nullptr)
            return Result::failure(commandId, "unknownMarker", "No marker selected.");
        return cycleToMarker(edit, safety, marker->getMarkerID());
    }

    if (commandId == "kantus.marker.setColor") {
        auto* marker = resolveMarker(edit, args);
        if (marker == nullptr)
            return Result::failure(commandId, "unknownMarker", "No marker selected.");
        const auto argb = static_cast<juce::uint32>(static_cast<juce::int64>(args.getProperty("argb", 0)));
        auto result = setColor(edit, marker->getMarkerID(), argb);
        if (result.ok && safety != nullptr)
            safety->markEdited();
        return result;
    }

    if (commandId == "kantus.marker.setNotes") {
        auto* marker = resolveMarker(edit, args);
        if (marker == nullptr)
            return Result::failure(commandId, "unknownMarker", "No marker selected.");
        auto result = setNotes(edit, marker->getMarkerID(), args.getProperty("text", "").toString());
        if (result.ok && safety != nullptr)
            safety->markEdited();
        return result;
    }

    if (commandId == "kantus.marker.gotoByNumber") {
        const int number = static_cast<int>(args.getProperty("number", 0));
        auto result = gotoByNumber(edit, number);
        if (result.ok && safety != nullptr)
            safety->markEdited();
        return result;
    }

    return Result::failure(commandId, "unknownCommand", "Unknown marker command: " + commandId);
}

juce::var MarkerController::toJson(const te::Edit& edit)
{
    juce::Array<juce::var> markers;
    for (const auto& info : getMarkers(edit)) {
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("id", info.markerId);
        obj->setProperty("name", info.name);
        obj->setProperty("kind", info.kind == Kind::flag ? "marker" : "section");
        obj->setProperty("startBeat", info.startBeat);
        obj->setProperty("lengthBeats", info.lengthBeats);
        obj->setProperty("startSeconds", info.startSeconds);
        obj->setProperty("color", static_cast<juce::int64>(info.colorArgb));
        obj->setProperty("text", info.text);
        markers.add(juce::var(obj.release()));
    }

    auto root = std::make_unique<juce::DynamicObject>();
    root->setProperty("markerTrackPresent", edit.getMarkerTrack() != nullptr);
    root->setProperty("count", markers.size());
    root->setProperty("markers", markers);
    return juce::var(root.release());
}

} // namespace kantus

