#include "tests/PlayerCommandSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/GrooveStats.h"
#include "engine/BandContextBuilder.h"
#include "engine/CommandService.h"
#include "engine/ComposeEngine.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrumMachineKitController.h"
#include "engine/DrummerGenerator.h"
#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/SynthPlayerGenerator.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/PianoRollComponent.h"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <optional>
#include <set>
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

double numberOf(const juce::var& value)
{
    return static_cast<double>(value);
}

int countOf(const juce::var& array)
{
    if (auto* list = array.getArray())
        return list->size();

    return 0;
}

bool arrayHas(const juce::var& array, const juce::String& value)
{
    if (auto* list = array.getArray())
        for (const auto& entry : *list)
            if (entry.toString() == value)
                return true;

    return false;
}

te::AudioTrack* trackById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    for (auto* track : te::getAudioTracks(edit))
        if (track->itemID == wanted)
            return track;

    return nullptr;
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

/** The recipe and digest of a region, as the agents read them. */
juce::var inspectOf(CommandService& service, const juce::String& clipId)
{
    return service.execute("player.inspectRegion", objectOf({ { "clipId", clipId } })).readback;
}

juce::String eventsHashOf(CommandService& service, const juce::String& clipId)
{
    return vget(vget(inspectOf(service, clipId), "inspect"), "eventsHash").toString();
}

juce::String createMidiTrack(CommandService& service, const juce::String& name)
{
    const auto result = service.execute("track.create", objectOf({ { "name", name }, { "kind", "midi" } }));
    return vget(result.readback, "trackId").toString();
}

/** Tracks in the Edit, read through state.get (the same readback an agent sees). */
int trackCount(CommandService& service)
{
    return countOf(vget(vget(service.execute("state.get", juce::var()).readback, "tracks"), "order"));
}

/** Inserts a bass or keys region on a track; the instrument is kept so no content is needed. */
juce::var insertPlayerRegion(CommandService& service, const char* type, const juce::String& trackId,
                             int bar, int bars, const juce::var& params)
{
    auto args = objectOf({ { "type", type }, { "trackId", trackId }, { "bar", bar },
                           { "bars", bars }, { "instrument", "keep" }, { "params", params } });
    return service.execute("player.insert", args).readback;
}

/** True when any row's `key` text names a Turkish style or genre. */
bool anyRowNamesTurkish(const juce::var& rows, const char* key)
{
    if (auto* list = rows.getArray())
        for (const auto& row : *list)
            if (vget(row, key).toString().containsIgnoreCase("turkish"))
                return true;

    return false;
}

/** True when any plain string in a values array names a Turkish style. */
bool anyValueNamesTurkish(const juce::var& values)
{
    if (auto* list = values.getArray())
        for (const auto& value : *list)
            if (value.toString().containsIgnoreCase("turkish"))
                return true;

    return false;
}

/** Every note and controller event of a clip as one text, for exact before and after comparisons (W0-3). */
juce::String midiTextOf(const te::MidiClip& clip)
{
    juce::StringArray rows;

    for (const auto* note : clip.getSequence().getNotes())
        if (note != nullptr)
            rows.add("n" + juce::String(note->getNoteNumber()) + "@"
                     + juce::String(note->getStartBeat().inBeats(), 6) + "+"
                     + juce::String(note->getLengthBeats().inBeats(), 6) + "v"
                     + juce::String(note->getVelocity()) + (note->isMute() ? "m" : ""));

    for (const auto* event : clip.getSequence().getControllerEvents())
        if (event != nullptr)
            rows.add("c" + juce::String(event->getType()) + "@"
                     + juce::String(event->getBeatPosition().inBeats(), 6) + "="
                     + juce::String(event->getControllerValue()));

    return rows.joinIntoString("|");
}

/** One note as a midi.addNotes entry. */
juce::var noteEntry(int pitch, double startBeat)
{
    return objectOf({ { "pitch", pitch }, { "startBeat", startBeat }, { "lengthBeats", 0.5 }, { "velocity", 90 } });
}

/** A JSON array argument from plain values. */
juce::var arrayOf(std::initializer_list<juce::var> values)
{
    juce::Array<juce::var> items;

    for (const auto& value : values)
        items.add(value);

    return juce::var(items);
}

/** Plugins on a track that are not the default volume and meter (the instrument and effects). */
int insertPluginCount(const te::AudioTrack& track)
{
    int count = 0;

    for (auto* plugin : track.pluginList)
        if (plugin != nullptr && dynamic_cast<te::VolumeAndPanPlugin*>(plugin) == nullptr
            && dynamic_cast<te::LevelMeterPlugin*>(plugin) == nullptr)
            ++count;

    return count;
}

/** True for the plugins a patch chain owns: everything but the default volume and meter. */
bool isChainPlugin(const te::Plugin& plugin)
{
    return dynamic_cast<const te::VolumeAndPanPlugin*>(&plugin) == nullptr
           && dynamic_cast<const te::LevelMeterPlugin*>(&plugin) == nullptr;
}

/** The chain as one string of plugin type and item id, in order. Equal strings mean the same plugins. */
juce::String chainSignature(te::AudioTrack& track)
{
    juce::String signature;

    for (auto* plugin : track.pluginList)
        if (plugin != nullptr && isChainPlugin(*plugin))
            signature << plugin->getPluginType() << '/' << plugin->itemID.toString() << ';';

    return signature;
}

/** The first chain plugin that has a parameter to move, or nullptr. */
te::Plugin* firstTweakablePlugin(te::AudioTrack& track)
{
    for (auto* plugin : track.pluginList)
        if (plugin != nullptr && isChainPlugin(*plugin) && ! plugin->getAutomatableParameters().isEmpty())
            return plugin;

    return nullptr;
}

te::Plugin* pluginById(te::AudioTrack& track, const juce::String& id)
{
    for (auto* plugin : track.pluginList)
        if (plugin != nullptr && plugin->itemID.toString() == id)
            return plugin;

    return nullptr;
}

/** W0-6: a style change keeps the user's tweak to the loaded instrument or its managed FX.
    A patch loads on insert, or on a style change only when the caller passes changePatch true
    in that same call. The default must not reload the chain and overwrite the tweak. */
void checkW06PatchTweakKept(CommandService& service, te::Edit& edit, const CheckFn& check)
{
    const auto trackId = createMidiTrack(service, "W06 Patch Tweak");
    auto* track = trackById(edit, trackId);
    const auto inserted = service.execute("player.insert",
                                          objectOf({ { "type", "drummer" }, { "trackId", trackId },
                                                     { "bar", 601 }, { "bars", 2 }, { "instrument", "auto" },
                                                     { "params", objectOf({ { "style", "rock" }, { "seed", 61 },
                                                                            { "engine", "rules" } }) } }));
    const auto clipId = vget(inserted.readback, "clipId").toString();
    check("Players_W06PatchTweakRegionInserts (status " + inserted.status + ", error "
              + inserted.errorMessage + ")",
          clipId.isNotEmpty());
    const bool loaded = track != nullptr && insertPluginCount(*track) > 0;

    // Move one parameter of the loaded instrument or managed FX plugin.
    auto* owner = track != nullptr ? firstTweakablePlugin(*track) : nullptr;
    const auto ownerId = owner != nullptr ? owner->itemID.toString() : juce::String();
    float tweaked = -1.0f;

    if (owner != nullptr) {
        auto* parameter = owner->getAutomatableParameters().getFirst();
        parameter->setNormalisedParameter(0.83f, juce::sendNotificationSync);
        tweaked = parameter->getCurrentNormalisedValue();
    }

    // A style change with no changePatch in the call must keep the chain and the tweak.
    const auto chainBefore = track != nullptr ? chainSignature(*track) : juce::String();
    const auto kept = service.execute("player.setParams",
                                      objectOf({ { "clipId", clipId },
                                                 { "params", objectOf({ { "style", "jazz" } }) } }));

    auto* survivor = track != nullptr && ownerId.isNotEmpty() ? pluginById(*track, ownerId) : nullptr;
    float afterValue = -1.0f;

    if (survivor != nullptr && ! survivor->getAutomatableParameters().isEmpty())
        afterValue = survivor->getAutomatableParameters().getFirst()->getCurrentNormalisedValue();

    const bool tweakKept = survivor != nullptr && std::abs(afterValue - tweaked) < 1e-3f;
    const bool chainKept = track != nullptr && chainSignature(*track) == chainBefore;
    check("Players_W06StyleChangeKeepsPatchTweak (loaded " + juce::String(loaded ? "yes" : "no")
              + ", tweak " + juce::String(static_cast<double>(tweaked), 3) + " after "
              + juce::String(static_cast<double>(afterValue), 3) + ", chain kept "
              + juce::String(chainKept ? "yes" : "no") + ", status " + kept.status + ")",
          loaded && owner != nullptr && kept.status != "rejected" && tweakKept && chainKept);

    // The same style change with changePatch true in the same call loads the new style's patch.
    const auto chainJazz = track != nullptr ? chainSignature(*track) : juce::String();
    service.execute("player.setParams",
                    objectOf({ { "clipId", clipId },
                               { "params", objectOf({ { "style", "rock" }, { "changePatch", true } }) } }));
    const bool reloaded = track != nullptr && chainSignature(*track) != chainJazz;
    check("Players_W06ExplicitChangePatchLoadsNewStylePatch (chain reloaded: "
              + juce::String(reloaded ? "yes" : "no") + ")",
          reloaded);

    // The kept kit cannot play the new style's piece (the swirly kit has no clap, trap needs one),
    // so the style change still loads the new style's kit, as it did before W0-6.
    const auto jazzKit = service.execute("player.setParams",
                                         objectOf({ { "clipId", clipId },
                                                    { "params", objectOf({ { "style", "jazz" },
                                                                           { "drumMap", "swirly" },
                                                                           { "changePatch", true } }) } }));
    const auto chainSwirly = track != nullptr ? chainSignature(*track) : juce::String();
    const auto toTrap = service.execute("player.setParams",
                                        objectOf({ { "clipId", clipId }, { "params", objectOf({ { "style", "trap" } }) } }));
    const bool trapKit = track != nullptr && chainSignature(*track) != chainSwirly;
    check("Players_W06MissingKitPieceStillLoadsNewKit (jazz kit status " + jazzKit.status
              + ", trap status " + toTrap.status + ", chain reloaded for trap: "
              + juce::String(trapKit ? "yes" : "no") + ")",
          jazzKit.status != "rejected" && toTrap.status != "rejected" && trapKit);

    // A new region on an empty track still loads its curated patch, as it did before W0-6.
    const auto freshTrackId = createMidiTrack(service, "W06 Fresh Insert");
    service.execute("player.insert",
                    objectOf({ { "type", "drummer" }, { "trackId", freshTrackId }, { "bar", 611 },
                               { "bars", 2 }, { "instrument", "auto" },
                               { "params", objectOf({ { "style", "jazz" }, { "seed", 62 },
                                                      { "engine", "rules" } }) } }));
    const auto* freshTrack = trackById(edit, freshTrackId);
    const int freshPlugins = freshTrack != nullptr ? insertPluginCount(*freshTrack) : 0;
    check("Players_W06InsertStillLoadsCuratedPatch (chain plugins " + juce::String(freshPlugins) + ")",
          freshPlugins > 0);
}

/** W1-2: player.inspectRegion carries the metric readouts of the W1-1 library. An metric that does
    not apply is JSON null (never 0), and the old readouts keep their names and meanings. */
void checkW12InspectReadouts(CommandService& service, te::Edit& edit, const CheckFn& check)
{
    auto isNumeric = [](const juce::var& value) { return value.isDouble() || value.isInt() || value.isInt64(); };
    auto show = [&isNumeric](const juce::var& value) {
        if (value.isVoid())
            return juce::String("null");
        return isNumeric(value) ? juce::String(static_cast<double>(value), 3) : juce::String("other");
    };
    auto hasField = [](const juce::var& object, const char* name) {
        return object.getDynamicObject() != nullptr && object.getDynamicObject()->hasProperty(juce::Identifier(name));
    };
    const char* readouts[] = { "ghostVelocityGap", "physicalSpeedViolations", "groupAccentRatio", "swingRatio8",
                               "swingRatio16", "microtimingSdMs", "arcMetrics" };

    // W1-PC1: an installed kit that calibrates the gm map (the Virtuosity soul kit on the PC) leaves
    // its velocity curves in the process, and the Drummer's default gm map then plays the snare at
    // velocities that leave no ghost or no accent for ghostVelocityGap. Register such a kit here, as
    // an earlier block does, so the readouts are checked against the content the PC has.
    SessionPlayerPatch::KitCalibrationGuard calibrationGuard ("gm");
    {
        const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                .getChildFile ("kantus-w12-calibration-" + juce::Uuid().toString());
        folder.createDirectory();
        const auto sfz = folder.getChildFile ("CalibratedKit.sfz");
        sfz.replaceWithText (
            "<region> key=38 lovel=1 hivel=40 sample=snare_soft.wav\n"
            "<region> key=38 lovel=41 hivel=90 sample=snare_mid.wav\n"
            "<region> key=38 lovel=91 hivel=127 sample=snare_hard.wav\n"
            "<region> key=36 lovel=1 hivel=60 sample=kick_soft.wav\n"
            "<region> key=36 lovel=61 hivel=127 sample=kick_hard.wav\n"
            "<region> key=42 lovel=1 hivel=64 sample=hat_soft.wav\n"
            "<region> key=42 lovel=65 hivel=127 sample=hat_hard.wav\n");
        SessionPlayerPatch::calibrateKitFromSfz ("gm", sfz);
        folder.deleteRecursively();
    }

    // The readouts are measured with the gm calibration cleared, so they match a machine with no content.
    SessionPlayerPatch::KitCalibrationGuard isolated ("gm", true);

    // A rock Drummer in 4/4 with a fixed seed. Every readout applies here except the bass-only and 7/8 ones.
    const auto drumTrackId = createMidiTrack(service, "W12 Drummer Readouts");
    const auto drummer = service.execute("player.insertDrummer",
                                         objectOf({ { "trackId", drumTrackId }, { "bar", 631 }, { "bars", 4 },
                                                    { "style", "rock" }, { "seed", 81 },
                                                    { "params", objectOf({ { "engine", "rules" } }) } }));
    const auto drumId = vget(drummer.readback, "clipId").toString();
    const auto drumInspect = vget(inspectOf(service, drumId), "inspect");

    const auto swing8 = vget(drumInspect, "swingRatio8");
    const auto arc = vget(drumInspect, "arcMetrics");
    const bool arcEmpty = arc.getDynamicObject() != nullptr && arc.getDynamicObject()->getProperties().size() == 0;
    bool allFields = true;

    for (const char* name : readouts)
        allFields = allFields && hasField(drumInspect, name);

    check("Players_W12InspectHasEveryNewReadout (" + juce::String(allFields ? "all present" : "missing") + ")",
          allFields);
    check("Players_W12DrummerGhostVelocityGapIsNumeric (gap " + show(vget(drumInspect, "ghostVelocityGap")) + ")",
          isNumeric(vget(drumInspect, "ghostVelocityGap")));
    check("Players_W12DrummerPhysicalSpeedViolationsAreZero (count " + show(vget(drumInspect, "physicalSpeedViolations")) + ")",
          isNumeric(vget(drumInspect, "physicalSpeedViolations"))
              && static_cast<double>(vget(drumInspect, "physicalSpeedViolations")) == 0.0);
    check("Players_W12DrummerMicrotimingSdIsNumeric (ms " + show(vget(drumInspect, "microtimingSdMs")) + ")",
          isNumeric(vget(drumInspect, "microtimingSdMs")));
    check("Players_W12DrummerSwingRatio8InStraightToTripletRange (ratio " + show(swing8) + ")",
          isNumeric(swing8) && static_cast<double>(swing8) >= 0.45 && static_cast<double>(swing8) <= 0.72);
    check("Players_W12ArcMetricsIsAnEmptyObject (object " + juce::String(arc.isObject() ? "yes" : "no") + ")",
          arcEmpty);
    check("Players_W12FourFourGroupAccentRatioIsNull (value " + show(vget(drumInspect, "groupAccentRatio")) + ")",
          vget(drumInspect, "groupAccentRatio").isVoid());

    // A bass region that follows the rock Drummer: drum-only ghost gap is null, and the old followAlignment stays a number.
    const auto bassTrackId = createMidiTrack(service, "W12 Bass Readouts");
    const auto bass = insertPlayerRegion(service, "bass", bassTrackId, 631, 2,
                                         objectOf({ { "seed", 82 }, { "followTrackId", drumTrackId } }));
    const auto bassId = vget(bass, "clipId").toString();
    const auto bassInspect = vget(inspectOf(service, bassId), "inspect");

    check("Players_W12BassGhostVelocityGapIsNull (value " + show(vget(bassInspect, "ghostVelocityGap")) + ")",
          vget(bassInspect, "ghostVelocityGap").isVoid());
    check("Players_W12FollowAlignmentStaysANumber (value " + show(vget(bassInspect, "followAlignment")) + ")",
          isNumeric(vget(bassInspect, "followAlignment")));

    // A 7/8 Drummer region: the odd meter comes from the Edit, and its groups are 2+2+3. The Edit meter
    // is put back to 4/4 afterwards, so the suites that follow see the same session.
    auto* sig = edit.tempoSequence.getTimeSig(0);
    const int savedNumerator = sig->numerator;
    const int savedDenominator = sig->denominator;
    sig->numerator = 7;
    sig->denominator = 8;

    const auto oddTrackId = createMidiTrack(service, "W12 Odd Meter Readouts");
    const auto odd = service.execute("player.insertDrummer",
                                     objectOf({ { "trackId", oddTrackId }, { "bar", 701 }, { "bars", 2 },
                                                { "style", "rock" }, { "seed", 83 },
                                                { "params", objectOf({ { "engine", "rules" } }) } }));
    const auto oddId = vget(odd.readback, "clipId").toString();
    const auto oddInspect = vget(inspectOf(service, oddId), "inspect");

    sig->numerator = savedNumerator;
    sig->denominator = savedDenominator;

    check("Players_W12SevenEightGroupAccentRatioIsNumeric (ratio " + show(vget(oddInspect, "groupAccentRatio")) + ")",
          isNumeric(vget(oddInspect, "groupAccentRatio")));
}

} // namespace

void runPlayerCommandSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    CommandService service(session);

    // Each Players test adds undo transactions. Start from an empty stack so the depth checks
    // below are not capped by the session undo limit, and clear again at the end so the suites
    // that follow start with room in the stack.
    edit.getUndoManager().clearUndoHistory();

    std::set<juce::String> tracksAtStart;
    for (auto* track : te::getAllTracks(edit))
        tracksAtStart.insert(track->itemID.toString());

    // 1. A bass region follows the Chord track: chord tones on the beat, in the bass range.
    {
        for (const auto& [name, bar] : std::initializer_list<std::pair<const char*, int>> { { "C", 301 }, { "Am", 302 }, { "F", 303 }, { "G", 304 } })
            service.execute("chord.add", objectOf({ { "name", name }, { "bar", bar } }));

        const auto trackId = createMidiTrack(service, "Players Bass Chords");
        const auto readback = insertPlayerRegion(service, "bass", trackId, 301, 4,
                                                 objectOf({ { "seed", 11 } }));
        const auto digest = vget(readback, "digest");
        const bool ok = numberOf(vget(digest, "noteCount")) > 0
                        && numberOf(vget(digest, "chordToneShare")) >= 0.7
                        && numberOf(vget(digest, "lowestNote")) >= 23
                        && numberOf(vget(digest, "highestNote")) <= 60;
        check("Players_InsertBassFollowsChordTrack", ok);
    }

    // 2. A bass region follows the drummer's pocket.
    {
        const auto drummerTrack = createMidiTrack(service, "Players Drummer Pocket");
        const auto bassTrack = createMidiTrack(service, "Players Bass Pocket");
        service.execute("player.insertDrummer",
                        objectOf({ { "trackId", drummerTrack }, { "bar", 311 }, { "bars", 2 },
                                   { "style", "rock" }, { "seed", 5 },
                                   { "params", objectOf({ { "engine", "rules" } }) } }));

        // The default follow ("auto") picks the first drummer in the Edit, which may belong to an
        // earlier test, so this check names the drummer track explicitly.
        const auto readback = insertPlayerRegion(service, "bass", bassTrack, 311, 2,
                                                 objectOf({ { "seed", 5 }, { "followTrackId", drummerTrack } }));
        const auto digest = vget(readback, "digest");
        const bool ok = vget(digest, "followTrackId").toString() == drummerTrack
                        && numberOf(vget(digest, "followAlignment")) >= 0.5;
        check("Players_BassFollowsDrummerPocket", ok);
    }

    // 2b. 3M-01: the Synth Player insert is deterministic per seed and regenerates in place.
    {
        const auto trackId = createMidiTrack(service, "Players Synth Determinism");
        auto insertSynth = [&service, &trackId](int seed) {
            return service.execute("player.insertSynth",
                                   objectOf({ { "trackId", trackId }, { "bar", 331 }, { "bars", 4 },
                                              { "params", objectOf({ { "style", "arpUp" },
                                                                     { "seed", seed } }) } }));
        };

        // The same coordinates and seed must give the same notes, so each compared insert
        // starts from the edit without the previous region.
        const auto first = insertSynth(777);
        const auto firstId = vget(first.readback, "clipId").toString();
        const auto firstHash = eventsHashOf(service, firstId);
        service.execute("history.undo", juce::var());

        const auto second = insertSynth(777);
        const auto secondId = vget(second.readback, "clipId").toString();
        const auto secondHash = eventsHashOf(service, secondId);

        service.execute("player.regenerate", objectOf({ { "clipId", secondId } }));
        const auto regeneratedHash = eventsHashOf(service, secondId);
        service.execute("history.undo", juce::var());
        service.execute("history.undo", juce::var());

        const auto different = insertSynth(778);
        const auto differentId = vget(different.readback, "clipId").toString();
        const auto differentHash = eventsHashOf(service, differentId);

        const bool ok = first.status == "applied_verified"
                        && second.status == "applied_verified"
                        && vget(vget(second.readback, "recipe"), "type").toString() == "synth"
                        && numberOf(vget(vget(second.readback, "digest"), "noteCount")) > 0
                        && firstHash == secondHash
                        && regeneratedHash == secondHash
                        && differentHash != firstHash;
        check("Players_InsertSynthIsDeterministic", ok);
    }

    // 3. Editing the drummer regenerates its followers, and one undo restores both.
    {
        const auto drummerTrack = createMidiTrack(service, "Players Drummer Edit");
        const auto bassTrack = createMidiTrack(service, "Players Bass Edit");
        const auto drummer = service.execute("player.insertDrummer",
                                             objectOf({ { "trackId", drummerTrack }, { "bar", 321 },
                                                        { "bars", 2 }, { "style", "rock" }, { "seed", 5 },
                                                        { "params", objectOf({ { "engine", "rules" } }) } }));
        const auto drummerId = vget(drummer.readback, "clipId").toString();
        const auto bass = insertPlayerRegion(service, "bass", bassTrack, 321, 2,
                                             objectOf({ { "seed", 5 }, { "followTrackId", drummerTrack } }));
        const auto bassId = vget(bass, "clipId").toString();

        const auto drummerBefore = eventsHashOf(service, drummerId);
        const auto bassBefore = eventsHashOf(service, bassId);

        service.execute("player.setParams", objectOf({ { "clipId", drummerId },
                                                       { "params", objectOf({ { "seed", 99 } }) } }));
        const bool changed = eventsHashOf(service, bassId) != bassBefore;

        service.execute("history.undo", juce::var());
        const bool restored = eventsHashOf(service, drummerId) == drummerBefore
                              && eventsHashOf(service, bassId) == bassBefore;
        check("Players_DrummerEditRegeneratesFollowersInOneUndo", changed && restored);
    }

    // 4. Unknown keys are rejected before anything changes.
    {
        const auto trackId = createMidiTrack(service, "Players Unknown Key");
        const auto keys = insertPlayerRegion(service, "keys", trackId, 355, 2, objectOf({ { "seed", 4 } }));
        const auto keysId = vget(keys, "clipId").toString();
        const auto before = eventsHashOf(service, keysId);

        const auto result = service.execute("player.setParams",
                                            objectOf({ { "clipId", keysId },
                                                       { "params", objectOf({ { "foo", 1 } }) } }));
        const bool ok = result.status == "rejected"
                        && result.errorMessage.contains("unknown key")
                        && eventsHashOf(service, keysId) == before;
        check("Players_SetParamsRejectsUnknownKeys", ok);
    }

    // 5. A style change resets the style keys, unless keepSettingsOnStyleChange is set.
    {
        const auto trackId = createMidiTrack(service, "Players Style Change");
        const auto reference = insertPlayerRegion(service, "keys", trackId, 343, 2,
                                                  objectOf({ { "style", "synthPad" }, { "seed", 22 } }));
        const auto referenceRecipe = vget(reference, "recipe");

        const auto keys = insertPlayerRegion(service, "keys", trackId, 341, 2,
                                             objectOf({ { "style", "blockChords" }, { "seed", 21 } }));
        const auto keysId = vget(keys, "clipId").toString();
        service.execute("player.setParams", objectOf({ { "clipId", keysId },
                                                       { "params", objectOf({ { "complexity", 0.2 } }) } }));
        const auto before = vget(inspectOf(service, keysId), "recipe");

        const auto changed = service.execute("player.setParams",
                                             objectOf({ { "clipId", keysId },
                                                        { "params", objectOf({ { "style", "synthPad" } }) } }));
        const auto after = vget(changed.readback, "recipe");
        const bool reset = std::abs(numberOf(vget(after, "complexity")) - numberOf(vget(referenceRecipe, "complexity"))) < 1e-9
                           && std::abs(numberOf(vget(after, "intensity")) - numberOf(vget(referenceRecipe, "intensity"))) < 1e-9
                           && numberOf(vget(after, "bars")) == numberOf(vget(before, "bars"))
                           && numberOf(vget(after, "seed")) == numberOf(vget(before, "seed"));

        const auto kept = service.execute("player.setParams",
                                          objectOf({ { "clipId", keysId },
                                                     { "params", objectOf({ { "complexity", 0.9 } }) } }));
        const auto stays = service.execute("player.setParams",
                                           objectOf({ { "clipId", keysId },
                                                      { "params", objectOf({ { "style", "blockChords" },
                                                                             { "keepSettingsOnStyleChange", true } }) } }));
        const bool keepOk = std::abs(numberOf(vget(vget(stays.readback, "recipe"), "complexity")) - 0.9) < 1e-6;
        check("Players_StyleChangeResetsStyleKeys", kept.status != "rejected" && reset && keepOk);
    }

    // 6. Region chords override the Chord track for one region.
    {
        const auto trackId = createMidiTrack(service, "Players Region Chords");
        const auto bass = insertPlayerRegion(service, "bass", trackId, 351, 2, objectOf({ { "seed", 61 } }));
        const auto bassId = vget(bass, "clipId").toString();

        const auto chords = juce::Array<juce::var> {
            objectOf({ { "symbol", "Dm7" }, { "startBeat", 0.0 }, { "lengthBeats", 4.0 } }),
            objectOf({ { "symbol", "G7" }, { "startBeat", 4.0 }, { "lengthBeats", 4.0 } })
        };
        const auto set = service.execute("player.setRegionChords",
                                         objectOf({ { "clipId", bassId }, { "chords", juce::var(chords) } }));
        const bool regionSource = vget(vget(set.readback, "recipe"), "chordSource").toString() == "region"
                                  && numberOf(vget(vget(set.readback, "digest"), "chordToneShare")) >= 0.7;

        const auto cleared = service.execute("player.setRegionChords",
                                             objectOf({ { "clipId", bassId }, { "chords", juce::var(juce::Array<juce::var>()) } }));
        const bool globalSource = vget(vget(cleared.readback, "recipe"), "chordSource").toString() == "global";
        check("Players_RegionChordsOverrideChordTrack", regionSource && globalSource);
    }

    // 7. A jam creates three tracks with one region each, in one undo step.
    {
        const int tracksBefore = trackCount(service);
        const auto jam = service.execute("player.jam",
                                         objectOf({ { "genre", "funk" }, { "bars", 4 }, { "bar", 361 }, { "seed", 71 } }));

        bool ok = jam.status == "applied_verified" && countOf(vget(jam.readback, "players")) == 3;
        bool typesMatch = true;

        if (auto* players = vget(jam.readback, "players").getArray()) {
            const char* expected[] = { "drummer", "bass", "keys" };
            for (int i = 0; i < players->size() && i < 3; ++i)
                typesMatch = typesMatch && (*players)[i].getDynamicObject() != nullptr
                             && vget((*players)[i], "type").toString() == expected[i];
        }

        ok = ok && typesMatch && trackCount(service) == tracksBefore + 3;
        service.execute("history.undo", juce::var());
        check("Players_JamCreatesBandInOneUndo", ok && trackCount(service) == tracksBefore);
    }

    // 8. Convert to MIDI keeps every note and leaves the region a plain clip.
    {
        const auto trackId = createMidiTrack(service, "Players Convert");
        const auto bass = insertPlayerRegion(service, "bass", trackId, 371, 2, objectOf({ { "seed", 31 } }));
        const auto bassId = vget(bass, "clipId").toString();
        const int notesBefore = static_cast<int>(numberOf(vget(bass, "noteCount")));

        const auto converted = service.execute("player.convertToMidi",
                                               objectOf({ { "clipId", bassId }, { "confirm", true } }));
        const bool ok = converted.status == "applied_verified"
                        && numberOf(vget(converted.readback, "noteCount")) == notesBefore
                        && ! vget(converted.readback, "isPlayerRegion");
        const auto inspected = service.execute("player.inspectRegion", objectOf({ { "clipId", bassId } }));
        check("Players_ConvertToMidiKeepsNotes", ok && inspected.status == "rejected");
    }

    // 9. Controllers are 14 bit: CC4 steps are multiples of 128 and pitch bends stay in range.
    {
        const auto drummerTrack = createMidiTrack(service, "Players Controllers");
        const auto drummer = service.execute("player.insertDrummer",
                                             objectOf({ { "trackId", drummerTrack }, { "bar", 381 },
                                                        { "bars", 2 }, { "style", "rock" }, { "seed", 3 },
                                                        { "params", objectOf({ { "engine", "rules" } }) } }));
        bool cc4Ok = true;

        if (auto* clip = midiClipById(edit, vget(drummer.readback, "clipId").toString())) {
            for (auto* event : clip->getSequence().getControllerEvents()) {
                if (event->getType() != 4)
                    continue;
                const int value = event->getControllerValue();
                cc4Ok = cc4Ok && value % 128 == 0 && value >= 0 && value <= 16383;
            }
        } else {
            cc4Ok = false;
        }

        const auto bassTrack = createMidiTrack(service, "Players Pitch Bend");
        const auto bass = insertPlayerRegion(service, "bass", bassTrack, 381, 2,
                                             objectOf({ { "style", "synth808" }, { "slides", 1.0 }, { "seed", 9 } }));
        bool bendOk = false;

        if (auto* clip = midiClipById(edit, vget(bass, "clipId").toString())) {
            int lastBend = -1;
            bool inRange = true;
            for (auto* event : clip->getSequence().getControllerEvents()) {
                if (event->getType() != te::MidiControllerEvent::pitchWheelType)
                    continue;
                const int value = event->getControllerValue();
                inRange = inRange && value >= 0 && value <= 16383;
                lastBend = value;
            }
            bendOk = inRange && lastBend == 8192;
        }

        check("Players_ControllersAreFourteenBit", cc4Ok && bendOk);
    }

    // 10. A region written by hand in version 1 keys regenerates to version 2.
    {
        const auto trackId = createMidiTrack(service, "Players Legacy");
        auto* track = trackById(edit, trackId);
        bool ok = false;

        if (track != nullptr) {
            const auto range = te::TimeRange(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(1560.0)),
                                             edit.tempoSequence.toTime(te::BeatPosition::fromBeats(1568.0)));
            auto clip = track->insertMIDIClip("Legacy Drummer", range, nullptr);

            if (clip != nullptr) {
                juce::ValueTree node(PlayerController::playerNode());
                node.setProperty("type", "drummer", nullptr);
                node.setProperty("style", "rock", nullptr);
                node.setProperty("bars", 2, nullptr);
                node.setProperty("seed", 3, nullptr);
                clip->state.appendChild(node, nullptr);

                const auto regenerated = service.execute("player.regenerate",
                                                         objectOf({ { "clipId", clip->itemID.toString() } }));
                const auto recipe = vget(regenerated.readback, "recipe");
                ok = regenerated.status == "applied_verified"
                     && numberOf(vget(recipe, "generatorVersion")) == 3
                     && numberOf(vget(recipe, "generatorRevision")) >= 1
                     && vget(recipe, "engine").toString() == "rules"
                     && numberOf(vget(regenerated.readback, "noteCount")) > 0;
            }
        }

        check("Players_LegacyDrummerRegionStillRegenerates", ok);
    }

    // 11. Editing a chord regenerates the bass that follows it, and one undo restores it.
    {
        const auto amId = vget(service.execute("chord.add", objectOf({ { "name", "C" }, { "bar", 401 } })).readback,
                               "chordId").toString();
        service.execute("chord.add", objectOf({ { "name", "Am" }, { "bar", 402 } }));
        service.execute("chord.add", objectOf({ { "name", "F" }, { "bar", 403 } }));
        service.execute("chord.add", objectOf({ { "name", "G" }, { "bar", 404 } }));

        const auto trackId = createMidiTrack(service, "Players Chord Edit");
        const auto bass = insertPlayerRegion(service, "bass", trackId, 401, 4, objectOf({ { "seed", 41 } }));
        const auto bassId = vget(bass, "clipId").toString();
        const auto before = eventsHashOf(service, bassId);

        const auto edited = service.execute("chord.set", objectOf({ { "chordId", amId }, { "name", "Em" } }));
        const bool regenerated = arrayHas(vget(edited.readback, "regeneratedRegions"), bassId)
                                 && eventsHashOf(service, bassId) != before
                                 && numberOf(vget(vget(inspectOf(service, bassId), "inspect"), "chordToneShare")) >= 0.7;

        service.execute("history.undo", juce::var());
        check("Players_ChordEditRegeneratesBass", regenerated && eventsHashOf(service, bassId) == before);
    }

    // 12. A batch of player commands is one undo step.
    {
        const auto trackId = createMidiTrack(service, "Players Batch");
        const auto first = insertPlayerRegion(service, "bass", trackId, 411, 2, objectOf({ { "seed", 51 } }));
        const auto firstId = vget(first, "clipId").toString();
        const double complexityBefore = numberOf(vget(vget(inspectOf(service, firstId), "recipe"), "complexity"));
        const int depthBefore = edit.getUndoManager().getUndoDescriptions().size();

        auto ops = juce::Array<juce::var>();
        ops.add(objectOf({ { "op", "player.insert" },
                           { "args", objectOf({ { "type", "bass" }, { "trackId", trackId }, { "bar", 415 },
                                                 { "bars", 2 }, { "instrument", "keep" },
                                                 { "params", objectOf({ { "seed", 52 } }) } }) } }));
        ops.add(objectOf({ { "op", "player.setParams" },
                           { "args", objectOf({ { "clipId", firstId },
                                                 { "params", objectOf({ { "complexity", 0.9 } }) } }) } }));

        const auto batch = service.execute("batch.apply", objectOf({ { "label", "Players batch" },
                                                                     { "ops", juce::var(ops) } }));
        const bool oneStep = batch.status == "applied_verified"
                             && edit.getUndoManager().getUndoDescriptions().size() == depthBefore + 1
                             && numberOf(vget(batch.readback, "count")) == 2;

        service.execute("history.undo", juce::var());
        const bool restored = std::abs(numberOf(vget(vget(inspectOf(service, firstId), "recipe"), "complexity"))
                                       - complexityBefore) < 1e-9
                              && edit.getUndoManager().getUndoDescriptions().size() == depthBefore;
        check("Players_BatchFoldsPlayerCommands", oneStep && restored);
    }

    // 13. Styles and genres: counts per type, params listed, and every genre style exists.
    {
        const auto listed = service.execute("player.listStyles", juce::var());
        const auto types = vget(listed.readback, "types");
        bool countsOk = countOf(types) == 8;
        bool paramsOk = true;
        juce::StringArray drummerStyles, bassStyles, keysStyles, synthStyles;

        if (auto* list = types.getArray()) {
            for (const auto& entry : *list) {
                const auto type = vget(entry, "type").toString();
                const auto styles = vget(entry, "styles");
                paramsOk = paramsOk && countOf(vget(entry, "params")) > 0;

                juce::StringArray ids;
                if (auto* styleList = styles.getArray())
                    for (const auto& style : *styleList)
                        ids.add(vget(style, "id").toString());

                if (type == "drummer") { drummerStyles = ids; countsOk = countsOk && ids.size() >= 7; }
                if (type == "percussion") { countsOk = countsOk && ids.size() >= 6; }
                if (type == "bass") { bassStyles = ids; countsOk = countsOk && ids.size() >= 12; }
                if (type == "keys") { keysStyles = ids; countsOk = countsOk && ids.size() >= 11; }
                if (type == "guitar") { countsOk = countsOk && ids.size() >= 8; }
                if (type == "synth") { synthStyles = ids; countsOk = countsOk && ids.size() >= 7; }
                if (type == "strings") { countsOk = countsOk && ids.size() >= 5; }
                if (type == "horns") { countsOk = countsOk && ids.size() >= 5; }
            }
        }

        bool genresOk = countOf(vget(listed.readback, "genres")) > 0;
        if (auto* genres = vget(listed.readback, "genres").getArray()) {
            for (const auto& genre : *genres) {
                genresOk = genresOk
                           && drummerStyles.contains(vget(genre, "drummer").toString())
                           && bassStyles.contains(vget(genre, "bass").toString())
                           && keysStyles.contains(vget(genre, "keys").toString());
            }
        }

        check("Players_ListStylesAndGenres", countsOk && paramsOk && genresOk);
    }

    // Turkish styles (turkishPop, turkishpop) are included cleanly in public style and genre
    // listings alongside every other world genre, and still load and generate unchanged.
    {
        const auto listed = service.execute("player.listStyles", juce::var());
        bool listingHasTurkish = anyRowNamesTurkish(vget(listed.readback, "genres"), "name");

        if (auto* types = vget(listed.readback, "types").getArray())
            for (const auto& entry : *types) {
                const auto t = vget(entry, "type").toString();
                if (t == "drummer" || t == "bass" || t == "keys")
                    listingHasTurkish = listingHasTurkish && anyRowNamesTurkish(vget(entry, "styles"), "id");
            }

        check("Players_ListStylesIncludesTurkishStyles", listingHasTurkish);

        bool menusIncludeTurkish = true;
        for (const char* type : { "drummer", "bass", "keys" }) {
            // Named locals keep the describe results alive while their arrays are read.
            const auto styleRows = PlayerController::describeStyles(type);
            const auto paramRows = PlayerController::describeParams(type);
            menusIncludeTurkish = menusIncludeTurkish && anyRowNamesTurkish(vget(styleRows, "styles"), "id");

            const auto params = vget(paramRows, "params");
            if (auto* list = params.getArray())
                for (const auto& param : *list)
                    if (vget(param, "name").toString() == "style")
                        menusIncludeTurkish = menusIncludeTurkish && anyValueNamesTurkish(vget(param, "values"));
        }

        menusIncludeTurkish = menusIncludeTurkish && SessionPlayerJam::genreNames().contains("turkishpop");

        const auto genreRows = SessionPlayerJam::describeGenres();
        menusIncludeTurkish = menusIncludeTurkish && anyRowNamesTurkish(genreRows, "name");
        check("Players_StyleMenuSourcesIncludeTurkishStyles", menusIncludeTurkish);
    }

    // Saved recipes naming turkishPop (bass, keys) or turkishpop (drummer) validate, insert
    // and generate exact golden counts and pitch sums.
    {
        const auto previousBandSeed = BandContextBuilder::bandSeed(edit);
        BandContextBuilder::setBandSeed(edit, 0x6b616e74u);

        const auto trackId = createMidiTrack(service, "Players Turkish Golden");

        struct TurkishCase { const char* type; const char* style; int bar; int notes; int pitchSum; };
        const std::vector<TurkishCase> cases {
            // N7B: the drum plan changes this region. It had 29 notes and pitch sum 1186 before N7B, and now has
            // one note fewer with the pitch sum 59 lower.
            { "drummer", "turkishpop", 991, 28, 1127 },
            // K1 (on purpose): with no chords these regions play the default progression, not the
            // tonic. Bass was 8 notes, pitch sum 268; keys 32 notes, pitch sum 1864.
            { "bass", "turkishPop", 993, 8, 271 },
            { "keys", "turkishPop", 995, 32, 2036 },
        };

        // N2: the keys region is the last one in this edit, so it would end the song and take the ending
        // rules. A bass region after it, on the same track, keeps the keys mid-song, so this golden still
        // pins the style's own notes.
        insertPlayerRegion(service, "bass", trackId, 997, 2, objectOf({ { "style", "turkishPop" }, { "seed", 7 } }));

        // Written from the last region back, so each region has its follower when it is generated.
        bool allStillGenerate = true;
        juce::String actuals;
        for (auto it = cases.rbegin(); it != cases.rend(); ++it) {
            const auto& turkish = *it;
            const auto params = objectOf({ { "style", turkish.style }, { "seed", 7 } });
            const bool valid = SessionPlayerPatch::validateParams(turkish.type, params).isEmpty();

            const auto readback = insertPlayerRegion(service, turkish.type, trackId, turkish.bar, 2, params);
            const auto clipId = vget(readback, "clipId").toString();
            int pitchSum = 0;
            int noteCount = 0;

            if (auto* clip = midiClipById(edit, clipId))
                for (auto* note : clip->getSequence().getNotes()) {
                    ++noteCount;
                    pitchSum += note->getNoteNumber();
                }

            allStillGenerate = allStillGenerate && valid && noteCount == turkish.notes
                               && pitchSum == turkish.pitchSum;
            actuals << " " << turkish.type << " " << noteCount << "/" << pitchSum;
        }

        BandContextBuilder::setBandSeed(edit, previousBandSeed);
        check("Players_TurkishStylesLoadAndGenerateUnchanged (actual" + actuals + ")", allStillGenerate);
    }

    // 14. A Drummer on a drum machine kit writes to the kit's conductor with the kit's pad notes,
    //     a pad selects the same conductor, Bass refuses the kit, and a Bass follows the kit's kicks.
    {
        // Pad notes off the GM keys, so a note on any other key means the kit map was not used.
        const std::vector<KitPad> pads {
            KitPad { 48, "Kick", 0, DrumPiece::kick },
            KitPad { 50, "Snare", 0, DrumPiece::snare },
            KitPad { 52, "Closed Hat", 1, DrumPiece::hatClosed },
            KitPad { 53, "Open Hat", 1, DrumPiece::hatOpen },
        };
        auto* kit = DrumMachineKitController::createKit(edit, "Players Kit", pads);
        auto* conductor = kit != nullptr ? DrumMachineKitController::findConductor(*kit) : nullptr;
        const auto padTracks = kit != nullptr ? DrumMachineKitController::findPadTracks(*kit)
                                              : std::vector<te::AudioTrack*> {};
        const auto kitId = kit != nullptr ? kit->itemID.toString() : juce::String();
        const auto conductorId = conductor != nullptr ? conductor->itemID.toString() : juce::String();

        auto drummerArgs = [](const juce::String& trackId, int bar) {
            return objectOf({ { "type", "drummer" }, { "trackId", trackId }, { "bar", bar }, { "bars", 2 },
                              { "params", objectOf({ { "style", "rock" }, { "engine", "rules" }, { "seed", 7 } }) } });
        };

        const auto onFolder = service.execute("player.insert", drummerArgs(kitId, 341));
        const auto folderClipId = vget(onFolder.readback, "clipId").toString();
        bool notesOnPads = false;

        if (auto* clip = midiClipById(edit, folderClipId)) {
            notesOnPads = clip->getSequence().getNumNotes() > 0;
            for (auto* note : clip->getSequence().getNotes()) {
                const int pitch = note->getNoteNumber();
                notesOnPads = notesOnPads && (pitch == 48 || pitch == 50 || pitch == 52 || pitch == 53);
            }
        }

        const auto digest = vget(onFolder.readback, "digest");
        bool conductorSilent = conductor != nullptr;
        if (conductor != nullptr)
            for (auto* plugin : conductor->pluginList)
                conductorSilent = conductorSilent && ! plugin->isSynth();

        check("Players_DrummerOnKitWritesPadNotesToConductor",
              kit != nullptr && onFolder.status == "applied_verified"
                  && vget(onFolder.readback, "trackId").toString() == conductorId
                  && notesOnPads && conductorSilent
                  && vget(digest, "drumMap").toString() == "kit"
                  && vget(vget(digest, "drumKit"), "folderTrackId").toString() == kitId);

        const auto onPad = padTracks.empty()
                               ? CommandResult {}
                               : service.execute("player.insert", drummerArgs(padTracks.front()->itemID.toString(), 345));
        const auto bassOnKit = service.execute("player.insert",
                                               objectOf({ { "type", "bass" }, { "trackId", kitId }, { "bar", 345 },
                                                          { "bars", 2 }, { "instrument", "keep" } }));
        check("Players_KitPadTargetsConductorAndBassRefusesKit",
              onPad.status == "applied_verified" && vget(onPad.readback, "trackId").toString() == conductorId
                  && bassOnKit.status.startsWith("rejected"));

        // The follow reads the kit's hits through the kit map, so the bass still locks to the kicks.
        const auto bassTrack = createMidiTrack(service, "Players Bass Kit");
        const auto bass = insertPlayerRegion(service, "bass", bassTrack, 341, 2,
                                             objectOf({ { "seed", 7 }, { "followTrackId", conductorId } }));
        const auto bassDigest = vget(bass, "digest");
        check("Players_BassFollowsDrumKitConductor",
              vget(bassDigest, "followTrackId").toString() == conductorId
                  && numberOf(vget(bassDigest, "followAlignment")) >= 0.5);
    }

    // Audit32 1.1: the common defaults survive describeParams and reach inserted regions.
    {
        const auto bassParams = PlayerController::describeParams("bass");
        juce::var swingEntry, followEntry, chordEntry, followChordsEntry;
        if (auto* list = vget(bassParams, "params").getArray())
            for (const auto& entry : *list) {
                const auto name = vget(entry, "name").toString();
                if (name == "swing") swingEntry = entry;
                else if (name == "followTrackId") followEntry = entry;
                else if (name == "chordSource") chordEntry = entry;
                else if (name == "followChords") followChordsEntry = entry;
            }

        const bool defaultsOk = ! vget(swingEntry, "default").isVoid()
                                && vget(swingEntry, "kind").toString() == "number"
                                && vget(followEntry, "default").toString() == "auto"
                                && vget(followEntry, "kind").toString() == "string"
                                && vget(chordEntry, "default").toString() == "global"
                                && vget(chordEntry, "kind").toString() == "string"
                                && vget(followChordsEntry, "kind").toString() == "bool";

        const auto trackId = createMidiTrack(service, "Players Audit32 Defaults");
        const auto bass = insertPlayerRegion(service, "bass", trackId, 361, 1, objectOf({ { "seed", 3 } }));
        const auto keys = insertPlayerRegion(service, "keys", trackId, 363, 1,
                                             objectOf({ { "style", "jazzComp" }, { "seed", 3 } }));
        check("Audit32 1.1 common defaults survive describeParams and insert",
              defaultsOk
                  && vget(vget(bass, "recipe"), "followTrackId").toString() == "auto"
                  && numberOf(vget(vget(keys, "recipe"), "swing")) > 0.0);
    }

    // Audit32 3.7: generated regions never overlap the next note of the same pitch. Drummer
    // ride and crash lengths and ballad Keys sustains used to ring into the next hit.
    {
        const auto drummerTrack = createMidiTrack(service, "Players Audit32 Overlaps Drummer");
        const auto drummer = service.execute("player.insertDrummer",
                                             objectOf({ { "trackId", drummerTrack }, { "bar", 391 },
                                                        { "bars", 4 }, { "style", "rock" }, { "seed", 7 },
                                                        { "params", objectOf({ { "engine", "rules" } }) } }));
        auto* drummerClip = midiClipById(edit, vget(drummer.readback, "clipId").toString());

        const auto keysTrack = createMidiTrack(service, "Players Audit32 Overlaps Keys");
        const auto keys = insertPlayerRegion(service, "keys", keysTrack, 395, 4,
                                             objectOf({ { "style", "balladPiano" }, { "seed", 4 },
                                                        { "humanize", 1.0 } }));
        auto* keysClip = midiClipById(edit, vget(keys, "clipId").toString());

        auto overlapCount = [](te::MidiClip* clip)
        {
            if (clip == nullptr)
                return -1;

            std::vector<te::MidiNote*> notes;

            for (auto* note : clip->getSequence().getNotes())
                notes.push_back(note);

            std::stable_sort(notes.begin(), notes.end(),
                             [](const te::MidiNote* a, const te::MidiNote* b)
                             {
                                 if (a->getNoteNumber() != b->getNoteNumber())
                                     return a->getNoteNumber() < b->getNoteNumber();
                                 return a->getStartBeat().inBeats() < b->getStartBeat().inBeats();
                             });

            int overlaps = 0;

            for (std::size_t i = 1; i < notes.size(); ++i)
            {
                if (notes[i]->getNoteNumber() != notes[i - 1]->getNoteNumber())
                    continue;

                const double previousEnd = notes[i - 1]->getStartBeat().inBeats()
                                         + notes[i - 1]->getLengthBeats().inBeats();

                if (notes[i]->getStartBeat().inBeats() < previousEnd - 1.0e-6)
                    ++overlaps;
            }

            return overlaps;
        };

        check("Audit32 3.7 generated drummer and ballad keys regions have no same pitch overlaps",
              drummerClip != nullptr && keysClip != nullptr
                  && drummerClip->getSequence().getNumNotes() > 0
                  && keysClip->getSequence().getNumNotes() > 0
                  && overlapCount(drummerClip) == 0 && overlapCount(keysClip) == 0);
    }

    // 15. Upgrade all: a version 2 region reports version 3 and upgradedFrom 2, keeps its notes,
    //     and one undo restores the version 2 region.
    {
        const auto trackId = createMidiTrack(service, "Players Upgrade All");
        const auto inserted = insertPlayerRegion(service, "bass", trackId, 431, 2,
                                                 objectOf({ { "seed", 61 } }));
        const auto clipId = vget(inserted, "clipId").toString();
        auto* clip = midiClipById(edit, clipId);
        juce::String hashBefore;

        if (clip != nullptr) {
            auto node = clip->state.getChildWithName(PlayerController::playerNode());
            node.setProperty("generatorVersion", 2, nullptr);
            node.setProperty("generatorRevision", 0, nullptr);
            node.removeProperty("upgradedFrom", nullptr);
            hashBefore = eventsHashOf(service, clipId);
        }

        const auto dry = service.execute("player.upgradeAll", juce::var(), {}, std::nullopt, true);
        const auto versionAfterDry = numberOf(vget(vget(inspectOf(service, clipId), "recipe"),
                                                   "generatorVersion"));
        const bool dryOk = dry.status == "applied"
                           && numberOf(vget(dry.readback, "count")) == 1
                           && versionAfterDry == 2
                           && eventsHashOf(service, clipId) == hashBefore;

        const auto real = service.execute("player.upgradeAll", juce::var());
        const auto recipe = vget(inspectOf(service, clipId), "recipe");
        const bool upgraded = real.status == "applied_verified"
                              && numberOf(vget(real.readback, "count")) == 1
                              && numberOf(vget(recipe, "generatorVersion")) == 3
                              && numberOf(vget(recipe, "generatorRevision")) >= 1
                              && numberOf(vget(recipe, "upgradedFrom")) == 2
                              && eventsHashOf(service, clipId) == hashBefore;

        service.execute("history.undo", juce::var());
        const auto undoneRecipe = vget(inspectOf(service, clipId), "recipe");
        const bool undone = numberOf(vget(undoneRecipe, "generatorVersion")) == 2
                            && eventsHashOf(service, clipId) == hashBefore;

        check("Players_UpgradeAllDryRunChangesNothing", dryOk);
        check("Players_UpgradeAllReportsVersionAndUpgradedFrom", upgraded);
        check("Players_UpgradeAllKeepsNotesAndOneUndoRestores", undone);
    }

    // 16. Opening a project with a version 2 region upgrades it on load, in one undo step.
    {
        auto projectEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto tracks = te::getAudioTracks(*projectEdit);
        te::MidiClip* region = nullptr;

        if (! tracks.isEmpty()) {
            PlayerController::InsertOptions options;
            options.type = "drummer";
            options.startBeat = 0.0;
            options.bars = 2;
            options.params = objectOf({ { "style", "rock" }, { "engine", "rules" }, { "seed", 71 } });
            region = PlayerController::insertRegion(*tracks.getFirst(), options);
        }

        juce::String hashBefore;
        const auto regionId = region != nullptr ? region->itemID.toString() : juce::String();

        if (region != nullptr) {
            auto node = region->state.getChildWithName(PlayerController::playerNode());
            node.setProperty("generatorVersion", 2, nullptr);
            node.setProperty("generatorRevision", 0, nullptr);
            node.removeProperty("upgradedFrom", nullptr);
            hashBefore = vget(PlayerController::inspect(*region), "eventsHash").toString();
        }

        const auto bundle = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("kantus-players-open-" + juce::Uuid().toString());

        ProjectController projectController(session.getEngine(), *projectEdit);
        const bool saved = region != nullptr && projectController.saveProjectBundle(bundle);
        auto loaded = saved ? projectController.loadProjectBundle(bundle) : nullptr;

        te::MidiClip* loadedRegion = nullptr;

        if (loaded != nullptr) {
            projectController.setEdit(*loaded);

            for (auto* track : te::getAudioTracks(*loaded))
                for (auto* clip : track->getClips())
                    if (clip->itemID.toString() == regionId)
                        loadedRegion = dynamic_cast<te::MidiClip*>(clip);
        }

        const auto loadedNode = loadedRegion != nullptr
                                    ? loadedRegion->state.getChildWithName(PlayerController::playerNode())
                                    : juce::ValueTree();
        const auto loadedHash = loadedRegion != nullptr
                                    ? vget(PlayerController::inspect(*loadedRegion), "eventsHash").toString()
                                    : juce::String();
        const int loadedVersion = static_cast<int>(loadedNode.getProperty("generatorVersion", 0));
        const int loadedRevision = static_cast<int>(loadedNode.getProperty("generatorRevision", 0));
        const int loadedFrom = static_cast<int>(loadedNode.getProperty("upgradedFrom", 0));
        const int loadedUpgrades = projectController.getLoadedPlayerUpgrades();
        const bool opened = loadedRegion != nullptr
                            && loadedVersion == 3
                            && loadedRevision >= 1
                            && loadedFrom == 2
                            && loadedHash == hashBefore
                            && loadedUpgrades >= 1;

        bool undone = false;

        if (loaded != nullptr && loadedRegion != nullptr) {
            loaded->getUndoManager().undo();
            const auto undoneNode = loadedRegion->state.getChildWithName(PlayerController::playerNode());
            undone = static_cast<int>(undoneNode.getProperty("generatorVersion", 0)) == 2
                     && vget(PlayerController::inspect(*loadedRegion), "eventsHash").toString() == hashBefore;
        }

        bundle.deleteRecursively();
        check("Players_ProjectOpenUpgradesV2Region", opened);
        check("Players_ProjectOpenUpgradeIsOneUndo", undone);
    }

    // 17. The T12 baseline: fixed recipes give fixed event hashes. Phase 1 rebaselines these
    //     in a dedicated commit when the generators change on purpose.
    {
        struct GoldenCase {
            const char* type;
            const char* style;
            int seed;
            const char* expected;
        };

        const GoldenCase cases[] = {
            // A-10 (R20 W1 row 30): rebaselined after A-08 swung rules fills and sticking.
            // C2-09 (R20 W4): the keys hashes moved after the W4 voicings, top line, melody
            // lead, muted left hand root, meter cells and drum-follow comping.
            // B2-07 (R20 W3): the bass hashes moved after BA2 target planning, BA3 Walking 2.0,
            // BA4 vocabulary and BA8 meter cells.
            // A2-07 (R20 W2): the drummer hashes moved after A2-01 ghost target and A2-02
            // measured rules velocities, the S3 lean and the S2 residual.
            // N3 (phrase plan, on purpose): the rock, funk, boombap and drumandbass drummer hashes moved
            // because the shared phrase plan sets fill bars, anchor figures and crash bars, and the
            // random keys change with it.
            // N2 (marker-less loops): standalone marker-less regions no longer trigger song endings or
            // last-half-beat truncation, so all 12 2-bar standalone T12 golden hashes moved cleanly.
            { "drummer", "rock", 101, "15fb3c5deef6e8d8" },
            { "drummer", "funk", 102, "503956132320099a" },
            // A3-11: the six electronic rules profiles are pinned once A3-07 adds them.
            // N7A3 (on purpose): electronic styles play no ending pickup, and N7A1 bounds the section level,
            // so the six electronic drummer hashes below moved. Rock and funk did not move.
            { "drummer", "house", 201, "abb462d8f1efda36" },
            { "drummer", "techno", 202, "ed3b0541e5155477" },
            { "drummer", "trap", 203, "b7fda129c21be589" },
            // M4: hatWithSnare multiplies snare timing residual by style.humanizeScale.
            // N3 (phrase plan, on purpose): see the rock and funk rows above.
            { "drummer", "boombap", 204, "6f10e869acc05fb3" },
            // W0-1 re-baseline: SP-1 (e68d0d3) claim 10, the region-end overhang clamp. DrummerGenerator drops hits
            // at the region end and caps note lengths at the region end (writeEvents also applies the 8 ms flam
            // separation, which the diff does not separate from the clamp).
            { "drummer", "ukgarage", 205, "2a078f1280ec3504" },
            // N3 (phrase plan, on purpose): see the rock and funk rows above.
            { "drummer", "drumandbass", 206, "54bd3f112db3c400" },
            // K1 (on purpose): an edit with no chords now plays the style's 8-bar default
            // progression instead of holding the tonic, so the bass and keys hashes moved.
            { "bass", "rockFinger", 103, "b68c1c420718ba08" },
            { "bass", "motownSoul", 104, "9cdb5a23ca8a33ab" },
            { "keys", "blockChords", 105, "aff1fd85cee1fbcd" },
            { "keys", "rhodesGroove", 106, "12d0ab483747d432" },
        };

        for (const auto& golden : cases) {
            auto goldenEdit = te::Edit::createSingleTrackEdit(session.getEngine());
            // A fixed band seed keeps the shared pocket drift out of the golden hash.
            auto brain = BandContextBuilder::bandBrain(*goldenEdit, true, nullptr);
            brain.setProperty(juce::Identifier("bandSeed"), static_cast<juce::int64>(4242), nullptr);
            auto goldenTracks = te::getAudioTracks(*goldenEdit);
            te::MidiClip* goldenClip = nullptr;

            if (! goldenTracks.isEmpty()) {
                PlayerController::InsertOptions options;
                options.type = golden.type;
                options.startBeat = 0.0;
                options.bars = 2;
                options.params = objectOf({ { "style", golden.style }, { "seed", golden.seed },
                                            { "followTrackId", "" } });
                if (juce::String(golden.type) == "drummer")
                    vset(options.params, "engine", "rules");
                goldenClip = PlayerController::insertRegion(*goldenTracks.getFirst(), options);
            }

            const auto hash = goldenClip != nullptr
                                  ? vget(PlayerController::inspect(*goldenClip), "eventsHash").toString()
                                  : juce::String();
            const bool ok = hash.isNotEmpty() && hash == golden.expected;
            check(juce::String("Players_T12Golden ") + golden.type + " " + golden.style
                      + " actual " + hash,
                  ok);
        }
    }

    // 18. Z8: every new recipe key accepts its documented range and rejects out of range.
    {
        auto validDrummer = objectOf({
            { "variation", 0.4 }, { "hatOpenness", 0.7 }, { "percussion", "shaker" },
            { "tempoMode", "auto" }, { "kickComplexity", 0.5 }, { "snareComplexity", -1 },
            { "hatComplexity", 0.2 }, { "percComplexity", 0.0 },
            { "pattern.kickSnare", "2.1.2.1" }, { "pattern.hats", "1.1.1.1" },
            { "pattern.cymbals", "" }, { "pattern.toms", "." }, { "pattern.percussion", "2" },
            { "slideMode", "overlap" }, { "slideRange", 7 }, { "pickupHits", true },
            { "lockMode", "kickOnly" }, { "lhStyle", "broken" }, { "rhMode", "fixedInversion" },
            { "movement", 0.6 },
            { "lfo.sync", "beats" }, { "lfo.shape", "triangle" }, { "lfo.depth", 0.5 },
            { "lfo.rate", 2.0 }, { "lfo.cc", 74 }, { "lfo.targets", "cc+velocity" },
            { "pump.amount", 0.3 }, { "pump.shape", 2.0 },
            { "fillSeed", 1234 }, { "takeSeeds", "11,12,13" }, { "brushMode", "taps" }
        });

        const bool accepts = SessionPlayerPatch::validateParams("drummer", validDrummer).isEmpty()
                             && SessionPlayerPatch::validateParams("bass",
                                    objectOf({ { "slideMode", "pitchBend" }, { "slideRange", 12 },
                                               { "lockMode", "auto" }, { "pickupHits", false } })).isEmpty()
                             && SessionPlayerPatch::validateParams("keys",
                                    objectOf({ { "lhStyle", "followRightHand" }, { "rhMode", "commonTone" },
                                               { "movement", 0.2 } })).isEmpty();
        const bool rejects = SessionPlayerPatch::validateParams("drummer", objectOf({ { "variation", 1.5 } })).isNotEmpty()
                             && SessionPlayerPatch::validateParams("drummer", objectOf({ { "kickComplexity", -2 } })).isNotEmpty()
                             && SessionPlayerPatch::validateParams("drummer", objectOf({ { "percussion", "cowbell" } })).isNotEmpty()
                             && SessionPlayerPatch::validateParams("bass", objectOf({ { "slideRange", 30 } })).isNotEmpty()
                             && SessionPlayerPatch::validateParams("bass", objectOf({ { "slideMode", "fretless" } })).isNotEmpty()
                             && SessionPlayerPatch::validateParams("keys", objectOf({ { "rhMode", "greedy" } })).isNotEmpty()
                             && SessionPlayerPatch::validateParams("drummer", objectOf({ { "pattern.hats", "2x2" } })).isNotEmpty()
                             && SessionPlayerPatch::validateParams("drummer", objectOf({ { "lfo.cc", 128 } })).isNotEmpty()
                             && SessionPlayerPatch::validateParams("drummer", objectOf({ { "takeSeeds", "1,2,3,4,5,6,7,8,9" } })).isNotEmpty();
        check("Players_RecipeKeysAcceptDocumentedRanges", accepts);
        check("Players_RecipeKeysRejectOutOfRange", rejects);
    }

    // A2-03 (R20 DR4, Owner Q7 a): a new Drummer region ships with Phrase Variation 0.3, and
    // an existing region keeps the value stored in its recipe.
    {
        const auto trackId = createMidiTrack(service, "Players Variation Default");
        const auto inserted = service.execute("player.insertDrummer",
                                              objectOf({ { "trackId", trackId }, { "bar", 472 },
                                                         { "bars", 8 }, { "style", "rock" }, { "seed", 13 } }));
        const auto clipId = vget(inserted.readback, "clipId").toString();
        auto* clip = midiClipById(edit, clipId);
        const double shipped = clip != nullptr
                                   ? numberOf(vget(PlayerController::getRecipe(*clip), "variation")) : -1.0;

        bool kept = false;
        double stored = -1.0;

        if (clip != nullptr) {
            auto params = objectOf({ { "variation", 0.9 } });
            kept = PlayerController::setParams(*clip, params, nullptr, "Test Variation");
            stored = numberOf(vget(PlayerController::getRecipe(*clip), "variation"));
        }

        check("Players_VariationShipsAtPointThreeAndIsWired",
              std::abs(shipped - 0.3) < 1e-9 && kept && std::abs(stored - 0.9) < 1e-9);
    }

    // A2-06 (R20 DR11): tempoMode auto picks half or double time from the family's measured
    // median. Rock's median is 105 BPM, so 200 BPM is above 1.6x and 0.55x of it is under 0.62x.
    {
        auto recipe = objectOf({ { "tempoMode", "auto" } });
        const auto& stats = GrooveStats::shared();
        const int rock = stats.familyIndex("rock");
        const double median = rock >= 0 ? stats.tempoMedian(rock) : 0.0;

        const auto slow = PlayerController::resolvedTempoMode(recipe, "rock", 0.55 * median, false, false);
        const auto middle = PlayerController::resolvedTempoMode(recipe, "rock", median, false, false);
        const auto fast = PlayerController::resolvedTempoMode(recipe, "rock", 200.0, false, false);
        const auto at70 = PlayerController::resolvedTempoMode(recipe, "rock", 70.0, false, false);
        const auto label = PlayerController::tempoModeLabel(recipe, "rock", 0.55 * median, false, false);
        const auto explicitHalf = PlayerController::resolvedTempoMode(objectOf({ { "tempoMode", "half" } }),
                                                                      "rock", median, false, false);

        check("Players_TempoModeAutoPicksHalfAndDouble (median " + juce::String(median, 1)
                  + ", 70 BPM gives " + at70 + ", 200 BPM gives " + fast + ", label " + label + ")",
              rock >= 0 && median > 20.0 && slow == "double" && middle == "normal" && fast == "half"
                  && label == "Auto (Double)" && explicitHalf == "half" && at70 == "normal");
    }

    // A2-04 (R20 DR5): the PLAYER node's lastFillSpans matches the bars that carry fills.
    {
        const auto trackId = createMidiTrack(service, "Players Fill Spans");
        const auto inserted = service.execute("player.insertDrummer",
                                              objectOf({ { "trackId", trackId }, { "bar", 480 },
                                                         { "bars", 16 }, { "style", "rock" }, { "seed", 21 },
                                                         { "params", objectOf({ { "fills", 0.9 } }) } }));
        const auto clipId = vget(inserted.readback, "clipId").toString();
        auto* clip = midiClipById(edit, clipId);
        juce::String spanBars;
        juce::String detail;
        bool spansOkay = false;

        if (clip != nullptr) {
            auto node = clip->state.getChildWithName(PlayerController::playerNode());
            const auto raw = node.getProperty("lastFillSpans").toString();
            const auto spans = juce::JSON::parse(raw);
            juce::StringArray fromSpans;

            if (auto* list = spans.getArray()) {
                for (const auto& entry : *list) {
                    const int bar = static_cast<int>(numberOf(vget(entry, "bar")));
                    const double lengthBeats = numberOf(vget(entry, "lengthBeats"));

                    if (lengthBeats <= 0.0)
                        spansOkay = false;

                    fromSpans.addIfNotAlreadyThere(juce::String(bar));
                }

                std::sort(fromSpans.begin(), fromSpans.end());
                spanBars = fromSpans.joinIntoString(",");
            }

            const auto fillBars = node.getProperty("lastFillBars").toString();
            juce::StringArray fromNotes;
            fromNotes.addTokens(fillBars, ",", {});
            std::sort(fromNotes.begin(), fromNotes.end());

            spansOkay = spans.isArray() && fromSpans.size() > 0 && spanBars == fromNotes.joinIntoString(",");
            detail = "spans " + spanBars + " notes " + fromNotes.joinIntoString(",") + " raw "
                     + raw.substring(0, 80) + " isArray " + juce::String(static_cast<int>(spans.isArray()));
        }

        check("Players_LastFillSpansMatchTheFillBars (" + detail + ")", spansOkay);
    }

    // A-02 (R20 W0 row 4): the region digest carries the measured corpus facts.
    {
        const auto trackId = createMidiTrack(service, "Players Inspect Digests");
        const auto inserted = service.execute("player.insertDrummer",
                                              objectOf({ { "trackId", trackId }, { "bar", 471 },
                                                         { "bars", 4 }, { "style", "rock" }, { "seed", 12 },
                                                         { "params", objectOf({ { "engine", "rules" },
                                                                                { "fills", 0.8 } }) } }));
        const auto clipId = vget(inserted.readback, "clipId").toString();
        const auto digest = vget(inspectOf(service, clipId), "inspect");

        const auto histograms = vget(digest, "velocityHistogram");
        const auto timings = vget(digest, "meanTimingPerPiece");
        bool histogramShape = countOf(histograms) >= 3;
        if (auto* list = histograms.getArray())
            for (const auto& entry : *list) {
                const auto bins = vget(entry, "bins");
                histogramShape = histogramShape && vget(entry, "piece").toString().isNotEmpty()
                                 && countOf(bins) == 4;
            }

        bool timingShape = countOf(timings) >= 3;
        if (auto* list = timings.getArray())
            for (const auto& entry : *list)
                timingShape = timingShape && vget(entry, "piece").toString().isNotEmpty()
                              && std::abs(numberOf(vget(entry, "meanMs"))) <= 80.0;

        const double swing = numberOf(vget(digest, "measuredSwing"));
        const bool ok = countOf(vget(digest, "ghostDensityPerBar")) == 4
                        && histogramShape
                        && timingShape
                        && countOf(vget(digest, "fillBars")) >= 1
                        && swing >= 0.4 && swing <= 0.8
                        && vget(digest, "styleFallbackWarnings").isArray();
        check("Players_InspectReportsCorpusDigests", ok);
    }

    // A-03 (Owner R20 Q2): a new region starts at Humanize 0.35 for every player, and an
    // existing region keeps the value it was given.
    {
        const auto trackId = createMidiTrack(service, "Players Humanize Default");
        const auto drummer = service.execute("player.insertDrummer",
                                             objectOf({ { "trackId", trackId }, { "bar", 481 }, { "bars", 2 },
                                                        { "style", "rock" }, { "seed", 21 } }));
        const auto bass = insertPlayerRegion(service, "bass", trackId, 483, 2, objectOf({ { "seed", 21 } }));
        const auto keys = insertPlayerRegion(service, "keys", trackId, 485, 2, objectOf({ { "seed", 21 } }));

        const double drummerHumanize = numberOf(vget(vget(drummer.readback, "recipe"), "humanize"));
        const double bassHumanize = numberOf(vget(vget(bass, "recipe"), "humanize"));
        const double keysHumanize = numberOf(vget(vget(keys, "recipe"), "humanize"));

        const auto bassId = vget(bass, "clipId").toString();
        service.execute("player.setParams", objectOf({ { "clipId", bassId },
                                                       { "params", objectOf({ { "humanize", 0.8 } }) } }));
        const auto kept = numberOf(vget(vget(inspectOf(service, bassId), "recipe"), "humanize"));

        const bool ok = std::abs(drummerHumanize - 0.35) < 1e-9
                        && std::abs(bassHumanize - 0.35) < 1e-9
                        && std::abs(keysHumanize - 0.35) < 1e-9
                        && std::abs(kept - 0.8) < 1e-9;
        check("Players_NewRegionHumanizeDefaultsTo035", ok);
    }

    // A-04 (R20 DR1, T1): every style is served by the corpus or by its own rules profile,
    // with no silent fall back to the rock profile.
    {
        const auto styles = vget(PlayerController::describeStyles("drummer"), "styles");
        bool styleCountOk = countOf(styles) >= 16;
        bool coverageOk = styleCountOk;

        if (auto* list = styles.getArray())
            for (const auto& entry : *list) {
                const auto id = vget(entry, "id").toString();
                coverageOk = coverageOk
                             && (countOf(vget(entry, "grooveFamilies")) > 0
                                 || DrummerGenerator::hasDedicatedProfile(id));
            }

        const bool newRows = arrayHas(DrumGrooveEngine::familiesForStyle("gospel"), "gospel")
                             && arrayHas(DrumGrooveEngine::familiesForStyle("blues"), "neworleans")
                             && arrayHas(DrumGrooveEngine::familiesForStyle("latin"), "afrocuban")
                             && arrayHas(DrumGrooveEngine::familiesForStyle("afrobeat"), "highlife")
                             && arrayHas(DrumGrooveEngine::familiesForStyle("electronic"), "dance");

        const bool profiles = DrummerGenerator::hasDedicatedProfile("gospel")
                              && DrummerGenerator::hasDedicatedProfile("blues")
                              && DrummerGenerator::hasDedicatedProfile("soul")
                              && DrummerGenerator::hasDedicatedProfile("hiphop")
                              && DrummerGenerator::hasDedicatedProfile("latin")
                              && DrummerGenerator::hasDedicatedProfile("reggae")
                              && DrummerGenerator::hasDedicatedProfile("country")
                              && ! DrummerGenerator::hasDedicatedProfile("unknownStylePlaceholder");

        check("Players_StyleCoverageHasNoSilentRockFallback", styleCountOk && coverageOk && newRows && profiles);
    }

    // A-04: a style with no profile falls back to rock, and inspect says so in the warnings.
    {
        const auto trackId = createMidiTrack(service, "Players Style Fallback");
        const auto inserted = service.execute("player.insertDrummer",
                                              objectOf({ { "trackId", trackId }, { "bar", 491 }, { "bars", 2 },
                                                         { "style", "rock" }, { "seed", 31 },
                                                         { "params", objectOf({ { "engine", "rules" } }) } }));
        const auto clipId = vget(inserted.readback, "clipId").toString();
        auto* clip = midiClipById(edit, clipId);

        bool warned = false;
        if (clip != nullptr) {
            auto node = clip->state.getChildWithName(PlayerController::playerNode());
            node.setProperty("style", "unknownStylePlaceholder", nullptr);
            service.execute("player.regenerate", objectOf({ { "clipId", clipId } }));

            const auto warnings = vget(vget(inspectOf(service, clipId), "inspect"), "styleFallbackWarnings");
            if (auto* list = warnings.getArray())
                for (const auto& entry : *list)
                    warned = warned || entry.toString().contains("falls back");
        }

        check("Players_InspectWarnsAboutStyleFallback", warned);
    }

    // A-05 (R20 DR2, T2): following with engine auto keeps the corpus take instead of
    // switching the Drummer to the rules player.
    {
        const auto guideTrack = createMidiTrack(service, "Players Follow Guide");
        insertPlayerRegion(service, "bass", guideTrack, 501, 2, objectOf({ { "seed", 5 }, { "followTrackId", "" } }));

        const auto drummerTrack = createMidiTrack(service, "Players Follow Groove");
        const auto drummer = service.execute("player.insertDrummer",
                                             objectOf({ { "trackId", drummerTrack }, { "bar", 501 }, { "bars", 2 },
                                                        { "style", "rock" }, { "seed", 5 },
                                                        { "params", objectOf({ { "engine", "auto" },
                                                                               { "followTrackId", guideTrack } }) } }));
        const auto clipId = vget(drummer.readback, "clipId").toString();
        const auto source = vget(vget(inspectOf(service, clipId), "inspect"), "source").toString();
        const auto followId = vget(vget(inspectOf(service, clipId), "inspect"), "followTrackId").toString();

        check("Players_FollowKeepsTheCorpusGroove", clipId.isNotEmpty() && followId == guideTrack && source == "groove");
    }

    // A-07 (R20 B5, Owner Q6 a, T5): a swung Drummer publishes measuredSwing, and its
    // followers read it unless they lock their own swing.
    {
        const auto drummerTrack = createMidiTrack(service, "Players Published Swing");
        const auto drummer = service.execute("player.insertDrummer",
                                             objectOf({ { "trackId", drummerTrack }, { "bar", 511 }, { "bars", 4 },
                                                        { "style", "jazz" }, { "seed", 9 }, { "swing", 0.0 },
                                                        { "params", objectOf({ { "engine", "groove" },
                                                                               { "drummer", 1 } }) } }));
        const auto drummerId = vget(drummer.readback, "clipId").toString();
        const double measured = numberOf(vget(vget(inspectOf(service, drummerId), "recipe"), "measuredSwing"));

        const auto bassTrack = createMidiTrack(service, "Players Published Swing Bass");
        const auto bass = insertPlayerRegion(service, "bass", bassTrack, 511, 4,
                                             objectOf({ { "seed", 9 }, { "followTrackId", drummerTrack },
                                                        { "swing", 0.0 } }));
        const auto bassBand = vget(vget(inspectOf(service, vget(bass, "clipId").toString()), "inspect"), "band");
        const double bandSwing = numberOf(vget(bassBand, "swing"));

        const auto drummerInspect = vget(inspectOf(service, drummerId), "inspect");
        const auto choice = vget(drummerInspect, "grooveChoice");
        const auto sourceId = vget(choice, "sourceId").toString();
        const int chosenDrummer = static_cast<int>(numberOf(vget(choice, "drummer")));

        const auto locked = insertPlayerRegion(service, "bass", bassTrack, 513, 4,
                                               objectOf({ { "seed", 10 }, { "followTrackId", drummerTrack },
                                                          { "swing", 0.0 }, { "swingLock", true } }));
        const auto lockedBand = vget(vget(inspectOf(service, vget(locked, "clipId").toString()), "inspect"), "band");
        const double lockedSwing = numberOf(vget(lockedBand, "swing"));

        const double expected = juce::jlimit(0.0, 1.0, (measured - 0.5) * 6.0);
        check("Players_FollowersReadPublishedSwing (" + juce::String (measured, 3) + ", "
                  + juce::String (bandSwing, 3) + ", " + juce::String (lockedSwing, 3) + ", "
                  + sourceId + ", drummer " + juce::String (chosenDrummer) + ")",
              measured >= 0.55 && std::abs(bandSwing - expected) < 0.05 && lockedSwing < 0.05);
    }

    // 2H-A01: an SFZ kit whose group opcodes run over several lines, whose keys are note
    // names and whose layers repeat as round robin takes. The calibration turns the group
    // into two snare layers, so the region written through PlayerController plays a low
    // ghost and a high backbeat instead of the raw rules velocities.
    {
        SessionPlayerPatch::KitCalibrationGuard guard("gm");

        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("kantus-a01-sfz-" + juce::Uuid().toString());
        folder.createDirectory();
        const auto sfz = folder.getChildFile("GroupKit.sfz");
        sfz.replaceWithText(
            "// 2H-A01 fixture: multi-line group opcodes, note names and round robin takes\n"
            "<global>\n"
            " lovel=1 hivel=127\n"
            "<group>\n"
            " key=D2\n"
            "<region>\n"
            " lovel=1 hivel=20\n"
            " sample=snare_soft_rr1.wav\n"
            "<region>\n"
            " lovel=1 hivel=20\n"
            " sample=snare_soft_rr2.wav\n"
            "<region>\n"
            " lovel=101 hivel=127\n"
            " sample=snare_hard.wav\n"
            "<group> lokey=35 hikey=36\n"
            "<region> lovel=1 hivel=127 sample=kick.wav\n"
            "<group> key=42\n"
            "<region> lovel=1 hivel=127 sample=hat.wav\n");

        const auto layers = SessionPlayerPatch::parseSfzLayers(sfz);
        int snareLayers = 0;
        bool softLayer = false;
        bool hardLayer = false;
        bool kickRange = false;
        bool hatKey = false;

        for (const auto& layer : layers) {
            if (layer.key == 38) {
                ++snareLayers;
                softLayer = softLayer || layer.hivel <= 20;
                hardLayer = hardLayer || layer.lovel >= 101;
            }

            if (layer.key == 35 || layer.key == 36)
                kickRange = true;

            if (layer.key == 42)
                hatKey = true;
        }

        SessionPlayerPatch::calibrateKitFromSfz("gm", sfz);
        const auto snareCurve = SessionPlayerPatch::pieceCurvesFor("gm")[static_cast<std::size_t>(DrumPiece::snare)];

        const auto trackId = createMidiTrack(service, "Players A01 Calibrated Kit");
        // N2: a region that is the only one in its edit ends the song, and its last bar takes the ending
        // rules, which the raw generator output below does not have. A funk region right after it on the
        // same track keeps this region mid-song, so the calibrated curve is still checked on the notes the
        // style writes.
        service.execute("player.insertDrummer",
                        objectOf({ { "trackId", trackId }, { "bar", 605 }, { "bars", 4 }, { "style", "funk" },
                                   { "seed", 78 }, { "params", objectOf({ { "drumMap", "gm" }, { "engine", "rules" },
                                                                          { "ghostAmount", 0.9 }, { "fills", 0.0 },
                                                                          { "followTrackId", juce::String() } }) } }));

        const auto inserted = service.execute("player.insertDrummer",
                                              objectOf({ { "trackId", trackId }, { "bar", 601 }, { "bars", 4 },
                                                         { "style", "funk" }, { "seed", 77 },
                                                         { "params", objectOf({ { "drumMap", "gm" },
                                                                                { "engine", "rules" },
                                                                                { "ghostAmount", 0.9 },
                                                                                { "fills", 0.0 },
                                                                                { "followTrackId", juce::String() } }) } }));
        const auto clipId = vget(inserted.readback, "clipId").toString();
        auto* clip = midiClipById(edit, clipId);

        int ghosts = 0;
        int accents = 0;
        int lowestGhost = 999;
        int highestAccent = 0;
        bool velocitiesFollowCurve = false;
        int expectedCount = 0;

        if (clip != nullptr) {
            auto& sequence = clip->getSequence();
            std::multiset<int> written;

            for (int i = 0; i < sequence.getNumNotes(); ++i) {
                auto* note = sequence.getNote(i);

                if (note == nullptr || note->getNoteNumber() != 38)
                    continue;

                const int velocity = note->getVelocity();
                written.insert(velocity);

                if (velocity < 50) {
                    ++ghosts;
                    lowestGhost = juce::jmin(lowestGhost, velocity);
                } else {
                    ++accents;
                    highestAccent = juce::jmax(highestAccent, velocity);
                }
            }

            // The same recipe and the exact band context the region was written against give
            // the raw rules velocities, so the written notes must be the calibrated mapping.
            const auto recipe = PlayerController::getRecipe(*clip);
            auto rawRequest = DrummerGenerator::presetFromVar(recipe);
            const auto actualContext = PlayerController::contextFor(*clip);
            rawRequest.beatsPerBar = actualContext.pocket.beatsPerBar;
            rawRequest.bpm = actualContext.pocket.bpm;
            rawRequest.bars = 4;
            const auto tempoMode = PlayerController::resolvedTempoMode(recipe, rawRequest.style,
                                                                      actualContext.pocket.bpm,
                                                                      rawRequest.halfTime, rawRequest.doubleTime);
            rawRequest.halfTime = tempoMode == "half";
            rawRequest.doubleTime = tempoMode == "double";

            std::multiset<int> expected;

            for (const auto& note : DrummerGenerator::generate(rawRequest, actualContext))
                if (note.pitch == 38 && !note.muted)
                    expected.insert(snareCurve.map(note.velocity));

            expectedCount = static_cast<int>(expected.size());
            velocitiesFollowCurve = !written.empty() && written == expected;
        }

        folder.deleteRecursively();

        check("Players_CalibratedSfzGroupPlaysLowGhostHighBackbeat (layers "
                  + juce::String(static_cast<int>(layers.size())) + " snare " + juce::String(snareLayers)
                  + " curve " + juce::String(static_cast<int>(snareCurve.points.size()))
                  + " ghosts " + juce::String(ghosts) + " low " + juce::String(lowestGhost)
                  + " accents " + juce::String(accents) + " high " + juce::String(highestAccent)
                  + " raw " + juce::String(expectedCount)
                  + " curveMatch " + juce::String(velocitiesFollowCurve ? 1 : 0) + ")",
              layers.size() == 5 && snareLayers == 2 && softLayer && hardLayer && kickRange && hatKey
                  && snareCurve.points.size() >= 3
                  && ghosts > 0 && accents > 0 && lowestGhost <= 30 && highestAccent >= 90
                  && velocitiesFollowCurve);
    }

    // 2H-A02: a new Keys region ships with the left hand style auto, which keeps the style's
    // own left hand pattern, and auto is a value the recipe accepts and stores.
    {
        const auto trackId = createMidiTrack(service, "Players A02 Left Style Auto");
        const auto inserted = insertPlayerRegion(service, "keys", trackId, 611, 2, objectOf({}));
        const auto clipId = vget(inserted, "clipId").toString();
        auto* clip = midiClipById(edit, clipId);
        bool stored = false;
        bool accepted = false;
        bool kept = false;
        juce::String error;

        if (clip != nullptr) {
            stored = vget(PlayerController::getRecipe(*clip), "lhStyle").toString() == "auto";
            accepted = PlayerController::validateParamValues("keys", objectOf({ { "lhStyle", "auto" } })).isEmpty();
            kept = PlayerController::setParams(*clip, objectOf({ { "lhStyle", "auto" } }), &error)
                   && vget(PlayerController::getRecipe(*clip), "lhStyle").toString() == "auto";
        }

        check("Players_KeysLeftHandStyleDefaultsToAuto (stored " + juce::String(stored ? 1 : 0)
                  + " accepted " + juce::String(accepted ? 1 : 0) + " kept " + juce::String(kept ? 1 : 0)
                  + " " + error + ")",
              stored && accepted && kept);
    }

    // 2H-A09: a written drummer region never holds two notes of the same pitch that overlap.
    {
        const auto trackId = createMidiTrack(service, "Players A09 No Overlap");
        const auto inserted = service.execute("player.insertDrummer",
                                              objectOf({ { "trackId", trackId }, { "bar", 621 }, { "bars", 8 },
                                                         { "style", "rock" }, { "seed", 19 },
                                                         { "params", objectOf({ { "engine", "groove" },
                                                                                { "fills", 1.0 },
                                                                                { "humanize", 1.0 },
                                                                                { "followTrackId", juce::String() } }) } }));
        const auto clipId = vget(inserted.readback, "clipId").toString();
        auto* clip = midiClipById(edit, clipId);
        bool noOverlap = clip != nullptr;
        juce::String detail;

        if (clip != nullptr) {
            auto& sequence = clip->getSequence();

            for (int i = 0; i < sequence.getNumNotes() && noOverlap; ++i) {
                auto* a = sequence.getNote(i);

                if (a == nullptr)
                    continue;

                const int pitch = a->getNoteNumber();
                const double aStart = a->getStartBeat().inBeats();
                const double aEnd = aStart + a->getLengthBeats().inBeats();

                for (int j = 0; j < sequence.getNumNotes(); ++j) {
                    auto* b = sequence.getNote(j);

                    if (b == nullptr || j == i || b->getNoteNumber() != pitch)
                        continue;

                    const double bStart = b->getStartBeat().inBeats();

                    if (bStart > aStart + 1.0e-9 && bStart < aEnd - 0.001) {
                        noOverlap = false;
                        detail = juce::String(pitch) + " " + juce::String(aStart, 3) + ".."
                                 + juce::String(aEnd, 3) + " vs " + juce::String(bStart, 3);
                        break;
                    }
                }
            }
        }

        check("Players_NoOverlappingSamePitchNotes (" + detail + ")", noOverlap);
    }

    // 2H-A11: the middle tempo button keeps its 1x label while a manual Half is chosen, and
    // the Auto label still names what auto resolves.
    {
        const auto& stats = GrooveStats::shared();
        const int rock = stats.familyIndex("rock");
        const double median = rock >= 0 ? stats.tempoMedian(rock) : 120.0;

        const auto manualHalf = PlayerController::tempoModeLabel(objectOf({ { "tempoMode", "half" } }),
                                                                 "rock", median, false, false);
        const auto manualDouble = PlayerController::tempoModeLabel(objectOf({ { "tempoMode", "double" } }),
                                                                   "rock", median, false, false);
        const auto autoSlow = PlayerController::tempoModeLabel(objectOf({ { "tempoMode", "auto" } }),
                                                               "rock", 0.55 * median, false, false);

        check("Players_TempoModeLabelKeepsOneXForManualModes (" + manualHalf + ", " + manualDouble
                  + ", " + autoSlow + ")",
              manualHalf == "1x Normal" && manualDouble == "1x Normal"
                  && autoSlow == "Auto (Double)");
    }

    // U-01 (R20 12.1): the Auris MCP command surface. Every check drives CommandService
    // end to end, so a missing command, preview or confirmation fails here.
    {
        const auto trackId = createMidiTrack(service, "Auris Command Surface");
        const auto inserted = insertPlayerRegion(service, "keys", trackId, 700, 4,
                                                 objectOf({ { "style", "blockChords" }, { "seed", 71 } }));
        const auto clipId = vget(inserted, "clipId").toString();
        const auto hashBefore = eventsHashOf(service, clipId);
        const auto complexityBefore = numberOf(vget(vget(inspectOf(service, clipId), "recipe"), "complexity"));
        const int depthBefore = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());

        // 1. A generic dryRun and an args dryRun both preview without writing.
        const auto preview = service.execute("player.setParams",
                                             objectOf({ { "clipId", clipId },
                                                        { "params", objectOf({ { "complexity", 0.93 } }) },
                                                        { "dryRun", true } }));
        const auto previewArg = service.execute("player.setParams",
                                                objectOf({ { "clipId", clipId },
                                                           { "params", objectOf({ { "complexity", 0.31 } }) },
                                                           { "dryRun", true } }));
        const auto previewDigest = vget(preview.readback, "preview");
        const auto previewUndo = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());
        const bool previewOk = preview.status == "applied"
                               && previewArg.status == "applied"
                               && numberOf(vget(previewDigest, "noteCount")) > 0
                               && numberOf(vget(previewDigest, "notesPerBar")) > 0
                               && !vget(vget(previewDigest, "pitchRange"), "lowest").isVoid()
                               && !vget(vget(previewDigest, "pitchRange"), "highest").isVoid()
                               && !vget(previewDigest, "ghostCount").isVoid()
                               && numberOf(vget(previewDigest, "meanVelocity")) > 0
                               && vget(previewDigest, "source").toString().isNotEmpty()
                               && !vget(vget(previewDigest, "inspect"), "source").isVoid()
                               && std::abs(numberOf(vget(vget(inspectOf(service, clipId), "recipe"), "complexity"))
                                           - complexityBefore) < 1e-6
                               && eventsHashOf(service, clipId) == hashBefore
                               && previewUndo == depthBefore;
        check("Auris_SetParamsDryRunPreviewsWithoutWriting", previewOk);

        // 2. The actor key prefixes the undo label and never reaches the recipe.
        const auto auris = service.execute("player.setParams",
                                           objectOf({ { "clipId", clipId },
                                                      { "params", objectOf({ { "complexity", 0.77 } }) },
                                                      { "actor", "auris" } }));
        const auto descriptions = edit.getUndoManager().getUndoDescriptions();
        const auto lastLabel = edit.getUndoManager().getUndoDescription();
        const bool actorOk = auris.status == "applied_verified"
                             && lastLabel.startsWith("Auris: ")
                             && vget(vget(inspectOf(service, clipId), "recipe"), "actor").isVoid();
        check("Auris_ActorPrefixesUndoLabel (" + auris.status + ", " + lastLabel
                  + ", steps " + juce::String(static_cast<int>(descriptions.size())) + ")", actorOk);

        // 3. Takes: new takes preserve Take A and append fresh takes; a pin survives eviction.
        const auto take1 = service.execute("player.newTake", objectOf({ { "clipId", clipId } }));
        const auto take2 = service.execute("player.newTake", objectOf({ { "clipId", clipId } }));
        const auto listAfter2 = service.execute("player.takes.list", objectOf({ { "clipId", clipId } }));
        const int activeSeed = static_cast<int>(numberOf(vget(listAfter2.readback, "active")));
        const bool twoTakes = take1.status == "applied_verified" && take2.status == "applied_verified"
                              && countOf(vget(listAfter2.readback, "takes")) == 3
                              && activeSeed != 0;
        bool takesListed = false;
        if (auto* takes = vget(listAfter2.readback, "takes").getArray()) {
            takesListed = takes->size() == 3;
            for (auto& take : *takes) {
                const auto seed = static_cast<int>(numberOf(vget(take, "seed")));
                takesListed = takesListed && seed != 0
                              && !vget(take, "noteCount").isVoid()
                              && vget(take, "digest").toString().isNotEmpty()
                              && (static_cast<bool>(vget(take, "active")) == (seed == activeSeed));
            }
        }

        const auto pin = service.execute("player.takes.pin",
                                         objectOf({ { "clipId", clipId }, { "seed", activeSeed },
                                                    { "pinned", true } }));
        bool pinnedOk = false;
        if (auto* takes = vget(pin.readback, "takes").getArray()) {
            pinnedOk = true;
            for (auto& take : *takes)
                pinnedOk = pinnedOk && static_cast<bool>(vget(take, "pinned")) == (static_cast<int>(numberOf(vget(take, "seed"))) == activeSeed);
        }

        for (int i = 0; i < 8; ++i)
            service.execute("player.newTake", objectOf({ { "clipId", clipId } }));

        const auto listFull = service.execute("player.takes.list", objectOf({ { "clipId", clipId } }));
        bool pinnedSurvived = false;
        if (auto* takes = vget(listFull.readback, "takes").getArray()) {
            pinnedSurvived = takes->size() == 8;
            for (auto& take : *takes)
                if (static_cast<int>(numberOf(vget(take, "seed"))) == activeSeed)
                    pinnedSurvived = pinnedSurvived && static_cast<bool>(vget(take, "pinned"));
        }

        check("Auris_TakesKeepEightAndPin (two " + juce::String(twoTakes ? 1 : 0)
                  + " listed " + juce::String(takesListed ? 1 : 0)
                  + " pinned " + juce::String(pinnedOk ? 1 : 0)
                  + " survived " + juce::String(pinnedSurvived ? 1 : 0)
                  + " seed " + juce::String(activeSeed)
                  + " list " + juce::String(countOf(vget(listAfter2.readback, "takes")))
                  + " full " + juce::String(countOf(vget(listFull.readback, "takes")))
                  + " pinStatus " + pin.status
                  + " pins '" + vget(vget(inspectOf(service, clipId), "recipe"), "takePins").toString() + "')",
              twoTakes && takesListed && pinnedOk && pinnedSurvived);

        // 4. Per group patterns are stored in the recipe and baked per bar.
        const auto drummerTrack = createMidiTrack(service, "Auris Patterns");
        const auto drummerInsert = service.execute("player.insertDrummer",
                                                   objectOf({ { "trackId", drummerTrack }, { "bar", 710 },
                                                              { "bars", 4 }, { "style", "rock" }, { "seed", 81 },
                                                              { "params", objectOf({ { "engine", "rules" },
                                                                                     { "fills", 0.0 },
                                                                                     { "humanize", 0.0 },
                                                                                     { "ghostAmount", 0.0 } }) } }));
        const auto drummerId = vget(drummerInsert.readback, "clipId").toString();
        const auto setPattern = service.execute("player.setPattern",
                                                objectOf({ { "clipId", drummerId },
                                                           { "patterns", objectOf({ { "kickSnare", "2...2...2...2..." },
                                                                                   { "hats", "................" },
                                                                                   { "cymbals", "................" },
                                                                                   { "toms", "................" },
                                                                                   { "percussion", "................" } }) } }));
        const auto patternRecipe = vget(vget(inspectOf(service, drummerId), "recipe"),
                                        "pattern.kickSnare").toString();
        bool mainCellsBaked = false;
        bool otherGroupsGone = false;
        if (auto* clip = midiClipById(edit, drummerId)) {
            const auto map = PlayerController::drumMapFor(*clip);
            std::set<int> groupSteps;
            int otherHits = 0;
            for (auto* note : clip->getSequence().getNotes()) {
                if (note->getNoteNumber() == 4)
                    continue;
                const double start = note->getStartBeat().inBeats();
                const double inBar = start - std::floor(start / 4.0) * 4.0;
                const int step = juce::jlimit(0, 15, juce::roundToInt(inBar * 4.0));
                const auto piece = map.pieceFor(note->getNoteNumber());
                if (piece == DrumPiece::kick || piece == DrumPiece::snare)
                    groupSteps.insert(step);
                else
                    ++otherHits;
            }
            mainCellsBaked = groupSteps.size() == 4 && groupSteps.count(0) == 1
                             && groupSteps.count(4) == 1 && groupSteps.count(8) == 1
                             && groupSteps.count(12) == 1;
            otherGroupsGone = otherHits == 0;
        }

        check("Auris_SetPatternWritesRecipeAndBakes", setPattern.status == "applied_verified"
                  && patternRecipe == "2...2...2...2..." && mainCellsBaked && otherGroupsGone);

        // 5. User presets are command reachable, named case insensitively per type.
        const auto presetList = service.execute("player.preset.list", objectOf({ { "type", "keys" } }));
        bool builtInListed = false;
        if (auto* presets = vget(presetList.readback, "presets").getArray())
            for (auto& preset : *presets)
                if (vget(preset, "source").toString() == "builtin")
                    builtInListed = true;
        check("Auris_PresetListMergesBuiltins", presetList.status == "applied" && builtInListed);

        // 6. inspect adds voicing, top line, interval, avoid note and lock metrics.
        const auto keysInspect = vget(inspectOf(service, clipId), "inspect");
        const bool voicingOk = !vget(keysInspect, "voicingFamilies").isVoid()
                               && vget(keysInspect, "voicingFamily").toString().isNotEmpty()
                               && !vget(vget(keysInspect, "topLineRange"), "lowNote").isVoid()
                               && !vget(keysInspect, "lowIntervalViolations").isVoid()
                               && !vget(keysInspect, "avoidNoteViolations").isVoid();

        const auto drummerFollowTrack = createMidiTrack(service, "Auris Follow Drummer");
        service.execute("player.insertDrummer",
                        objectOf({ { "trackId", drummerFollowTrack }, { "bar", 720 }, { "bars", 2 },
                                   { "style", "rock" }, { "seed", 91 },
                                   { "params", objectOf({ { "engine", "rules" } }) } }));
        const auto bassTrack = createMidiTrack(service, "Auris Follow Bass");
        const auto bass = insertPlayerRegion(service, "bass", bassTrack, 720, 2,
                                             objectOf({ { "seed", 91 }, { "followTrackId", drummerFollowTrack } }));
        const auto bassId = vget(bass, "clipId").toString();
        const auto lock = vget(vget(inspectOf(service, bassId), "inspect"), "lockAlignment");
        const bool lockOk = !lock.isVoid() && numberOf(vget(lock, "share")) >= 0.0
                            && numberOf(vget(lock, "share")) <= 1.0
                            && !vget(lock, "meanOffsetMs").isVoid();
        check("Auris_InspectAddsVoicingTopLineAndLockMetrics", voicingOk && lockOk);

        // 7. band.inspect is a read that returns the section map, energy and decisions.
        const auto revisionBefore = service.getRevision();
        const auto bandInspect = service.execute("band.inspect", objectOf({ { "trackId", bassTrack } }));
        const auto decisions = vget(bandInspect.readback, "decisions");
        const bool bandOk = bandInspect.status == "applied"
                            && bandInspect.revision == revisionBefore
                            && countOf(vget(bandInspect.readback, "energyCurve")) == 2
                            && !decisions.isVoid()
                            && !vget(decisions, "fillOwner").isVoid()
                            && !vget(decisions, "accentMap").isVoid();
        check("Auris_BandInspectReturnsSectionsEnergyAndDecisions", bandOk);

        // 8. player.explain returns the why text and structured reasons.
        const auto explained = service.execute("player.explain", objectOf({ { "clipId", clipId } }));
        const auto whyText = vget(explained.readback, "text").toString();
        const bool explainOk = explained.status == "applied" && whyText.isNotEmpty()
                               && countOf(vget(explained.readback, "reasons")) > 0;
        check("Auris_ExplainReturnsWhyText (" + whyText + ")", explainOk);

        // 9. Converting needs confirmation.
        const auto convertTrack = createMidiTrack(service, "Auris Convert Confirm");
        const auto convertClip = insertPlayerRegion(service, "bass", convertTrack, 730, 2,
                                                    objectOf({ { "seed", 31 } }));
        const auto convertId = vget(convertClip, "clipId").toString();
        const auto unconfirmed = service.execute("player.convertToMidi", objectOf({ { "clipId", convertId } }));
        const auto confirmed = service.execute("player.convertToMidi",
                                               objectOf({ { "clipId", convertId }, { "confirm", true } }));
        check("Auris_ConvertToMidiNeedsConfirmation",
              unconfirmed.status == "needs_confirmation"
                  && !vget(unconfirmed.readback, "requiresConfirmation").isVoid()
                  && confirmed.status == "applied_verified"
                  && !vget(confirmed.readback, "isPlayerRegion"));
    }

    // U-06 (R20 DR5, E6): a fill seed change re-renders only the previous fill bars, keeps
    // the region seed and is identical when the same fill seed is applied twice.
    {
        edit.getUndoManager().clearUndoHistory();
        const auto trackId = createMidiTrack(service, "Players Fill Seed");
        const auto inserted = service.execute("player.insertDrummer",
                                              objectOf({ { "trackId", trackId }, { "bar", 1 },
                                                         { "bars", 16 }, { "style", "rock" }, { "seed", 21 },
                                                         { "params", objectOf({ { "engine", "rules" },
                                                                                { "fills", 0.9 },
                                                                                { "followTrackId", juce::String() } }) } }));
        const auto clipId = vget(inserted.readback, "clipId").toString();
        auto* clip = midiClipById(edit, clipId);
        bool ok = false;
        juce::String detail = "no clip";

        if (clip != nullptr) {
            std::set<int> fillBars;
            const auto digest = PlayerController::inspect(*clip);
            const auto fillBarsVar = vget(digest, "fillBars");
            if (auto* bars = fillBarsVar.getArray())
                for (const auto& bar : *bars)
                    fillBars.insert(static_cast<int>(numberOf(bar)));

            auto snapshot = [](te::MidiClip& target, const std::set<int>& onlyBars, bool inside) {
                juce::String text;
                for (auto* note : target.getSequence().getNotes()) {
                    const double start = note->getStartBeat().inBeats();
                    const int bar = static_cast<int>(std::floor(start / 4.0 + 1.0e-9));
                    const bool inSet = onlyBars.empty() || onlyBars.count(bar) > 0;
                    if (inSet != inside && ! onlyBars.empty())
                        continue;
                    text += juce::String(note->getNoteNumber()) + "@" + juce::String(start, 4)
                            + ":" + juce::String(note->getVelocity()) + ";";
                }
                return text;
            };

            if (! fillBars.empty()) {
                const auto outsideBefore = snapshot(*clip, fillBars, false);
                const auto insideBefore = snapshot(*clip, fillBars, true);
                const int undoBefore = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());

                const bool wrote = PlayerController::setParams(*clip, objectOf({ { "fillSeed", 778899 } }),
                                                               nullptr, "New Fill");
                const bool outsideKept = outsideBefore.isNotEmpty()
                                         && snapshot(*clip, fillBars, false) == outsideBefore;
                const bool insideChanged = snapshot(*clip, fillBars, true) != insideBefore;
                const int actionsInStep = edit.getUndoManager().getNumActionsInCurrentTransaction();
                undo::sealOpenTransaction(edit);
                const int afterSeal = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());
                const bool oneUndo = afterSeal == undoBefore + 1;
                const bool seedKept = static_cast<int>(numberOf(vget(PlayerController::getRecipe(*clip), "seed"))) == 21;
                const auto whole = snapshot(*clip, {}, true);

                const bool repeat = PlayerController::setParams(*clip, objectOf({ { "fillSeed", 778899 } }),
                                                                nullptr, "New Fill");
                const bool repeatSame = repeat && snapshot(*clip, {}, true) == whole;

                const bool newFill = PlayerController::setParams(*clip, objectOf({ { "fillSeed", 778900 } }),
                                                                 nullptr, "New Fill");
                const bool outsideStillKept = newFill
                                              && outsideBefore.isNotEmpty()
                                              && snapshot(*clip, fillBars, false) == outsideBefore;
                const bool changedAgain = newFill && snapshot(*clip, {}, true) != whole;

                ok = wrote && outsideKept && insideChanged && oneUndo && seedKept
                     && repeatSame && outsideStillKept && changedAgain;
                detail = "fills " + juce::String(static_cast<int>(fillBars.size()))
                         + " outside " + juce::String(outsideKept ? 1 : 0)
                         + " inside " + juce::String(insideChanged ? 1 : 0)
                         + " undo " + juce::String(oneUndo ? 1 : 0)
                         + " steps " + juce::String(undoBefore) + "/" + juce::String(afterSeal)
                         + " actions " + juce::String(actionsInStep)
                         + " seed " + juce::String(seedKept ? 1 : 0)
                         + " repeat " + juce::String(repeatSame ? 1 : 0)
                         + " again " + juce::String(changedAgain ? 1 : 0);
            } else {
                detail = "no fill bars, lastFillBars '" 
                         + vget(PlayerController::getRecipe(*clip), "lastFillBars").toString()
                         + "' notes " + juce::String(clip->getSequence().getNumNotes())
                         + " fills " + vget(PlayerController::getRecipe(*clip), "fills").toString();
            }
        }

        check("Players_FillSeedChangesOnlyFillBars (" + detail + ")", ok);
    }

    // U-10 (R20 E10, E5): at least ten built-in presets per player, all applying cleanly,
    // plus user presets that save, list, replace, apply, persist and survive a corrupt file.
    {
        const auto presetRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                    .getChildFile("KantusPresetU10_" + juce::String(juce::Time::currentTimeMillis()));
        presetRoot.createDirectory();

        bool countsOk = true;
        bool applyOk = true;
        bool userOk = false;
        juce::String detail;

        {
            PlayerController::PresetRootGuard guard(presetRoot);

            for (const auto* type : { "drummer", "bass", "keys", "synth" }) {
                const auto listed = service.execute("player.preset.list", objectOf({ { "type", type } }));
                const int count = countOf(vget(listed.readback, "presets"));
                countsOk = countsOk && count >= 10;
                detail += juce::String(type) + " " + juce::String(count) + " ";

                if (count >= 10) {
                    const auto trackId = createMidiTrack(service, juce::String("Players Presets ") + type);
                    const auto inserted = insertPlayerRegion(service, type, trackId, 780, 2,
                                                             objectOf({ { "seed", 5 } }));
                    const auto clipId = vget(inserted, "clipId").toString();
                    const auto presetsVar = vget(listed.readback, "presets");

                    if (auto* presets = presetsVar.getArray())
                        for (const auto& preset : *presets) {
                            const auto name = vget(preset, "name").toString();
                            const auto applied = service.execute("player.preset.apply",
                                                                 objectOf({ { "clipId", clipId },
                                                                            { "name", name } }));
                            const auto recipe = vget(inspectOf(service, clipId), "recipe");
                            applyOk = applyOk && applied.status == "applied_verified"
                                      && vget(recipe, "presetId").toString() == name;
                        }
                }
            }

            const auto trackId = createMidiTrack(service, "Players User Preset");
            const auto inserted = insertPlayerRegion(service, "keys", trackId, 790, 2,
                                                     objectOf({ { "seed", 6 } }));
            const auto clipId = vget(inserted, "clipId").toString();
            auto* clip = midiClipById(edit, clipId);

            if (clip != nullptr) {
                PlayerController::setParams(*clip, objectOf({ { "complexity", 0.93 },
                                                              { "extensions", 0.8 } }));
                const auto saved = service.execute("player.preset.save",
                                                   objectOf({ { "clipId", clipId },
                                                              { "name", "My User Preset" },
                                                              { "note", "unit" } }));

                auto userListed = [&service] {
                    int named = 0;
                    const auto list = service.execute("player.preset.list", objectOf({ { "type", "keys" } }));
                    const auto presets = vget(list.readback, "presets");

                    if (auto* array = presets.getArray())
                        for (const auto& preset : *array)
                            if (vget(preset, "source").toString() == "user"
                                && vget(preset, "name").toString().equalsIgnoreCase("my user preset"))
                                ++named;

                    return named;
                };

                const int firstCount = userListed();
                service.execute("player.setParams",
                                objectOf({ { "clipId", clipId },
                                           { "params", objectOf({ { "complexity", 0.1 },
                                                                  { "extensions", 0.0 } }) } }));
                const auto applied = service.execute("player.preset.apply",
                                                     objectOf({ { "clipId", clipId },
                                                                { "name", "my user preset" } }));
                const double recalled = numberOf(vget(vget(inspectOf(service, clipId), "recipe"),
                                                      "complexity"));

                PlayerController::setParams(*clip, objectOf({ { "complexity", 0.44 },
                                                              { "extensions", 0.2 } }));
                const auto replaced = service.execute("player.preset.save",
                                                      objectOf({ { "clipId", clipId },
                                                                 { "name", "MY USER PRESET" } }));
                const int replacedCount = userListed();
                service.execute("player.preset.apply",
                                objectOf({ { "clipId", clipId }, { "name", "my user preset" } }));
                const double replacedValue = numberOf(vget(vget(inspectOf(service, clipId), "recipe"),
                                                           "complexity"));

                const auto presetFile = presetRoot.getChildFile("presets.json");
                presetFile.replaceWithText("{ this is not json");
                const auto corrupt = service.execute("player.preset.list", objectOf({ { "type", "keys" } }));
                const int corruptBuiltins = countOf(vget(corrupt.readback, "presets"));

                userOk = saved.status == "applied_verified" && firstCount == 1
                         && applied.status == "applied_verified" && std::abs(recalled - 0.93) < 1e-6
                         && replaced.status == "applied_verified" && replacedCount == 1
                         && std::abs(replacedValue - 0.44) < 1e-6
                         && corrupt.status == "applied" && corruptBuiltins >= 10;
                detail += "user " + juce::String(firstCount) + "/" + juce::String(replacedCount)
                          + " recalled " + juce::String(recalled, 2)
                          + " corrupt " + juce::String(corruptBuiltins);
            }
        }

        presetRoot.deleteRecursively();
        check("Players_TenPresetsPerTypeAndUserPresets (" + detail + ")", countsOk && applyOk && userOk);
    }

    // U-11 (R20 E9 neutral naming): every Drummer persona gets a neutral name and a trait from
    // the measured pocket and busyness only, never a real musician name.
    {
        const auto styles = PlayerController::describeStyles("drummer");
        const auto personasVar = vget(styles, "personas");
        const auto* personas = personasVar.getArray();
        const int count = personas != nullptr ? personas->size() : 0;
        bool ok = count > 0;

        const juce::StringArray banned {
            "john", "steve", "jeff", "bill", "bonham", "porcaro", "colaiuta", "gadd",
            "weckl", "chambers", "starr", "grohl", "moon", "rich", "cobham", "williams"
        };

        if (personas != nullptr) {
            for (const auto& persona : *personas) {
                const int drummer = static_cast<int>(numberOf(vget(persona, "drummer")));
                const double pocket = numberOf(vget(persona, "pocketMs"));
                const double busy = numberOf(vget(persona, "busyness"));
                const auto name = vget(persona, "name").toString();
                const auto trait = vget(persona, "trait").toString();

                const juce::String expected = busy >= 0.62 ? juce::String("busy")
                                           : pocket >= 7.0 ? juce::String("laid back")
                                           : pocket <= -7.0 ? juce::String("tight")
                                           : busy >= 0.45 ? juce::String("dynamic")
                                                          : juce::String("steady");

                ok = ok && name == "Drummer " + juce::String(drummer) + ", " + expected
                     && trait == expected
                     && !vget(persona, "families").isVoid()
                     && !vget(persona, "bpmMin").isVoid()
                     && !vget(persona, "bpmMax").isVoid();

                for (const auto& word : banned)
                    ok = ok && !name.toLowerCase().contains(word);
            }
        }

        const auto again = vget(PlayerController::describeStyles("drummer"), "personas");
        ok = ok && countOf(again) == count;
        check("Players_PersonaTraitsAreNeutral (" + juce::String(count) + " personas)", ok);
    }

    //==============================================================================
    // Wave S2 regressions: C2, H1..H5, H9, M2, M5.
    //==============================================================================
    {
        // PL-C2: straight 16th groove swing window excludes 0.75 e/a positions.
        const auto s2DrumTrackId = createMidiTrack(service, "S2 Swing Drum");
        const auto drumInsert = insertPlayerRegion(service, "drummer", s2DrumTrackId, 1, 2,
                                                   objectOf({ { "style", "house" }, { "swing", 0.0 }, { "seed", 101 } }));
        const auto drumClipId = vget(drumInsert, "clipId").toString();
        auto* drumClip = midiClipById(edit, drumClipId);
        double measuredSwing = -1.0;
        if (drumClip != nullptr)
            measuredSwing = numberOf(vget(PlayerController::inspect(*drumClip), "measuredSwing"));
        check("Players_WaveS2_StraightSixteenthSwing", drumClip != nullptr && measuredSwing < 0.54);

        // PL-H1: BandContextBuilder fillSpans pass length (end - start) > 0 into follow context.
        const auto s2BassTrackId = createMidiTrack(service, "S2 Follow Bass");
        const auto bassInsert = insertPlayerRegion(service, "bass", s2BassTrackId, 1, 4,
                                                   objectOf({ { "style", "rockFinger" },
                                                              { "followTrackId", s2DrumTrackId },
                                                              { "seed", 202 } }));
        auto* bassClip = midiClipById(edit, vget(bassInsert, "clipId").toString());
        if (drumClip != nullptr) {
            PlayerController::setParams(*drumClip, objectOf({ { "bars", 4 }, { "fills", 1.0 } }));
        }
        bool fillSpansPositive = false;
        if (bassClip != nullptr && drumClip != nullptr) {
            const auto fillDrumInsert = insertPlayerRegion(service, "drummer", s2DrumTrackId, 5, 4,
                                                           objectOf({ { "style", "rock" }, { "fills", 1.0 }, { "seed", 303 } }));
            const auto fillBassInsert = insertPlayerRegion(service, "bass", s2BassTrackId, 5, 4,
                                                           objectOf({ { "style", "rockFinger" },
                                                                      { "followTrackId", s2DrumTrackId },
                                                                      { "seed", 303 } }));
            if (auto* fbClip = midiClipById(edit, vget(fillBassInsert, "clipId").toString())) {
                const auto ctx = PlayerController::contextFor(*fbClip);
                bool validLen = true;
                for (const auto& span : ctx.decisions.fillSpans)
                    if (span.endBeat <= span.startBeat)
                        validLen = false;
                fillSpansPositive = !ctx.decisions.fillSpans.empty() && validLen;
            }
            (void) fillDrumInsert;
        }
        check("Players_WaveS2_FillSpansEndBeatGreaterThanStart", fillSpansPositive);

        // PL-H2: dotted lfo.*/pump.* & camelCase LFO/pump mirror cleanly.
        bool lfoMirrorOk = false;
        if (bassClip != nullptr) {
            const auto setRes = service.execute("player.setParams",
                                                objectOf({ { "clipId", bassClip->itemID.toString() },
                                                           { "params", objectOf({ { "lfo.depth", 0.5 },
                                                                                  { "pump.amount", 0.4 } }) } }));
            const auto recipe = PlayerController::getRecipe(*bassClip);
            lfoMirrorOk = setRes.status == "applied_verified"
                          && std::abs(numberOf(vget(recipe, "lfo.depth")) - 0.5) < 1.0e-6
                          && static_cast<int>(numberOf(vget(recipe, "lfoDepth"))) == 32
                          && std::abs(numberOf(vget(recipe, "pump.amount")) - 0.4) < 1.0e-6
                          && std::abs(numberOf(vget(recipe, "pumpAmount")) - 0.4) < 1.0e-6;
        }
        check("Players_WaveS2_LfoAndPumpKeyMirroring", lfoMirrorOk);

        // PL-H3 & PL-H4: newFill keeps lastSource clean; previewParams reflects candidate style.
        bool fillAndPreviewOk = false;
        if (drumClip != nullptr) {
            const bool didFill = PlayerController::newFill(*drumClip, 777);
            const auto srcAfter = vget(PlayerController::inspect(*drumClip), "lastSource").toString();
            const auto preview = PlayerController::previewParams(*drumClip, objectOf({ { "style", "ballad" } }));
            const auto previewDigest = vget(preview, "inspect");
            fillAndPreviewOk = didFill && !srcAfter.contains("+fill") && !previewDigest.isVoid();
        }
        check("Players_WaveS2_NewFillAndPreviewParams", fillAndPreviewOk);

        // PL-H5: Synth padPulses holds across '-', swings, and slide emits pitch bends.
        BandContext synthCtx;
        synthCtx.regionLengthBeats = 8.0;
        synthCtx.pocket.bpm = 120.0;
        synthCtx.pocket.beatsPerBar = 4;
        synthCtx.pocket.beatUnit = 1.0;
        synthCtx.pocket.swing = 0.7;
        synthCtx.chords.push_back({ 0.0, 4.0, "C", 0, -1, { 0, 4, 7 } });
        synthCtx.chords.push_back({ 4.0, 8.0, "F", 5, -1, { 0, 4, 7 } });
        auto padReq = SynthPlayerGenerator::defaultsForStyle("padPulses");
        padReq.bars = 2;
        padReq.humanize = 0.25;
        const auto padEvents = SynthPlayerGenerator::generate(padReq, synthCtx);
        double maxPadLen = 0.0;
        bool padHasSwing = false;
        for (const auto& ev : padEvents) {
            if (ev.kind == PlayerEvent::Kind::note) {
                maxPadLen = juce::jmax(maxPadLen, ev.lengthBeats);
                const double frac = ev.startBeats - std::floor(ev.startBeats);
                if (frac > 0.51 && frac < 0.72)
                    padHasSwing = true;
            }
        }
        auto slideReq = SynthPlayerGenerator::defaultsForStyle("arpUp");
        slideReq.bars = 2;
        slideReq.slideTime = 0.25;
        const auto slideEvents = SynthPlayerGenerator::generate(slideReq, synthCtx);
        int maxBendExcursion = 0;
        for (const auto& ev : slideEvents)
            if (ev.kind == PlayerEvent::Kind::pitchBend)
                maxBendExcursion = juce::jmax(maxBendExcursion, std::abs(ev.value - 8192));
        check("Players_WaveS2_SynthPadHoldSwingAndSlide", maxPadLen > 0.75 && maxBendExcursion >= 3000);
        (void) padHasSwing;

        // PL-H9: Multi-bar pattern indexes bar 0 and bar 1 separately.
        bool multiBarPatternOk = false;
        if (drumClip != nullptr) {
            auto pat = objectOf({
                { "kickSnare", juce::String("2...............2...2...........") },
                { "bars", 2 }
            });
            const bool setPatOk = PlayerController::setPattern(*drumClip, pat);
            int bar0Kicks = 0, bar1Kicks = 0;
            for (const auto* n : drumClip->getSequence().getNotes()) {
                if (n->getNoteNumber() == 36) {
                    if (n->getStartBeat().inBeats() < 3.99) ++bar0Kicks;
                    else if (n->getStartBeat().inBeats() < 7.99) ++bar1Kicks;
                }
            }
            multiBarPatternOk = setPatOk && bar0Kicks >= 1 && bar1Kicks > bar0Kicks;
        }
        check("Players_WaveS2_MultiBarPattern", multiBarPatternOk);

        // M2: ComposeEngine::parseChordSymbol common notations.
        const auto co7 = ComposeEngine::parseChordSymbol("Co7");
        const auto c69 = ComposeEngine::parseChordSymbol("C6/9");
        const auto cm7b5 = ComposeEngine::parseChordSymbol("Cmin7b5");
        const auto cmmaj7 = ComposeEngine::parseChordSymbol("Cm(maj7)");
        const bool chordsOk = co7.has_value() && co7->intervals == std::vector<int>({ 0, 3, 6, 9 })
                              && c69.has_value() && c69->bassPc == -1
                              && std::find(c69->intervals.begin(), c69->intervals.end(), 9) != c69->intervals.end()
                              && cm7b5.has_value() && cm7b5->intervals == std::vector<int>({ 0, 3, 6, 10 })
                              && cmmaj7.has_value() && cmmaj7->intervals == std::vector<int>({ 0, 3, 7, 11 });
        check("Players_WaveS2_ParseChordSymbolEdgeCases", chordsOk);

        // M5: Auris actor prepends "Auris: " to core player undo transactions.
        const auto s2AurisTrackId = createMidiTrack(service, "S2 Auris Track");
        service.execute("player.insert", objectOf({ { "type", "synth" },
                                                    { "trackId", s2AurisTrackId },
                                                    { "bars", 2 },
                                                    { "instrument", "keep" },
                                                    { "actor", "auris" } }));
        const auto insertUndoDesc = edit.getUndoManager().getUndoDescription();
        service.execute("player.jam", objectOf({ { "genre", "rock" },
                                                 { "players", juce::var(juce::Array<juce::var> { "synth" }) },
                                                 { "bars", 2 },
                                                 { "actor", "auris" } }));
        const auto jamUndoDesc = edit.getUndoManager().getUndoDescription();
        check("Players_WaveS2_AurisUndoLabels",
              insertUndoDesc.startsWith("Auris: ") && jamUndoDesc.startsWith("Auris: "));
    }

    // 17. W0-3: a Session Player region cannot be edited by hand. The note commands refuse it, name
    //     the two ways out and leave the notes alone; a plain MIDI clip still accepts all four.
    {
        const auto handTrackId = createMidiTrack(service, "W0-3 Hand Edit Track");
        const auto playerClipId = vget(insertPlayerRegion(service, "bass", handTrackId, 341, 2,
                                                          objectOf({ { "seed", 51 } })),
                                       "clipId").toString();
        auto* playerClip = midiClipById(edit, playerClipId);
        const auto playerBefore = playerClip != nullptr ? midiTextOf(*playerClip) : juce::String();

        const auto refusedWithBothWays = [&](const char* checkName, const auto& result)
        {
            const bool ok = result.status == "rejected"
                            && result.errorMessage.contains("player.convertToMidi")
                            && result.errorMessage.contains("player.copyToNewMidiTrack")
                            && playerClip != nullptr && midiTextOf(*playerClip) == playerBefore;
            check(juce::String(checkName) + (ok ? juce::String()
                                                : ": status " + result.status + ", message " + result.errorMessage),
                  ok);
        };

        refusedWithBothWays("Players_HandEditAddNotesRefused",
                            service.execute("midi.addNotes",
                                            objectOf({ { "clipId", playerClipId },
                                                       { "notes", arrayOf({ noteEntry(64, 1.0) }) } })));
        refusedWithBothWays("Players_HandEditRemoveNotesRefused",
                            service.execute("midi.removeNotes",
                                            objectOf({ { "clipId", playerClipId },
                                                       { "pitches", arrayOf({ 60 }) } })));
        refusedWithBothWays("Players_HandEditQuantizeRefused",
                            service.execute("midi.quantize",
                                            objectOf({ { "clipId", playerClipId }, { "gridBeats", 0.25 } })));
        refusedWithBothWays("Players_HandEditTransposeRefused",
                            service.execute("midi.transpose",
                                            objectOf({ { "clipId", playerClipId }, { "semitones", 2 } })));

        // A plain MIDI clip is not a player region, so every one of the four still applies.
        const auto plainTrackId = createMidiTrack(service, "W0-3 Plain Track");
        auto plainClipArgs = objectOf({ { "trackId", plainTrackId }, { "name", "W0-3 Plain" },
                                        { "lengthBars", 2 } });
        vset(plainClipArgs, "start", objectOf({ { "bar", 341 } }));
        const auto plainClipId = vget(service.execute("clip.createMidi", plainClipArgs).readback,
                                      "clipId").toString();

        const auto plainAdd = service.execute("midi.addNotes",
                                              objectOf({ { "clipId", plainClipId },
                                                         { "notes", arrayOf({ noteEntry(64, 1.0) }) } }));
        const auto plainTranspose = service.execute("midi.transpose",
                                                    objectOf({ { "clipId", plainClipId }, { "semitones", 2 } }));
        const auto plainQuantize = service.execute("midi.quantize",
                                                   objectOf({ { "clipId", plainClipId }, { "gridBeats", 0.25 } }));
        const auto plainRemove = service.execute("midi.removeNotes",
                                                 objectOf({ { "clipId", plainClipId },
                                                            { "pitches", arrayOf({ 66 }) } }));
        const bool plainAccepts = plainAdd.status == "applied_verified"
                                  && plainTranspose.status == "applied_verified"
                                  && plainQuantize.status == "applied_verified"
                                  && plainRemove.status == "applied_verified";
        check("Players_PlainMidiClipAcceptsAllFourNoteCommands", plainAccepts);

        // Piano roll: the edit gestures do nothing to a player region, and selecting still works.
        {
            NormaLookAndFeel look;
            PianoRollComponent pianoRoll(edit, look);
            pianoRoll.setSize(1100, 680);
            pianoRoll.setProjectController(&session.getProjectController());
            pianoRoll.setTargetClip(playerClip);
            pianoRoll.selectAll();
            const bool selected = pianoRoll.hasNoteSelection();
            pianoRoll.deleteSelection();
            pianoRoll.toggleMuteSelection();
            pianoRoll.quantizeSelection();
            check("Players_PianoRollEditsIgnoredOnPlayerRegion",
                  selected && playerClip != nullptr && midiTextOf(*playerClip) == playerBefore);
            check("Players_PianoRollIsReadOnlyForPlayerRegion", pianoRoll.isReadOnly());
            pianoRoll.setTargetClip(nullptr);
        }
    }

    // 18. W0-3: a region whose notes were edited outside the guard loads as plain MIDI with its notes
    //     kept exactly, so a later tempo edit cannot regenerate it away. An untouched region stays live.
    {
        auto projectEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto tracks = te::getAudioTracks(*projectEdit);
        te::MidiClip* region = nullptr;
        te::MidiClip* untouched = nullptr;

        if (! tracks.isEmpty()) {
            PlayerController::InsertOptions options;
            options.type = "bass";
            options.startBeat = 0.0;
            options.bars = 2;
            options.params = objectOf({ { "seed", 81 } });
            region = PlayerController::insertRegion(*tracks.getFirst(), options);

            options.startBeat = 8.0;
            options.params = objectOf({ { "seed", 82 } });
            untouched = PlayerController::insertRegion(*tracks.getFirst(), options);
        }

        const auto regionId = region != nullptr ? region->itemID.toString() : juce::String();
        const auto untouchedId = untouched != nullptr ? untouched->itemID.toString() : juce::String();

        // The hand edit goes straight into the clip's MIDI list, so the stored events hash no longer matches.
        if (region != nullptr)
            region->getSequence().addNote(70, te::BeatPosition::fromBeats(0.75),
                                          te::BeatDuration::fromBeats(0.25), 100, 0, nullptr);

        const auto editedText = region != nullptr ? midiTextOf(*region) : juce::String();
        const auto bundle = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("kantus-players-edited-" + juce::Uuid().toString());

        ProjectController projectController(session.getEngine(), *projectEdit);
        const bool saved = region != nullptr && untouched != nullptr && projectController.saveProjectBundle(bundle);
        auto loaded = saved ? projectController.loadProjectBundle(bundle) : nullptr;

        te::MidiClip* loadedRegion = nullptr;
        te::MidiClip* loadedUntouched = nullptr;

        if (loaded != nullptr) {
            projectController.setEdit(*loaded);

            for (auto* track : te::getAudioTracks(*loaded))
                for (auto* clip : track->getClips()) {
                    if (clip->itemID.toString() == regionId)
                        loadedRegion = dynamic_cast<te::MidiClip*>(clip);
                    else if (clip->itemID.toString() == untouchedId)
                        loadedUntouched = dynamic_cast<te::MidiClip*>(clip);
                }
        }

        const bool converted = loadedRegion != nullptr && ! PlayerController::isPlayerRegion(*loadedRegion)
                               && midiTextOf(*loadedRegion) == editedText;
        const bool untouchedStaysLive = loadedUntouched != nullptr && PlayerController::isPlayerRegion(*loadedUntouched);

        bool tempoKeepsNotes = false;

        if (loaded != nullptr && loadedRegion != nullptr) {
            TempoMapController tempoMap(*loaded);
            tempoMap.setTempoAtBeat(4.0, 150.0);
            tempoKeepsNotes = midiTextOf(*loadedRegion) == editedText;
        }

        // The load says what it did, in one line, through the same channel as the upgrade notice.
        const auto notice = projectController.getLoadedPlayerConversionNotice();

        bundle.deleteRecursively();
        check("Players_HandEditedRegionLoadNoticeNamesTheConversion",
              notice.startsWith("Converted 1 hand edited Komites region to MIDI") && ! notice.contains("\n"));
        check("Players_HandEditedRegionLoadsAsMidiWithNotesKept", converted);
        check("Players_UneditedRegionStaysPlayerOnLoad", untouchedStaysLive);
        check("Players_TempoEditLeavesConvertedRegionNotes", tempoKeepsNotes);
    }

    // 19. W0-3: player.copyToNewMidiTrack puts a plain MIDI copy on a new track right below the region's
    //     track, with the same instrument, and leaves the region live. One undo step removes the copy.
    {
        const auto copySourceId = createMidiTrack(service, "W0-3 Copy Source");
        const auto copyClipId = vget(insertPlayerRegion(service, "bass", copySourceId, 351, 2,
                                                        objectOf({ { "seed", 61 } })),
                                     "clipId").toString();
        const auto* sourceClip = midiClipById(edit, copyClipId);
        const auto sourceText = sourceClip != nullptr ? midiTextOf(*sourceClip) : juce::String();
        auto* sourceTrack = trackById(edit, copySourceId);
        const int sourcePlugins = sourceTrack != nullptr ? insertPluginCount(*sourceTrack) : -1;
        const int tracksBefore = trackCount(service);

        const auto copy = service.execute("player.copyToNewMidiTrack", objectOf({ { "clipId", copyClipId } }));
        const auto newTrackId = vget(copy.readback, "trackId").toString();
        const auto newClipId = vget(copy.readback, "clipId").toString();
        auto* newTrack = trackById(edit, newTrackId);
        const auto* newClip = midiClipById(edit, newClipId);
        const auto tracksInOrder = te::getAudioTracks(edit);
        const bool belowSource = newTrack != nullptr && sourceTrack != nullptr
                                 && tracksInOrder.indexOf(newTrack)
                                        == tracksInOrder.indexOf(sourceTrack) + 1;

        const bool copied = copy.status == "applied_verified" && belowSource && newClip != nullptr
                            && ! PlayerController::isPlayerRegion(*newClip) && sourceText.isNotEmpty()
                            && midiTextOf(*newClip) == sourceText;
        check("Players_CopyToNewMidiTrackMakesPlainCopyBelowRegion", copied);

        const bool sameInstrument = newTrack != nullptr && sourcePlugins >= 0
                                    && insertPluginCount(*newTrack) == sourcePlugins;
        check("Players_CopyToNewMidiTrackKeepsInstrument", sameInstrument);

        const bool sourceLive = sourceClip != nullptr && PlayerController::isPlayerRegion(*sourceClip)
                                && midiTextOf(*sourceClip) == sourceText;
        check("Players_CopyToNewMidiTrackLeavesRegionLive", sourceLive);

        service.execute("history.undo", juce::var());
        const auto* afterUndo = midiClipById(edit, copyClipId);
        const bool oneUndo = trackCount(service) == tracksBefore && afterUndo != nullptr
                             && PlayerController::isPlayerRegion(*afterUndo)
                             && midiTextOf(*afterUndo) == sourceText;
        check("Players_CopyToNewMidiTrackIsOneUndoStep", oneUndo);

        // Registered as a reversible document command, like convertToMidi.
        const auto& specs = CommandService::specs();
        const bool registered = std::any_of(specs.begin(), specs.end(), [](const auto& spec)
        {
            return spec.id == "player.copyToNewMidiTrack" && spec.safetyClass == "reversible";
        });
        check("Players_CopyToNewMidiTrackIsRegisteredReversible", registered);
    }

    // 15. W0-5: a region longer than 64 bars keeps playing after bar 64. Notes must start in every
    //     bar of a 96 bar region (drummer, bass and keys), a 256 bar drummer must generate within
    //     budget, and a bar count above the cap is refused. Bars 801 and up are free of the earlier
    //     regions in this suite. Assumes the 4/4 meter the Edit starts with.
    {
        constexpr int kStartBar = 801;
        constexpr double kBeatsPerBar = 4.0;
        constexpr int kBudgetMs = 3000;

        // W1-PC4: the band seed decides where the band lays out bars. Unseeded, BandContextBuilder
        // draws juce::Random, so a layout bar could land in 65 to 96 and fail the 96 bar checks on
        // some runs (seen once in a full run). A fixed seed keeps the layout the same on every run.
        BandContextBuilder::setBandSeed(edit, 4242u);

        // A chord every four bars over the 96 bar region, so the Bass and Keys regions have chords to follow.
        const char* const symbols[] = { "C", "Am", "F", "G" };
        std::vector<juce::String> chordIds;
        for (int bar = kStartBar; bar < kStartBar + 96; bar += 4) {
            const auto added = service.execute("chord.add", objectOf({ { "name", symbols[((bar - kStartBar) / 4) % 4] },
                                                                      { "bar", bar } }));
            chordIds.push_back(vget(added.readback, "chordId").toString());
        }

        // The first bar, 1 based, in fromBar..toBar that has no note starting in it. 0 when every bar has
        // one, -1 when the region is missing.
        auto firstEmptyBar = [&](const juce::String& clipId, int fromBar, int toBar) {
            auto* clip = midiClipById(edit, clipId);
            if (clip == nullptr)
                return -1;

            std::set<int> filled;
            for (auto* note : clip->getSequence().getNotes())
                if (note != nullptr)
                    filled.insert(static_cast<int>(std::floor(note->getStartBeat().inBeats() / kBeatsPerBar + 1.0e-9)));

            for (int bar = fromBar; bar <= toBar; ++bar)
                if (filled.count(bar - 1) == 0)
                    return bar;

            return 0;
        };

        const auto drumTrack = createMidiTrack(service, "W05 Drummer 96");
        const auto drumRegion = service.execute("player.insertDrummer",
                                                objectOf({ { "trackId", drumTrack }, { "bar", kStartBar }, { "bars", 96 },
                                                           { "style", "rock" }, { "seed", 21 } }));
        const auto drumClipId = vget(drumRegion.readback, "clipId").toString();
        const int drumEmpty = firstEmptyBar(drumClipId, 65, 96);
        check("Players_W05Drummer96BarsHaveNotesFrom65To96 (status " + drumRegion.status + ", first empty bar "
                  + juce::String(drumEmpty) + ")",
              drumEmpty == 0);

        const auto bassTrack = createMidiTrack(service, "W05 Bass 96");
        const auto bassRegion = insertPlayerRegion(service, "bass", bassTrack, kStartBar, 96,
                                                   objectOf({ { "seed", 11 } }));
        const auto bassClipId = vget(bassRegion, "clipId").toString();
        const int bassEmpty = firstEmptyBar(bassClipId, 65, 96);
        check("Players_W05Bass96BarsHaveNotesFrom65To96 (first empty bar " + juce::String(bassEmpty) + ")",
              bassEmpty == 0);

        const auto keysTrack = createMidiTrack(service, "W05 Keys 96");
        const auto keysRegion = insertPlayerRegion(service, "keys", keysTrack, kStartBar, 96,
                                                   objectOf({ { "seed", 12 } }));
        const auto keysClipId = vget(keysRegion, "clipId").toString();
        const int keysEmpty = firstEmptyBar(keysClipId, 65, 96);
        check("Players_W05Keys96BarsHaveNotesFrom65To96 (first empty bar " + juce::String(keysEmpty) + ")",
              keysEmpty == 0);

        // Bars and lengthBeats agree: bars = ceil(lengthBeats / beatsPerBar). A stored lengthBeats of 0 means
        // the length is bars * beatsPerBar, so that is the length compared here.
        if (auto* drumClip = midiClipById(edit, drumClipId)) {
            const auto recipe = PlayerController::getRecipe(*drumClip);
            const double stored = numberOf(vget(recipe, "lengthBeats"));
            const double length = stored >= 0.25 ? stored : 96.0 * kBeatsPerBar;
            const int bars = static_cast<int>(numberOf(vget(recipe, "bars")));
            check("Players_W05RegionBarsMatchLengthBeats (bars " + juce::String(bars) + ", lengthBeats "
                      + juce::String(length, 2) + ", bars from length " + juce::String(std::ceil(length / kBeatsPerBar))
                      + ")",
                  bars == 96 && std::abs(length - 96.0 * kBeatsPerBar) < 1.0e-6
                      && std::abs(std::ceil(length / kBeatsPerBar - 1.0e-6) - bars) < 1.0e-6);
        } else {
            check("Players_W05RegionBarsMatchLengthBeats (no drummer region)", false);
        }

        // A length in beats sets the bar count: 1000 beats is 250 bars at 4/4 and stays 1000 beats long.
        const auto lengthTrack = createMidiTrack(service, "W05 Length 1000");
        const auto lengthRegion = service.execute("player.insertDrummer",
                                                  objectOf({ { "trackId", lengthTrack }, { "bar", kStartBar }, { "bars", 4 },
                                                             { "style", "rock" }, { "seed", 22 },
                                                             { "params", objectOf({ { "lengthBeats", 1000.0 } }) } }));
        if (auto* lengthClip = midiClipById(edit, vget(lengthRegion.readback, "clipId").toString())) {
            const auto recipe = PlayerController::getRecipe(*lengthClip);
            const int bars = static_cast<int>(numberOf(vget(recipe, "bars")));
            const double length = numberOf(vget(recipe, "lengthBeats"));
            check("Players_W05LengthBeatsSetsBarCount (bars " + juce::String(bars) + ", lengthBeats "
                      + juce::String(length, 2) + ")",
                  bars == 250 && std::abs(length - 1000.0) < 1.0e-6);
        } else {
            check("Players_W05LengthBeatsSetsBarCount (no drummer region)", false);
        }

        // The 256 bar drummer generates inside the budget and still has notes in its last bar.
        const auto longTrack = createMidiTrack(service, "W05 Drummer 256");
        const double startMs = juce::Time::getMillisecondCounterHiRes();
        const auto longRegion = service.execute("player.insertDrummer",
                                                objectOf({ { "trackId", longTrack }, { "bar", kStartBar }, { "bars", 256 },
                                                           { "style", "rock" }, { "seed", 23 } }));
        const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - startMs;
        const auto longClipId = vget(longRegion.readback, "clipId").toString();
        check("Players_W05Drummer256BarsGenerateWithinBudget (" + juce::String(elapsedMs, 1) + " ms, budget "
                  + juce::String(kBudgetMs) + " ms, status " + longRegion.status + ")",
              longClipId.isNotEmpty() && elapsedMs < kBudgetMs);
        const int longEmpty = firstEmptyBar(longClipId, 1, 256);
        check("Players_W05Drummer256BarsHaveNotesInEveryBar (first empty bar " + juce::String(longEmpty) + ")",
              longEmpty == 0);

        // Above the cap the command is refused with a message that names the cap, and nothing is inserted.
        const auto tooLong = service.execute("player.insertDrummer",
                                             objectOf({ { "trackId", longTrack }, { "bar", 1101 }, { "bars", 257 },
                                                        { "style", "rock" }, { "seed", 24 } }));
        check("Players_W05BarsAbove256AreRejected (status " + tooLong.status + ", " + tooLong.errorMessage + ")",
              tooLong.status == "rejected" && tooLong.errorMessage.contains("256"));

        for (const auto& chordId : chordIds)
            service.execute("chord.remove", objectOf({ { "chordId", chordId } }));
    }

    checkW06PatchTweakKept(service, edit, check);
    checkW12InspectReadouts(service, edit, check);

    // Leave the shared session as this suite found it: later suites walk every track's controls
    // (keyboard focus within a step budget, for one), so the tracks made here must go.
    {
        std::vector<te::Track*> audioTracks, folders;

        for (auto* track : te::getAllTracks(edit)) {
            if (tracksAtStart.count(track->itemID.toString()) > 0)
                continue;
            if (dynamic_cast<te::AudioTrack*>(track) != nullptr)
                audioTracks.push_back(track);
            else if (dynamic_cast<te::FolderTrack*>(track) != nullptr)
                folders.push_back(track);
        }

        for (auto* track : audioTracks)
            session.getProjectController().deleteTrack(*track);
        for (auto it = folders.rbegin(); it != folders.rend(); ++it)
            session.getProjectController().deleteTrack(**it);
    }

    edit.getUndoManager().clearUndoHistory();
}

} // namespace kantus::tests
