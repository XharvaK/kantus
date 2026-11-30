#include "engine/DrumFillPlan.h"

#include <cstddef>

namespace kantus {

namespace {

juce::String comparableStyle (const juce::String& style)
{
    auto id = style.trim().toLowerCase();
    id.retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789");
    return id;
}

int positiveModulo (int value, int modulus) noexcept
{
    return ((value % modulus) + modulus) % modulus;
}

FillDecision decision (FillTier tier, TransitionDirection direction, int beats) noexcept
{
    FillDecision result;
    result.tier = tier;
    result.direction = direction;
    result.beats = beats;
    return result;
}

/** The fill of one bar before the fill amount scales it (rules 3 to 11). */
FillDecision baseDecision (const BandContext& context, const PhraseBar& entry, int bar, FillBudget budget,
                           double fillAmount, std::uint32_t seed)
{
    const auto absBar = static_cast<std::uint32_t> (context.regionStartBar + bar);
    const double u = players::unit (seed, absBar, players::tag ("fill.plan"));
    const double u2 = players::unit (seed, absBar, players::tag ("fill.planLen"));
    const int inSection = entry.barInSection;
    const bool sectionEnd = entry.isSectionEnd;
    const bool intro = entry.sectionRole == SectionRole::intro;
    const bool outro = entry.sectionRole == SectionRole::outro;
    const bool internal8 = ! sectionEnd && positiveModulo (inSection, 8) == 7;
    const bool internal4 = ! sectionEnd && ! internal8 && positiveModulo (inSection, 4) == 3;
    const auto hold = TransitionDirection::hold;

    // 3. Intro freeze: an intro bar that is not a section end plays nothing.
    if (intro && ! sectionEnd)
        return {};

    // 4. Outro: an outro bar that is not a section end plays nothing, except a 1 beat micro on the last pulse of each
    //    group of four when the fill amount is high.
    if (outro && ! sectionEnd)
    {
        if (fillAmount > 0.65 && positiveModulo (inSection, 4) == 3)
            return decision (FillTier::micro, hold, 1);

        return {};
    }

    // 5. Drop: the gesture into a quieter section. It applies at any fill amount above zero.
    if (sectionEnd && entry.direction == TransitionDirection::drop)
    {
        const int beats = (budget == FillBudget::sparse || budget == FillBudget::pocket) ? 1 : 2;
        return decision (FillTier::transition, TransitionDirection::drop, beats);
    }

    // 6. Intro end: a lift is a short phrase (a micro when sparse), a hold a micro.
    if (sectionEnd && intro)
    {
        if (entry.direction == TransitionDirection::lift)
            return budget == FillBudget::sparse ? decision (FillTier::micro, TransitionDirection::lift, 1)
                                                : decision (FillTier::phrase, TransitionDirection::lift, 1);

        return decision (FillTier::micro, hold, 1);
    }

    // 7. Section end with a lift into a louder section.
    if (sectionEnd && entry.direction == TransitionDirection::lift)
    {
        if (budget == FillBudget::sparse)
            return decision (FillTier::phrase, TransitionDirection::lift, 1);

        if (budget == FillBudget::pocket)
            return decision (FillTier::transition, TransitionDirection::lift, 2);

        int beats = 4;

        if (fillAmount < 0.4)
            beats = 2;
        else if (fillAmount < 0.75)
            beats = u2 < 0.5 ? 2 : 3;

        if (budget == FillBudget::active)
            beats = juce::jmin (4, beats + 1);

        return decision (FillTier::transition, TransitionDirection::lift, beats);
    }

    // 8. Section end with a hold.
    if (sectionEnd)
    {
        if (budget == FillBudget::sparse)
            return decision (FillTier::micro, hold, 1);

        if (budget == FillBudget::pocket)
            return u < 0.5 ? decision (FillTier::micro, hold, 1) : decision (FillTier::phrase, hold, 1);

        return decision (FillTier::phrase, hold, fillAmount < 0.5 ? 1 : 2);
    }

    // 9. Internal bar 8 of an 8 bar period.
    if (internal8)
    {
        switch (budget)
        {
            case FillBudget::sparse:
                return u < 0.40 ? FillDecision {} : decision (FillTier::micro, hold, 1);

            case FillBudget::pocket:
                return u < 0.65 ? decision (FillTier::micro, hold, 1) : decision (FillTier::phrase, hold, 1);

            case FillBudget::standard:
                return u < 0.5 ? decision (FillTier::micro, hold, 1)
                               : decision (FillTier::phrase, hold, fillAmount < 0.5 ? 1 : 2);

            case FillBudget::active:
                return u < 0.2 ? decision (FillTier::micro, hold, 1) : decision (FillTier::phrase, hold, 2);
        }
    }

    // 10. Internal bar 4 of a 4 bar group: a micro when the draw reaches the budget's threshold.
    if (internal4)
    {
        double threshold = 0.65;

        switch (budget)
        {
            case FillBudget::sparse:   threshold = 0.85; break;
            case FillBudget::pocket:   threshold = 0.70; break;
            case FillBudget::standard: threshold = 0.65; break;
            case FillBudget::active:   threshold = 0.50; break;
        }

        if (u < threshold)
            return {};

        if (budget == FillBudget::active && fillAmount > 0.85)
            return decision (FillTier::phrase, hold, 1);

        return decision (FillTier::micro, hold, 1);
    }

    // 11. Every other bar plays the groove.
    return {};
}

} // namespace

FillBudget fillBudgetFor (const juce::String& style)
{
    const auto id = comparableStyle (style);

    if (id == "ballad")
        return FillBudget::sparse;

    for (const char* name : { "funk", "hiphop", "boombap", "lofi", "neosoul", "soul", "motown", "reggae", "latin",
                              "bossa", "samba", "afrobeat", "disco", "electronic", "house", "techno", "trap",
                              "ukgarage", "drumandbass", "dnb", "electro", "minimal", "triphop", "idm", "balkan" })
        if (id == name)
            return FillBudget::pocket;

    for (const char* name : { "rock", "punk", "metal", "doommetal", "deathmetal" })
        if (id == name)
            return FillBudget::active;

    return FillBudget::standard;
}

FillDecision planFillForBar (const BandContext& context, const std::vector<PhraseBar>& plan, int bar,
                             const juce::String& style, double fillAmount, std::uint32_t seed)
{
    if (bar < 0 || static_cast<std::size_t> (bar) >= plan.size())
        return {};

    const auto& entry = plan[static_cast<std::size_t> (bar)];

    // 1. No fill: no fill amount, or a bar no marker covers.
    if (fillAmount <= 0.0 || entry.sectionIndex < 0)
        return {};

    // 2. The song ends here: SongEnding writes the ending.
    if (entry.direction == TransitionDirection::end)
        return {};

    const auto budget = fillBudgetFor (style);
    const bool internal8 = ! entry.isSectionEnd && positiveModulo (entry.barInSection, 8) == 7;
    const bool internal4 = ! entry.isSectionEnd && ! internal8 && positiveModulo (entry.barInSection, 4) == 3;
    auto result = baseDecision (context, entry, bar, budget, fillAmount, seed);

    if (result.tier == FillTier::none)
        return result;

    // A drop is never changed by the fill amount.
    if (result.tier == FillTier::transition && result.direction == TransitionDirection::drop)
        return result;

    // The fill amount scales what is left.
    if (fillAmount < 0.15)
    {
        if (internal4)
            return {};

        if (result.tier == FillTier::phrase)
            return decision (FillTier::micro, result.direction, 1);

        if (result.tier == FillTier::transition && result.direction == TransitionDirection::lift)
            return decision (FillTier::phrase, TransitionDirection::lift, 1);

        return result;
    }

    if (fillAmount < 0.30)
    {
        if (internal4)
            return {};

        if (internal8)
        {
            if (result.tier == FillTier::phrase)
                return decision (FillTier::micro, TransitionDirection::hold, 1);

            if (result.tier == FillTier::micro)
                return {};
        }

        return result;
    }

    if (fillAmount > 0.65 && internal8 && result.tier == FillTier::micro)
        return decision (FillTier::phrase, TransitionDirection::hold, 1);

    return result;
}

} // namespace kantus
