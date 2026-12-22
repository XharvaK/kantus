#pragma once

#include "engine/RecordController.h"

#include <juce_core/juce_core.h>

#include <functional>
#include <vector>

namespace kantus {

class AudioSession;

/**
    The Sketch capture: records a take with the click, count-in and cycle off on the
    Vocals track, then trims the new take to its sound and hands the clip to the sketch
    dialog. Owned by AudioSession and ticked from its 30 Hz timer.
*/
class SketchController final
{
public:
    struct Hooks
    {
        std::function<bool(int)> startRecording;
        std::function<bool()> isRecording;
        std::function<void()> stop;
    };

    struct Result
    {
        bool ok = false;
        juce::String code;
        juce::String message;
    };

    struct Status
    {
        bool recording = false;
        int trackIndex = -1;
        juce::String lastCode;
        juce::String lastMessage;
    };

    explicit SketchController(AudioSession&);

    Result start(int preferredTrackIndex);
    /** Records a new hum in place of this one, on its track and from the bar it starts in. The old
        hum is silent meanwhile and leaves only when the new one is there. */
    Result startAgain(te::EditItemID oldHum);
    void tick();
    void stopTake();
    void cancel();
    bool isActive() const;
    Status getStatus() const;
    void setHooksForTest(Hooks);

    std::function<void(te::EditItemID clipId)> onSketchReady;

private:
    Result start(int preferredTrackIndex, te::EditItemID oldHum);
    void settleOldHum(bool replaced);
    void installDefaultHooks();
    void restoreSnapshot();
    void finish();

    AudioSession& session;
    Hooks hooks;
    bool active = false;
    juce::String trackId;
    int trackIndex = -1;
    std::vector<te::EditItemID> waveClipIdsBefore;
    te::EditItemID oldHumId;
    bool oldHumWasMuted = false;
    bool snapshotClick = false;
    RecordController::CountInMode snapshotCountIn;
    bool snapshotCycle = false;
    bool snapshotArmed = false;
    bool snapshotMonitoring = false;
    bool sawRecording = false;
    int missedTicks = 0;
    int waitingTicks = 0;
    juce::String lastCode;
    juce::String lastMessage;
};

} // namespace kantus
