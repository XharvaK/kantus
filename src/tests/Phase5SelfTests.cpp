#include "tests/Phase5SelfTests.h"

#include "dsp/TrimProcessor.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/ComposeEngine.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/RegionController.h"
#include "engine/SessionStateSerializer.h"

#include "ui/MainComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <set>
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

int counter = 0;

juce::String uniqueName(const juce::String& prefix)
{
    return prefix + " " + juce::String(juce::Time::currentTimeMillis() % 100000)
           + juce::String(++counter);
}

bool nearly(double a, double b, double tolerance = 1.0e-3)
{
    return std::abs(a - b) <= tolerance;
}

bool writeSineWav(const juce::File& file, float frequency, double seconds)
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

te::AudioTrack* addMidiTrack(AudioSession& session, const juce::String& name)
{
    return session.getProjectController().addMidiTrack(uniqueName(name));
}

te::MidiClip* createMidiClip(CommandService& service,
                             te::AudioTrack& track,
                             const juce::String& name,
                             double startBeat,
                             double lengthBeats)
{
    auto args = makeObject();
    setProp(args, "trackId", track.itemID.toString());
    setProp(args, "name", name);
    setProp(args, "startBeat", startBeat);
    setProp(args, "lengthBeats", lengthBeats);
    const auto result = service.execute("clip.createMidi", args);

    if (result.status != "applied_verified" && result.status != "applied")
        return nullptr;

    auto& edit = service.getSession().getEdit();
    return dynamic_cast<te::MidiClip*>(te::findClipForID(
        edit, te::EditItemID::fromString(property(result.readback, "clipId").toString())));
}

bool addNote(CommandService& service,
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
    const auto result = service.execute("midi.addNotes", args);
    return result.status == "applied_verified";
}

std::vector<int> sortedPitchesAt(const te::MidiClip& clip, double startBeat, double window)
{
    std::vector<int> pitches;

    for (auto* note : clip.getSequence().getNotes()) {
        if (note == nullptr)
            continue;

        if (note->getStartBeat().inBeats() >= startBeat - 1.0e-6
            && note->getStartBeat().inBeats() < startBeat + window)
            pitches.push_back(note->getNoteNumber());
    }

    std::sort(pitches.begin(), pitches.end());
    return pitches;
}

bool removeClip(te::Clip* clip)
{
    if (clip == nullptr)
        return false;

    clip->removeFromParent();
    return true;
}

juce::var propertyNamed(const juce::var& source, const juce::String& name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

juce::var findClipSummary(const juce::var& state, const juce::String& clipId)
{
    const auto tracks = property(state, "tracks");
    const auto findIn = [&clipId](const juce::var& track) {
        return propertyNamed(property(track, "clips"), clipId);
    };

    if (auto* byId = property(tracks, "byId").getDynamicObject()) {
        for (const auto& track : byId->getProperties()) {
            const auto summary = findIn(track.value);

            if (! summary.isVoid())
                return summary;
        }
    }

    if (auto* array = tracks.getArray()) {
        for (const auto& track : *array) {
            const auto summary = findIn(track);

            if (! summary.isVoid())
                return summary;
        }
    }

    return {};
}

} // namespace

void runPhase5SelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    CommandService service(session);

    // Earlier suites leave the undo stack near its unit cap, so this suite starts
    // from a clean history and can assert exact undo step counts.
    edit.getUndoManager().clearUndoHistory();

    // 5A. A progression writes one MIDI clip and an optional chord track in one
    // undo step, deterministically for one seed, with smooth voice leading.
    {
        auto* firstTrack = addMidiTrack(session, "Phase5 Progression A");
        auto* secondTrack = addMidiTrack(session, "Phase5 Progression B");
        bool compositionOk = false;
        bool determinismOk = false;
        bool voiceLeadingOk = false;
        bool chordTrackOk = false;
        bool undoOk = false;

        auto args = makeObject();
        setProp(args, "trackId", firstTrack != nullptr ? firstTrack->itemID.toString() : juce::String());
        auto start = makeObject();
        setProp(start, "bar", 1);
        setProp(args, "start", start);
        setProp(args, "key", "C minor");
        juce::Array<juce::var> progression;
        progression.add("i");
        progression.add("VI");
        progression.add("III");
        progression.add("VII");
        setProp(args, "progression", juce::var(progression));
        setProp(args, "voicing", "lead");
        setProp(args, "perform", "strum");
        setProp(args, "strumMs", 25.0);
        setProp(args, "humanize", 0.2);
        setProp(args, "seed", 42);
        setProp(args, "syncChordTrack", true);

        const int undoBefore = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());
        const auto result = firstTrack != nullptr ? service.execute("compose.progression", args)
                                                  : CommandResult {};
        const auto clipId = property(result.readback, "clipId").toString();
        auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(
            edit, te::EditItemID::fromString(clipId)));
        const int undoAfter = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());

        const auto chordCount = static_cast<int>(ChordController::getChords(edit).size());
        chordTrackOk = ChordController::hasChordTrack(edit) && chordCount >= 4;
        const auto noteHash = property(result.readback, "noteHash").toString();
        compositionOk = result.status == "applied_verified" && clip != nullptr
                        && clip->getSequence().getNumNotes() >= 12 && noteHash.length() == 16;
        undoOk = undoAfter == undoBefore + 1;

        if (clip != nullptr && secondTrack != nullptr) {
            // Determinism: the same request and seed on another track produce the same notes.
            auto secondArgs = makeObject();
            setProp(secondArgs, "trackId", secondTrack->itemID.toString());
            setProp(secondArgs, "start", start);
            setProp(secondArgs, "key", "C minor");
            setProp(secondArgs, "progression", juce::var(progression));
            setProp(secondArgs, "voicing", "lead");
            setProp(secondArgs, "perform", "strum");
            setProp(secondArgs, "strumMs", 25.0);
            setProp(secondArgs, "humanize", 0.2);
            setProp(secondArgs, "seed", 42);
            const auto second = service.execute("compose.progression", secondArgs);
            determinismOk = second.status == "applied_verified"
                            && property(second.readback, "noteHash").toString() == noteHash;
            auto* secondClip = te::findClipForID(
                edit, te::EditItemID::fromString(property(second.readback, "clipId").toString()));

            if (secondClip != nullptr)
                removeClip(secondClip);

            // Voice leading: measure total voice motion and compare to root position triads.
            // Humanize can pull a chord's first note a few milliseconds early and a
            // fast session tempo widens the strum, so the window opens slightly
            // before each chord start and spans a full beat.
            std::vector<std::vector<int>> voicings;

            for (int chord = 0; chord < 4; ++chord)
                voicings.push_back(sortedPitchesAt(*clip, static_cast<double>(chord) * 4.0 - 0.1,
                                                   1.0));

            double smoothTotal = 0.0;
            double largestMove = 0.0;
            bool sizesOk = true;

            for (std::size_t i = 1; i < voicings.size(); ++i) {
                if (voicings[i].size() != voicings[i - 1].size()) {
                    sizesOk = false;
                    break;
                }

                for (std::size_t noteIndex = 0; noteIndex < voicings[i].size(); ++noteIndex) {
                    const double move = std::abs(static_cast<double>(voicings[i][noteIndex]
                                                                     - voicings[i - 1][noteIndex]));
                    smoothTotal += move;
                    largestMove = std::max(largestMove, move);
                }
            }

            const std::vector<std::vector<int>> rootsBefore {
                { 60, 63, 67 }, { 68, 72, 75 }, { 63, 67, 70 }, { 70, 74, 77 }
            };
            double naiveTotal = 0.0;

            for (std::size_t i = 1; i < rootsBefore.size(); ++i)
                for (std::size_t noteIndex = 0; noteIndex < rootsBefore[i].size(); ++noteIndex)
                    naiveTotal += std::abs(static_cast<double>(rootsBefore[i][noteIndex]
                                                               - rootsBefore[i - 1][noteIndex]));

            voiceLeadingOk = sizesOk && voicings.size() == 4 && smoothTotal < naiveTotal
                             && largestMove <= 12.0;
        }

        check("Phase5_5A_ComposeProgressionVoiceLeading",
              compositionOk && determinismOk && voiceLeadingOk && chordTrackOk && undoOk);
    }

    // 5A. Drum grid tokens, Euclidean rhythm and the step sequencer all produce
    // clean, finite, undoable MIDI clips.
    {
        auto* drumTrack = addMidiTrack(session, "Phase5 Drums");
        bool gridOk = false;
        bool undoOk = false;

        if (drumTrack != nullptr) {
            auto args = makeObject();
            setProp(args, "trackId", drumTrack->itemID.toString());
            setProp(args, "startBeat", 0.0);
            setProp(args, "stepBeats", 0.25);
            setProp(args, "swing", 0.2);

            auto kick = makeObject();
            setProp(kick, "instrument", "kick");
            setProp(kick, "grid", "x...x...x...x...");
            auto snare = makeObject();
            setProp(snare, "instrument", "snare");
            setProp(snare, "grid", "....x.......x...");
            auto hat = makeObject();
            setProp(hat, "instrument", "closedHat");
            setProp(hat, "grid", "x.g.X..fx.g.X..f");
            juce::Array<juce::var> lines;
            lines.add(kick);
            lines.add(snare);
            lines.add(hat);
            setProp(args, "lines", juce::var(lines));

            const int undoBefore = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());
            const auto result = service.execute("compose.drumGrid", args);
            const int undoAfter = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());
            auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(
                edit, te::EditItemID::fromString(property(result.readback, "clipId").toString())));

            undoOk = undoAfter == undoBefore + 1;

            if (clip != nullptr) {
                bool hasGhost = false;
                bool hasAccent = false;
                bool swingOk = false;
                bool flamOk = false;

                for (auto* note : clip->getSequence().getNotes()) {
                    if (note == nullptr)
                        continue;

                    const int velocity = note->getVelocity();
                    hasGhost = hasGhost || velocity == 42;
                    hasAccent = hasAccent || velocity == 124;

                    if (nearly(note->getStartBeat().inBeats(), 1.775, 1.0e-3))
                        swingOk = true;
                }

                const auto notes = clip->getSequence().getNotes();

                for (int i = 1; i < notes.size(); ++i) {
                    if (notes[i] != nullptr && notes[i - 1] != nullptr
                        && notes[i]->getNoteNumber() == notes[i - 1]->getNoteNumber()
                        && std::abs(notes[i]->getStartBeat().inBeats()
                                    - notes[i - 1]->getStartBeat().inBeats())
                               > 1.0e-6
                        && std::abs(notes[i]->getStartBeat().inBeats()
                                    - notes[i - 1]->getStartBeat().inBeats())
                               < 0.05)
                        flamOk = true;
                }

                gridOk = result.status == "applied_verified"
                         && clip->getSequence().getNumNotes() == 16 && hasGhost && hasAccent
                         && swingOk && flamOk;
            }
        }

        check("Phase5_5A_ComposeDrumGridTokensAndSwing", gridOk && undoOk);
    }

    {
        auto* drumTrack = addMidiTrack(session, "Phase5 Euclid");
        bool euclidOk = false;

        if (drumTrack != nullptr) {
            auto args = makeObject();
            setProp(args, "trackId", drumTrack->itemID.toString());
            setProp(args, "startBeat", 0.0);
            setProp(args, "pulses", 5);
            setProp(args, "steps", 16);
            setProp(args, "rotation", 2);
            setProp(args, "pitch", 38);
            const auto result = service.execute("compose.euclid", args);
            auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(
                edit, te::EditItemID::fromString(property(result.readback, "clipId").toString())));

            if (clip != nullptr) {
                std::vector<double> starts;

                for (auto* note : clip->getSequence().getNotes())
                    if (note != nullptr) {
                        starts.push_back(note->getStartBeat().inBeats());
                        euclidOk = euclidOk || note->getNoteNumber() == 38;
                    }

                std::sort(starts.begin(), starts.end());

                if (starts.size() == 5) {
                    bool gapsOk = true;

                    for (std::size_t i = 0; i < starts.size(); ++i) {
                        const double next = i + 1 < starts.size() ? starts[i + 1] : starts[0] + 4.0;
                        const double gap = next - starts[i];
                        gapsOk = gapsOk && gap >= 0.75 - 1.0e-6 && gap <= 1.0 + 1.0e-6;
                    }

                    euclidOk = euclidOk && gapsOk;
                } else {
                    euclidOk = false;
                }
            }
        }

        check("Phase5_5A_ComposeEuclidSpreadsPulsesEvenly", euclidOk);
    }

    {
        auto* seqTrack = addMidiTrack(session, "Phase5 Seq");
        bool seqOk = false;

        if (seqTrack != nullptr) {
            auto args = makeObject();
            setProp(args, "trackId", seqTrack->itemID.toString());
            setProp(args, "startBeat", 0.0);
            setProp(args, "key", "C minor");
            setProp(args, "pattern", "0 2 4_ 7 >9 -4 r 0");
            setProp(args, "octave", 4);
            setProp(args, "stepBeats", 0.25);
            setProp(args, "gateBeats", 0.2);
            const auto result = service.execute("compose.seq", args);
            auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(
                edit, te::EditItemID::fromString(property(result.readback, "clipId").toString())));

            if (clip != nullptr) {
                const std::set<int> scale { 0, 2, 3, 5, 7, 8, 10 };
                bool scaleOk = true;
                bool tieOk = false;
                bool accentOk = false;
                bool slideOk = false;

                for (auto* note : clip->getSequence().getNotes()) {
                    if (note == nullptr)
                        continue;

                    scaleOk = scaleOk && scale.count(note->getNoteNumber() % 12) > 0;

                    if (nearly(note->getStartBeat().inBeats(), 0.5) && note->getLengthBeats().inBeats() >= 0.49)
                        tieOk = true;

                    if (note->getVelocity() == 120)
                        accentOk = true;

                    if (nearly(note->getStartBeat().inBeats(), 1.25)
                        && note->getLengthBeats().inBeats() > 0.25)
                        slideOk = true;
                }

                seqOk = result.status == "applied_verified" && clip->getSequence().getNumNotes() == 6
                        && scaleOk && tieOk && accentOk && slideOk;
            }
        }

        check("Phase5_5A_ComposeSeqTiesAccentsSlidesAndScale", seqOk);
    }

    // 5A. Automation shapes bake onto volume, pan and trim in one undo step.
    {
        auto* track = session.getProjectController().addAudioTrack(uniqueName("Phase5 Shape"));
        bool shapeOk = false;

        if (track != nullptr) {
            controller.setTrackTrimDb(*track, 0.0f);
            AutomationController automation(edit);
            const int undoBefore = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());

            auto sineArgs = makeObject();
            setProp(sineArgs, "trackId", track->itemID.toString());
            setProp(sineArgs, "parameterId", "volume");
            setProp(sineArgs, "shape", "sine");
            setProp(sineArgs, "startBeat", 0.0);
            setProp(sineArgs, "endBeat", 8.0);
            setProp(sineArgs, "cycles", 2.0);
            setProp(sineArgs, "points", 16);
            setProp(sineArgs, "seed", 5);
            const auto sine = service.execute("compose.automationShape", sineArgs);

            auto stepArgs = makeObject();
            setProp(stepArgs, "trackId", track->itemID.toString());
            setProp(stepArgs, "parameterId", "pan");
            setProp(stepArgs, "shape", "step");
            setProp(stepArgs, "startBeat", 0.0);
            setProp(stepArgs, "endBeat", 8.0);
            setProp(stepArgs, "points", 16);
            setProp(stepArgs, "steps", 4);
            setProp(stepArgs, "seed", 9);
            const auto step = service.execute("compose.automationShape", stepArgs);

            auto trimArgs = makeObject();
            setProp(trimArgs, "trackId", track->itemID.toString());
            setProp(trimArgs, "parameterId", "trim");
            setProp(trimArgs, "shape", "rampUp");
            setProp(trimArgs, "startBeat", 0.0);
            setProp(trimArgs, "endBeat", 4.0);
            setProp(trimArgs, "points", 8);
            const auto trim = service.execute("compose.automationShape", trimArgs);
            const int undoAfter = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());

            auto* volume = track->getVolumePlugin();
            auto* pan = volume != nullptr ? volume->panParam.get() : nullptr;
            auto* trimPlugin = TrimPlugin::findOnTrack(*track);

            bool valuesOk = false;

            if (volume != nullptr && volume->volParam != nullptr) {
                const auto points = automation.getPoints(*volume->volParam);
                float minimum = 1.0f;
                float maximum = 0.0f;

                for (const auto& point : points) {
                    minimum = std::min(minimum, point.value);
                    maximum = std::max(maximum, point.value);
                }

                valuesOk = points.size() == 16 && minimum < 0.35f && maximum > 0.65f;
            }

            bool stepOk = false;

            if (pan != nullptr) {
                const auto points = automation.getPoints(*pan);
                std::set<int> distinct;
                for (const auto& point : points)
                    distinct.insert(static_cast<int>(std::lround(point.value * 1000.0f)));
                stepOk = points.size() == 16 && distinct.size() <= 4;
            }

            const bool trimOk = trimPlugin != nullptr && trimPlugin->trimParam != nullptr
                                && automation.getPoints(*trimPlugin->trimParam).size() == 8;
            const bool opsOk = sine.status == "applied_verified" && step.status == "applied_verified"
                               && trim.status == "applied_verified";
            shapeOk = opsOk && valuesOk && stepOk && trimOk && undoAfter == undoBefore + 3;
        }

        check("Phase5_5A_ComposeAutomationShapeBakesCurves", shapeOk);
    }

    // 5A. Every automation shape is deterministic, finite and clamped to the
    // requested value window.
    {
        bool shapesOk = true;
        const auto names = ComposeEngine::shapeNames();
        shapesOk = names.size() == 6;

        for (const auto& name : names) {
            ComposeEngine::ShapeRequest request;
            request.shape = ComposeEngine::shapeFromString(name).value_or(ComposeEngine::Shape::sine);
            request.startBeat = 0.0;
            request.endBeat = 8.0;
            request.cycles = 2.0;
            request.points = 16;
            request.steps = 4;
            request.minValue = 0.2f;
            request.maxValue = 0.8f;
            request.seed = 7;
            const auto first = ComposeEngine::automationShape(request);
            const auto second = ComposeEngine::automationShape(request);
            bool shapeOk = first.size() == 16 && second.size() == first.size();

            for (std::size_t i = 0; i < first.size() && i < second.size(); ++i) {
                shapeOk = shapeOk && nearly(first[i].beat, second[i].beat)
                          && nearly(first[i].value, second[i].value)
                          && first[i].value >= 0.2f - 1.0e-6f
                          && first[i].value <= 0.8f + 1.0e-6f
                          && first[i].beat >= 0.0 && first[i].beat <= 8.0;
            }

            shapesOk = shapesOk && shapeOk;
        }

        ComposeEngine::ShapeRequest triangleRequest;
        triangleRequest.shape = ComposeEngine::Shape::triangle;
        triangleRequest.startBeat = 0.0;
        triangleRequest.endBeat = 4.0;
        triangleRequest.cycles = 1.0;
        triangleRequest.points = 9;
        triangleRequest.minValue = 0.0f;
        triangleRequest.maxValue = 1.0f;
        const auto triangle = ComposeEngine::automationShape(triangleRequest);
        const bool triangleOk = triangle.size() == 9
                                && nearly(triangle[0].value, 0.0)
                                && nearly(triangle[4].value, 1.0)
                                && nearly(triangle[8].value, 0.0)
                                && triangle[2].value < triangle[3].value
                                && triangle[5].value > triangle[6].value;

        check("Phase5_5A_ComposeAllAutomationShapesDeterministicAndBounded",
              shapesOk && triangleOk);
    }

    // 5B. Recipes round trip, regenerate on a patch, guard manual edits and detach
    // without losing the baked notes.
    {
        auto* track = addMidiTrack(session, "Phase5 Recipe");
        bool storedOk = false;
        bool exposedOk = false;
        bool updateOk = false;
        bool guardedOk = false;
        bool forcedOk = false;
        bool detachOk = false;

        if (track != nullptr) {
            auto args = makeObject();
            setProp(args, "trackId", track->itemID.toString());
            setProp(args, "startBeat", 0.0);
            setProp(args, "stepBeats", 0.25);
            setProp(args, "swing", 0.0);
            setProp(args, "seed", 3);
            auto kick = makeObject();
            setProp(kick, "instrument", "kick");
            // The third step is offbeat, so the swing patch below changes the
            // regenerated note times and the note hash.
            setProp(kick, "grid", "x..x..x.");
            juce::Array<juce::var> lines;
            lines.add(kick);
            setProp(args, "lines", juce::var(lines));
            const auto created = service.execute("compose.drumGrid", args);
            const auto clipId = property(created.readback, "clipId").toString();
            auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(
                edit, te::EditItemID::fromString(clipId)));

            auto getArgs = makeObject();
            setProp(getArgs, "clipId", clipId);
            const auto stored = service.execute("compose.getRecipe", getArgs);
            storedOk = stored.status == "applied" && clip != nullptr
                       && static_cast<bool>(property(stored.readback, "hasRecipe"))
                       && property(stored.readback, "kind").toString() == "drumGrid"
                       && ! property(property(stored.readback, "args"), "swing").isVoid()
                       && property(stored.readback, "noteHash").toString()
                              == ComposeEngine::noteHash(ComposeEngine::notesFromClip(*clip));

            // Session state and region JSON expose the recipe so external agents
            // can see that a clip is procedural without reading the clip tree.
            const auto state = SessionStateSerializer::serializeSessionState(session);
            const auto summary = findClipSummary(state, clipId);
            const auto regionJson = clip != nullptr ? RegionController::toJson(*clip) : juce::var();
            exposedOk = static_cast<bool>(property(summary, "hasRecipe"))
                        && property(summary, "recipeKind").toString() == "drumGrid"
                        && static_cast<bool>(property(regionJson, "hasRecipe"))
                        && property(regionJson, "recipeKind").toString() == "drumGrid";

            auto patch = makeObject();
            setProp(patch, "swing", 0.35);
            auto updateArgs = makeObject();
            setProp(updateArgs, "clipId", clipId);
            setProp(updateArgs, "patch", patch);
            const int undoBeforeUpdate = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());
            const auto updated = service.execute("compose.updateRecipe", updateArgs);
            const int undoAfterUpdate = static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());
            updateOk = updated.status == "applied_verified"
                       && undoAfterUpdate == undoBeforeUpdate + 1
                       && property(updated.readback, "noteHash").toString()
                              != property(stored.readback, "noteHash").toString();

            addNote(service, *clip, 60, 0.1, 0.1, 100);

            auto guardedArgs = makeObject();
            setProp(guardedArgs, "clipId", clipId);
            setProp(guardedArgs, "patch", patch);
            const auto guarded = service.execute("compose.updateRecipe", guardedArgs);
            guardedOk = guarded.status == "rejected"
                        && guarded.errorCode == "compose.manual_edits_exist";

            setProp(guardedArgs, "force", true);
            const auto forced = service.execute("compose.updateRecipe", guardedArgs);
            forcedOk = forced.status == "applied_verified"
                       && static_cast<int>(property(forced.readback, "noteCount")) == 3;

            const auto notesBeforeDetach = clip->getSequence().getNumNotes();
            auto detachArgs = makeObject();
            setProp(detachArgs, "clipId", clipId);
            const auto detached = service.execute("compose.detachRecipe", detachArgs, {},
                                                  std::nullopt, false, true);
            const auto afterDetach = service.execute("compose.getRecipe", getArgs);
            detachOk = detached.status == "applied_verified"
                       && ! static_cast<bool>(property(afterDetach.readback, "hasRecipe"))
                       && clip->getSequence().getNumNotes() == notesBeforeDetach;
        }

        check("Phase5_5B_RecipeStoredUpdatedAndWarnsOnManualDivergence",
              storedOk && exposedOk && updateOk && guardedOk && forcedOk && detachOk);
    }

    // 5C. The linter reports key clashes, low mud, crowding, velocity streaks and
    // empty armed tracks with structured positions.
    {
        auto* bassTrack = addMidiTrack(session, "Phase5 Bass");
        auto* keysTrack = addMidiTrack(session, "Phase5 Keys");
        auto* streakTrack = addMidiTrack(session, "Phase5 Streak");
        auto* armedTrack = session.getProjectController().addAudioTrack(uniqueName("Phase5 Armed"));
        bool lintOk = false;

        if (bassTrack != nullptr && keysTrack != nullptr && streakTrack != nullptr
            && armedTrack != nullptr) {
            auto* bassClip = createMidiClip(service, *bassTrack, "Bass Line", 0.0, 8.0);
            auto* keysClip = createMidiClip(service, *keysTrack, "Keys", 0.0, 8.0);
            auto* streakClip = createMidiClip(service, *streakTrack, "Streak", 0.0, 8.0);

            if (bassClip != nullptr && keysClip != nullptr && streakClip != nullptr) {
                addNote(service, *bassClip, 36, 0.0, 2.0, 90);
                addNote(service, *bassClip, 37, 0.0, 2.0, 90);
                addNote(service, *bassClip, 40, 2.0, 1.0, 90);
                addNote(service, *keysClip, 38, 0.0, 2.0, 100);

                juce::Array<juce::var> streakNotes;

                for (int i = 0; i < 16; ++i) {
                    auto note = makeObject();
                    setProp(note, "pitch", 60);
                    setProp(note, "startBeat", static_cast<double>(i) * 0.25);
                    setProp(note, "lengthBeats", 0.2);
                    setProp(note, "velocity", 100);
                    streakNotes.add(note);
                }

                auto streakArgs = makeObject();
                setProp(streakArgs, "clipId", streakClip->itemID.toString());
                setProp(streakArgs, "notes", juce::var(streakNotes));
                service.execute("midi.addNotes", streakArgs);

                controller.setTrackArmed(*armedTrack, true);

                auto args = makeObject();
                setProp(args, "key", "C minor");
                setProp(args, "startBar", 1);
                setProp(args, "endBar", 4);
                const auto result = service.execute("analysis.lintScore", args);
                std::set<juce::String> rules;
                bool fieldsOk = true;

                if (auto* findings = property(result.readback, "findings").getArray()) {
                    for (const auto& finding : *findings) {
                        rules.insert(property(finding, "ruleId").toString());
                        fieldsOk = fieldsOk && property(finding, "severity").toString().isNotEmpty()
                                   && property(finding, "bar").toString().isNotEmpty()
                                   && property(finding, "message").toString().isNotEmpty();
                    }
                }

                lintOk = result.status == "applied" && fieldsOk
                         && rules.count("outOfKey") > 0 && rules.count("lowRegisterMud") > 0
                         && rules.count("registerCrowding") > 0
                         && rules.count("velocityStreak") > 0
                         && rules.count("emptyArmedTrack") > 0;

                controller.setTrackArmed(*armedTrack, false);
            }
        }

        check("Phase5_5C_LintScoreDetectsClashLowEndMudAndMaskingRegister", lintOk);
    }

    // 5C. Both sheets stay compact and readable for an eight bar section.
    {
        auto arrangementArgs = makeObject();
        setProp(arrangementArgs, "startBar", 1);
        setProp(arrangementArgs, "endBar", 8);
        const auto arrangement = service.execute("session.arrangementSheet", arrangementArgs);
        const auto arrangementText = property(arrangement.readback, "markdown").toString();
        const int arrangementCharacters = static_cast<int>(property(arrangement.readback, "characters"));

        auto scoreArgs = makeObject();
        setProp(scoreArgs, "startBar", 1);
        setProp(scoreArgs, "endBar", 4);
        const auto score = service.execute("session.scoreSheet", scoreArgs);
        const auto scoreText = property(score.readback, "markdown").toString();
        const int scoreCharacters = static_cast<int>(property(score.readback, "characters"));
        auto* bars = property(property(score.readback, "json"), "bars").getArray();

        const bool ok = arrangement.status == "applied"
                        && arrangementText.contains("Arrangement") && arrangementCharacters < 2000
                        && arrangementCharacters > 20
                        && score.status == "applied" && scoreText.contains("Bar 1")
                        && scoreCharacters < 2000 && scoreCharacters > 20
                        && bars != nullptr && bars->size() == 4;

        check("Phase5_5C_ArrangementAndScoreSheets", ok);
    }

    // 5D runs on a fresh session so an accumulated edit graph from earlier
    // suites (routing cycles, dormant plugins) cannot stall offline renders.
    {
        AudioSession analysisSession(false);
        auto& analysisEdit = analysisSession.getEdit();
        CommandService analysisService(analysisSession);

        analysisEdit.getUndoManager().clearUndoHistory();

    // 5D. Project measurement and the check catalogue are reachable through the
    // command service. The tone stays in the session so the evidence render and
    // the audit screenshots carry real audio.
    {
        const auto assetDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile("KantusPhase5Assets");
        assetDir.createDirectory();
        const auto toneFile = assetDir.getChildFile("tone_1k.wav");
        const bool toneOk = writeSineWav(toneFile, 1000.0f, 2.0);
        auto* toneTrack = analysisSession.getProjectController().addAudioTrack(uniqueName("Phase5 Tone"));
        bool measureOk = false;
        bool evaluateOk = false;

        if (toneOk && toneTrack != nullptr) {
            auto clipPtr = toneTrack->insertWaveClip(
                "Tone", toneFile,
                te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                     te::TimePosition::fromSeconds(2.0) },
                                   {} },
                false);
            juce::ignoreUnused(clipPtr);

            auto measureArgs = makeObject();
            setProp(measureArgs, "startBeat", 0.0);
            setProp(measureArgs, "endBeat", 4.0);
            setProp(measureArgs, "includeTracks", false);
            const auto measured = analysisService.execute("analysis.measureEdit", measureArgs);
            const auto master = property(measured.readback, "master");
            const auto metrics = property(master, "metrics");
            const double lufs = static_cast<double>(property(metrics, "integratedLufs"));
            const double truePeak = static_cast<double>(property(metrics, "truePeakDb"));
            const double lra = static_cast<double>(property(metrics, "loudnessRangeLu"));
            const double correlation = static_cast<double>(property(metrics, "correlation"));
            auto* spectrum = property(metrics, "spectrum").getArray();
            measureOk = measured.status == "applied" && lufs > -60.0 && lufs < 0.0
                        && truePeak > -60.0 && lra >= 0.0 && correlation >= -1.0
                        && spectrum != nullptr && spectrum->size() == 31;

            auto evaluateArgs = makeObject();
            juce::Array<juce::var> checks;
            checks.add("mix.true-peak");
            setProp(evaluateArgs, "checks", juce::var(checks));
            setProp(evaluateArgs, "truePeakCeilingDb", -0.1);
            setProp(evaluateArgs, "startBeat", 0.0);
            setProp(evaluateArgs, "endBeat", 4.0);
            const auto evaluated = analysisService.execute("analysis.evaluate", evaluateArgs);
            auto* checkArray = property(evaluated.readback, "checks").getArray();
            evaluateOk = evaluated.status == "applied" && checkArray != nullptr
                         && checkArray->size() == 1
                         && property(checkArray->getFirst(), "check").toString() == "mix.true-peak"
                         && property(checkArray->getFirst(), "status").toString() == "pass";
        }

        check("Phase5_5D_AnalysisMeasureEditAndEvaluateExposed", measureOk && evaluateOk);
    }

    // 5D. Masking finds the two competing tracks and their shared band.
    {
        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusPhase5Mask_"
                                               + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        const auto lowFile = tempDir.getChildFile("tone_250.wav");
        const auto highFile = tempDir.getChildFile("tone_400.wav");
        const bool filesOk = writeSineWav(lowFile, 250.0f, 1.0) && writeSineWav(highFile, 400.0f, 1.0);
        auto* lowTrack = analysisSession.getProjectController().addAudioTrack(uniqueName("Phase5 Low"));
        auto* highTrack = analysisSession.getProjectController().addAudioTrack(uniqueName("Phase5 High"));
        bool maskOk = false;

        if (filesOk && lowTrack != nullptr && highTrack != nullptr) {
            auto lowClipPtr = lowTrack->insertWaveClip(
                "Low", lowFile,
                te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                     te::TimePosition::fromSeconds(1.0) },
                                   {} },
                false);
            auto highClipPtr = highTrack->insertWaveClip(
                "High", highFile,
                te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                     te::TimePosition::fromSeconds(1.0) },
                                   {} },
                false);
            auto* lowClip = lowClipPtr.get();
            auto* highClip = highClipPtr.get();

            auto args = makeObject();
            setProp(args, "startBeat", 0.0);
            setProp(args, "endBeat", 2.0);
            juce::Array<juce::var> trackIds;
            trackIds.add(lowTrack->itemID.toString());
            trackIds.add(highTrack->itemID.toString());
            setProp(args, "trackIds", juce::var(trackIds));
            const auto measured = analysisService.execute("analysis.masking", args);
            auto* pairs = property(measured.readback, "pairs").getArray();
            bool pairFound = false;

            if (pairs != nullptr) {
                for (const auto& pair : *pairs) {
                    const auto a = property(pair, "trackA").toString();
                    const auto b = property(pair, "trackB").toString();

                    if (! ((a == lowTrack->getName() && b == highTrack->getName())
                           || (a == highTrack->getName() && b == lowTrack->getName())))
                        continue;

                    auto* bands = property(pair, "hotBands").getArray();
                    bool bandOk = false;

                    if (bands != nullptr) {
                        for (const auto& band : *bands) {
                            const double centre = static_cast<double>(property(band, "centreHz"));
                            bandOk = bandOk || (centre >= 200.0 && centre <= 630.0);
                        }
                    }

                    pairFound = bandOk
                                && static_cast<double>(property(pair, "overlapScore")) > 0.0
                                && property(pair, "suggestion").toString().isNotEmpty();
                    break;
                }
            }

            maskOk = measured.status == "applied" && pairFound;

            if (lowClip != nullptr)
                lowClip->removeFromParent();
            if (highClip != nullptr)
                highClip->removeFromParent();
        }

        tempDir.deleteRecursively();

        check("Phase5_5D_AnalysisMaskingFindsCompetingTracks", maskOk);
    }

    // 5D. Evidence renders valid PNGs with a metrics file and a before and after
    // comparison. The folder stays in place so the audit can open the images. Its name carries a hash of
    // the executable path, so self-tests running at once from two checkouts do not share it.
    {
        const auto exePathHash = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                                     .getFullPathName().hashCode();
        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusPhase5Evidence_" + juce::String::toHexString(exePathHash));
        tempDir.deleteRecursively();
        tempDir.createDirectory();

        auto args = makeObject();
        setProp(args, "startBeat", 0.0);
        setProp(args, "endBeat", 4.0);
        setProp(args, "outputFolder", tempDir.getFullPathName());
        setProp(args, "prefix", "phase5");
        const auto first = analysisService.execute("analysis.renderEvidence", args);
        const auto spectrumPath = property(first.readback, "spectrogramPng").toString();
        const auto waveformPath = property(first.readback, "waveformPng").toString();
        const auto metricsPath = property(first.readback, "metricsJson").toString();
        const auto spectrumImage = juce::ImageFileFormat::loadFrom(juce::File(spectrumPath));
        const auto waveformImage = juce::ImageFileFormat::loadFrom(juce::File(waveformPath));

        auto secondArgs = makeObject();
        setProp(secondArgs, "startBeat", 0.0);
        setProp(secondArgs, "endBeat", 4.0);
        setProp(secondArgs, "outputFolder", tempDir.getFullPathName());
        setProp(secondArgs, "prefix", "phase5_after");
        setProp(secondArgs, "compareTo", metricsPath);
        const auto second = analysisService.execute("analysis.renderEvidence", secondArgs);
        const auto delta = property(second.readback, "metricsDelta");

        const bool ok = first.status == "applied_verified"
                        && spectrumImage.isValid() && spectrumImage.getWidth() >= 1000
                        && spectrumImage.getPixelAt(5, 5).getAlpha() == 255
                        && waveformImage.isValid() && waveformImage.getWidth() >= 1000
                        && waveformImage.getPixelAt(5, 5).getAlpha() == 255
                        && waveformImage.getPixelAt(800, 88) != waveformImage.getPixelAt(5, 88)
                        && juce::File(metricsPath).existsAsFile()
                        && second.status == "applied_verified"
                        && delta.getDynamicObject() != nullptr;

        check("Phase5_5D_RenderEvidenceGeneratesValidPngsAndSnapshotDiff", ok);
    }

    // Audit32 1.2: the evidence prefix cannot choose a folder, and a rejected prefix writes nothing.
    {
        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusAudit32Evidence_"
                                               + juce::String(juce::Time::currentTimeMillis()));
        tempDir.deleteRecursively();
        tempDir.createDirectory();

        bool allRejected = true;

        for (const auto& prefix : { juce::String("..\\x"), juce::String("C:\\x"),
                                    juce::String("a/b"), juce::String("..") })
        {
            auto args = makeObject();
            setProp(args, "startBeat", 0.0);
            setProp(args, "endBeat", 1.0);
            setProp(args, "outputFolder", tempDir.getFullPathName());
            setProp(args, "prefix", prefix);
            const auto result = analysisService.execute("analysis.renderEvidence", args);
            allRejected = allRejected && result.status.startsWith("rejected");
        }

        const auto files = tempDir.findChildFiles(juce::File::findFiles, true);
        check("Audit32 1.2 evidence prefix cannot escape the output folder",
              allRejected && files.isEmpty());
        tempDir.deleteRecursively();
    }

    // 5D. ui.screenshot captures the real window without resizing it or touching
    // the document.
    {
        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusPhase5Shot_"
                                               + juce::String(juce::Time::currentTimeMillis()));
        tempDir.createDirectory();
        MainComponent view(analysisSession);
        view.setSize(1280, 800);
        const auto boundsBefore = view.getBounds();
        const auto revisionBefore = analysisSession.getStateRevision();
        const int undoBefore = static_cast<int>(analysisEdit.getUndoManager().getUndoDescriptions().size());
        const auto shot = tempDir.getChildFile("phase5_shot.png");

        auto args = makeObject();
        setProp(args, "path", shot.getFullPathName());
        setProp(args, "width", 1280);
        setProp(args, "height", 800);
        const auto result = analysisService.execute("ui.screenshot", args);
        const auto image = juce::ImageFileFormat::loadFrom(shot);
        const bool ok = result.status == "applied" && image.isValid()
                        && view.getBounds() == boundsBefore
                        && analysisSession.getStateRevision() == revisionBefore
                        && static_cast<int>(analysisEdit.getUndoManager().getUndoDescriptions().size())
                               == undoBefore;

        tempDir.deleteRecursively();

        check("Phase5_5D_UiScreenshotDoesNotResizeOrMutateWindow", ok);
    }
    }
}

} // namespace kantus::tests
