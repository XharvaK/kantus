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
        list.reserve(23);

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
                                "Create, rename, colour or delete a track, or create and flatten audio, folder and MIDI summing stacks.",
                                { "track.create", "track.rename", "track.setColor", "track.delete", "track.duplicate", "track.quantize",
                                  "kantus.track.stack.create", "kantus.track.stack.flatten" }));

        list.push_back(makeTool("kantus.clip", "Clips",
                                "Create, move, split, join, trim or delete MIDI and audio clips, create alias clips and convert them to real copies.",
                                { "clip.createMidi", "clip.createAudio", "clip.move", "clip.split", "clip.join",
                                  "clip.trim", "clip.delete", "clip.createAlias", "clip.convertAliasToReal" }));

        list.push_back(makeTool("kantus.region", "Regions",
                                "Read and edit region parameters.",
                                { "region.read", "region.setGain", "region.setFades",
                                  "region.setTranspose", "region.setLoop", "region.setMute",
                                  "region.rename", "region.setMidiParams" }));

        list.push_back(makeTool("kantus.midi", "MIDI Notes",
                                "Add, list, remove, transpose, quantize or clean up MIDI notes.",
                                { "midi.addNotes", "midi.list", "midi.removeNotes",
                                  "midi.transpose", "midi.quantize", "midi.clean" }));

        list.push_back(makeTool("kantus.mixer", "Mixer",
                                "Set volume, pan, trim, mute, solo, arm, monitoring, sends and Dim Solo; make a track louder in one section, fade in or out, change its tone, have more or less of an effect, or make room for another track.",
                                { "mixer.set", "mixer.setTrim", "mixer.setDimSolo", "level.change", "level.fade", "level.flat",
                                  "tone.change", "effect.amount", "mix.duck" }));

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

        list.push_back(makeTool("kantus.marker", "Sections and Markers",
                                "Add, list, rename, move, resize or remove sections and markers, rearrange sections with their music, and navigate between them. A section is a stretch of the song the players read; a marker is a flag at one place.",
                                { "marker.add", "marker.list", "marker.rename", "marker.move",
                                  "marker.resize", "marker.remove", "marker.gotoNext",
                                  "marker.gotoPrevious", "marker.cycleToMarker", "marker.setColor",
                                  "marker.setNotes", "marker.gotoByNumber", "marker.setLaneVisible",
                                  "section.list", "section.move", "section.copy", "section.delete",
                                  "section.insert", "section.double", "section.split", "section.leadIn", "bars.copy", "bars.insert", "bars.delete", "track.rest",
                                  "comment.add", "comment.list", "comment.reply",
                                  "comment.resolve", "comment.reopen", "comment.delete" }));

        list.push_back(makeTool("kantus.tempo", "Tempo and Chords",
                                "Edit tempo and time signature points, the chord track, detect chords from MIDI or audio, transcribe audio to MIDI, build backing bands and sketch a song from a hum or voice memo.",
                                { "tempo.add", "tempo.set", "tempo.remove", "tempo.signatureAdd",
                                  "chord.write", "chord.repeat", "chord.add", "chord.set", "chord.remove", "chord.list", "song.transpose",
                                  "kantus.chord.detect", "kantus.tempo.analyze",
                                  "audio.toMidi", "audio.extractTempoAndChords", "audio.humToBand",
                                  "audio.songSketch" }));

        list.push_back(makeTool("kantus.render", "Render",
                                "Start an offline export, poll its job status or cancel it.",
                                { "render.export", "render.status", "render.cancel" }));

        list.push_back(makeTool("kantus.job", "Background Jobs",
                                "Read the status of a background job (analysis, audio to MIDI, render), cancel it, or list the running and finished jobs.",
                                { "job.status", "job.cancel", "job.list" }));

        list.push_back(makeTool("kantus.analysis", "Analysis",
                                "Measure files and the project, evaluate checks, lint the score, "
                                "measure masking and render evidence images.",
                                { "analysis.measure", "analysis.measureEdit", "analysis.evaluate",
                                  "analysis.lintScore", "analysis.masking", "analysis.renderEvidence" }));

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

        list.push_back(makeTool("kantus.live", "Magenta Players",
                                "Set up a band of Magenta players in one step, create players, change what and how they play (per section, for the whole song at once, and per cycle lap), write a player's part for a section in the background, play a recording, a hum, a beatbox or a MIDI part again as another instrument, jam with the transport stopped, keep the last pass or jam as takes, turn a take into MIDI, freeze a player, and read how Magenta and every player are doing.",
                                { "live.create", "live.band", "live.set", "live.sectionStyle",
                                  "live.arrange", "live.write", "live.playAs", "live.keepLast", "live.toMidi", "live.freeze",
                                  "live.jam", "live.jamKeep", "live.status" }));

        list.push_back(makeTool("kantus.rehearse", "Rehearse",
                                "Cycle a section with the band live while your input is recorded on every lap, then keep the best lap as the active take on every track, or mark a lap and keep going.",
                                { "rehearse.start", "rehearse.keep", "rehearse.status" }));

        list.push_back(makeTool("kantus.pattern", "Patterns",
                                "Drum and step patterns: make one from a named beat or from rows of steps such as X...x...X...x..., change many steps at once, and turn it into notes. Without a track, create adds a drum kit.",
                                { "kantus.pattern.create", "kantus.pattern.set", "kantus.pattern.setStep", "kantus.pattern.setRow",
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
