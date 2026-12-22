#pragma once

#include "ui/NormaLookAndFeel.h"

#include <tracktion_engine/tracktion_engine.h>

#include <cstdint>

namespace kantus {

/** The colour of a track that has none of its own: cyan for audio, mint for notes, magenta for a
    Magenta player and for a track Magenta made, and the bus and stack colours. */
std::uint32_t trackAccentColour(const tracktion::Track& track, const norma::kantus::DawColors& daw);

/** The colour of a recording on this track: magenta when Magenta played it, cyan when you did. */
std::uint32_t recordingColour(const tracktion::AudioTrack& track, const norma::kantus::DawColors& daw);

} // namespace kantus
