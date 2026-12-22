#include "ui/TrackColours.h"

#include "engine/KomitesController.h"
#include "engine/ProjectController.h"

namespace kantus {

std::uint32_t recordingColour(const tracktion::AudioTrack& track, const norma::kantus::DawColors& daw)
{
    return komites::KomitesController::isPlayerTrack(track) || ProjectController::isMadeByMagenta(track)
               ? daw.track_player
               : daw.track_audio;
}

std::uint32_t trackAccentColour(const tracktion::Track& track, const norma::kantus::DawColors& daw)
{
    if (track.isFolderTrack())
        return daw.track_stack;

    if (const auto* audioTrack = dynamic_cast<const tracktion::AudioTrack*>(&track)) {
        if (ProjectController::isAuxBusTrack(*audioTrack))
            return daw.track_bus;
        const auto recording = recordingColour(*audioTrack, daw);
        if (recording == daw.track_audio && ProjectController::isMidiTrack(*audioTrack))
            return daw.track_midi;
        return recording;
    }

    return daw.track_audio;
}

} // namespace kantus
