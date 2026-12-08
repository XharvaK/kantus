#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Kantus Kit Pad Source (DMD spike round 2).

    Sits first on each drum machine pad track, in front of the pad's Quick Sampler. It does not take
    MIDI from another track. Instead it reads the notes of the kit's conductor track straight from the
    Edit model and writes its own pad's notes into the track's MIDI buffer:

    - note on and note off for every conductor note of its pad note,
    - an All Sound Off (CC 120) for the Quick Sampler when a note of a choke partner starts,
    - a note off for its pad note on a jump in edit time (loop, seek, render start).

    Any MIDI that arrives from the track input is replaced. Because the plugin reads the Edit and not a
    live device, it runs in live playback and in te::Renderer offline renders alike.

    The conductor's notes are converted to edit-time seconds on the message thread into an immutable
    snapshot (MidiClip sequence via exportToPlaybackMidiSequence in TimeBase::seconds, so clip start,
    offset, loop and tempo are honoured; muted clips are skipped). The snapshot is published through an
    atomic pointer, and the audio thread reads it without locks, allocation or logging. Snapshots are
    rebuilt on a short async update after the plugin state, the conductor track's ValueTree (clips, notes
    and the track itself) or the tempo sequence changes.

    Real-time safe: applyToBuffer takes no locks, allocates nothing except growth of the engine's own
    MIDI buffer, and never logs or formats strings.
*/
class KitPadSourcePlugin final : public te::Plugin,
                                 private juce::AsyncUpdater {
public:
    static const char* xmlTypeName;
    static const char* getPluginName() noexcept { return "Kit Pad Source"; }

    /** The state for a new pad source. chokeNotes are the other pad notes in this pad's choke group. */
    static juce::ValueTree create(te::EditItemID conductorTrackId, int padNote, const std::vector<int>& chokeNotes);

    explicit KitPadSourcePlugin(te::PluginCreationInfo info);
    ~KitPadSourcePlugin() override;

    //==============================================================================
    // Readouts (message thread)
    te::EditItemID getConductorTrackId() const;
    int getPadNote() const;
    std::vector<int> getChokeNotes() const;

    //==============================================================================
    // te::Plugin overrides
    juce::String getName() const override;
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getVendor() override { return "Kantus"; }
    juce::String getShortName(int suggestedLength) override;
    juce::String getSelectableDescription() override { return getName(); }

    bool isSynth() override { return false; }
    bool takesMidiInput() override { return true; }
    bool noTail() override { return true; }
    bool shouldSanitiseOutput() const noexcept override { return false; }
    double getTailLength() const override { return 0.0; }
    int getNumOutputChannelsGivenInputs(int numInputChannels) override;
    BusLayout getBusses() const override;

    void initialise(const te::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void reset() override;
    void midiPanic() override;
    void applyToBuffer(const te::PluginRenderContext& fc) override;

    void flushPluginStateToValueTree() override;
    void restorePluginStateFromValueTree(const juce::ValueTree& v) override;

protected:
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property) override;

private:
    //==============================================================================
    /** One conductor note of the pad, in edit-time seconds. */
    struct NoteSpan {
        double start = 0.0;
        double end = 0.0;
        int velocity = 100;
    };

    /** Immutable once published. The audio thread only reads it. */
    struct Snapshot {
        std::uint32_t revision = 0;
        int padNote = -1;
        std::vector<NoteSpan> byStart;    // sorted by start
        std::vector<NoteSpan> byEnd;      // sorted by end
        std::vector<double> chokeStarts;  // sorted start times of choke partner notes
    };

    /** Calls back for any change in a ValueTree and its descendants. Detaches on destruction. */
    class StateWatcher final : private juce::ValueTree::Listener {
    public:
        explicit StateWatcher(std::function<void()> onChange, bool midiClipsOnly = false);
        ~StateWatcher() override;

        /** Watches tree, or does nothing when it already watches it. */
        void attach(const juce::ValueTree& tree);
        void detach();

    private:
        bool isRelevantTree(const juce::ValueTree& tree) const;
        bool isRelevantChild(const juce::ValueTree& parent, const juce::ValueTree& child) const;

        void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier&) override;
        void valueTreeChildAdded(juce::ValueTree& parent, juce::ValueTree& child) override;
        void valueTreeChildRemoved(juce::ValueTree& parent, juce::ValueTree& child, int) override;
        void valueTreeChildOrderChanged(juce::ValueTree& parent, int, int) override;
        void valueTreeParentChanged(juce::ValueTree& tree) override;
        void valueTreeRedirected(juce::ValueTree& tree) override;

        void notify();

        std::function<void()> onChange;
        bool midiClipsOnly = false;
        juce::ValueTree watched;
    };

    //==============================================================================
    // Message thread
    void handleAsyncUpdate() override;
    void requestSnapshotRebuild();
    void attachWatchers();
    std::shared_ptr<Snapshot> buildSnapshot() const;
    void publishSnapshot(std::shared_ptr<Snapshot> snapshot);
    void reclaimRetiredSnapshotsLocked();
    void scheduleRetiredSnapshotReclaim();

    //==============================================================================
    // Persistent state
    juce::CachedValue<juce::String> conductorIdValue;
    juce::CachedValue<int> padNoteValue;
    juce::CachedValue<juce::String> chokeNotesValue;

    StateWatcher conductorWatcher;
    StateWatcher tempoWatcher;

    //==============================================================================
    // Cross-thread snapshot ownership (message thread locks, audio thread never does)
    std::atomic<const Snapshot*> activeSnapshot { nullptr };
    std::atomic<int> audioInFlight { 0 };

    mutable std::mutex snapshotManageMutex;
    std::shared_ptr<const Snapshot> ownedSnapshot;
    std::vector<std::shared_ptr<const Snapshot>> retiredSnapshots;
    std::uint32_t revisionCounter = 0; // guarded by snapshotManageMutex
    /** False once the destructor ran, so a deferred reclaim cannot touch a deleted plugin. */
    std::shared_ptr<std::atomic<bool>> aliveToken = std::make_shared<std::atomic<bool>>(true);

    //==============================================================================
    // Set on the message thread by reset and midiPanic, consumed by the audio thread
    std::atomic<bool> timelineResetRequested { false };

    //==============================================================================
    // Audio-thread state
    double currentSampleRate = 48000.0;
    bool hasLastBlock = false;
    double lastBlockEnd = 0.0;
    std::uint32_t lastRevision = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KitPadSourcePlugin)
};

} // namespace kantus
