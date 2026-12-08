#include "tests/PatchRulesSelfTests.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "engine/BuiltInPluginPresets.h"
#include "engine/PatchLibrary.h"

namespace kantus::tests {

namespace {

bool isDynamics (const juce::String& xmlType)
{
    // normaliseXmlType in PatchLibrary.cpp maps "compressor" to the dynamics plugin.
    return xmlType.equalsIgnoreCase (ChannelDynamicsPlugin::xmlTypeName)
        || xmlType.equalsIgnoreCase ("compressor");
}

/** Whether a dynamics effect ends with its gate on: the named preset's gate (off when the preset is
    unknown, as applyPreset leaves the plugin default), then the patch's own gateEnabled param. */
bool gateEndsOn (const PatchFx& fx)
{
    bool gate = false;
    BuiltInPluginPresets::channelDynamicsPresetGate (fx.preset, gate);

    for (const auto& param : fx.params)
        if (param.first.equalsIgnoreCase ("gateEnabled"))
            gate = param.second >= 0.5;

    return gate;
}

bool inDrumFolder (const juce::File& file)
{
    const auto folder = file.getParentDirectory().getFileName();
    return folder == "09_Drum_Kit" || folder == "10_Electronic_Drum_Kit";
}

/** True when the patch exists, is SFZ-backed and names `expected` as its instrument file. */
bool relPathIs (const PatchLibrary& library, const juce::String& id, const juce::String& expected)
{
    const auto* patch = library.findPatch (id);
    return patch != nullptr && patch->preferredKind == "sfz" && patch->preferredRelPath == expected;
}

} // namespace

void runPatchRulesSelfTests (const CheckFn& check)
{
    const auto root = PatchLibrary::locatePatchesRoot();
    juce::Array<juce::File> files;
    root.findChildFiles (files, juce::File::findFiles, true, "*.kpatch");

    // Every factory file parses on its own, and the library holds each one under its own id.
    PatchLibrary library;
    juce::StringArray parseFailures;
    int resolvedIds = 0;

    for (const auto& file : files)
    {
        PatchInfo info;
        juce::String error;

        if (! PatchLibrary::parsePatch (file.loadFileAsString(), file, info, &error))
        {
            parseFailures.add (file.getFileName() + ": " + error);
            continue;
        }

        const auto* loaded = library.findPatch (info.id);

        if (loaded != nullptr && loaded->sourceFile == file)
            ++resolvedIds;
        else
            parseFailures.add (file.getFileName() + ": not in the library under id " + info.id);
    }

    check ("every factory patch loads (" + juce::String (files.size()) + " files)",
           files.size() > 0 && parseFailures.isEmpty());
    check ("every factory patch id resolves to its own file (" + juce::String (resolvedIds) + ")",
           resolvedIds == files.size());

    // No factory patch outside the two drum folders ends with a dynamics gate on, from a preset or from
    // a gateEnabled param. Drum kits keep their gate.
    juce::StringArray gateOn;

    for (const auto& patch : library.allPatches())
    {
        if (! patch.sourceFile.isAChildOf (root) || inDrumFolder (patch.sourceFile))
            continue;

        auto gateCheck = [&gateOn, &patch] (const PatchFx& fx)
        {
            if (isDynamics (fx.xmlType) && gateEndsOn (fx))
                gateOn.add (patch.id);
        };

        gateCheck (patch.instrumentFx);

        for (const auto& fx : patch.midiFx)
            gateCheck (fx);

        for (const auto& fx : patch.audioFx)
            gateCheck (fx);
    }

    check ("no patch outside the drum folders ends with a dynamics gate on", gateOn.isEmpty());

    // Every SFZ patch carries a capabilities block that matches its relPath, with the sweet spot
    // inside the playable range, and drum kits (and only drum kits) carry a percussion map.
    int sfzPatches = 0;
    juce::StringArray badCapabilities;

    for (const auto& patch : library.allPatches())
    {
        if (! patch.sourceFile.isAChildOf (root) || patch.preferredKind != "sfz")
            continue;

        ++sfzPatches;

        if (! patch.capabilities.has_value())
        {
            badCapabilities.add (patch.id + ": no capabilities block");
            continue;
        }

        const auto& caps = *patch.capabilities;
        const bool spanOk = caps.range.low <= caps.sweetSpot.low
                         && caps.sweetSpot.low <= caps.sweetSpot.high
                         && caps.sweetSpot.high <= caps.range.high;
        const bool derivedOk = caps.derivedFrom == patch.preferredRelPath;
        const bool drum = patch.category.equalsIgnoreCase ("Drum Kit")
                       || patch.category.equalsIgnoreCase ("Electronic Drum Kit");

        if (! spanOk || ! derivedOk || caps.hasPercussionMap != drum)
            badCapabilities.add (patch.id + ": block does not match the patch");
    }

    check ("every SFZ patch has a well-formed capabilities block (" + juce::String (sfzPatches) + ")",
           sfzPatches > 0 && badCapabilities.isEmpty());

    // RB (report 71): removing the x0.72 output stage made SFZ 2.85 dB louder, so every factory sample
    // bank patch names its level. -2.85 keeps the old loudness; a patch tuned since may differ, but
    // it must name one and stay within -12 to 0 dB.
    juce::StringArray noLevel;

    for (const auto& patch : library.allPatches())
        if (patch.sourceFile.isAChildOf (root) && (patch.preferredKind == "sfz" || patch.preferredKind == "sf2")
            && (patch.preferredGainDb >= 0.0f || patch.preferredGainDb < -12.0f))
            noLevel.add (patch.id + " (" + juce::String (patch.preferredGainDb, 2) + " dB)");

    check ("every factory SFZ/SF2 patch names a level from -12 to 0 dB"
               + (noLevel.isEmpty() ? juce::String() : ": " + noLevel.joinIntoString (", ")),
           noLevel.isEmpty());

    // Both FreePats percussion kits load under their drum map ids.
    const auto* world = library.findPatch ("perc.freepats_world_percussion");
    check ("FreePats world percussion kit loads with drumMap freepats-world",
           world != nullptr && world->drumMap == "freepats-world" && world->category == "Drum Kit");

    const auto* darbuka = library.findPatch ("perc.freepats_darbuka");
    check ("FreePats darbuka kit loads with drumMap freepats-darbuka",
           darbuka != nullptr && darbuka->drumMap == "freepats-darbuka" && darbuka->category == "Drum Kit");

    // The string ensemble and soul horn patches play the merged section files.
    check ("string ensemble patches use Kantus_StringSection.sfz",
           relPathIs (library, "str.studio_string_ensemble", "SFZ/Orchestral/VSCO2/Kantus_StringSection.sfz")
           && relPathIs (library, "str.cinematic_swell_strings", "SFZ/Orchestral/VSCO2/Kantus_StringSection.sfz"));

    check ("intimate chamber strings patch uses Kantus_StringSectionQuiet.sfz",
           relPathIs (library, "str.intimate_chamber_strings", "SFZ/Orchestral/VSCO2/Kantus_StringSectionQuiet.sfz"));

    check ("soul section horns patch uses Kantus_BrassSection.sfz",
           relPathIs (library, "brass.soul_section_horns", "SFZ/Orchestral/VSCO2/Kantus_BrassSection.sfz"));
}

} // namespace kantus::tests
