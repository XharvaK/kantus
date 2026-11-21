#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

/** Options for one evidence render. Beats are timeline beats. */
struct EvidenceOptions {
    double startBeat = 0.0;
    double endBeat = 8.0;
    juce::File outputFolder;
    juce::String prefix = "evidence";
    bool includeSpectrogram = true;
    bool includeWaveform = true;
    bool includeAudition = false;
    /** An earlier metrics.json, when a before and after comparison is wanted. */
    juce::File compareMetrics;
};

struct EvidenceResult final {
    bool ok = false;
    juce::String error;
    juce::File spectrogramPng;
    juce::File waveformPng;
    juce::File auditionWav;
    juce::File metricsJson;
    juce::var metrics;
    juce::var metricsDelta;

    juce::var toVar() const;
};

/**
    Offline evidence renderer.

    Renders the requested beat range through the real edit graph, then writes a
    log-frequency spectrogram (30 Hz to 16 kHz) with bar and beat gridlines, a
    stacked waveform for the master and each audio track, an optional audition
    WAV and a metrics JSON. Everything is written as files and named in the
    readback so an external agent can open them directly.
*/
EvidenceResult renderEvidence(te::Edit& edit, const EvidenceOptions& options);

} // namespace kantus
