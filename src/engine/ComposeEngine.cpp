#include "engine/ComposeEngine.h"

#include "engine/ChordDetector.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace kantus {

namespace {

constexpr std::array<int, 7> kMajor { 0, 2, 4, 5, 7, 9, 11 };
constexpr std::array<int, 7> kNaturalMinor { 0, 2, 3, 5, 7, 8, 10 };
constexpr std::array<int, 7> kDorian { 0, 2, 3, 5, 7, 9, 10 };
constexpr std::array<int, 7> kMixolydian { 0, 2, 4, 5, 7, 9, 10 };
constexpr std::array<int, 7> kHarmonicMinor { 0, 2, 3, 5, 7, 8, 11 };

const std::array<int, 7>& intervalsFor(ComposeEngine::Scale scale)
{
    switch (scale) {
        case ComposeEngine::Scale::major: return kMajor;
        case ComposeEngine::Scale::naturalMinor: return kNaturalMinor;
        case ComposeEngine::Scale::dorian: return kDorian;
        case ComposeEngine::Scale::mixolydian: return kMixolydian;
        case ComposeEngine::Scale::harmonicMinor: return kHarmonicMinor;
    }
    return kMajor;
}

int positiveMod(int value, int divisor)
{
    if (divisor <= 0)
        return 0;
    const int result = value % divisor;
    return result < 0 ? result + divisor : result;
}

int floorDivide(int value, int divisor)
{
    const int result = value / divisor;
    return (value % divisor != 0 && ((value < 0) != (divisor < 0))) ? result - 1 : result;
}

juce::var objectProperty(const juce::var& object, const char* name)
{
    if (auto* dynamic = object.getDynamicObject())
        return dynamic->getProperty(name);

    return {};
}

juce::String stringProperty(const juce::var& object, const char* name, const juce::String& fallback = {})
{
    const auto value = objectProperty(object, name);
    return value.isVoid() ? fallback : value.toString();
}

constexpr int kMaxComposeNotes = 20000;

double numberProperty(const juce::var& object, const char* name, double fallback)
{
    const auto value = objectProperty(object, name);
    return (value.isInt() || value.isInt64() || value.isDouble()) ? static_cast<double>(value) : fallback;
}

int intProperty(const juce::var& object, const char* name, int fallback)
{
    return static_cast<int>(std::lround(numberProperty(object, name, static_cast<double>(fallback))));
}

bool boolProperty(const juce::var& object, const char* name, bool fallback)
{
    const auto value = objectProperty(object, name);
    return value.isBool() ? static_cast<bool>(value) : fallback;
}

/** Bit patterns for the drum grid. */
constexpr char kStepTokenRest = '.';
constexpr char kStepTokenNormal = 'x';
constexpr char kStepTokenAccent = 'X';
constexpr char kStepTokenGhost = 'g';
constexpr char kStepTokenFlam = 'f';

constexpr double kHumanizeTimingMs = 12.0;
constexpr double kFlamOffsetBeats = 0.03125;

} // namespace

//==============================================================================
juce::uint64 ComposeEngine::Rng::nextU64() noexcept
{
    // splitmix64
    state += 0x9e3779b97f4a7c15ull;
    juce::uint64 z = state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
}

double ComposeEngine::Rng::nextDouble() noexcept
{
    return static_cast<double>(nextU64() >> 11) * (1.0 / 9007199254740992.0);
}

double ComposeEngine::Rng::nextBipolar() noexcept
{
    return nextDouble() * 2.0 - 1.0;
}

int ComposeEngine::Rng::nextInt(int limit) noexcept
{
    if (limit <= 1)
        return 0;

    return static_cast<int>(nextU64() % static_cast<juce::uint64>(limit));
}

juce::uint64 ComposeEngine::splitSeed(juce::uint32 seed, juce::uint64 stream) noexcept
{
    const juce::uint64 base = static_cast<juce::uint64>(seed) + 0x9e3779b97f4a7c15ull
                              * (stream + 1ull);
    Rng rng(base);
    return rng.nextU64();
}

//==============================================================================
int ComposeEngine::Key::majorKeynote() const noexcept
{
    const int above = scale == Scale::major ? 0 : scale == Scale::dorian ? 10 : scale == Scale::mixolydian ? 5 : 3;
    return (rootPc + above) % 12;
}

juce::String ComposeEngine::Key::toString() const
{
    return pitchNameInKey(rootPc, majorKeynote()) + " " + ComposeEngine::scaleToString(scale);
}

juce::StringArray ComposeEngine::scaleNames()
{
    return { "major", "minor", "dorian", "mixolydian", "harmonic minor" };
}

juce::String ComposeEngine::scaleToString(Scale scale)
{
    switch (scale) {
        case Scale::major: return "major";
        case Scale::naturalMinor: return "minor";
        case Scale::dorian: return "dorian";
        case Scale::mixolydian: return "mixolydian";
        case Scale::harmonicMinor: return "harmonic minor";
    }
    return "major";
}

std::optional<ComposeEngine::Scale> ComposeEngine::scaleFromString(const juce::String& text)
{
    const auto lower = juce::StringArray::fromTokens(
                           text.trim().toLowerCase().replace("-", " ").replace("_", " "), " ", "")
                           .joinIntoString(" ");

    if (lower == "major" || lower == "ionian" || lower == "maj")
        return Scale::major;
    if (lower == "minor" || lower == "aeolian" || lower == "natural minor" || lower == "min")
        return Scale::naturalMinor;
    if (lower == "dorian")
        return Scale::dorian;
    if (lower == "mixolydian")
        return Scale::mixolydian;
    if (lower == "harmonic minor" || lower == "harmonicminor")
        return Scale::harmonicMinor;

    return std::nullopt;
}

int ComposeEngine::noteNameToPitchClass(const juce::String& text)
{
    const auto trimmed = text.trim();

    if (trimmed.isEmpty())
        return -1;

    const auto letter = juce::CharacterFunctions::toUpperCase(trimmed[0]);
    int pc = -1;

    switch (letter) {
        case 'A': pc = 9; break;
        case 'B': pc = 11; break;
        case 'C': pc = 0; break;
        case 'D': pc = 2; break;
        case 'E': pc = 4; break;
        case 'F': pc = 5; break;
        case 'G': pc = 7; break;
        default: return -1;
    }

    for (int i = 1; i < trimmed.length(); ++i) {
        const auto c = trimmed[i];

        if (c == '#' || c == 's')
            pc += 1;
        else if (c == 'b' && i == 1)
            pc -= 1;
        else
            break;
    }

    return positiveMod(pc, 12);
}

juce::String ComposeEngine::pitchClassName(int pitchClass)
{
    static const std::array<const char*, 12> kNames {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    return kNames[static_cast<std::size_t>(positiveMod(pitchClass, 12))];
}

int ComposeEngine::pitchForDegree(const Key& key, int degree, int octave)
{
    const auto& scale = intervalsFor(key.scale);
    const int index = positiveMod(degree, 7);
    const int octaveSteps = floorDivide(degree, 7);
    const int rootMidi = (octave + 1) * 12 + positiveMod(key.rootPc, 12);
    return juce::jlimit(0, 127, rootMidi + scale[static_cast<std::size_t>(index)] + 12 * octaveSteps);
}

std::optional<ComposeEngine::Key> ComposeEngine::parseKey(const juce::String& text)
{
    const auto tokens = juce::StringArray::fromTokens(text.trim(), " ", "");

    if (tokens.isEmpty())
        return std::nullopt;

    Key key;
    key.rootPc = noteNameToPitchClass(tokens[0]);

    if (key.rootPc < 0)
        return std::nullopt;

    if (tokens.size() == 1) {
        // "Cm", "Cmin", "F#min" and other single-token minor shorthands.
        const auto trimmed = text.trim();
        int suffixStart = 1;

        while (suffixStart < trimmed.length()
               && (trimmed[suffixStart] == '#' || trimmed[suffixStart] == 'b'
                   || trimmed[suffixStart] == 's'))
            ++suffixStart;

        const auto rest = trimmed.substring(suffixStart).toLowerCase();

        if (rest == "m" || rest == "min")
            key.scale = Scale::naturalMinor;

        return key;
    }

    juce::String scaleText;

    for (int i = 1; i < tokens.size(); ++i) {
        if (i > 1)
            scaleText << " ";
        scaleText << tokens[i];
    }

    const auto scale = scaleFromString(scaleText);
    key.scale = scale.value_or(Scale::major);
    return key;
}

//==============================================================================
namespace {

// W0-7: common symbol aliases, rewritten to the spelling the table below understands. A
// hyphen is minor ("C-7" is Cm7), a capital delta (U+0394) or a caret is major seventh ("C^7"
// is Cmaj7) and an o with a stroke (U+00F8) is half diminished ("Co7" is Cm7b5). The non ASCII
// characters are UTF-8 escapes so this source file stays ASCII.
juce::String canonicalSuffix(const juce::String& suffix)
{
    if (suffix.startsWith("-"))
        return "m" + suffix.substring(1);

    if (suffix.startsWith(juce::String::fromUTF8("\xce\x94")) || suffix.startsWith("^")) {
        const auto rest = suffix.substring(1);
        return rest.isEmpty() || rest == "7" ? juce::String("maj7") : "maj" + rest;
    }

    if (suffix.startsWith(juce::String::fromUTF8("\xc3\xb8")) || suffix.startsWith(juce::String::fromUTF8("\xc3\x98"))) {
        const auto rest = suffix.substring(1);
        return rest.isEmpty() || rest == "7" ? juce::String("m7b5") : "m7b5" + rest;
    }

    return suffix;
}

std::vector<int> chordIntervalsForSuffix(const juce::String& suffixIn)
{
    const auto suffix = canonicalSuffix(suffixIn.trim());

    if (suffix.isEmpty())
        return { 0, 4, 7 };

    // 2H-A10: an upper case M marks a major seventh, while a lower case m is minor, so the
    // case sensitive symbols are matched before the lower case vocabulary.
    if (suffix == "M7#11")
        return { 0, 4, 7, 11, 18 };
    if (suffix == "M7")
        return { 0, 4, 7, 11 };
    if (suffix == "M9")
        return { 0, 4, 7, 11, 14 };
    if (suffix == "M13")
        return { 0, 4, 7, 11, 14, 21 };

    const auto lower = suffix.toLowerCase();
    // K1: brackets only group alterations, so "m7(b5)" reads as "m7b5" and "7(b9)" as "7b9".
    const auto normalized = lower.removeCharacters ("()");

    auto begins = [&normalized] (const char* text) { return normalized.startsWith (text); };

    // Minor major seventh family.

    if (normalized.startsWith ("mmaj9") || normalized.startsWith ("minmaj9"))
        return { 0, 3, 7, 11, 14 };
    if (normalized.startsWith ("mmaj7") || normalized.startsWith ("minmaj7"))
        return { 0, 3, 7, 11 };

    // Major family, longest first so maj7#11 is not a plain maj7.
    if (begins ("maj7#11"))
        return { 0, 4, 7, 11, 18 };
    if (begins ("maj13"))
        return { 0, 4, 7, 11, 14, 21 };
    if (begins ("maj9"))
        return { 0, 4, 7, 11, 14 };
    if (begins ("maj7"))
        return { 0, 4, 7, 11 };

    // Half-diminished before minor7 so min7b5 is never stripped to min7.
    if (begins ("min7b5") || begins ("min7-5") || begins ("m7b5") || begins ("m7-5") || begins ("halfdim"))
        return { 0, 3, 6, 10 };

    // K1: chords the parser used to read as plain major or as the wrong seventh.
    if (suffix == juce::String::fromUTF8 ("\xC2\xB0"))                       // a lone degree sign is diminished
        return { 0, 3, 6 };
    if (begins ("aug7") || begins ("+7") || begins ("7#5") || begins ("7+5") || begins ("7aug"))
        return { 0, 4, 8, 10 };
    if (begins ("7b5") || begins ("7-5"))
        return { 0, 4, 6, 10 };
    if (begins ("13sus"))                                                      // sus chords drop the third
        return { 0, 5, 7, 10, 14, 21 };
    if (begins ("11sus"))
        return { 0, 5, 7, 10, 14 };
    if (begins ("9sus"))
        return { 0, 5, 7, 10, 14 };
    if (begins ("7sus"))
        return { 0, 5, 7, 10 };

    // Minor family, longest first so min7 is not a plain minor triad.
    if (begins ("min13"))
        return { 0, 3, 7, 10, 14, 21 };
    if (begins ("min11"))
        return { 0, 3, 7, 10, 14, 17 };
    if (begins ("min9"))
        return { 0, 3, 7, 10, 14 };
    if (begins ("min7"))
        return { 0, 3, 7, 10 };
    if (begins ("min"))
        return { 0, 3, 7 };
    if (begins ("m13"))
        return { 0, 3, 7, 10, 14, 21 };
    if (begins ("m11"))
        return { 0, 3, 7, 10, 14, 17 };
    if (begins ("m9"))
        return { 0, 3, 7, 10, 14 };
    if (begins ("m7"))
        return { 0, 3, 7, 10 };
    if (normalized.startsWith ("madd9"))
        return { 0, 3, 7, 14 };
    if (begins ("m6/9") || begins ("m69"))
        return { 0, 3, 7, 9, 14 };
    if (begins ("m6"))
        return { 0, 3, 7, 9 };
    if (lower == "m")
        return { 0, 3, 7 };

    // Suspended, diminished and augmented.
    if (begins ("dim7") || begins ("o7") || suffix.startsWith (juce::String::fromUTF8 ("\xC2\xB0" "7")))
        return { 0, 3, 6, 9 };
    if (begins ("dim") || suffix == "o")
        return { 0, 3, 6 };
    if (begins ("aug") || suffix == "+")
        return { 0, 4, 8 };
    if (begins ("7sus4"))
        return { 0, 5, 7, 10 };
    if (begins ("sus4") || suffix == "sus")
        return { 0, 5, 7 };
    if (begins ("sus2"))
        return { 0, 2, 7 };
    if (begins ("6/9") || begins ("69"))
        return { 0, 4, 7, 9, 14 };
    if (lower == "6")
        return { 0, 4, 7, 9 };
    if (normalized.startsWith ("add9"))
        return { 0, 4, 7, 14 };

    // Altered dominant shells.
    if (begins ("7alt"))
        return { 0, 4, 10, 13, 15, 20 };
    if (begins ("7b9"))
        return { 0, 4, 7, 10, 13 };
    if (begins ("7#9"))
        return { 0, 4, 7, 10, 15 };
    if (begins ("7#11"))
        return { 0, 4, 7, 10, 18 };
    if (begins ("7b13"))
        return { 0, 4, 7, 10, 20 };

    // Dominant extensions keep the minor seventh.
    if (begins ("13"))
        return { 0, 4, 7, 10, 14, 21 };
    if (begins ("11"))
        return { 0, 4, 7, 10, 14, 17 };
    if (begins ("9"))
        return { 0, 4, 7, 10, 14 };
    if (begins ("7"))
        return { 0, 4, 7, 10 };

    // 2H-A10: a power chord.
    if (lower == "5")
        return { 0, 7 };

    return { 0, 4, 7 };
}

int romanLetterValue(juce::juce_wchar c)
{
    switch (juce::CharacterFunctions::toLowerCase(c)) {
        case 'i': return 1;
        case 'v': return 5;
        case 'x': return 10;
        case 'l': return 50;
        default: return 0;
    }
}

int romanValue(const juce::String& letters)
{
    int total = 0;

    for (int i = 0; i < letters.length(); ++i) {
        const int value = romanLetterValue(letters[i]);
        const int next = i + 1 < letters.length() ? romanLetterValue(letters[i + 1]) : 0;
        total += value < next ? -value : value;
    }

    return total;
}

bool isRomanLetter(juce::juce_wchar c)
{
    return romanLetterValue(c) > 0;
}

} // namespace

std::optional<ComposeEngine::Chord> ComposeEngine::parseChordSymbol(const juce::String& text)
{
    const auto trimmed = text.trim();

    if (trimmed.isEmpty())
        return std::nullopt;

    // W0-7: "N.C.", "NC" and "N.C" mean no chord. The band rests, so there are no intervals.
    const auto upper = trimmed.toUpperCase();

    if (upper == "N.C." || upper == "NC" || upper == "N.C") {
        Chord none;
        none.symbol = trimmed;
        none.intervals.clear();
        none.noChord = true;
        return none;
    }

    int rootPc = noteNameToPitchClass(trimmed.substring(0, 1));
    int consumed = 1;

    if (rootPc < 0)
        return std::nullopt;

    while (consumed < trimmed.length()
           && (trimmed[consumed] == '#' || trimmed[consumed] == 'b')) {
        rootPc = positiveMod(rootPc + (trimmed[consumed] == '#' ? 1 : -1), 12);
        ++consumed;
    }

    auto suffix = trimmed.substring(consumed).trim();
    Chord chord;
    chord.rootPc = rootPc;
    chord.symbol = trimmed;

    const int slash = suffix.indexOfChar('/');

    if (slash >= 0) {
        const auto bassName = suffix.substring(slash + 1).trim();
        const int bass = noteNameToPitchClass(bassName);

        if (bass >= 0) {
            chord.bassPc = bass;
            suffix = suffix.substring(0, slash).trim();
        }
    }

    chord.intervals = chordIntervalsForSuffix(suffix);
    return chord;
}

std::optional<ComposeEngine::Chord> ComposeEngine::parseRomanNumeral(const juce::String& numeralIn,
                                                                     const Key& key)
{
    auto numeral = numeralIn.trim();

    if (numeral.isEmpty())
        return std::nullopt;

    int accidental = 0;

    while (numeral.isNotEmpty() && (numeral[0] == 'b' || numeral[0] == '#')) {
        accidental += numeral[0] == '#' ? 1 : -1;
        numeral = numeral.substring(1);
    }

    int letterCount = 0;

    while (letterCount < numeral.length() && isRomanLetter(numeral[letterCount]))
        ++letterCount;

    if (letterCount == 0)
        return std::nullopt;

    const auto letters = numeral.substring(0, letterCount);
    const auto suffix = numeral.substring(letterCount).trim();
    const int degree = romanValue(letters);

    if (degree < 1)
        return std::nullopt;

    const bool minorByCase = juce::CharacterFunctions::isLowerCase(letters[0]);
    const auto& scale = intervalsFor(key.scale);
    const int index = positiveMod(degree - 1, 7);
    const int octaveSteps = floorDivide(degree - 1, 7);
    const int semis = key.rootPc + scale[static_cast<std::size_t>(index)]
                      + 12 * octaveSteps + accidental;

    Chord chord;
    chord.rootPc = positiveMod(semis, 12);
    chord.symbol = numeralIn.trim();

    const auto lowerSuffix = suffix.toLowerCase();

    if (lowerSuffix.startsWith("maj7")) {
        chord.intervals = { 0, 4, 7, 11 };
    } else if (lowerSuffix.startsWith("dim7") || lowerSuffix == "o7") {
        chord.intervals = { 0, 3, 6, 9 };
    } else if (lowerSuffix.startsWith("dim") || lowerSuffix == "o") {
        chord.intervals = { 0, 3, 6 };
    } else if (lowerSuffix.startsWith("sus2")) {
        chord.intervals = { 0, 2, 7 };
    } else if (lowerSuffix.startsWith("sus4") || lowerSuffix.startsWith("sus")) {
        chord.intervals = { 0, 5, 7 };
    } else if (lowerSuffix.startsWith("aug") || lowerSuffix == "+") {
        chord.intervals = { 0, 4, 8 };
    } else if (lowerSuffix.startsWith("9")) {
        chord.intervals = minorByCase ? std::vector<int> { 0, 3, 7, 10, 14 }
                                      : std::vector<int> { 0, 4, 7, 10, 14 };
    } else if (lowerSuffix.startsWith("7")) {
        chord.intervals = minorByCase ? std::vector<int> { 0, 3, 7, 10 }
                                      : std::vector<int> { 0, 4, 7, 10 };
    } else if (lowerSuffix == "6") {
        chord.intervals = minorByCase ? std::vector<int> { 0, 3, 7, 9 }
                                      : std::vector<int> { 0, 4, 7, 9 };
    } else {
        chord.intervals = minorByCase ? std::vector<int> { 0, 3, 7 }
                                      : std::vector<int> { 0, 4, 7 };
    }

    return chord;
}

std::vector<int> ComposeEngine::voiceChord(const Chord& chord,
                                           const std::vector<int>& previous,
                                           int low,
                                           int high)
{
    if (chord.intervals.empty())
        return {};

    const auto addSlashBass = [&chord] (std::vector<int>& voiced) {
        if (chord.bassPc < 0 || voiced.empty())
            return;

        int bass = voiced.front() - 1;

        while (bass >= 0 && positiveMod(bass, 12) != positiveMod(chord.bassPc, 12))
            --bass;

        if (bass >= 0)
            voiced.insert(voiced.begin(), bass);
    };

    if (chord.intervals.size() == 1) {
        std::vector<int> voiced { juce::jlimit(0, 127, low) };
        addSlashBass(voiced);
        return voiced;
    }

    std::vector<int> pitchClasses;

    for (const int interval : chord.intervals)
        pitchClasses.push_back(positiveMod(chord.rootPc + interval, 12));

    const int count = static_cast<int>(pitchClasses.size());
    std::vector<int> best;
    double bestCost = std::numeric_limits<double>::max();
    const double previousMean = previous.empty()
                                    ? static_cast<double>((low + high) / 2)
                                    : [&previous] {
                                          double sum = 0.0;
                                          for (const int note : previous)
                                              sum += static_cast<double>(note);
                                          return sum / static_cast<double>(previous.size());
                                      }();

    for (int rotation = 0; rotation < count; ++rotation) {
        std::vector<int> candidate;
        int previousPitch = low - 1;

        for (int i = 0; i < count; ++i) {
            const int pc = pitchClasses[static_cast<std::size_t>((i + rotation) % count)];
            int pitch = low + positiveMod(pc - low, 12);

            while (pitch <= previousPitch)
                pitch += 12;

            candidate.push_back(pitch);
            previousPitch = pitch;
        }

        // Fold octave-spanning voicings back into the requested window.
        while (candidate.back() > high) {
            for (auto& note : candidate)
                note -= 12;
        }

        while (candidate.front() < low) {
            bool canShift = true;

            for (const int note : candidate)
                if (note + 12 > high)
                    canShift = false;

            if (! canShift)
                break;

            for (auto& note : candidate)
                note += 12;
        }

        double cost = 0.0;

        if (previous.size() == candidate.size()) {
            for (std::size_t i = 0; i < candidate.size(); ++i)
                cost += std::abs(static_cast<double>(candidate[i] - previous[i]));
        } else {
            double mean = 0.0;
            for (const int note : candidate)
                mean += static_cast<double>(note);
            mean /= static_cast<double>(candidate.size());
            cost = std::abs(mean - previousMean) * static_cast<double>(candidate.size());
        }

        // Tiny deterministic tie break so the lowest rotation wins on a tie.
        cost += static_cast<double>(rotation) * 0.001;

        if (cost < bestCost) {
            bestCost = cost;
            best = candidate;
        }
    }

    for (auto& note : best)
        note = juce::jlimit(0, 127, note);

    addSlashBass(best);
    return best;
}

namespace {

std::vector<ComposeNote> buildProgressionNotes(const ComposeEngine::ProgressionRequest& request,
                                               int maxNotes,
                                               bool& limitExceeded)
{
    std::vector<ComposeNote> notes;

    if (request.chords.isEmpty())
        return notes;

    const double beatsPerChord = std::max(0.25, request.beatsPerChord);
    const double bpm = std::max(20.0, request.bpm);
    const double strumBeats = std::max(0.0, request.strumMs) * bpm / 60000.0;
    const double humanizeBeats = std::max(0.0, request.humanize) * kHumanizeTimingMs * bpm / 60000.0;
    const int humanizeVelocity = static_cast<int>(std::lround(std::max(0.0, request.humanize) * 12.0));

    ComposeEngine::Rng timingRng(ComposeEngine::splitSeed(request.seed, 1));
    ComposeEngine::Rng velocityRng(ComposeEngine::splitSeed(request.seed, 2));

    const auto voicing = request.voicing.trim().toLowerCase();
    const auto perform = request.perform.trim().toLowerCase();
    const int low = voicing == "bass" ? 36 : (voicing == "keys" || voicing == "triads" ? 48 : 60);
    const int high = voicing == "bass" ? 48 : (voicing == "keys" || voicing == "triads" ? 76 : 88);

    std::vector<int> previous;
    double chordStart = 0.0;

    for (const auto& symbol : request.chords) {
        const auto roman = ComposeEngine::parseRomanNumeral(symbol, request.key);
        const auto chord = roman.has_value() ? roman : ComposeEngine::parseChordSymbol(symbol);

        if (! chord.has_value()) {
            chordStart += beatsPerChord;
            continue;
        }

        auto voicingNotes = ComposeEngine::voiceChord(*chord, previous, low, high);

        if (voicingNotes.empty()) {
            chordStart += beatsPerChord;
            continue;
        }

        previous = voicingNotes;

        const int noteCount = static_cast<int>(voicingNotes.size());

        if (perform == "arp") {
            const int steps = std::max(1, static_cast<int>(std::floor(beatsPerChord / 0.5)));
            const double stepBeats = beatsPerChord / static_cast<double>(steps);

            for (int step = 0; step < steps; ++step) {
                const int noteIndex = step % noteCount;
                const int pitch = voicingNotes[static_cast<std::size_t>(noteIndex)];

                double start = chordStart + static_cast<double>(step) * stepBeats;

                if (humanizeBeats > 0.0)
                    start += timingRng.nextBipolar() * humanizeBeats;

                ComposeNote note;
                note.pitch = pitch;
                note.startBeats = std::max(0.0, start);
                note.lengthBeats = std::max(0.05, stepBeats * 0.9);
                note.velocity = juce::jlimit(1, 127,
                                             88 + (noteIndex == noteCount - 1 ? 6 : 0)
                                                 + (humanizeVelocity > 0
                                                        ? velocityRng.nextInt(humanizeVelocity * 2 + 1)
                                                              - humanizeVelocity
                                                        : 0));
                note.channel = 1;

                if (static_cast<int>(notes.size()) >= maxNotes) {
                    limitExceeded = true;
                    return notes;
                }

                notes.push_back(note);
            }
        } else {
            for (int i = 0; i < noteCount; ++i) {
                double noteStart = chordStart;

                if (perform == "strum")
                    noteStart += strumBeats * static_cast<double>(i);

                if (humanizeBeats > 0.0)
                    noteStart += timingRng.nextBipolar() * humanizeBeats;

                ComposeNote note;
                note.pitch = voicingNotes[static_cast<std::size_t>(i)];
                note.startBeats = std::max(0.0, noteStart);
                note.lengthBeats = std::max(0.05, beatsPerChord * 0.95
                                                      - (noteStart - chordStart));
                note.velocity = juce::jlimit(1, 127,
                                             88 + (i == noteCount - 1 ? 6 : 0)
                                                 + (humanizeVelocity > 0
                                                        ? velocityRng.nextInt(humanizeVelocity * 2 + 1)
                                                              - humanizeVelocity
                                                        : 0));
                note.channel = 1;

                if (static_cast<int>(notes.size()) >= maxNotes) {
                    limitExceeded = true;
                    return notes;
                }

                notes.push_back(note);
            }
        }

        chordStart += beatsPerChord;
    }

    return notes;
}

} // namespace

std::vector<ComposeNote> ComposeEngine::progression(const ProgressionRequest& request)
{
    bool limitExceeded = false;
    return buildProgressionNotes(request, kMaxComposeNotes, limitExceeded);
}

//==============================================================================
juce::StringArray ComposeEngine::drumInstrumentNames()
{
    return { "kick", "snare", "sidestick", "clap", "closedHat", "openHat", "pedalHat",
             "lowTom", "midTom", "highTom", "crash", "ride", "rideBell" };
}

int ComposeEngine::drumPitchForName(const juce::String& instrumentIn)
{
    const auto instrument = instrumentIn.trim().toLowerCase().removeCharacters(" _-");

    if (instrument == "kick" || instrument == "bd" || instrument == "bassdrum")
        return 36;
    if (instrument == "snare" || instrument == "sd")
        return 38;
    if (instrument == "sidestick" || instrument == "rim" || instrument == "rimshot")
        return 37;
    if (instrument == "clap")
        return 39;
    if (instrument == "closedhat" || instrument == "ch" || instrument == "hat" || instrument == "hihat")
        return 42;
    if (instrument == "openhat" || instrument == "oh")
        return 46;
    if (instrument == "pedalhat" || instrument == "ph" || instrument == "pedal")
        return 44;
    if (instrument == "lowtom" || instrument == "tom1" || instrument == "floor")
        return 45;
    if (instrument == "midtom" || instrument == "tom2" || instrument == "tom")
        return 47;
    if (instrument == "hightom" || instrument == "tom3" || instrument == "high")
        return 50;
    if (instrument == "crash" || instrument == "crash1")
        return 49;
    if (instrument == "ride")
        return 51;
    if (instrument == "ridebell" || instrument == "bell")
        return 53;

    return 36;
}

std::vector<ComposeNote> ComposeEngine::drumGrid(const DrumGridRequest& request)
{
    std::vector<ComposeNote> notes;
    const double stepBeats = std::max(0.03125, request.stepBeats);
    const double humanizeBeats = std::max(0.0, request.humanize) * kHumanizeTimingMs
                                 * std::max(20.0, request.bpm) / 60000.0;
    const double swing = juce::jlimit(0.0, 1.0, request.swing);
    Rng timingRng(splitSeed(request.seed, 4));

    for (const auto& line : request.lines) {
        auto grid = line.grid;
        grid = grid.replaceCharacters("|", " ");
        grid = grid.replaceCharacters(" ", "");
        int stepIndex = 0;

        for (int i = 0; i < grid.length(); ++i, ++stepIndex) {
            const auto token = grid[i];

            if (token == kStepTokenRest || token == ' ' || token == '|')
                continue;

            int velocity = 100;

            if (token == kStepTokenAccent)
                velocity = 124;
            else if (token == kStepTokenGhost)
                velocity = 42;
            else if (token == kStepTokenFlam)
                velocity = 108;
            else if (token != kStepTokenNormal)
                continue;

            double start = static_cast<double>(stepIndex) * stepBeats;

            if (stepIndex % 2 == 1)
                start += swing * stepBeats * 0.5;

            if (humanizeBeats > 0.0)
                start = std::max(0.0, start + timingRng.nextBipolar() * humanizeBeats);

            ComposeNote note;
            note.pitch = juce::jlimit(0, 127, line.pitch);
            note.startBeats = start;
            note.lengthBeats = std::min(stepBeats * 0.9, 0.25);
            note.velocity = velocity;
            note.channel = 10;
            notes.push_back(note);

            if (token == kStepTokenFlam) {
                ComposeNote grace;
                grace.pitch = note.pitch;
                grace.startBeats = std::max(0.0, start - kFlamOffsetBeats);
                grace.lengthBeats = note.lengthBeats;
                grace.velocity = juce::jlimit(1, 127, velocity * 3 / 5);
                grace.channel = 10;
                notes.push_back(grace);
            }
        }
    }

    std::sort(notes.begin(), notes.end(), [](const ComposeNote& a, const ComposeNote& b) {
        if (a.startBeats != b.startBeats)
            return a.startBeats < b.startBeats;
        return a.pitch < b.pitch;
    });

    return notes;
}

double ComposeEngine::drumGridLengthBeats(const DrumGridRequest& request)
{
    int longest = 0;

    for (const auto& line : request.lines) {
        const auto grid = line.grid.replaceCharacters("|", "").replaceCharacters(" ", "");
        longest = std::max(longest, grid.length());
    }

    return static_cast<double>(std::max(1, longest)) * std::max(0.03125, request.stepBeats);
}

std::vector<bool> ComposeEngine::bjorklund(int pulses, int steps)
{
    steps = juce::jlimit(1, 256, steps);
    pulses = juce::jlimit(0, steps, pulses);

    std::vector<bool> pattern(static_cast<std::size_t>(steps), false);

    if (pulses == 0)
        return pattern;

    for (int pulse = 0; pulse < pulses; ++pulse) {
        int index = static_cast<int>(std::lround(static_cast<double>(pulse) * steps
                                                 / static_cast<double>(pulses)));
        index = positiveMod(index, steps);
        pattern[static_cast<std::size_t>(index)] = true;
    }

    return pattern;
}

std::vector<ComposeNote> ComposeEngine::euclid(const EuclidRequest& request)
{
    std::vector<ComposeNote> notes;
    const int steps = juce::jlimit(1, 256, request.steps);
    const int pulses = juce::jlimit(0, steps, request.pulses);
    const auto pattern = bjorklund(pulses, steps);
    const double stepBeats = std::max(0.03125, request.stepBeats);
    const int rotation = positiveMod(request.rotation, steps);

    for (int i = 0; i < steps; ++i) {
        const int source = positiveMod(i - rotation, steps);

        if (! pattern[static_cast<std::size_t>(source)])
            continue;

        ComposeNote note;
        note.pitch = juce::jlimit(0, 127, request.pitch);
        note.startBeats = static_cast<double>(i) * stepBeats;
        note.lengthBeats = std::max(0.03125, stepBeats * 0.5);
        note.velocity = juce::jlimit(1, 127, request.velocity);
        note.channel = juce::jlimit(1, 16, request.channel);
        notes.push_back(note);
    }

    return notes;
}

//==============================================================================
std::vector<ComposeEngine::SeqStep> ComposeEngine::parseSeqPattern(const juce::String& pattern)
{
    std::vector<SeqStep> steps;
    auto cleaned = pattern;
    cleaned = cleaned.replaceCharacters("|", " ");
    const auto tokens = juce::StringArray::fromTokens(cleaned, " \t\r\n", "");

    for (const auto& raw : tokens) {
        auto token = raw.trim();

        if (token.isEmpty())
            continue;

        SeqStep step;

        // Modifier prefix: > accent, - slide, ^ / v octave shifts.
        int cursor = 0;
        bool keepParsing = true;
        int octaveShift = 0;

        while (keepParsing && cursor < token.length()) {
            switch (token[cursor]) {
                case '>': step.accent = true; ++cursor; break;
                case '-': step.slide = true; ++cursor; break;
                case '^': ++octaveShift; ++cursor; break;
                case 'v': --octaveShift; ++cursor; break;
                case '+': step.accent = true; ++cursor; break;
                default: keepParsing = false; break;
            }
        }

        auto body = token.substring(cursor);

        if (body.endsWithChar('_')) {
            step.tie = true;
            body = body.dropLastCharacters(1);
        }

        if (body.isEmpty() || body.equalsIgnoreCase("r") || body == ".") {
            step.rest = true;
            step.octaveOffset = octaveShift;
            steps.push_back(step);
            continue;
        }

        if (! body.containsOnly("0123456789")) {
            step.rest = true;
            step.octaveOffset = octaveShift;
            steps.push_back(step);
            continue;
        }

        step.degree = body.getIntValue();
        step.octaveOffset = octaveShift;
        steps.push_back(step);
    }

    return steps;
}

std::vector<ComposeNote> ComposeEngine::seq(const SeqRequest& request)
{
    std::vector<ComposeNote> notes;
    const auto steps = parseSeqPattern(request.pattern);

    if (steps.empty())
        return notes;

    const double stepBeats = std::max(0.03125, request.stepBeats);
    const double gateBeats = std::max(0.03125, std::min(request.gateBeats, stepBeats));
    const double bpm = std::max(20.0, request.bpm);
    const double humanizeBeats = std::max(0.0, request.humanize) * kHumanizeTimingMs * bpm / 60000.0;
    Rng timingRng(splitSeed(request.seed, 5));

    bool extendPrevious = false;
    ComposeNote* previous = nullptr;

    for (std::size_t i = 0; i < steps.size(); ++i) {
        const auto& step = steps[i];
        const double start = static_cast<double>(i) * stepBeats;

        if (step.rest) {
            extendPrevious = false;
            previous = nullptr;
            continue;
        }

        ComposeNote note;
        note.pitch = pitchForDegree(request.key, step.degree, request.octave + step.octaveOffset);
        note.startBeats = std::max(0.0, start
                                             + (humanizeBeats > 0.0
                                                    ? timingRng.nextBipolar() * humanizeBeats
                                                    : 0.0));
        note.lengthBeats = gateBeats;
        note.velocity = juce::jlimit(1, 127, request.velocity + (step.accent ? 24 : 0));

        if (step.slide)
            note.lengthBeats = stepBeats * 1.02f;

        note.channel = juce::jlimit(1, 16, request.channel);

        if (extendPrevious && previous != nullptr) {
            previous->lengthBeats = std::max(previous->lengthBeats,
                                             start + stepBeats - previous->startBeats);
            extendPrevious = step.tie;
            continue;
        }

        notes.push_back(note);
        previous = &notes.back();
        extendPrevious = step.tie;
    }

    return notes;
}

//==============================================================================
juce::StringArray ComposeEngine::shapeNames()
{
    return { "sine", "triangle", "rampUp", "rampDown", "perlin", "step" };
}

juce::String ComposeEngine::shapeToString(Shape shape)
{
    switch (shape) {
        case Shape::sine: return "sine";
        case Shape::triangle: return "triangle";
        case Shape::rampUp: return "rampUp";
        case Shape::rampDown: return "rampDown";
        case Shape::perlin: return "perlin";
        case Shape::step: return "step";
    }
    return "sine";
}

std::optional<ComposeEngine::Shape> ComposeEngine::shapeFromString(const juce::String& text)
{
    const auto lower = text.trim().toLowerCase();

    if (lower == "sine") return Shape::sine;
    if (lower == "triangle" || lower == "tri") return Shape::triangle;
    if (lower == "rampup" || lower == "ramp up" || lower == "up") return Shape::rampUp;
    if (lower == "rampdown" || lower == "ramp down" || lower == "down") return Shape::rampDown;
    if (lower == "perlin" || lower == "noise") return Shape::perlin;
    if (lower == "step" || lower == "steps") return Shape::step;

    return std::nullopt;
}

std::vector<ComposeShapePoint> ComposeEngine::automationShape(const ShapeRequest& request)
{
    std::vector<ComposeShapePoint> points;

    const double start = std::min(request.startBeat, request.endBeat);
    const double end = std::max(request.startBeat, request.endBeat);

    if (end - start <= 1.0e-9)
        return points;

    const int count = juce::jlimit(2, 1024, request.points);
    const double cycles = std::max(0.01, request.cycles);
    const float lo = std::min(request.minValue, request.maxValue);
    const float hi = std::max(request.minValue, request.maxValue);
    const auto span = hi - lo;

    Rng noiseRng(splitSeed(request.seed, 6));

    // Value noise lattice for the perlin shape.
    std::vector<double> lattice(static_cast<std::size_t>(count + 2));

    for (auto& value : lattice)
        value = noiseRng.nextDouble();

    const int stepCount = juce::jlimit(1, 128, request.steps);
    std::vector<double> stepValues(static_cast<std::size_t>(stepCount));

    for (auto& value : stepValues)
        value = noiseRng.nextDouble();

    for (int i = 0; i < count; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(count - 1);
        double value = 0.5;

        switch (request.shape) {
            case Shape::sine:
                value = 0.5 + 0.5 * std::sin(2.0 * juce::MathConstants<double>::pi * cycles * t);
                break;
            case Shape::triangle: {
                const double phase = std::fmod(t * cycles, 1.0);
                value = phase < 0.5 ? phase * 2.0 : 2.0 - phase * 2.0;
                break;
            }
            case Shape::rampUp: {
                const double phase = t * cycles;
                value = phase - std::floor(phase);
                break;
            }
            case Shape::rampDown: {
                const double phase = t * cycles;
                value = 1.0 - (phase - std::floor(phase));
                break;
            }
            case Shape::perlin: {
                const double position = t * cycles * 4.0;
                const int index = juce::jlimit(0, count, static_cast<int>(std::floor(position)));
                const double fraction = position - std::floor(position);
                const double smooth = fraction * fraction * (3.0 - 2.0 * fraction);
                value = lattice[static_cast<std::size_t>(index)] * (1.0 - smooth)
                        + lattice[static_cast<std::size_t>(index + 1)] * smooth;
                break;
            }
            case Shape::step: {
                const int index = juce::jlimit(0, stepCount - 1,
                                               static_cast<int>(std::floor(t * stepCount)));
                value = stepValues[static_cast<std::size_t>(index)];
                break;
            }
        }

        ComposeShapePoint point;
        point.beat = start + t * (end - start);
        point.value = juce::jlimit(0.0f, 1.0f,
                                   lo + static_cast<float>(juce::jlimit(0.0, 1.0, value)) * span);
        points.push_back(point);
    }

    return points;
}

//==============================================================================
juce::String ComposeEngine::notesToCanonicalText(const std::vector<ComposeNote>& notes)
{
    juce::String text;

    for (const auto& note : notes) {
        text << juce::String(note.pitch) << "|"
             << juce::String(static_cast<juce::int64>(std::llround(note.startBeats * 100000.0))) << "|"
             << juce::String(static_cast<juce::int64>(std::llround(note.lengthBeats * 100000.0))) << "|"
             << juce::String(note.velocity) << "\n";
    }

    return text;
}

juce::String ComposeEngine::noteHash(const std::vector<ComposeNote>& notes)
{
    const auto text = notesToCanonicalText(notes);
    juce::uint64 hash = 14695981039346656037ull;

    for (int i = 0; i < text.length(); ++i) {
        hash ^= static_cast<juce::uint64>(static_cast<unsigned char>(text[i]));
        hash *= 1099511628211ull;
    }

    return juce::String::toHexString(static_cast<juce::int64>(hash)).paddedLeft('0', 16).toLowerCase();
}

//==============================================================================
ComposeEngine::GeneratedClip ComposeEngine::generate(const juce::String& kind, const juce::var& args)
{
    GeneratedClip out;
    out.kind = kind;
    out.args = args;

    const auto capGeneratedNotes = [&out]() -> bool {
        if (static_cast<int>(out.notes.size()) > kMaxComposeNotes) {
            out.notes.clear();
            out.lengthBeats = 0.0;
            out.error = "The request would generate more than 20000 notes.";
            return true;
        }
        return false;
    };

    if (kind == "progression") {
        ProgressionRequest request;
        request.key = parseKey(stringProperty(args, "key", "C major")).value_or(Key {});

        if (auto* chords = objectProperty(args, "progression").getArray()) {
            for (const auto& chord : *chords)
                request.chords.add(chord.toString());
        } else {
            const auto text = stringProperty(args, "progression");
            const auto tokens = juce::StringArray::fromTokens(text, " ,", "");

            for (const auto& token : tokens)
                if (token.isNotEmpty())
                    request.chords.add(token);
        }

        const int beatsPerBar = juce::jmax(1, intProperty(args, "beatsPerBar", 4));
        request.beatsPerChord = numberProperty(args, "beatsPerChord", static_cast<double>(beatsPerBar));

        if (request.chords.size() > 64) {
            out.error = "A progression can contain at most 64 chords.";
            return out;
        }

        if (! std::isfinite(request.beatsPerChord)
            || request.beatsPerChord < 0.25 || request.beatsPerChord > 64.0) {
            out.error = "beatsPerChord must be between 0.25 and 64.";
            return out;
        }

        if (static_cast<double>(request.chords.size()) * request.beatsPerChord > 1024.0) {
            out.error = "A progression can be at most 1024 beats long.";
            return out;
        }

        request.voicing = stringProperty(args, "voicing", "lead");
        request.perform = stringProperty(args, "perform", "block");
        request.strumMs = numberProperty(args, "strumMs", 25.0);
        request.humanize = numberProperty(args, "humanize", 0.0);
        request.seed = static_cast<juce::uint32>(intProperty(args, "seed", 1));
        request.octave = intProperty(args, "octave", 4);
        request.bpm = numberProperty(args, "bpm", 120.0);
        out.name = stringProperty(args, "name",
                                  request.chords.isEmpty() ? juce::String("Progression")
                                                           : request.chords.joinIntoString(" "));
        bool limitExceeded = false;
        out.notes = buildProgressionNotes(request, kMaxComposeNotes, limitExceeded);

        if (limitExceeded) {
            out.notes.clear();
            out.lengthBeats = 0.0;
            out.error = "The progression would generate more than 20000 notes. "
                        "Use fewer chords, a shorter beatsPerChord or the block performance.";
            return out;
        }

        out.lengthBeats = static_cast<double>(juce::jmax(1, request.chords.size()))
                          * std::max(0.25, request.beatsPerChord);
        return out;
    }

    if (kind == "drumGrid") {
        DrumGridRequest request;
        request.stepBeats = numberProperty(args, "stepBeats", 0.25);
        request.swing = numberProperty(args, "swing", 0.0);
        request.humanize = numberProperty(args, "humanize", 0.0);
        request.bpm = numberProperty(args, "bpm", 120.0);
        request.seed = static_cast<juce::uint32>(intProperty(args, "seed", 1));

        if (auto* lines = objectProperty(args, "lines").getArray()) {
            for (const auto& lineVar : *lines) {
                DrumLine line;
                const auto pitch = intProperty(lineVar, "pitch", -1);
                line.pitch = pitch >= 0
                                 ? juce::jlimit(0, 127, pitch)
                                 : drumPitchForName(stringProperty(lineVar, "instrument", "kick"));
                line.grid = stringProperty(lineVar, "grid");
                request.lines.push_back(line);
            }
        } else if (auto* map = objectProperty(args, "drums").getDynamicObject()) {
            for (const auto& property : map->getProperties()) {
                DrumLine line;
                line.pitch = drumPitchForName(property.name.toString());
                line.grid = property.value.toString();
                request.lines.push_back(line);
            }
        }

        out.name = stringProperty(args, "name", "Drums");
        out.notes = drumGrid(request);
        out.lengthBeats = drumGridLengthBeats(request);
        if (capGeneratedNotes())
            return out;
        return out;
    }

    if (kind == "euclid") {
        EuclidRequest request;
        request.pulses = intProperty(args, "pulses", 5);
        request.steps = intProperty(args, "steps", 16);
        request.rotation = intProperty(args, "rotation", 0);
        const int pitch = intProperty(args, "pitch", -1);
        request.pitch = pitch >= 0
                            ? juce::jlimit(0, 127, pitch)
                            : drumPitchForName(stringProperty(args, "instrument", "snare"));
        request.velocity = intProperty(args, "velocity", 100);
        request.stepBeats = numberProperty(args, "stepBeats", 0.25);
        request.channel = intProperty(args, "channel", 10);
        out.name = stringProperty(args, "name", "Euclid");
        out.notes = euclid(request);
        out.lengthBeats = static_cast<double>(juce::jlimit(1, 256, request.steps))
                          * std::max(0.03125, request.stepBeats);
        if (capGeneratedNotes())
            return out;
        return out;
    }

    if (kind == "seq") {
        SeqRequest request;
        request.key = parseKey(stringProperty(args, "key", "C major")).value_or(Key {});
        request.pattern = stringProperty(args, "pattern");
        request.octave = intProperty(args, "octave", 4);
        request.stepBeats = numberProperty(args, "stepBeats", 0.25);
        request.gateBeats = numberProperty(args, "gateBeats", request.stepBeats * 0.8);
        request.velocity = intProperty(args, "velocity", 96);
        request.channel = intProperty(args, "channel", 1);
        request.humanize = numberProperty(args, "humanize", 0.0);
        request.bpm = numberProperty(args, "bpm", 120.0);
        request.seed = static_cast<juce::uint32>(intProperty(args, "seed", 1));
        out.name = stringProperty(args, "name", "Seq");
        out.notes = seq(request);
        out.lengthBeats = static_cast<double>(parseSeqPattern(request.pattern).size())
                          * std::max(0.03125, request.stepBeats);
        if (capGeneratedNotes())
            return out;
        return out;
    }

    return out;
}

int ComposeEngine::applyNotes(te::MidiClip& clip,
                              const std::vector<ComposeNote>& notes,
                              juce::UndoManager* um)
{
    std::vector<MidiBatchNote> batchNotes;
    batchNotes.reserve(notes.size());

    for (const auto& note : notes) {
        MidiBatchNote bn;
        bn.pitch = juce::jlimit(0, 127, note.pitch);
        bn.startBeat = std::max(0.0, note.startBeats);
        bn.lengthBeats = std::max(0.01, note.lengthBeats);
        bn.velocity = juce::jlimit(1, 127, note.velocity);
        bn.colour = 0;
        batchNotes.push_back(bn);
    }

    MidiBatchWriteOptions opts;
    opts.replaceNotes = true;
    opts.replaceControllers = true;
    opts.keepSysex = true;

    if (! batchNotes.empty())
        opts.midiChannel = te::MidiChannel(juce::jlimit(1, 16, notes.front().channel));

    writeMidiBatchToClip(clip, batchNotes, {}, opts, um);
    return static_cast<int>(batchNotes.size());
}

te::MidiClip* ComposeEngine::bakeClip(te::AudioTrack& track,
                                      double startBeat,
                                      double lengthBeats,
                                      const juce::String& name,
                                      const std::vector<ComposeNote>& notes,
                                      const juce::String& label,
                                      bool beginTransaction)
{
    auto& edit = track.edit;
    auto& um = edit.getUndoManager();

    if (beginTransaction)
        undo::beginTransaction(edit, label);

    const double start = std::max(0.0, startBeat);
    const double length = std::max(0.25, lengthBeats);
    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(start));
    const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(start + length));

    auto clip = track.insertMIDIClip(name.isNotEmpty() ? name : juce::String("Compose"),
                                     te::TimeRange(startTime, endTime), nullptr);

    if (clip == nullptr)
        return nullptr;

    applyNotes(*clip, notes, &um);
    return clip.get();
}

//==============================================================================
namespace {

const juce::Identifier kRecipeNode("KANTUS_COMPOSE_RECIPE");
const juce::Identifier kKindProperty("kind");
const juce::Identifier kArgsProperty("args");
const juce::Identifier kHashProperty("noteHash");
const juce::Identifier kVersionProperty("generatorVersion");
constexpr int kRecipeVersion = 1;

void resizeClipToGeneratedLength(te::MidiClip& clip, double lengthBeats)
{
    auto& edit = clip.edit;
    const double startBeat = edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
    const double length = std::max(0.25, lengthBeats);
    clip.setEnd(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + length)), true);
}

} // namespace

const juce::Identifier& ComposeEngine::recipeNode()
{
    return kRecipeNode;
}

std::vector<ComposeNote> ComposeEngine::notesFromClip(const te::MidiClip& clip)
{
    std::vector<ComposeNote> notes;

    for (auto* note : clip.getSequence().getNotes()) {
        if (note == nullptr)
            continue;

        ComposeNote out;
        out.pitch = note->getNoteNumber();
        out.startBeats = note->getStartBeat().inBeats();
        out.lengthBeats = note->getLengthBeats().inBeats();
        out.velocity = note->getVelocity();
        notes.push_back(out);
    }

    return notes;
}

ComposeEngine::RecipeInfo ComposeEngine::getRecipe(const te::MidiClip& clip)
{
    RecipeInfo info;
    const auto node = clip.state.getChildWithName(kRecipeNode);

    if (! node.isValid())
        return info;

    info.hasRecipe = true;
    info.kind = node.getProperty(kKindProperty).toString();
    info.noteHash = node.getProperty(kHashProperty).toString();
    const auto argsText = node.getProperty(kArgsProperty).toString();

    if (argsText.isNotEmpty())
        info.args = juce::JSON::parse(argsText);

    info.manualEdits = noteHash(notesFromClip(clip)) != info.noteHash;
    return info;
}

bool ComposeEngine::setRecipe(te::MidiClip& clip,
                              const juce::String& kind,
                              const juce::var& args,
                              const std::vector<ComposeNote>& notes,
                              juce::UndoManager* um)
{
    auto node = clip.state.getChildWithName(kRecipeNode);

    if (! node.isValid()) {
        node = juce::ValueTree(kRecipeNode);
        clip.state.addChild(node, -1, um);
    }

    node.setProperty(kKindProperty, kind, um);
    node.setProperty(kArgsProperty, juce::JSON::toString(args, true), um);
    node.setProperty(kHashProperty, noteHash(notes), um);
    node.setProperty(kVersionProperty, kRecipeVersion, um);
    return true;
}

bool ComposeEngine::detachRecipe(te::MidiClip& clip, juce::UndoManager* um)
{
    auto node = clip.state.getChildWithName(kRecipeNode);

    if (! node.isValid())
        return false;

    clip.state.removeChild(node, um);
    return true;
}

bool ComposeEngine::regenerateFromRecipe(te::MidiClip& clip, const juce::String& label)
{
    const auto info = getRecipe(clip);

    if (! info.hasRecipe || info.kind.isEmpty())
        return false;

    auto& um = clip.edit.getUndoManager();
    const auto generated = generate(info.kind, info.args);

    if (generated.error.isNotEmpty() || (generated.notes.empty() && ! generated.lengthBeats))
        return false;

    undo::beginTransaction(clip.edit, label);
    applyNotes(clip, generated.notes, &um);
    setRecipe(clip, info.kind, info.args, generated.notes, &um);
    resizeClipToGeneratedLength(clip, generated.lengthBeats);
    return true;
}

bool ComposeEngine::updateRecipe(te::MidiClip& clip,
                                 const juce::var& patch,
                                 bool force,
                                 juce::String& errorOut,
                                 const juce::String& label)
{
    const auto info = getRecipe(clip);

    if (! info.hasRecipe)
        return false;

    if (info.manualEdits && ! force) {
        errorOut = "The clip has manual MIDI edits. Pass force: true to replace them.";
        return false;
    }

    auto merged = info.args;

    if (auto* target = merged.getDynamicObject()) {
        if (auto* source = patch.getDynamicObject()) {
            for (const auto& property : source->getProperties())
                target->setProperty(property.name, property.value);
        }
    }

    auto& um = clip.edit.getUndoManager();
    const auto generated = generate(info.kind, merged);

    if (generated.error.isNotEmpty()) {
        errorOut = generated.error;
        return false;
    }

    undo::beginTransaction(clip.edit, label);
    applyNotes(clip, generated.notes, &um);
    setRecipe(clip, info.kind, merged, generated.notes, &um);
    resizeClipToGeneratedLength(clip, generated.lengthBeats);
    return true;
}

} // namespace kantus
