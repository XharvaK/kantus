#include "engine/BuiltInEffectPresets.h"

#include <tracktion_engine/tracktion_engine.h>

#include <initializer_list>
#include <utility>

namespace kantus {

namespace {

namespace te = tracktion;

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
        { te::EqualiserPlugin::xmlTypeName,
          "Low and air shelves for a close vocal",
          makeParameters ({ { "lowShelfHz", 95.0 },
                            { "lowShelfGainDb", -2.0 },
                            { "highShelfHz", 9500.0 },
                            { "highShelfGainDb", 3.2 } }) },
        { te::CompressorPlugin::xmlTypeName,
          "Level control with gentle limiting",
          makeParameters ({ { "thresholdDb", -18.0 }, { "ratio", 3.0 } }) },
        { te::ReverbPlugin::xmlTypeName,
          "Room send",
          makeParameters ({ { "sendDb", -12.0 } }) },
        { te::DelayPlugin::xmlTypeName,
          "Quarter note echo send",
          makeParameters ({ { "sendDb", -18.0 }, { "sync", "1/4" }, { "feedback", 0.3 } }) }
    };

    return steps;
}

} // namespace kantus
