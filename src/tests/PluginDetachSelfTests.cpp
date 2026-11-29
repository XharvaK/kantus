#include "tests/PluginDetachSelfTests.h"

#include "dsp/MidiFxPlugins.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioOscillatorPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "dsp/TrimProcessor.h"
#include "engine/AudioSession.h"

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr int kDetachCycles = 50;

/** Creates and destroys one plugin of the given type kDetachCycles times in a fresh Edit.
    Returns how many of the creations produced a plugin. */
int createAndDestroyCycles(AudioSession& session, const char* xmlTypeName)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());

    int created = 0;
    for (int i = 0; i < kDetachCycles; ++i) {
        auto plugin = edit->getPluginCache().createNewPlugin(xmlTypeName, {});
        if (plugin != nullptr)
            ++created;
        // The plugin is destroyed at the end of each cycle, which runs its destructor.
    }

    return created;
}

void checkPluginCycles(AudioSession& session, const CheckFn& check, const char* displayName,
                       const char* xmlTypeName)
{
    const int created = createAndDestroyCycles(session, xmlTypeName);
    check("W1-FIX3 " + juce::String(displayName) + ": " + juce::String(kDetachCycles)
              + " create and destroy cycles in a fresh Edit, created " + juce::String(created)
              + " of " + juce::String(kDetachCycles),
          created == kDetachCycles);
}

} // namespace

void runPluginDetachSelfTests(AudioSession& session, const CheckFn& check)
{
    checkPluginCycles(session, check, "StarterInstrumentPlugin", StarterInstrumentPlugin::xmlTypeName);
    checkPluginCycles(session, check, "TapeDelayPlugin", TapeDelayPlugin::xmlTypeName);
    checkPluginCycles(session, check, "TrimPlugin", TrimPlugin::xmlTypeName);
    checkPluginCycles(session, check, "QuickSamplerPlugin", QuickSamplerPlugin::xmlTypeName);
    checkPluginCycles(session, check, "StudioMeterPlugin", StudioMeterPlugin::xmlTypeName);
    checkPluginCycles(session, check, "StudioOscillatorPlugin", StudioOscillatorPlugin::xmlTypeName);
    checkPluginCycles(session, check, "StudioDrivePlugin", StudioDrivePlugin::xmlTypeName);
    checkPluginCycles(session, check, "StudioReverbPlugin", StudioReverbPlugin::xmlTypeName);
    checkPluginCycles(session, check, "StudioFilterPlugin", StudioFilterPlugin::xmlTypeName);
    checkPluginCycles(session, check, "StudioModulationPlugin", StudioModulationPlugin::xmlTypeName);
    checkPluginCycles(session, check, "KantusArpeggiatorPlugin", KantusArpeggiatorPlugin::xmlTypeName);
    checkPluginCycles(session, check, "KantusChordTriggerPlugin", KantusChordTriggerPlugin::xmlTypeName);
    checkPluginCycles(session, check, "KantusMidiTransposerPlugin", KantusMidiTransposerPlugin::xmlTypeName);
    checkPluginCycles(session, check, "KantusNoteRepeaterPlugin", KantusNoteRepeaterPlugin::xmlTypeName);
    checkPluginCycles(session, check, "KantusRandomizerPlugin", KantusRandomizerPlugin::xmlTypeName);
    checkPluginCycles(session, check, "KantusVelocityProcessorPlugin", KantusVelocityProcessorPlugin::xmlTypeName);
    checkPluginCycles(session, check, "KantusModifierPlugin", KantusModifierPlugin::xmlTypeName);
    checkPluginCycles(session, check, "KantusModulatorPlugin", KantusModulatorPlugin::xmlTypeName);
}

} // namespace kantus::tests
