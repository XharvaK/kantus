#pragma once

#include "engine/BandContext.h"
#include "engine/BassGenerator.h"
#include "engine/ExemplaLibrary.h"
#include "engine/KeysGenerator.h"
#include "engine/SynthPlayerGenerator.h"

#include <vector>

namespace kantus {

/** Renders any Exempla Bass style card into chord-following, deterministic PlayerEvents. */
std::vector<PlayerEvent> renderExemplaBass(const ExemplaCard& card,
                                           const BassRequest& request,
                                           const BandContext& context);

/** Renders any Exempla Keys style card (keysLH + keysRH) into deterministic PlayerEvents. */
std::vector<PlayerEvent> renderExemplaKeys(const ExemplaCard& card,
                                           const KeysRequest& request,
                                           const BandContext& context);

/** Renders any Exempla Synth style card into deterministic PlayerEvents. */
std::vector<PlayerEvent> renderExemplaSynth(const ExemplaCard& card,
                                            const SynthPlayerRequest& request,
                                            const BandContext& context);

} // namespace kantus
