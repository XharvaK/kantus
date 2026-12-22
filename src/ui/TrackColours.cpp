#include "ui/TrackColours.h"

#include "engine/KomitesController.h"
#include "engine/ProjectController.h"

namespace kantus {

std::uint32_t trackAccentColour(const tracktion::Track& track, const norma::kantus::DawColors& daw)
{
    if (track.isFolderTrack())
        return daw.track_stack;

    if (const auto* audioTrack = dynamic_cast<const tracktion::AudioTrack*>(&track)) {
        if (ProjectController::isAuxBusTrack(*audioTrack))
            return daw.track_bus;
        if (komites::KomitesController::isPlayerTrack(*audioTrack))
            return daw.track_player;
        if (ProjectController::isMidiTrack(*audioTrack))
            return daw.track_midi;
    }

    return daw.track_audio;
}

} // namespace kantus
