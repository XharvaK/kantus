#include "tests/LiveUiSelfTests.h"

#include "engine/KomitesPresets.h"
#include "ui/KomitesUiModel.h"

namespace kantus::tests {

void runLiveUiSelfTests (AudioSession&, const std::function<void (const juce::String&, bool)>& check)
{
    using namespace kantus::komites;
    check ("live-ui: the control table lists nine controls in order",
           ui::allControls().size() == 9 && ui::specFor (ui::Control::styleDetail).id == "styleDetail");
}

} // namespace kantus::tests
