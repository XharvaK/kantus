#include "engine/MelodyneSupport.h"

#include "engine/PluginHostManager.h"

namespace kantus {

MelodyneStatus MelodyneSupport::probe(const PluginHostManager& host)
{
    MelodyneStatus status;

   #if defined(KANTUS_ENABLE_ARA) && KANTUS_ENABLE_ARA
    status.araCompiled = true;
   #else
    status.araCompiled = false;
   #endif

    status.araAvailable = false;
    status.reason = status.araCompiled
                        ? "ARA hosting is compiled but needs a Melodyne ARA plugin and a hardware pass"
                        : "ARA hosting is not compiled in this build; Melodyne runs as a normal insert";

    for (const auto& description : host.getAvailableInstruments()) {
        if (description.name.containsIgnoreCase("Melodyne")) {
            status.pluginInstalled = true;
            status.pluginName = description.name;
            status.pluginFormat = description.pluginFormatName;
            break;
        }
    }

    if (!status.pluginInstalled) {
        for (const auto& description : host.getAvailableEffects()) {
            if (description.name.containsIgnoreCase("Melodyne")) {
                status.pluginInstalled = true;
                status.pluginName = description.name;
                status.pluginFormat = description.pluginFormatName;
                break;
            }
        }
    }

    if (status.pluginInstalled && status.araCompiled)
        status.araAvailable = true;

    return status;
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

juce::String MelodyneSupport::fallbackInstructions()
{
    return "Melodyne as an insert: select the audio track, open the FX menu, add Melodyne, "
           "then use its Transfer button while the region plays. ARA 2 hosting is the later "
           "upgrade once the ARA SDK and the Melodyne ARA build are installed.";
}

juce::var MelodyneSupport::toVar(const MelodyneStatus& status)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("pluginInstalled", status.pluginInstalled);
    object->setProperty("pluginName", status.pluginName);
    object->setProperty("pluginFormat", status.pluginFormat);
    object->setProperty("araCompiled", status.araCompiled);
    object->setProperty("araAvailable", status.araAvailable);
    object->setProperty("reason", status.reason);
    object->setProperty("fallback", fallbackInstructions());
    return juce::var(object);
}

} // namespace kantus
