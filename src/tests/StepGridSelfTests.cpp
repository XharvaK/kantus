#include "tests/StepGridSelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/PatternKit.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/commands/CommandSchemaHelpers.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"
#include "ui/NoteNames.h"
#include "ui/PatternEditor.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <algorithm>
#include <set>

namespace te = tracktion;

namespace kantus::tests {

namespace {

using commands::makeObject;
using commands::setProp;

juce::MouseEvent mouseAt(juce::Component& target, juce::Point<int> position, juce::Point<int> down, juce::ModifierKeys mods = {})
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), position.toFloat(), mods, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                            &target, &target, now, down.toFloat(), now, 1, false);
}

te::AudioTrack* addInstrument(AudioSession& session, const juce::String& name, int preset)
{
    auto* track = session.getProjectController().addMidiTrack(name);
    auto plugin = session.getPluginHostManager().insertBuiltInOnTrack(*track, StarterInstrumentPlugin::xmlTypeName, 0);
    dynamic_cast<StarterInstrumentPlugin&>(*plugin).setPreset(preset);
    return track;
}

int stepsOn(const PatternRegion::Pattern& pattern)
{
    int count = 0;
    for (const auto& row : pattern.rows)
        for (const auto& step : row.steps)
            count += step.enabled ? 1 : 0;
    return count;
}

int rowOf(const PatternRegion::Pattern& pattern, int note)
{
    for (int r = 0; r < PatternRegion::kRowCount; ++r)
        if (pattern.rows[static_cast<std::size_t>(r)].note == note)
            return r;
    return -1;
}

} // namespace

void runStepGridSelfTests(const std::function<void(const juce::String&, bool)>& check)
{
    const auto report = [&check](const juce::String& name, bool ok) { check("step grid: " + name, ok); };

    AudioSession session(false);
    auto& edit = session.getEdit();
    auto& undoManager = edit.getUndoManager();
    auto* drums = addInstrument(session, "Drums", 3);
    auto* piano = addInstrument(session, "Piano", 0);

    // ===== What the rows are =====
    report("a drum kit is known as one, a piano is not", PatternKit::playsDrums(*drums) && ! PatternKit::playsDrums(*piano));
    report("a drum track names its notes, a piano has note names",
           PatternKit::nameOf(drums, 36) == "Kick" && PatternKit::nameOf(piano, 60) == note_names::forMidiNote(60));

    const auto kit = PatternKit::drumRows(drums);
    {
        std::set<int> notes;
        bool named = true;
        for (const auto& row : kit.rows)
            if (row.note >= 0) {
                named = named && notes.insert(row.note).second && PatternKit::nameOf(drums, row.note).isNotEmpty();
            }
        report("drum rows start with the kick and never repeat a sound", kit.rows[0].note == 36 && notes.size() >= 8 && named);
    }

    {
        bool allBack = true, inKey = true;
        for (int pc = 0; pc < 12; ++pc)
            for (int scale = 0; scale < static_cast<int>(PatternKit::scales().size()); ++scale) {
                const PatternKit::Key key { pc, scale };
                const auto rows = PatternKit::keyRows(key);
                allBack = allBack && PatternKit::keyOfRows(rows) == key;
                for (std::size_t r = 1; r < rows.rows.size(); ++r)
                    inKey = inKey && rows.rows[r - 1].note > rows.rows[r].note;
            }
        report("the rows of every key are read back as that key", allBack);
        report("the highest note is on top", inKey);
        const auto major = PatternKit::keyRows({ 0, 0 });
        report("C major starts an octave below middle C", major.rows[15].note == 48 && major.rows[14].note == 50 && major.rows[8].note == 60);

        auto moved = major;
        moved.rows[15].steps[4].enabled = true;
        bool near = true;
        for (int pc = 0; pc < 12; ++pc) {
            auto next = moved;
            PatternKit::changeKey(next, { pc, 1 });
            near = near && next.rows[15].steps[4].enabled && std::abs(next.rows[15].note - 48) <= 6 && next.rows[15].note % 12 == pc;
        }
        report("another key moves the rows a little and keeps the steps", near);
    }

    {
        AudioSession other(false);
        report("an empty song is in C major", PatternKit::keyOf(other.getEdit()) == PatternKit::Key {});
        for (int i = 0; const auto* name : { "Am", "Dm", "E", "Am" })
            ChordController::addChord(other.getEdit(), name, 4.0 * i++, 4.0);
        const auto key = PatternKit::keyOf(other.getEdit());
        report("the chords say the key", key.rootPc == 9 && juce::String(PatternKit::scales()[static_cast<std::size_t>(key.scale)].name).containsIgnoreCase("minor"));
    }

    // ===== Beats =====
    {
        juce::StringArray wrong;
        for (const auto& beat : PatternKit::beats()) {
            auto pattern = kit;
            const bool applied = PatternKit::applyBeat(pattern, beat.id, drums);
            const int kick = rowOf(pattern, 36);
            const int parts = static_cast<int>(std::count_if(pattern.rows.begin(), pattern.rows.end(), [](const auto& row) {
                return std::any_of(row.steps.begin(), row.steps.end(), [](const auto& step) { return step.enabled; });
            }));
            const bool keepsRows = std::equal(pattern.rows.begin(), pattern.rows.end(), kit.rows.begin(), [](const auto& a, const auto& b) { return a.note == b.note && a.length == b.length; });
            if (! applied || kick < 0 || ! pattern.rows[static_cast<std::size_t>(kick)].steps[0].enabled || parts < 3 || ! keepsRows)
                wrong.add(beat.name);
        }
        report("every beat has a kick on one and three parts" + (wrong.isEmpty() ? juce::String() : ": " + wrong.joinIntoString(", ")), wrong.isEmpty());

        // A kit without a clap or an open hat still gets the part, on the sound nearest to it.
        auto small = kit;
        for (auto& row : small.rows)
            if (row.note != 36 && row.note != 38 && row.note != 42)
                row.note = PatternRegion::kUnusedRow;
        PatternKit::applyBeat(small, "trap", drums);
        report("a missing clap is played on the snare", small.rows[static_cast<std::size_t>(rowOf(small, 38))].steps[8].enabled);

        auto old = PatternRegion::defaultPattern();
        PatternKit::applyBeat(old, "rock", drums);
        report("a pattern from before gets drum rows with its first beat", rowOf(old, 36) == 0 && old.rows[0].steps[0].enabled);
        report("an unknown beat changes nothing", ! PatternKit::applyBeat(old, "polka", drums) && old.rows[0].steps[0].enabled);
    }

    // ===== Length =====
    {
        auto pattern = kit;
        PatternKit::applyBeat(pattern, "rock", drums);
        const int one = stepsOn(pattern);
        pattern.rows[5].length = 12;
        PatternKit::setBars(pattern, 2, 4.0);
        report("two bars start with the same bar twice",
               PatternKit::barsOf(pattern, 4.0) == 2 && stepsOn(pattern) == 2 * one && pattern.rows[0].steps[16] == pattern.rows[0].steps[0]);
        report("a row with a length of its own keeps it", pattern.rows[5].length == 12);
        PatternKit::setBars(pattern, 1, 4.0);
        report("back to one bar", PatternKit::barsOf(pattern, 4.0) == 1 && stepsOn(pattern) == one);
        PatternKit::setBars(pattern, 1, 3.0);
        report("a bar of 3/4 has twelve steps", pattern.rows[0].length == 12);
    }

    // ===== Old songs, and steps as text =====
    {
        auto tree = PatternRegion::toValueTree(PatternRegion::defaultPattern());
        for (auto row : tree)
            row.removeProperty("note", nullptr);
        const auto old = PatternRegion::fromValueTree(tree);
        report("rows from before had notes of their own play what they did", old.rows[0].note == 60 && old.rows[15].note == 75);

        PatternRegion::Row row;
        report("steps are read from text and written back",
               PatternKit::setSteps(row, "X..x | o.r.") && PatternKit::stepsOf(row) == "X..xo.r." && row.length == 8 && row.steps[6].ratchet == 3);
        report("other letters are refused", ! PatternKit::setSteps(row, "x..q") && row.length == 8);
        report("drums have their everyday names", PatternKit::noteOfDrum("kick") == 36 && PatternKit::noteOfDrum("Closed-Hat") == 42
                                                      && PatternKit::noteOfDrum("hi hat") == 42 && PatternKit::noteOfDrum("trumpet") == -1);
    }

    // ===== Commands =====
    CommandService service(session);
    const auto trackCount = [&] { return te::getAudioTracks(edit).size(); };
    const auto undoSteps = [&] { return undoManager.getUndoDescriptions().size(); };
    juce::String clipId;
    {
        const int tracksBefore = trackCount(), undoBefore = undoSteps();
        auto args = makeObject();
        setProp(args, "beat", "house");
        const auto made = service.execute("kantus.pattern.create", args, "grid-1");
        clipId = made.readback["clipId"].toString();
        auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, te::EditItemID::fromString(clipId)));
        auto* track = clip != nullptr ? dynamic_cast<te::AudioTrack*>(clip->getTrack()) : nullptr;
        report("a beat without a track gets a drum kit",
               trackCount() == tracksBefore + 1 && track != nullptr && PatternKit::playsDrums(*track) && track->getName().isNotEmpty());
        report("it is four bars of notes the kit has", clip != nullptr && juce::approximatelyEqual(clip->getLengthInBeats().inBeats(), 16.0)
                                                           && clip->getSequence().getNumNotes() > 40);
        report("track, sound and region are one undo step", undoSteps() == undoBefore + 1);
        undoManager.undo();
        report("undo takes all of it back", trackCount() == tracksBefore);
        undoManager.redo();

        auto bad = makeObject();
        auto row = makeObject();
        setProp(row, "drum", "trumpet");
        setProp(row, "steps", "x...");
        setProp(bad, "rows", juce::Array<juce::var> { row });
        const int before = trackCount();
        const auto refused = service.execute("kantus.pattern.create", bad, "grid-2");
        report("an unknown drum is refused before anything changes", refused.status != "applied_verified" && trackCount() == before);
    }

    {
        auto args = makeObject();
        setProp(args, "clipId", clipId);
        setProp(args, "clear", true);
        setProp(args, "bars", 2);
        auto row = makeObject();
        setProp(row, "drum", "snare");
        setProp(row, "steps", "....X.......X..x");
        setProp(args, "rows", juce::Array<juce::var> { row });
        const int before = undoSteps();
        const auto set = service.execute("kantus.pattern.set", args, "grid-3");
        auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, te::EditItemID::fromString(clipId)));
        const auto pattern = PatternRegion::patternOf(*clip);
        report("many steps are one command and one undo step", set.status == "applied_verified" && undoSteps() == before + 1
                                                                    && stepsOn(*pattern) == 3 && clip->getSequence().getNumNotes() == 12);
        const auto* rows = set.readback["rows"].getArray();
        report("the answer says what every row is", rows != nullptr && std::any_of(rows->begin(), rows->end(), [](const juce::var& entry) {
                   return entry["name"].toString().isNotEmpty() && entry["steps"].toString() == "....X.......X..x";
               }));

        // Longer and shorter regions.
        auto trim = makeObject();
        setProp(trim, "clipId", clipId);
        setProp(trim, "lengthBeats", 24.0);
        service.execute("clip.trim", trim, "grid-4");
        report("a longer region is filled", clip->getSequence().getNumNotes() == 18);
        clip->getSequence().addNote(60, te::BeatPosition::fromBeats(1.0), te::BeatDuration::fromBeats(1.0), 90, 0, &undoManager);
        setProp(trim, "lengthBeats", 32.0);
        service.execute("clip.trim", trim, "grid-5");
        report("notes that were changed by hand stay", clip->getSequence().getNumNotes() == 19);
    }

    // ===== The grid =====
    NormaLookAndFeel laf;
    {
        StepSequencerView view(laf);
        view.setSize(960, 480);
        view.setPattern(kit);
        int edits = 0;
        juce::String lastName;
        view.onPatternEdited = [&](const PatternRegion::Pattern&, const juce::String& name) { ++edits; lastName = name; };
        int heard = -1;
        view.onHear = [&heard](int note, int) { heard = note; };

        const auto at = [&view](int row, int step) { return view.getStepBoundsForTest(row, step).getCentre(); };
        const auto stroke = [&](juce::Point<int> from, juce::Point<int> to, juce::ModifierKeys mods = {}) {
            view.mouseDown(mouseAt(view, from, from, mods));
            view.mouseDrag(mouseAt(view, to, from, mods));
            view.mouseUp(mouseAt(view, to, from, mods));
        };

        stroke(at(0, 0), at(0, 0));
        report("a click turns a step on and plays it", view.getPattern().rows[0].steps[0].enabled && edits == 1 && heard == 36);
        stroke(at(1, 0), at(1, 7));
        report("a fast drag paints every step on its way, as one change", stepsOn(view.getPattern()) == 9 && edits == 2 && lastName == "Add Steps");
        stroke(at(1, 2), at(1, 5));
        report("a drag that starts on a note takes notes away", stepsOn(view.getPattern()) == 5 && edits == 3 && lastName == "Remove Steps");
        stroke(at(0, 0), at(0, 0).translated(0, -20), juce::ModifierKeys::shiftModifier);
        report("Shift and drag makes it louder", view.getPattern().rows[0].steps[0].velocity == 106 && edits == 4);
        stroke(at(0, 3), at(0, 3), juce::ModifierKeys::shiftModifier);
        report("a Shift-click on an empty step turns it on", view.getPattern().rows[0].steps[3].enabled && edits == 5);

        heard = -1;
        const auto name = view.getRowNameBoundsForTest(3).getCentre();
        stroke(name, name);
        report("a click on a name plays it", heard == kit.rows[3].note && edits == 5);

        view.setSelectedCell(0, 15);
        view.keyPressed(juce::KeyPress(juce::KeyPress::rightKey));
        report("the arrow keys go round", view.getSelectedStep() == 0);
        view.keyPressed(juce::KeyPress(juce::KeyPress::downKey));
        view.keyPressed(juce::KeyPress(juce::KeyPress::rightKey));
        view.keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
        report("Delete clears the chosen step", view.getSelectedRow() == 1 && ! view.getPattern().rows[1].steps[1].enabled && edits == 6);
        view.keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
        report("Return turns it on", view.getPattern().rows[1].steps[1].enabled && edits == 7);

        // A short row shows its repeats, and a click there changes the step they repeat.
        auto pattern = kit;
        pattern.rows[2].length = 6;
        view.setPattern(pattern);
        const auto sixth = view.getStepBoundsForTest(2, 5);
        const juce::Point<int> repeat(sixth.getRight() + sixth.getWidth() / 2, sixth.getCentreY());
        stroke(repeat, repeat);
        report("a click on a repeat changes the step it repeats", view.getPattern().rows[2].steps[0].enabled && stepsOn(view.getPattern()) == 1);

        // Rows with other speeds line up with the beats.
        pattern.rows[3].rate = "1/8";
        pattern.rows[3].length = 8;
        view.setPattern(pattern);
        report("a step of an eighth is as wide as two sixteenths",
               std::abs(view.getStepBoundsForTest(3, 2).getX() - view.getStepBoundsForTest(0, 4).getX()) <= 1);
        PatternKit::setBars(pattern, 2, 4.0);
        view.setPattern(pattern);
        report("two bars fit in the same space", juce::approximatelyEqual(view.getShownBeats(), 8.0) && view.getStepBoundsForTest(0, 31).getRight() <= view.getWidth());
    }

    // ===== The window =====
    {
        auto* clip = PatternRegion::createClip(edit, *drums, 0.0, 16.0, "Pattern", PatternKit::drumRows(drums));
        auto* next = PatternRegion::createClip(edit, *drums, 24.0, 16.0, "Next", PatternKit::drumRows(drums));
        PatternEditor window(session, laf, clip->itemID.toString());
        int changes = 0;
        window.onSongChanged = [&changes] { ++changes; };

        window.startBeat("rock");
        const int rock = stepsOn(*PatternRegion::patternOf(*clip));
        report("a beat goes into the song", rock > 10 && changes == 1 && undoManager.getUndoDescription() == "Rock Beat");
        window.setBars(4);
        report("four bars", PatternKit::barsOf(*PatternRegion::patternOf(*clip), 4.0) == 4 && stepsOn(*PatternRegion::patternOf(*clip)) == 4 * rock);
        undoManager.undo();
        report("after Undo the window shows the song again", window.refresh() && stepsOn(window.getGrid().getPattern()) == rock);
        window.clearSteps();
        report("Clear is one undo step", stepsOn(*PatternRegion::patternOf(*clip)) == 0 && undoManager.getUndoDescription() == "Clear Pattern");

        juce::StringArray items;
        const auto menu = window.makeRowMenu(0);
        for (juce::PopupMenu::MenuItemIterator it(menu); it.next();)
            items.add(it.getItem().text);
        report("a row has its own menu", items.contains("Fill Every 2nd Step") && items.contains("Sound") && items.contains("Starts Again After"));

        PatternKit::makeRoom(*clip, 64.0);
        report("a region grows up to the next one", juce::approximatelyEqual(clip->getEndBeat().inBeats(), 24.0) && next->getStartBeat().inBeats() == 24.0);
        clip->removeFromParent();
        report("the window knows when its region is gone", ! window.refresh());
    }

    // ===== Ways in =====
    {
        AudioSession fresh(false);
        MainComponent view(fresh);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        auto& song = fresh.getEdit();
        const auto patterns = [&song] {
            std::vector<te::MidiClip*> found;
            for (auto* track : te::getAudioTracks(song))
                for (auto* clip : track->getClips())
                    if (auto* midi = dynamic_cast<te::MidiClip*>(clip); midi != nullptr && PatternRegion::isPatternClip(*midi))
                        found.push_back(midi);
            return found;
        };

        view.getCommandRegistry().invoke("kantus.pattern.new");
        auto found = patterns();
        report("New Pattern in an empty song brings a drum kit and opens the grid",
               found.size() == 1 && PatternKit::playsDrums(dynamic_cast<te::AudioTrack&>(*found[0]->getTrack())) && view.hasToolWindowForTest("patternEditor"));

        view.getCommandRegistry().invoke("kantus.pattern.new");
        found = patterns();
        report("a second one goes after the first, on the same track",
               found.size() == 2 && found[0]->getTrack() == found[1]->getTrack()
                   && juce::approximatelyEqual(juce::jmax(found[0]->getStartBeat().inBeats(), found[1]->getStartBeat().inBeats()), 16.0));

        // Double-clicks in the timeline.
        auto* arrange = view.getArrangeViewForTest();
        auto* keys = addInstrument(fresh, "Keys", 0);
        const int notesBefore = keys->getClips().size();
        arrange->onNewPatternRequested(*keys, 8.0);
        report("a pattern on a piano has the notes of the key",
               keys->getClips().size() == notesBefore + 1
                   && PatternKit::keyOfRows(*PatternRegion::patternOf(*keys->getClips().getLast())) == PatternKit::Key {});
    }

    // Edit Pattern with nothing selected opens the pattern that can be meant.
    {
        AudioSession fresh(false);
        MainComponent view(fresh);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        auto* keys = addInstrument(fresh, "Keys", 0);
        view.getCommandRegistry().invoke("kantus.pattern.edit");
        report("Edit Pattern without a pattern says how to get one",
               ! view.hasToolWindowForTest("patternEditor") && view.getNoticeTextForTest().contains("New Pattern"));

        const auto drums = PatternKit::drumRows(keys);
        PatternRegion::createClip(fresh.getEdit(), *keys, 4.0, 4.0, "One", drums);
        view.getCommandRegistry().invoke("kantus.pattern.edit");
        report("Edit Pattern opens the only pattern of the song", view.hasToolWindowForTest("patternEditor"));

        // Two on the track, and the playhead in the second. Between them it cannot know which.
        PatternRegion::createClip(fresh.getEdit(), *keys, 12.0, 4.0, "Two", drums);
        for (const auto& [beat, opens] : { std::pair { 13.0, true }, { 9.0, false } }) {
            view.setToolWindowForTest("patternEditor", nullptr);
            fresh.setPositionBeats(beat);
            view.getCommandRegistry().invoke("kantus.pattern.edit");
            report("Edit Pattern with two on the track, playhead at beat " + juce::String(beat, 0) + (opens ? " opens the one there" : " opens none"),
                   view.hasToolWindowForTest("patternEditor") == opens);
        }
    }
}

} // namespace kantus::tests
