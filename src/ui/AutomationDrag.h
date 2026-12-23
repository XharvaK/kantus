#pragma once

#include "engine/AutomationController.h"

#include <tracktion_engine/tracktion_engine.h>

#include <utility>

namespace kantus {

/** A fader or knob of a track in Touch, Latch or Write: every step of a drag is recorded, not only
    where it ends. */
class AutomationDrag final {
public:
    /** False when the track doesn't record automation, and the drag is an ordinary step of its own. */
    bool begin(te::AudioTrack& track, te::AutomatableParameter* control)
    {
        using Mode = AutomationController::Mode;
        AutomationController automation(track.edit);
        const auto mode = automation.getTrackMode(track);
        if (control == nullptr || mode == Mode::off || mode == Mode::read)
            return false;

        parameter = te::makeSafeRef(*control);
        automation.beginGesture(*control, beatNow(track.edit));
        return true;
    }

    void moved()
    {
        if (auto* control = parameter.get())
            AutomationController(control->getEdit()).noteGestureValue(*control, beatNow(control->getEdit()));
    }

    void end()
    {
        if (auto* control = std::exchange(parameter, {}).get())
            AutomationController(control->getEdit()).endGesture(*control, beatNow(control->getEdit()));
    }

private:
    static double beatNow(te::Edit& edit)
    {
        return te::toBeats(edit.getTransport().getPosition(), edit.tempoSequence).inBeats();
    }

    te::SafeSelectable<te::AutomatableParameter> parameter;
};

} // namespace kantus
