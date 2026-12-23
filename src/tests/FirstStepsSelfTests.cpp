#include "tests/FirstStepsSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/HumHarmonizer.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "engine/BeatCount.h"
#include "engine/SungRhythm.h"
#include "ui/MainComponent.h"
#include "ui/NewTracksDialog.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/KomitesJamView.h"

#include <array>
#include <cmath>

namespace kantus::tests {
namespace {

namespace te = tracktion;

//==============================================================================
struct Tune
{
    const char* name;
    const char* key;
    int beatsPerBar;
    double pickup; // beats before the first bar line
    double bpm;
    const char* notes; // pitch:beats
};

// Traditional tunes, each at a tempo people sing it.
constexpr std::array<Tune, 16> kTunes { {
    { "Twinkle Twinkle", "C Major", 4, 0, 100, "C4:1 C4:1 G4:1 G4:1 A4:1 A4:1 G4:2 F4:1 F4:1 E4:1 E4:1 D4:1 D4:1 C4:2" },
    { "Ode to Joy", "C Major", 4, 0, 116, "E4:1 E4:1 F4:1 G4:1 G4:1 F4:1 E4:1 D4:1 C4:1 C4:1 D4:1 E4:1 D4:1.5 C4:.5 C4:2" },
    { "Frere Jacques", "F Major", 4, 0, 108, "F4:1 G4:1 A4:1 F4:1 F4:1 G4:1 A4:1 F4:1 A4:1 Bb4:1 C5:2 A4:1 Bb4:1 C5:2" },
    { "Jingle Bells", "G Major", 4, 0, 132, "B4:1 B4:1 B4:2 B4:1 B4:1 B4:2 B4:1 D5:1 G4:1.5 A4:.5 B4:4" },
    { "When the Saints", "C Major", 4, 3, 124, "C4:1 E4:1 F4:1 G4:5 C4:1 E4:1 F4:1 G4:5 C4:1 E4:1 F4:1 G4:2 E4:2 C4:2 E4:2 D4:4" },
    { "Greensleeves", "A Minor", 3, 1, 108, "A4:1 C5:2 D5:1 E5:1.5 F5:.5 E5:1 D5:2 B4:1 G4:1.5 A4:.5 B4:1 C5:2 A4:1 A4:1.5 G#4:.5 A4:1 B4:2 G#4:1 E4:2" },
    { "Auld Lang Syne", "F Major", 4, 1, 92, "C4:1 F4:1.5 F4:.5 F4:1 A4:1 G4:1.5 F4:.5 G4:1 A4:1 F4:1.5 F4:.5 A4:1 C5:1 D5:3 D5:1 C5:1.5 A4:.5 A4:1 F4:1 G4:1.5 F4:.5 G4:1 A4:1 F4:1.5 D4:.5 D4:1 C4:1 F4:3" },
    { "Amazing Grace", "G Major", 3, 1, 84, "D4:1 G4:2 B4:.5 G4:.5 B4:2 A4:1 G4:2 E4:1 D4:2 D4:1 G4:2 B4:.5 G4:.5 B4:2 A4:1 D5:5" },
    { "Silent Night", "C Major", 3, 0, 72, "G4:1.5 A4:.5 G4:1 E4:3 G4:1.5 A4:.5 G4:1 E4:3 D5:2 D5:1 B4:3 C5:2 C5:1 G4:3" },
    { "Happy Birthday", "F Major", 3, 1, 84, "C4:.75 C4:.25 D4:1 C4:1 F4:1 E4:2 C4:.75 C4:.25 D4:1 C4:1 G4:1 F4:2 C4:.75 C4:.25 C5:1 A4:1 F4:1 E4:1 D4:1 Bb4:.75 Bb4:.25 A4:1 F4:1 G4:1 F4:2" },
    { "Mary Had a Little Lamb", "C Major", 4, 0, 92, "E4:1 D4:1 C4:1 D4:1 E4:1 E4:1 E4:2 D4:1 D4:1 D4:2 E4:1 G4:1 G4:2 E4:1 D4:1 C4:1 D4:1 E4:1 E4:1 E4:1 E4:1 D4:1 D4:1 E4:1 D4:1 C4:4" },
    { "God Rest Ye Merry", "E Minor", 4, 1, 100, "E4:1 E4:1 B4:1 B4:1 A4:1 G4:1 F#4:1 E4:1 D4:1 E4:1 F#4:1 G4:1 A4:1 B4:3" },
    { "Korobeiniki", "A Minor", 4, 0, 116, "E5:1 B4:.5 C5:.5 D5:1 C5:.5 B4:.5 A4:1 A4:.5 C5:.5 E5:1 D5:.5 C5:.5 B4:1.5 C5:.5 D5:1 E5:1 C5:1 A4:1 A4:2" },
    { "Oh Susanna", "C Major", 4, 1, 124, "C4:.5 D4:.5 E4:1 G4:1 G4:1.5 A4:.5 G4:1 E4:1 C4:1.5 D4:.5 E4:1 E4:1 D4:1 C4:1 D4:3" },
    { "Kumbaya", "C Major", 3, 0, 84, "C4:1 E4:1 G4:1 G4:1.5 A4:.5 A4:1 G4:3 C4:1 E4:1 G4:1 G4:1.5 F4:.5 E4:1 D4:3 C4:1 E4:1 G4:1 G4:1.5 A4:.5 A4:1 G4:3 F4:1 E4:1 C4:1 D4:1 D4:1 C4:3" },
    { "Uskudar'a Gider Iken", "A Minor", 4, 0, 100, "E4:1 E4:.5 F4:.5 D4:1 E4:1 A4:1 A4:1 B4:1 C5:1 B4:1 A4:1 G4:.5 F4:.5 E4:3 E4:1 F4:.5 G4:.5 F4:1 E4:1 D4:1 E4:.5 F4:.5 E4:1 D4:1 C4:1 B3:1 A3:3" },
} };

/** What people play under each tune, bar by bar from the first bar line. Any of a bar's chords will do. */
constexpr std::array<const char*, 16> kTuneChords {
    "C | F C | F C G | G C",
    "C | G C | C Am | G C",
    "F | F | F C | F C",
    "G Em | G Em | G | G Em",
    "C | C | C | C | C | C Am | G",
    "Am C | Am C | G | G Em | Am F | Am | E | E Am",
    "F Dm | C Gm | F | Bb | F | C Gm | Bb Dm F | F",
    "G | G | C Em | G D | G Em | G Em | D G | D G",
    "C | C | C | C | G | G | C Am F | C G",
    "F Dm Bb | C | C Gm | F | F | Bb C Gm | F C | F",
    "C Am | C Am | G Dm | C Em | C Am | C Am | G Dm | C",
    "Em | Em G C | Em C Am | B Em G",
    "E Am Em G | Am | E G Em | Am",
    "C | C | C Am | G",
    "C | F C Am | C | C | C Em | G Dm | C | F C Am | C | F C | G C | C",
    "Am E Dm | Am | Am E Em G | Am E Em C | Dm F Am | Am C E Em G | Am",
};

/** Nine more, which nothing was tuned on. */
constexpr std::array<Tune, 9> kFreshTunes { {
    { "London Bridge", "C Major", 4, 0, 120, "G4:1.5 A4:.5 G4:1 F4:1 E4:1 F4:1 G4:2 D4:1 E4:1 F4:2 E4:1 F4:1 G4:2 G4:1.5 A4:.5 G4:1 F4:1 E4:1 F4:1 G4:2 D4:2 G4:2 E4:1 C4:3" },
    { "Clementine", "F Major", 3, 1, 100, "F4:.5 F4:.5 F4:1 C4:1 A4:.5 A4:.5 A4:1 F4:1 F4:.5 A4:.5 C5:1.5 C5:.5 Bb4:.5 A4:.5 G4:2 G4:.5 A4:.5 Bb4:1 Bb4:1 A4:.5 G4:.5 A4:1 F4:1 F4:.5 A4:.5 G4:1.5 C4:.5 E4:.5 G4:.5 F4:2" },
    { "Drunken Sailor", "D Dorian", 4, 0, 120, "A4:1 A4:.5 A4:.5 A4:1 A4:.5 A4:.5 A4:1 D4:1 F4:1 A4:1 G4:1 G4:.5 G4:.5 G4:1 G4:.5 G4:.5 G4:1 C4:1 E4:1 G4:1 A4:1 A4:.5 A4:.5 A4:1 A4:.5 A4:.5 A4:1 B4:1 C5:1 D5:1 C5:1 A4:1 G4:1 E4:1 D4:2 D4:2" },
    { "Scarborough Fair", "D Dorian", 3, 0, 108, "D4:2 D4:1 A4:2 A4:1 E4:1.5 F4:.5 E4:1 D4:3 A4:1 C5:1 D5:1 C5:1 A4:1 B4:1 G4:.5 A4:2.5" },
    { "My Bonnie", "C Major", 3, 1, 120, "G4:1 E5:1.5 D5:.5 C5:1 D5:1 C5:1 A4:1 G4:1 E4:4 G4:1 E5:1.5 D5:.5 C5:1 C5:1 B4:1 C5:1 D5:5" },
    { "Yankee Doodle", "C Major", 4, 0, 126, "C4:1 C4:1 D4:1 E4:1 C4:1 E4:1 D4:2 C4:1 C4:1 D4:1 E4:1 C4:2 B3:2 C4:1 C4:1 D4:1 E4:1 F4:1 E4:1 D4:1 C4:1 B3:1 G3:1 A3:1 B3:1 C4:2 C4:2" },
    { "Danny Boy", "C Major", 4, 3, 76, "B3:1 C4:1 D4:1 E4:3 D4:1 E4:1 A4:1 G4:1 E4:1 D4:1 C4:1 A3:3 C4:1 E4:1 F4:1 G4:3 A4:1 G4:1 E4:1 C4:1 E4:1 D4:4" },
    { "This Old Man", "C Major", 4, 0, 116, "G4:1 E4:1 G4:2 G4:1 E4:1 G4:2 A4:1 G4:1 F4:1 E4:1 D4:1 E4:1 F4:2 E4:.5 F4:.5 G4:1 C4:1 C4:1 C4:.5 D4:.5 E4:.5 F4:.5 G4:2 G4:1 D4:1 F4:1 E4:.5 D4:.5 C4:4" },
    { "Bella Ciao", "A Minor", 4, 1.5, 116, "E4:.5 A4:.5 B4:.5 C5:.5 A4:2 E4:.5 A4:.5 B4:.5 C5:.5 A4:2 E4:.5 A4:.5 B4:.5 C5:1 B4:.5 A4:.5 C5:1 B4:.5 A4:.5 E5:1 E5:1 E5:1.5" },
} };

constexpr std::array<const char*, 9> kFreshChords {
    "C | C | G Dm | C | C | C | G | C",
    "F | F Dm | F | C Gm | C Gm Bb | F Dm | C | F",
    "Dm Am | Dm | C G | C | Dm Am | Dm Am G F | C Am Em | Dm",
    "Dm | Dm Am F | C Am Em | Dm | Dm F C Am | F G Am C Em | Dm Am F",
    "C | F Dm Am | C Em | C Em | C Am | C D Am F G | G Dm | G Dm",
    "C | C G Am Em | C | C G Am Em E | C | F Dm C G | G Em | C",
    "C | C Am | F Dm Am | F Am Dm | C | C Am | G Dm",
    "C | C | F C Am | G Dm | C | C | G Dm | C",
    "Am | Am | Am | Am E Em C",
};

constexpr double kLead = 0.4;

/** The tune as someone sings it: every note up to 15 ms early or late, and short of its length. */
std::vector<TranscribedNote> sing(const Tune& tune, std::int64_t seed)
{
    juce::Random random(seed);
    std::vector<TranscribedNote> notes;
    const double beat = 60.0 / tune.bpm;
    double at = 0.0;

    for (const auto& word : juce::StringArray::fromTokens(tune.notes, " ", {})) {
        static const juce::StringArray names { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "Bb", "B" };
        const auto pitch = word.upToFirstOccurrenceOf(":", false, false);
        const double beats = word.fromFirstOccurrenceOf(":", false, false).getDoubleValue();

        TranscribedNote note;
        note.pitch = 12 * (pitch.getLastCharacters(1).getIntValue() + 1) + names.indexOf(pitch.dropLastCharacters(1));
        note.startSeconds = kLead + at * beat + (random.nextDouble() - 0.5) * 0.03;
        note.durationSeconds = beats * beat * 0.9;
        note.startBeat = at;
        note.lengthBeats = beats * 0.9;
        note.confidence = 1.0;
        notes.push_back(note);
        at += beats;
    }

    return notes;
}

//==============================================================================
/** Puts the song back the way a check found it. */
struct TrackCleaner
{
    explicit TrackCleaner(AudioSession& s) : session(s), before(te::getAudioTracks(s.getEdit())) {}

    ~TrackCleaner()
    {
        for (auto* track : te::getAudioTracks(session.getEdit()))
            if (! before.contains(track))
                session.getProjectController().deleteTrack(*track);
    }

    juce::Array<te::AudioTrack*> added() const
    {
        juce::Array<te::AudioTrack*> tracks;
        for (auto* track : te::getAudioTracks(session.getEdit()))
            if (! before.contains(track))
                tracks.add(track);
        return tracks;
    }

    AudioSession& session;
    juce::Array<te::AudioTrack*> before;
};

juce::AudioBuffer<float> tone(double seconds, float level)
{
    juce::AudioBuffer<float> buffer(2, static_cast<int>(seconds * 48000.0));
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        for (int channel = 0; channel < 2; ++channel)
            buffer.setSample(channel, i, (i / 100) % 2 == 0 ? level : -level);
    return buffer;
}

} // namespace

/** How many of a tune's bars get a chord that people play there. */
struct Harmony
{
    int right = 0, bars = 0;
    KeyEstimate key;
    juce::StringArray wrong;
};

Harmony harmonyOf(const Tune& tune, const char* chords, const std::vector<TranscribedNote>& notes, double barLineOff = 0.0)
{
    HarmonizerOptions options;
    options.beatsPerBar = tune.beatsPerBar;
    options.firstBarBeat = std::max(0.0, tune.pickup + barLineOff);
    Harmony result;
    const auto found = HumHarmonizer::harmonize(notes, notes.back().startBeat + notes.back().lengthBeats, options, &result.key);
    const auto bars = juce::StringArray::fromTokens(chords, "|", {});

    for (int bar = 0; bar < bars.size(); ++bar) {
        const double middle = tune.pickup + (bar + 0.5) * tune.beatsPerBar;
        juce::String name;
        bool right = false;

        for (const auto& chord : found)
            if (middle >= chord.startBeat && middle < chord.endBeat) {
                name = chord.name;
                const bool minor = chord.quality == ChordQuality::minor || chord.quality == ChordQuality::minorSeventh;
                right = juce::StringArray::fromTokens(bars[bar].trim(), " ", {})
                            .contains(chord.name.upToFirstOccurrenceOf("m", false, false).upToFirstOccurrenceOf("7", false, false) + (minor ? "m" : ""))
                        && chord.quality != ChordQuality::diminished;
            }

        if (name.isEmpty())
            continue; // the last note is short

        ++result.bars;
        result.right += right ? 1 : 0;
        if (! right)
            result.wrong.add("bar " + juce::String(bar + 1) + " " + name + " for " + bars[bar].trim());
    }

    return result;
}

/** One note in ten a semitone off, one in fifteen not heard, and every one a little early or late. */
std::vector<TranscribedNote> withMistakes(std::vector<TranscribedNote> notes, std::int64_t seed)
{
    juce::Random random(seed);
    std::vector<TranscribedNote> heard;

    for (auto note : notes) {
        if (random.nextDouble() < 1.0 / 15.0 && heard.size() > 2)
            continue;
        if (random.nextDouble() < 0.1)
            note.pitch += random.nextBool() ? 1 : -1;
        note.startBeat = std::max(0.0, note.startBeat + 0.24 * (random.nextDouble() - 0.5));
        heard.push_back(note);
    }

    return heard;
}

/** A beat as people box it: k, s and h on the half beats of a bar, eight to the bar. */
juce::AudioBuffer<float> beatOf(const char* pattern, double bpm, double silence, int bars, int pickup)
{
    constexpr double rate = 44100.0;
    const double half = 30.0 / bpm;
    const juce::String bar(pattern);
    juce::AudioBuffer<float> audio(1, static_cast<int>(rate * (silence + half * (bars * 8 + pickup) + 0.5)));
    audio.clear();
    juce::Random random(3);
    for (int i = 0; i < bars * 8 + pickup; ++i) {
        const auto hit = bar[(i - pickup + 8) % 8];
        const int at = static_cast<int>(rate * (silence + i * half));
        for (int s = 0; s < 9000 && hit != '.' && at + s < audio.getNumSamples(); ++s) {
            const double t = s / rate;
            const double noise = 2.0 * random.nextDouble() - 1.0;
            const double sound = hit == 'k' ? 0.9 * std::exp(-t * 22.0) * std::sin(juce::MathConstants<double>::twoPi * (52.0 * t + 1.6 * (1.0 - std::exp(-t * 40.0))))
                               : hit == 's' ? 0.6 * std::exp(-t * 26.0) * (0.75 * noise + 0.4 * std::sin(juce::MathConstants<double>::twoPi * 210.0 * t))
                                            : 0.2 * std::exp(-t * 90.0) * noise;
            audio.addSample(0, at + s, static_cast<float>(sound));
        }
    }
    return audio;
}

void checkBeatBars(const std::function<void(const juce::String&, bool)>& check)
{
    struct Beat {
        const char* name;
        const char* pattern;
        double bpm, silence;
        int pickup; ///< half beats before the first one
    };
    static constexpr Beat kBeats[] = {
        { "rock, from the very start", "khshkhsh", 110.0, 0.0, 0 },
        { "boom bap", "k.skhks.", 92.0, 0.0, 0 },
        { "boom bap after a breath", "k.skhks.", 92.0, 1.37, 0 },
        { "house", "k.shk.sh", 122.0, 0.8, 0 },
        { "half time", "k.h.s.h.", 140.0, 0.5, 0 },
        { "boom bap with a snare before the one", "k.skhks.", 100.0, 0.6, 2 },
    };

    for (const auto& beat : kBeats) {
        AudioToMidiOptions options;
        options.mode = AudioToMidiMode::drumsPercussion;
        const auto found = AudioToMidiEngine::transcribeBuffer(beatOf(beat.pattern, beat.bpm, beat.silence, 6, beat.pickup), 44100.0, options);
        const double one = beat.silence + beat.pickup * 30.0 / beat.bpm;
        const auto drums = std::count_if(found.notes.begin(), found.notes.end(), [](const auto& note) { return note.pitch == 36 || note.pitch == 38; });
        const double first = found.notes.empty() ? -1.0 : found.notes.front().startSeconds;
        check("Beat bars: " + juce::String(beat.name) + " (tempo " + juce::String(found.beatGrid.bpm, 1) + " of " + juce::String(beat.bpm, 1)
                  + ", one at " + juce::String(found.beatGrid.firstDownbeatSeconds, 2) + " of " + juce::String(one, 2) + ", first hit "
                  + juce::String(first, 2) + ")",
              drums == 6 * juce::String(beat.pattern).retainCharacters("ks").length() + (beat.pickup > 0 ? 1 : 0)
                  && std::abs(found.beatGrid.bpm - beat.bpm) < 1.0 && std::abs(found.beatGrid.firstDownbeatSeconds - one) < 0.08
                  && std::abs(first - beat.silence) < 0.03);
    }
}

template <size_t n>
void checkSungChords(const CheckFn& check, const juce::String& which, const std::array<Tune, n>& tunes, const std::array<const char*, n>& chords)
{
    Harmony clean, sloppy;
    int keys = 0;
    juce::StringArray wrong;

    for (size_t i = 0; i < n; ++i) {
        const auto notes = sing(tunes[i], static_cast<std::int64_t>(i) + 1);
        const auto one = harmonyOf(tunes[i], chords[i], notes);
        clean.right += one.right;
        clean.bars += one.bars;
        if (! one.wrong.isEmpty())
            wrong.add(juce::String(tunes[i].name) + ": " + one.wrong.joinIntoString(", "));

        for (int time = 0; time < 40; ++time) {
            juce::Random random(100 * time + static_cast<int>(i));
            const auto heard = withMistakes(notes, random.nextInt64());
            const auto other = harmonyOf(tunes[i], chords[i], heard, 0.4 * (random.nextDouble() - 0.5));
            // D Dorian and D Minor have the same home and the same chord there.
            const auto home = [](const juce::String& key) {
                return key.upToFirstOccurrenceOf(" ", true, false)
                       + (key.contains("Major") || key.contains("Mixolydian") || key.contains("Hijaz") ? "major" : "minor");
            };
            const bool rightKey = home(other.key.displayName) == home(tunes[i].key);
            keys += rightKey ? 1 : 0;
            sloppy.right += other.right;
            sloppy.bars += other.bars;
        }
    }

    check("Sung keys, " + which + ", with mistakes: " + juce::String(100.0 * keys / (40.0 * n), 1) + " %", keys > 0.75 * 40 * n);
    check("Sung chords, " + which + ", clean: " + juce::String(100.0 * clean.right / clean.bars, 1) + " % of " + juce::String(clean.bars) + " bars (" + wrong.joinIntoString("; ") + ")",
          clean.right > 0.9 * clean.bars);
    check("Sung chords, " + which + ", with mistakes: " + juce::String(100.0 * sloppy.right / sloppy.bars, 1) + " % of " + juce::String(sloppy.bars) + " bars",
          sloppy.right > 0.75 * sloppy.bars);
}

//==============================================================================
/** The count behind beats that a listener missed, heard twice or took for others. */
static void checkBeatCount(const CheckFn& check)
{
    // The beat model hears in steps of 20 ms.
    const auto heardAt = [](double seconds) { return std::round(seconds * 50.0) / 50.0; };
    const auto isBpm = [](const std::optional<BeatCount>& count, double bpm) { return count && std::abs(60.0 / count->period / bpm - 1.0) < 0.005; };
    const auto beats = [&](double bpm, int from, int to) {
        std::vector<double> heard;
        for (int i = from; i < to; ++i)
            heard.push_back(heardAt(i * 60.0 / bpm));
        return heard;
    };

    {
        auto heard = beats(92.0, 0, 32);
        for (const int missed : { 27, 26, 14, 5, 2 })
            heard.erase(heard.begin() + missed);
        for (const double twice : { 4.24, 10.76, 11.42 })
            heard.insert(std::upper_bound(heard.begin(), heard.end(), twice), twice);
        const auto count = countBeats(heard);
        bool all = count && count->seconds.size() == 32;
        for (int i = 0; all && i < 32; ++i)
            all = std::abs(count->seconds[static_cast<std::size_t>(i)] - i * 60.0 / 92.0) < 0.025;
        check("Beats: missed ones are filled in and off-beats left out", isBpm(count, 92.0) && all);
        check("Beats: a machine's lie tight", count && count->wobble < 0.01 && count->share > 0.8);
    }
    {
        // Six off-beats in a row, then the beat again.
        auto heard = beats(100.0, 0, 20);
        for (int i = 8; i < 14; ++i)
            heard[static_cast<std::size_t>(i)] = heardAt((i + 0.5) * 0.6);
        const auto count = countBeats(heard);
        bool whole = count.has_value();
        for (const double at : count ? count->seconds : std::vector<double> {})
            whole = whole && std::abs(std::remainder(at, 0.6)) < 0.03;
        check("Beats: a stretch counted on the off-beats goes back on the beat", isBpm(count, 100.0) && whole);
    }
    {
        // Half the time every eighth was heard, half the time every beat.
        auto heard = beats(184.0, 0, 24);
        for (const double beat : beats(92.0, 12, 24))
            heard.push_back(beat);
        check("Beats: eighths in between don't double the tempo", isBpm(countBeats(heard), 92.0));
    }
    {
        // From 100 to 110 in 40 beats, each up to 12 ms off.
        juce::Random random(3);
        std::vector<double> heard;
        double at = 0.4;
        for (int i = 0; i < 40; ++i) {
            heard.push_back(at + 0.024 * (random.nextDouble() - 0.5));
            at += 60.0 / (100.0 + 0.25 * i);
        }
        const auto count = countBeats(heard);
        check("Beats: the count follows a player who speeds up", count && count->seconds.size() == 40 && 60.0 / count->period > 102.0 && 60.0 / count->period < 108.0);
    }
    check("Beats: none, and one alone, give no count", ! countBeats({}) && ! countBeats({ 1.0 }) && ! countBeats({ 1.0, 9.0 }));
}

void runSungRhythmSelfTests(const CheckFn& check)
{
    checkBeatCount(check);
    checkSungChords(check, "known tunes", kTunes, kTuneChords);
    checkBeatBars(check);
    checkSungChords(check, "fresh tunes", kFreshTunes, kFreshChords);

    for (size_t i = 0; i < kTunes.size(); ++i) {
        const auto& tune = kTunes[i];
        const auto notes = sing(tune, static_cast<std::int64_t>(i) + 1);
        const auto key = HumHarmonizer::detectKey(notes);
        const auto rhythm = findSungRhythm(notes);

        check("Sung " + juce::String(tune.name) + ": the key is " + tune.key,
              key.displayName == tune.key);

        const double bar = 60.0 / tune.bpm * tune.beatsPerBar;
        const bool tempo = rhythm && std::abs(60.0 / rhythm->beatSeconds / tune.bpm - 1.0) < 0.02;
        const bool meter = rhythm && rhythm->beatsPerBar == tune.beatsPerBar;
        const double off = rhythm ? std::remainder(rhythm->firstBarSeconds - kLead - tune.pickup * 60.0 / tune.bpm, bar) : bar;

        check("Sung " + juce::String(tune.name) + ": the tempo and the bar lines are right",
              tempo && meter && std::abs(off) < 0.12);
    }

    {
        const auto notes = sing(kTunes[0], 1);
        const auto hinted = findSungRhythm(notes, 50.0);
        check("A tempo the user typed keeps the reading near it",
              hinted && std::abs(60.0 / hinted->beatSeconds - 50.0) < 5.0);
        check("Four notes are too few to read a beat from",
              ! findSungRhythm({ notes.begin(), notes.begin() + 4 }));
    }

    {
        // Notes that fall anywhere have no beat, and Kantus says so instead of making one up.
        juce::Random random(5);
        std::vector<TranscribedNote> notes;
        double at = 0.3;
        for (int i = 0; i < 14; ++i) {
            TranscribedNote note;
            note.pitch = 60 + random.nextInt(12);
            note.startSeconds = at;
            note.durationSeconds = 0.2;
            at += 0.21 + 1.3 * random.nextDouble();
            notes.push_back(note);
        }
        const auto rhythm = findSungRhythm(notes);
        BeatGridAnalysis grid;
        grid.bpm = 97.0;
        if (rhythm)
            useSungRhythm(*rhythm, at, grid);
        check("Notes without a beat never give a tempo outside what people sing",
              grid.bpm >= 40.0 && grid.bpm <= 220.0);
    }
}

//==============================================================================
void runFirstStepsSelfTests(const CheckFn& check)
{
    AudioSession session(false); // its own: these checks look at every track there is
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    auto& undoManager = edit.getUndoManager();

    MainComponent view(session);
    view.setHeadlessDialogMode(true);
    view.setSize(1600, 1000);

    //==========================================================================
    // New track: what the sheet asks for is what arrives, as one undo step.
    {
        TrackCleaner cleaner(session);
        const int before = te::getAudioTracks(edit).size();

        NewTracksRequest request;
        request.kind = NewTracksRequest::Kind::instrument;
        request.trackCount = 3;
        view.applyNewTracksRequest(request);

        const auto tracks = cleaner.added();
        bool named = tracks.size() == 3, playable = named;
        juce::StringArray names;
        for (auto* track : tracks) {
            named = named && track->getName().startsWith(StarterInstrumentPlugin::getPresetNames()[0]) && names.addIfNotAlreadyThere(track->getName());
            bool synth = false;
            for (auto* plugin : track->pluginList)
                synth = synth || (plugin != nullptr && plugin->isSynth());
            playable = playable && synth;
        }
        check("New track: three instruments are named after their sound, each name once", named);
        check("New track: every new instrument makes sound without a library", playable);

        undoManager.undo();
        check("New track: one undo takes all three away", te::getAudioTracks(edit).size() == before);
    }

    {
        TrackCleaner cleaner(session);
        auto* automatic = project.addMidiTrack();
        auto* mine = project.addMidiTrack("My lead");

        if (automatic != nullptr && mine != nullptr) {
            project.nameTrackAfterSound(*automatic, "Warm Pad");
            const bool first = automatic->getName() == "Warm Pad";
            project.nameTrackAfterSound(*automatic, "Glass Bells");
            const bool second = automatic->getName() == "Glass Bells";
            automatic->setName("Chorus pad");
            project.nameTrackAfterSound(*automatic, "Warm Pad");
            project.nameTrackAfterSound(*mine, "Warm Pad");
            check("Track names: a track follows its sound until someone names it",
                  first && second && automatic->getName() == "Chorus pad" && mine->getName() == "My lead");
        } else {
            check("Track names: a track follows its sound until someone names it", false);
        }
    }

    //==========================================================================
    // A bus gets its sound from the track that was selected, and its effect hears it.
    {
        TrackCleaner cleaner(session);
        auto* voice = project.addAudioTrack("Voice");
        auto* other = project.addAudioTrack("Guitar");
        const int before = te::getAudioTracks(edit).size();
        view.selectTrackForTest(te::getAudioTracks(edit).indexOf(voice));

        NewTracksRequest request;
        request.kind = NewTracksRequest::Kind::bus;
        request.busSource = "selected";
        request.busEffect = "room";
        view.applyNewTracksRequest(request);

        te::AudioTrack* bus = nullptr;
        for (auto* track : te::getAudioTracks(edit))
            if (ProjectController::isAuxBusTrack(*track) && ! cleaner.before.contains(track))
                bus = track;

        bool fed = false, ordered = false;
        if (bus != nullptr && voice != nullptr && other != nullptr) {
            auto* send = voice->pluginList.findFirstPluginOfType<te::AuxSendPlugin>();
            auto* back = bus->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>();
            fed = send != nullptr && back != nullptr && send->getBusNumber() == back->busNumber.get()
                  && std::abs(send->getGainDb() + 12.0f) < 0.1f
                  && other->pluginList.findFirstPluginOfType<te::AuxSendPlugin>() == nullptr;

            const int at = bus->pluginList.indexOf(back);
            const int fader = bus->pluginList.indexOf(bus->getVolumePlugin());
            ordered = at >= 0 && fader > at + 1; // return, effect, fader
        }
        check("New bus: only the selected track feeds it, at -12 dB", fed);
        check("New bus: its effect sits after the return, so it hears the sends", ordered);

        // An echo for all of them leaves the voice in its room.
        request.busSource = "all";
        request.busEffect = "delay";
        view.applyNewTracksRequest(request);
        check("New bus: a second one is another send, and the first stays",
              voice->pluginList.getPluginsOfType<te::AuxSendPlugin>().size() == 2
                  && other->pluginList.getPluginsOfType<te::AuxSendPlugin>().size() == 1
                  && bus != nullptr && voice->getAuxSendPlugin(ChannelStripComponent::busNumberOf(*bus), te::AuxPosition::byBus) != nullptr);
        undoManager.undo();

        undoManager.undo();
        check("New bus: one undo takes the bus and the send away",
              te::getAudioTracks(edit).size() == before && voice != nullptr
                  && voice->pluginList.findFirstPluginOfType<te::AuxSendPlugin>() == nullptr);
    }

    //==========================================================================
    // The bar numbers stay visible when the lanes above them come on with an undo or a new song.
    if (auto* arrange = view.getArrangeViewForTest()) {
        const bool shown = MarkerController::areGlobalTracksVisible(edit);
        auto childBounds = [arrange] {
            std::vector<juce::Rectangle<int>> bounds;
            for (auto* child : arrange->getChildren())
                bounds.push_back(child->getBounds());
            return bounds;
        };
        bool fits = true;
        for (const bool visible : { ! shown, shown }) {
            MarkerController::setGlobalTracksVisible(edit, visible);
            arrange->refreshFromEdit();
            const auto after = childBounds();
            arrange->resized();
            fits = fits && after == childBounds();
        }
        check("Arrange: the ruler makes room at once when the lanes above it come and go", fits);
    }

    //==========================================================================
    // Keeping a jam with two players and you.
    auto* players = session.getKomitesController();
    auto* service = session.getKomitesService();
    check("Jam: the player controller and its service exist", players != nullptr && service != nullptr);

    if (players == nullptr || service == nullptr)
        return;

    service->setDeviceFormat(48000.0, 512);
    TrackCleaner cleaner(session);
    auto* you = project.addAudioTrack("Me");
    auto* drums = players->createPlayer("drums_funk");
    auto* bass = players->createPlayer("bass_slap");
    check("Jam: a track and two players exist", you != nullptr && drums != nullptr && bass != nullptr);

    if (you == nullptr || drums == nullptr || bass == nullptr)
        return;

    ProjectController::seedTrackInput(*you, { 0, false });
    project.setTrackMonitoring(*you, true);

    using Live = komites::KomitesEngineService::PlayerLiveState;
    service->setLiveStateOverrideForScreenshot(drums->itemID.toString(), Live::live);
    service->setLiveStateOverrideForScreenshot(bass->itemID.toString(), Live::live);

    const auto jamming = players->getJamPlayers();
    check("Jam: everyone who is live jams, in track order",
          jamming.size() == 2 && jamming.contains(drums) && jamming.contains(bass)
              && players->getJamInputTracks() == juce::Array<te::AudioTrack*> { you });

    // The drums have played 8 s, the bass 8 s with a silent player input of its own.
    players->injectJamHistoryForTesting(*drums, tone(8.0, 0.4f), tone(8.0, 0.3f), 48000.0);
    players->injectJamHistoryForTesting(*bass, tone(8.0, 0.4f), tone(8.0, 0.2f), 48000.0);

    NormaLookAndFeel laf;
    komites::KomitesJamView jam(session, laf, {});
    jam.setSize(900, jam.getNeededHeight());
    juce::String notice;
    jam.onNotice = [&notice](const juce::String& text) { notice = text; };
    jam.refreshForTesting();

    bool canKeep = false;
    const auto bar = jam.getKeepBarText(canKeep);
    juce::StringArray lanes;
    lanes.add("You");
    for (auto* player : jamming)
        lanes.add(player->getName());
    check("Jam tab: one lane for you and one for each player", jam.getRowLabelTextsForTesting() == lanes);
    check("Jam tab: the Keep bar names both players and says it keeps all of a short jam",
          canKeep && lanes.size() == 3 && bar.contains(lanes[1] + " and " + lanes[2]) && bar.contains("keeps it all"));

    const int tracksBefore = te::getAudioTracks(edit).size();
    const bool kept = jam.keepNow();
    const auto takesOf = [&project](te::AudioTrack& track) {
        const auto folders = project.getTakeFolders(track);
        return folders.size() == 1 ? static_cast<int>(folders[0].takes.size()) : 0;
    };
    check("Jam: Keep puts you on your own track and gives both players a take",
          kept && notice == "Kept all 8 s of the jam" && te::getAudioTracks(edit).size() == tracksBefore
              && you->getClips().size() == 1 && takesOf(*drums) == 1 && takesOf(*bass) == 1);

    if (auto* clip = you->getClips().getFirst())
        check("Jam: what is kept is as long as the jam",
              std::abs(clip->getPosition().getLength().inSeconds() - 8.0) < 0.01);

    jam.keepNow();
    check("Jam: a second Keep at the same place leaves the first one alone",
          te::getAudioTracks(edit).size() == tracksBefore + 1 && you->getClips().size() == 1
              && takesOf(*drums) == 2 && takesOf(*bass) == 2);

    undoManager.undo();
    undoManager.undo();
    check("Jam: each Keep is one undo step",
          te::getAudioTracks(edit).size() == tracksBefore && you->getClips().isEmpty()
              && project.getTakeFolders(*drums).empty() && project.getTakeFolders(*bass).empty());

    // A silent player and a coloured voice: no empty take, and nothing goes on the track twice.
    players->injectJamHistoryForTesting(*bass, tone(8.0, 0.4f), tone(8.0, 0.0f), 48000.0);
    you->getVolumePlugin()->setVolumeDb(-6.0f);
    juce::String error;
    komites::KomitesController::KeptJam result;
    const bool again = players->keepJam(jamming, 5.0, error, &result);
    check("Jam: a player that stayed silent gets no take",
          again && result.takes == 1 && project.getTakeFolders(*bass).empty());
    check("Jam: a voice that Kantus made quieter goes on a new track, not back through its fader",
          result.input != nullptr && result.input->getTrack() != you && you->getClips().isEmpty());
    undoManager.undo();

    for (auto* player : { drums, bass })
        service->setLiveStateOverrideForScreenshot(player->itemID.toString(), Live::off);
}

} // namespace kantus::tests
