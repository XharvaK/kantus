#include "tests/NightComposeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ComposeEngine.h"
#include "engine/ProjectController.h"
#include "engine/ScoreLinter.h"

#include <cmath>
#include <utility>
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

bool nearly(double a, double b, double tolerance = 1.0e-6)
{
    return std::abs(a - b) <= tolerance;
}

int pitchClassOf(int pitch)
{
    return ((pitch % 12) + 12) % 12;
}

bool hasPitchClass(const std::vector<int>& pitches, int pitchClass)
{
    for (const int pitch : pitches)
        if (pitchClassOf(pitch) == pitchClassOf(pitchClass))
            return true;

    return false;
}

juce::var makeDrumGridArgs(const char* grid)
{
    auto args = makeObject();
    auto kick = makeObject();
    setProp(kick, "instrument", "kick");
    setProp(kick, "grid", grid);
    juce::Array<juce::var> lines;
    lines.add(kick);
    setProp(args, "lines", juce::var(lines));
    setProp(args, "stepBeats", 0.25);
    return args;
}

double clipLengthInBeats(const te::Edit& edit, const te::MidiClip& clip)
{
    const auto pos = clip.getPosition();
    return edit.tempoSequence.toBeats(pos.getEnd()).inBeats()
           - edit.tempoSequence.toBeats(pos.getStart()).inBeats();
}

} // namespace

void runNightComposeSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    juce::ignoreUnused(session);

    // A6-09: slash chords keep the full chord voicing and add the slash bass below it.
    {
        bool ok = false;
        const auto dOverF = ComposeEngine::parseChordSymbol("D/F#");
        const auto cOverG = ComposeEngine::parseChordSymbol("C/G");

        if (dOverF.has_value() && cOverG.has_value()) {
            const auto df = ComposeEngine::voiceChord(*dOverF, {}, 60, 88);
            const auto cg = ComposeEngine::voiceChord(*cOverG, {}, 60, 88);

            const bool dfOk = df.size() >= 4 && pitchClassOf(df.front()) == 6
                              && df.front() < df[1];
            const bool cgOk = cg.size() >= 4 && pitchClassOf(cg.front()) == 7
                              && cg.front() < cg[1];

            const std::vector<int> dfUpper(df.begin() + (df.empty() ? 0 : 1), df.end());
            const std::vector<int> cgUpper(cg.begin() + (cg.empty() ? 0 : 1), cg.end());
            const bool dfTones = hasPitchClass(dfUpper, 2) && hasPitchClass(dfUpper, 6)
                                 && hasPitchClass(dfUpper, 9);
            const bool cgTones = hasPitchClass(cgUpper, 0) && hasPitchClass(cgUpper, 4)
                                 && hasPitchClass(cgUpper, 7);
            ok = dfOk && cgOk && dfTones && cgTones;
        }

        check("A6-09 slash chords voice the full chord over the slash bass", ok);
    }

    // A6-10: an arpeggio plays one chord tone per step instead of a full chord on every step.
    {
        ComposeEngine::ProgressionRequest request;
        request.chords.add("Fmaj7");
        request.beatsPerChord = 4.0;
        request.voicing = "lead";
        request.perform = "arp";
        const auto notes = ComposeEngine::progression(request);

        const auto chord = ComposeEngine::parseChordSymbol("Fmaj7");
        const auto voicing = chord.has_value()
                                 ? ComposeEngine::voiceChord(*chord, {}, 60, 88)
                                 : std::vector<int> {};

        bool ok = voicing.size() == 4 && notes.size() == 8;

        if (ok) {
            for (int step = 0; step < 8; ++step) {
                const auto& note = notes[static_cast<std::size_t>(step)];
                ok = ok && nearly(note.startBeats, 0.5 * static_cast<double>(step))
                     && note.pitch == voicing[static_cast<std::size_t>(step % 4)]
                     && nearly(note.lengthBeats, 0.5 * 0.9);
            }
        }

        check("A6-10 arpeggio plays one chord tone per step at distinct starts", ok);
    }

    // A6-16: composed drum grid notes use channel 10 and leave the colour index at 0.
    {
        AudioSession testSession(false);
        auto* track = testSession.getProjectController().addMidiTrack("Compose Drums");
        bool ok = false;

        if (track != nullptr) {
            const auto args = makeDrumGridArgs("x.x.x.x.");
            const auto generated = ComposeEngine::generate("drumGrid", args);
            auto* clip = ComposeEngine::bakeClip(*track, 0.0, generated.lengthBeats,
                                                 "Drums", generated.notes, "Bake Drums");

            if (clip != nullptr) {
                bool coloursOk = true;

                for (auto* note : clip->getSequence().getNotes())
                    if (note == nullptr || note->getColour() != 0)
                        coloursOk = false;

                ok = ! generated.notes.empty()
                     && clip->getMidiChannel().getChannelNumber() == 10
                     && clip->getSequence().getNumNotes()
                            == static_cast<int>(generated.notes.size())
                     && coloursOk;
            }
        }

        check("A6-16 composed drum grid notes use channel 10 and colour 0", ok);
    }

    // A6-17: updating a recipe from 8 to 16 steps doubles the clip length in the same undo step.
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& um = edit.getUndoManager();
        auto* track = testSession.getProjectController().addMidiTrack("Compose Resize Update");
        bool ok = false;

        if (track != nullptr) {
            const auto args8 = makeDrumGridArgs("x.x.x.x.");
            const auto gen8 = ComposeEngine::generate("drumGrid", args8);
            auto* clip = ComposeEngine::bakeClip(*track, 0.0, gen8.lengthBeats,
                                                 "Recipe Drums", gen8.notes, "Bake Drums");

            if (clip != nullptr) {
                ComposeEngine::setRecipe(*clip, "drumGrid", args8, gen8.notes, &um);
                const double beforeBeats = clipLengthInBeats(edit, *clip);

                auto patch = makeObject();
                auto kick16 = makeObject();
                setProp(kick16, "instrument", "kick");
                setProp(kick16, "grid", "x.x.x.x.x.x.x.x.");
                juce::Array<juce::var> lines16;
                lines16.add(kick16);
                setProp(patch, "lines", juce::var(lines16));

                juce::String error;
                const bool updated = ComposeEngine::updateRecipe(*clip, patch, false, error);
                const double afterBeats = clipLengthInBeats(edit, *clip);
                const int noteCount = clip->getSequence().getNumNotes();

                um.undo();
                const double undoneBeats = clipLengthInBeats(edit, *clip);
                um.redo();
                const double redoneBeats = clipLengthInBeats(edit, *clip);

                ok = nearly(beforeBeats, 2.0) && updated && error.isEmpty()
                     && nearly(afterBeats, 4.0) && noteCount == 8
                     && nearly(undoneBeats, 2.0) && nearly(redoneBeats, 4.0);
            }
        }

        check("A6-17 updateRecipe resizes the clip to the new generated length", ok);
    }

    // A6-17: regenerating from the recipe resizes an oversized clip to the generated length.
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto& um = edit.getUndoManager();
        auto* track = testSession.getProjectController().addMidiTrack("Compose Resize Regenerate");
        bool ok = false;

        if (track != nullptr) {
            const auto args8 = makeDrumGridArgs("x.x.x.x.");
            const auto gen8 = ComposeEngine::generate("drumGrid", args8);
            auto* clip = ComposeEngine::bakeClip(*track, 0.0, 8.0, "Regen Drums",
                                                 gen8.notes, "Bake Drums");

            if (clip != nullptr) {
                ComposeEngine::setRecipe(*clip, "drumGrid", args8, gen8.notes, &um);
                const bool regenerated = ComposeEngine::regenerateFromRecipe(*clip);

                ok = regenerated && nearly(clipLengthInBeats(edit, *clip), 2.0)
                     && clip->getSequence().getNumNotes() == 4;
            }
        }

        check("A6-17 regenerateFromRecipe resizes the clip to the generated length", ok);
    }

    // A6-18: single-token keys with accidentals parse as minor when the suffix says minor.
    {
        const auto isKey = [] (const char* text, int rootPc, ComposeEngine::Scale scale) {
            const auto key = ComposeEngine::parseKey(text);
            return key.has_value() && key->rootPc == rootPc && key->scale == scale;
        };

        const bool ok = isKey("C#m", 1, ComposeEngine::Scale::naturalMinor)
                        && isKey("Bbm", 10, ComposeEngine::Scale::naturalMinor)
                        && isKey("F#min", 6, ComposeEngine::Scale::naturalMinor)
                        && isKey("Ebm", 3, ComposeEngine::Scale::naturalMinor)
                        && isKey("Bb", 10, ComposeEngine::Scale::major)
                        && isKey("F#", 6, ComposeEngine::Scale::major);

        check("A6-18 single-token minor keys with accidentals parse as minor", ok);
    }

    // A6-11: a left-trimmed looped clip reports notes at the bars where they sound.
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto* track = testSession.getProjectController().addMidiTrack("Lint Loop Keys");
        bool ok = false;

        if (track != nullptr) {
            const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(12.0));
            auto clip = track->insertMIDIClip("Loop", { startTime, endTime }, nullptr);

            if (clip != nullptr) {
                const auto offset = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(1.0))
                                    - edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
                clip->setOffset(offset);
                clip->setLoopRangeBeats({ te::BeatPosition::fromBeats(0.0),
                                          te::BeatPosition::fromBeats(2.0) });
                clip->getSequence().addNote(61, te::BeatPosition::fromBeats(1.0),
                                            te::BeatDuration::fromBeats(0.5), 100, 0, nullptr);

                LintOptions options;
                options.key = juce::String("C major");
                const auto report = lintScore(edit, options);

                const std::vector<std::pair<double, double>> expected {
                    { 2.0, 1.0 }, { 2.0, 3.0 }, { 3.0, 1.0 }, { 3.0, 3.0 }
                };

                int outOfKeyCount = 0;
                bool positionsOk = true;

                for (const auto& finding : report.findings) {
                    if (finding.ruleId != "outOfKey")
                        continue;

                    if (outOfKeyCount >= static_cast<int>(expected.size())) {
                        positionsOk = false;
                        break;
                    }

                    positionsOk = positionsOk
                                  && nearly(finding.bar, expected[static_cast<std::size_t>(outOfKeyCount)].first)
                                  && nearly(finding.beat, expected[static_cast<std::size_t>(outOfKeyCount)].second);
                    ++outOfKeyCount;
                }

                ok = outOfKeyCount == static_cast<int>(expected.size()) && positionsOk;
            }
        }

        check("A6-11 left-trimmed looped clip lints notes at their heard bars", ok);
    }

    // A6-15: muted MIDI notes are skipped by the score linter.
    {
        AudioSession testSession(false);
        auto& edit = testSession.getEdit();
        auto* track = testSession.getProjectController().addMidiTrack("Lint Mute Keys");
        bool ok = false;

        if (track != nullptr) {
            const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            auto clip = track->insertMIDIClip("Line", { startTime, endTime }, nullptr);

            if (clip != nullptr) {
                auto* note = clip->getSequence().addNote(61, te::BeatPosition::fromBeats(1.0),
                                                         te::BeatDuration::fromBeats(0.5),
                                                         100, 0, nullptr);

                LintOptions options;
                options.key = juce::String("C major");

                const auto audible = lintScore(edit, options);
                bool unmutedReported = false;

                for (const auto& finding : audible.findings)
                    if (finding.ruleId == "outOfKey")
                        unmutedReported = true;

                if (note != nullptr)
                    note->setMute(true, nullptr);

                const auto muted = lintScore(edit, options);
                bool mutedReported = false;

                for (const auto& finding : muted.findings)
                    if (finding.ruleId == "outOfKey")
                        mutedReported = true;

                ok = note != nullptr && unmutedReported && ! mutedReported;
            }
        }

        check("A6-15 Score linter ignores muted MIDI notes", ok);
    }
}

} // namespace kantus::tests
