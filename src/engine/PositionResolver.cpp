#include "engine/PositionResolver.h"

#include "engine/TempoMapController.h"

#include <tracktion_engine/tracktion_engine.h>

#include <cmath>

namespace kantus {

namespace {

bool fail(juce::String* errorOut, const juce::String& message)
{
    if (errorOut != nullptr)
        *errorOut = message;

    return false;
}

bool hasProperty(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->hasProperty(name);

    return false;
}

juce::var property(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty(name);

    return {};
}

} // namespace

bool resolveBeatPosition(const te::Edit& edit,
                         const juce::var& position,
                         double& beatOut,
                         juce::String* errorOut)
{
    if (! position.isObject() || position.isArray())
        return fail(errorOut, "position must be an object with bar, beat or seconds");

    if (hasProperty(position, "bar"))
    {
        const auto barValue = property(position, "bar");

        if (! (barValue.isInt() || barValue.isInt64() || barValue.isDouble()))
            return fail(errorOut, "bar must be an integer");

        const int bar = static_cast<int>(barValue);

        if (bar < 1)
            return fail(errorOut, "bar is 1-based");

        int beatInBar = 1;
        int tick = 0;

        if (hasProperty(position, "beat"))
        {
            const auto beatValue = property(position, "beat");

            if (! (beatValue.isInt() || beatValue.isInt64() || beatValue.isDouble()))
                return fail(errorOut, "beat must be an integer");

            beatInBar = static_cast<int>(beatValue);

            if (beatInBar < 1)
                return fail(errorOut, "beat is 1-based");
        }

        if (hasProperty(position, "tick"))
        {
            const auto tickValue = property(position, "tick");

            if (! (tickValue.isInt() || tickValue.isInt64() || tickValue.isDouble()))
                return fail(errorOut, "tick must be an integer");

            tick = static_cast<int>(tickValue);

            if (tick < 0 || tick > 959)
                return fail(errorOut, "tick must be in 0..959");
        }

        TempoMapController tempoMap(const_cast<te::Edit&>(edit));
        beatOut = tempoMap.getBeatForBarNumber(bar)
                  + static_cast<double>(beatInBar - 1)
                  + static_cast<double>(tick) / 960.0;
        return true;
    }

    if (hasProperty(position, "seconds"))
    {
        const auto secondsValue = property(position, "seconds");

        if (! (secondsValue.isInt() || secondsValue.isInt64() || secondsValue.isDouble()))
            return fail(errorOut, "seconds must be a number");

        const double seconds = static_cast<double>(secondsValue);

        if (! std::isfinite(seconds) || seconds < 0.0)
            return fail(errorOut, "seconds must be a non-negative number");

        beatOut = edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(seconds)).inBeats();
        return true;
    }

    if (hasProperty(position, "beat"))
    {
        const auto beatValue = property(position, "beat");

        if (! (beatValue.isInt() || beatValue.isInt64() || beatValue.isDouble()))
            return fail(errorOut, "beat must be a number");

        const double beat = static_cast<double>(beatValue);

        if (! std::isfinite(beat) || beat < 0.0)
            return fail(errorOut, "beat must be a non-negative number");

        beatOut = beat;
        return true;
    }

    return fail(errorOut, "one of bar, beat or seconds is required");
}

} // namespace kantus
