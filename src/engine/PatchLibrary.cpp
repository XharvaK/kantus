#include "engine/PatchLibrary.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/TrimProcessor.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/AppPaths.h"
#include "engine/BuiltInPluginPresets.h"
#include "engine/LibraryManifest.h"
#include "engine/PluginHostManager.h"
#include "engine/SmartControls.h"
#include "engine/UndoScope.h"
#include "engine/BuiltInEffects.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <unordered_set>
#include <utility>

namespace kantus {
namespace {

//==============================================================================
// Starter preset mapping. Kept beside parsePatch so a bad synthPreset is rejected when the
// file is read, not when a track is loaded.

struct StarterPresetEntry {
    const char* id;
    const char* name;
    int index;
};

constexpr std::array<StarterPresetEntry, 14> starterPresetTable { {
    { "warm_tines_ep", "Warm Electric Piano", 0 },
    { "acoustic_keys", "Acoustic Keys", 1 },
    { "analog_pad", "Analog Synth Pad", 2 },
    { "studio_drums", "Studio Drum Kit", 3 },
    { "studio_bass", "Studio Electric Bass", 4 },
    { "wurli_reed_ep", "Wurlitzer Reed EP", 5 },
    { "drawbar_organ", "Drawbar Tonewheel Organ", 6 },
    { "funky_clav", "Funky Clavinet", 7 },
    { "poly_saw_pad", "Warm Poly Saw Pad", 8 },
    { "juno_brass", "Juno Chorus Brass", 9 },
    { "sub_synth_bass", "Sub Synth Bass", 10 },
    { "plucked_nylon", "Plucked Nylon Guitar", 11 },
    { "ensemble_strings", "Warm Ensemble Strings", 12 },
    { "brass_section", "Acoustic Brass Section", 13 },
} };

int starterPresetIndex (const juce::String& presetId)
{
    for (const auto& entry : starterPresetTable)
        if (presetId.equalsIgnoreCase (entry.id))
            return entry.index;

    return -1;
}

bool isValidTrackType (const juce::String& trackType)
{
    return trackType == "instrument"
        || trackType == "audio"
        || trackType == "bus"
        || trackType == "master"
        || trackType == "drummer";
}

/** prefix.slug in lower case, lower case letters, digits and underscores only. */
bool isValidPatchId (const juce::String& id)
{
    const int dot = id.indexOfChar ('.');

    if (dot <= 0 || dot != id.lastIndexOfChar ('.') || dot == id.length() - 1)
        return false;

    for (int i = 0; i < id.length(); ++i)
    {
        const auto c = id[i];

        if (c == '.' || c == '_' || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            continue;

        return false;
    }

    return true;
}

/** "01_Acoustic_Pianos" becomes "Acoustic Pianos", for patches that omit their category. */
juce::String categoryFromFolderName (const juce::String& folderName)
{
    auto name = folderName;
    const int underscore = name.indexOfChar ('_');

    if (underscore > 0)
    {
        bool prefixIsNumeric = true;

        for (int i = 0; i < underscore; ++i)
            if (! juce::CharacterFunctions::isDigit (name[i]))
                prefixIsNumeric = false;

        if (prefixIsNumeric)
            name = name.substring (underscore + 1);
    }

    return name.replaceCharacter ('_', ' ').trim();
}

juce::String readPatchText (const juce::File& file)
{
    auto text = file.loadFileAsString();

    if (text.startsWithChar (static_cast<juce::juce_wchar> (0xfeff)))
        text = text.substring (1);

    return text;
}

//==============================================================================
// JSON helpers

bool parseFxList (const juce::var& value,
                  const juce::String& fieldName,
                  std::vector<PatchFx>& out,
                  juce::String* error)
{
    auto fail = [error] (const juce::String& message)
    {
        if (error != nullptr)
            *error = message;

        return false;
    };

    if (value.isVoid() || value.isUndefined())
        return true;

    const auto* array = value.getArray();

    if (array == nullptr)
        return fail (fieldName + " must be an array.");

    int index = 0;

    for (const auto& element : *array)
    {
        const auto itemName = fieldName + "[" + juce::String (index++) + "]";
        auto* object = element.getDynamicObject();

        if (object == nullptr)
            return fail (itemName + " must be an object.");

        PatchFx fx;
        fx.xmlType = object->getProperty ("xmlType").toString().trim();
        fx.preset = object->getProperty ("preset").toString().trim();
        fx.stateFile = object->getProperty ("stateFile").toString().trim();

        if (fx.xmlType.isEmpty())
            return fail (itemName + " has no xmlType.");

        const auto params = object->getProperty ("params");

        if (! params.isVoid() && ! params.isUndefined())
        {
            auto* paramsObject = params.getDynamicObject();

            if (paramsObject == nullptr)
                return fail (itemName + ".params must be an object.");

            const auto properties = paramsObject->getProperties();

            for (const auto& property : properties)
            {
                if (! property.value.isDouble()
                    && ! property.value.isInt()
                    && ! property.value.isInt64()
                    && ! property.value.isBool())
                    return fail (itemName + ".params." + property.name.toString() + " must be a number.");

                fx.params.emplace_back (property.name.toString(), static_cast<double> (property.value));
            }
        }

        out.push_back (std::move (fx));
    }

    return true;
}

bool parseSendList (const juce::var& value, std::vector<PatchSend>& out, juce::String* error)
{
    auto fail = [error] (const juce::String& message)
    {
        if (error != nullptr)
            *error = message;

        return false;
    };

    if (value.isVoid() || value.isUndefined())
        return true;

    const auto* array = value.getArray();

    if (array == nullptr)
        return fail ("sends must be an array.");

    int index = 0;

    for (const auto& element : *array)
    {
        const auto itemName = "sends[" + juce::String (index++) + "]";
        auto* object = element.getDynamicObject();

        if (object == nullptr)
            return fail (itemName + " must be an object.");

        PatchSend send;
        send.busRole = object->getProperty ("busRole").toString().trim().toLowerCase();

        if (send.busRole != "room" && send.busRole != "plate" && send.busRole != "delay")
            return fail (itemName + ".busRole must be room, plate or delay.");

        if (object->hasProperty ("levelDb"))
            send.levelDb = static_cast<double> (object->getProperty ("levelDb"));

        out.push_back (send);
    }

    return true;
}

bool parseInstrument (const juce::var& value, PatchInfo& out, juce::String* error)
{
    auto fail = [error] (const juce::String& message)
    {
        if (error != nullptr)
            *error = message;

        return false;
    };

    if (value.isVoid() || value.isUndefined())
        return true;

    auto* instrument = value.getDynamicObject();

    if (instrument == nullptr)
        return fail ("instrument must be an object.");

    if (auto* preferred = instrument->getProperty ("preferred").getDynamicObject())
    {
        out.preferredKind = preferred->getProperty ("kind").toString().trim().toLowerCase();
        out.preferredRelPath = preferred->getProperty ("relPath").toString().trim();
        out.preferredNoneReason = preferred->getProperty ("reason").toString().trim();

        if (preferred->hasProperty ("noteOffset"))
            out.preferredNoteOffset = std::clamp (static_cast<int> (preferred->getProperty ("noteOffset")), -127, 127);

        if (preferred->hasProperty ("gainDb"))
            out.preferredGainDb = std::clamp (static_cast<float> (preferred->getProperty ("gainDb")), -48.0f, 12.0f);
    }

    auto* fallback = instrument->getProperty ("fallback").getDynamicObject();

    if (fallback == nullptr)
        return fail ("instrument.fallback is required so the patch always sounds.");

    out.fallbackKind = fallback->getProperty ("kind").toString().trim();
    out.fallbackSynthPreset = fallback->getProperty ("synthPreset").toString().trim();

    if (out.fallbackSynthPreset.isEmpty())
        return fail ("instrument.fallback has no synthPreset.");

    if (starterPresetIndex (out.fallbackSynthPreset) < 0) {
        juce::StringArray presets;

        for (const auto& entry : starterPresetTable)
            presets.add (entry.id);

        return fail ("Unknown fallback synthPreset '" + out.fallbackSynthPreset
                     + "'. Use one of the " + juce::String (static_cast<int> (starterPresetTable.size()))
                     + " starter presets: " + presets.joinIntoString (", ") + ".");
    }

    return true;
}

/** The optional capabilities block (K1.5). A block that is missing or malformed leaves the patch
    without one; it never fails the load. */
void parseCapabilities (const juce::var& value, PatchInfo& out)
{
    const auto* object = value.getDynamicObject();

    if (object == nullptr)
        return;

    auto isNumber = [] (const juce::var& v)
    {
        return v.isInt() || v.isInt64() || v.isDouble();
    };

    auto readSpan = [&isNumber] (const juce::var& v, PatchCapabilities::Span& span)
    {
        const auto* spanObject = v.getDynamicObject();

        if (spanObject == nullptr)
            return false;

        const auto low = spanObject->getProperty ("low");
        const auto high = spanObject->getProperty ("high");

        if (! isNumber (low) || ! isNumber (high))
            return false;

        span.low = static_cast<int> (low);
        span.high = static_cast<int> (high);
        return span.low >= 0 && span.high <= 127 && span.low <= span.high;
    };

    PatchCapabilities caps;
    caps.derivedFrom = object->getProperty ("derivedFrom").toString().trim();

    if (! readSpan (object->getProperty ("range"), caps.range)
        || ! readSpan (object->getProperty ("sweetSpot"), caps.sweetSpot))
        return;

    // The sweet spot is the span really sampled, so it sits inside the playable range.
    if (caps.range.low > caps.sweetSpot.low || caps.sweetSpot.high > caps.range.high)
        return;

    if (const auto* articulations = object->getProperty ("articulations").getArray())
        for (const auto& item : *articulations)
        {
            const auto* entry = item.getDynamicObject();

            if (entry == nullptr || ! isNumber (entry->getProperty ("keyswitch")))
                return;

            PatchCapabilities::Articulation articulation;
            articulation.name = entry->getProperty ("name").toString().trim();
            articulation.keyswitch = static_cast<int> (entry->getProperty ("keyswitch"));
            caps.articulations.push_back (std::move (articulation));
        }

    // Drum kits only: a JSON null (pitched patches) leaves hasPercussionMap false.
    if (const auto* map = object->getProperty ("percussionMap").getDynamicObject())
    {
        caps.hasPercussionMap = true;

        for (const auto& property : map->getProperties())
        {
            const auto key = property.name.toString().trim();

            if (key.isEmpty() || ! key.containsOnly ("0123456789") || key.getIntValue() > 127)
                return;

            caps.percussionMap[key.getIntValue()] = property.value.toString().trim();
        }
    }

    const auto attack = object->getProperty ("attackOffsetMs");

    if (isNumber (attack))
        caps.attackOffsetMs = static_cast<double> (attack);

    out.capabilities = std::move (caps);
}

//==============================================================================
// Plugin lookup, kept tolerant so a patch that names an engine this build does not carry
// still loads with the rest of its chain.

juce::String normaliseXmlType (const juce::String& xmlType)
{
    if (xmlType.equalsIgnoreCase ("channelEq") || xmlType.equalsIgnoreCase ("4bandEq"))
        return ChannelEqPlugin::xmlTypeName;

    if (xmlType.equalsIgnoreCase ("compressor"))
        return ChannelDynamicsPlugin::xmlTypeName;

    if (xmlType.equalsIgnoreCase ("lowpass"))
        return StudioFilterPlugin::xmlTypeName;

    return xmlType;
}

/** Creates the plugin through the cache, or null when the type is not registered in this
    build. Debug builds probe with the plugin manager first so the cache's debug assert is
    not tripped; release builds create once instead of instantiating the type twice. */
te::Plugin::Ptr createPluginInCache (te::Edit& edit, const juce::String& xmlType)
{
    return edit.getPluginCache().createNewPlugin (xmlType, {});
}

te::Plugin::Ptr createOptionalPluginInCache (te::Edit& edit, const juce::String& xmlType)
{
#if JUCE_DEBUG
    if (edit.engine.getPluginManager().createNewPlugin (edit, xmlType, {}) == nullptr)
        return {};
#endif

    return createPluginInCache (edit, xmlType);
}

te::AutomatableParameter* findParameter (te::Plugin& plugin, const juce::String& paramID)
{
    for (auto* parameter : plugin.getAutomatableParameters())
        if (parameter != nullptr && parameter->paramID == paramID)
            return parameter;

    return nullptr;
}

void setParameterValue (te::AutomatableParameter& parameter, double value)
{
    const auto range = parameter.valueRange.getRange();
    const auto clamped = juce::jlimit (range.getStart(), range.getEnd(), static_cast<float> (value));
    parameter.setParameter (clamped, juce::sendNotificationSync);
}

/** Applies a BuiltInPluginPresets entry by name, then the patch's parameter overrides. */
void applyFxSettings (te::Plugin& plugin,
                      const juce::String& xmlType,
                      const PatchFx& settings)
{
    juce::ignoreUnused (xmlType);

    if (settings.preset.isNotEmpty())
        BuiltInPluginPresets::applyPreset (plugin, settings.preset, false);

    if (auto* eq = dynamic_cast<ChannelEqPlugin*> (&plugin))
    {
        auto setBandField = [eq] (int bandIndex, int defaultType, bool isFreq, float val)
        {
            auto band = eq->getBand (bandIndex);
            band.enabled = true;
            if (defaultType >= 0)
                band.type = defaultType;
            if (isFreq)
                band.freqHz = val;
            else
                band.gainDb = val;
            eq->setBand (bandIndex, band);
        };

        for (const auto& kv : settings.params)
        {
            const auto& k = kv.first;
            const float v = static_cast<float> (kv.second);

            if (k.equalsIgnoreCase ("lowCutHz"))
                setBandField (0, ChannelEqPlugin::LowCut, true, v);
            else if (k.equalsIgnoreCase ("highCutHz"))
                setBandField (7, ChannelEqPlugin::HighCut, true, v);
            else if (k.equalsIgnoreCase ("lowShelfFreq") || k.equalsIgnoreCase ("Low-pass freq"))
                setBandField (1, ChannelEqPlugin::LowShelf, true, v);
            else if (k.equalsIgnoreCase ("lowShelfGain") || k.equalsIgnoreCase ("Low-pass gain"))
                setBandField (1, ChannelEqPlugin::LowShelf, false, v);
            else if (k.equalsIgnoreCase ("mid1Freq") || k.equalsIgnoreCase ("Mid freq 1"))
                setBandField (3, ChannelEqPlugin::Peak, true, v);
            else if (k.equalsIgnoreCase ("mid1Gain") || k.equalsIgnoreCase ("Mid gain 1"))
                setBandField (3, ChannelEqPlugin::Peak, false, v);
            else if (k.equalsIgnoreCase ("mid2Freq") || k.equalsIgnoreCase ("Mid freq 2"))
                setBandField (5, ChannelEqPlugin::Peak, true, v);
            else if (k.equalsIgnoreCase ("mid2Gain") || k.equalsIgnoreCase ("Mid gain 2"))
                setBandField (5, ChannelEqPlugin::Peak, false, v);
            else if (k.equalsIgnoreCase ("highShelfFreq") || k.equalsIgnoreCase ("High-pass freq"))
                setBandField (6, ChannelEqPlugin::HighShelf, true, v);
            else if (k.equalsIgnoreCase ("highShelfGain") || k.equalsIgnoreCase ("High-pass gain"))
                setBandField (6, ChannelEqPlugin::HighShelf, false, v);
        }
        
    }

    if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*> (&plugin))
    {
        auto p = dyn->getParams();
        for (const auto& kv : settings.params)
        {
            const auto& k = kv.first;
            const float v = static_cast<float> (kv.second);

            if (k.equalsIgnoreCase ("gateEnabled"))
                p.gateEnabled = v >= 0.5f;
            else if (k.equalsIgnoreCase ("gateThresholdDb"))
                p.gateThresholdDb = v;
            else if (k.equalsIgnoreCase ("compEnabled"))
                p.compEnabled = v >= 0.5f;
            else if (k.equalsIgnoreCase ("thresholdDb"))
                p.thresholdDb = v;
            else if (k.equalsIgnoreCase ("ratio"))
                p.ratio = (v > 0.0f && v < 1.0f) ? (1.0f / v) : v;
            else if (k.equalsIgnoreCase ("attackMs") || k.equalsIgnoreCase ("attack"))
                p.attackMs = v;
            else if (k.equalsIgnoreCase ("releaseMs") || k.equalsIgnoreCase ("release"))
                p.releaseMs = v;
            else if (k.equalsIgnoreCase ("makeupDb") || k.equalsIgnoreCase ("output gain"))
                p.makeupDb = v;
            else if (k.equalsIgnoreCase ("limiterEnabled"))
                p.limiterEnabled = v >= 0.5f;
            else if (k.equalsIgnoreCase ("ceilingDb"))
                p.ceilingDb = v;
        }
        dyn->setParams (p);
        
    }

    if (auto* lim = dynamic_cast<MasterLimiterPlugin*> (&plugin))
    {
        auto p = lim->getParams();
        for (const auto& kv : settings.params)
        {
            const auto& k = kv.first;
            const float v = static_cast<float> (kv.second);

            if (k.equalsIgnoreCase ("ceilingDb"))
                p.ceilingDb = v;
            else if (k.equalsIgnoreCase ("lookaheadMs"))
                p.lookaheadMs = v;
            else if (k.equalsIgnoreCase ("releaseMs"))
                p.releaseMs = v;
        }
        lim->setParams (p);
        
    }

    if (auto* util = dynamic_cast<UtilityTunerPlugin*> (&plugin))
    {
        for (const auto& kv : settings.params)
        {
            const auto& k = kv.first;
            const float v = static_cast<float> (kv.second);

            if (k.equalsIgnoreCase ("gainDb"))
                util->setGainDb (v);
            else if (k.equalsIgnoreCase ("width"))
                util->setWidth (v);
            else if (k.equalsIgnoreCase ("monoSum"))
                util->setMonoSum (v >= 0.5f);
            else if (k.equalsIgnoreCase ("polarityInvert"))
                util->setPolarityInvert (v >= 0.5f);
        }
        
    }

    // These took their values above, with the ratio written either way round.
    if (dynamic_cast<ChannelDynamicsPlugin*> (&plugin) != nullptr
        || dynamic_cast<MasterLimiterPlugin*> (&plugin) != nullptr
        || dynamic_cast<UtilityTunerPlugin*> (&plugin) != nullptr)
        return;

    for (const auto& overrideValue : settings.params)
    {
        if (auto* parameter = findParameter (plugin, overrideValue.first))
        {
            setParameterValue (*parameter, overrideValue.second);
            continue;
        }

        // "thresholdDb": -18.0 applies -18 dB to the "threshold" parameter, which the engine
        // stores as a linear gain.
        if (overrideValue.first.endsWithIgnoreCase ("Db"))
            if (auto* parameter = findParameter (plugin, overrideValue.first.dropLastCharacters (2)))
                setParameterValue (*parameter, juce::Decibels::decibelsToGain (overrideValue.second));
    }
}

//==============================================================================
// Track helpers

bool shouldKeepPlugin (const te::Plugin& plugin)
{
    // Volume, meter, pre-fader Trim and an aux bus return are track plumbing, not patch
    // content: clearing the return would leave an Aux Bus track silent.
    return dynamic_cast<const te::VolumeAndPanPlugin*> (&plugin) != nullptr
        || dynamic_cast<const te::LevelMeterPlugin*> (&plugin) != nullptr
        || dynamic_cast<const TrimPlugin*> (&plugin) != nullptr
        || dynamic_cast<const te::AuxReturnPlugin*> (&plugin) != nullptr;
}

int busIndexForRole (const juce::String& busRole)
{
    if (busRole == "room")
        return 0;

    if (busRole == "plate")
        return 1;

    if (busRole == "delay")
        return 2;

    return -1;
}

bool trackNameMatchesRole (const juce::String& trackName, const juce::String& busRole)
{
    if (busRole == "room")
        return trackName.containsIgnoreCase ("room") || trackName.containsIgnoreCase ("hall");

    if (busRole == "plate")
        return trackName.containsIgnoreCase ("plate");

    if (busRole == "delay")
        return trackName.containsIgnoreCase ("delay") || trackName.containsIgnoreCase ("echo");

    return false;
}

/** The aux bus a role points at: Bus 1..3 first, then an Aux Bus track named for the role.
    Returns -1 when the session has no such bus. */
int findAuxBusForRole (te::Edit& edit, const juce::String& busRole)
{
    const int preferredBus = busIndexForRole (busRole);

    if (preferredBus < 0)
        return -1;

    int nameMatch = -1;

    for (auto* track : te::getAudioTracks (edit))
    {
        if (track == nullptr)
            continue;

        auto* auxReturn = track->pluginList.findFirstPluginOfType<te::AuxReturnPlugin>();

        if (auxReturn == nullptr)
            continue;

        const int bus = auxReturn->busNumber.get();

        if (bus == preferredBus)
            return bus;

        if (nameMatch < 0 && trackNameMatchesRole (track->getName(), busRole))
            nameMatch = bus;
    }

    return nameMatch;
}

/** Documents/Kantus/Content. */
juce::File documentContentRoot()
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

/** Loads the optional SFZ or SF2 engine of a patch, if the sample pack is installed. The
    starter preset stays audible until the bank is decoded on its worker thread. */
juce::File tryLoadPreferredInstrument (te::Plugin& plugin, const PatchInfo& patch,
                                       juce::String* note = nullptr, bool asyncInstrument = true)
{
    const bool isSfz = patch.preferredKind == "sfz";
    const bool isSf2 = patch.preferredKind == "sf2";

    if ((! isSfz && ! isSf2) || patch.preferredRelPath.isEmpty())
        return {};

    auto* starter = dynamic_cast<StarterInstrumentPlugin*> (&plugin);

    if (starter == nullptr)
        return {};

    const auto file = PatchLibrary::resolveContentFile (patch.preferredRelPath, note);

    if (! file.existsAsFile())
        return {};

    if (isSfz)
    {
        if (asyncInstrument)
            starter->loadSfzFileAsync (file);
        else
            starter->loadSfzFile (file);
    }
    else
    {
        if (asyncInstrument)
            starter->loadSf2FileAsync (file, 0);
        else
            starter->loadSf2File (file, 0);
    }

    return file;
}

/** Combined directory stamp of the factory and user patch roots. Adding, removing or
    renaming a .kpatch moves it. */
juce::int64 shallowDirectoryStamp(const juce::File& root)
{
    if (root == juce::File{} || ! root.isDirectory())
        return 0;

    std::uint64_t hash = 14695981039346656037ull;
    auto mix = [&hash](std::uint64_t v) {
        hash ^= v;
        hash *= 1099511628211ull;
    };

    mix(static_cast<std::uint64_t>(root.getLastModificationTime().toMilliseconds()));
    for (const auto& entry : juce::RangedDirectoryIterator(root, false, "*", juce::File::findDirectories)) {
        const auto dir = entry.getFile();
        const auto name = dir.getFileName();
        for (int i = 0; i < name.length(); ++i)
            mix(static_cast<std::uint64_t>(name[i]));
        mix(static_cast<std::uint64_t>(dir.getLastModificationTime().toMilliseconds()));
    }
    return static_cast<juce::int64>(hash & 0x7fffffffffffffffull);
}

juce::int64 patchesDirectoryStamp()
{
    // E3-09: stat root + immediate category folders rather than full recursive folder enumeration.
    const auto factory = shallowDirectoryStamp (PatchLibrary::locatePatchesRoot());
    const auto user = shallowDirectoryStamp (PatchLibrary::userPatchesRoot());
    const auto mixed = static_cast<std::uint64_t> (factory)
                       ^ (static_cast<std::uint64_t> (user) * 1099511628211ull);
    return static_cast<juce::int64> (mixed & 0x7fffffffffffffffull);
}

} // namespace

//==============================================================================
// Content layout and legacy aliases

namespace {
/** The test override is a single slot so a test can point the loader at a temp content root.
    The slot has its own lock because the health scan may read it off the message thread. */
juce::File& testContentRoot()
{
    static juce::File root;
    return root;
}

juce::CriticalSection& contentRootLock()
{
    static juce::CriticalSection lock;
    return lock;
}

/** The user patch root test override, same single-slot scheme as the content root. */
juce::File& testUserPatchRoot()
{
    static juce::File root;
    return root;
}

juce::CriticalSection& userPatchRootLock()
{
    static juce::CriticalSection lock;
    return lock;
}
}

juce::File PatchLibrary::contentRoot()
{
    const juce::ScopedLock sl (contentRootLock());

    if (testContentRoot().isDirectory())
        return testContentRoot();

    return documentContentRoot();
}

void PatchLibrary::setContentRootForTests (const juce::File& root)
{
    const juce::ScopedLock sl (contentRootLock());
    testContentRoot() = root.isDirectory() ? root : juce::File();
}

juce::File PatchLibrary::userPatchesRoot()
{
    const juce::ScopedLock sl (userPatchRootLock());

    if (testUserPatchRoot() != juce::File {})
        return testUserPatchRoot();

    return AppPaths::documentsDir().getChildFile ("Patches").getChildFile ("User");
}

void PatchLibrary::setUserPatchesRootForTests (const juce::File& root)
{
    // A folder that isn't there yet is made. Ignored, it sent what a test saves to the user's own folder.
    if (root != juce::File {})
        root.createDirectory();

    const juce::ScopedLock sl (userPatchRootLock());
    testUserPatchRoot() = root;
}

const std::vector<ContentAlias>& PatchLibrary::contentAliases()
{
    static const std::vector<ContentAlias> table = []
    {
        std::vector<ContentAlias> aliases;

        const auto file = resourcesRoot().getChildFile ("content-aliases.json");

        if (! file.existsAsFile())
            return aliases;

        juce::var parsed;
        const auto parseResult = juce::JSON::parse (file.loadFileAsString(), parsed);

        if (parseResult.failed())
            return aliases;

        if (auto* entries = parsed.getProperty ("entries", {}).getArray())
        {
            for (const auto& entry : *entries)
            {
                ContentAlias alias;
                alias.canonical = entry.getProperty ("canonical", {}).toString().trim();

                if (alias.canonical.isEmpty())
                    continue;

                if (auto* legacy = entry.getProperty ("legacy", {}).getArray())
                    for (const auto& item : *legacy)
                        alias.legacy.addIfNotAlreadyThere (item.toString());

                alias.fetched = static_cast<bool> (entry.getProperty ("fetched", false));
                alias.note = entry.getProperty ("note", {}).toString();
                aliases.push_back (std::move (alias));
            }
        }

        return aliases;
    }();

    return table;
}

const ContentAlias* PatchLibrary::findContentAlias (const juce::String& relPath)
{
    for (const auto& alias : contentAliases())
        if (alias.canonical == relPath)
            return &alias;

    return nullptr;
}

juce::File PatchLibrary::resolveContentFile (const juce::String& relPath, juce::String* note)
{
    if (note != nullptr)
        note->clear();

    const auto trimmed = relPath.trim();

    if (trimmed.isEmpty())
        return {};

    if (juce::File::isAbsolutePath (trimmed))
    {
        const juce::File absolute (trimmed);

        if (note != nullptr)
            *note = absolute.existsAsFile() ? "loaded " + absolute.getFullPathName()
                                            : "missing file " + trimmed;

        return absolute;
    }

    const auto root = contentRoot();
    const auto canonical = root.getChildFile (trimmed);

    if (canonical.existsAsFile())
    {
        if (note != nullptr)
            *note = "loaded " + canonical.getFullPathName();

        return canonical;
    }

    if (const auto* alias = findContentAlias (trimmed))
    {
        for (const auto& legacy : alias->legacy)
        {
            const auto candidate = root.getChildFile (legacy);

            if (! candidate.existsAsFile())
                continue;

            if (note != nullptr)
                *note = "loaded legacy " + candidate.getFullPathName();

            return candidate;
        }
    }

    if (note != nullptr)
        *note = "missing file " + trimmed;

    return canonical;
}

juce::File PatchLibrary::resolvePreferredInstrument (const PatchInfo& patch, juce::String* note)
{
    const bool supported = patch.preferredKind == "sfz" || patch.preferredKind == "sf2";

    if (! supported || patch.preferredRelPath.isEmpty())
    {
        if (note != nullptr)
            note->clear();

        return {};
    }

    return resolveContentFile (patch.preferredRelPath, note);
}

juce::String PatchLibrary::instrumentNoteFor (const juce::String& patchId) const
{
    const auto it = instrumentNotes.find (patchId);
    return it != instrumentNotes.end() ? it->second : juce::String();
}

juce::int64 PatchLibrary::contentHealthStamp()
{
    juce::int64 stamp = 0;

    auto consider = [&stamp] (const juce::File& file)
    {
        if (file.exists())
            stamp = juce::jmax (stamp, file.getLastModificationTime().toMilliseconds());
    };

    const auto root = contentRoot();
    consider (root);

    // A new library lands in a subfolder, and adding an entry updates that folder's own
    // time stamp, not the content root's. Walk the folders so a nested add is seen.
    if (root.isDirectory())
    {
        juce::Array<juce::File> folders;
        root.findChildFiles (folders, juce::File::findDirectories, true, "*");

        for (const auto& folder : folders)
            consider (folder);
    }

    consider (resourcesRoot().getChildFile ("content-aliases.json"));
    consider (locatePatchesRoot());

    return stamp;
}

ContentHealthReport PatchLibrary::scanContentHealth()
{
    ContentHealthReport report;
    report.rootStamp = contentHealthStamp();
    report.generatedAtMs = juce::Time::currentTimeMillis();

    PatchLibrary own;
    PatchLibrary& library = PatchLibrary::forThisThread (own);
    library.refresh();

    for (const auto& patch : library.allPatches())
    {
        if (patch.preferredKind != "sfz" && patch.preferredKind != "sf2"
            && patch.preferredKind != "none")
            continue;

        ContentHealthRow row;
        row.patchId = patch.id;
        row.patchName = patch.name;
        row.category = patch.category;
        row.engine = patch.preferredKind;
        row.relativePath = patch.preferredRelPath;

        if (patch.preferredKind == "none")
        {
            row.status = "fallback";
            row.detail = patch.preferredNoneReason.isNotEmpty()
                             ? "preferred none: " + patch.preferredNoneReason
                             : "preferred none: the built-in voice is the intended engine";
        }
        else
        {
            juce::String note;
            const auto file = resolvePreferredInstrument (patch, &note);

            if (file.existsAsFile())
            {
                row.status = "ready";
                row.detail = note.isNotEmpty() ? note : "loaded " + file.getFullPathName();
            }
            else
            {
                row.status = "fallback";
                row.detail = note.isNotEmpty() ? note : "missing file " + patch.preferredRelPath;
            }
        }

        if (row.status == "ready")
            ++report.readyCount;
        else
            ++report.fallbackCount;

        report.rows.push_back (std::move (row));
    }

    return report;
}

//==============================================================================
// Root discovery

juce::File PatchLibrary::locatePatchesRoot()
{
    const auto environmentRoot = juce::SystemStats::getEnvironmentVariable ("KANTUS_RESOURCES", {}).trim();
    if (environmentRoot.isEmpty()) {
        static const juce::File cachedRoot = []() -> juce::File {
            constexpr int maxUpwardSteps = 8;
            const auto executableFolder = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                                              .getParentDirectory();
            juce::Array<juce::File> candidates;
            auto add = [&candidates] (const juce::File& folder) {
                if (folder != juce::File() && ! candidates.contains (folder))
                    candidates.add (folder);
            };
            add (executableFolder.getChildFile ("resources").getChildFile ("patches"));
            add (executableFolder.getChildFile ("patches"));
            auto folder = executableFolder;
            for (int step = 0; step < maxUpwardSteps; ++step) {
                auto parent = folder.getParentDirectory();
                if (parent == folder)
                    break;
                add (parent.getChildFile ("resources").getChildFile ("patches"));
                folder = parent;
            }
            add (juce::File::getCurrentWorkingDirectory().getChildFile ("resources").getChildFile ("patches"));
            for (const auto& candidate : candidates)
                if (candidate.isDirectory())
                    return candidate;
            return executableFolder.getChildFile ("resources").getChildFile ("patches");
        }();
        return cachedRoot;
    }

    const juce::File resourcesFolder (environmentRoot);
    for (const auto& candidate : { resourcesFolder.getChildFile ("patches"),
                                   resourcesFolder.getChildFile ("resources").getChildFile ("patches"),
                                   resourcesFolder }) {
        if (candidate.isDirectory())
            return candidate;
    }

    return resourcesFolder.getChildFile ("patches");
}

juce::File PatchLibrary::resourcesRoot()
{
    const auto patchesRoot = locatePatchesRoot();

    if (patchesRoot.getFileName().equalsIgnoreCase ("patches"))
        return patchesRoot.getParentDirectory();

    return patchesRoot;
}

//==============================================================================
// Parsing

bool PatchLibrary::parsePatch (const juce::String& jsonText,
                               const juce::File& source,
                               PatchInfo& out,
                               juce::String* error)
{
    auto fail = [error] (const juce::String& message)
    {
        if (error != nullptr)
            *error = message;

        return false;
    };

    auto text = jsonText;

    if (text.startsWithChar (static_cast<juce::juce_wchar> (0xfeff)))
        text = text.substring (1);

    text = text.trim();

    if (text.isEmpty())
        return fail ("The patch file is empty.");

    const auto parsed = juce::JSON::parse (text);
    auto* object = parsed.getDynamicObject();

    if (object == nullptr)
        return fail ("The patch is not a JSON object.");

    PatchInfo info;
    info.sourceFile = source;
    info.id = object->getProperty ("id").toString().trim();
    info.name = object->getProperty ("name").toString().trim();
    info.category = object->getProperty ("category").toString().trim();
    info.subcategory = object->getProperty ("subcategory").toString().trim();
    info.trackType = object->getProperty ("trackType").toString().trim().toLowerCase();

    if (info.id.isEmpty())
        return fail ("The patch has no id.");

    if (! isValidPatchId (info.id))
        return fail ("The patch id '" + info.id + "' must look like prefix.slug in lower case.");

    if (info.name.isEmpty())
        info.name = info.id;

    if (info.category.isEmpty())
        info.category = categoryFromFolderName (source.getParentDirectory().getFileName());

    if (info.trackType.isEmpty())
        info.trackType = "instrument";

    if (! isValidTrackType (info.trackType))
        return fail ("Unknown trackType '" + info.trackType + "'.");

    if (const auto* tags = object->getProperty ("tags").getArray())
        for (const auto& tag : *tags)
        {
            const auto text2 = tag.toString().trim();

            if (text2.isNotEmpty())
                info.tags.add (text2);
        }

    if (! parseInstrument (object->getProperty ("instrument"), info, error))
        return false;

    if (const auto savedInstrument = object->getProperty ("instrumentFx");
        savedInstrument.isObject())
    {
        juce::Array<juce::var> single;
        single.add (savedInstrument);
        std::vector<PatchFx> parsed;

        if (! parseFxList (juce::var (single), "instrumentFx", parsed, error))
            return false;

        if (! parsed.empty())
            info.instrumentFx = std::move (parsed.front());

        // A saved user patch keeps its instrument's note offset on the instrument itself (N6d).
        if (auto* savedObject = savedInstrument.getDynamicObject(); savedObject != nullptr
            && savedObject->hasProperty ("noteOffset"))
            info.preferredNoteOffset = std::clamp (static_cast<int> (savedObject->getProperty ("noteOffset")), -127, 127);

        // And its patch level, the same way.
        if (auto* savedObject = savedInstrument.getDynamicObject(); savedObject != nullptr
            && savedObject->hasProperty ("gainDb"))
            info.preferredGainDb = std::clamp (static_cast<float> (savedObject->getProperty ("gainDb")), -48.0f, 12.0f);
    }

    if (! parseFxList (object->getProperty ("midiFx"), "midiFx", info.midiFx, error))
        return false;

    if (! parseFxList (object->getProperty ("audioFx"), "audioFx", info.audioFx, error))
        return false;

    if (! parseSendList (object->getProperty ("sends"), info.sends, error))
        return false;

    info.smartControls = object->getProperty ("smartControls");
    info.drumMap = object->getProperty ("drumMap").toString().trim();

    if (auto* padObj = object->getProperty ("padMap").getDynamicObject())
    {
        for (const auto& entry : padObj->getProperties())
        {
            const auto& v = entry.value;
            if (v.isInt() || v.isInt64() || v.isDouble())
                info.padMap[entry.name.toString().trim()] = static_cast<int> (v);
        }
    }

    parseCapabilities (object->getProperty ("capabilities"), info);

    out = std::move (info);
    return true;
}

//==============================================================================
// Cache

void PatchLibrary::reload()
{
    const auto stamp = patchesDirectoryStamp();
    std::vector<PatchInfo> loaded;
    std::unordered_set<juce::String> seenIds;
    const auto root = locatePatchesRoot();
    juce::Array<juce::File> files;

    if (root.isDirectory())
        root.findChildFiles (files, juce::File::findFiles, true, "*.kpatch");

    // User patches are scanned after the factory library, so a duplicate id keeps the
    // factory patch and the user file is reported in the log.
    const auto userRoot = userPatchesRoot();

    if (userRoot.isDirectory() && userRoot != root)
        userRoot.findChildFiles (files, juce::File::findFiles, true, "*.kpatch");

    // E3-08: precompute sort keys once per file instead of allocating per comparison.
    struct SortEntry {
        juce::String folderLower;
        juce::String fileLower;
        juce::File file;
    };
    std::vector<SortEntry> decorated;
    decorated.reserve (static_cast<std::size_t> (files.size()));
    for (const auto& file : files) {
        decorated.push_back ({ file.getParentDirectory().getFileName().toLowerCase(),
                               file.getFileName().toLowerCase(),
                               file });
    }
    std::sort (decorated.begin(), decorated.end(), [] (const SortEntry& a, const SortEntry& b) {
        if (a.folderLower != b.folderLower)
            return a.folderLower < b.folderLower;
        return a.fileLower < b.fileLower;
    });

    for (const auto& sorted : decorated)
    {
        const auto& file = sorted.file;
        PatchInfo info;
        juce::String error;

        if (! parsePatch (readPatchText (file), file, info, &error))
        {
            juce::Logger::writeToLog ("Kantus patch rejected (" + file.getFullPathName() + "): " + error);
            continue;
        }

        if (seenIds.count (info.id) > 0)
        {
            juce::Logger::writeToLog ("Kantus patch rejected (" + file.getFullPathName()
                                      + "): duplicate id " + info.id);
            continue;
        }

        seenIds.insert (info.id);
        loaded.push_back (std::move (info));
    }

    const juce::ScopedLock lock (cacheLock);
    patches = std::move (loaded);
    hasLoaded = true;
    loadedStamp = stamp;
}

PatchLibrary& PatchLibrary::shared()
{
    static PatchLibrary instance;
    return instance;
}

PatchLibrary& PatchLibrary::forThisThread (PatchLibrary& own)
{
    return juce::MessageManager::existsAndIsCurrentThread() ? shared() : own;
}

void PatchLibrary::refresh()
{
    const auto stamp = patchesDirectoryStamp();

    {
        const juce::ScopedLock lock (cacheLock);

        if (hasLoaded && loadedStamp == stamp)
            return;
    }

    reload();
}

void PatchLibrary::ensureLoaded() const
{
    // reload() takes the same recursive lock, so a first load happens once even when two
    // callers ask at the same time.
    const juce::ScopedLock lock (cacheLock);

    if (hasLoaded)
        return;

    const_cast<PatchLibrary*> (this)->reload();
}

const std::vector<PatchInfo>& PatchLibrary::allPatches()
{
    ensureLoaded();
    return patches;
}

std::vector<const PatchInfo*> PatchLibrary::listPatches (const juce::String& category,
                                                         const juce::String& query,
                                                         const juce::String& trackType) const
{
    ensureLoaded();

    std::vector<const PatchInfo*> results;
    juce::StringArray words;
    words.addTokens (query.trim().toLowerCase(), " ", "");
    words.removeEmptyStrings();

    for (const auto& patch : patches)
    {
        if (category.isNotEmpty() && ! patch.category.equalsIgnoreCase (category.trim()))
            continue;

        if (trackType.isNotEmpty() && ! patch.trackType.equalsIgnoreCase (trackType.trim()))
            continue;

        bool matches = true;

        for (const auto& word : words)
        {
            bool hit = patch.name.containsIgnoreCase (word)
                    || patch.id.containsIgnoreCase (word)
                    || patch.category.containsIgnoreCase (word)
                    || patch.subcategory.containsIgnoreCase (word)
                    || patch.tags.contains (word, true);

            if (! hit)
                for (const auto& tag : patch.tags)
                    if (tag.containsIgnoreCase (word))
                    {
                        hit = true;
                        break;
                    }

            if (! hit)
            {
                matches = false;
                break;
            }
        }

        if (matches)
            results.push_back (&patch);
    }

    return results;
}

namespace {

const juce::Identifier kTrackSoundProp { "kantusSound" };
const juce::Identifier kTrackSoundInstrumentProp { "kantusSoundInstrument" };

juce::String firstInstrumentId (te::AudioTrack& track)
{
    for (auto* plugin : track.pluginList)
        if (plugin != nullptr && plugin->isSynth())
            return plugin->itemID.toString();

    return {};
}

void rememberSoundOnTrack (te::AudioTrack& track, const juce::String& patchId)
{
    auto* undoManager = &track.edit.getUndoManager();
    track.state.setProperty (kTrackSoundProp, patchId, undoManager);
    track.state.setProperty (kTrackSoundInstrumentProp, firstInstrumentId (track), undoManager);
}

} // namespace

juce::String PatchLibrary::soundOnTrack (te::AudioTrack& track)
{
    return track.state[kTrackSoundInstrumentProp].toString() == firstInstrumentId (track) ? track.state[kTrackSoundProp].toString()
                                                                                          : juce::String();
}

juce::String PatchLibrary::soundNameOnTrack (te::AudioTrack& track, const juce::File& samples)
{
    const auto id = soundOnTrack (track);
    const auto* patch = id.isNotEmpty() ? shared().findPatch (id) : nullptr;
    return patch != nullptr && patch->preferredKind == "sfz" && resolvePreferredInstrument (*patch) == samples ? patch->name
                                                                                                              : juce::String();
}

void PatchLibrary::copySoundOnTrack (te::AudioTrack& from, te::AudioTrack& to)
{
    if (const auto id = soundOnTrack (from); id.isNotEmpty())
        rememberSoundOnTrack (to, id);
}

void PatchLibrary::forgetSoundOnTrack (te::AudioTrack& track)
{
    auto* undoManager = &track.edit.getUndoManager();
    track.state.removeProperty (kTrackSoundProp, undoManager);
    track.state.removeProperty (kTrackSoundInstrumentProp, undoManager);
}

juce::String soundGroupName (const juce::String& category)
{
    static const std::pair<const char*, const char*> names[] {
        { "Acoustic Pianos", "Pianos" },
        { "Electric Pianos", "Electric pianos" },
        { "Organs and Clavinets", "Organs" },
        { "Synthesizer", "Synths" },
        { "Strings and Orchestral", "Strings" },
        { "Brass and Winds", "Brass and winds" },
        { "Drum Kit", "Drums" },
        { "Electronic Drum Kit", "Electronic drums" },
        { "Mix and Bus Chains", "Mix and buses" },
        { "User", "My sounds" },
        { "Sample Banks (SFZ / SF2)", "Sample banks" },
        { "VST3 Instruments", "Plug-ins" },
    };

    for (const auto& [from, to] : names)
        if (category == from)
            return to;

    return category;
}

const PatchInfo* PatchLibrary::findPatch (const juce::String& id) const
{
    ensureLoaded();

    for (const auto& patch : patches)
        if (patch.id.equalsIgnoreCase (id.trim()))
            return &patch;

    return nullptr;
}

std::vector<std::pair<juce::String, int>> PatchLibrary::categories() const
{
    ensureLoaded();

    std::vector<std::pair<juce::String, int>> result;

    for (const auto& patch : patches)
    {
        auto found = std::find_if (result.begin(), result.end(),
                                   [&patch] (const std::pair<juce::String, int>& entry)
                                   {
                                       return entry.first == patch.category;
                                   });

        if (found == result.end())
            result.emplace_back (patch.category, 1);
        else
            ++found->second;
    }

    return result;
}

//==============================================================================
// Saving a track as a user patch

namespace {

juce::String slugForPatchName (const juce::String& name)
{
    juce::String slug;

    for (const auto character : name.toLowerCase())
        slug << (juce::CharacterFunctions::isLetterOrDigit (character) ? character : '_');

    while (slug.contains ("__"))
        slug = slug.replace ("__", "_");

    slug = slug.trimCharactersAtStart ("_").trimCharactersAtEnd ("_");
    return slug.isNotEmpty() ? slug : juce::String ("patch");
}

juce::var parametersToVar (const te::Plugin& plugin)
{
    juce::DynamicObject::Ptr params (new juce::DynamicObject());

    for (auto* parameter : plugin.getAutomatableParameters())
        if (parameter != nullptr && parameter->paramID.isNotEmpty())
            params->setProperty (parameter->paramID, static_cast<double> (parameter->getCurrentValue()));

    return params->getProperties().size() > 0 ? juce::var (params.get()) : juce::var();
}

bool needsSiblingStateFile (te::Plugin& plugin)
{
    return dynamic_cast<te::ExternalPlugin*> (&plugin) != nullptr
        || dynamic_cast<ChannelEqPlugin*> (&plugin) != nullptr
        || dynamic_cast<ChannelDynamicsPlugin*> (&plugin) != nullptr
        || dynamic_cast<te::ChorusPlugin*> (&plugin) != nullptr
        || dynamic_cast<te::PhaserPlugin*> (&plugin) != nullptr
        || dynamic_cast<te::ImpulseResponsePlugin*> (&plugin) != nullptr
        || dynamic_cast<StarterInstrumentPlugin*> (&plugin) != nullptr
        || plugin.state.getNumChildren() > 0;
}

juce::String safeCategoryFolderName (const juce::String& rawCategory)
{
    const auto trimmed = rawCategory.trim();
    if (trimmed.isEmpty())
        return "User";

    juce::String clean;
    for (const auto ch : trimmed)
        clean << ((juce::CharacterFunctions::isLetterOrDigit (ch) || ch == ' ' || ch == '_' || ch == '-')
                      ? ch
                      : '_');

    clean = clean.replace ("..", "_").trim();
    return clean.isNotEmpty() ? clean : juce::String ("User");
}

te::Plugin::Ptr createPluginFromSavedFx (te::Edit& edit, const PatchInfo& patch, const PatchFx& fx,
                                          juce::ValueTree* parsedTreeOut = nullptr)
{
    if (fx.stateFile.isNotEmpty())
    {
        const auto patchDir = patch.sourceFile.getParentDirectory();
        const auto stateFile = patchDir.getChildFile (fx.stateFile);

        if (stateFile.existsAsFile() && stateFile.isAChildOf (patchDir))
        {
            if (auto xml = juce::XmlDocument::parse (stateFile))
            {
                auto tree = juce::ValueTree::fromXml (*xml);

                if (tree.isValid())
                {
                    if (parsedTreeOut != nullptr)
                        *parsedTreeOut = tree.createCopy();

                    te::EditItemID::remapIDs (tree, nullptr, edit);

                    if (auto created = edit.getPluginCache().createNewPlugin (tree))
                        return created;
                }
            }
        }
    }

    return createOptionalPluginInCache (edit, normaliseXmlType (fx.xmlType));
}

juce::var fxToVar (te::Plugin& plugin, const juce::File& patchFile, int index)
{
    plugin.flushPluginStateToValueTree();

    juce::DynamicObject::Ptr object (new juce::DynamicObject());
    object->setProperty ("xmlType", plugin.getPluginType());

    if (auto params = parametersToVar (plugin); ! params.isVoid())
        object->setProperty ("params", params);

    // Hosted plugins and custom-state built-ins (EQ bands, dynamics, IR, SFZ/SF2) cannot
    // be rebuilt from automatable parameters alone: keep full state in a sibling file.
    if (needsSiblingStateFile (plugin))
    {
        if (auto state = plugin.state.createXml())
        {
            const auto fileName = patchFile.getFileNameWithoutExtension()
                                  + ".plugin" + juce::String (index) + ".xml";
            const auto stateFile = patchFile.getParentDirectory().getChildFile (fileName);

            if (state->writeTo (stateFile))
                object->setProperty ("stateFile", fileName);
        }
    }

    return juce::var (object.get());
}

} // namespace

SavedPatch PatchLibrary::savePatchFromTrack (te::Edit& edit, te::AudioTrack& track,
                                              const SavePatchOptions& options,
                                              juce::String* error)
{
    auto fail = [error] (const juce::String& message)
    {
        if (error != nullptr)
            *error = message;

        return SavedPatch {};
    };

    if (! te::containsTrack (edit, track))
        return fail ("The track is not part of this edit.");

    const auto name = options.name.trim();

    if (name.isEmpty())
        return fail ("A patch name is required.");

    const auto root = userPatchesRoot();

    if (! root.isDirectory() && ! root.createDirectory())
        return fail ("The user patch folder is unavailable.");

    const auto category = safeCategoryFolderName (options.category);
    const auto folder = root.getChildFile (category);

    if (! folder.isAChildOf (root) && folder != root)
        return fail ("Invalid user patch category folder.");

    if (! folder.createDirectory())
        return fail ("The user patch folder could not be created.");

    const auto slug = slugForPatchName (name);
    const auto subcatSlug = slugForPatchName (category);
    juce::File patchFile = folder.getChildFile (slug + ".kpatch");
    int suffix = 1;

    while (patchFile.existsAsFile())
        patchFile = folder.getChildFile (slug + "_" + juce::String (++suffix) + ".kpatch");

    const auto patchId = "user." + subcatSlug + "_" + slug
                         + (suffix > 1 ? "_" + juce::String (suffix) : juce::String());

    te::Plugin* instrument = nullptr;
    juce::Array<juce::var> midiFx, audioFx, sendList;
    int fxIndex = 0;

    for (auto* plugin : track.pluginList)
    {
        if (plugin == nullptr || shouldKeepPlugin (*plugin))
            continue;

        if (auto* send = dynamic_cast<te::AuxSendPlugin*> (plugin))
        {
            juce::String role;

            switch (send->busNumber)
            {
                case 0: role = "room"; break;
                case 1: role = "plate"; break;
                case 2: role = "delay"; break;
                default: continue;
            }

            juce::DynamicObject::Ptr entry (new juce::DynamicObject());
            entry->setProperty ("busRole", role);
            entry->setProperty ("levelDb", static_cast<double> (send->getGainDb()));
            sendList.add (juce::var (entry.get()));
            continue;
        }

        if (plugin->isSynth())
        {
            if (instrument == nullptr)
                instrument = plugin;

            continue;
        }

        const auto* info = findBuiltInEffect (plugin->getPluginType());
        const bool isMidi = info != nullptr && info->category == "MIDI effect";
        auto entry = fxToVar (*plugin, patchFile, fxIndex++);

        if (isMidi)
            midiFx.add (entry);
        else
            audioFx.add (entry);
    }

    juce::var instrumentVar;

    if (options.includeInstrument && instrument != nullptr)
    {
        instrumentVar = fxToVar (*instrument, patchFile, fxIndex++);

        if (auto* starter = dynamic_cast<StarterInstrumentPlugin*> (instrument))
        {
            const auto names = StarterInstrumentPlugin::getPresetNames();
            const int preset = starter->getPreset();

            if (preset >= 0 && preset < names.size())
                if (auto* object = instrumentVar.getDynamicObject())
                    object->setProperty ("preset", names[preset]);

            if (const int noteOffset = starter->getSfzNoteOffset(); noteOffset != 0)
                if (auto* object = instrumentVar.getDynamicObject())
                    object->setProperty ("noteOffset", noteOffset);

            if (const float gainDb = starter->getSfzGainDb(); gainDb != 0.0f)
                if (auto* object = instrumentVar.getDynamicObject())
                    object->setProperty ("gainDb", static_cast<double> (gainDb));
        }
    }

    juce::Array<juce::var> tagArray;

    for (const auto& tag : options.tags)
        if (tag.trim().isNotEmpty())
            tagArray.add (tag.trim());

    juce::DynamicObject::Ptr rootObject (new juce::DynamicObject());
    rootObject->setProperty ("id", patchId);
    rootObject->setProperty ("name", name);
    rootObject->setProperty ("category", "User");
    rootObject->setProperty ("subcategory", category);
    rootObject->setProperty ("trackType",
                             instrumentVar.isVoid() ? juce::String ("audio")
                                                    : juce::String ("instrument"));
    rootObject->setProperty ("tags", juce::var (tagArray));
    rootObject->setProperty ("midiFx", juce::var (midiFx));
    rootObject->setProperty ("audioFx", juce::var (audioFx));
    rootObject->setProperty ("sends", juce::var (sendList));

    if (const auto smartControls = SmartControls::toPatchVar (track); ! smartControls.isVoid())
        rootObject->setProperty ("smartControls", smartControls);

    if (! instrumentVar.isVoid())
        rootObject->setProperty ("instrumentFx", instrumentVar);

    if (! patchFile.replaceWithText (juce::JSON::toString (juce::var (rootObject.get()), true)))
        return fail ("The patch file could not be written.");

    SavedPatch saved;
    saved.file = patchFile;
    saved.patchId = patchId;
    saved.name = name;
    return saved;
}

//==============================================================================
// Loading

bool PatchLibrary::loadPatchInto (te::Edit& edit,
                                  te::AudioTrack& track,
                                  const PatchInfo& patch,
                                  juce::String* error,
                                  bool asyncInstrument,
                                  bool beginTransaction)
{
    auto fail = [error] (const juce::String& message)
    {
        if (error != nullptr)
            *error = message;

        return false;
    };

    if (! te::containsTrack (edit, track))
        return fail ("The track is not part of this edit.");

    const bool hasSavedInstrument = patch.instrumentFx.xmlType.isNotEmpty();
    const bool wantsInstrument = hasSavedInstrument || patch.fallbackSynthPreset.isNotEmpty();
    const int presetIndex = patch.fallbackSynthPreset.isNotEmpty()
                                ? starterPresetIndex (patch.fallbackSynthPreset)
                                : -1;

    if (patch.fallbackSynthPreset.isNotEmpty() && presetIndex < 0)
        return fail ("The patch names an unknown fallback preset '"
                     + patch.fallbackSynthPreset + "'.");

    struct ResolvedFx {
        PatchFx settings;
        te::Plugin::Ptr plugin;
        juce::ValueTree savedStateTree;
    };

    // Resolve the whole chain before the track changes, so a failure cannot leave it half built.
    te::Plugin::Ptr instrument;
    juce::ValueTree instrumentStateTree;

    if (hasSavedInstrument)
    {
        instrument = createPluginFromSavedFx (edit, patch, patch.instrumentFx, &instrumentStateTree);

        if (instrument == nullptr)
            return fail ("The saved instrument '" + patch.instrumentFx.xmlType
                         + "' is not available in this build.");
    }
    else if (wantsInstrument)
    {
        instrument = edit.getPluginCache().createNewPlugin (StarterInstrumentPlugin::create());

        if (instrument == nullptr)
            return fail ("The starter instrument is not available in this edit.");
    }

    auto resolve = [&edit, &patch] (const std::vector<PatchFx>& source, std::vector<ResolvedFx>& out)
    {
        for (const auto& fx : source)
        {
            const auto xmlType = normaliseXmlType (fx.xmlType);

            // Optional engines (sample packs, parallel DSP) may be absent in this build.
            juce::ValueTree savedStateTree;
            if (auto plugin = createPluginFromSavedFx (edit, patch, fx, &savedStateTree))
            {
                ResolvedFx resolved;
                resolved.settings = fx;
                resolved.settings.xmlType = xmlType;
                resolved.plugin = std::move (plugin);
                resolved.savedStateTree = std::move (savedStateTree);
                out.push_back (std::move (resolved));
            }
        }
    };

    std::vector<ResolvedFx> midiFx, audioFx;
    resolve (patch.midiFx, midiFx);
    resolve (patch.audioFx, audioFx);

    if (beginTransaction)
        undo::beginTransaction (edit, "Load Sound");

    // The new chain goes in front of the old one and the old one is removed afterwards, so a
    // failed insertion leaves the track as it was. When keeping an existing instrument, insert
    // midiFx before the kept synth and audioFx right after it.
    juce::Array<te::Plugin*> oldChain;

    for (auto* plugin : track.pluginList)
        if (plugin != nullptr && ! shouldKeepPlugin (*plugin))
        {
            // A channel strip or audio patch has no instrument section: keep the synth the
            // track already has instead of clearing it.
            if (! wantsInstrument && plugin->isSynth())
                continue;

            oldChain.add (plugin);
        }

    juce::Array<te::Plugin*> inserted;
    int midiInsertIndex = 0;

    auto insertAt = [&track, &inserted] (te::Plugin::Ptr& plugin, int& at) -> te::Plugin*
    {
        if (plugin == nullptr)
            return nullptr;

        auto result = track.pluginList.insertPlugin (plugin->state, at);

        if (result == nullptr)
            return nullptr;

        ++at;
        inserted.add (result.get());
        return result.get();
    };

    auto rollback = [&inserted, &track]()
    {
        for (auto* plugin : inserted)
            if (plugin != nullptr) {
                PluginHostManager::cleanupSidechainForDeletedPlugin(track.edit, *plugin);
                plugin->deleteFromParent();
            }

        inserted.clearQuick();
    };

    for (auto& fx : midiFx)
        if (insertAt (fx.plugin, midiInsertIndex) == nullptr)
        {
            rollback();
            return fail ("The MIDI effect '" + fx.settings.xmlType + "' could not be inserted.");
        }

    te::Plugin* instrumentInstance = nullptr;
    int audioInsertIndex = midiInsertIndex;

    if (wantsInstrument)
    {
        instrumentInstance = insertAt (instrument, audioInsertIndex);

        if (instrumentInstance == nullptr)
        {
            rollback();
            return fail ("The starter instrument could not be inserted.");
        }
    }
    else
    {
        // Advance past any kept synth so audioFx lands after the instrument.
        for (int i = audioInsertIndex; i < track.pluginList.size(); ++i)
            if (auto* p = track.pluginList[i]; p != nullptr && p->isSynth())
                audioInsertIndex = i + 1;
    }

    for (auto& fx : audioFx)
        if (insertAt (fx.plugin, audioInsertIndex) == nullptr)
        {
            rollback();
            return fail ("The audio effect '" + fx.settings.xmlType + "' could not be inserted.");
        }

    for (auto* plugin : oldChain)
        if (plugin != nullptr && track.pluginList.contains (plugin)) {
            // The plugin may own a key bus or be the sidechain destination; clear that
            // routing before removing it (plan 22 item 2H-M02).
            PluginHostManager::cleanupSidechainForDeletedPlugin(track.edit, *plugin);
            plugin->deleteFromParent();
        }

    // Settings go on after insertion so they land on the instance the list owns.
    const auto applySavedState = [&edit] (te::Plugin& plugin, const juce::ValueTree& cachedTree)
    {
        if (! cachedTree.isValid())
            return;

        auto restoredTree = cachedTree.createCopy();
        restoredTree.removeProperty (te::IDs::id, nullptr);
        te::EditItemID::remapIDs (restoredTree, nullptr, edit);
        restoredTree.setProperty (te::IDs::id, plugin.itemID.toVar(), nullptr);
        plugin.state.copyPropertiesAndChildrenFrom (restoredTree, &edit.getUndoManager());
    };

    for (auto& fx : midiFx)
        if (fx.plugin != nullptr && track.pluginList.contains (fx.plugin.get()))
        {
            applyFxSettings (*fx.plugin, fx.settings.xmlType, fx.settings);
            applySavedState (*fx.plugin, fx.savedStateTree);
        }

    for (auto& fx : audioFx)
        if (fx.plugin != nullptr && track.pluginList.contains (fx.plugin.get()))
        {
            applyFxSettings (*fx.plugin, fx.settings.xmlType, fx.settings);
            applySavedState (*fx.plugin, fx.savedStateTree);
        }

    if (instrumentInstance != nullptr && hasSavedInstrument)
    {
        if (auto* starter = dynamic_cast<StarterInstrumentPlugin*> (instrumentInstance))
        {
            const auto names = StarterInstrumentPlugin::getPresetNames();
            const int savedPreset = names.indexOf (patch.instrumentFx.preset);

            if (savedPreset >= 0)
                starter->setPreset (savedPreset);
        }

        applyFxSettings (*instrumentInstance, patch.instrumentFx.xmlType, patch.instrumentFx);
        applySavedState (*instrumentInstance, instrumentStateTree);

        if (auto* starter = dynamic_cast<StarterInstrumentPlugin*> (instrumentInstance))
        {
            // A saved instrument keeps its own offset and level unless the patch names them (N6d).
            if (patch.preferredNoteOffset != 0)
                starter->setSfzNoteOffset (patch.preferredNoteOffset);

            if (patch.preferredGainDb != 0.0f)
                starter->setSfzGainDb (patch.preferredGainDb);

            juce::String instrumentNote;
            tryLoadPreferredInstrument (*starter, patch, &instrumentNote, asyncInstrument);
            instrumentNotes[patch.id] = instrumentNote;
        }
    }
    else if (auto* starter = dynamic_cast<StarterInstrumentPlugin*> (instrumentInstance))
    {
        starter->setPreset (presetIndex);

        // The offset and level apply when the preferred SFZ plays; the built-in fallback ignores them (N6d).
        if (patch.preferredNoteOffset != 0)
            starter->setSfzNoteOffset (patch.preferredNoteOffset);

        starter->setSfzGainDb (patch.preferredGainDb);

        juce::String instrumentNote;
        tryLoadPreferredInstrument (*starter, patch, &instrumentNote, asyncInstrument);
        instrumentNotes[patch.id] = instrumentNote;
    }

    for (const auto& send : patch.sends)
    {
        const int bus = findAuxBusForRole (edit, send.busRole);

        if (bus < 0)
            continue;

        auto* auxSend = track.getAuxSendPlugin (bus, te::AuxPosition::byBus);

        if (auxSend == nullptr)
        {
            auto created = createPluginInCache (edit, te::AuxSendPlugin::xmlTypeName);
            auto* createdSend = dynamic_cast<te::AuxSendPlugin*> (created.get());

            if (createdSend == nullptr)
                continue;

            createdSend->busNumber = bus;

            int insertAt = track.pluginList.size();

            if (auto* volume = track.getVolumePlugin())
            {
                const int volumeIndex = track.pluginList.indexOf (volume);

                if (volumeIndex >= 0)
                    insertAt = volumeIndex + 1;
            }

            auto result = track.pluginList.insertPlugin (created->state, insertAt);
            auxSend = dynamic_cast<te::AuxSendPlugin*> (result.get());
        }

        if (auxSend != nullptr)
            auxSend->setGainDb (static_cast<float> (juce::jlimit (-60.0, 12.0, send.levelDb)));
    }

    if (! patch.smartControls.isVoid())
        SmartControls::applyPatchVar (edit, track, patch.smartControls, true);

    rememberSoundOnTrack (track, patch.id);
    return true;
}

} // namespace kantus
