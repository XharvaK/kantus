#include "engine/commands/CommandModules.h"

#include "engine/AppPaths.h"
#include "engine/PatternKit.h"
#include "engine/PatternRegion.h"
#include "engine/ProjectTemplates.h"
#include "engine/SmartTempo.h"
#include "engine/TempoGrid.h"
#include "engine/TrackStacks.h"
#include "engine/UndoScope.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <optional>
#include <vector>

namespace kantus {

namespace {

using namespace commands;

juce::var appliedEntry(const char* op)
{
    auto entry = makeObject();
    setProp(entry, "op", op);
    return entry;
}

bool templateFolderFromText(const juce::String& text, juce::File& folder)
{
    auto candidate = juce::File(text.trim());

    if (candidate.existsAsFile() && candidate.getFileName().equalsIgnoreCase("template.json"))
        candidate = candidate.getParentDirectory();

    if (! candidate.isDirectory() || ! candidate.getChildFile("template.json").existsAsFile())
        return false;

    folder = candidate;
    return true;
}

struct TempoClipSource {
    juce::File file;
    double offsetSeconds = 0.0;
    double lengthSeconds = 0.0;
};

TempoClipSource captureTempoClipSource(te::WaveAudioClip& clip)
{
    TempoClipSource source;
    source.file = juce::File(clip.state.getProperty(juce::Identifier("kantusSourceFile")).toString());

    if (! source.file.existsAsFile())
        source.file = clip.getOriginalFile();
    if (! source.file.existsAsFile())
        source.file = clip.getAudioFile().getFile();

    source.offsetSeconds = juce::jmax(0.0, clip.getPosition().getOffset().inSeconds());
    source.lengthSeconds = juce::jmax(0.0, clip.getPosition().getLength().inSeconds());
    return source;
}

std::vector<FlexController::Transient> detectTransientsFromFile(const juce::File& file,
                                                                double riseDb,
                                                                double minimumGapSeconds)
{
    if (! file.existsAsFile())
        return {};

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return {};

    const int blockSize = juce::jmax(64, juce::roundToInt(reader->sampleRate * 0.002));
    juce::AudioBuffer<float> buffer(juce::jmax(1, static_cast<int>(reader->numChannels)), blockSize);
    std::vector<double> envelopes;
    envelopes.reserve(static_cast<std::size_t>(reader->lengthInSamples / blockSize + 1));

    juce::int64 position = 0;

    while (position < reader->lengthInSamples) {
        const int wanted = static_cast<int>(std::min<juce::int64>(blockSize, reader->lengthInSamples - position));

        if (wanted <= 0)
            break;

        buffer.clear();
        reader->read(&buffer, 0, wanted, position, true, true);

        double sum = 0.0;

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
            const auto* samples = buffer.getReadPointer(ch);

            for (int i = 0; i < wanted; ++i)
                sum += static_cast<double>(samples[i]) * static_cast<double>(samples[i]);
        }

        envelopes.push_back(std::sqrt(sum / static_cast<double>(juce::jmax(1, buffer.getNumChannels() * wanted))));
        position += wanted;
    }

    std::vector<FlexController::Transient> transients;

    if (envelopes.empty())
        return transients;

    const double blockSeconds = static_cast<double>(blockSize) / reader->sampleRate;
    double previous = envelopes.front();
    double lastTime = -1.0e9;

    for (std::size_t i = 1; i < envelopes.size(); ++i) {
        const double current = envelopes[i];

        if (current <= 1.0e-5) {
            previous = current;
            continue;
        }

        const double previousDb = juce::Decibels::gainToDecibels(previous, -100.0);
        const double currentDb = juce::Decibels::gainToDecibels(current, -100.0);
        const double rise = currentDb - previousDb;
        const double time = static_cast<double>(i) * blockSeconds;

        if (rise >= riseDb && time - lastTime >= minimumGapSeconds) {
            transients.push_back({ time, juce::jlimit(0.0, 1.0, rise / 30.0) });
            lastTime = time;
        }

        previous = current;
    }

    return transients;
}

std::optional<SmartTempo::Analysis> analyseTempoSource(const TempoClipSource& source, int beatsPerBar)
{
    auto transients = detectTransientsFromFile(source.file, 9.0, 0.05);

    if (source.offsetSeconds > 1.0e-6 || source.lengthSeconds > 1.0e-6) {
        std::vector<FlexController::Transient> clipped;
        clipped.reserve(transients.size());
        const double endSeconds = source.lengthSeconds > 1.0e-6
                                      ? source.offsetSeconds + source.lengthSeconds
                                      : 1.0e9;

        for (auto transient : transients) {
            if (transient.seconds >= source.offsetSeconds - 1.0e-4
                && transient.seconds <= endSeconds + 1.0e-4) {
                transient.seconds = juce::jmax(0.0, transient.seconds - source.offsetSeconds);
                clipped.push_back(transient);
            }
        }

        transients = std::move(clipped);
    }

    if (transients.size() < 4)
        return std::nullopt;

    return SmartTempo::analyseTransients(transients, beatsPerBar);
}

CommandResult handleProjectNewFromTemplate(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    const auto pathText = argValue(args, "path").toString().trim();
    const auto templateId = argValue(args, "template").toString().trim();

    if (pathText.isEmpty() && templateId.isEmpty())
        return badArgsResult("template or path is required", "template");

    std::optional<ProjectTemplate> projectTemplate;

    if (pathText.isNotEmpty()) {
        juce::File folder;

        if (! templateFolderFromText(pathText, folder))
            return badArgsResult("path must be a template folder that holds template.json", "path");

        projectTemplate = ProjectTemplates::loadFromFolder(folder);
    } else {
        const bool templateLooksLikePath = templateId.containsAnyOf("/\\:")
                                           || templateId.endsWithIgnoreCase(".kantustemplate")
                                           || juce::File(templateId).isDirectory();

        if (templateLooksLikePath) {
            juce::File folder;

            if (! templateFolderFromText(templateId, folder))
                return badArgsResult("template folder must hold template.json", "template");

            projectTemplate = ProjectTemplates::loadFromFolder(folder);
        } else {
            projectTemplate = ProjectTemplates::load(templateId);
        }
    }

    if (! projectTemplate.has_value())
        return rejectedResult("rejected.not_found",
                              pathText.isNotEmpty() ? "No readable template folder at " + pathText
                                                    : "No template with id " + templateId);

    juce::String error;

    if (! ProjectTemplates::applyToEdit(edit, session.getProjectController(),
                                        session.getPluginHostManager(), *projectTemplate, &error))
        return rejectedResult("rejected.template_failed",
                              error.isNotEmpty() ? error : juce::String("The template could not be opened."));

    juce::Array<juce::var> names;

    for (const auto& track : projectTemplate->tracks)
        names.add(track.name);

    auto foundEntry = appliedEntry("kantus.project.newFromTemplate");
    setProp(foundEntry, "id", projectTemplate->id);
    setProp(foundEntry, "trackCount", static_cast<int>(projectTemplate->tracks.size()));

    auto readback = makeObject();
    setProp(readback, "templateId", projectTemplate->id);
    setProp(readback, "name", projectTemplate->name);
    setProp(readback, "bpm", projectTemplate->bpm);
    setProp(readback, "trackCount", static_cast<int>(projectTemplate->tracks.size()));
    setProp(readback, "tracks", juce::var(names));
    setProp(readback, "source", projectTemplate->folder.getFullPathName());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(foundEntry);
    result.readback = readback;
    return result;
}

CommandResult handleProjectSaveAsTemplate(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    const auto name = argValue(args, "name").toString().trim();

    if (name.isEmpty())
        return badArgsResult("name is required", "name");

    if (! ProjectTemplates::isValidTemplateName(name) || ProjectTemplates::slugify(name).isEmpty())
        return badArgsResult("name must be a plain name without folders, colons or dots", "name");

    auto parent = AppPaths::roamingDir().getChildFile("Templates");

    if (hasArg(args, "path")) {
        const auto pathText = argValue(args, "path").toString().trim();

        if (pathText.isNotEmpty() && ! resolveAgentOutputPath(pathText, parent))
            return badArgsResult("kantus.project.saveAsTemplate writes only inside "
                                     + getAgentOutputRoot().getFullPathName()
                                     + " or the temp folder",
                                 "path");
    }

    juce::String error;

    if (! ProjectTemplates::saveFromEdit(edit, name, parent, &error))
        return rejectedResult("rejected.template_failed",
                              error.isNotEmpty() ? error : juce::String("The template could not be written."));

    const auto folder = parent.getChildFile(name + ".kantustemplate");
    const auto saved = ProjectTemplates::loadFromFolder(folder);

    auto foundEntry = appliedEntry("kantus.project.saveAsTemplate");
    setProp(foundEntry, "path", folder.getFullPathName());

    auto readback = makeObject();
    setProp(readback, "name", name);
    setProp(readback, "templateId", saved.has_value() ? saved->id : ProjectTemplates::slugify(name));
    setProp(readback, "path", folder.getFullPathName());
    setProp(readback, "trackCount", saved.has_value() ? static_cast<int>(saved->tracks.size()) : 0);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(foundEntry);
    result.readback = readback;
    return result;
}

CommandResult handleTrackStackCreate(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();

    const auto* idArray = argValue(args, "trackIds").getArray();

    if (idArray == nullptr || idArray->isEmpty())
        return badArgsResult("trackIds must hold at least one track id", "trackIds");

    const auto kind = TrackStacks::kindFromString(argValue(args, "kind").toString());

    if (! kind.has_value())
        return badArgsResult("kind must be folder, audioSumming or midiSumming", "kind");

    juce::Array<te::Track*> tracks;

    for (const auto& idVar : *idArray) {
        auto* track = TrackStacks::findAnyTrackById(edit, idVar.toString());

        if (track == nullptr)
            return rejectedResult("rejected.not_found",
                                  "No track with id " + idVar.toString());

        tracks.add(track);
    }

    juce::String error;
    auto* stack = TrackStacks::createStack(edit, tracks, *kind,
                                           argValue(args, "name").toString(), &error);

    if (stack == nullptr)
        return rejectedResult("rejected.stack_create",
                              error.isNotEmpty() ? error : juce::String("The stack could not be created."));

    auto entry = appliedEntry("kantus.track.stack.create");
    setProp(entry, "stackId", stack->itemID.toString());

    auto readback = makeObject();
    setProp(readback, "stackId", stack->itemID.toString());
    setProp(readback, "name", stack->getName());
    setProp(readback, "kind", TrackStacks::kindToString(*kind));
    setProp(readback, "trackCount", tracks.size());
    setProp(readback, "submix", stack->isSubmixFolder());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleTrackStackFlatten(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();

    const auto stackId = argValue(args, "stackId").toString().trim();
    auto* track = TrackStacks::findAnyTrackById(edit, stackId);
    auto* stack = dynamic_cast<te::FolderTrack*>(track);

    if (stack == nullptr || ! TrackStacks::isStackFolder(stack))
        return rejectedResult("rejected.not_found", "No track stack with id " + stackId);

    const auto kind = TrackStacks::kindOf(stack);
    int released = 0;

    for (auto* child : stack->getAllSubTracks(false))
        if (child != nullptr && ! TrackStacks::isConductorTrack(child))
            ++released;

    const bool conductorRemoved = TrackStacks::findConductor(*stack) != nullptr;

    juce::String error;

    if (! TrackStacks::flattenStack(edit, *stack, &error))
        return rejectedResult("rejected.stack_flatten",
                              error.isNotEmpty() ? error : juce::String("The stack could not be flattened."));

    auto entry = appliedEntry("kantus.track.stack.flatten");
    setProp(entry, "stackId", stackId);

    auto readback = makeObject();
    setProp(readback, "stackId", stackId);
    setProp(readback, "kind", kind.has_value() ? TrackStacks::kindToString(*kind) : juce::String());
    setProp(readback, "releasedTracks", released);
    setProp(readback, "conductorRemoved", conductorRemoved);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

juce::var beatSchema()
{
    juce::Array<juce::var> ids;
    for (const auto& beat : PatternKit::beats())
        ids.add(beat.id);
    auto schema = makeObject();
    setProp(schema, "type", "string");
    setProp(schema, "enum", ids);
    return schema;
}

juce::var patternRowsSchema()
{
    return arraySchema(objectSchema({ { "drum", stringSchema() },
                                      { "note", integerSchema(0, 127) },
                                      { "steps", stringSchema(1) },
                                      { "rate", enumSchema("string", { "1/4", "1/8", "1/16", "1/32" }) } },
                                    { "steps" }),
                       1, PatternRegion::kRowCount);
}

/** The rows of a pattern as text, for whoever reads the answer: what each row plays and its steps. */
juce::var patternRowsReadback(const PatternRegion::Pattern& pattern, const te::AudioTrack* track)
{
    juce::Array<juce::var> rows;
    for (int r = 0; r < PatternRegion::kRowCount; ++r) {
        const auto& row = pattern.rows[static_cast<std::size_t>(r)];
        if (row.note < 0)
            continue;
        auto entry = makeObject();
        setProp(entry, "row", r);
        setProp(entry, "note", row.note);
        setProp(entry, "name", PatternKit::nameOf(track, row.note));
        setProp(entry, "steps", PatternKit::stepsOf(row));
        if (row.rate != "1/16")
            setProp(entry, "rate", row.rate);
        rows.add(entry);
    }
    return rows;
}

double beatsPerBarAt(te::Edit& edit, double beat)
{
    const int bar = tempoGrid::barNumberForBeat(edit.tempoSequence, beat + 1.0e-6);
    return tempoGrid::beatForBarNumber(edit.tempoSequence, bar + 1) - tempoGrid::beatForBarNumber(edit.tempoSequence, bar);
}

/** Clear, then bars, then a beat, then rows of steps: each one builds on what is there. */
juce::String applyPatternArgs(PatternRegion::Pattern& pattern, const juce::var& args, const te::AudioTrack* track, double beatsPerBar)
{
    if (static_cast<bool>(argValue(args, "clear")))
        PatternKit::clear(pattern);

    if (hasArg(args, "bars"))
        PatternKit::setBars(pattern, static_cast<int>(argValue(args, "bars")), beatsPerBar);

    if (hasArg(args, "beat") && ! PatternKit::applyBeat(pattern, argValue(args, "beat").toString(), track))
        return "There is no beat called " + argValue(args, "beat").toString();

    if (const auto* rows = argValue(args, "rows").getArray())
        for (const auto& item : *rows) {
            const auto drum = argValue(item, "drum").toString().trim();
            const int note = drum.isNotEmpty() ? PatternKit::noteOfDrum(drum) : hasArg(item, "note") ? static_cast<int>(argValue(item, "note")) : -1;
            if (note < 0)
                return drum.isNotEmpty() ? "There is no drum called " + drum : juce::String("Every row needs a note or a drum.");

            const int index = PatternKit::rowFor(pattern, note);
            if (index < 0)
                return "The pattern has no free row left.";

            auto& row = pattern.rows[static_cast<std::size_t>(index)];
            if (hasArg(item, "rate"))
                row.rate = argValue(item, "rate").toString().trim();
            if (! PatternKit::setSteps(row, argValue(item, "steps").toString()))
                return "Steps are up to 64 of these: X loud, x normal, o soft, r roll, . nothing.";
        }
    return {};
}

CommandResult handlePatternSet(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto clipId = argValue(args, "clipId").toString().trim();
    auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, te::EditItemID::fromString(clipId)));

    if (clip == nullptr || ! PatternRegion::isPatternClip(*clip))
        return rejectedResult("rejected.not_found", "No pattern region with id " + clipId);

    const auto* track = dynamic_cast<te::AudioTrack*>(clip->getTrack());
    const double beatsPerBar = beatsPerBarAt(edit, clip->getStartBeat().inBeats());
    auto pattern = PatternRegion::patternOf(*clip).value_or(PatternRegion::defaultPattern());

    if (const auto problem = applyPatternArgs(pattern, args, track, beatsPerBar); problem.isNotEmpty())
        return badArgsResult(problem, hasArg(args, "rows") ? "rows" : "beat");

    const double needs = PatternKit::barsOf(pattern, beatsPerBar) * beatsPerBar;
    if (PatternRegion::patternOf(*clip) == PatternRegion::normalised(pattern) && needs <= clip->getLengthInBeats().inBeats() + 1.0e-6)
        return rejectedResult("rejected.no_op", "The pattern is like this already.");

    undo::beginTransaction(edit, "Edit Pattern");
    {
        undo::BatchScope batch;
        PatternKit::makeRoom(*clip, needs);
        PatternRegion::write(*clip, pattern, "Edit Pattern");
    }

    auto entry = appliedEntry("kantus.pattern.set");
    setProp(entry, "clipId", clipId);

    auto readback = makeObject();
    setProp(readback, "clipId", clipId);
    setProp(readback, "bars", PatternKit::barsOf(pattern, beatsPerBar));
    setProp(readback, "lengthBeats", clip->getLengthInBeats().inBeats());
    setProp(readback, "rows", patternRowsReadback(PatternRegion::normalised(pattern), track));
    setProp(readback, "noteCount", clip->getSequence().getNumNotes());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handlePatternCreate(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    const auto trackId = argValue(args, "trackId").toString().trim();
    auto* track = dynamic_cast<te::AudioTrack*>(TrackStacks::findAnyTrackById(edit, trackId));

    if (track == nullptr && trackId.isNotEmpty())
        return rejectedResult("rejected.not_found", "No audio track with id " + trackId);

    const double startBeat = hasArg(args, "startBeat")
                                 ? static_cast<double>(argValue(args, "startBeat"))
                                 : 0.0;
    const double beatsPerBar = beatsPerBarAt(edit, juce::jmax(0.0, startBeat));
    const bool hasMusic = hasArg(args, "beat") || hasArg(args, "rows") || hasArg(args, "bars");
    const double lengthBeats = hasArg(args, "lengthBeats")
                                   ? static_cast<double>(argValue(args, "lengthBeats"))
                                   : hasMusic || track == nullptr ? 4.0 * beatsPerBar : 4.0;
    const auto name = argValue(args, "name").toString().trim();

    // What was asked is checked before anything changes.
    if (auto trial = PatternRegion::defaultPattern(); hasMusic)
        if (const auto problem = applyPatternArgs(trial, args, nullptr, beatsPerBar); problem.isNotEmpty())
            return badArgsResult(problem, hasArg(args, "rows") ? "rows" : "beat");

    undo::beginTransaction(edit, "New Pattern");
    undo::BatchScope batch;

    const bool isNewTrack = track == nullptr;
    if (isNewTrack)
        track = PatternKit::addDrumTrack(session);
    if (track == nullptr)
        return rejectedResult("rejected.pattern_create", "The drum track could not be made.");

    auto pattern = isNewTrack || PatternKit::playsDrums(*track) || hasArg(args, "beat") ? PatternKit::drumRows(track)
                   : hasMusic                                                           ? PatternKit::keyRows(PatternKit::keyOf(edit))
                                                                                        : PatternRegion::defaultPattern();
    if (! hasArg(args, "bars") && (hasMusic || isNewTrack))
        PatternKit::setBars(pattern, 1, beatsPerBar);
    applyPatternArgs(pattern, args, track, beatsPerBar);

    juce::String error;
    auto* clip = PatternRegion::createClip(edit, *track, startBeat, lengthBeats,
                                           name.isNotEmpty() ? name : juce::String("Pattern 1"),
                                           pattern, &error);

    if (clip == nullptr)
        return rejectedResult("rejected.pattern_create",
                              error.isNotEmpty() ? error : juce::String("The pattern could not be created."));

    auto entry = appliedEntry("kantus.pattern.create");
    setProp(entry, "clipId", clip->itemID.toString());

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "rowCount", PatternRegion::kRowCount);
    setProp(readback, "stepCount", PatternRegion::kStepCount);
    setProp(readback, "startBeat", clip->getStartBeat().inBeats());
    setProp(readback, "lengthBeats", clip->getLengthInBeats().inBeats());
    setProp(readback, "noteCount", clip->getSequence().getNumNotes());
    setProp(readback, "rows", patternRowsReadback(PatternRegion::normalised(pattern), track));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handlePatternSetStep(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto clipId = argValue(args, "clipId").toString().trim();
    auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, te::EditItemID::fromString(clipId)));

    if (clip == nullptr || ! PatternRegion::isPatternClip(*clip))
        return rejectedResult("rejected.not_found", "No pattern region with id " + clipId);

    const int row = static_cast<int>(argValue(args, "row"));
    const int step = static_cast<int>(argValue(args, "step"));

    if (row < 0 || row >= PatternRegion::kRowCount
        || step < 0 || step >= PatternRegion::kStepCount)
        return badArgsResult("row or step is outside the pattern", "row");

    auto pattern = PatternRegion::patternOf(*clip).value_or(PatternRegion::defaultPattern());
    auto& data = pattern.rows[static_cast<std::size_t>(row)]
                     .steps[static_cast<std::size_t>(step)];

    const bool hasValue = hasArg(args, "velocity") || hasArg(args, "gate")
                          || hasArg(args, "probability") || hasArg(args, "ratchet")
                          || hasArg(args, "repeat");

    data.enabled = hasArg(args, "enabled") ? static_cast<bool>(argValue(args, "enabled"))
                                           : (hasValue ? true : data.enabled);

    if (hasArg(args, "velocity"))
        data.velocity = static_cast<int>(argValue(args, "velocity"));
    if (hasArg(args, "gate"))
        data.gate = static_cast<float>(static_cast<double>(argValue(args, "gate")));
    if (hasArg(args, "probability"))
        data.probability = static_cast<int>(argValue(args, "probability"));
    if (hasArg(args, "ratchet"))
        data.ratchet = static_cast<int>(argValue(args, "ratchet"));
    if (hasArg(args, "repeat"))
        data.repeat = static_cast<int>(argValue(args, "repeat"));

    undo::beginTransaction(edit, "Set Pattern Step");
    auto& undoManager = edit.getUndoManager();
    pattern = PatternRegion::normalised(pattern);
    PatternRegion::store(*clip, pattern, &undoManager);
    PatternRegion::renderToMidi(clip->getSequence(), pattern,
                                clip->getLengthInBeats().inBeats(), {}, &undoManager);

    const auto& stored = pattern.rows[static_cast<std::size_t>(row)]
                             .steps[static_cast<std::size_t>(step)];

    auto entry = appliedEntry("kantus.pattern.setStep");
    setProp(entry, "clipId", clipId);
    setProp(entry, "row", row);
    setProp(entry, "step", step);

    auto readback = makeObject();
    setProp(readback, "clipId", clipId);
    setProp(readback, "row", row);
    setProp(readback, "step", step);
    setProp(readback, "enabled", stored.enabled);
    setProp(readback, "velocity", stored.velocity);
    setProp(readback, "gate", static_cast<double>(stored.gate));
    setProp(readback, "probability", stored.probability);
    setProp(readback, "ratchet", stored.ratchet);
    setProp(readback, "repeat", stored.repeat);
    setProp(readback, "noteCount", clip->getSequence().getNumNotes());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handlePatternSetRow(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto clipId = argValue(args, "clipId").toString().trim();
    auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, te::EditItemID::fromString(clipId)));

    if (clip == nullptr || ! PatternRegion::isPatternClip(*clip))
        return rejectedResult("rejected.not_found", "No pattern region with id " + clipId);

    const int row = static_cast<int>(argValue(args, "row"));

    if (row < 0 || row >= PatternRegion::kRowCount)
        return badArgsResult("row is outside the pattern", "row");

    auto pattern = PatternRegion::patternOf(*clip).value_or(PatternRegion::defaultPattern());
    auto& data = pattern.rows[static_cast<std::size_t>(row)];

    if (hasArg(args, "length"))
        data.length = static_cast<int>(argValue(args, "length"));
    if (hasArg(args, "rate"))
        data.rate = argValue(args, "rate").toString().trim();

    if (hasArg(args, "note"))
        data.note = static_cast<int>(argValue(args, "note"));

    if (! hasArg(args, "length") && ! hasArg(args, "rate") && ! hasArg(args, "note"))
        return badArgsResult("length, rate or note is required", "length");

    undo::beginTransaction(edit, "Set Pattern Row");
    auto& undoManager = edit.getUndoManager();
    pattern = PatternRegion::normalised(pattern);
    PatternRegion::store(*clip, pattern, &undoManager);
    PatternRegion::renderToMidi(clip->getSequence(), pattern,
                                clip->getLengthInBeats().inBeats(), {}, &undoManager);

    auto entry = appliedEntry("kantus.pattern.setRow");
    setProp(entry, "clipId", clipId);
    setProp(entry, "row", row);

    auto readback = makeObject();
    setProp(readback, "clipId", clipId);
    setProp(readback, "row", row);
    setProp(readback, "length", data.length);
    setProp(readback, "rate", data.rate);
    setProp(readback, "note", data.note);
    setProp(readback, "noteCount", clip->getSequence().getNumNotes());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handlePatternToMidi(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto clipId = argValue(args, "clipId").toString().trim();
    auto* patternClip = dynamic_cast<te::MidiClip*>(
        te::findClipForID(edit, te::EditItemID::fromString(clipId)));

    if (patternClip == nullptr || ! PatternRegion::isPatternClip(*patternClip))
        return rejectedResult("rejected.not_found", "No pattern region with id " + clipId);

    const auto pattern = PatternRegion::patternOf(*patternClip);

    if (! pattern.has_value())
        return rejectedResult("rejected.no_op", "The pattern region holds no pattern data.");

    auto* track = dynamic_cast<te::AudioTrack*>(patternClip->getTrack());

    if (track == nullptr)
        return rejectedResult("rejected.no_op", "The pattern region has no audio track.");

    const double lengthBeats = patternClip->getLengthInBeats().inBeats();
    const double startBeat = patternClip->getStartBeat().inBeats();
    const auto name = hasArg(args, "name") && argValue(args, "name").toString().trim().isNotEmpty()
                          ? argValue(args, "name").toString().trim()
                          : patternClip->getName() + " MIDI";

    undo::beginTransaction(edit, "Convert Pattern to MIDI Region");
    auto& undoManager = edit.getUndoManager();

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto endTime = edit.tempoSequence.toTime(
        te::BeatPosition::fromBeats(startBeat + lengthBeats));

    auto midiClip = track->insertMIDIClip(name, { startTime, endTime }, nullptr);

    if (midiClip == nullptr)
        return rejectedResult("rejected.no_op", "The engine could not create the MIDI region.");

    const int noteCount = PatternRegion::renderToMidi(midiClip->getSequence(), *pattern,
                                                      lengthBeats, {}, &undoManager);
    const auto midiClipId = midiClip->itemID.toString();
    patternClip->removeFromParent();

    auto entry = appliedEntry("kantus.pattern.toMidi");
    setProp(entry, "clipId", midiClipId);
    setProp(entry, "replacedClipId", clipId);

    auto readback = makeObject();
    setProp(readback, "clipId", midiClipId);
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "name", name);
    setProp(readback, "noteCount", noteCount);
    setProp(readback, "replacedClipId", clipId);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleTempoAnalyze(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto clipId = argValue(args, "clipId").toString().trim();
    auto* clip = dynamic_cast<te::WaveAudioClip*>(
        te::findClipForID(edit, te::EditItemID::fromString(clipId)));

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No audio clip with id " + clipId);

    const int beatsPerBar = hasArg(args, "beatsPerBar")
                                ? static_cast<int>(argValue(args, "beatsPerBar"))
                                : 4;
    const auto apply = hasArg(args, "apply")
                           ? argValue(args, "apply").toString().trim()
                           : juce::String("none");
    const bool async = hasArg(args, "async") && static_cast<bool>(argValue(args, "async"));

    auto finishTempoResult = [](te::Edit* editPtr, te::WaveAudioClip* clipPtr,
                                const juce::String& targetClipId, const juce::String& applyMode,
                                const std::optional<SmartTempo::Analysis>& analysis) -> CommandResult {
        if (! analysis.has_value())
            return rejectedResult("rejected.analysis_failed",
                                  "No stable tempo was found in the clip.");

        if (applyMode == "clip" && clipPtr == nullptr)
            return rejectedResult("rejected.not_found", "The clip was deleted.");

        juce::String error;

        if (applyMode == "project") {
            if (editPtr == nullptr || ! SmartTempo::applyProjectTempo(*editPtr, *analysis, &error))
                return rejectedResult("rejected.tempo_failed",
                                      error.isNotEmpty() ? error
                                                         : juce::String("The tempo could not be applied."));
        }

        if (applyMode == "clip" && clipPtr != nullptr
            && ! SmartTempo::conformClip(*clipPtr, *analysis, &error))
            return rejectedResult("rejected.conform_failed",
                                  error.isNotEmpty() ? error
                                                     : juce::String("The clip could not be conformed."));

        auto entry = appliedEntry("kantus.tempo.analyze");
        setProp(entry, "clipId", targetClipId);
        setProp(entry, "bpm", analysis->bpm);
        setProp(entry, "apply", applyMode);

        auto readback = SmartTempo::toVar(*analysis);
        setProp(readback, "clipId", targetClipId);
        setProp(readback, "applied", applyMode);

        CommandResult result;
        result.status = "applied_verified";
        result.applied.add(entry);
        result.readback = readback;
        return result;
    };

    if (async) {
        // Capture everything the worker needs on the message thread; the worker never
        // touches the clip or the live Edit.
        const auto source = captureTempoClipSource(*clip);
        auto* sessionPointer = &session;

        return service.startBackgroundJob(
            "kantus.tempo.analyze", clipId, false,
            [source, beatsPerBar, apply, clipId, sessionPointer,
             finishTempoResult](const BackgroundJobContext& context) -> CommandResult {
                const auto analysis = analyseTempoSource(source, beatsPerBar);

                if (! analysis.has_value())
                    return rejectedResult("rejected.analysis_failed",
                                          "No stable tempo was found in the clip.");

                auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();

                if (messageManager == nullptr) {
                    if (apply == "none")
                        return finishTempoResult(nullptr, nullptr, clipId, apply, analysis);

                    return rejectedResult("rejected.runtime",
                                          "The tempo could not be applied without a message thread.");
                }

                struct SharedApply {
                    CommandResult outcome;
                    juce::WaitableEvent done;
                    std::atomic<bool> abandoned { false };
                };
                auto shared = std::make_shared<SharedApply>();

                juce::MessageManager::callAsync([shared, sessionPointer, clipId, apply, analysis,
                                                 finishTempoResult, forRequest = context.runForRequest]() {
                    if (! shared->abandoned.load(std::memory_order_acquire)) {
                        te::WaveAudioClip* resolved = nullptr;
                        te::Edit* editPtr = nullptr;

                        if (sessionPointer != nullptr) {
                            editPtr = &sessionPointer->getEdit();
                            const auto wanted = te::EditItemID::fromString(clipId);
                            auto* found = wanted.isInvalid() ? nullptr
                                                             : te::findClipForID(*editPtr, wanted);
                            resolved = dynamic_cast<te::WaveAudioClip*>(found);
                        }

                        const auto finish = [&] {
                            shared->outcome = finishTempoResult(editPtr, resolved, clipId, apply, analysis);
                        };

                        if (resolved == nullptr || editPtr == nullptr)
                            shared->outcome = rejectedResult("rejected.not_found", "The clip was deleted.");
                        else if (forRequest)
                            forRequest(finish);
                        else
                            finish();
                    }

                    shared->done.signal();
                });

                while (! shared->done.wait(20)) {
                    if (te::isCurrentThreadSupplyingExitStatus() && te::shouldCurrentThreadExit()) {
                        shared->abandoned.store(true, std::memory_order_release);
                        return rejectedResult("rejected.cancelled", "Cancelled.");
                    }
                }

                return shared->outcome;
            });
    }

    const auto analysis = analyseTempoSource(captureTempoClipSource(*clip), beatsPerBar);
    return finishTempoResult(&edit, clip, clipId, apply, analysis);
}

} // namespace

// workflow commands such as templates, stacks and Smart Tempo.
void appendWorkflowSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    list.push_back({ "kantus.project.newFromTemplate", "New Project from Template", "destructive",
                     "document",
                     objectSchema({ { "template", stringSchema() }, { "path", stringSchema() } }),
                     [](CommandService& service, const juce::var& args) {
                         return handleProjectNewFromTemplate(service, args);
                     },
                     false, false });

    list.push_back({ "kantus.project.saveAsTemplate", "Save Project as Template", "reversible",
                     "document",
                     objectSchema({ { "name", stringSchema(1) }, { "path", stringSchema() } },
                                  { "name" }),
                     [](CommandService& service, const juce::var& args) {
                         return handleProjectSaveAsTemplate(service, args);
                     },
                     false, false });

    list.push_back({ "kantus.track.stack.create", "Create Track Stack", "reversible", "document",
                     objectSchema({ { "trackIds", arraySchema(stringSchema(1), 1) },
                                    { "kind", enumSchema("string", { "folder", "audioSumming",
                                                                     "midiSumming" }) },
                                    { "name", stringSchema() } },
                                  { "trackIds", "kind" }),
                     [](CommandService& service, const juce::var& args) {
                         return handleTrackStackCreate(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.track.stack.flatten", "Flatten Track Stack", "reversible",
                     "document",
                     objectSchema({ { "stackId", stringSchema(1) } }, { "stackId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handleTrackStackFlatten(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.pattern.create", "Create Pattern Region", "reversible",
                     "document",
                     objectSchema({ { "trackId", stringSchema(1) },
                                    { "startBeat", numberSchema(0.0) },
                                    { "lengthBeats", numberSchema(0.25) },
                                    { "name", stringSchema() },
                                    { "bars", integerSchema(1, 4) },
                                    { "beat", beatSchema() },
                                    { "rows", patternRowsSchema() } },
                                  {}),
                     [](CommandService& service, const juce::var& args) {
                         return handlePatternCreate(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.pattern.set", "Write Steps into Pattern", "reversible",
                     "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "clear", booleanSchema() },
                                    { "bars", integerSchema(1, 4) },
                                    { "beat", beatSchema() },
                                    { "rows", patternRowsSchema() } },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePatternSet(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.pattern.setStep", "Set Pattern Step", "reversible",
                     "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "row", integerSchema(0, PatternRegion::kRowCount - 1) },
                                    { "step", integerSchema(0, PatternRegion::kStepCount - 1) },
                                    { "enabled", booleanSchema() },
                                    { "velocity", integerSchema(PatternRegion::kMinVelocity,
                                                                PatternRegion::kMaxVelocity) },
                                    { "gate", numberSchema(0.05, 2.0) },
                                    { "probability", integerSchema(0, 100) },
                                    { "ratchet", integerSchema(1, 8) },
                                    { "repeat", integerSchema(0, 8) } },
                                  { "clipId", "row", "step" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePatternSetStep(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.pattern.setRow", "Set Pattern Row", "reversible",
                     "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "row", integerSchema(0, PatternRegion::kRowCount - 1) },
                                    { "length", integerSchema(1, PatternRegion::kStepCount) },
                                    { "rate", enumSchema("string", { "1/4", "1/8", "1/16",
                                                                     "1/32" }) },
                                    { "note", integerSchema(0, 127) } },
                                  { "clipId", "row" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePatternSetRow(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.pattern.toMidi", "Convert Pattern to MIDI Region", "reversible",
                     "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "name", stringSchema() } },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handlePatternToMidi(service, args);
                     },
                     false, true });

    list.push_back({ "kantus.tempo.analyze", "Analyze Audio Tempo", "reversible",
                     "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "beatsPerBar", integerSchema(2, 12) },
                                    { "apply", enumSchema("string", { "none", "project", "clip" }) },
                                    { "async", booleanSchema() } },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args) {
                         return handleTempoAnalyze(service, args);
                     },
                     false, true });
}

} // namespace kantus
