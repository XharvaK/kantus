#pragma once

#include "engine/DrumMap.h"

#include <juce_core/juce_core.h>

#include <array>
#include <vector>

namespace kantus {

/**
    Kit and SFZ helpers: the parts of the old Session Player patch code that outlived the
    players. They read a drum kit's SFZ velocity layers and hold the per piece calibration
    curves a drum map can use.
*/
class SessionPlayerPatch final
{
public:
    SessionPlayerPatch() = delete;

    /** The Content folder: Documents\Kantus\Content when it exists, else %USERPROFILE%\Documents\Kantus\Content. */
    static juce::File contentRoot();

    /** One velocity layer of one key, from an SFZ region's lovel and hivel. */
    struct KitLayer
    {
        int key = 38;
        int lovel = 1;
        int hivel = 127;
    };

    /** The velocity layers of an SFZ kit, one entry per region that names a key. Runs on the
        message thread only, at patch load; never per block. */
    static std::vector<KitLayer> parseSfzLayers (const juce::File& sfzFile);

    /** The calibration registered for a kit map id: one curve per DrumPiece, empty when the
        kit has none. Message thread only. */
    static const std::array<VelocityCurveProfile, 20>& pieceCurvesFor (const juce::String& drumMapId);

    /** A narrow test hook for the calibration singleton: snapshots one kit's curves on
        construction and puts them back on destruction, so a test never leaks a calibrated
        map into the rest of the session. With clearFirst the map starts empty for the scope,
        so a test reads the bare map whatever earlier suites registered. Message thread only. */
    class KitCalibrationGuard final
    {
    public:
        explicit KitCalibrationGuard (const juce::String& drumMapId, bool clearFirst = false);
        ~KitCalibrationGuard();

        KitCalibrationGuard (const KitCalibrationGuard&) = delete;
        KitCalibrationGuard& operator= (const KitCalibrationGuard&) = delete;

    private:
        juce::String id;
        std::array<VelocityCurveProfile, 20> saved;
        bool existed = false;
    };
};

} // namespace kantus
