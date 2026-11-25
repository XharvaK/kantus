#pragma once

/**
    Tracy zones, compiled out unless KANTUS_TRACY is ON.

    Zone names are plain string literals, so a zone never allocates or formats at run time.
    KANTUS_ZONE wraps a block-level scope; KANTUS_FRAME_MARK closes one frame.
*/

#if defined(KANTUS_TRACY) && KANTUS_TRACY
 #include <tracy/Tracy.hpp>
 #define KANTUS_ZONE(name) ZoneScopedN(name)
 #define KANTUS_FRAME_MARK() FrameMark
#else
 #define KANTUS_ZONE(name) do { } while (false)
 #define KANTUS_FRAME_MARK() do { } while (false)
#endif

namespace kantus::profiling {

#if defined(KANTUS_TRACY) && KANTUS_TRACY
constexpr bool enabled = true;
#else
constexpr bool enabled = false;
#endif

} // namespace kantus::profiling
