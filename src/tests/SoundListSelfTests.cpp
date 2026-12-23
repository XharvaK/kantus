#include "tests/SoundListSelfTests.h"

#include "engine/AppPaths.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPresets.h"
#include "engine/ProjectController.h"
#include "engine/SketchPreviewPlayer.h"
#include "engine/SoundPreviews.h"
#include "engine/TickSoftener.h"
#include "engine/UndoScope.h"
#include "engine/WavFiles.h"
#include "tests/FakeKomitesEngine.h"
#include "ui/KomitesUiModel.h"
#include "ui/MainComponent.h"
#include "ui/NewTracksDialog.h"
#include "ui/SoundPicker.h"

namespace kantus::tests {

namespace {

using namespace kantus::komites;
namespace te = tracktion;
using State = KomitesController::PlayerState;

bool waitFor (const std::function<bool()>& ready, int timeoutMs = 8000)
{
    const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;

    while (! ready())
    {
        if ((juce::int32) (end - juce::Time::getMillisecondCounter()) <= 0)
            return false;

        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    }

    return true;
}

void theList (const std::function<void (const juce::String&, bool)>& check)
{
    const juce::StringArray parts { "bass", "drums", "other", "bass+drums", "bass+other", "drums+other", "bass+drums+other" };
    const auto families = KomitesPresets::families();
    juce::StringArray ids, names, words;
    int magentas = 0;
    bool sound = true, tokens = true;

    for (int i = 0; i < KomitesPresets::count(); ++i)
    {
        const auto& preset = KomitesPresets::all()[i];
        sound = sound && ids.addIfNotAlreadyThere (preset.id) && names.addIfNotAlreadyThere (preset.label)
                && words.addIfNotAlreadyThere (preset.prompt) && (preset.role.isEmpty() || parts.contains (preset.role))
                && KomitesPresets::find (preset.id) == &preset;
        magentas += preset.isMagentas() ? 1 : 0;
        tokens = tokens && (preset.tokens.isEmpty() ? preset.styleLevels == 6 : preset.tokens.size() == 12 && preset.styleLevels == 12);

        for (const auto token : preset.tokens)
            tokens = tokens && token >= 0 && token < 1024;
    }

    check ("sounds: every one has an id, a name and words of its own, and a part Magenta knows", sound);
    check ("sounds: 44 of Magenta's own, each with its 12 tokens (" + juce::String (magentas) + ")", tokens && magentas == 44);
    check ("sounds: ours come first, so a plain bass is still the electric one",
           KomitesPresets::firstForRole ("bass")->id == "bass_electric" && KomitesPresets::firstForRole ("drums")->id == "drums_acoustic"
               && KomitesPresets::firstForFamily ("Keys")->id == "keys_rhodes" && families[0] == "Bass");

    const auto named = [] (const char* said) { const auto* p = KomitesPresets::named (said); return p != nullptr ? p->id : juce::String(); };
    check ("sounds: one is found by its name inside a sentence",
           named ("add a dreamy music box please") == "mal_musicbox" && named ("a 303 acid bass") == "bass_acid"
               && named ("late-night deep house") == "band_deephouse" && named ("some boxes") == "");
}

void theState (const std::function<void (const juce::String&, bool)>& check)
{
    const auto& box = *KomitesPresets::find ("mal_musicbox");
    State state;
    state.listensTo = { "12" };
    state.follow = 1.1f;
    state.styleClip = "some.wav";
    state.useSound (box);
    check ("sounds: another sound brings its part, words and tokens, and leaves how the player plays",
           state.role == "other" && state.styleText == box.prompt && state.styleTokens == box.tokens && state.styleLevels == 12
               && state.follow == 1.1f && state.listensTo[0] == "12" && state.styleClip.isEmpty()
               && ! state.needsWordsRead() && ! state.needsEnergyWordsRead());

    state.useWords ("a rusty music box");
    check ("sounds: other words are read as words", state.styleTokens.isEmpty() && state.styleLevels == 6 && state.needsWordsRead()
                                                       && state.needsEnergyWordsRead() && ui::soundName (state) == "Its own sound");
    state.useWords (box.prompt);
    check ("sounds: its own words bring the sound back",
           state.styleTokens == box.tokens && state.styleLevels == 12 && ui::soundName (state) == "Dreamy Music Box");

    // On a track, with Magenta told.
    AudioSession session (false);
    auto& service = *session.getKomitesService();
    auto& controller = *session.getKomitesController();
    const auto asked = service.getEmbedRequestsForTesting().size();
    auto* track = controller.createPlayer ("rhythm_funk", {});
    const auto made = track != nullptr ? controller.getState (*track) : std::nullopt;
    check ("sounds: a player made with one of Magenta's own has nothing to read",
           made.has_value() && made->role == "bass+drums" && made->styleTokens.size() == 12 && track->getName() == "70s Funk"
               && service.getEmbedRequestsForTesting().size() == asked);

    if (made.has_value())
    {
        auto other = *made;
        other.useSound (*KomitesPresets::find ("tex_rain"));
        controller.setState (*track, other, KomitesController::Undo::newStep, "Change Sound");
        const auto now = controller.getState (*track);
        check ("sounds: changing to another of them has nothing to read either",
               now.has_value() && now->styleTokens == KomitesPresets::find ("tex_rain")->tokens
                   && now->lowTokens.size() == 12 && ! now->needsEnergyWordsRead());

        other.styleText = "rain on a tin roof";
        controller.setState (*track, other, KomitesController::Undo::newStep, "Change Style");
        const auto typed = controller.getState (*track);
        check ("sounds: typing over the words does",
               typed.has_value() && typed->styleTokens.isEmpty() && typed->styleLevels == 6 && typed->needsEnergyWordsRead());
    }
}

void savedOnes (const std::function<void (const juce::String&, bool)>& check)
{
    KomitesPresets::reloadOwn();
    check ("saved sounds: none to begin with", KomitesPresets::own().empty());

    State state = State::fromPreset (*KomitesPresets::find ("bass_acid"));
    state.follow = 1.5f;
    state.variation = 1.2f;
    const auto id = KomitesPresets::save (state.toSound ("  My acid  "));
    const auto second = KomitesPresets::save (State::fromPreset (*KomitesPresets::find ("bass_slap")).toSound ("Plain slap"));
    KomitesPresets::reloadOwn();
    const auto* mine = KomitesPresets::find (id);
    check ("saved sounds: it is there after a restart, the newest first",
           mine != nullptr && KomitesPresets::own().size() == 2 && KomitesPresets::own().front()->id == second
               && mine->label == "My acid" && mine->own && mine->tokens == KomitesPresets::find ("bass_acid")->tokens
               && std::abs (mine->follow - 1.5f) < 1.0e-4f && mine->styleLevels == 12);

    State player;
    player.follow = 0.2f;

    if (mine != nullptr)
        player.useSound (*mine);

    check ("saved sounds: it brings its amounts along", std::abs (player.follow - 1.5f) < 1.0e-4f && std::abs (player.variation - 1.2f) < 1.0e-4f);
    check ("saved sounds: another name", KomitesPresets::rename (id, "Squelch") && KomitesPresets::find (id) == mine
                                            && KomitesPresets::named ("give me squelch") == mine && ! KomitesPresets::rename (id, " ")
                                            && ! KomitesPresets::rename ("bass_slap", "Mine"));
    check ("saved sounds: gone, and the built-in ones can't go",
           KomitesPresets::remove (id) && KomitesPresets::find (id) == nullptr && ! KomitesPresets::remove ("bass_slap"));

    AppPaths::roamingDir().getChildFile ("Magenta sounds.json").replaceWithText ("{ not json");
    KomitesPresets::reloadOwn();
    check ("saved sounds: a broken file is an empty list", KomitesPresets::own().empty());
    AppPaths::roamingDir().getChildFile ("Magenta sounds.json").deleteFile();
    KomitesPresets::reloadOwn();
}

/** A quiet pad with ticks on the beats, as Magenta plays them, and plucks beside and on the beat. */
void ticks (const std::function<void (const juce::String&, bool)>& check)
{
    for (const double rate : { 48000.0, 44100.0 })
    {
        juce::AudioBuffer<float> pad (2, (int) (4.0 * rate));

        for (int i = 0; i < pad.getNumSamples(); ++i)
            for (int channel = 0; channel < 2; ++channel)
                pad.setSample (channel, i, 0.05f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * i / rate));

        const auto add = [&pad, rate] (double seconds, double decay, float level)
        {
            for (int i = 0; i < (int) (0.3 * rate); ++i)
                for (int channel = 0; channel < 2; ++channel)
                    pad.addSample (channel, (int) (seconds * rate) + i,
                                   level * (float) (std::exp (-i / (decay * rate)) * std::sin (juce::MathConstants<double>::twoPi * 2400.0 * i / rate)));
        };

        add (1.0, 0.0005, 0.9f);  // a tick on a beat
        add (1.503, 0.0005, 0.9f); // and a little late
        add (2.25, 0.0005, 0.9f); // between the beats: not ours to touch
        add (3.0, 0.05, 0.6f);    // a plucked string on a beat
        const juce::AudioBuffer<float> before (pad);
        const int held = softenTicks (pad, rate, { 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 });

        const auto peak = [&pad, rate] (double seconds) { return pad.getMagnitude ((int) ((seconds - 0.005) * rate), (int) (0.02 * rate)); };
        const auto same = [&] (double from, double to)
        {
            for (int i = (int) (from * rate); i < (int) (to * rate); ++i)
                if (pad.getSample (0, i) != before.getSample (0, i))
                    return false;

            return true;
        };

        check ("ticks: held down on the beat at " + juce::String (rate, 0) + " (" + juce::String (held) + ", " + juce::String (peak (1.0), 3) + ")",
               held == 2 && peak (1.0) < 0.12f && peak (1.503) < 0.12f);
        check ("ticks: plucks and everything else are left alone at " + juce::String (rate, 0),
               same (0.0, 0.99) && same (1.02, 1.49) && same (1.52, 4.0) && peak (2.25) > 0.5f);
    }

    juce::AudioBuffer<float> silence (2, 48000), nothing;
    silence.clear();
    check ("ticks: silence and no audio at all are fine", softenTicks (silence, 48000.0, { 0.5 }) == 0 && softenTicks (nothing, 48000.0, { 0.5 }) == 0);
}

void listening (const std::function<void (const juce::String&, bool)>& check)
{
    const auto& vibes = *KomitesPresets::find ("mal_vibes");
    const auto& kit = *KomitesPresets::find ("drums_rock");
    AudioSession session (false);
    auto& service = *session.getKomitesService();
    auto& player = session.getSketchPreviewPlayer();
    player.setTestMode (true);
    FakeKomitesEngine fake;
    juce::String error;
    const bool ready = service.startWithChannelsOnlyForTesting (error) && service.getClient() != nullptr
                       && fake.start (service.getClient()->getMappingName(), service.getClient()->getEventName(),
                                      service.getClient()->getPipeName(), {}, error)
                       && waitFor ([&] { return service.getStatus().state == KomitesEngineService::State::ready; });
    check ("listening: the pretend Magenta is up", ready);

    if (ready)
    {
        SoundPreviews previews (session);
        int changes = 0;
        previews.onChange = [&changes] { ++changes; };
        previews.listen (vibes);
        check ("listening: the first time Magenta makes it", previews.getState() == SoundPreviews::State::making
                                                                 && previews.getSoundId() == vibes.id && ! SoundPreviews::isMade (vibes));
        const bool played = waitFor ([&] { return previews.getState() == SoundPreviews::State::playing; });
        juce::AudioBuffer<float> phrase;
        double rate = 0.0;
        const bool kept = readWav (SoundPreviews::fileFor (vibes), phrase, rate);
        check ("listening: then it plays, and is kept (" + previews.getError() + ")",
               played && kept && changes >= 2
                   && std::abs (phrase.getNumSamples() / rate - SoundPreviews::kPhraseSeconds) < 0.02
                   && phrase.getMagnitude (0, phrase.getNumSamples()) <= 0.9f && rmsOf (phrase) > 0.02f);

        previews.listen (vibes);
        check ("listening: once more stops it", previews.getState() == SoundPreviews::State::idle && ! player.isPlaying());

        previews.listen (kit);
        previews.listen (vibes);
        check ("listening: another sound takes over at once when it is kept",
               previews.getState() == SoundPreviews::State::playing && previews.getSoundId() == vibes.id && ! service.isRendering());
        previews.stop();
    }

    service.stopEngine();
    fake.stop();

    {
        SoundPreviews previews (session);
        previews.listen (vibes);
        check ("listening: a kept one needs no Magenta", previews.getState() == SoundPreviews::State::playing);

        auto other = vibes;
        other.follow = 1.0f;
        // A pad, the same with clicks of its own, and one that rests half the time: all equally loud.
        juce::StringArray levels;
        bool even = true;
        for (const int kind : { 0, 1, 2 })
        {
            juce::AudioBuffer<float> pad (2, 48000 * 7);
            for (int i = 0; i < pad.getNumSamples(); ++i)
                for (int channel = 0; channel < 2; ++channel)
                    pad.setSample (channel, i, kind == 2 && (i / 48000) % 2 == 1 ? 0.0f
                                                                                 : 0.02f * (float) std::sin (i * 0.03)
                                                                                       + (kind == 1 && i % 57600 < 80 ? 0.4f : 0.0f));
            even = SoundPreviews::evenLoudness (pad, 48000.0) && even && pad.getMagnitude (0, pad.getNumSamples()) <= 0.9f;
            const auto level = juce::Decibels::gainToDecibels (SoundPreviews::loudPartOf (pad, 48000.0));
            levels.add (juce::String (level, 1));
            even = even && std::abs (level + 18.4) < 1.5;
        }
        juce::AudioBuffer<float> silence (2, 48000);
        silence.clear();
        check ("listening: every phrase is equally loud (" + levels.joinIntoString (", ") + " dB)",
               even && ! SoundPreviews::evenLoudness (silence, 48000.0));
        check ("listening: other amounts are another phrase", SoundPreviews::fileFor (other) != SoundPreviews::fileFor (vibes));
    }

    check ("listening: closing the window stops it", ! player.isPlaying());
    player.setTestMode (false);
}

void theWindows (const std::function<void (const juce::String&, bool)>& check)
{
    AudioSession session (false);
    session.getProjectController().resetToEmptyProject (session.getPluginHostManager(), ProjectController::FirstTracks::none);
    NormaLookAndFeel laf;
    SoundPicker picker (&session, laf);
    picker.setSize (680, 480);
    auto& cards = picker.getCards();
    bool apart = true;

    for (auto* one : cards.getChildren())
        for (auto* other : cards.getChildren())
            apart = apart && (one == other || ! one->isVisible() || ! other->isVisible() || ! one->getBounds().intersects (other->getBounds()));

    check ("sound cards: the search, the groups and the cards don't cover each other", apart && cards.getNumChildComponents() > 3);
    const int everything = cards.getShownForTest().size();
    cards.search ("funk bass");
    const auto found = cards.getShownForTest();
    check ("sound cards: every word has to fit (" + found.joinIntoString (", ") + ")",
           everything == KomitesPresets::count() && found.contains ("70s Funk") && found.contains ("Slap Bass") && ! found.contains ("Funk Guitar"));

    juce::String chosen;
    picker.onChoose = [&chosen] (const juce::String& id) { chosen = id; };
    cards.search ("music box");
    cards.getSearchField()->onReturnKey();
    check ("sound cards: Return takes the first one found", chosen == "mal_musicbox");
    cards.search ("zzz");
    check ("sound cards: nothing fits", cards.getShownForTest().isEmpty());
    picker.choose ("bass_slap");
    check ("sound cards: choosing one from outside ends the search", cards.getShownForTest().size() == everything);

    int lists = 0;
    picker.onListChanged = [&lists] { ++lists; };
    picker.save (State::fromPreset (*KomitesPresets::find ("tex_pipes")).toSound ({}));
    picker.answerForTest ("");
    const bool wantsName = KomitesPresets::own().empty();
    picker.answerForTest ("Church");
    const auto id = picker.getChosen();
    check ("sound cards: a saved one is named, chosen and first",
           wantsName && lists == 1 && KomitesPresets::own().size() == 1 && cards.getShownForTest()[0] == "Church" && cards.getGroups()[0] == "Mine");
    picker.renameForTest (id);
    picker.answerForTest ("Chapel");
    check ("sound cards: renamed", cards.getShownForTest()[0] == "Chapel" && picker.getChosen() == id);
    picker.removeForTest (id);
    const auto question = picker.getLineForTest();
    picker.answerForTest ({});
    check ("sound cards: deleted after a question", question.startsWith ("Delete Chapel?") && KomitesPresets::own().empty()
                                                       && cards.getShownForTest().size() == everything);

    // New Track knows the parts.
    NewTracksOptions options;
    options.session = &session;
    options.initialKind = NewTracksRequest::Kind::komitesPlayer;
    NewTracksDialog dialog (options, laf, [] (const NewTracksRequest&) {});
    dialog.selectKomitesPresetForTest ("band_citypop");
    check ("new track: a sound for the whole band says so",
           dialog.getPartForTest() == "The whole band" && dialog.getRequestForTest().komitesRole == "bass+drums+other");

    // Commands know the sounds by id and by name.
    CommandService commands (session);
    const auto run = [&commands] (const char* id, const char* json) { return commands.execute (id, juce::JSON::parse (json)); };
    const auto saved = KomitesPresets::save (State::fromPreset (*KomitesPresets::find ("bass_acid")).toSound ("Squelch"));
    run ("live.create", R"({"preset": "squelch"})");
    const auto players = session.getKomitesController()->getPlayerTracks();
    check ("commands: a saved sound by its name",
           players.size() == 1 && players[0]->getName() == "Squelch"
               && session.getKomitesController()->getState (*players[0])->presetId == saved
               && juce::JSON::toString (session.getKomitesController()->applyCommand ("live.status", {})).contains (saved));

    if (! players.isEmpty())
    {
        const auto id = players[0]->itemID.toString();
        run ("live.set", (R"({"trackId": ")" + id + R"(", "preset": "mal_musicbox", "follow": 1.25})").toRawUTF8());
        const auto now = session.getKomitesController()->getState (*players[0]);
        check ("commands: another sound, and what else was asked",
               now->presetId == "mal_musicbox" && now->follow == 1.25f && now->styleTokens.size() == 12
                   && players[0]->getName() == "Dreamy Music Box");
        const auto before = now->toValueTree();
        run ("live.set", (R"({"trackId": ")" + id + R"(", "preset": "nope"})").toRawUTF8());
        check ("commands: an unknown sound changes nothing",
               session.getKomitesController()->getState (*players[0])->toValueTree().isEquivalentTo (before));
    }

    KomitesPresets::remove (saved);

    // And a player gets another one.
    MainComponent view (session);
    view.setHeadlessDialogMode (true);
    view.setSize (1440, 900);
    auto& edit = session.getEdit();
    auto* track = session.getKomitesController()->createPlayer ("bass_electric", {});
    undo::clearHistory (edit);

    if (track != nullptr)
    {
        const auto stateOf = [&] { return session.getKomitesController()->getState (*track)->presetId; };
        view.giveSoundForTest (track->itemID, "bass_acid");
        const bool changed = stateOf() == "bass_acid" && track->getName() == "303 Acid Bass";
        const bool oneStep = edit.getUndoManager().getUndoDescriptions() == juce::StringArray { "Change Sound" };
        edit.undo();
        check ("a player's sound: it changes, its name goes along, and one Undo takes both back",
               changed && oneStep && stateOf() == "bass_electric" && track->getName() == "Electric Bass");

        track->setName ("Grandpa");
        view.giveSoundForTest (track->itemID, "bass_acid");
        check ("a player's sound: a name you gave stays", track->getName() == "Grandpa" && stateOf() == "bass_acid");
    }
    else
    {
        check ("a player's sound: there is a player", false);
    }
}

} // namespace

void runSoundListSelfTests (const std::function<void (const juce::String&, bool)>& check)
{
    theList (check);
    theState (check);
    savedOnes (check);
    ticks (check);
    listening (check);
    theWindows (check);
}

} // namespace kantus::tests
