#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include "engine/AutomationController.h"

#include <memory>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Headless, undoable tempo and time signature map editing for one Edit.

    Contract (verified by src/tests/TempoSelfTests.cpp):

    - The map always owns at least one tempo point and one time signature point.
      Both are anchored at beat 0 and cannot be deleted. Editing them is allowed.
    - A tempo point accepts an arbitrary beat position (fractional beats included).
      A time signature point is snapped to whole beats, because the engine model
      only resolves meters on integer beats.
    - Adding a tempo at a beat that already holds one merges into that point
      (upsert). Adding a time signature at a beat that already holds one merges too.
      Moving a point onto an occupied beat is rejected instead, so a move can never
      destroy another user change.
    - BPM is clamped into [20, 300]. 300 is tracktion::TempoSetting::maxBPM, the
      engine's own limit; values above it cannot be represented without bypassing
      the engine model. Non-finite BPM values are rejected.
    - Numerators are clamped into [1, 32]; denominators must be one of
      1, 2, 4, 8, 16 or 32, anything else is rejected.
    - Musical vs absolute time rule: MIDI, step and marker items keep their bar and
      beat position across a tempo change. Audio items keep their absolute time
      position unless the clip carries the auto tempo flag (getAutoTempo()), in
      which case they keep their beat position too. The cycle range and the
      playhead keep their bar and beat position.
    - Every mutating call opens exactly one named undo transaction.
    - Every mutating call is also reachable headlessly by its stable command id
      through applyCommand(); the ids are listed in getCommandIds().
*/
class TempoMapController final {
public:
    /** Engine supported BPM range (tracktion::TempoSetting min/max). */
    static constexpr double kMinBpm = 20.0;
    static constexpr double kMaxBpm = 300.0;
    static constexpr int kMinNumerator = 1;
    static constexpr int kMaxNumerator = 32;

    /** Curve 1 is a step change (the default), 0 is a linear ramp, -1 a hold. */
    static constexpr float kStepCurve = 1.0f;

    /** Beat distance below which two positions are treated as the same position. */
    static constexpr double kBeatEpsilon = 1.0e-6;

    struct TempoPoint {
        int index = -1;
        double startBeat = 0.0;
        double bpm = 120.0;
        float curve = 0.0f;
    };

    struct SignaturePoint {
        int index = -1;
        double startBeat = 0.0;
        int numerator = 4;
        int denominator = 4;
    };

    /** Result of a map command. errorCode is empty when ok is true. */
    struct Result {
        bool ok = false;
        juce::String commandId;
        juce::String errorCode;
        juce::String message;
        bool merged = false;
        int pointIndex = -1;

        static Result success(const juce::String& id, const juce::String& text, bool didMerge, int index);
        static Result failure(const juce::String& id, const juce::String& code, const juce::String& text);
    };

    explicit TempoMapController(te::Edit& edit);

    TempoMapController(const TempoMapController&) = delete;
    TempoMapController& operator=(const TempoMapController&) = delete;

    te::Edit& getEdit() noexcept { return edit; }

    //==============================================================================
    // Validation helpers (pure, usable from UI before applying a value)
    static bool isValidBpm(double bpm) noexcept;
    static bool isValidDenominator(int denominator) noexcept;
    static bool isValidNumerator(int numerator) noexcept;
    static double clampBpm(double bpm) noexcept;
    static int clampNumerator(int numerator) noexcept;
    static juce::Array<int> getSupportedDenominators();

    //==============================================================================
    // Reads
    std::vector<TempoPoint> getTempoPoints() const;
    std::vector<SignaturePoint> getSignaturePoints() const;
    int getNumTempoPoints() const;
    int getNumSignaturePoints() const;

    double getBpmAtBeat(double beat) const;
    double getBpmAtTime(te::TimePosition time) const;
    SignaturePoint getSignatureAtBeat(double beat) const;
    SignaturePoint getSignatureAtTime(te::TimePosition time) const;

    /** Returns the 1-based bar number containing the beat. */
    int getBarNumberForBeat(double beat) const;
    /** Returns the beat of the first beat of a 1-based bar number. */
    double getBeatForBarNumber(int barNumber) const;
    /** Returns the beat of the first beat of the bar containing the beat. */
    double getBarStartBeatForBeat(double beat) const;

    /** Returns the tempo point index whose position equals the beat, or -1. */
    int findTempoIndexAtBeat(double beat) const;
    /** Returns the signature point index whose position equals the beat, or -1. */
    int findSignatureIndexAtBeat(double beat) const;

    /** Returns the tempo point index that governs the beat (last point at or before it). */
    int getGoverningTempoIndexAtBeat(double beat) const;
    /** Returns the signature point index that governs the beat. */
    int getGoverningSignatureIndexAtBeat(double beat) const;

    //==============================================================================
    // Commands. Each one opens a single named undo transaction on success.
    /** Adds a tempo point at a beat, or updates the point already there.
        Without a curve the existing point keeps its curve; a new point starts stepped. */
    Result setTempoAtBeat(double beat, double bpm, std::optional<float> curve = std::nullopt);
    /** Updates one tempo point. Without a curve the point keeps its curve. */
    Result setTempoAtIndex(int index, double bpm, std::optional<float> curve = std::nullopt);
    Result moveTempoPoint(int index, double newStartBeat);
    Result removeTempoPoint(int index);

    Result setSignatureAtBeat(double beat, int numerator, int denominator);
    Result setSignatureAtIndex(int index, int numerator, int denominator);
    Result moveSignaturePoint(int index, double newStartBeat);
    Result removeSignaturePoint(int index);

    /** Replaces every tempo and signature point at once, keeping musical items on their beats as
        every tempo edit does. The first point of each list must sit at beat 0. Opens no undo step of
        its own: call it inside the caller's transaction. */
    Result replaceMap(const std::vector<TempoPoint>& tempos, const std::vector<SignaturePoint>& signatures);

    //==============================================================================
    // Agent native surface: stable command ids and a headless dispatcher.
    static juce::StringArray getCommandIds();
    /** Describes every command as { id, label, arguments } for agent discovery. */
    static juce::var describeCommands();
    static Result applyCommand(te::Edit& edit, const juce::String& commandId, const juce::var& args);

private:
    struct MusicalSnapshotEntry {
        te::EditItemID itemId;
        double startBeat = 0.0;
        double endBeat = 0.0;
        double contentStartBeat = 0.0;
    };

    struct MusicalSnapshot {
        std::vector<MusicalSnapshotEntry> clips;
        double loopStartBeat = 0.0;
        double loopEndBeat = 0.0;
        double playheadBeat = 0.0;
        double startPositionBeat = 0.0;
        te::TimeRange oldLoopRange;
        te::TimePosition oldPlayhead;
        te::TimePosition oldStartPosition;
        /** Automation beats captured before the tempo edit; restored with the musical positions. */
        std::shared_ptr<AutomationController::TempoGuard> automation;
        bool valid = false;
    };

    MusicalSnapshot captureMusicalPositions() const;
    void restoreMusicalPositions(const MusicalSnapshot& snapshot);

    int findTempoIndexAtBeatInternal(double beat) const;
    int findSignatureIndexAtBeatInternal(double beat) const;
    void normaliseOrder();

    te::Edit& edit;
};

} // namespace kantus
