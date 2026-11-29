#pragma once

#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

/** Detaches every automatable parameter of a plugin from the CachedValue it is attached to.

    Call this first thing in the plugin's destructor. The CachedValue members are normally
    declared after the parameters, so they are destroyed first, and a parameter's own
    destructor would then detach through a pointer to a dead CachedValue. Tracktion's
    built-in plugins detach the same way. Detaching a parameter that is not attached is a no-op. */
inline void detachParametersFromCachedValues(te::Plugin& plugin)
{
    for (auto* parameter : plugin.getAutomatableParameters())
        parameter->detachFromCurrentValue();
}

} // namespace kantus
