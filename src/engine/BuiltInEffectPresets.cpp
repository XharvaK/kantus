#include "engine/BuiltInEffectPresets.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"

namespace kantus {

namespace {

juce::var makeParameters(std::initializer_list<std::pair<const char*, juce::var>> values)
{
    auto* obj = new juce::DynamicObject();
    for (const auto& entry : values)
        obj->setProperty(entry.first, entry.second);

    return juce::var(obj);
}

} // namespace

const std::vector<EffectChainStep>& vocalChainSteps()
{
    static const std::vector<EffectChainStep> steps {
        { ChannelEqPlugin::xmlTypeName,
          "High-pass cleanup and air presence for close vocal",
          makeParameters ({ { "lowCutHz", 95.0 }, { "highShelfHz", 9500.0 }, { "highShelfGainDb", 3.0 } }) },
        { ChannelDynamicsPlugin::xmlTypeName,
          "Controlled vocal compression with safety ceiling",
          makeParameters ({ { "thresholdDb", -18.0 }, { "ratio", 3.0 } }) },
        { "airwindows_debess",
          "Gentle de-essing on sibilant consonants",
          makeParameters ({ { "intense", 0.32 } }) },
        { StudioReverbPlugin::xmlTypeName,
          "Vocal plate space",
          makeParameters ({ { "preset", "Lead Vocal Plate" } }) },
        { TapeDelayPlugin::xmlTypeName,
          "Quarter note ducked vocal echo",
          makeParameters ({ { "preset", "Vocal 1/4 Throw (Ducked)" } }) }
    };

    return steps;
}

} // namespace kantus
