#pragma once

#include "engine/BandContext.h"

#include <juce_core/juce_core.h>

#include <cstdint>
#include <vector>

namespace kantus {

/** N7B2: how much fill a style plays. Sparse is a ballad, pocket a groove style, active a driving rock style and
    standard everything else. */
enum class FillBudget { sparse, pocket, standard, active };

/** The budget of a style name (lowercase, letters and digits only are compared). */
FillBudget fillBudgetFor (const juce::String& style);

/** One bar's fill: its tier, the direction of the section end it belongs to, and its length in quarter beats. */
struct FillDecision
{
    FillTier tier = FillTier::none;
    TransitionDirection direction = TransitionDirection::hold;
    int beats = 0;
};

/** The fill plan of one region bar, shared by the corpus engine and the rules engine so both play the same
    punctuation: intro freeze, outro, drops, section lifts and holds, the internal bars 4 and 8, and the fill amount.
    Every random draw is keyed by the absolute bar and a tag of its own. */
FillDecision planFillForBar (const BandContext& context, const std::vector<PhraseBar>& plan, int bar,
                             const juce::String& style, double fillAmount, std::uint32_t seed);

} // namespace kantus
