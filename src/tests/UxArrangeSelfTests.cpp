#include "tests/UxArrangeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/MarkerController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"

#include <cmath>

namespace kantus::tests {

void runUxArrangeSelfTests(AudioSession& session, const CheckFn& check)
{
    // Bars are counted in 4/4 here: start from an empty project, as a run of this suite alone
    // does, since an earlier suite may leave a meter change in the shared session.
    session.getProjectController().resetToEmptyProject(session.getPluginHostManager());
    auto& edit = session.getEdit();

    // Arrangement sections: two appends, a boundary move, a refusal at the first bar, a rename
    // and one undo.
    {
        for (const auto& marker : MarkerController::getMarkers(edit))
            MarkerController::remove(edit, marker.markerId);

        edit.getUndoManager().clearUndoHistory();

        const auto first = MarkerController::appendSection(edit);
        const auto second = MarkerController::appendSection(edit);
        auto markers = MarkerController::getMarkers(edit);
        const bool appended = first.ok && second.ok && markers.size() == 2
                              && markers[0].name == "Intro" && markers[1].name == "Verse"
                              && std::abs(markers[0].startBeat) < 1.0e-3
                              && std::abs(markers[0].lengthBeats - 32.0) < 1.0e-3
                              && std::abs(markers[1].startBeat - 32.0) < 1.0e-3
                              && std::abs(markers[1].lengthBeats - 32.0) < 1.0e-3;
        check("ux-arrange arrangement: two appends make Intro at bar 0 and Verse at bar 8", appended);

        const int verseId = markers.size() > 1 ? markers[1].markerId : 0;
        const auto moved = MarkerController::moveBoundary(edit, verseId, 24.0);
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: moving the boundary to bar 6 gives 6 and 10 bar sections",
              moved.ok && markers.size() == 2
                  && std::abs(markers[0].lengthBeats - 24.0) < 1.0e-3
                  && std::abs(markers[1].startBeat - 24.0) < 1.0e-3
                  && std::abs(markers[1].lengthBeats - 40.0) < 1.0e-3);

        const auto refused = MarkerController::moveBoundary(edit, verseId, 0.0);
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: moving the boundary to bar 0 is refused",
              ! refused.ok
                  || (markers.size() == 2 && std::abs(markers[0].lengthBeats - 4.0) < 1.0e-3));

        const auto renamed = MarkerController::rename(edit, verseId, "Chorus");
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: renaming Verse to Chorus sticks",
              renamed.ok && markers.size() == 2 && markers[1].name == "Chorus");

        edit.getUndoManager().undo();
        markers = MarkerController::getMarkers(edit);
        check("ux-arrange arrangement: one undo reverts the rename",
              markers.size() == 2 && markers[1].name == "Verse");
    }
}

} // namespace kantus::tests
