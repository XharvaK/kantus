#include "tests/AuditTempoSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"

#include <juce_core/juce_core.h>

#include <cmath>
#include <functional>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kStartBpm = 120.0;
constexpr double kAutomationBeat = 8.0;
constexpr double kBeatTolerance = 1.0e-3;
constexpr double kBpmTolerance = 1.0e-6;

// One step of a case. It returns true when the edit was applied as requested.
using Step = std::function<bool(AudioSession&, TempoMapController&)>;

bool nearBeat(double a, double b) noexcept
{
    return std::abs(a - b) <= kBeatTolerance;
}

bool nearBpm(double a, double b) noexcept
{
    return std::abs(a - b) <= kBpmTolerance;
}

// Leaves a single tempo point at beat 0 running at 120 BPM.
void resetTempoMap(TempoMapController& map)
{
    for (int index = map.getNumTempoPoints() - 1; index >= 1; --index)
        map.removeTempoPoint(index);

    map.setTempoAtIndex(0, kStartBpm);
}

// The volume parameter of a track, the curve every case writes its point to.
AutomationController::ParameterRef findVolume(te::AudioTrack& track)
{
    for (const auto& ref : AutomationController::collectParameters(track)) {
        if (ref.isVolume && ref.parameter != nullptr)
            return ref;
    }

    return {};
}

// Adds a fresh audio track with one volume point at beat 8. The caller deletes the track.
te::AudioTrack* addAutomatedTrack(AudioSession& session, const juce::String& name,
                                  AutomationController::ParameterRef& volume)
{
    auto* track = session.getProjectController().addAudioTrack(name);
    if (track == nullptr)
        return nullptr;

    volume = findVolume(*track);
    if (volume.parameter != nullptr) {
        AutomationController automation(session.getEdit());
        automation.addPoint(*volume.parameter, kAutomationBeat, 0.5f);
    }

    return track;
}

// True when the volume curve holds exactly one point and it sits on the expected beat.
bool volumePointOnBeat(AudioSession& session, const AutomationController::ParameterRef& volume, double beat)
{
    if (volume.parameter == nullptr)
        return false;

    AutomationController automation(session.getEdit());
    const auto points = automation.getPoints(*volume.parameter);
    return points.size() == 1 && nearBeat(points.front().beat, beat);
}

// Runs one case on a fresh track. The tempo map starts as one 120 BPM point and the
// volume point sits on beat 8. Passes when prepare and action both apply and the
// point is still on beat 8 afterwards.
bool runAutomationCase(AudioSession& session, const juce::String& trackName,
                       const Step& prepare, const Step& action)
{
    TempoMapController map(session.getEdit());
    resetTempoMap(map);

    AutomationController::ParameterRef volume;
    auto* track = addAutomatedTrack(session, trackName, volume);

    bool ok = false;
    if (track != nullptr && volume.parameter != nullptr)
        ok = prepare(session, map) && action(session, map)
             && volumePointOnBeat(session, volume, kAutomationBeat);

    if (track != nullptr)
        session.getProjectController().deleteTrack(*track);

    resetTempoMap(map);
    return ok;
}

} // namespace

void runAuditTempoSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();

    const Step noStep = [](AudioSession&, TempoMapController&) { return true; };
    const Step addChangeAtBeat4 = [](AudioSession&, TempoMapController& map) {
        return map.setTempoAtBeat(4.0, 100.0).ok;
    };

    check("Audit H4 setTempoAtIndex keeps automation on the beat",
          runAutomationCase(session, "Audit H4 setTempoAtIndex", noStep,
                            [](AudioSession&, TempoMapController& map) {
                                return map.setTempoAtIndex(0, 90.0).ok;
                            }));

    check("Audit H4 AudioSession setBpm keeps automation on the beat",
          runAutomationCase(session, "Audit H4 setBpm", noStep,
                            [](AudioSession& audioSession, TempoMapController& map) {
                                audioSession.setBpm(150.0);
                                return nearBpm(map.getBpmAtBeat(0.0), 150.0);
                            }));

    check("Audit H4 setTempoAtBeat keeps automation on the beat",
          runAutomationCase(session, "Audit H4 setTempoAtBeat", noStep, addChangeAtBeat4));

    check("Audit H4 moveTempoPoint keeps automation on the beat",
          runAutomationCase(session, "Audit H4 moveTempoPoint", addChangeAtBeat4,
                            [](AudioSession&, TempoMapController& map) {
                                const int index = map.findTempoIndexAtBeat(4.0);
                                return index >= 1 && map.moveTempoPoint(index, 2.0).ok;
                            }));

    check("Audit H4 deleteTempoPoint keeps automation on the beat",
          runAutomationCase(session, "Audit H4 deleteTempoPoint", addChangeAtBeat4,
                            [](AudioSession&, TempoMapController& map) {
                                const int index = map.findTempoIndexAtBeat(4.0);
                                return index >= 1 && map.removeTempoPoint(index).ok;
                            }));

    // One setTempoAtIndex is one undo step: undoing it restores the BPM and leaves
    // the automation point on beat 8.
    bool undoOk = false;
    {
        TempoMapController map(edit);
        resetTempoMap(map);

        AutomationController::ParameterRef volume;
        auto* track = addAutomatedTrack(session, "Audit H4 undo", volume);
        if (track != nullptr && volume.parameter != nullptr) {
            const bool applied = map.setTempoAtIndex(0, 90.0).ok;
            const bool onBeatAfterEdit = volumePointOnBeat(session, volume, kAutomationBeat);

            edit.getUndoManager().undo();

            undoOk = applied && onBeatAfterEdit
                     && nearBpm(map.getBpmAtBeat(0.0), kStartBpm)
                     && volumePointOnBeat(session, volume, kAutomationBeat);
        }

        if (track != nullptr)
            project.deleteTrack(*track);

        resetTempoMap(map);
    }

    check("Audit H4 one undo restores tempo and automation together", undoOk);
}

} // namespace kantus::tests
