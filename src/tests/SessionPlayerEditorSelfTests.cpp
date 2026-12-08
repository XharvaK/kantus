#include "tests/SessionPlayerEditorSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/BassGenerator.h"
#include "engine/GrooveLibrary.h"
#include "engine/PatchLibrary.h"
#include "engine/PlayerController.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/UndoScope.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/TextFit.h"
#include "ui/views/SessionPlayerEditorView.h"

#include <juce_core/juce_core.h>

#include <cmath>
#include <algorithm>
#include <set>
#include <vector>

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

bool recipeHasKey(const te::MidiClip& clip, const juce::String& key)
{
    const auto recipe = PlayerController::getRecipe(clip);
    return recipe.getDynamicObject() != nullptr && recipe.getDynamicObject()->hasProperty(juce::Identifier(key));
}

// W5b: a view shows its named key controls, and each control writes a recipe key that the region stores.
bool hasNamedControls(const juce::StringArray& shown, std::initializer_list<const char*> named)
{
    for (const auto* key : named)
        if (! shown.contains(key))
            return false;
    return true;
}

bool everyControlStored(const juce::StringArray& shown, const te::MidiClip& clip)
{
    for (const auto& key : shown)
        if (! recipeHasKey(clip, key))
            return false;
    return ! shown.isEmpty();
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

/** The first label under parent whose text matches exactly, at any depth. */
juce::Label* findLabel(juce::Component& parent, const juce::String& text)
{
    for (auto* child : parent.getChildren()) {
        if (auto* label = dynamic_cast<juce::Label*>(child))
            if (label->getText() == text)
                return label;

        if (auto* nested = findLabel(*child, text))
            return nested;
    }
    return nullptr;
}

/** The first component with an ID, at any depth. */
juce::Component* findComponentById(juce::Component& parent, const juce::String& id)
{
    for (auto* child : parent.getChildren()) {
        if (child->getComponentID() == id)
            return child;
        if (auto* nested = findComponentById(*child, id))
            return nested;
    }
    return nullptr;
}

/** How many components carry an ID starting with prefix, at any depth. */
int countComponentsWithPrefix(juce::Component& parent, const juce::String& prefix)
{
    int count = 0;
    for (auto* child : parent.getChildren()) {
        if (child->getComponentID().startsWith(prefix))
            ++count;
        count += countComponentsWithPrefix(*child, prefix);
    }
    return count;
}

bool clickComponent(juce::Component& parent, const juce::String& id)
{
    if (auto* button = dynamic_cast<juce::Button*>(findComponentById(parent, id))) {
        button->triggerClick();
        return true;
    }
    return false;
}

void pumpMessages(int milliseconds)
{
    if (auto* manager = juce::MessageManager::getInstance())
        manager->runDispatchLoopUntil(milliseconds);
}

/** The recipe's takeSeeds as numbers. */
std::vector<int> takeSeedsOf(const te::MidiClip& clip)
{
    std::vector<int> seeds;
    for (const auto& token : juce::StringArray::fromTokens(recipeValue(clip, "takeSeeds").toString(), ",", ""))
        if (token.trim().isNotEmpty())
            seeds.push_back(token.trim().getIntValue());
    return seeds;
}

/** True when the label draws all of its text on one line at full size, in the font the
    LookAndFeel actually paints with. */
bool labelTextFits(juce::Label* label)
{
    if (label == nullptr)
        return false;

    const auto border = label->getBorderSize();
    const auto textWidth = static_cast<float>(label->getWidth() - border.getLeftAndRight());
    const auto font = label->getLookAndFeel().getLabelFont(*label);

    return text_fit::widthOf(font, label->getText()) <= textWidth;
}

/** W1-SND: the curated patch each style plays on. Every style id a player accepts
    must name a .kpatch that ships under resources/patches, and the category picks a
    listener would notice first must hold. */
void checkCuratedPatchMap(const CheckFn& check)
{
    juce::StringArray curated;
    for (const auto& file : PatchLibrary::resourcesRoot().getChildFile ("patches")
                                .findChildFiles (juce::File::findFiles, true, "*.kpatch"))
        curated.add (file.getFileNameWithoutExtension());

    const juce::StringArray types { "drummer", "percussion", "bass", "keys", "guitar", "synth", "strings", "horns" };

    for (const auto& type : types)
        for (const auto& style : PlayerController::knownStyleIds (type))
        {
            const auto patchId = SessionPlayerPatch::curatedPatchIdFor (type, style);
            const bool exists = curated.contains (patchId);

            check ("W1-SND " + type + " style '" + style + "' maps to curated patch '" + patchId + "' which "
                       + (exists ? "exists" : "has no .kpatch under resources/patches"),
                   exists);
            check ("W1-SND " + type + " style '" + style + "' uses non-guitar patch unless guitar (" + patchId + ")",
                   type == "guitar" || ! patchId.startsWith ("gtr."));
        }

    const auto patchFor = [] (const juce::String& type, const juce::String& style) {
        return SessionPlayerPatch::curatedPatchIdFor (type, style);
    };

    {
        const auto patch = patchFor ("keys", "rhodesGroove");
        check ("W1-SND keys rhodesGroove plays an ep.* Rhodes, not a grand piano (" + patch + ")",
               patch.startsWith ("ep."));
    }
    {
        const auto patch = patchFor ("keys", "funkClav");
        check ("W1-SND keys funkClav plays org.funky_clavinet (" + patch + ")",
               patch == "org.funky_clavinet");
    }
    {
        const auto patch = patchFor ("keys", "synthPad");
        check ("W1-SND keys synthPad plays a syn.* pad, not a grand piano (" + patch + ")",
               patch.startsWith ("syn.") && patch.contains ("pad"));
    }
    {
        const auto patch = patchFor ("keys", "modulatedPad");
        check ("W1-SND keys modulatedPad plays a syn.* pad, not a grand piano (" + patch + ")",
               patch.startsWith ("syn.") && patch.contains ("pad"));
    }
    {
        const auto patch = patchFor ("keys", "houseStabs");
        check ("W1-SND keys houseStabs plays an ep.* or syn.* stab sound (" + patch + ")",
               patch.startsWith ("ep.") || patch.startsWith ("syn."));
    }
    {
        const auto patch = patchFor ("keys", "gospelSoul");
        check ("W1-SND keys gospelSoul plays org.gospel_b3_tonewheel (" + patch + ")",
               patch == "org.gospel_b3_tonewheel");
    }
    {
        const auto patch = patchFor ("bass", "synth808");
        check ("W1-SND bass synth808 plays bass.808_sub_glide, not the fingered P-bass (" + patch + ")",
               patch == "bass.808_sub_glide");
    }
    {
        const auto patch = patchFor ("bass", "uprightJazz");
        check ("W1-SND bass uprightJazz plays bass.warm_upright_acoustic (" + patch + ")",
               patch == "bass.warm_upright_acoustic");
    }
    {
        const auto patch = patchFor ("bass", "funkSlap");
        check ("W1-SND bass funkSlap plays a punchy P-bass, not the default fingered P (" + patch + ")",
               patch == "bass.muted_soul_p_bass");
    }
    {
        const auto patch = patchFor ("drummer", "jazz");
        check ("W1-SND drummer jazz plays drum.swirly_brush_kit (" + patch + ")",
               patch == "drum.swirly_brush_kit");
    }
    {
        const auto patch = patchFor ("drummer", "trap");
        check ("W1-SND drummer trap plays edrum.classic_analog_808 (" + patch + ")",
               patch == "edrum.classic_analog_808");
    }

    // Acoustic piano only for the piano styles. Any other Keys style that lands on an ap.* patch
    // is listed here with its reason: latinMontuno (bright pop piano, the Latin piano voice),
    // jazzComp (studio grand, acoustic comping), turkishPop (the generic Keys default).
    const juce::StringArray acousticPianoKeys { "blockChords", "brokenChords", "balladPiano",
                                                "balladArpeggios", "jazzComp", "latinMontuno",
                                                "turkishPop" };

    for (const auto& style : PlayerController::knownStyleIds ("keys"))
    {
        const auto patch = patchFor ("keys", style);
        check ("W1-SND keys style '" + style + "' plays an acoustic ap.* piano only when it is a piano style ("
                   + patch + ")",
               ! patch.startsWith ("ap.") || acousticPianoKeys.contains (style));
    }

    // Turkish styles map cleanly to the generic default patch for each player type.
    check ("W1-SND drummer turkishpop stays on the generic drum default (studio tight kit)",
           patchFor ("drummer", "turkishpop") == "drum.studio_tight_kit_black_pearl");
    check ("W1-SND bass turkishPop stays on the generic bass default (fingered studio P-bass)",
           patchFor ("bass", "turkishPop") == "bass.fingered_studio_p_bass");
    check ("W1-SND keys turkishPop stays on the generic keys default (studio grand)",
           patchFor ("keys", "turkishPop") == "ap.studio_grand");
}

/** Writes a 440 Hz tone WAV and returns the file, for generated SFZ banks. */
juce::File writeN6dTone(const juce::File& folder)
{
    folder.createDirectory();
    const auto wav = folder.getChildFile("tone.wav");

    if (wav.existsAsFile())
        return wav;

    auto output = wav.createOutputStream();

    if (output == nullptr || !output->openedOk())
        return {};

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wavFormat;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(44100.0)
                             .withNumChannels(1)
                             .withBitsPerSample(16);
    auto writer = wavFormat.createWriterFor(stream, options);

    if (writer == nullptr)
        return {};

    juce::AudioBuffer<float> tone(1, 44100);
    for (int i = 0; i < tone.getNumSamples(); ++i)
        tone.setSample(0, i, static_cast<float>(0.5 * std::sin(
            juce::MathConstants<double>::twoPi * 440.0 * static_cast<double>(i) / 44100.0)));

    if (! writer->writeFromAudioSampleBuffer(tone, 0, tone.getNumSamples()))
        return {};

    writer.reset();
    return wav;
}

/** Writes an SFZ file with `text`, for generated banks. */
juce::File writeN6dTextSfz(const juce::File& folder, const juce::String& name, const juce::String& text)
{
    folder.createDirectory();
    const auto sfz = folder.getChildFile(name);
    sfz.replaceWithText(text);
    return sfz;
}

/** The written pitches of one bass region on a track whose starter loads `bank`. */
std::vector<int> bassPitchesOnBank(te::Engine& engine, const juce::File& bank)
{
    std::vector<int> pitches;
    auto edit = te::Edit::createSingleTrackEdit(engine);
    auto* track = te::getAudioTracks(*edit).getFirst();

    if (track == nullptr)
        return pitches;

    auto plugin = edit->getPluginCache().createNewPlugin(StarterInstrumentPlugin::create());
    plugin->initialiseFully();
    auto inserted = track->pluginList.insertPlugin(plugin->state, 0);
    auto* starter = dynamic_cast<StarterInstrumentPlugin*>(inserted.get());

    if (starter == nullptr || ! starter->loadSfzFile(bank))
        return pitches;

    auto* params = new juce::DynamicObject();
    params->setProperty("lowestNote", 23.0);
    params->setProperty("seed", 17);

    PlayerController::InsertOptions options;
    options.type = "bass";
    options.startBeat = 0.0;
    options.bars = 2;
    options.params = juce::var(params);

    if (auto* clip = PlayerController::insertRegion(*track, options))
        for (auto* note : clip->getSequence().getNotes())
            pitches.push_back(note->getNoteNumber());

    return pitches;
}

/** Counts the MIDI FX entries of one type in a parsed patch. */
int pluginsOfTypeInList(const std::vector<PatchFx>& fx, const char* xmlType)
{
    int count = 0;

    for (const auto& entry : fx)
        if (entry.xmlType == juce::String(xmlType))
            ++count;

    return count;
}

/** Counts the plugins of one type on a track. */
int pluginsOfType(const te::AudioTrack& track, const char* xmlType)
{
    int count = 0;

    for (auto* plugin : track.pluginList)
        if (plugin != nullptr && plugin->getPluginType() == juce::String(xmlType))
            ++count;

    return count;
}

/** N6d: a bass bank with keyswitches and sample keys 35 to 84 gets only sounding notes, and a session
    player track drops the note-making MIDI FX of its patch. */
void checkN6dSfzKeysAndSessionFx(AudioSession& session, const CheckFn& check)
{
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("KantusN6dPlayers_" + juce::Uuid().toString());
    const auto tone = writeN6dTone(folder);
    const auto withOffset = tone.existsAsFile()
        ? writeN6dTextSfz(folder, "shape_offset.sfz",
              "<control> note_offset=12\n<global> sw_lokey=27 sw_hikey=31 sw_default=31\n<group>\n"
              "<region> sample=tone.wav lokey=35 hikey=84 pitch_keycenter=35\n")
        : juce::File();
    const auto withoutOffset = tone.existsAsFile()
        ? writeN6dTextSfz(folder, "shape_plain.sfz",
              "<global> sw_lokey=27 sw_hikey=31 sw_default=31\n<group>\n"
              "<region> sample=tone.wav lokey=35 hikey=84 pitch_keycenter=35\n")
        : juce::File();

    // Black And Blue shape with note_offset 12: the written bass sounds on 35 to 84 after the offset,
    // never on keyswitches 27 to 31, and never below sample key 35.
    {
        const auto pitches = withOffset.existsAsFile() ? bassPitchesOnBank(session.getEngine(), withOffset) : std::vector<int>();
        const auto layout = StarterInstrumentPlugin::sfzFileKeyLayout(withOffset);
        int bad = 0;

        for (const int pitch : pitches)
            if (! layout.soundsAt(pitch + layout.noteOffset))
                ++bad;

        check("SfzKeys_BlackAndBlueBassWritesOnlySoundingKeysAfterOffset (notes "
                  + juce::String(static_cast<int>(pitches.size())) + ", not sounding "
                  + juce::String(bad) + ")",
              ! pitches.empty() && bad == 0);
    }

    // The same bank without the offset: 23 to 34 cannot sound, so the written notes fold up to
    // sample keys, and none lands on a keyswitch.
    {
        const auto pitches = withoutOffset.existsAsFile() ? bassPitchesOnBank(session.getEngine(), withoutOffset) : std::vector<int>();
        int bad = 0;

        for (const int pitch : pitches)
            if (pitch < 35 || pitch > 84 || (pitch >= 27 && pitch <= 31))
                ++bad;

        check("SfzKeys_WithoutOffsetEveryWrittenBassNoteLandsOnASampleKey (notes "
                  + juce::String(static_cast<int>(pitches.size())) + ", not sounding "
                  + juce::String(bad) + ")",
              ! pitches.empty() && bad == 0);
    }

    // A session player track loses the arpeggiator and chord trigger its patch carries, and the same
    // patches loaded through the library onto a plain track keep them.
    PatchLibrary lib;
    lib.refresh();
    const auto* arpPatch = lib.findPatch("syn.arp_glass_pluck");
    const auto* chordPatch = lib.findPatch("ep.neo_soul_9th_chord_keys");
    const bool arpInPatch = arpPatch != nullptr && pluginsOfTypeInList(arpPatch->midiFx, "kantusArpeggiator") > 0;
    const bool chordInPatch = chordPatch != nullptr && pluginsOfTypeInList(chordPatch->midiFx, "kantusChordTrigger") > 0;

    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto* track = te::getAudioTracks(*edit).getFirst();
        if (track != nullptr)
            SessionPlayerPatch::apply(*track, "synth", "arpUp", false);
        const int arps = track != nullptr ? pluginsOfType(*track, "kantusArpeggiator") : -1;
        check("SessionFx_ArpGlassPluckDropsArpeggiatorOnSessionTrack (patch has arp "
                  + juce::String(arpInPatch ? "yes" : "no") + ", track arps " + juce::String(arps) + ")",
              arpInPatch && arps == 0);
    }

    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto* track = te::getAudioTracks(*edit).getFirst();
        if (track != nullptr)
            SessionPlayerPatch::apply(*track, "keys", "neoSoulExtended", false);
        const int chords = track != nullptr ? pluginsOfType(*track, "kantusChordTrigger") : -1;
        check("SessionFx_NeoSoulChordKeysDropsChordTriggerOnSessionTrack (patch has chord trigger "
                  + juce::String(chordInPatch ? "yes" : "no") + ", track chord triggers "
                  + juce::String(chords) + ")",
              chordInPatch && chords == 0);
    }

    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto* track = te::getAudioTracks(*edit).getFirst();
        const bool loaded = track != nullptr && arpPatch != nullptr
                            && lib.loadPatchInto(*edit, *track, *arpPatch, nullptr, false, true);
        const int arps = loaded ? pluginsOfType(*track, "kantusArpeggiator") : -1;
        check("SessionFx_ArpGlassPluckKeepsArpeggiatorThroughPatchLibrary (arps " + juce::String(arps) + ")",
              loaded && arps == 1);
    }

    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        auto* track = te::getAudioTracks(*edit).getFirst();
        const bool loaded = track != nullptr && chordPatch != nullptr
                            && lib.loadPatchInto(*edit, *track, *chordPatch, nullptr, false, true);
        const int chords = loaded ? pluginsOfType(*track, "kantusChordTrigger") : -1;
        check("SessionFx_NeoSoulChordKeysKeepsChordTriggerThroughPatchLibrary (chord triggers "
                  + juce::String(chords) + ")",
              loaded && chords == 1);
    }

    folder.deleteRecursively();
}

} // namespace

void runSessionPlayerEditorSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& projects = session.getProjectController();

    checkCuratedPatchMap (check);
    checkN6dSfzKeysAndSessionFx (session, check);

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
                 && view.getStyleCount() >= 12
                 && view.getControlCount() >= 17
                 && view.getDrummerChoiceCount() == 0;
        }
        check("PlayerEditor_BassBuildsFromRecipe", ok);
    }

    // 2. Rapid XY changes coalesce into one regeneration and one undo step.
    {
        auto* track = projects.addMidiTrack("Editor Bass XY");
        auto* clip = track != nullptr ? insertPlayer(*track, "bass", 12) : nullptr;
        bool ok = false;
        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            const auto hashBefore = recipeValue(*clip, "lastEventsHash").toString();
            const int regenBefore = view.getRegenerationCountForTest();

            view.setXYForTest(0.21, 0.41);
            view.setXYForTest(0.34, 0.52);
            view.setXYForTest(0.9, 0.2);
            const int regenImmediate = view.getRegenerationCountForTest() - regenBefore;
            pumpMessages(250);
            const int regenSettled = view.getRegenerationCountForTest() - regenBefore;

            const bool complexityOk = std::abs(static_cast<double>(recipeValue(*clip, "complexity")) - 0.9) < 1e-6;
            const bool intensityOk = std::abs(static_cast<double>(recipeValue(*clip, "intensity")) - 0.2) < 1e-6;
            const bool regenerated = recipeValue(*clip, "lastEventsHash").toString() != hashBefore;
            const bool oneRegeneration = regenImmediate == 0 && regenSettled == 1;

            ok = complexityOk && intensityOk && regenerated && oneRegeneration;
            if (! ok)
                check("PlayerEditor_XYPadDetail (cx " + juce::String(complexityOk ? 1 : 0)
                          + " in " + juce::String(intensityOk ? 1 : 0)
                          + " regen " + juce::String(regenerated ? 1 : 0)
                          + " immediate " + juce::String(regenImmediate)
                          + " settled " + juce::String(regenSettled) + ")",
                      false);
        }
        check("PlayerEditor_XYPadIsOneUndoStep", ok);
    }

    // 3. Picking a new style resets the style keys to that style's defaults, even after a knob moved,
    //    when Keep Settings when Changing Style is off. K1: with it on, the moved knob stays.
    for (const bool keepSettings : { false, true }) {
        auto* track = projects.addMidiTrack("Editor Bass Style");
        auto* clip = track != nullptr ? insertPlayer(*track, "bass", 13) : nullptr;
        bool ok = false;
        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            view.setKeepSettingsForTest(keepSettings);
            const auto current = recipeValue(*clip, "style").toString();
            juce::String next;
            for (const auto& id : BassGenerator::styleIds())
                if (id != current) {
                    next = id;
                    break;
                }

            view.setControlForTest("melody", juce::var(0.95));
            pumpMessages(250);
            const bool picked = next.isNotEmpty() && view.setStyleForTest(next);
            const auto melody = static_cast<double>(recipeValue(*clip, "melody"));
            const auto expected = keepSettings ? 0.95 : BassGenerator::defaultsForStyle(next).melody;
            ok = picked
                 && recipeValue(*clip, "style").toString() == next
                 && std::abs(melody - expected) < 1e-6;
        }
        check(keepSettings ? "PlayerEditor_KeepSettingsKeepsTheMovedKnobOnStyleChange"
                           : "PlayerEditor_StyleChangeResetsStyleKeys",
              ok);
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
            pumpMessages(250);
            ok = view.getStyleCount() >= 11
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
            ok = view.getStyleCount() >= 16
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

    // Audit32 7.13: a theme switch re-applies the colours the editor sets on its labels.
    {
        auto* track = projects.addMidiTrack("Editor Theme Colours");
        auto* clip = track != nullptr ? insertPlayer(*track, "bass", 33) : nullptr;
        bool ok = false;

        if (clip != nullptr) {
            NormaLookAndFeel themeLaf;
            SessionPlayerEditorView view(session, *clip, themeLaf);
            auto* styleLabelFound = findLabel(view, "Style");
            const bool darkOk = styleLabelFound != nullptr
                                && styleLabelFound->findColour(juce::Label::textColourId)
                                       == NormaLookAndFeel::colour(norma::kantus::dark::theme.text_secondary);

            themeLaf.setAppearance(Appearance::light);
            view.sendLookAndFeelChange();

            const bool lightOk = styleLabelFound != nullptr
                                 && styleLabelFound->findColour(juce::Label::textColourId)
                                        == NormaLookAndFeel::colour(norma::kantus::light::theme.text_secondary);
            ok = darkOk && lightOk;
        }

        check("Audit32 7.13 lookAndFeelChanged re-applies label colours", ok);
    }

    // Audit32 7.13: the longest control names fit the label column at full width.
    {
        auto* keysTrack = projects.addMidiTrack("Editor Label Fit Keys");
        auto* keysClip = keysTrack != nullptr ? insertPlayer(*keysTrack, "keys", 34) : nullptr;
        auto* bassTrack = projects.addMidiTrack("Editor Label Fit Bass");
        auto* bassClip = bassTrack != nullptr ? insertPlayer(*bassTrack, "bass", 35) : nullptr;
        bool ok = false;

        if (keysClip != nullptr && bassClip != nullptr) {
            SessionPlayerEditorView keysView(session, *keysClip, laf);
            keysView.setLookAndFeel(&laf);
            SessionPlayerEditorView bassView(session, *bassClip, laf);
            bassView.setLookAndFeel(&laf);
            ok = labelTextFits(findLabel(keysView, "Left Hand Position"))
                 && labelTextFits(findLabel(bassView, "Turnaround Complexity"));
        }

        check("Audit32 7.13 long control labels fit the label column without squeezing", ok);
    }

    // 2H-M01: the title fits the header when the editor pane is narrow at the 1024 window size.
    {
        auto* track = projects.addMidiTrack("Editor Title Fit");
        auto* clip = track != nullptr ? insertPlayer(*track, "drummer", 41) : nullptr;
        bool ok = false;
        juce::String detail;

        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            ok = true;

            for (const int w : { 740, 760, 800, 900 }) {
                view.setSize(w, 560);
                auto& title = view.getTitleLabelForTest();
                const auto font = title.getLookAndFeel().getLabelFont(title);
                const auto needed = static_cast<int>(std::ceil(text_fit::widthOf(font, title.getText())));
                const auto has = title.getWidth() - title.getBorderSize().getLeftAndRight();

                if (! labelTextFits(&title)) {
                    ok = false;
                    detail << " w " << w << " needs " << needed << " px, has " << has << ";";
                }
            }
        }

        check("2H-M01 the player editor title fits the header at narrow widths" + detail, ok);
    }

    // Audit32 7.13: the XY pad labels keep clear of one another at every practical pad size.
    {
        auto* track = projects.addMidiTrack("Editor XY Labels");
        auto* clip = track != nullptr ? insertPlayer(*track, "keys", 36) : nullptr;
        bool ok = false;

        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            view.setPadSideForTest(202);
            // UX: the Complexity and Intensity readouts left the plot for the tooltip and a drag
            // chip, so the full-size pad shows its four axis words.
            ok = view.xyAxisLabelsClearForTest() && view.xyAxisLabelCountForTest() >= 4;

            for (const int side : { 170, 146, 120, 100, 80, 40 }) {
                view.setPadSideForTest(side);
                ok = ok && view.xyAxisLabelsClearForTest();
            }
        }

        check("Audit32 7.13 XY axis labels never overlap on a narrow pad", ok);
    }

    // A-09 (R20 E7, fixes B11): the drummer preview classifies through the clip's kit map,
    // not General MIDI pitch numbers, so an 808 region's toms and rim read as their roles,
    // and every bar of the region is reachable.
    // N7B: the fill plan writes fills only inside a section marker, so the fixture adds a Verse and a Chorus
    // (two bars each) and removes them after the check.
    const auto fixtureVerse = MarkerController::add(edit, "Verse", 0.0, 4.0);
    const auto fixtureChorus = MarkerController::add(edit, "Chorus", 4.0, 4.0);

    {
        auto* track = projects.addMidiTrack("Editor 808 Preview");
        te::MidiClip* clip = nullptr;

        if (track != nullptr) {
            auto params = juce::var(new juce::DynamicObject());
            params.getDynamicObject()->setProperty(juce::Identifier("style"), juce::String("electronic"));
            params.getDynamicObject()->setProperty(juce::Identifier("drumMap"), juce::String("808"));
            // N7B: seed 41 draws no tom or rim fill with the markers, seed 2 draws one (the seed scan of seeds 1 to 40).
            params.getDynamicObject()->setProperty(juce::Identifier("seed"), 2);
            params.getDynamicObject()->setProperty(juce::Identifier("fills"), 1.0);
            params.getDynamicObject()->setProperty(juce::Identifier("engine"), juce::String("rules"));
            params.getDynamicObject()->setProperty(juce::Identifier("followTrackId"), juce::String());

            PlayerController::InsertOptions options;
            options.type = "drummer";
            options.startBeat = 0.0;
            options.bars = 2;
            options.params = params;
            options.name = "808 preview test";
            options.label = "Insert 808 preview test";
            clip = PlayerController::insertRegion(*track, options);
        }

        bool ok = false;
        int roleCells = 0;
        juce::String detail = "no clip";

        if (clip != nullptr) {
            const auto map = PlayerController::drumMapFor(*clip);
            const auto cells = SessionPlayerEditorView::buildDrumPreview(*clip);

            // What the preview must hold: one cell per step and role, with the loudest
            // velocity of the notes on it. The CC4 controller (pitch 4) is not a hit.
            struct Expected { int step; DrumPiece piece; int velocity; };
            std::vector<Expected> expected;
            auto& sequence = clip->getSequence();
            const double lengthBeats = clip->getLengthInBeats().inBeats();
            const int lastStep = juce::jmax(0, static_cast<int>(std::ceil(lengthBeats * 4.0 - 1.0e-6)) - 1);

            for (int i = 0; i < sequence.getNumNotes(); ++i) {
                auto* note = sequence.getNote(i);
                if (note == nullptr || note->getNoteNumber() == 4)
                    continue;

                const double beat = note->getStartBeat().inBeats();
                if (beat < 0.0 || beat >= lengthBeats - 1.0e-9)
                    continue;

                const int step = std::clamp(juce::roundToInt(beat * 4.0), 0, lastStep);
                const auto piece = map.pieceFor(note->getNoteNumber());
                auto found = std::find_if(expected.begin(), expected.end(), [step, piece](const Expected& e) {
                    return e.step == step && e.piece == piece;
                });

                if (found == expected.end())
                    expected.push_back({ step, piece, note->getVelocity() });
                else
                    found->velocity = std::max(found->velocity, note->getVelocity());
            }

            bool classified = ! expected.empty() && expected.size() == cells.size();

            for (const auto& e : expected) {
                const auto found = std::find_if(cells.begin(), cells.end(),
                                                [&e](const SessionPlayerEditorView::DrumPreviewCell& c) {
                    return c.step == e.step && c.piece == e.piece;
                });
                classified = classified && found != cells.end() && found->velocity == e.velocity;
            }

            for (const auto& cell : cells)
                if (cell.piece == DrumPiece::tomLow || cell.piece == DrumPiece::tomMid
                    || cell.piece == DrumPiece::tomHigh || cell.piece == DrumPiece::rim)
                    ++roleCells;

            SessionPlayerEditorView view(session, *clip, laf);
            const bool twoBars = view.getDrumPreviewBarCountForTest() == 2;
            const bool scrolled = twoBars && view.scrollDrumPreviewForTest(1)
                                  && view.getDrumPreviewFirstBarForTest() == 1;

            ok = map.getName() == "TR-808" && classified && roleCells > 0 && twoBars && scrolled;
            detail = map.getName() + " expected " + juce::String(static_cast<int>(expected.size()))
                     + " cells " + juce::String(static_cast<int>(cells.size()))
                     + " roles " + juce::String(roleCells)
                     + " class " + juce::String(classified ? 1 : 0)
                     + " bars " + juce::String(view.getDrumPreviewBarCountForTest())
                     + " first " + juce::String(view.getDrumPreviewFirstBarForTest())
                     + " scroll " + juce::String(scrolled ? 1 : 0);
        }

        check("PlayerEditor_808PreviewClassifiedByKit (" + detail + ")", ok);
    }

    if (fixtureVerse.ok)
        MarkerController::remove(edit, fixtureVerse.markerId);

    if (fixtureChorus.ok)
        MarkerController::remove(edit, fixtureChorus.markerId);

    // 2H-A11: tempoMode keeps an Auto choice in the editor, and rightVoices keeps Auto (0).
    {
        auto* track = projects.addMidiTrack("Editor Tempo Auto");
        auto* clip = track != nullptr ? insertPlayer(*track, "drummer", 51) : nullptr;
        bool tempoOk = false;

        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            const bool halfSet = view.setControlForTest("tempoMode", juce::var("half"));
            pumpMessages(250);
            const bool halfStored = recipeValue(*clip, "tempoMode").toString() == "half";
            const bool autoSet = view.setControlForTest("tempoMode", juce::var("auto"));
            pumpMessages(250);
            const bool autoStored = recipeValue(*clip, "tempoMode").toString() == "auto";
            tempoOk = halfSet && halfStored && autoSet && autoStored;
        }

        check("PlayerEditor_TempoModeAutoRoundTrip", tempoOk);

        auto* keysTrack = projects.addMidiTrack("Editor Right Voices Auto");
        auto* keysClip = keysTrack != nullptr ? insertPlayer(*keysTrack, "keys", 52) : nullptr;
        bool voicesOk = false;
        juce::String detail;

        if (keysClip != nullptr) {
            SessionPlayerEditorView view(session, *keysClip, laf);
            const int stored = static_cast<int>(recipeValue(*keysClip, "rightVoices"));
            const double knob = view.mainKnobValueForTest("rightVoices");
            detail = "stored " + juce::String(stored) + " knob " + juce::String(knob, 1);
            voicesOk = stored == 0 && std::abs(knob) < 0.5;
        }

        check("PlayerEditor_RightVoicesAutoPreserved (" + detail + ")", voicesOk);
    }

    // U-03 (R20 E2): the Details tab carries every W1, W2 and W5 control, shows the recipe
    // value, writes it back and regenerates. The control counts are the documented lists.
    {
        auto* drummerTrack = projects.addMidiTrack("Editor Details Drummer");
        auto* drummerClip = drummerTrack != nullptr ? insertPlayer(*drummerTrack, "drummer", 62) : nullptr;
        auto* bassTrack = projects.addMidiTrack("Editor Details Bass");
        auto* bassClip = bassTrack != nullptr ? insertPlayer(*bassTrack, "bass", 63) : nullptr;
        auto* keysTrack = projects.addMidiTrack("Editor Details Keys");
        auto* keysClip = keysTrack != nullptr ? insertPlayer(*keysTrack, "keys", 64) : nullptr;
        auto* synthTrack = projects.addMidiTrack("Editor Details Synth");
        auto* synthClip = synthTrack != nullptr ? insertPlayer(*synthTrack, "synth", 65) : nullptr;

        bool ok = drummerClip != nullptr && bassClip != nullptr && keysClip != nullptr && synthClip != nullptr;
        juce::String detail = "no clips";

        if (ok) {
            SessionPlayerEditorView drummerView(session, *drummerClip, laf);
            SessionPlayerEditorView bassView(session, *bassClip, laf);
            SessionPlayerEditorView keysView(session, *keysClip, laf);
            SessionPlayerEditorView synthView(session, *synthClip, laf);

            const bool drummerControls = drummerView.setControlForTest("variation", juce::var(0.61))
                                         && drummerView.setControlForTest("hatOpenness", juce::var(0.31))
                                         && drummerView.setControlForTest("percussion", juce::var("shaker"))
                                         && drummerView.setControlForTest("brushMode", juce::var("taps"))
                                         && drummerView.setControlForTest("snareMode", juce::var("rimshot"))
                                         && drummerView.setControlForTest("tomsMode", juce::var("fillsOnly"));
            pumpMessages(250);
            const bool drummerStored = std::abs(static_cast<double>(recipeValue(*drummerClip, "variation")) - 0.61) < 1e-6
                                       && std::abs(static_cast<double>(recipeValue(*drummerClip, "hatOpenness")) - 0.31) < 1e-6
                                       && recipeValue(*drummerClip, "percussion").toString() == "shaker"
                                       && recipeValue(*drummerClip, "brushMode").toString() == "taps"
                                       && recipeValue(*drummerClip, "snareMode").toString() == "rimshot"
                                       && recipeValue(*drummerClip, "tomsMode").toString() == "fillsOnly"
                                       && drummerView.getRegenerationCountForTest() == 1;

            const bool bassControls = bassView.setControlForTest("slideMode", juce::var("overlap"))
                                      && bassView.setControlForTest("slideRange", juce::var(7))
                                      && bassView.setControlForTest("pickupHits", juce::var(true))
                                      && bassView.setControlForTest("lockMode", juce::var("kickOnly"))
                                      && bassView.setControlForTest("ghostsAndMutes", juce::var(0.0));
            pumpMessages(250);
            const bool bassStored = recipeValue(*bassClip, "slideMode").toString() == "overlap"
                                    && static_cast<int>(recipeValue(*bassClip, "slideRange")) == 7
                                    && static_cast<bool>(recipeValue(*bassClip, "pickupHits"))
                                    && recipeValue(*bassClip, "lockMode").toString() == "kickOnly"
                                    && bassView.getRegenerationCountForTest() == 1;

            const bool keysControls = keysView.setControlForTest("lhStyle", juce::var("broken"))
                                      && keysView.setControlForTest("rhMode", juce::var("fixedInversion"))
                                      && keysView.setControlForTest("movement", juce::var(0.24));
            pumpMessages(250);
            const bool keysStored = recipeValue(*keysClip, "lhStyle").toString() == "broken"
                                    && recipeValue(*keysClip, "rhMode").toString() == "fixedInversion"
                                    && std::abs(static_cast<double>(recipeValue(*keysClip, "movement")) - 0.24) < 1e-6
                                    && keysView.getRegenerationCountForTest() == 1;

            const bool synthControls = synthView.setControlForTest("rate", juce::var(4))
                                       && synthView.setControlForTest("gate", juce::var(0.75))
                                       && synthView.setControlForTest("octaveRange", juce::var(3))
                                       && synthView.setControlForTest("phraseLength", juce::var(4))
                                       && synthView.setControlForTest("legato", juce::var(true))
                                       && synthView.setControlForTest("lfoShape", juce::var("triangle"))
                                       && synthView.setControlForTest("lfoDepth", juce::var(64))
                                       && synthView.setControlForTest("lfoController", juce::var(11));
            pumpMessages(250);
            const bool synthStored = static_cast<int>(recipeValue(*synthClip, "rate")) == 4
                                     && std::abs(static_cast<double>(recipeValue(*synthClip, "gate")) - 0.75) < 1e-6
                                     && static_cast<int>(recipeValue(*synthClip, "octaveRange")) == 3
                                     && static_cast<bool>(recipeValue(*synthClip, "legato"))
                                     && recipeValue(*synthClip, "lfoShape").toString() == "triangle"
                                     && static_cast<int>(recipeValue(*synthClip, "lfoDepth")) == 64;

            const int drummerCount = drummerView.getControlCount();
            const int bassCount = bassView.getControlCount();
            const int keysCount = keysView.getControlCount();
            const int synthCount = synthView.getControlCount();

            // W5b: named controls instead of counts. Each view shows its named key controls (the drummer
            // includes the Follow Lock control followStrength), and every control it shows writes a recipe
            // key that its region stores. A knob added later no longer breaks this check.
            const auto drummerKeys = drummerView.getControlKeysForTest();
            const auto bassKeys = bassView.getControlKeysForTest();
            const auto keysKeys = keysView.getControlKeysForTest();
            const auto synthKeys = synthView.getControlKeysForTest();

            const bool namedControls = hasNamedControls(drummerKeys, { "followStrength", "variation", "hatOpenness",
                                                                       "percussion", "brushMode", "snareMode", "tomsMode" })
                                       && hasNamedControls(bassKeys, { "slideMode", "slideRange", "pickupHits", "lockMode" })
                                       && hasNamedControls(keysKeys, { "lhStyle", "rhMode", "movement" })
                                       && hasNamedControls(synthKeys, { "rate", "gate", "octaveRange", "phraseLength",
                                                                        "legato", "lfoShape", "lfoDepth", "lfoController" });
            const bool controlsStored = everyControlStored(drummerKeys, *drummerClip)
                                        && everyControlStored(bassKeys, *bassClip)
                                        && everyControlStored(keysKeys, *keysClip)
                                        && everyControlStored(synthKeys, *synthClip);

            ok = drummerControls && drummerStored && bassControls && bassStored && keysControls && keysStored
                 && synthControls && synthStored && namedControls && controlsStored
                 && drummerCount > 0 && bassCount > 0 && keysCount > 0 && synthCount > 0;
            detail = "d " + juce::String(drummerCount) + " b " + juce::String(bassCount)
                     + " k " + juce::String(keysCount) + " s " + juce::String(synthCount)
                     + " dOk " + juce::String(drummerControls && drummerStored ? 1 : 0)
                     + " bOk " + juce::String(bassControls && bassStored ? 1 : 0)
                     + " kOk " + juce::String(keysControls && keysStored ? 1 : 0)
                     + " sOk " + juce::String(synthControls && synthStored ? 1 : 0)
                     + " rate " + recipeValue(*synthClip, "rate").toString()
                     + " gate " + recipeValue(*synthClip, "gate").toString()
                     + " oct " + recipeValue(*synthClip, "octaveRange").toString()
                     + " legato " + recipeValue(*synthClip, "legato").toString()
                     + " shape " + recipeValue(*synthClip, "lfoShape").toString()
                     + " depth " + recipeValue(*synthClip, "lfoDepth").toString();
        }

        check("PlayerEditor_DetailsControlsComplete (" + detail + ")", ok);
    }

    // U-04 (R20 E4): rapid parameter changes are debounced 150 ms into one regeneration and
    // one undo step, and the audition toggle loops the region's bar range and restores the
    // transport when it stops. No live audio is opened.
    {
        auto* track = projects.addMidiTrack("Editor Audition Loop");
        te::MidiClip* clip = track != nullptr ? insertPlayer(*track, "bass", 66) : nullptr;
        bool debounceOk = false;
        bool loopOk = false;
        bool restoreOk = false;
        juce::String detail = "no clip";

        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            const int regenBefore = view.getRegenerationCountForTest();

            view.setXYForTest(0.21, 0.41);
            view.setXYForTest(0.34, 0.52);
            view.setXYForTest(0.47, 0.63);
            const int regenImmediate = view.getRegenerationCountForTest() - regenBefore;
            pumpMessages(250);

            const int regenSettled = view.getRegenerationCountForTest() - regenBefore;
            const double complexity = static_cast<double>(recipeValue(*clip, "complexity"));
            debounceOk = regenImmediate == 0 && regenSettled == 1 && std::abs(complexity - 0.47) < 1e-6;

            const bool wasPlaying = session.isPlaying();
            const bool wasCycle = session.isCycleEnabled();
            const auto loopBefore = edit.getTransport().getLoopRange();
            const double startBeat = clip->edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
            const double endBeat = clip->edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats();

            if (clickComponent(view, "auditionPlay")) {
                pumpMessages(30);
                const auto loop = edit.getTransport().getLoopRange();
                const double loopStart = edit.tempoSequence.toBeats(loop.getStart()).inBeats();
                const double loopEnd = edit.tempoSequence.toBeats(loop.getEnd()).inBeats();
                loopOk = session.isPlaying() && session.isCycleEnabled()
                         && std::abs(loopStart - startBeat) < 0.01 && std::abs(loopEnd - endBeat) < 0.01;

                clickComponent(view, "auditionPlay");
                pumpMessages(30);
                const auto restored = edit.getTransport().getLoopRange();
                const double restoredStart = edit.tempoSequence.toBeats(restored.getStart()).inBeats();
                const double restoredEnd = edit.tempoSequence.toBeats(restored.getEnd()).inBeats();
                const double beforeStart = edit.tempoSequence.toBeats(loopBefore.getStart()).inBeats();
                const double beforeEnd = edit.tempoSequence.toBeats(loopBefore.getEnd()).inBeats();
                restoreOk = session.isPlaying() == wasPlaying && session.isCycleEnabled() == wasCycle
                            && std::abs(restoredStart - beforeStart) < 0.01
                            && std::abs(restoredEnd - beforeEnd) < 0.01;
            }

            detail = "debounce " + juce::String(debounceOk ? 1 : 0) + " immediate "
                     + juce::String(regenImmediate) + " settled " + juce::String(regenSettled)
                     + " cx " + juce::String(complexity, 2)
                     + " loop " + juce::String(loopOk ? 1 : 0)
                     + " restore " + juce::String(restoreOk ? 1 : 0);
        }

        check("PlayerEditor_DebounceAndAuditionLoop (" + detail + ")",
              debounceOk && loopOk && restoreOk);
    }

    // U-04: destroying the editor stops the audition loop and restores the transport.
    {
        auto* track = projects.addMidiTrack("Editor Audition Destroy");
        te::MidiClip* clip = track != nullptr ? insertPlayer(*track, "bass", 67) : nullptr;
        bool started = false;
        bool stopped = false;

        if (clip != nullptr) {
            {
                SessionPlayerEditorView view(session, *clip, laf);
                started = clickComponent(view, "auditionPlay");
                pumpMessages(30);
                started = started && session.isPlaying();
            }
            stopped = ! session.isPlaying() && ! session.isCycleEnabled();
        }

        check("PlayerEditor_AuditionStopsWhenEditorCloses",
              started && stopped);
    }

    // U-02 (R20 E1, DR12): the Drummer Patterns dialog: five piece groups of sixteen cells,
    // a built-in pattern menu, Use Bar as Pattern and one debounced undo per edit.
    {
        auto* track = projects.addMidiTrack("Editor Patterns Dialog");
        auto* clip = track != nullptr ? insertPlayer(*track, "drummer", 61) : nullptr;
        bool ok = false;
        juce::String detail = "no clip";

        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            const int regenBefore = view.getRegenerationCountForTest();

            if (! clickComponent(view, "patternsButton")) {
                detail = "no patternsButton";
            } else {
                pumpMessages(30);
                auto* dialog = findComponentById(view, "patternsDialog");
                const int groups = countComponentsWithPrefix(view, "patternGroup_");
                const int cells = countComponentsWithPrefix(view, "patternCell_");
                auto* presetBox = dynamic_cast<juce::ComboBox*>(findComponentById(view, "patternPresetBox"));
                const bool dialogOk = dialog != nullptr && dialog->isVisible()
                                      && groups == 5 && cells == 80
                                      && presetBox != nullptr && presetBox->getNumItems() >= 4
                                      && findComponentById(view, "patternUseBar") != nullptr;

                // Two rapid clicks coalesce into one pattern write and one undo step.
                const bool clicked = clickComponent(view, "patternCell_hats_0")
                                     && clickComponent(view, "patternCell_hats_0");
                pumpMessages(30);
                const auto beforePump = recipeValue(*clip, "pattern.hats").toString();
                pumpMessages(250);
                const auto hats = recipeValue(*clip, "pattern.hats").toString();
                const int regenSettled = view.getRegenerationCountForTest() - regenBefore;
                const auto hash = recipeValue(*clip, "lastEventsHash").toString();

                // Every bar then carries exactly the forced hat at step 0 and no other hats.
                const auto map = PlayerController::drumMapFor(*clip);
                int hatsAtZero = 0;
                int hatsElsewhere = 0;
                const double beatsPerBarNow = 4.0;
                for (auto* note : clip->getSequence().getNotes()) {
                    const auto piece = map.pieceFor(note->getNoteNumber());
                    if (piece != DrumPiece::hatClosed && piece != DrumPiece::hatOpen
                        && piece != DrumPiece::hatPedal)
                        continue;
                    const double start = note->getStartBeat().inBeats();
                    const int step = juce::roundToInt((start - std::floor(start / beatsPerBarNow)
                                                       * beatsPerBarNow) * 4.0);
                    if (step % 16 == 0)
                        ++hatsAtZero;
                    else
                        ++hatsElsewhere;
                }

                // The preset menu writes a whole pattern.
                bool presetOk = false;
                if (presetBox != nullptr) {
                    presetBox->setSelectedId(1, juce::sendNotificationSync);
                    pumpMessages(250);
                    presetOk = recipeValue(*clip, "pattern.kickSnare").toString() == "2...2...2...2...";
                }

                // Use bar as pattern classifies the selected bar through the kit map.
                bool useBarOk = false;
                if (clickComponent(view, "patternUseBar")) {
                    pumpMessages(250);
                    bool anyGroup = false;
                    for (const auto* key : { "pattern.kickSnare", "pattern.hats", "pattern.cymbals",
                                             "pattern.toms", "pattern.percussion" })
                        anyGroup = anyGroup || recipeValue(*clip, key).toString().isNotEmpty();
                    useBarOk = anyGroup;
                }

                ok = dialogOk && clicked && beforePump.isEmpty() && hats == "2..............."
                     && regenSettled == 1 && hash.isNotEmpty()
                     && hatsAtZero == 2 && hatsElsewhere == 0 && presetOk && useBarOk;
                detail = "dialog " + juce::String(dialogOk ? 1 : 0) + " groups " + juce::String(groups)
                         + " cells " + juce::String(cells) + " hats '" + hats + "' undo "
                         + juce::String(regenSettled) + " at0 " + juce::String(hatsAtZero)
                         + " elsewhere " + juce::String(hatsElsewhere)
                         + " preset " + juce::String(presetOk ? 1 : 0)
                         + " useBar " + juce::String(useBarOk ? 1 : 0);
            }
        }

        check("PlayerEditor_PatternsDialogWritesPattern (" + detail + ")", ok);
    }

    // U-05 (R20 E5): the take strip on the Main tab. New Take appends and activates, A and B
    // switch deterministically, Pin keeps a seed through eviction and at most 8 takes exist.
    {
        auto* track = projects.addMidiTrack("Editor Take Strip");
        te::MidiClip* clip = track != nullptr ? insertPlayer(*track, "bass", 68) : nullptr;
        bool ok = false;
        juce::String detail = "no clip";

        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);

            const bool first = clickComponent(view, "newTake");
            pumpMessages(30);
            const bool second = clickComponent(view, "newTake");
            pumpMessages(30);

            const int takeCount = static_cast<int>(takeSeedsOf(*clip).size());
            const int activeSeed = static_cast<int>(recipeValue(*clip, "seed"));
            const int stripCount = countComponentsWithPrefix(view, "takeSeed_");
            const bool twoTakes = first && second && takeCount == 3 && stripCount == 3 && activeSeed != 0;

            const bool clickedA = clickComponent(view, "takeA");
            pumpMessages(30);
            const int seedA = static_cast<int>(recipeValue(*clip, "seed"));
            const auto hashA = recipeValue(*clip, "lastEventsHash").toString();

            const bool clickedB = clickComponent(view, "takeB");
            pumpMessages(30);
            const int seedB = static_cast<int>(recipeValue(*clip, "seed"));
            const auto hashB = recipeValue(*clip, "lastEventsHash").toString();
            const bool switchOk = clickedA && clickedB && seedA != seedB && hashA != hashB;

            const bool pinClicked = clickComponent(view, "takePin");
            pumpMessages(30);
            const int pinnedSeed = static_cast<int>(recipeValue(*clip, "seed"));
            const bool pinStored = recipeValue(*clip, "takePins").toString()
                                       .contains(juce::String(pinnedSeed));

            for (int i = 0; i < 8; ++i) {
                clickComponent(view, "newTake");
                pumpMessages(20);
            }

            const auto finalSeeds = takeSeedsOf(*clip);
            const auto pins = recipeValue(*clip, "takePins").toString();
            const bool pinSurvives = static_cast<int>(finalSeeds.size()) == 8
                                     && std::find(finalSeeds.begin(), finalSeeds.end(), pinnedSeed)
                                            != finalSeeds.end()
                                     && pins.contains(juce::String(pinnedSeed));
            const int stripAfter = countComponentsWithPrefix(view, "takeSeed_");
            const bool maxEight = stripAfter == 8;

            ok = twoTakes && switchOk && pinClicked && pinStored && pinSurvives && maxEight;
            detail = "takes " + juce::String(takeCount) + " strip " + juce::String(stripCount)
                     + " seedA " + juce::String(seedA) + " seedB " + juce::String(seedB)
                     + " switch " + juce::String(switchOk ? 1 : 0)
                     + " pin " + juce::String(pinStored ? 1 : 0)
                     + " survives " + juce::String(pinSurvives ? 1 : 0)
                     + " final " + juce::String(static_cast<int>(finalSeeds.size()))
                     + " stripAfter " + juce::String(stripAfter);
        }

        check("PlayerEditor_TakeStripNewTakePinAB (" + detail + ")", ok);
    }

    // U-06 (R20 E6): the New Fill button writes a new fill seed, keeps the region seed and
    // changes only the fill bars.
    {
        auto* track = projects.addMidiTrack("Editor New Fill");
        te::MidiClip* clip = nullptr;

        if (track != nullptr) {
            auto params = juce::var(new juce::DynamicObject());
            params.getDynamicObject()->setProperty(juce::Identifier("style"), juce::String("rock"));
            params.getDynamicObject()->setProperty(juce::Identifier("seed"), 77);
            params.getDynamicObject()->setProperty(juce::Identifier("fills"), 0.9);
            params.getDynamicObject()->setProperty(juce::Identifier("engine"), juce::String("rules"));
            params.getDynamicObject()->setProperty(juce::Identifier("followTrackId"), juce::String());

            PlayerController::InsertOptions options;
            options.type = "drummer";
            options.startBeat = 0.0;
            options.bars = 16;
            options.params = params;
            options.name = "New Fill test";
            options.label = "Insert New Fill test";
            clip = PlayerController::insertRegion(*track, options);
        }

        bool ok = false;
        juce::String detail = "no clip";

        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            const int seedBefore = static_cast<int>(recipeValue(*clip, "seed"));
            const auto hashBefore = recipeValue(*clip, "lastEventsHash").toString();
            const bool clicked = clickComponent(view, "newFill");
            pumpMessages(30);
            const int fillSeedAfter = static_cast<int>(recipeValue(*clip, "fillSeed"));
            const bool seedKept = static_cast<int>(recipeValue(*clip, "seed")) == seedBefore;
            const bool hashChanged = recipeValue(*clip, "lastEventsHash").toString() != hashBefore;

            ok = clicked && fillSeedAfter >= 0 && seedKept && hashChanged;
            detail = "clicked " + juce::String(clicked ? 1 : 0) + " fillSeed "
                     + juce::String(fillSeedAfter) + " seed " + juce::String(seedKept ? 1 : 0)
                     + " changed " + juce::String(hashChanged ? 1 : 0);
        }

        check("PlayerEditor_NewFillButton (" + detail + ")", ok);
    }

    // U-07 (R20 E7): bass and keys voicing previews carry the per step pitch sets, the hand
    // split at the recipe positions, the top line and every bar; the drummer preview stays.
    {
        auto* bassTrack = projects.addMidiTrack("Editor Voicing Bass");
        auto* bassClip = bassTrack != nullptr ? insertPlayer(*bassTrack, "bass", 70) : nullptr;
        auto* keysTrack = projects.addMidiTrack("Editor Voicing Keys");
        auto* keysClip = keysTrack != nullptr ? insertPlayer(*keysTrack, "keys", 71) : nullptr;
        auto* drumTrack = projects.addMidiTrack("Editor Voicing Drummer");
        auto* drumClip = drumTrack != nullptr ? insertPlayer(*drumTrack, "drummer", 72) : nullptr;

        bool ok = false;
        juce::String detail = "no clips";

        if (bassClip != nullptr && keysClip != nullptr && drumClip != nullptr) {
            auto previewMatches = [](te::MidiClip& target,
                                     const std::vector<SessionPlayerEditorView::VoicingPreviewStep>& steps) {
                const auto expected = [&target] {
                    std::map<int, std::set<int>> map;
                    for (auto* note : target.getSequence().getNotes()) {
                        const int step = juce::roundToInt(note->getStartBeat().inBeats() * 4.0);
                        if (step >= 0)
                            map[step].insert(note->getNoteNumber());
                    }
                    return map;
                }();

                bool matches = ! steps.empty();
                for (const auto& step : steps) {
                    const auto found = expected.find(step.step);
                    if (found == expected.end()) {
                        matches = false;
                        continue;
                    }
                    std::vector<int> want(found->second.begin(), found->second.end());
                    auto got = step.pitches;
                    std::sort(got.begin(), got.end());
                    matches = matches && got == want && step.topPitch == want.back();
                }
                return matches;
            };

            const auto bassSteps = SessionPlayerEditorView::buildVoicingPreview(*bassClip);
            const auto keysSteps = SessionPlayerEditorView::buildVoicingPreview(*keysClip);
            const bool bassMatches = previewMatches(*bassClip, bassSteps);
            const bool keysMatches = previewMatches(*keysClip, keysSteps);

            int maxStep = 0;
            for (const auto& step : keysSteps)
                maxStep = juce::jmax(maxStep, step.step);
            const bool everyBar = maxStep >= 16;
            const bool bassEveryBar = ! bassSteps.empty() && bassSteps.back().step >= 16;

            const int leftPos = static_cast<int>(recipeValue(*keysClip, "leftPosition"));
            const int rightPos = static_cast<int>(recipeValue(*keysClip, "rightPosition"));
            const int split = (leftPos + rightPos) / 2;
            bool splitOk = ! keysSteps.empty();
            bool chordOk = false;
            for (const auto& step : keysSteps) {
                bool leftBelow = true;
                bool rightAbove = true;
                for (int pitch : step.leftPitches)
                    leftBelow = leftBelow && pitch < split;
                for (int pitch : step.rightPitches)
                    rightAbove = rightAbove && pitch >= split;
                auto all = step.pitches;
                auto joined = step.leftPitches;
                joined.insert(joined.end(), step.rightPitches.begin(), step.rightPitches.end());
                std::sort(all.begin(), all.end());
                std::sort(joined.begin(), joined.end());
                splitOk = splitOk && leftBelow && rightAbove && joined == all;
                chordOk = chordOk || step.chordSymbol.isNotEmpty();
            }

            bool octaveOk = true;
            int previousTop = -1;
            for (const auto& step : bassSteps) {
                if (previousTop > 0)
                    octaveOk = octaveOk && (step.octaveJump == (std::abs(step.topPitch - previousTop) >= 12));
                previousTop = step.topPitch;
            }

            const bool drummerUnchanged = ! SessionPlayerEditorView::buildDrumPreview(*drumClip).empty();

            ok = bassMatches && keysMatches && everyBar && bassEveryBar && splitOk && chordOk
                 && octaveOk && drummerUnchanged;
            detail = "bass " + juce::String(static_cast<int>(bassSteps.size()))
                     + " keys " + juce::String(static_cast<int>(keysSteps.size()))
                     + " bMatch " + juce::String(bassMatches ? 1 : 0)
                     + " kMatch " + juce::String(keysMatches ? 1 : 0)
                     + " bars " + juce::String(everyBar ? 1 : 0) + "/" + juce::String(bassEveryBar ? 1 : 0)
                     + " split " + juce::String(splitOk ? 1 : 0)
                     + " chord " + juce::String(chordOk ? 1 : 0)
                     + " oct " + juce::String(octaveOk ? 1 : 0)
                     + " drum " + juce::String(drummerUnchanged ? 1 : 0);
        }

        check("PlayerEditor_VoicingPreviewsBassAndKeys (" + detail + ")", ok);
    }

    // U-08 (R20 E8): the why line is on the Main tab by default, names the source, updates
    // after a style change and fits at 1024 px without overlapping the header.
    {
        auto* track = projects.addMidiTrack("Editor Why Line");
        te::MidiClip* clip = track != nullptr ? insertPlayer(*track, "drummer", 73) : nullptr;
        bool ok = false;
        juce::String detail = "no clip";

        if (clip != nullptr) {
            SessionPlayerEditorView view(session, *clip, laf);
            view.setSize(1024, 680);

            auto* label = dynamic_cast<juce::Label*>(findComponentById(view, "whyLabel"));
            const bool visible = label != nullptr && label->isVisible()
                                 && view.getViewTabForTest() == 0;
            const juce::String before = label != nullptr ? label->getText() : juce::String();
            // UX: the source reads "Recorded groove" or "Pattern from rules" (was "Corpus take").
            const bool hasSource = before.containsIgnoreCase("rules")
                                   || before.containsIgnoreCase("recorded groove");
            const bool fits = labelTextFits(label);
            const bool belowHeader = label != nullptr
                                     && label->getY() >= view.getTitleLabelForTest().getBottom();

            const auto currentStyle = recipeValue(*clip, "style").toString();
            const juce::String next = currentStyle == "funk" ? juce::String("rock")
                                                              : juce::String("funk");

            const bool changed = view.setStyleForTest(next);
            const juce::String after = label != nullptr ? label->getText() : juce::String();
            const bool updated = changed && after != before
                                 && (after.containsIgnoreCase(next)
                                     || after.containsIgnoreCase("rules")
                                     || after.containsIgnoreCase("corpus"));

            ok = visible && hasSource && fits && belowHeader && updated;
            detail = "visible " + juce::String(visible ? 1 : 0)
                     + " source " + juce::String(hasSource ? 1 : 0)
                     + " fits " + juce::String(fits ? 1 : 0)
                     + " below " + juce::String(belowHeader ? 1 : 0)
                     + " updated " + juce::String(updated ? 1 : 0)
                     + " text '" + before + "' to '" + after + "'";
        }

        check("PlayerEditor_WhyLineVisibleAndUpdates (" + detail + ")", ok);
    }

    // U-09 (R20 E9): the Main tab follow display names the followed track, shows the lock
    // strength and the measured alignment, and says "not following" when the follow is off.
    {
        auto* drumTrack = projects.addMidiTrack("Editor Follow Status Drummer");
        te::MidiClip* drumClip = nullptr;

        if (drumTrack != nullptr) {
            auto params = juce::var(new juce::DynamicObject());
            params.getDynamicObject()->setProperty(juce::Identifier("style"), juce::String("rock"));
            params.getDynamicObject()->setProperty(juce::Identifier("seed"), 74);
            params.getDynamicObject()->setProperty(juce::Identifier("engine"), juce::String("rules"));
            params.getDynamicObject()->setProperty(juce::Identifier("followTrackId"), juce::String());

            PlayerController::InsertOptions options;
            options.type = "drummer";
            options.startBeat = 0.0;
            options.bars = 2;
            options.params = params;
            options.name = "Follow status drummer";
            options.label = "Insert Follow status drummer";
            drumClip = PlayerController::insertRegion(*drumTrack, options);
        }

        auto* bassTrack = projects.addMidiTrack("Editor Follow Status Bass");
        te::MidiClip* bassClip = nullptr;

        if (bassTrack != nullptr) {
            auto params = juce::var(new juce::DynamicObject());
            params.getDynamicObject()->setProperty(juce::Identifier("seed"), 74);
            params.getDynamicObject()->setProperty(juce::Identifier("followTrackId"),
                                                   drumTrack != nullptr ? drumTrack->itemID.toString()
                                                                        : juce::String());

            PlayerController::InsertOptions options;
            options.type = "bass";
            options.startBeat = 0.0;
            options.bars = 2;
            options.params = params;
            options.name = "Follow status bass";
            options.label = "Insert Follow status bass";
            bassClip = PlayerController::insertRegion(*bassTrack, options);
        }

        bool ok = false;
        juce::String detail = "no clips";

        if (drumClip != nullptr && bassClip != nullptr) {
            SessionPlayerEditorView view(session, *bassClip, laf);
            view.setSize(1024, 680);

            auto* label = dynamic_cast<juce::Label*>(findComponentById(view, "followStatus"));
            const juce::String text = label != nullptr ? label->getText() : juce::String();
            const bool named = text.contains(drumTrack->getName());
            const bool percent = text.containsChar('%');
            const bool visible = label != nullptr && label->isVisible()
                                 && view.getViewTabForTest() == 0;

            const bool cleared = view.setControlForTest("followTrackId", juce::var(""));
            pumpMessages(250);
            const juce::String clearedText = label != nullptr ? label->getText() : juce::String();
            const bool notFollowing = cleared && clearedText.containsIgnoreCase("not following");

            ok = named && percent && visible && notFollowing;
            detail = "named " + juce::String(named ? 1 : 0)
                     + " percent " + juce::String(percent ? 1 : 0)
                     + " visible " + juce::String(visible ? 1 : 0)
                     + " cleared " + juce::String(notFollowing ? 1 : 0)
                     + " text '" + text + "' cleared '" + clearedText + "'";
        }

        check("PlayerEditor_FollowStatusDisplay (" + detail + ")", ok);
    }

    {
        // Wave S2 (PL-C3, PL-H10): Synth editor Main controls, Take A preservation, and portable presets.
        auto* synthTrack = session.getProjectController().addMidiTrack("Editor Synth S2");
        PlayerController::InsertOptions opts;
        opts.type = "synth";
        opts.bars = 4;
        opts.params = juce::var(new juce::DynamicObject());
        opts.params.getDynamicObject()->setProperty("seed", 1357);
        opts.params.getDynamicObject()->setProperty("rate", 4);
        opts.params.getDynamicObject()->setProperty("legato", true);
        juce::String err;
        auto* synthClip = synthTrack != nullptr ? PlayerController::insertRegion(*synthTrack, opts, &err) : nullptr;

        bool synthUiOk = false;
        if (synthClip != nullptr) {
            {
                SessionPlayerEditorView view(session, *synthClip, laf);
                view.setSize(1024, 680);
                const bool mainKnobSynced = std::abs(view.mainKnobValueForTest("rate") - 4.0) < 1.0e-6
                                            && view.mainKnobValueForTest("octaveRange") >= 1.0;
                const bool changedRate = view.setControlForTest("rate", 8);
                view.setControlForTest("legato", false);
                synthUiOk = mainKnobSynced && changedRate;
            }
            // Destructor flushes pending params before teardown.
            synthUiOk = synthUiOk && static_cast<int>(recipeValue(*synthClip, "rate")) == 8
                        && ! static_cast<bool>(recipeValue(*synthClip, "legato"));

            const bool takeOk = PlayerController::newTake(*synthClip);
            const auto seedsAfterTake = recipeValue(*synthClip, "takeSeeds").toString();
            const bool savedTakeA = takeOk && seedsAfterTake.startsWith("1357,");
            const bool recalledA = PlayerController::setActiveTake(*synthClip, 1357)
                                   && static_cast<int>(recipeValue(*synthClip, "seed")) == 1357;

            synthUiOk = synthUiOk && savedTakeA && recalledA;

            const auto tempRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                      .getChildFile("KantusPresetS2_" + juce::String(juce::Time::currentTimeMillis()));
            PlayerController::PresetRootGuard guard(tempRoot);
            PlayerController::setParams(*synthClip, [&] {
                juce::var o(new juce::DynamicObject());
                o.getDynamicObject()->setProperty("followTrackId", synthTrack->itemID.toString());
                return o;
            }());
            const bool savedPreset = PlayerController::saveUserPreset(*synthClip, "Portable Synth");
            auto presets = PlayerController::describeUserPresets("synth");
            bool portableOk = false;
            if (auto* arr = presets.getArray(); savedPreset && arr != nullptr && arr->size() > 0) {
                const auto p = propertyOfVar((*arr)[0], "params");
                portableOk = propertyOfVar(p, "followTrackId").isVoid()
                             && propertyOfVar(p, "seed").isVoid()
                             && propertyOfVar(p, "bars").isVoid();
            }
            tempRoot.deleteRecursively();
            synthUiOk = synthUiOk && portableOk;
        }
        check("PlayerEditor_SynthMainTakeAAndPortablePreset", synthUiOk);
    }

    // Wave 3B: Style picker exposes full Exempla catalog via genre submenus and selects Exempla cards cleanly.
    {
        bool browserOk = true;

        auto* drumTrack = projects.addMidiTrack("Editor Exempla Drums");
        auto* drumClip = drumTrack != nullptr ? insertPlayer(*drumTrack, "drummer", 25) : nullptr;
        if (drumClip != nullptr) {
            SessionPlayerEditorView view(session, *drumClip, laf);
            const bool countOk = view.getStyleCount() >= 220;
            const bool picked = view.setStyleForTest("djent");
            const auto storedStyle = recipeValue(*drumClip, "style").toString();
            const int noteCount = drumClip->getSequence().getNumNotes();
            browserOk = browserOk && countOk && picked
                        && (storedStyle.equalsIgnoreCase("djent") || storedStyle.equalsIgnoreCase("Metal/Drums/djent"))
                        && noteCount > 0;
        } else {
            browserOk = false;
        }

        auto* bassTrack = projects.addMidiTrack("Editor Exempla Bass");
        auto* bassClip = bassTrack != nullptr ? insertPlayer(*bassTrack, "bass", 30) : nullptr;
        if (bassClip != nullptr) {
            SessionPlayerEditorView view(session, *bassClip, laf);
            const bool countOk = view.getStyleCount() >= 220;
            const bool picked = view.setStyleForTest("Balkan/Bass/kopanitsa");
            const auto storedStyle = recipeValue(*bassClip, "style").toString();
            const int noteCount = bassClip->getSequence().getNumNotes();
            browserOk = browserOk && countOk && picked
                        && storedStyle.equalsIgnoreCase("Balkan/Bass/kopanitsa")
                        && noteCount > 0;
        } else {
            browserOk = false;
        }

        auto* keysTrack = projects.addMidiTrack("Editor Exempla Keys");
        auto* keysClip = keysTrack != nullptr ? insertPlayer(*keysTrack, "keys", 35) : nullptr;
        if (keysClip != nullptr) {
            SessionPlayerEditorView view(session, *keysClip, laf);
            const bool countOk = view.getStyleCount() >= 220;
            const bool picked = view.setStyleForTest("doomMetal");
            const auto storedStyle = recipeValue(*keysClip, "style").toString();
            const int noteCount = keysClip->getSequence().getNumNotes();
            browserOk = browserOk && countOk && picked
                        && (storedStyle.equalsIgnoreCase("doomMetal") || storedStyle.equalsIgnoreCase("Metal/Keys/doom-metal"))
                        && noteCount > 0;
        } else {
            browserOk = false;
        }

        check("PlayerEditor_ExemplaStyleBrowserListsAndSelects", browserOk);
    }

    // 41. Regression: Patterns button is visible only on Drummer Main tab, never on Details or other players.
    {
        bool patternsOk = true;
        auto* dTrack = projects.addMidiTrack("Editor Patterns Visibility Drums");
        auto* dClip = dTrack != nullptr ? insertPlayer(*dTrack, "drummer", 25) : nullptr;
        if (dClip != nullptr) {
            SessionPlayerEditorView dView(session, *dClip, laf);
            dView.setSize(960, 420);
            dView.setViewTabForTest(0);
            patternsOk = patternsOk && dView.isPatternsButtonVisibleForTest();
            dView.setViewTabForTest(1);
            patternsOk = patternsOk && ! dView.isPatternsButtonVisibleForTest();
        } else {
            patternsOk = false;
        }

        auto* bTrack = projects.addMidiTrack("Editor Patterns Visibility Bass");
        auto* bClip = bTrack != nullptr ? insertPlayer(*bTrack, "bass", 30) : nullptr;
        if (bClip != nullptr) {
            SessionPlayerEditorView bView(session, *bClip, laf);
            bView.setSize(960, 420);
            bView.setViewTabForTest(0);
            patternsOk = patternsOk && ! bView.isPatternsButtonVisibleForTest();
            bView.setViewTabForTest(1);
            patternsOk = patternsOk && ! bView.isPatternsButtonVisibleForTest();
        } else {
            patternsOk = false;
        }

        check("PlayerEditor_PatternsButtonOnlyVisibleOnDrummerMain", patternsOk);
    }

    // 42. Regression: responsive header prevents Follow clipping at narrow widths, and main knobs disable floating popup collision.
    {
        bool ok = false;
        auto* bTrack = projects.addMidiTrack("Editor Responsive Header Bass");
        auto* bClip = bTrack != nullptr ? insertPlayer(*bTrack, "bass", 35) : nullptr;
        if (bClip != nullptr) {
            SessionPlayerEditorView bView(session, *bClip, laf);
            ok = bView.mainKnobsSuppressValuePopupForTest();
            for (const int testWidth : { 720, 900, 1280 }) {
                bView.setSize(testWidth, 300);
                bView.resized();
                ok = ok && bView.headerFitsBoundsForTest();
            }
        }
        check("PlayerEditor_NarrowHeaderFitsAndKnobsDisableRedundantPopup", ok);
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
            session.getProjectController().deleteTrack(*track);
        for (auto it = folders.rbegin(); it != folders.rend(); ++it)
            session.getProjectController().deleteTrack(**it);
    }

    edit.getUndoManager().clearUndoHistory();
}

} // namespace kantus::tests
