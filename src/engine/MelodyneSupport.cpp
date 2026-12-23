#include "engine/MelodyneSupport.h"

#include "engine/PluginHostManager.h"
#include "engine/UndoScope.h"

namespace kantus {

namespace {

juce::PluginDescription findMelodyne(const PluginHostManager& host, bool requireARA)
{
    auto matches = [requireARA](const juce::PluginDescription& description) {
        return description.name.containsIgnoreCase("Melodyne")
               && (!requireARA || description.hasARAExtension);
    };

    for (const auto& description : host.getAvailableInstruments())
        if (matches(description))
            return description;

    for (const auto& description : host.getAvailableEffects())
        if (matches(description))
            return description;

    return {};
}

bool isAraCompiled()
{
   #if defined(KANTUS_ENABLE_ARA) && KANTUS_ENABLE_ARA
    return true;
   #else
    return false;
   #endif
}

} // namespace

MelodyneStatus MelodyneSupport::probe(const PluginHostManager& host)
{
    MelodyneStatus status;
    status.araCompiled = isAraCompiled();

    // Look at every matching description, not just the first: Melodyne installs
    // one VST3 that may or may not advertise the ARA extension.
    auto inspect = [&status](const juce::Array<juce::PluginDescription>& descriptions) {
        for (const auto& description : descriptions) {
            if (! description.name.containsIgnoreCase("Melodyne"))
                continue;

            status.pluginInstalled = true;
            status.pluginHasARAExtension = status.pluginHasARAExtension
                                           || description.hasARAExtension;
            if (status.pluginName.isEmpty()) {
                status.pluginName = description.name;
                status.pluginFormat = description.pluginFormatName;
            }
        }
    };

    inspect(host.getAvailableInstruments());
    inspect(host.getAvailableEffects());

    if (!status.araCompiled) {
        status.reason = "ARA hosting is not compiled in this build; Melodyne runs as a normal insert";
    } else if (!status.pluginInstalled) {
        status.reason = "ARA 2 hosting is compiled; Melodyne is not installed";
    } else if (!status.pluginHasARAExtension) {
        status.reason = "Melodyne is installed but does not advertise an ARA 2 extension";
    } else {
        status.araAvailable = true;
        status.reason = "ARA 2 hosting is compiled and Melodyne advertises an ARA 2 extension";
    }

    return status;
}

juce::PluginDescription MelodyneSupport::findPlugin(const PluginHostManager& host, bool requireARA)
{
    return findMelodyne(host, requireARA);
}

te::Plugin::Ptr MelodyneSupport::insertAsInsert(PluginHostManager& host, te::AudioTrack& track)
{
    for (const auto& description : host.getAvailableEffects()) {
        if (description.name.containsIgnoreCase("Melodyne")) {
            return host.insertVst3OnTrack(track, description,
                                          track.pluginList.size());
        }
    }

    for (const auto& description : host.getAvailableInstruments()) {
        if (description.name.containsIgnoreCase("Melodyne")) {
            return host.insertVst3OnTrack(track, description, 0);
        }
    }

    return {};
}

bool MelodyneSupport::applyARAToClip(PluginHostManager& host, te::AudioClipBase& clip,
                                     juce::String& error, bool showEditor)
{
   #if defined(KANTUS_ENABLE_ARA) && KANTUS_ENABLE_ARA \
       && defined(TRACKTION_ENABLE_ARA) && TRACKTION_ENABLE_ARA
    const auto description = findMelodyne(host, true);

    if (! description.hasARAExtension) {
        error = "Kantus found no Melodyne that can open a recording. "
                "Install the VST3 version of Melodyne 5.4 or later and start Kantus again.";
        return false;
    }

    auto& edit = clip.edit;
    undo::beginTransaction(edit, "Open in Melodyne");

    const auto oldDescription = clip.araPluginDescription.get();
    const auto oldMode = clip.getTimeStretchMode();
    const auto giveUp = [&](const char* why) {
        // The recording plays as it did before.
        clip.araPluginDescription = oldDescription;
        clip.setTimeStretchMode(oldMode);
        error = why;
        return false;
    };

    clip.araPluginDescription = description;
    clip.setTimeStretchMode(te::TimeStretcher::ara);

    if (! clip.setupARA(true))
        return giveUp("Melodyne is installed, but it could not read this recording.");

    const auto proxy = clip.getARAProxy();
    if (proxy == nullptr || ! proxy->isValid())
        return giveUp("Melodyne is installed, but it could not play this recording.");

    if (showEditor)
        te::showARAWindow(clip);

    return true;
   #else
    juce::ignoreUnused(host, clip, showEditor);
    error = "This version of Kantus can't open a recording in Melodyne. Add Melodyne as an effect instead.";
    return false;
   #endif
}

juce::String MelodyneSupport::fallbackInstructions()
{
    return "Melodyne as an insert: select the audio track, open the FX menu, add Melodyne, "
           "then use its Transfer button while the region plays. With ARA 2 compiled in, "
           "Kantus puts the selected clip into Melodyne's ARA editor instead.";
}

juce::var MelodyneSupport::toVar(const MelodyneStatus& status)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("pluginInstalled", status.pluginInstalled);
    object->setProperty("pluginHasARAExtension", status.pluginHasARAExtension);
    object->setProperty("pluginName", status.pluginName);
    object->setProperty("pluginFormat", status.pluginFormat);
    object->setProperty("araCompiled", status.araCompiled);
    object->setProperty("araAvailable", status.araAvailable);
    object->setProperty("reason", status.reason);
    object->setProperty("fallback", fallbackInstructions());
    return juce::var(object);
}

} // namespace kantus
