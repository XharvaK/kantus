#include "engine/SynthPlayerGenerator.h"

namespace kantus {

// C3-04: filled in by the Red commit's Green step.

std::vector<PlayerEvent> SynthPlayerGenerator::generate (const SynthPlayerRequest&, const BandContext&)
{
    return {};
}

juce::StringArray SynthPlayerGenerator::styleIds()
{
    return {};
}

juce::String SynthPlayerGenerator::styleDisplayName (const juce::String&)
{
    return {};
}

juce::String SynthPlayerGenerator::styleDescription (const juce::String&)
{
    return {};
}

SynthPlayerRequest SynthPlayerGenerator::defaultsForStyle (const juce::String&)
{
    return {};
}

int SynthPlayerGenerator::gmProgramForStyle (const juce::String&)
{
    return 0;
}

juce::var SynthPlayerGenerator::requestToVar (const SynthPlayerRequest&)
{
    return {};
}

SynthPlayerRequest SynthPlayerGenerator::requestFromVar (const juce::var&)
{
    return {};
}

SynthPlayerRequest SynthPlayerGenerator::normalised (const SynthPlayerRequest& request)
{
    return request;
}

} // namespace kantus
