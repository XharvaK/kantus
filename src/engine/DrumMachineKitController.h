#pragma once

#include "engine/DrumMap.h"

#include <tracktion_engine/tracktion_engine.h>

#include <juce_core/juce_core.h>

#include <vector>

/*
    DMD-SPIKE findings (Step 0, read from the pinned engine, not executed).
    Engine root: /home/claude/deps/tracktion_engine/modules/tracktion_engine

    1. MIDI from a conductor track to a child track. A track exposes its MIDI input as
       AudioTrack::getMidiInputDevice() (model/tracks/tracktion_AudioTrack.h:81). A destination track
       is fed by assignTrackAsInput() (model/edit/tracktion_EditUtilities.cpp:1411), which calls
       InputDeviceInstance::setTarget on the live playback context. The graph side is
       TrackMidiInputDeviceNode, created in createLiveInputNodeForDevice
       (playback/graph/tracktion_EditNodeBuilder.cpp:1194-1208), and the source track sends its MIDI
       on a bus at EditNodeBuilder.cpp:1685-1691.

    2. Offline render: NOT included. te::Renderer sets cnp.forRendering = true
       (model/export/tracktion_Renderer.cpp:32 and :141). Kantus export uses te::Renderer
       (src/engine/ExportController.cpp:504-526). With forRendering set:
       - createLiveInputsNode returns nothing (EditNodeBuilder.cpp:1232-1233), so no
         TrackMidiInputDeviceNode is built for the child track;
       - the track MIDI bus SendNode is skipped (EditNodeBuilder.cpp:1685-1691);
       - getDirectInputTracks (EditNodeBuilder.cpp:1536-1549) follows audio output routing only.
       A child track therefore never receives the conductor's MIDI in an export. Live playback only.

    3. Router choice. te::RackType (plugins/internal/tracktion_RackType.h) wires plugin pins inside
       one track and exposes track output pins (addOutput, getOutputNames). It cannot feed another
       track, so it can split only inside one track. Chosen topology: summing folder with a conductor
       and one child AudioTrack per pad, the card's target, because it gives each pad its own fader,
       mute, solo, inserts and stem. A rack is the only option found that splits offline, but it has
       no per-pad track, so it misses the card's per-pad requirements.

    4. Per-pad note filter. QuickSamplerPlugin (src/dsp/QuickSamplerPlugin.h) has a rootNote and no key
       range or note filter, so it answers every note it receives. A per-pad note filter plugin is
       required. It is not built in this spike.

    Verdict: gate fails at finding 2. The conductor-to-pad MIDI split cannot be proven in an offline
    render with the pinned engine. Per the spike spec, this file implements the topology data, the
    retarget and kit map functions and the tests that do not need a render. Choke groups, the note
    filter and the render tests are not built.
*/

namespace kantus {

namespace te = tracktion;

/** One pad of a drum machine kit. The piece is the Drummer role the pad plays. */
struct KitPad {
    int note = 36;
    juce::String name;
    int chokeGroup = 0;
    DrumPiece piece = DrumPiece::other;
};

/**
    Drum machine kit topology (DMD spike, see the findings above and the round 2 note below).

    A kit is a summing te::FolderTrack (tagged kantusDrumKit). Its first child is the conductor
    (kantusKitRole "conductor"), which holds MIDI, Drummer and step regions. Each pad is a child
    AudioTrack (kantusKitRole "pad") with a KitPadSourcePlugin followed by its own QuickSamplerPlugin,
    tagged with kantusPadNote, kantusChokeGroup and kantusPadPiece. The tags live in the track state, so
    they survive save and load.

    Round 2: the pad source plugin does not take MIDI from another track. It reads the conductor's notes
    from the Edit model and writes its own pad's notes (and the choke All Sound Off for choke partners)
    into its track's MIDI, so the split also renders offline. It is the per-pad note filter, and the
    Quick Sampler fades a choke on CC 119 = 127 over 5 ms (dsp-spec 4); the legacy pad source still
    sends All Sound Off. See dsp/KitPadSourcePlugin.h.
*/
class DrumMachineKitController {
public:
    /** Builds the kit in one undo step ("Create Drum Kit"). Returns nullptr, and changes nothing, when
        the pad list is empty, a note is outside 0 to 127, or two pads share a note. */
    static te::FolderTrack* createKit(te::Edit& edit, const juce::String& name, const std::vector<KitPad>& pads);

    static bool isKitFolder(const te::Track* track);
    static te::AudioTrack* findConductor(const te::FolderTrack& kit);
    static std::vector<te::AudioTrack*> findPadTracks(const te::FolderTrack& kit);
    static te::FolderTrack* findKitForTrack(te::Track& track);
    static std::vector<te::FolderTrack*> findKitFolders(te::Edit& edit);

    /** True when this track is tagged as a kit pad. */
    static bool isPadTrack(const te::Track& track);

    /** Recomputes every pad filter's choke notes from the sibling pads' choke groups. */
    static void refreshChokeNotes(te::FolderTrack& kit);

    /** Writes the saved conductor-to-pad MIDI routing (no playback context needed). Pass the
        Edit's undo manager while creating or duplicating a kit, so undo restores the routing. */
    static void assignPadInput(te::AudioTrack& pad, te::AudioTrack& conductor,
                               juce::UndoManager* um = nullptr);

    /** Replaces every legacy KitPadSourcePlugin with the pad filter and saved input routing.
        Called when an Edit is loaded; keeps the pad's sampler and settings. */
    static void migrateLegacyKits(te::Edit& edit);

    /** True when this track takes another track's MIDI as its input, as kit pads do. */
    static bool hasSavedMidiInput(const te::AudioTrack& track);

    /** True when a track has clips, or pad-style MIDI input, and so deserves a stem. */
    static bool hasRenderableContent(const te::AudioTrack& track);

    /** True for a kit's conductor track. */
    static bool isConductor(const te::Track& track);

    static int getPadNote(const te::Track& track);
    static int getChokeGroup(const te::Track& track);

    /** Drummer retarget. A kit folder or a pad resolves to the kit's conductor. Any other AudioTrack
        resolves to itself. Anything else, including a folder that is not a kit, resolves to nullptr. */
    static te::AudioTrack* resolveDrummerTarget(te::Track& selected);

    /** The kit's live DrumMap, one entry per pad, named after the kit folder. */
    static DrumMap buildKitDrumMap(const te::FolderTrack& kit);
};

} // namespace kantus
