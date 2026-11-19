#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <memory>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** High-level DAW project, track, clip, take-folder, undo/redo, and bounce controller. */
class ProjectController {
public:
    struct CompSegment {
        int takeIndex = 0;
        double startBeat = 0.0;
        double endBeat = 0.0;
    };

    struct TakeInfo {
        juce::String name;
        juce::File audioFile;
        double startBeat = 0.0;
        double lengthBeats = 4.0;
    };

    ProjectController(te::Engine& engine, te::Edit& edit);
    ~ProjectController() = default;

    ProjectController(const ProjectController&) = delete;
    ProjectController& operator=(const ProjectController&) = delete;

    void setEdit(te::Edit& newEdit) noexcept;
    te::Engine& getEngine() noexcept { return *engine; }
    te::Edit& getEdit() noexcept { return *edit; }
    const te::Edit& getEdit() const noexcept { return *edit; }

    // Track CRUD
    te::AudioTrack* addAudioTrack(const juce::String& name);
    te::AudioTrack* addMidiTrack(const juce::String& name);
    /** Creates an Aux Bus track hosting an AuxReturnPlugin for the given Tracktion bus index (0-based by default). */
    te::AudioTrack* addAuxBusTrack(const juce::String& name, int busNumber);
    te::FolderTrack* createTrackStack(const juce::Array<te::Track*>& tracks, bool summing, const juce::String& name);
    bool deleteTrack(te::Track& track);
    void renameTrack(te::Track& track, const juce::String& newName);

    // Track classification helpers
    static bool isAuxBusTrack(const te::AudioTrack& track);
    static bool isMidiTrack(const te::AudioTrack& track);

    // Project save/load & WAV bounce
    bool saveProjectBundle(const juce::File& bundleDir);
    std::unique_ptr<te::Edit> loadProjectBundle(const juce::File& bundleDir);
    bool exportWav(const juce::File& outWav, std::optional<te::TimeRange> range = std::nullopt);

    // Undo / Redo
    bool undo();
    bool redo();
    bool canUndo() const;
    bool canRedo() const;
    juce::String getUndoDescription() const;

    // Logic editing ops
    void splitClipsAtPlayhead(const juce::Array<te::Clip*>& clips);
    te::Clip* duplicateClip(te::Clip& clip);
    void setClipFades(te::AudioClipBase& clip, double fadeInSec, double fadeOutSec);
    void setClipLooping(te::Clip& clip, bool enabled, te::TimeDuration totalLength);

    // Vocal Take Folders & Quick Swipe Comping (non-destructive, persisted in track ValueTree)
    void addTakeToFolder(te::AudioTrack& track,
                         const juce::File& wavFile,
                         double startBeat,
                         double lengthBeats,
                         const juce::String& label = {});
    int getTakeCount(const te::AudioTrack& track) const;
    std::vector<TakeInfo> getTakes(const te::AudioTrack& track) const;
    std::vector<CompSegment> getCompSegments(const te::AudioTrack& track) const;
    bool isTakeFolderExpanded(const te::AudioTrack& track) const;
    void setTakeFolderExpanded(te::AudioTrack& track, bool expanded);
    void applyQuickSwipeComp(te::AudioTrack& track, int takeIndex, double startBeat, double endBeat);
    bool flattenTakeFolder(te::AudioTrack& track, double crossfadeSeconds = 0.010);

private:
    static const juce::Identifier kTrackKindProp;
    static const juce::Identifier kBusNumberProp;
    static const juce::Identifier kTakeFolderNode;
    static const juce::Identifier kTakesListNode;
    static const juce::Identifier kTakeItemNode;
    static const juce::Identifier kCompListNode;
    static const juce::Identifier kCompSegmentNode;
    static const juce::Identifier kExpandedProp;
    static const juce::Identifier kTakeNameProp;
    static const juce::Identifier kTakeFileProp;
    static const juce::Identifier kStartBeatProp;
    static const juce::Identifier kLengthBeatsProp;
    static const juce::Identifier kEndBeatProp;
    static const juce::Identifier kTakeIndexProp;

    juce::File resolveTakeFilePath(const juce::String& storedPath) const;
    juce::String encodeTakeFilePath(const juce::File& file, const juce::File& baseDir) const;
    void writeCompSegments(juce::ValueTree& folderTree,
                           const std::vector<CompSegment>& segments,
                           juce::UndoManager* um) const;
    std::vector<CompSegment> readCompSegments(const juce::ValueTree& folderTree) const;

    te::Engine* engine = nullptr;
    te::Edit* edit = nullptr;
};

} // namespace kantus
