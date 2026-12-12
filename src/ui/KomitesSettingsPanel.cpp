#include "ui/KomitesSettingsPanel.h"

namespace kantus::komites {

// L2c implements this panel; the stub keeps the build green until then.
struct KomitesSettingsPanel::Impl {};

KomitesSettingsPanel::KomitesSettingsPanel (KomitesEngineService&, NormaLookAndFeel&)
    : impl (std::make_unique<Impl>()) {}
KomitesSettingsPanel::~KomitesSettingsPanel() = default;

void KomitesSettingsPanel::paint (juce::Graphics&) {}
void KomitesSettingsPanel::resized() {}
void KomitesSettingsPanel::timerCallback() {}

juce::StringArray KomitesSettingsPanel::getRowLabelsForTesting() const { return {}; }
juce::String KomitesSettingsPanel::getRowValueForTesting (const juce::String&) const { return {}; }
bool KomitesSettingsPanel::isRowOkForTesting (const juce::String&) const { return false; }
void KomitesSettingsPanel::choosePathForTesting (const juce::String&, const juce::File&) {}
void KomitesSettingsPanel::setStartWithKantusForTesting (bool) {}
juce::String KomitesSettingsPanel::getStatusLineForTesting() const { return {}; }

} // namespace kantus::komites
