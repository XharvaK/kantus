#include "engine/McpToolCatalog.h"

namespace kantus::mcp {

const std::vector<ToolDefinition>& toolDefinitions()
{
    auto makeTool = [](const char* name, const char* title, const char* description,
                       std::initializer_list<const char*> ops) {
        ToolDefinition definition;
        definition.name = name;
        definition.title = title;
        definition.description = description;

        for (const auto* op : ops)
            definition.ops.add(op);

        return definition;
    };

    static const std::vector<ToolDefinition> tools = [makeTool] {
        std::vector<ToolDefinition> list;
        list.reserve(22);

        list.push_back(makeTool("kantus.state", "Session State",
                                "Read state, command schemas, sheets and summary, undo and redo, or check out and commit Edit XML.",
                                { "state.get", "state.summary", "schema.list", "command.list",
                                  "history.undo", "history.redo",
                                  "session.checkout", "session.commit",
                                  "session.arrangementSheet", "session.scoreSheet",
                                  "session.setAudioThreads" }));

        list.push_back(makeTool("kantus.transport", "Transport",
                                "Runtime transport control: play, stop, playhead, cycle and punch settings.",
                                { "transport.play", "transport.stop", "transport.setPosition",
                                  "cycle.set", "cycle.toggle", "punch.get",
                                  "punch.setAllowQuickPunchIn", "record.captureLastTake" }));

        list.push_back(makeTool("kantus.track", "Tracks",
                                "Create, rename or delete a track, or create and flatten audio, folder and MIDI summing stacks.",
                                { "track.create", "track.rename", "track.delete",
                                  "kantus.track.stack.create", "kantus.track.stack.flatten" }));

        list.push_back(makeTool("kantus.clip", "Clips",
                                "Create, move, split, trim or delete MIDI and audio clips, create alias clips and convert them to real copies.",
                                { "clip.createMidi", "clip.createAudio", "clip.move", "clip.split",
                                  "clip.trim", "clip.delete", "clip.createAlias", "clip.convertAliasToReal" }));

        list.push_back(makeTool("kantus.region", "Regions",
                                "Read and edit region parameters.",
                                { "region.read", "region.setGain", "region.setFades",
                                  "region.setTranspose", "region.setLoop", "region.setMute",
                                  "region.rename", "region.setMidiParams" }));

        list.push_back(makeTool("kantus.midi", "MIDI Notes",
                                "Add, list, remove, transpose or quantize MIDI notes.",
                                { "midi.addNotes", "midi.list", "midi.removeNotes",
                                  "midi.transpose", "midi.quantize" }));

        list.push_back(makeTool("kantus.mixer", "Mixer",
                                "Set volume, pan, trim, mute, solo, arm, monitoring, sends and Dim Solo.",
                                { "mixer.set", "mixer.setTrim", "mixer.setDimSolo" }));

        list.push_back(makeTool("kantus.automation", "Automation",
                                "Read and write track automation modes, points and region automation.",
                                { "automation.setTrackMode", "automation.getTrackMode",
                                  "automation.addPoint", "automation.clear",
                                  "automation.regionSetPoints", "automation.convertScope" }));

        list.push_back(makeTool("kantus.plugin", "Plugins",
                                "List and insert built-in or VST3 plugins, read and set parameters, list and load presets, bypass or remove, and manage scanned plugins.",
                                { "plugin.listCatalog", "plugin.insert", "plugin.listParams",
                                  "plugin.setParams", "plugin.listPresets", "plugin.loadPreset",
                                  "plugin.bypass", "plugin.remove", "plugin.list",
                                  "plugin.enable", "plugin.rescan", "plugin.hide",
                                  "plugin.outputs.add", "plugin.outputs.remove",
                                  "kantus.plugin.outputs.add", "kantus.plugin.outputs.remove",
                                  "plugin.ir.load", "kantus.plugin.ir.load",
                                  "plugin.sidechain.set", "plugin.sidechain.clear" }));

        list.push_back(makeTool("kantus.library", "Channel Strip Library",
                                "List, load and save whole channel strip patches (instrument, MIDI FX, audio FX and sends in one step), and read content health.",
                                { "library.listPatches", "library.loadPatch", "library.health",
                                  "kantus.library.health", "kantus.library.savePatch",
                                  "kantus.library.saveChannelStrip" }));

        list.push_back(makeTool("kantus.marker", "Markers",
                                "Add, list, rename, move, resize or remove markers and navigate between them.",
                                { "marker.add", "marker.list", "marker.rename", "marker.move",
                                  "marker.resize", "marker.remove", "marker.gotoNext",
                                  "marker.gotoPrevious", "marker.cycleToMarker", "marker.setColor",
                                  "marker.setNotes", "marker.gotoByNumber", "marker.setLaneVisible",
                                  "comment.add", "comment.list", "comment.reply",
                                  "comment.resolve", "comment.reopen", "comment.delete" }));

        list.push_back(makeTool("kantus.player", "Players",
                                "Insert Drummer, Percussion, Bass, Keys, Guitar, Synth, Strings and Horns regions, jam a band, change parameters, follow and chords, regenerate or convert to MIDI, manage takes and presets, inspect the band context and explain a region.",
                                { "player.insert", "player.insertDrummer", "player.insertPercussion",
                                  "player.insertBass", "player.insertKeys", "player.insertGuitar",
                                  "player.insertSynth", "player.insertStrings", "player.insertHorns",
                                  "player.insertPerMarker", "player.setParam",
                                  "player.setParams", "player.setFollow", "player.setRegionChords",
                                  "player.regenerate", "player.convertToMidi", "player.convertBarToMidi", "player.copyToNewMidiTrack", "player.inspectRegion",
                                  "player.listStyles", "player.jam", "player.upgradeAll",
                                  "player.newTake", "player.takes.list", "player.takes.pin",
                                  "player.setPattern",
                                  "player.preset.save", "player.preset.list", "player.preset.apply",
                                  "band.inspect", "player.explain",
                                  "exempla.search", "komites.transfer_style" }));

        list.push_back(makeTool("kantus.tempo", "Tempo and Chords",
                                "Edit tempo and time signature points, the chord track, detect chords from MIDI or audio, transcribe audio to MIDI, and build backing bands.",
                                { "tempo.add", "tempo.set", "tempo.remove", "tempo.signatureAdd",
                                  "chord.add", "chord.set", "chord.remove", "chord.list",
                                  "kantus.chord.detect", "kantus.tempo.analyze",
                                  "audio.toMidi", "audio.extractTempoAndChords", "audio.humToBand" }));

        list.push_back(makeTool("kantus.render", "Render",
                                "Start an offline export and poll its job status.",
                                { "render.export", "render.status" }));

        list.push_back(makeTool("kantus.analysis", "Analysis",
                                "Measure files and the project, evaluate checks, lint the score, "
                                "measure masking, audit Komites band interplay and render evidence images.",
                                { "analysis.measure", "analysis.measureEdit", "analysis.evaluate",
                                  "analysis.lintScore", "analysis.masking", "analysis.renderEvidence",
                                  "arrangement.audit_interplay" }));

        list.push_back(makeTool("kantus.compose", "Composition",
                                "Generate deterministic MIDI from progressions, drum grids, Euclidean "
                                "rhythms, step sequences and automation shapes, with stored recipes.",
                                { "compose.progression", "compose.drumGrid", "compose.euclid",
                                  "compose.seq", "compose.automationShape", "compose.getRecipe",
                                  "compose.updateRecipe", "compose.detachRecipe" }));

        list.push_back(makeTool("kantus.project", "Project",
                                "Save the open project bundle, start from or save a project template, or manage loudness-matched mix snapshots.",
                                { "project.save", "snapshot.save", "snapshot.recall", "snapshot.list",
                                  "snapshot.delete", "snapshot.toggleAb",
                                  "kantus.project.newFromTemplate", "kantus.project.saveAsTemplate" }));

        list.push_back(makeTool("kantus.ui", "UI Overlay",
                                "Show or clear the non-mutating agent highlight overlay, capture a screenshot, or read and choose the arrange tools, drag mode and snap grid.",
                                { "ui.highlight", "ui.clearHighlight", "ui.screenshot", "tool.get", "tool.set",
                                  "arrange.getState", "arrange.setDragMode", "arrange.setSnap" }));

        list.push_back(makeTool("kantus.smart", "Smart Controls and MIDI Learn",
                                "Map and set the eight per-track or per-stack smart macros, and arm, bind, clear or list MIDI Learn mappings.",
                                { "kantus.smart.list", "kantus.smart.map", "kantus.smart.set",
                                  "kantus.midiLearn.arm", "kantus.midiLearn.bind",
                                  "kantus.midiLearn.clear", "kantus.midiLearn.list" }));

        list.push_back(makeTool("kantus.live", "Komites Live",
                                "Create Komites players, change what and how they play, jam with the transport stopped, keep the last pass or jam as takes, and read the engine's status.",
                                { "live.create", "live.set", "live.keepLast", "live.jam", "live.jamKeep",
                                  "live.status" }));

        list.push_back(makeTool("kantus.pattern", "Patterns",
                                "Create and edit 16 row step pattern regions and convert them to MIDI regions.",
                                { "kantus.pattern.create", "kantus.pattern.setStep", "kantus.pattern.setRow",
                                  "kantus.pattern.toMidi" }));

        list.push_back(makeTool("kantus.batch", "Batch",
                                "Apply several ops atomically in one undo step, with dry run and confirmation.",
                                { "batch.apply" }));

        return list;
    }();

    return tools;
}

const ToolDefinition* findTool(const juce::String& name)
{
    for (const auto& tool : toolDefinitions())
        if (tool.name == name)
            return &tool;

    return nullptr;
}

} // namespace kantus::mcp
