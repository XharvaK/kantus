#include "tests/PlainRequestSelfTests.h"

#include "dsp/StudioReverbPlugin.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/PlainRequest.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "ui/AskLineComponent.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <algorithm>
#include <tracktion_engine/tracktion_engine.h>

namespace te = tracktion;

namespace kantus::tests {

namespace {

/** A song with four tracks and four sections; bar 9 is where the playhead stands. */
SongFacts smallSong()
{
    SongFacts facts;
    facts.tracks = { { "1", "Drums", true, false, false, -3.0f, 0.0f },
                     { "2", "Funky Bass", true, false, false, 0.0f, 0.0f },
                     { "3", "Lead Vocals", false, true, false, -6.0f, 0.0f },
                     { "4", "Guitar 1", false, false, true, 0.0f, 0.0f },
                     { "5", "Guitar 2", false, false, false, 0.0f, 0.0f },
                     { "6", "Night Rhodes", true, false, false, 0.0f, 0.0f, "Keys Electric Pianos" } };
    facts.sections = { { 1, "Intro", 0.0, 16.0 }, { 2, "Verse", 16.0, 48.0 }, { 3, "Chorus", 48.0, 80.0 }, { 4, "Verse", 80.0, 112.0 } };
    facts.selectedTrackId = "2";
    facts.selectedRegions = { { "r1", 16.0 } };
    facts.magentaWrites = true;
    using There = SongFacts::Track::InSection; // has music, sounds, rests, energy
    facts.tracks[0].inSections = { There { true, false, true, 0 }, There { true, true, false, 1 }, There { true, true, false, 2 }, There { true, true, false, 1 } };
    facts.tracks[1].inSections = { There { true, true, false, 0 }, There { true, true, false, 1 }, There { false, false, false, 2 }, There { true, true, false, 1 } };
    facts.tracks[2].inSections = { There {}, There { true, true }, There { true, true }, There { true, true } };
    facts.tracks[3].inSections = { There { true, false }, There { true, true }, There { true, true }, There { true, true } };
    facts.tracks[4].inSections = { There {}, There {}, There { true, true }, There {} };
    facts.tracks[5].inSections = { There { true, true, false, 0 }, There { false, false, false, 1 }, There { true, true, false, 2 }, There { true, true, false, 1 } };
    // The guitars and the vocals are recordings; the vocals have reverb and Guitar 2 a volume curve.
    for (auto& track : facts.tracks) {
        track.hasAudio = ! track.player;
        track.startBeat = track.id == "5" ? 48.0 : 0.0;
        track.endBeat = track.id == "5" ? 80.0 : 112.0;
    }
    facts.tracks[0].plays = "Drums";
    facts.tracks[0].style = "acoustic kit, busy, many notes";
    facts.tracks[1].plays = "Bass";
    facts.tracks[1].style = "electric bass";
    facts.tracks[2].effects.add(StudioReverbPlugin::xmlTypeName);
    facts.tracks[4].volumeDrawn = true;
    facts.chords = { { "c1", "Am", 0.0, 4.0 }, { "c2", "F", 4.0, 4.0 }, { "c3", "C", 8.0, 4.0 }, { "c4", "G", 12.0, 4.0 } };
    facts.buses = { { "Plate", 3 } };
    facts.masterVolumeDb = -1.0;
    facts.hasMixA = true;
    facts.keyRoot = 9;
    facts.keyIsMinor = true;
    facts.tempo = 100.0;
    facts.playheadBeat = 32.0;
    facts.nextChordBeat = 16.0;
    facts.musicEndBeat = 112.0;
    facts.hasMusic = [](double from, double to) { return from < 112.0 && to > 0.0; };
    facts.beatForBar = [](int bar) { return (bar - 1) * 4.0; };
    facts.barForBeat = [](double beat) { return static_cast<int>(beat / 4.0) + 1; };
    facts.secondsForBeat = [](double beat) { return beat * 0.6; };
    facts.findSound = [](const juce::String& words) -> std::optional<SongFacts::Sound> {
        return words == "piano" || words == "strings" ? std::optional<SongFacts::Sound>(SongFacts::Sound { "p", "Warm " + words })
                                                      : std::nullopt;
    };
    return facts;
}

struct Example {
    const char* words;
    const char* says;
};

/** The song is like that already. */
constexpr Example kAlready[] {
    { "make the chorus feel bigger", "The players are as full as they get in the Chorus already. Try \"add claps in the Chorus\"." },
    { "make the intro calmer", "The players are as calm as they get in the Intro already. Try \"no Night Rhodes in the Intro\"." },
    { "no drums in the intro", "Drums are silent in the Intro already." },
    { "guitar 1 plays in the verse", "Guitar 1 plays in the Verse (bar 5) already." },
    { "copy bars 1 to 4 to bar 3", "A copy of bars 1 to 4 can't start in bar 3, in the middle of it." },
    { "copy bars 40 to 44 to bar 1", "Nothing plays in bars 40 to 44." },
    { "what key is this in", "The song is in A minor, going by its chords." },
    { "change the key to A minor", "The song is in A minor already." },
    { "change the key to C major", "The song is in A minor already, which has the same notes as C major." },
    { "what are the chords in the intro", "Intro: Am F C G" },
    { "which chords are in the chorus", "There are no chords in the Chorus." },
    { "no reverb on guitar 1", "Guitar 1 has no reverb." },
    { "make the intro four bars long", "Intro is 4 bars long already." },
    { "how long is the song", "The song is 1:07 long, 28 bars." },
    { "how many bars is the chorus", "Chorus is 8 bars long, bars 13 to 20." },
    { "how long is the intro", "Intro is 4 bars long, bars 1 to 4." },
    { "the bass comes in at the intro", "Funky Bass comes in at the Intro already." },
    { "start with the intro", "Intro comes first already." },
    { "let the drums start in the verse", "Drums come in at the Verse (bar 5) already." },
    { "join these", "Select the regions first: hold Shift and click each of them." },
    { "use the chorus chords in the verse", "There are no chords in Chorus to copy." },
    { "make the song longer", "Which part? Try \"play the verse twice\" or \"copy the intro to the end\"." },
    { "make it shorter", "Which part? Try \"make the verse shorter\" or \"end the song after bar 32\"." },
    // What isn't there.
    { "use the intro chords in the bridge", "There is no Bridge in the song yet. Try \"add a bridge\"." },
    { "make the outro 8 bars", "There is no Outro in the song yet. Try \"add an outro\"." },
    { "move this to bar 5", "The selected region is there already." },
    { "go to the bridge", "There is no Bridge in the song yet. Try \"add a bridge\"." },
    { "only drums in the outro", "There is no Outro in the song yet. Try \"add an outro\"." },
    { "delete the second chorus", "There is no second Chorus in the song." },
    { "loop verse 3", "There is no Verse 3 in the song." },
    { "bring in the bass in the third verse", "There is no third Verse in the song." },
    { "mute the organ", "There is no organ in the song yet." },
    { "mute the synth", "There is no synth in the song yet. Try \"add a synth\"." },
    { "more reverb on the strings", "There are no strings in the song yet. Try \"add strings\"." },
    { "the piano is too loud in the bridge", "There is no Bridge in the song yet. Try \"add a bridge\"." },
    { "the organ is too loud in the bridge", "There is no organ in the song yet." },
    { "pan the guitar left", "Which one: Guitar 1 or Guitar 2? Say its name, or click it first." },
    { "where am I", "You are at bar 9, in Verse." },
    { "what's the tempo", "The tempo is 100." },
    { "who plays in the intro", "The Intro: Funky Bass and Night Rhodes." },
    { "what's in the song", "Drums, Funky Bass, Lead Vocals, Guitar 1, Guitar 2 and Night Rhodes. Intro, Verse, Chorus, Verse. 100 BPM, A minor." },
    { "count in off", "The count-in is off already." },
    { "no fade out", "Funky Bass has one volume all along already." },
    { "remove the fade at the end of the song", "The song has no fades." },
};

constexpr Example kUnderstood[] {
    // The order of the song, and its chords.
    { "start with the chorus", "Move Chorus to the start" },
    { "put the chorus first", "Move Chorus to the start" },
    { "end with the chorus", "Move Chorus to the end" },
    { "swap the intro and the chorus", "Swap Intro and Chorus" },
    { "switch the chorus with the intro", "Swap Intro and Chorus" },
    { "make the chorus F G Em Am", "Write F G Em Am in bars 13 to 20" },
    { "change the chorus to F G", "Write F G in bars 13 to 20" },
    { "use the intro chords in the chorus", "Use the chords of Intro in Chorus" },
    { "the chorus has the same chords as the intro", "Use the chords of Intro in Chorus" },
    { "same chords in the chorus as in the intro", "Use the chords of Intro in Chorus" },
    { "copy the chords from the intro to the chorus", "Use the chords of Intro in Chorus" },
    { "less busy bass in the verse", "Let Funky Bass play calmer in Verse (bar 5)" },
    { "bigger drums in the verse", "Let Drums play fuller in Verse (bar 5)" },
    { "the drums come in at the intro", "Bring Drums in at Intro" },
    { "record me over the chorus", "Record from Chorus" },
    { "record guitar 1 from the verse", "Record Guitar 1 from Verse" },
    { "record the vocals again in the chorus", "Record Lead Vocals from Chorus" },
    { "move this to bar 9", "Move the selected region to bar 9" },
    { "copy it to the chorus", "Copy the selected region to Chorus" },
    { "move this region here", "Move the selected region to the playhead" },
    { "delete this", "Delete the selected region" },
    { "duplicate it", "Duplicate the selected region" },
    { "cut here", "Split at the playhead" },
    { "call this song Summer Rain", "Save the song as \"Summer Rain\"" },
    { "save it as Night Drive", "Save the song as \"Night Drive\"" },
    { "the song is called blue", "Save the song as \"Blue\"" },
    { "bounce the song as mp3", "Make a quick MP3 of the song" },
    { "send it to my phone", "Make a quick MP3 of the song" },
    // A recording on another instrument.
    { "turn guitar 1 into a saxophone", "Have Magenta play Guitar 1 as saxophone" },
    { "make guitar 1 sound like a violin", "Have Magenta play Guitar 1 as violin" },
    { "I want guitar 1 to be a trumpet", "Have Magenta play Guitar 1 as trumpet" },
    { "replace guitar 1 with an upright bass", "Have Magenta play Guitar 1 as upright bass" },
    { "change guitar 1 to slap bass", "Have Magenta play Guitar 1 as slap bass" },
    { "have Magenta play guitar 1 on a cello", "Have Magenta play Guitar 1 as cello" },
    { "let a cello play the guitar 1 part", "Have Magenta play Guitar 1 as cello" },
    { "double the vocals with a choir", "Have Magenta double Lead Vocals as choir" },
    { "add a cello that plays the same as guitar 1", "Have Magenta double Guitar 1 as cello" },
    { "swing the drums", "Let Drums play with more swing" },
    { "straighten the drums", "Let Drums play straighter" },
    { "make the drums sound like an 808", "Let Drums play 808" },
    // What is there already is meant.
    { "record the vocals again", "Get Lead Vocals ready to record" },
    { "record another vocal", "Add an audio track \"Vocals\", ready to record" },
    { "add backing vocals", "Add an audio track \"Backing Vocals\", ready to record" },
    { "record from the chorus", "Record from Chorus" },
    { "play the last 4 bars", "Play from bar 25" },
    { "go to the end", "Go to the end" },
    { "put it in G", "Move the song to G minor" },
    { "it's too high for me to sing", "Move the song down 2 semitones, to G minor" },
    { "I can't hear guitar 1", "Make Guitar 1 3 dB louder" },
    { "I can't hear the vocals", "Unmute Lead Vocals" },
    { "dry vocals", "Take the reverb off Lead Vocals" },
    { "take the harshness off guitar 1", "Make Guitar 1 less harsh" },
    { "the mix sounds muddy", "Balance and master the song" },
    { "add slap bass in the chorus", "Add Magenta Slap Bass in Chorus" },
    // How loud, where.
    { "fade out at the end", "Fade out the song over bars 25 to 28" },
    { "fade out over the last 8 bars", "Fade out the song over bars 21 to 28" },
    { "fade in the song", "Fade in the song over bars 1 to 4" },
    { "fade guitar 2 out over two bars", "Fade out Guitar 2 over bars 19 to 20" },
    { "fade the drums in in the intro", "Fade in Drums over the Intro" },
    { "make the vocals louder in the chorus", "Make Lead Vocals 3 dB louder in Chorus" },
    { "drums a bit quieter in the verses", "Make Drums 1.5 dB quieter in Verse (bar 5) and Verse (bar 21)" },
    { "make the chorus 2 db louder", "Make Chorus 2 dB louder" },
    { "turn everything down a little", "Make the whole song 1.5 dB quieter" },
    // How it sounds.
    { "make the vocals brighter", "Make Lead Vocals brighter" },
    { "guitar 1 sounds muddy", "Make Guitar 1 less muddy" },
    { "the bass is too boomy", "Make Funky Bass less boomy" },
    { "cut the lows on guitar 1", "Cut the rumble under Guitar 1" },
    { "more bass on guitar 1", "Make Guitar 1 fuller" },
    { "more reverb on the vocals", "More reverb on Lead Vocals" },
    { "the vocals are too wet", "Less reverb on Lead Vocals" },
    { "take the reverb off the vocals", "Take the reverb off Lead Vocals" },
    { "wetter guitar 1", "Add reverb to Guitar 1" },
    { "compress the vocals", "Add compression to Lead Vocals" },
    { "sidechain the bass to the drums", "Let Funky Bass make room for Drums" },
    { "make room for the vocals in guitar 1", "Let Guitar 1 make room for Lead Vocals" },
    { "pan guitar 1 30 left", "Pan Guitar 1 left, 30 %" },
    { "vocals 20% right", "Pan Lead Vocals right, 20 %" },
    { "guitar 2 on the left", "Pan Guitar 2 left" },
    { "no drums", "Mute Drums" },
    { "mute everything except the drums", "Mute everything but Drums" },
    // Bars and lengths.
    { "insert 4 bars at bar 9", "Insert 4 empty bars at bar 9" },
    { "add 2 empty bars before the chorus", "Insert 2 empty bars at bar 13" },
    { "add 4 bars to the chorus", "Make Chorus 4 bars longer" },
    { "make the intro 8 bars long", "Make Intro 4 bars longer" },
    { "make the chorus 2 bars shorter", "Make Chorus 2 bars shorter" },
    { "cut the intro in half", "Make Intro 2 bars shorter" },
    { "chorus twice as long", "Play Chorus twice" },
    { "delete bars 9 to 12", "Delete bars 9 to 12" },
    { "delete the last bar of the intro", "Delete bar 4, in Intro" },
    { "remove the last 4 bars", "Delete bars 25 to 28" },
    { "end the song after the chorus", "Delete bars 21 to 28, so the song ends after bar 20" },
    { "end the song here", "Delete bars 9 to 28, so the song ends after bar 8" },
    { "add an outro", "Make room for Outro, 4 bars, at the end" },
    { "another chorus", "Copy Chorus to the end" },
    // Keys and chords.
    { "transpose up 2 semitones", "Move the song up 2 semitones, to B minor" },
    { "drop the key by a half step", "Move the song down 1 semitone, to G# minor" },
    { "transpose the song down a whole step", "Move the song down 2 semitones, to G minor" },
    { "key of E minor", "Move the song to E minor" },
    { "play it in F sharp minor", "Move the song to F# minor" },
    { "move guitar 1 up an octave", "Move Guitar 1 up an octave" },
    { "change the chord at bar 3 to Dm", "Change C in bar 3 to Dm" },
    { "change the second chord of the intro to Dm7", "Change F in bar 2 to Dm7" },
    { "chords in the chorus: F G Am", "Write F G Am in bars 13 to 20" },
    { "intro chords Am Dm E", "Write Am Dm E in bars 1 to 4" },
    { "chords for a sad song", "Write Am F C G in bars 5 to 12" },
    { "jazzy chords in the chorus", "Write Dm7 G7 Cmaj7 Am7 in bars 13 to 20" },
    { "a chord progression in E minor", "Write Em C G D in bars 5 to 12" },
    { "12 bar blues in A for the chorus", "Write A7 A7 A7 A7 D7 D7 A7 A7 E7 D7 A7 E7 in bars 13 to 24" },
    // Another take, in another way.
    { "another take of the bass", "Write another take of Funky Bass in Verse (bar 5)" },
    { "rewrite the drums in the chorus", "Write another take of Drums in Chorus" },
    { "I don't like the bass", "Write another take of Funky Bass in Verse (bar 5)" },
    { "make the drums simpler", "Let Drums play simpler" },
    { "the drums are too busy", "Let Drums play simpler" },
    { "make the drums tighter", "Let Drums play tighter" },
    { "use brushes", "Let Drums play with brushes" },
    { "let the bass walk", "Let Funky Bass play a walking line" },
    { "more swing on the drums", "Let Drums play with more swing" },
    { "more groove on the drums", "Let Drums play groovier" },
    { "make the drums bouncy", "Let Drums play bouncier" },
    { "more groove", "Let Funky Bass play groovier" }, // the selected one
    { "a bit funkier", "Let Funky Bass play funkier" },
    { "it needs more bounce", "Let Funky Bass play bouncier" },
    { "change night rhodes to something softer", "Let Night Rhodes play softer" },
    { "change the drums to something jazzy", "Let Drums play jazzier" },
    { "make the bass reggae", "Let Funky Bass play reggae" },
    { "replace the bass with an upright bass", "Let Funky Bass play like upright bass" },
    { "add claps in the chorus", "Add Magenta claps in Chorus" },
    { "add a pad in the verses", "Add Magenta pad in Verse (bar 5) and Verse (bar 21)" },
    { "add hi hats", "Add Magenta hi-hats" },
    { "add a soft shaker in the verses", "Add Magenta shaker, soft, in Verse (bar 5) and Verse (bar 21)" },
    { "add a sax", "Add Magenta sax" },
    { "remove the fade on guitar 2", "Take the volume curve off Guitar 2" },
    // Whole tracks.
    { "duplicate the bass", "Duplicate Funky Bass" },
    { "delete the drums", "Delete the track Drums" },
    { "remove both guitars", "Delete the tracks Guitar 1 and Guitar 2" },
    { "delete the chorus", "Delete Chorus with its music, bars 13 to 20" },
    { "tune the vocals", "Open Melodyne for Lead Vocals" },
    { "turn guitar 1 into notes", "Open Convert Audio for Guitar 1" },
    { "play guitar 1 on a piano", "Have Magenta play Guitar 1 as piano" },
    { "freeze the drums", "Freeze Drums" },
    { "save as summer song", "Save the song as \"Summer song\"" },
    { "count me in", "Count me in before recording" },
    { "zoom to fit", "Show the whole song" },
    { "call this track melody", "Rename Funky Bass to Melody" },
    { "copy bars 1 to 4 to bar 29", "Copy bars 1 to 4 to bar 29" },
    { "copy bars one to four to the end", "Copy bars 1 to 4 to bar 29" },
    { "repeat bars 5 to 8 at bar 9", "Copy bars 5 to 8 to bar 9, and move what is there 4 bars later" },
    { "copy bar 2 after the intro", "Copy bar 2 to bar 5, and move what is there 1 bar later" },
    { "repeat the chords", "Repeat the chords in bars 5 to 28" },
    { "same chords in the chorus", "Repeat the chords in bars 13 to 20" },
    { "keep the chords going until bar 8", "Repeat the chords in bars 5 to 8" },
    { "Tempo 92", "Set the tempo to 92" },
    { "please set the tempo to ninety two", "Set the tempo to 92" },
    { "Can you make it one hundred and five bpm?", "Set the tempo to 105" },
    { "one twenty bpm", "Set the tempo to 120" },
    { "a bit faster", "Set the tempo to 103" },
    { "slow it down", "Set the tempo to 94" },
    { "6/8", "Set the time signature to 6/8" },
    { "Drums a bit quieter", "Make Drums 1.5 dB quieter" },
    { "turn up the bass", "Make Funky Bass 3 dB louder" },
    { "turn the drums and the vocals down by 2 db", "Make Drums and Lead Vocals 2 dB quieter" },
    { "The guitars are too loud.", "Make Guitar 1 and Guitar 2 3 dB quieter" },
    { "make it louder", "Make Funky Bass 3 dB louder" },
    { "set guitar 1 to minus six db", "Set Guitar 1 to -6 dB" },
    { "master volume -3", "Set the master volume to -3 dB" },
    { "set the master to minus 2.5 db", "Set the master volume to -2.5 dB" },
    { "turn the master down", "Set the master volume to -4 dB" },
    { "stereo out up 2 db", "Set the master volume to 1 dB" },
    { "send the vocals to the plate", "Send Lead Vocals to Plate" },
    { "send guitar 1 to the reverb", "Add reverb to Guitar 1" },
    { "turn on low latency", "Turn Low Latency Mode on" },
    { "low latency mode on", "Turn Low Latency Mode on" },
    { "save this mix", "Save as Mix B" },
    { "add a limiter to the master", "Add a limiter to the Stereo Out" },
    { "mute the drums", "Mute Drums" },
    { "unmute the vocals", "Unmute Lead Vocals" },
    { "solo guitar 2", "Solo Guitar 2" },
    { "make the keys louder", "Make Night Rhodes 3 dB louder" },
    { "mute the electric piano", "Mute Night Rhodes" },
    { "turn off all solos", "Turn every solo off" },
    { "unsolo everything", "Turn every solo off" },
    { "pan the drums hard left", "Pan Drums all the way left" },
    { "put the vocals in the middle", "Pan Lead Vocals to the centre" },
    { "go to bar 12", "Go to bar 12" },
    { "play from the chorus", "Play from Chorus" },
    { "play the second verse", "Play from Verse" },
    { "back to the start", "Go to the start" },
    { "loop bars five to eight", "Cycle bars 5 to 8" },
    { "loop 5-8", "Cycle bars 5 to 8" },
    { "loop the chorus", "Cycle Chorus" },
    { "stop looping", "Turn the cycle off" },
    // At the playhead, over what is there; "add" and "more" go on after the last one.
    { "chords C Am F G", "Write C Am F G in bars 9 to 12" },
    { "add the chords C Am F G", "Write C Am F G in bars 5 to 8" },
    { "more chords: Dm G", "Write Dm G in bars 5 to 6" },
    { "Dm7 | G7 | Cmaj7 at bar 9", "Write Dm7 G7 Cmaj7 in bars 9 to 11" },
    { "chords am dm7 f g", "Write Am Dm7 F G in bars 9 to 12" },
    { "am f c g", "Write Am F C G in bars 9 to 12" },
    { "Set the chords to A minor, F major seven, B flat and G.", "Write Am Fmaj7 Bb G in bars 9 to 12" },
    { "Am F | C G/B at bar 3", "Write Am F | C G/B in bars 3 to 4" },
    { "Am F C G twice", "Write Am F C G Am F C G in bars 9 to 16" },
    { "chords Am F C G in the chorus", "Write Am F C G in bars 13 to 20" },
    { "Em C in bars 5 to 8", "Write Em C in bars 5 to 8" },
    { "chord E7 here", "Write E7 in bar 9" },
    { "a bassline that follows the drums", "Add Magenta bass" },
    { "add a funky guitar that locks in with the bass", "Add Magenta guitar, funky" },
    { "add keys that go with the song", "Add Magenta keys" },
    { "slower", "Set the tempo to 94" },
    { "add some reverb to the vocals", "Add reverb to Lead Vocals" },
    { "give the drums some compression", "Add compression to Drums" },
    { "add an echo", "Add echo to Funky Bass" },
    { "the chorus starts here", "Start the section \"Chorus\" at bar 9" },
    { "start the chorus here", "Start the section \"Chorus\" at bar 9" },
    { "chorus from bar 5", "Start the section \"Chorus\" at bar 5" },
    { "verse 2 at bar 17", "Start the section \"Verse 2\" at bar 17" },
    { "new bridge at bar 29", "Start the section \"Bridge\" at bar 29" },
    { "put an outro after the last verse", "Start the section \"Outro\" at bar 29" },
    // Sections with their music; "the verse" is the one at the playhead, or the first.
    { "copy the verse after the chorus", "Copy Verse (bar 5) after Chorus" },
    { "copy the chorus to the end", "Copy Chorus to the end" },
    { "add another chorus at the end", "Copy Chorus to the end" },
    { "play the chorus again at the end of the song", "Copy Chorus to the end" },
    { "repeat the second verse before the chorus", "Copy Verse (bar 21) before Chorus" },
    { "move the intro to the end", "Move Intro to the end" },
    { "move the chorus before the first verse", "Move Chorus before Verse (bar 5)" },
    { "play the chorus twice", "Play Chorus twice" },
    { "duplicate the intro", "Play Intro twice" },
    { "put a bridge after the chorus", "Make room for Bridge, 8 bars, after Chorus" },
    { "add a 4 bar break before the chorus", "Make room for Break, 4 bars, before Chorus" },
    { "add a new four bar pre-chorus before the chorus", "Make room for Pre chorus, 4 bars, before Chorus" },
    // Who plays where. In this song the drums rest in the intro and the guitar is muted there.
    { "no drums in the chorus", "Leave Drums out of Chorus" },
    { "take the vocals out of the second verse", "Leave Lead Vocals out of Verse (bar 21)" },
    { "leave the drums and the bass out of the verses", "Leave Drums and Funky Bass out of Verse (bar 5) and Verse (bar 21)" },
    { "Mute the drums in the chorus.", "Leave Drums out of Chorus" },
    { "the bass doesn't play in the intro", "Leave Funky Bass out of Intro" },
    { "let the drums rest in the chorus", "Leave Drums out of Chorus" },
    { "the drums sit out the chorus", "Leave Drums out of Chorus" },
    { "chorus without drums", "Leave Drums out of Chorus" },
    { "only the bass in the chorus", "Play only Funky Bass in Chorus" },
    { "just the bass and the drums in the chorus", "Play only Funky Bass and Drums in Chorus" },
    { "make the intro just the keys", "Play only Night Rhodes in Intro" },
    { "start with only the bass", "Play only Funky Bass in Intro" },
    { "the drums come in at the chorus", "Bring Drums in at Chorus" },
    { "bring the bass in at the second verse", "Bring Funky Bass in at Verse (bar 21)" },
    { "no bass until the chorus", "Bring Funky Bass in at Chorus" },
    { "bring the drums back in the intro", "Let Drums play in Intro" },
    { "drums play in the intro", "Let Drums play in Intro" },
    { "unmute guitar 1 in the intro", "Let Guitar 1 play in Intro" },
    { "everyone plays in the intro", "Let everyone play in Intro" },
    { "make the verses bigger", "Make Verse (bar 5) and Verse (bar 21) bigger" },
    { "Make the chorus a bit calmer", "Make Chorus calmer" },
    { "more energy in the first verse", "Make Verse (bar 5) bigger" },
    { "give the last verse less energy", "Make Verse (bar 21) calmer" },
    { "drums busier in the first verse", "Let Drums play fuller in Verse (bar 5)" },
    { "bass plays in the chorus", "Let Funky Bass play in Chorus" }, // it has no part there, so Magenta writes one
    { "rename the chorus to Big Hook", "Rename Chorus at bar 13 to Big Hook" },
    { "rename the drums to Big Kit", "Rename Drums to Big Kit" },
    { "call it Low End", "Rename Funky Bass to Low End" },
    { "make me a chill beat", "Add Magenta drums, chill" },
    { "Add a dreamy music box", "Add Magenta Dreamy Music Box" },
    { "give me the 303 acid bass at 124 bpm", "Add Magenta 303 Acid Bass, at 124 BPM" },
    { "add late-night deep house", "Add Magenta Late-Night Deep House" },
    { "change night rhodes to dreamy music box", "Change the sound of Night Rhodes to Dreamy Music Box" },
    { "make the night rhodes a pulsing analog bass", "Change the sound of Night Rhodes to Pulsing Analog Bass" },
    { "switch the Night Rhodes sound to Slap Bass", "Change the sound of Night Rhodes to Slap Bass" },
    { "add a funky slap bass at 96 bpm", "Add Magenta bass, funky slap, at 96 BPM" },
    { "I want a slow funk groove", "Add Magenta drums and bass, slow funk" },
    { "a jazz trio with drums, bass and electric piano", "Add Magenta drums, bass and keys, jazz trio electric piano" },
    { "add a softer bass", "Add Magenta bass, softer" },
    { "solo nothing", "Turn every solo off" },
    { "add a piano", "Add an instrument track: Warm piano" },
    { "add strings", "Add an instrument track: Warm strings" },
    { "record vocals", "Add an audio track \"Vocals\", ready to record" },
    { "add a guitar track", "Add an audio track \"Guitar\", ready to record" },
    { "let me hum a tune", "Hum a song" },
    { "master my song", "Balance and master the song" },
    { "Undo that", "Undo" },
    { "turn on the metronome", "Turn the metronome on" },
};

/** These need someone who understands the song, or name nothing in it. */
constexpr const char* kLeftAlone[] {
    "fade out before the chorus", "slow down before the chorus", "make the drums louder before the chorus", "only the drums before the chorus", "a crash on the chorus",
    "late-night deep house",
    "let the guitar be a trumpet", // which of the two
    "make the song 3 minutes long", "replace the trumpet with a violin", "let guitar 1 play the lead", "straighten the trumpet",
    "make the drums bigger", "vocals calmer in the verse", "no trumpet in the chorus", "no drums in the bridge",
    "only the trumpet in the intro", "the drums come in at the bridge",
    "remove the reverb from the trumpet", "drums and bass", "make everything better", "add a bass line that follows the guitar in the chorus", "mute the trumpet",
    "make the drums play half time in the verse", "tempo 900", "loop the bridge", "the chords are good",
    "why does the mix sound muddy", "copy the bridge after the chorus", "copy the verse", "louder", "the guitar", "drums", "make it better",
    "turn the guitar down", "add chorus to the trumpet", "write lyrics about rain", "go to the bridge", "chord", "am", "add", "a bad cafe",
    "add a bass that follows the trumpet", "chords for the trumpet", "chords Am F in the bridge", "a b",
    "delete the trumpet", "put the chorus after the intro", "move the chorus after the trumpet", "copy the drums to the end",
    "make the guitar wider", "color the drums red", "make the song longer", "half time", "write a song about summer", "find the tempo of guitar 1", "add reverb to everything", "duplicate the trumpet",
    "fade out the trumpet", "delete the bridge", "make the bridge shorter", "add a pad in the bridge", "another take of guitar 1", "make guitar 1 busier", "fix the timing of guitar 1",
    "how do I make the drums louder", "is the bass too loud",
};

juce::String chordAt(const tracktion::Edit& edit, double beat)
{
    for (const auto& chord : ChordController::getChords(edit))
        if (std::abs(chord.startBeat - beat) < 0.01)
            return chord.name;
    return {};
}

juce::var stepArg(const std::optional<PlainRequest>& request, int step, const char* name)
{
    return request.has_value() && step < static_cast<int>(request->steps.size()) ? request->steps[static_cast<std::size_t>(step)].args[name]
                                                                                : juce::var();
}

} // namespace

void runPlainRequestSelfTests(const std::function<void(const juce::String&, bool)>& check)
{
    const auto report = [&check](const juce::String& name, bool ok) { check("plain request: " + name, ok); };
    const auto song = smallSong();

    //==============================================================================
    for (const auto& example : kUnderstood) {
        const auto request = PlainRequest::understand(example.words, song);

        const auto got = request.has_value() ? request->says : juce::String("nothing");
        report("\"" + juce::String(example.words) + "\" reads as: " + example.says
                   + (got == example.says ? juce::String() : " (got " + got + ")"),
               got == example.says && ! request->steps.empty());
    }

    {
        const auto says = [](const juce::String& words, const SongFacts& facts) {
            const auto request = PlainRequest::understand(words, facts);
            return request.has_value() ? request->says : juce::String("nothing");
        };
        report("what is so already says so", says("low latency off", song) == "Low Latency Mode is off already."
                                                 && says("compare the mixes", song).startsWith("Save two mixes first")
                                                 && says("delete the empty tracks", song) == "No track is empty.");
        auto other = song;
        other.hasMixB = other.songFades = other.lowLatencyOn = true;
        other.tracks.push_back({ "8", "Take Ideas", false, false, false, 0.0f, 0.0f });
        report("two saved mixes can be compared", says("compare the mixes", other) == "Switch between Mix A and Mix B");
        report("a master volume that is drawn stays as drawn", says("master volume -3", other).startsWith("The song's volume is drawn"));
        report("low latency can be turned off", says("turn low latency off", other) == "Turn Low Latency Mode off");
        const auto gone = PlainRequest::understand("delete the empty tracks", other);
        report("only the empty track is deleted, and Enter is asked for", gone.has_value() && gone->says == "Delete the track Take Ideas"
                                                                              && gone->steps.size() == 1 && gone->asksFirst);
    }

    {
        // Notes on an instrument track: nothing to turn into notes, but Magenta can play them.
        auto withNotes = song;
        withNotes.tracks.push_back({ "7", "Church Bells", false, false, false, 0.0f, 0.0f });
        withNotes.tracks.back().hasNotes = true;
        for (const auto* words : { "play the church bells with magenta", "have magenta play the church bells", "play the church bells on another instrument",
                                   "turn the church bells into a real instrument" }) {
            const auto request = PlainRequest::understand(words, withNotes);
            const auto got = request.has_value() ? request->says : juce::String("nothing");
            report("\"" + juce::String(words) + "\" lets Magenta play the notes (" + got + ")", got == "Play It with Magenta: Church Bells");
        }
        // A sound from the library is there at once; what it doesn't have is Magenta's.
        withNotes.tracks.back().takesNotes = true;
        const auto known = PlainRequest::understand("replace the church bells with strings", withNotes);
        report("notes get another sound from the library", known.has_value() && known->says == "Change the sound of Church Bells to Warm strings"
                                                               && known->steps[0].id == "library.loadPatch");
        const auto unknown = PlainRequest::understand("replace the church bells with a tuba", withNotes);
        report("or Magenta's where it has none", unknown.has_value() && unknown->says == "Have Magenta play Church Bells as tuba");
        const auto both = PlainRequest::understand("double the church bells with a harp", withNotes);
        report("doubling keeps the part that is there", both.has_value() && static_cast<bool>(stepArg(both, 0, "keepOriginal"))
                                                           && ! static_cast<bool>(stepArg(unknown, 0, "keepOriginal")));
        const auto muted = PlainRequest::understand("play the church bells on a muted trumpet", withNotes);
        report("with the instrument named it starts at once: " + stepArg(muted, 0, "as").toString(),
               stepArg(muted, 0, "as").toString() == "muted trumpet" && muted->steps[0].id == "live.playAs" && muted->undoName.isEmpty());
        report("and none where none were said", stepArg(PlainRequest::understand("play the church bells on another instrument", withNotes), 0, "as").toString().isEmpty());

        withNotes.tracks.push_back({ "8", "Harp", false, false, false, 0.0f, 0.0f });
        withNotes.tracks.back().hasNotes = true;
        for (const auto* words : { "play everything with magenta", "have magenta play all the parts", "play the midi file with real instruments", "let magenta play the whole song" }) {
            const auto request = PlainRequest::understand(words, withNotes);
            const auto got = request.has_value() ? request->says : juce::String("nothing");
            const auto* ids = request.has_value() ? request->steps[0].args["trackIds"].getArray() : nullptr;
            report("\"" + juce::String(words) + "\" lets Magenta play every part (" + got + ")",
                   got == "Play the parts with Magenta: all 2" && ids != nullptr && ids->size() == 2 && request->steps[0].isMenuCommand);
        }
        const auto two = PlainRequest::understand("play the church bells and the harp with magenta", withNotes);
        report("or the two that are named", two.has_value() && two->says == "Play the parts with Magenta: Church Bells and Harp");
        const auto none = PlainRequest::understand("play everything with magenta", song);
        report("a song without MIDI says so", none.has_value() && none->nothingToDo);
    }

    for (const auto& example : kAlready) {
        const auto request = PlainRequest::understand(example.words, song);
        const auto got = request.has_value() ? request->says : juce::String("nothing");
        report("\"" + juce::String(example.words) + "\" is answered: " + example.says + (got == example.says ? juce::String() : " (got " + got + ")"),
               got == example.says && request->nothingToDo && request->steps.empty());
        // What it tells the user to try has to work.
        if (const auto hint = got.fromFirstOccurrenceOf("Try \"", false, false).upToFirstOccurrenceOf("\"", false, false); hint.isNotEmpty()) {
            const auto next = PlainRequest::understand(hint, song);
            report("and \"" + hint + "\" does something: " + (next.has_value() ? next->says : juce::String("nothing")),
                   next.has_value() && ! next->nothingToDo && ! next->steps.empty());
        }
    }

    for (const auto* words : kLeftAlone) {
        const auto request = PlainRequest::understand(words, song);
        // Kantus may say what is missing; the words go to Auris all the same.
        report("\"" + juce::String(words) + "\" is left to Auris (" + (request.has_value() ? request->says : juce::String("-")) + ")",
               ! request.has_value() || (request->nothingToDo && request->aurisMayKnow));
    }

    for (const auto& words : PlainRequest::examplesFor(song, 20))
        report("the example \"" + words + "\" works", PlainRequest::understand(words, song).has_value());
    {
        SongFacts nothing;
        nothing.beatForBar = song.beatForBar;
        nothing.barForBeat = song.barForBeat;
        const auto first = PlainRequest::examplesFor(nothing);
        report("an empty song has examples that start one (" + first.joinIntoString(", ") + ")",
               first.size() == 5 && first[0] == "Make me a chill beat" && first.contains("Record vocals"));
        const auto one = PlainRequest::examplesFor(song), other = PlainRequest::examplesFor(song, 5, 1);
        report("a full song has examples about its own parts (" + one.joinIntoString(", ") + ")",
               one.size() == 5 && one[0].startsWith("No ") && one[0].endsWith(" in the Intro"));
        report("the first two stay and the others take turns (" + other.joinIntoString(", ") + ")",
               other.size() == 5 && one[0] == other[0] && one[1] == other[1] && one[2] != other[2]);
    }

    {
        const auto down = PlainRequest::understand("drums a bit quieter", song);
        report("quieter counts from where the fader is", juce::approximatelyEqual(static_cast<double>(stepArg(down, 0, "volumeDb")), -4.5));
        const auto second = PlainRequest::understand("go to the second verse", song);
        report("the second verse is the second one", juce::approximatelyEqual(static_cast<double>(stepArg(second, 0, "beat")), 80.0));
        const auto next = PlainRequest::understand("go to the verse", song);
        report("one of two verses is the next one from here", juce::approximatelyEqual(static_cast<double>(stepArg(next, 0, "beat")), 80.0));
        const auto guess = PlainRequest::understand("chill beat", song);
        const auto told = PlainRequest::understand("make a chill beat", song);
        report("only a description counts as a guess", guess.has_value() && guess->isGuess && told.has_value() && ! told->isGuess);
        report("moving around leaves no undo step", second.has_value() && second->undoName.isEmpty());
    }

    //==============================================================================
    // In a real song
    //==============================================================================
    AudioSession session(false);
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    for (auto* track : te::getAudioTracks(edit))
        edit.deleteTrack(track);
    edit.getUndoManager().clearUndoHistory();

    MainComponent view(session);
    view.setHeadlessDialogMode(true);
    view.setSize(1440, 900);
    auto& line = view.getAskLine();
    const juce::KeyPress enter(juce::KeyPress::returnKey);
    const juce::KeyPress escape(juce::KeyPress::escapeKey);
    const auto say = [&](const juce::String& words) {
        line.setTextForTest(words);
        line.pressKeyForTest(enter);
    };
    const auto undoSteps = [&edit] { return edit.getUndoManager().getUndoDescriptions().size(); };
    const auto trackCount = [&edit] { return te::getAudioTracks(edit).size(); };

    line.setTextForTest("tempo 92");
    const auto* marked = line.getList().getSelectedItem();
    report("the first row says what Enter does, without Auris",
           marked != nullptr && marked->kind == CommandSearchList::Kind::request && marked->label == "Set the tempo to 92");
    line.pressKeyForTest(enter);
    report("Enter does it, clears the line and says so",
           juce::approximatelyEqual(edit.tempoSequence.getTempo(0)->getBpm(), 92.0) && line.getText().isEmpty()
               && ! line.isListOpen() && view.getLastNoticeForTest() == "The tempo is 92.");
    report("the undo step has the name of the request", project.getUndoDescription() == "Set the tempo to 92");
    const bool undone = view.runNoticeActionForTest();
    report("Undo in the message takes it back",
           undone && ! juce::approximatelyEqual(edit.tempoSequence.getTempo(0)->getBpm(), 92.0));

    int before = undoSteps();
    say("record vocals");
    auto* vocals = trackCount() == 1 ? te::getAudioTracks(edit)[0] : nullptr;
    report("record vocals adds an armed audio track",
           vocals != nullptr && vocals->getName() == "Vocals" && project.isTrackArmed(*vocals) && ! ProjectController::isMidiTrack(*vocals));
    report("two steps of one request are one undo step", undoSteps() == before + 1);

    before = undoSteps();
    say("chords C Am F G");
    const auto chords = ChordController::getChords(edit);
    report("chords land one a bar, as one undo step",
           chords.size() == 4 && chords[1].name == "Am" && juce::approximatelyEqual(chords[1].startBeat, 4.0) && undoSteps() == before + 1);
    report("the Chords lane comes into sight", MarkerController::areGlobalTracksVisible(edit));
    say("add the chords Dm G");
    report("more chords follow the last ones", ChordController::getChords(edit).size() == 6 && chordAt(edit, 16.0) == "Dm");
    say("chords Em | D A | %");
    report("chords at the playhead replace what is there, and only that",
           ChordController::getChords(edit).size() == 7 && chordAt(edit, 0.0) == "Em" && chordAt(edit, 4.0) == "D"
               && chordAt(edit, 6.0) == "A" && chordAt(edit, 8.0) == "A" && chordAt(edit, 12.0) == "G" && chordAt(edit, 16.0) == "Dm");

    // With two tempos it is the one at the playhead.
    edit.tempoSequence.insertTempo(tracktion::BeatPosition::fromBeats(32.0), 140.0, 0.0f);
    session.setPositionBeats(36.0);
    say("tempo 150");
    const auto tempoNow = [&edit](int index) { return juce::roundToInt(edit.tempoSequence.getTempo(index)->getBpm()); };
    report("the tempo that changes is the one at the playhead", tempoNow(0) != 150 && tempoNow(1) == 150);
    session.setPositionBeats(0.0);
    edit.tempoSequence.removeTempo(1, false);

    before = undoSteps();
    say("add reverb");
    report("an effect goes on the track that was just made",
           vocals != nullptr && undoSteps() == before + 1
               && [&] {
                      for (auto* plugin : vocals->pluginList)
                          if (plugin != nullptr && plugin->getName().containsIgnoreCase("reverb"))
                              return true;
                      return false;
                  }());

    before = undoSteps();
    say("start the verse at bar 5");
    say("loop the verse");
    report("a section named in words can be cycled by name",
           MarkerController::getSectionMarkers(edit).size() == 1 && edit.getTransport().looping
               && juce::approximatelyEqual(tempoGrid::beatForBarNumber(edit.tempoSequence, 5),
                                           edit.tempoSequence.toBeats(edit.getTransport().getLoopRange().getStart()).inBeats()));

    const auto sectionsNow = [&edit] {
        juce::StringArray result;
        for (const auto& section : MarkerController::getSectionMarkers(edit))
            result.add(section.name + " " + juce::String(tempoGrid::barNumberForBeat(edit.tempoSequence, section.startBeat)));
        return result.joinIntoString(", ");
    };
    say("start the chorus at bar 13");
    before = undoSteps();
    say("put a 4 bar bridge after the verse");
    report("room for a new section opens where it was asked for, as one undo step (" + sectionsNow() + ")",
           sectionsNow() == "Verse 5, Bridge 13, Chorus 17" && undoSteps() == before + 1);
    before = undoSteps();
    say("copy the bridge to the end");
    report("a section is copied by name (" + sectionsNow() + ")",
           sectionsNow() == "Verse 5, Bridge 13, Chorus 17, Bridge 25" && undoSteps() == before + 1);
    say("undo");
    say("undo");
    report("undo takes them back one at a time (" + sectionsNow() + ")", sectionsNow() == "Verse 5, Chorus 13");

    before = undoSteps();
    say("make me a funky beat at 96 bpm");
    auto* drums = trackCount() == 2 ? te::getAudioTracks(edit)[1] : nullptr;
    report("a beat is a Magenta player with the words as its style",
           drums != nullptr && komites::KomitesController::isPlayerTrack(*drums) && undoSteps() == before + 1
               && juce::approximatelyEqual(edit.tempoSequence.getTempo(0)->getBpm(), 96.0));
    report("without Magenta the message says that nothing is written yet",
           view.getLastNoticeForTest().contains("is in the song") && view.getLastNoticeForTest().contains("nothing is written yet"));

    say("add a piano");
    auto* piano = trackCount() == 3 ? te::getAudioTracks(edit)[2] : nullptr;
    report("an instrument comes from the library, on a track with its name",
           piano != nullptr && ProjectController::isMidiTrack(*piano) && piano->getName().containsIgnoreCase("piano"));

    // Who plays where: the drums are a player, the piano has a region from bar 1 to 20.
    if (drums != nullptr && piano != nullptr) {
        auto& players = *session.getKomitesController();
        const auto restsInVerse = [&] {
            const auto state = players.getState(*drums);
            const auto verse = MarkerController::getSectionMarkers(edit).front().markerId;
            return state.has_value() && std::any_of(state->sections.begin(), state->sections.end(),
                                                    [verse](const auto& section) { return section.markerId == verse && section.tacet; });
        };
        const auto drumsAre = drums->getName() + (drums->getName().endsWithChar('s') ? " are" : " is");
        before = undoSteps();
        say("no drums in the verse");
        report("a player rests in a section (" + view.getLastNoticeForTest() + ")",
               restsInVerse() && undoSteps() == before + 1 && view.getLastNoticeForTest() == drumsAre + " silent in the Verse now.");

        piano->insertMIDIClip("Piano", { te::TimePosition(), edit.tempoSequence.toTime(te::BeatPosition::fromBeats(80.0)) }, nullptr);
        const auto regions = [&] {
            juce::StringArray all;
            for (auto* clip : piano->getClips())
                all.add(juce::String(edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats(), 0) + (clip->isMuted() ? " silent" : ""));
            return all.joinIntoString(", ");
        };
        const auto whole = regions();
        before = undoSteps();
        say("no piano in the verse");
        report("a recorded part is cut at the edges and muted there (" + regions() + ")", regions() == "0, 16 silent, 48" && undoSteps() == before + 1);
        say("bring the piano back in the verse");
        report("and it comes back (" + regions() + ")", regions() == "0, 16, 48");
        say("undo");
        say("undo");
        report("undo takes both back (" + regions() + ")", regions() == whole && whole == "0");

        say("only the piano in the chorus");
        const auto facts = SongFacts::of(session, {});
        report("everyone else rests, and the piano plays on",
               facts.tracks.size() == 3 && facts.tracks[1].inSections[1].rests && ! facts.tracks[2].inSections[1].rests && facts.tracks[2].inSections[1].sounds);
        say("make the verse bigger");
        report("nobody plays in the verse, so it can't be bigger", ! PlainRequest::understand("make the verse bigger", facts).has_value());
        say("undo");
        report("one undo brings them back in the chorus", restsInVerse() && ! SongFacts::of(session, {}).tracks[1].inSections[1].rests);
        say("bring the drums back in the verse");
        report("and words bring them back in the verse", ! restsInVerse());
        say("make the verse bigger");
        report("a section gets bigger through its players' energy", SongFacts::of(session, {}).tracks[1].inSections[0].energy == 2);
        say("undo");
    }

    // A copy is what the next words are about, wherever it lands.
    if (piano != nullptr) {
        const auto index = [&] { return te::getAudioTracks(edit).indexOf(piano); };
        const int was = index();
        say("duplicate the piano");
        const auto tracks = te::getAudioTracks(edit);
        auto* copy = tracks[was + 1];
        report("the copy is below the piano and selected (" + (copy != nullptr ? copy->getName() : juce::String("nothing")) + ")",
               trackCount() == 4 && index() == was && copy != nullptr && copy->getName().endsWith("Copy") && view.getSelectedTrackIndexForTest() == was + 1);
        // Words that take music away: spoken they wait for Enter.
        const auto name = copy != nullptr ? copy->getName() : juce::String();
        line.takeSpokenWords("Delete " + name + ".");
        const auto* shown = line.getList().getSelectedItem();
        report("spoken, \"delete\" only shows what it would do (" + (shown != nullptr ? shown->label : juce::String("nothing")) + ")",
               trackCount() == 4 && line.isListOpen() && shown != nullptr && shown->label == "Delete the track " + name);
        line.pressKeyForTest(enter);
        report("and Enter does it", trackCount() == 3 && index() == was);
        say("undo");
        report("undo brings it back", trackCount() == 4);
        say("delete " + name);
        report("typed, Enter is enough", trackCount() == 3);
        const auto offersToRemove = [&] {
            const auto menu = view.getArrangeViewForTest()->buildMarkerMenuForTest(0);
            juce::PopupMenu::MenuItemIterator items(menu);
            while (items.next())
                if (items.getItem().text == "Remove the Song's Fades")
                    return true;
            return false;
        };
        report("without a fade the Sections lane offers nothing to remove", ! offersToRemove());
        say("fade out at the end");
        report("with one it does", offersToRemove());
        report("a fade says where it is (" + view.getLastNoticeForTest() + ")", view.getLastNoticeForTest().startsWith("The song fades out over bars "));
        say("undo");
    }

    // With Auris here, music goes to Auris; a plain change still happens at once.
    AurisState here;
    here.connected = true;
    line.setAurisState(here);
    juce::StringArray asked;
    line.onAsk = [&asked](const juce::String& words) { asked.add(words); };
    say("make me a chill beat");
    report("with Auris here, new music goes to Auris", asked == juce::StringArray("make me a chill beat") && trackCount() == 3);
    say("tempo 120");
    report("with Auris here, a plain change still happens at once",
           asked.size() == 1 && juce::approximatelyEqual(edit.tempoSequence.getTempo(0)->getBpm(), 120.0));
    line.takeSpokenWords("Tempo ninety.");
    report("spoken words do the same", asked.size() == 1 && juce::approximatelyEqual(edit.tempoSequence.getTempo(0)->getBpm(), 90.0));
    line.takeSpokenWords("Make the ending bigger.");
    report("spoken words that aren't plain go to Auris", asked.size() == 2);

    // Escape closes an answer, but not a question.
    int escapes = 0;
    line.onEscape = [&escapes] { ++escapes; };
    line.setTextForTest("something");
    line.pressKeyForTest(escape);
    const int withWords = escapes;
    line.pressKeyForTest(escape);
    report("Escape clears the words first, then closes Auris's answer", withWords == 0 && escapes == 1);
}

} // namespace kantus::tests
