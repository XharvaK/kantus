#include "engine/SessionPlayerPatch.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>
#include <vector>

namespace kantus {

namespace {

std::map<juce::String, std::array<VelocityCurveProfile, 20>>& kitCalibrations()
{
    static std::map<juce::String, std::array<VelocityCurveProfile, 20>> calibrations;
    return calibrations;
}

/** A4 MIDI note of a note name (C4 is 60), or -1 when the text is not a note name. */
int noteNumberForName (const juce::String& text)
{
    const auto trimmed = text.trim();

    if (trimmed.isEmpty())
        return -1;

    if (trimmed.containsOnly ("-0123456789"))
        return juce::jlimit (0, 127, trimmed.getIntValue());

    int pitchClass = 0;

    switch (juce::CharacterFunctions::toUpperCase (trimmed[0]))
    {
        case 'C': pitchClass = 0;  break;
        case 'D': pitchClass = 2;  break;
        case 'E': pitchClass = 4;  break;
        case 'F': pitchClass = 5;  break;
        case 'G': pitchClass = 7;  break;
        case 'A': pitchClass = 9;  break;
        case 'B': pitchClass = 11; break;
        default:  return -1;
    }

    int index = 1;

    if (trimmed.length() > 1 && trimmed[1] == '#')
    {
        ++pitchClass;
        index = 2;
    }
    else if (trimmed.length() > 1 && trimmed[1] == 'b')
    {
        --pitchClass;
        index = 2;
    }

    const auto octaveText = trimmed.substring (index);

    if (octaveText.isEmpty() || ! octaveText.containsOnly ("-0123456789"))
        return -1;

    return juce::jlimit (0, 127, (octaveText.getIntValue() + 1) * 12 + pitchClass);
}

/** One SFZ section's inherited opcodes. Global flows into group, group into region. */
struct SfzValues
{
    int key = -1;
    int lokey = -1;
    int hikey = -1;
    int lovel = 1;
    int hivel = 127;
};

void applySfzOpcodes (SfzValues& values, const juce::String& text)
{
    for (auto token : juce::StringArray::fromTokens (text, " \t\r\n", {}))
    {
        token = token.trim();

        if (token.isEmpty() || token.startsWith ("//"))
            continue;

        const auto equals = token.indexOfChar ('=');

        if (equals <= 0)
            continue;

        const auto name = token.substring (0, equals).trim().toLowerCase();
        const auto value = token.substring (equals + 1).trim();

        if (name == "key")
        {
            const int note = noteNumberForName (value);

            if (note >= 0) {
                values.key = note;
                values.lokey = -1;
                values.hikey = -1;
            }
        }
        else if (name == "pitch_keycenter")
        {
            const int note = noteNumberForName (value);

            if (note >= 0) {
                values.key = note;
                values.lokey = -1;
                values.hikey = -1;
            }
        }
        else if (name == "lokey")
        {
            const int note = noteNumberForName (value);

            if (note >= 0)
                values.lokey = note;
        }
        else if (name == "hikey")
        {
            const int note = noteNumberForName (value);

            if (note >= 0)
                values.hikey = note;
        }
        else if (name == "lovel")
        {
            values.lovel = juce::jlimit (1, 127, value.getIntValue());
        }
        else if (name == "hivel")
        {
            values.hivel = juce::jlimit (1, 127, value.getIntValue());
        }
    }
}

/** One layer per key and velocity range. Round robin variants of the same key and
    range collapse into one layer, because the layers describe the kit, not the takes. */
void collectSfzLayer (const SfzValues& values, std::vector<SessionPlayerPatch::KitLayer>& layers,
                      std::set<std::tuple<int, int, int>>& seen)
{
    auto add = [&layers, &seen, &values] (int key)
    {
        SessionPlayerPatch::KitLayer layer;
        layer.key = juce::jlimit (0, 127, key);
        layer.lovel = juce::jmin (juce::jlimit (1, 127, values.lovel),
                                  juce::jlimit (1, 127, values.hivel));
        layer.hivel = juce::jmax (juce::jlimit (1, 127, values.lovel),
                                  juce::jlimit (1, 127, values.hivel));

        if (seen.insert ({ layer.key, layer.lovel, layer.hivel }).second)
            layers.push_back (layer);
    };

    if (values.lokey >= 0 && values.hikey >= values.lokey)
    {
        for (int key = values.lokey; key <= values.hikey; ++key)
            add (key);
    }
    else if (values.key >= 0)
    {
        add (values.key);
    }
}

juce::String preprocessSfzFileText (const juce::File& file,
                                    std::map<juce::String, juce::String>& defines,
                                    std::set<juce::String>& visited,
                                    int depth)
{
    if (depth > 8 || ! file.existsAsFile())
        return {};

    const auto canonical = file.getFullPathName();
    if (! visited.insert (canonical).second)
        return {};

    juce::String out;
    const auto lines = juce::StringArray::fromLines (file.loadFileAsString());

    for (const auto& rawLine : lines)
    {
        auto line = rawLine.upToFirstOccurrenceOf ("//", false, false).trim();
        if (line.isEmpty())
            continue;

        if (line.startsWithIgnoreCase ("#define"))
        {
            auto rest = line.substring (7).trimStart();
            const int sep = rest.indexOfAnyOf (" \t");
            if (sep > 0)
            {
                const auto key = rest.substring (0, sep).trim();
                const auto val = rest.substring (sep + 1).trim();
                if (key.isNotEmpty())
                    defines[key] = val;
            }
            continue;
        }

        if (line.startsWithIgnoreCase ("#include"))
        {
            auto rest = line.substring (8).trim();
            if ((rest.startsWithChar ('"') && rest.endsWithChar ('"'))
                || (rest.startsWithChar ('\'') && rest.endsWithChar ('\'')))
                rest = rest.substring (1, rest.length() - 1);

            const auto incFile = file.getParentDirectory().getChildFile (rest.replaceCharacter ('\\', '/'));
            out << preprocessSfzFileText (incFile, defines, visited, depth + 1) << "\n";
            continue;
        }

        for (const auto& kv : defines)
            if (line.contains (kv.first))
                line = line.replace (kv.first, kv.second);

        out << line << "\n";
    }

    visited.erase (canonical);
    return out;
}

} // namespace

juce::File SessionPlayerPatch::contentRoot()
{
    const auto documents = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                               .getChildFile ("Kantus")
                               .getChildFile ("Content");

    if (documents.isDirectory())
        return documents;

    return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
        .getChildFile ("Documents")
        .getChildFile ("Kantus")
        .getChildFile ("Content");
}

std::vector<SessionPlayerPatch::KitLayer> SessionPlayerPatch::parseSfzLayers (const juce::File& sfzFile)
{
    std::vector<KitLayer> layers;

    if (! sfzFile.existsAsFile())
        return layers;

    // A state machine over the sections after flattening #include and #define directives,
    // because opcodes may run over several lines and a region inherits <global> and <group>.
    enum class Section { none, global, group, region, other };

    std::map<juce::String, juce::String> defines;
    std::set<juce::String> visited;
    const auto lines = juce::StringArray::fromLines (preprocessSfzFileText (sfzFile, defines, visited, 0));
    SfzValues globalValues;
    SfzValues groupValues;
    juce::String pending;
    Section section = Section::none;
    std::set<std::tuple<int, int, int>> seen;

    auto commit = [&] (Section target, const juce::String& text)
    {
        if (text.trim().isEmpty())
            return;

        if (target == Section::global)
        {
            applySfzOpcodes (globalValues, text);
            groupValues = globalValues;
        }
        else if (target == Section::group)
        {
            applySfzOpcodes (groupValues, text);
        }
        else if (target == Section::region)
        {
            auto values = groupValues;
            applySfzOpcodes (values, text);
            collectSfzLayer (values, layers, seen);
        }

        // <control>, <curve> and <effect> carry no key or layer opcodes we use.
    };

    for (const auto& rawLine : lines)
    {
        const auto line = rawLine.upToFirstOccurrenceOf ("//", false, false).trim();

        if (line.isEmpty() || line.startsWith ("#"))
            continue;

        if (line.startsWith ("<"))
        {
            commit (section, pending);
            pending.clear();

            const auto header = line.upToFirstOccurrenceOf (">", true, false).trim().toLowerCase();

            if (header == "<global>")
                section = Section::global;
            else if (header == "<group>")
            {
                groupValues = globalValues;
                section = Section::group;
            }
            else if (header == "<region>")
                section = Section::region;
            else
                section = Section::other;

            pending = line.fromFirstOccurrenceOf (">", false, false);
            continue;
        }

        if (section != Section::none)
            pending << " " << line;
    }

    commit (section, pending);

    return layers;
}

const std::array<VelocityCurveProfile, 20>& SessionPlayerPatch::pieceCurvesFor (const juce::String& drumMapId)
{
    static const std::array<VelocityCurveProfile, 20> none;
    const auto found = kitCalibrations().find (drumMapId);

    return found != kitCalibrations().end() ? found->second : none;
}

SessionPlayerPatch::KitCalibrationGuard::KitCalibrationGuard (const juce::String& drumMapId, bool clearFirst)
    : id (drumMapId)
{
    const auto found = kitCalibrations().find (id);

    if (found != kitCalibrations().end())
    {
        saved = found->second;
        existed = true;
    }

    if (clearFirst)
        kitCalibrations().erase (id);
}

SessionPlayerPatch::KitCalibrationGuard::~KitCalibrationGuard()
{
    if (existed)
        kitCalibrations()[id] = saved;
    else
        kitCalibrations().erase (id);
}

} // namespace kantus
