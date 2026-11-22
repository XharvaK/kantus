#include "tests/SessionPlayerEditorSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/BassGenerator.h"
#include "engine/GrooveLibrary.h"
#include "engine/PlayerController.h"
#include "engine/ProjectController.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/SessionPlayerEditorView.h"

#include <juce_core/juce_core.h>

#include <cmath>
#include <set>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::var propertyOfVar(const juce::var& object, const char* name)
{
    if (auto* o = object.getDynamicObject())
        return o->getProperty(juce::Identifier(name));
    return {};
}

/** One recipe key as the agents read it (the same getRecipe the editor uses). */
juce::var recipeValue(const te::MidiClip& clip, const char* key)
{
    return propertyOfVar(PlayerController::getRecipe(clip), key);
}

/** A region on a MIDI track with a fixed seed. Bass and keys follow nothing. */
te::MidiClip* insertPlayer(te::AudioTrack& track, const juce::String& type, int seed)
{
    auto params = juce::var(new juce::DynamicObject());
    params.getDynamicObject()->setProperty(juce::Identifier("seed"), seed);
    if (type != "drummer")
        params.getDynamicObject()->setProperty(juce::Identifier("followTrackId"), juce::String());

    PlayerController::InsertOptions options;
    options.type = type;
    options.startBeat = 0.0;
    options.bars = 2;
    options.params = params;
    options.name = type + " editor test";
    options.label = "Insert Session Player Editor Test";
    return PlayerController::insertRegion(track, options);
}

int undoDepth(te::Edit& edit)
{
    return static_cast<int>(edit.getUndoManager().getUndoDescriptions().size());
}

/** Every note of the region as pitch and start, so a change to the notes shows up as a difference. */
juce::String notesSnapshot(te::MidiClip& clip)
{
    juce::String text;
    auto& sequence = clip.getSequence();
    for (int i = 0; i < sequence.getNumNotes(); ++i)
        if (auto* note = sequence.getNote(i))
            text += juce::String(note->getNoteNumber()) + "@" + juce::String(note->getStartBeat().inBeats(), 4) + ";";
    return text;
}

int drummerPersonaCount()
{
    const auto styles = PlayerController::describeStyles("drummer");
    if (auto* personas = propertyOfVar(styles, "personas").getArray())
        return personas->size();
    return 0;
}

} // namespace

void runSessionPlayerEditorSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& projects = session.getProjectController();

    // Each editor test adds undo transactions. Start from an empty stack and clear it again at
    // the end, as the other Session Player suites do.
    edit.getUndoManager().clearUndoHistory();

    std::set<juce::String> tracksAtStart;
    for (auto* track : te::getAllTracks(edit))
        tracksAtStart.insert(track->itemID.toString());

    NormaLookAndFeel laf;

    // 1. A bass editor reads its style list and controls from the recipe.
    {
        auto* track = projects.addMidiTrack("Editor Bass Recipe");
        auto* clip = track != nullptr ? insertPlayer(*track, "bass", 11) : nullptr;
        bool ok = false;
        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            ok = view.getPlayerType() == "bass"
                 && view.getStyleCount() == 12
                 && view.getControlCount() >= 17
                 && view.getDrummerChoiceCount() == 0;
        }
        check("PlayerEditor_BassBuildsFromRecipe", ok);
    }

    // 2. One drag of the XY pad is one undo step and regenerates the notes.
    {
        auto* track = projects.addMidiTrack("Editor Bass XY");
        auto* clip = track != nullptr ? insertPlayer(*track, "bass", 12) : nullptr;
        bool ok = false;
        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            const int undoBefore = undoDepth(edit);
            const auto hashBefore = recipeValue(*clip, "lastEventsHash").toString();

            view.setXYForTest(0.9, 0.2);

            const bool complexityOk = std::abs(static_cast<double>(recipeValue(*clip, "complexity")) - 0.9) < 1e-6;
            const bool intensityOk = std::abs(static_cast<double>(recipeValue(*clip, "intensity")) - 0.2) < 1e-6;
            const bool oneStep = undoDepth(edit) == undoBefore + 1;
            const bool regenerated = recipeValue(*clip, "lastEventsHash").toString() != hashBefore;
            ok = complexityOk && intensityOk && oneStep && regenerated;
        }
        check("PlayerEditor_XYPadIsOneUndoStep", ok);
    }

    // 3. Picking a new style resets the style keys to that style's defaults, even after a knob moved.
    {
        auto* track = projects.addMidiTrack("Editor Bass Style");
        auto* clip = track != nullptr ? insertPlayer(*track, "bass", 13) : nullptr;
        bool ok = false;
        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            const auto current = recipeValue(*clip, "style").toString();
            juce::String next;
            for (const auto& id : BassGenerator::styleIds())
                if (id != current) {
                    next = id;
                    break;
                }

            view.setControlForTest("melody", juce::var(0.95));
            const bool picked = next.isNotEmpty() && view.setStyleForTest(next);
            const auto melody = static_cast<double>(recipeValue(*clip, "melody"));
            const auto expected = BassGenerator::defaultsForStyle(next).melody;
            ok = picked
                 && recipeValue(*clip, "style").toString() == next
                 && std::abs(melody - expected) < 1e-6;
        }
        check("PlayerEditor_StyleChangeResetsStyleKeys", ok);
    }

    // 4. The keys controls land in the recipe with their own types.
    {
        auto* track = projects.addMidiTrack("Editor Keys Controls");
        auto* clip = track != nullptr ? insertPlayer(*track, "keys", 14) : nullptr;
        bool ok = false;
        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            const bool controlsFound = view.setControlForTest("leftVoicing", juce::var("shell"))
                                       && view.setControlForTest("sustainPedal", juce::var(0))
                                       && view.setControlForTest("rightVoices", juce::var(3));
            ok = view.getStyleCount() == 11
                 && controlsFound
                 && recipeValue(*clip, "leftVoicing").toString() == "shell"
                 && static_cast<int>(recipeValue(*clip, "sustainPedal")) == 0
                 && static_cast<int>(recipeValue(*clip, "rightVoices")) == 3;
        }
        check("PlayerEditor_KeysControls", ok);
    }

    // 5. The Drummer editor lists its styles, and its persona box when the groove library is loaded.
    {
        auto* track = projects.addMidiTrack("Editor Drummer Styles");
        auto* clip = track != nullptr ? insertPlayer(*track, "drummer", 15) : nullptr;
        bool ok = false;
        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            const int expectedChoices = GrooveLibrary::shared().isLoaded() ? drummerPersonaCount() + 1 : 1;
            ok = view.getStyleCount() == 16
                 && view.getDrummerChoiceCount() == expectedChoices;
        }
        check("PlayerEditor_DrummerStylesAndPersonas", ok);
    }

    // 6. Convert to MIDI locks the editor, and a control moved afterwards changes no notes.
    {
        auto* track = projects.addMidiTrack("Editor Bass Convert");
        auto* clip = track != nullptr ? insertPlayer(*track, "bass", 16) : nullptr;
        bool ok = false;
        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            view.convertForTest();
            const bool plain = ! PlayerController::isPlayerRegion(*clip) && ! view.isEditable();
            const auto before = notesSnapshot(*clip);
            view.setControlForTest("melody", juce::var(0.1));
            const bool unchanged = notesSnapshot(*clip) == before;
            ok = plain && unchanged;
        }
        check("PlayerEditor_ConvertLocksControls", ok);
    }

    // 7. The menu command opens the editor for a bass region as well as a drummer.
    {
        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        view.getCommandRegistry().invoke("kantus.player.insertBass");
        view.clearDialogRequests();
        const bool invoked = view.getCommandRegistry().invoke("kantus.player.edit");
        check("PlayerEditor_MenuOpensForAnyPlayer",
              invoked && view.hasDialogRequest("sessionPlayerEditor"));
    }

    // Audit32 1.5: the editor resolves its region by ID, so a deleted or undone region is safe.
    {
        auto* track = projects.addMidiTrack("Editor Dangling");
        auto* clip = track != nullptr ? insertPlayer(*track, "bass", 31) : nullptr;
        bool deletedOk = false;

        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            clip->removeFromParent();
            view.refreshFromClip();
            deletedOk = ! view.hasClip() && ! view.isEditable();
        }

        check("Audit32 1.5 editor reports no clip after its region is deleted", deletedOk);

        auto* undoTrack = projects.addMidiTrack("Editor Undo Clip");
        auto* undoTarget = undoTrack != nullptr ? insertPlayer(*undoTrack, "bass", 32) : nullptr;
        bool undoOk = false;

        if (undoTarget != nullptr) {
            SessionPlayerEditorView view(session, *undoTarget, laf);
            edit.getUndoManager().undo();
            view.refreshFromClip();
            undoOk = ! view.hasClip();
        }

        check("Audit32 1.5 editor reports no clip after its region is undone", undoOk);
    }

    // Audit32 1.5: cancelling Edit work drops the player editor window.
    {
        MainComponent view(session);
        view.setPlayerEditorWindowForTest(std::make_unique<juce::DialogWindow>(
            "Player Editor Probe", juce::Colours::black, true, false));
        const bool opened = view.hasPlayerEditorWindowForTest();
        view.cancelAndWaitForEditWorkForTest();
        check("Audit32 1.5 cancelAndWaitForEditWork drops the player editor window",
              opened && ! view.hasPlayerEditorWindowForTest());
    }

    // Leave the shared session as this suite found it.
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
            edit.deleteTrack(track);
        for (auto it = folders.rbegin(); it != folders.rend(); ++it)
            edit.deleteTrack(*it);
    }

    edit.getUndoManager().clearUndoHistory();
}

} // namespace kantus::tests
