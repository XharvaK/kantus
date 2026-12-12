#include "ui/KomitesUiModel.h"

// Komites Live L2 contract stub: the bodies come with the L2 worker job. Every function returns
// an empty or default value so the build links and the live-ui suite's trivial check runs.

namespace kantus::komites::ui {

Pill pillFor (const KomitesEngineService::Status&, std::uint64_t) { return {}; }
juce::String shortReason (const juce::String&) { return {}; }
Badge trackStateFor (const TrackFacts&) { return {}; }
juce::StringArray roleGlyphs (const juce::String&) { return {}; }
juce::String toggleRole (const juce::String& role, RoleToggle) { return role; }
bool roleHas (const juce::String&, RoleToggle) { return false; }
juce::String styleLine (const KomitesController::PlayerState&) { return {}; }

const std::array<ControlSpec, 9>& allControls()
{
    static const std::array<ControlSpec, 9> specs {{
        { Control::follow, "follow", "Follow", {}, 0.0f, 3.0f, 0.6f },
        { Control::style, "style", "Style", {}, 0.0f, 4.0f, 1.4f },
        { Control::variation, "variation", "Variation", {}, 0.6f, 1.4f, 1.0f },
        { Control::mirror, "mirror", "Mirror", {}, -1.0f, 1.0f, 0.0f },
        { Control::roleStrength, "roleStrength", "Role strength", {}, 0.0f, 6.0f, 3.6f },
        { Control::range, "range", "Range", {}, 5.0f, 100.0f, 30.0f },
        { Control::tightness, "tightness", "Tightness", {}, -1.0f, 1.0f, -0.7f },
        { Control::memory, "memory", "Memory", {}, 0.5f, 1.0f, 1.0f },
        { Control::styleDetail, "styleDetail", "Style detail", {}, 1.0f, 12.0f, 6.0f },
    }};
    return specs;
}

const ControlSpec& specFor (Control control) { return allControls()[static_cast<size_t> (control)]; }
float toPercent (Control, float) { return 0.0f; }
float fromPercent (Control, float) { return 0.0f; }
juce::String formatValue (Control, float) { return {}; }
float getValue (const KomitesController::PlayerState&, Control) { return 0.0f; }
void setValue (KomitesController::PlayerState&, Control, float) {}
float wanderSeconds (Wander) { return 0.0f; }
Wander wanderFor (float) { return Wander::off; }
int listenFirstFrames (int, double, int) { return 0; }
int listenFirstBars (int, double, int) { return 0; }
std::array<int, 3> rollNudge (juce::Random&) { return { 0, 0, 0 }; }
std::array<StripCell, 12> styleStrip (const juce::Array<int>&, int) { return {}; }
juce::String headroomLine (float, double, double, std::uint64_t) { return {}; }
juce::Array<StyleChip> styleChips (const juce::String&) { return {}; }

juce::Array<ListenRow> listenRows (const juce::Array<ListenSource>&, const juce::StringArray&) { return {}; }
juce::StringArray toggleListen (const juce::Array<ListenSource>&, const juce::StringArray& listensTo,
                                const juce::String&) { return listensTo; }
juce::StringArray listensToFor (ListenPreset, const juce::Array<ListenSource>&) { return {}; }
juce::String listenPresetLabel (const juce::Array<ListenSource>&, const juce::StringArray&) { return {}; }
juce::String listenFootnote (bool, double) { return {}; }

juce::Array<TakeRow> takeRows (const juce::Array<TakeFacts>&) { return {}; }
juce::String takesTitle (bool, const juce::String&, int, int) { return {}; }

juce::Array<PresetGroup> presetGroups() { return {}; }
juce::String auditionLine (const KomitesPreset&) { return {}; }
std::optional<juce::File> previewFile (const juce::File&, const KomitesPreset&) { return std::nullopt; }

std::optional<Knob> knobForController (int) { return std::nullopt; }
bool applyKnob (KomitesController::PlayerState&, Knob, int) { return false; }
bool isKeepLastPassKey (const juce::KeyPress&) { return false; }

std::array<SettingsField, 6> settingsFields (const KomitesEngineService::Settings&) { return {}; }
juce::String checkResultLine (bool, double, float, std::uint64_t, const juce::String&) { return {}; }

} // namespace kantus::komites::ui
