#include "tests/SmartControlsSelfTests.h"

#include "engine/ProjectController.h"
#include "engine/SmartControls.h"
#include "engine/UndoScope.h"

#include <cmath>

namespace kantus::tests {

namespace {

namespace te = tracktion;

bool nearValue(float actual, float expected, float tolerance = 1.0e-4f)
{
    return std::abs(actual - expected) <= tolerance;
}

void runJ01Checks(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& undoManager = edit.getUndoManager();

    auto* track = controller.addAudioTrack("J01 Smart Controls");
    auto* volume = track != nullptr ? track->getVolumePlugin() : nullptr;

    const bool parametersReady = track != nullptr && volume != nullptr
                                 && volume->volParam != nullptr && volume->panParam != nullptr;
    check("J01 the test track has volume and pan parameters", parametersReady);

    if (! parametersReady)
        return;

    const auto volStart = volume->volParam->getCurrentNormalisedValue();
    const auto panStart = volume->panParam->getCurrentNormalisedValue();

    SmartControlMapping volMap;
    volMap.parameterId = volume->volParam->paramID;
    volMap.pluginId = volume->itemID.toString();
    volMap.minNormalised = 0.2f;
    volMap.maxNormalised = 0.8f;
    volMap.curve = 0.5f;

    SmartControlMapping panMap;
    panMap.parameterId = volume->panParam->paramID;
    panMap.pluginId = volume->itemID.toString();
    panMap.minNormalised = 0.0f;
    panMap.maxNormalised = 0.5f;
    panMap.curve = 0.5f;

    const bool mapped = SmartControls::mapParameter(edit, *track, 1, volMap)
                        && SmartControls::mapParameter(edit, *track, 1, panMap);
    check("J01 two parameters map to macro 1", mapped
              && SmartControls::readMacro(*track, 1).mappings.size() == 2);

    const auto storedMacro = SmartControls::readMacro(*track, 1);
    check("J01 the mapped ranges are stored on the track", storedMacro.mappings.size() == 2
              && nearValue(storedMacro.mappings[0].minNormalised, 0.2f)
              && nearValue(storedMacro.mappings[0].maxNormalised, 0.8f));

    undo::sealOpenTransaction(edit);
    undoManager.clearUndoHistory();

    SmartControls::beginGesture(edit, *track, 1);
    SmartControls::setMacroValue(edit, *track, 1, 0.25f);
    SmartControls::setMacroValue(edit, *track, 1, 1.0f);
    SmartControls::endGesture(edit);

    const float volumeAfter = volume->volParam->getCurrentNormalisedValue();
    const float panAfter = volume->panParam->getCurrentNormalisedValue();

    check("J01 macro 1 scales volume to its configured maximum (" + juce::String(volumeAfter, 4) + ")",
          nearValue(volumeAfter, 0.8f));
    check("J01 macro 1 scales pan to its configured maximum (" + juce::String(panAfter, 4) + ")",
          nearValue(panAfter, 0.5f));

    const auto undoDescriptions = undoManager.getUndoDescriptions();
    check("J01 the whole gesture is one undo step ('" + undoDescriptions.joinIntoString(" | ") + "')",
          undoDescriptions.size() == 1);

    undoManager.undo();

    check("J01 one undo restores both mapped parameters",
          nearValue(volume->volParam->getCurrentNormalisedValue(), volStart)
              && nearValue(volume->panParam->getCurrentNormalisedValue(), panStart));

    // A summing stack has no native macro parameters, so its macros live in the track state.
    auto* child = controller.addAudioTrack("J01 Stack Child");
    auto* childVolume = child != nullptr ? child->getVolumePlugin() : nullptr;
    juce::Array<te::Track*> stackTracks;
    if (child != nullptr)
        stackTracks.add(child);
    auto* folder = controller.createTrackStack(stackTracks, true, "J01 Stack");

    check("J01 a summing stack stores eight macros",
          folder != nullptr && SmartControls::readMacros(*folder).size() == 8);

    if (folder != nullptr && childVolume != nullptr && childVolume->volParam != nullptr) {
        SmartControlMapping stackMap;
        stackMap.parameterId = childVolume->volParam->paramID;
        stackMap.pluginId = childVolume->itemID.toString();
        stackMap.minNormalised = 0.1f;
        stackMap.maxNormalised = 0.9f;

        const bool stackMapped = SmartControls::mapParameter(edit, *folder, 2, stackMap);
        const bool stackSet = SmartControls::applyMacroOnce(edit, *folder, 2, 1.0f,
                                                            "Smart Control 2");
        const float childVolumeAfter = childVolume->volParam->getCurrentNormalisedValue();

        check("J01 a summing stack macro moves a mapped child parameter ("
                  + juce::String(childVolumeAfter, 4) + ")",
              stackMapped && stackSet && nearValue(childVolumeAfter, 0.9f));
    }
}

} // namespace

void runSmartControlsSelfTests(AudioSession& session, const CheckFn& check)
{
    runJ01Checks(session, check);
}

} // namespace kantus::tests
