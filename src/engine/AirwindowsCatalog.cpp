#include "engine/AirwindowsCatalog.h"

namespace kantus {

const std::vector<AirwindowsEffectInfo>& airwindowsCatalog()
{
    static const std::vector<AirwindowsEffectInfo> none;
    return none;
}

const AirwindowsEffectInfo* findAirwindowsEffect(const juce::String& id)
{
    juce::ignoreUnused(id);
    return nullptr;
}

std::vector<BuiltInEffectInfo> approvedAirwindowsEffects()
{
    return {};
}

} // namespace kantus
