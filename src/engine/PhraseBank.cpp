#include "engine/PhraseBank.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

juce::String stringOf (const juce::var& object, const char* key)
{
    return object.getProperty (juce::Identifier (key), juce::var()).toString();
}

double numberOf (const juce::var& object, const char* key, double fallback)
{
    const auto value = object.getProperty (juce::Identifier (key), juce::var());

    if (value.isInt() || value.isInt64() || value.isDouble() || value.isBool())
        return static_cast<double> (value);

    if (value.isString() && value.toString().isNotEmpty()
        && value.toString().containsOnly ("0123456789.-+eE"))
        return value.toString().getDoubleValue();

    return fallback;
}

int intOf (const juce::var& object, const char* key, int fallback)
{
    const auto value = object.getProperty (juce::Identifier (key), juce::var());
    if (value.isVoid() || value.isUndefined())
        return fallback;
    return static_cast<int> (std::lround (numberOf (object, key, static_cast<double> (fallback))));
}

bool boolOf (const juce::var& object, const char* key, bool fallback)
{
    const auto value = object.getProperty (juce::Identifier (key), juce::var());

    if (value.isBool())
        return static_cast<bool> (value);
    if (value.isInt() || value.isInt64() || value.isDouble())
        return std::abs (static_cast<double> (value)) > 0.5;
    if (value.isString())
        return value.toString().equalsIgnoreCase ("true");

    return fallback;
}

/** True when the phrase's meter is 4/4. A missing meter is 4/4: every bank phrase states one. */
bool isFourFour (const juce::var& phraseVar)
{
    const auto meter = phraseVar.getProperty (juce::Identifier ("meter"), juce::var());

    if (const auto* array = meter.getArray())
    {
        if (array->size() < 2)
            return true;

        const auto numerator = static_cast<int> (std::lround (static_cast<double> ((*array)[0])));
        const auto denominator = static_cast<int> (std::lround (static_cast<double> ((*array)[1])));
        return numerator == 4 && denominator == 4;
    }

    return true;
}

bool parsePhrase (const juce::var& value, const juce::String& fileGenre, const juce::String& fileRole,
                  Phrase& out)
{
    if (! value.isObject())
        return false;

    if (boolOf (value, "holdout", false))
        return false;

    if (! isFourFour (value))
        return false;

    const auto events = value.getProperty (juce::Identifier ("events"), juce::var());
    const auto* eventArray = events.getArray();

    if (eventArray == nullptr || eventArray->isEmpty())
        return false;

    out = Phrase();
    out.id = stringOf (value, "id");
    out.genre = stringOf (value, "genre");
    out.role = stringOf (value, "role");

    if (out.genre.isEmpty())
        out.genre = fileGenre;
    if (out.role.isEmpty())
        out.role = fileRole;

    out.kind = stringOf (value, "kind");
    out.tier = stringOf (value, "tier");
    out.source = stringOf (value, "source");
    out.bars = juce::jmax (1, intOf (value, "bars", 4));
    out.sourceBpm = juce::jmax (1.0, numberOf (value, "source_bpm", 120.0));

    const auto swing = value.getProperty (juce::Identifier ("swing_ratio"), juce::var());
    out.swingRatio = (swing.isVoid() || swing.isUndefined() || swing.isString())
                         ? -1.0
                         : numberOf (value, "swing_ratio", -1.0);

    out.energy = juce::jlimit (0.0, 1.0, numberOf (value, "energy", 0.5));
    out.complexity = juce::jlimit (0.0, 1.0, numberOf (value, "complexity", 0.5));

    if (const auto* chords = value.getProperty (juce::Identifier ("chords"), juce::var()).getArray())
    {
        for (const auto& chordVar : *chords)
        {
            PhraseChord chord;
            chord.beat = numberOf (chordVar, "beat", 0.0);
            chord.rootPc = intOf (chordVar, "root_pc", 0);
            chord.quality = stringOf (chordVar, "quality");
            out.chords.push_back (std::move (chord));
        }
    }

    for (const auto& eventVar : *eventArray)
    {
        if (! eventVar.isObject())
            continue;

        PhraseEvent event;
        event.gridBeat = numberOf (eventVar, "grid_beat", 0.0);
        event.offsetMs = numberOf (eventVar, "offset_ms", 0.0);
        event.durBeats = numberOf (eventVar, "dur_beats", 0.25);
        event.velocity = intOf (eventVar, "vel", 100);
        event.midi = intOf (eventVar, "midi", 60);
        event.role = stringOf (eventVar, "role");
        event.chordIndex = intOf (eventVar, "chord_index", -1);
        event.leftHand = stringOf (eventVar, "hand").equalsIgnoreCase ("LH");
        event.group = intOf (eventVar, "group", -1);
        event.string = intOf (eventVar, "string", -1);
        event.fret = intOf (eventVar, "fret", -1);

        const auto accent = eventVar.getProperty (juce::Identifier ("accent"), juce::var());
        event.accent = (accent.isVoid() || accent.isUndefined()) ? -1 : intOf (eventVar, "accent", -1);

        out.events.push_back (std::move (event));
    }

    if (out.events.empty())
        return false;

    if (const auto* cc64 = value.getProperty (juce::Identifier ("cc64"), juce::var()).getArray())
    {
        for (const auto& pointVar : *cc64)
        {
            if (const auto* point = pointVar.getArray(); point != nullptr && point->size() >= 2)
                out.cc64.emplace_back (static_cast<double> ((*point)[0]),
                                       static_cast<int> (std::lround (static_cast<double> ((*point)[1]))));
        }
    }

    return true;
}

} // namespace

const PhraseBank& PhraseBank::shared()
{
    static const PhraseBank bank = [] {
        PhraseBank loaded;
        loaded.loadFromDirectory (defaultRoot());
        return loaded;
    }();

    return bank;
}

juce::File PhraseBank::defaultRoot()
{
    if (const auto overrideRoot = juce::SystemStats::getEnvironmentVariable ("KANTUS_PHRASEBANK", {});
        overrideRoot.isNotEmpty())
        return juce::File (overrideRoot);

    // The shell's Documents folder can be redirected (to OneDrive, say) while the bank tools write
    // under the home folder's Documents, as the content library allows (PatchLibrary).
    const auto documents = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                               .getChildFile ("Kantus")
                               .getChildFile ("Phrasebank")
                               .getChildFile ("bank");

    if (documents.isDirectory())
        return documents;

    return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
        .getChildFile ("Documents")
        .getChildFile ("Kantus")
        .getChildFile ("Phrasebank")
        .getChildFile ("bank");
}

const juce::StringArray& PhraseBank::genres()
{
    static const juce::StringArray list { "pop", "rock", "funk_soul", "jazz", "bossa" };
    return list;
}

juce::String PhraseBank::displayName (const juce::String& genre)
{
    if (genre == "pop")       return "Pop";
    if (genre == "rock")      return "Rock";
    if (genre == "funk_soul") return "Funk & Soul";
    if (genre == "jazz")      return "Jazz";
    if (genre == "bossa")     return "Bossa Nova";

    return genre.substring (0, 1).toUpperCase() + genre.substring (1).replaceCharacter ('_', ' ');
}

bool PhraseBank::parseStyleId (const juce::String& styleId, juce::String& role, juce::String& genre)
{
    const auto parts = juce::StringArray::fromTokens (styleId, "/", {});

    if (parts.size() != 3 || parts[0] != "played")
        return false;

    role = parts[1].trim();
    genre = parts[2].trim();

    return role.isNotEmpty() && genre.isNotEmpty();
}

juce::String PhraseBank::styleId (const juce::String& role, const juce::String& genre)
{
    return "played/" + role + "/" + genre;
}

bool PhraseBank::loadFromDirectory (const juce::File& bankDir)
{
    if (! bankDir.isDirectory())
        return false;

    bool loadedAny = false;

    for (const auto& file : bankDir.findChildFiles (juce::File::findFiles, false, "*.json"))
    {
        // <genre>_<role>.json, where a genre such as funk_soul carries its own underscore, so the
        // role is matched from the end and the genre is whatever precedes it.
        const auto stem = file.getFileNameWithoutExtension();

        juce::String fileGenre, fileRole;

        for (const auto& role : { "drums", "bass", "keys", "guitar" })
        {
            const auto suffix = "_" + juce::String (role);

            if (stem.endsWith (suffix))
            {
                fileRole = role;
                fileGenre = stem.dropLastCharacters (suffix.length());
                break;
            }
        }

        if (addText (file.loadFileAsString(), fileGenre, fileRole))
            loadedAny = true;
    }

    return loadedAny;
}

bool PhraseBank::addFromJson (const juce::String& jsonText)
{
    return addText (jsonText, {}, {});
}

bool PhraseBank::addText (const juce::String& jsonText, const juce::String& fallbackGenre,
                          const juce::String& fallbackRole)
{
    juce::var parsed;
    const auto result = juce::JSON::parse (jsonText, parsed);

    if (result.failed() || ! parsed.isObject())
        return false;

    const auto fileGenre = stringOf (parsed, "genre").isNotEmpty() ? stringOf (parsed, "genre") : fallbackGenre;
    const auto fileRole = stringOf (parsed, "role").isNotEmpty() ? stringOf (parsed, "role") : fallbackRole;
    const auto* phraseArray = parsed.getProperty (juce::Identifier ("phrases"), juce::var()).getArray();

    if (phraseArray == nullptr)
        return false;

    bool addedAny = false;

    for (const auto& phraseVar : *phraseArray)
    {
        Phrase phrase;

        if (! parsePhrase (phraseVar, fileGenre, fileRole, phrase))
            continue;

        if (fileGenre.isNotEmpty())
            phrase.genre = fileGenre;
        if (fileRole.isNotEmpty())
            phrase.role = fileRole;

        if (phrase.genre.isEmpty() || phrase.role.isEmpty())
            continue;

        addPhrase (std::move (phrase));
        addedAny = true;
    }

    return addedAny;
}

void PhraseBank::addPhrase (Phrase phrase)
{
    auto entry = std::find_if (entries.begin(), entries.end(), [&] (const Entry& e) {
        return e.genre == phrase.genre && e.role == phrase.role;
    });

    if (entry == entries.end())
    {
        entries.push_back ({ phrase.genre, phrase.role, {} });
        entry = entries.end() - 1;
    }

    entry->phrases.push_back (std::move (phrase));
    sortPhrases (entry->phrases);
}

void PhraseBank::sortPhrases (std::vector<Phrase>& list)
{
    std::stable_sort (list.begin(), list.end(), [] (const Phrase& a, const Phrase& b) {
        if (std::abs (a.energy - b.energy) > 1.0e-9)
            return a.energy < b.energy;
        return a.id < b.id;
    });
}

const std::vector<Phrase>& PhraseBank::phrases (const juce::String& genre, const juce::String& role) const
{
    static const std::vector<Phrase> empty;

    for (const auto& entry : entries)
        if (entry.genre == genre && entry.role == role)
            return entry.phrases;

    return empty;
}

bool PhraseBank::has (const juce::String& genre, const juce::String& role) const
{
    for (const auto& phrase : phrases (genre, role))
        if (phrase.isGroove())
            return true;

    return false;
}

juce::var PhraseBank::describeCatalog (const juce::String& role) const
{
    juce::Array<juce::var> list;

    for (const auto& genre : genres())
    {
        int count = 0;

        for (const auto& phrase : phrases (genre, role))
            if (phrase.isGroove())
                ++count;

        if (count == 0)
            continue;

        auto* object = new juce::DynamicObject();
        object->setProperty ("genre", genre);
        object->setProperty ("name", displayName (genre));
        object->setProperty ("count", count);
        list.add (juce::var (object));
    }

    return juce::var (list);
}

} // namespace kantus
