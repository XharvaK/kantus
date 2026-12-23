#pragma once

#include "engine/KomitesBeatGuide.h"
#include "engine/KomitesChordGuide.h"
#include "engine/KomitesListenHub.h"
#include "engine/KomitesShm.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>

/** Komites Live L1: the audio-thread heart of a Komites player, free of Tracktion so the
    live-timing suite can drive it block by block against the fake engine.

    KomitesPlayerPlugin (a Tracktion plugin, first on the player's track) owns one and calls
    process() from applyToBuffer. KomitesEngineService sets its client, voice and live state from
    the message thread.

    Placement (the one rule everything else serves)
    -----------------------------------------------
    Positions are **stream positions** from KomitesListenHub::stamp() (device samples that only
    grow; a cycle wrap continues the stream, a seek or play-from-stop starts a new epoch).

      Fdev    = deviceRate / 25        (one 40 ms frame in device samples: 1920 at 48 kHz, 1764 at
                                        44.1 kHz, 3840 at 96 kHz; device rates must be multiples
                                        of 25 Hz, which every standard rate is)
      origin  = the stream position of the epoch's first block
      frame c = recorded sources over stream [origin + c*Fdev, origin + (c+1)*Fdev), plus live
                sources over the same range shifted rt later (see "Live sources")
      answer to frame c plays at stream [origin + (c+6)*Fdev, origin + (c+7)*Fdev)   (kOutputLeadFrames)

    So with the fake engine's echo, an impulse a listened track plays at stream position s comes
    out of the player at exactly s + 6*Fdev: in timeline terms T + 6*1920 at 48 kHz when no wrap
    lies between. Zero error at 48 kHz; within one sample at 44.1 kHz (the resamplers' delay is
    compensated). Stream frames 0..5 of an epoch have no answer and play silence without counting
    as late.

    Building input frames
    ---------------------
    - The sources are the player's selection (setSources), summed through
      KomitesListenHub::readAdd with each source's gain, then the auto-leveller (when on).
    - Frame c is pushed in the first block where every selected source's writtenUpTo() has reached
      the frame's end (its live-shifted end for a live source). A source that is still behind once
      the player's own stream position has passed that end by one block (the current block's
      length) and by the delay of the source's own effects counts as silence for its missing part,
      and the frame goes anyway. Several frames
      may go in one block. signalInput() is called once per block after the pushes.
    - At a device rate other than 48 kHz the frame's Fdev samples are resampled to 1920 (stateful
      resampler per direction; its delay is compensated so placement stays exact).
    - Header: streamFrame c, timelineSample = the timeline position of the frame's first sample
      (from the stamps; used only for capture and logs), lap and epoch at the frame's start,
      kFlagReset on frame 0 of an epoch, kFlagSilentInput when the summed frame is all zeros.

    Live sources
    ------------
    A source marked live (a track monitoring its input) carries what Doc plays now. What he plays
    at stream s answers what he heard rt earlier, rt = the device's input plus output latency.
    So when any selected source is live, live sources are read at [start + rt, end + rt) for a
    frame over [start, end): the mic lines up with the stems as he played them, and the answer is
    placed against the stems' time by the rule above. With no live source selected, rt is unused.

    Output
    ------
    - Answers are popped every block. An answer from an older epoch is dropped and counted.
    - Each answer is resampled to the device rate if needed and written into a 2 s output ring
      keyed by stream position, with a per-frame stamp {epoch, frame index} so a stale slot is
      never played.
    - Playback (live and playing): each block reads its stream range from the ring and replaces
      the track audio in place (as input monitoring replaces playback).
    - A missing frame (index >= 6, no answer by the time it must play) plays silence and counts
      one late frame (once per frame, however many blocks it spans). The sample before it fades
      out over 5 ms when the gap is known in time; the first present frame after a gap fades in
      over 5 ms.

    Transport events
    ----------------
    - Play from stop, and a seek while playing: a new epoch from the hub. The core bumps its own
      engine epoch, restarts c at 0 with origin at the block's stream position, sets kFlagReset on
      frame 0, and on a seek crossfades the old output to silence over 10 ms.
    - Becoming live while playing (I or R turned on, a voice granted, the engine ready) starts a
      new engine epoch the same way, with origin at that block.
    - Cycle wrap: the lap goes up; no reset, c continues, placement stays exact across the wrap.
    - Tempo change: nothing.
    - Stopped: pass-through; nothing is pushed, unless Jam is on (then the core runs exactly as
      while playing, on the hub's free-running jam clock keyed by the block's stream position).

    Not live, rendering
    -------------------
    - Not live (I off and R off, no voice, or the engine not ready): the input (the track's clip
      audio, its takes) passes through bit-exact, and the core calls nothing on the client.
    - Rendering (Tracktion's offline render): the same. The core never touches the client or the
      hub while rendering. Switching between live and not live crossfades over 10 ms.

    Capture
    -------
    While live and playing (or jamming), the core copies every block it plays (the replaced
    audio) with its stream position, timeline position, lap and epoch into the capture ring.
    The ring is always filled while live (Keep last pass needs it without R); KomitesController
    drains it on the message thread. While jamming it also writes the summed input it fed to the
    engine (the selection's mix at the device rate, before resampling) into a second ring, with
    the same stream positions and a kNoTimeline timeline. A live source is read rt later there
    too, so this ring runs behind the first by as much.

    Threads
    -------
    process(): the audio thread only. Push, pop, copy and atomics: no locks, no allocation, no
    system calls besides signalInput's SetEvent. prepare(), setClient(), setSources() and the
    other setters: the message thread. Counters are atomics any thread may read. */
namespace kantus::komites {

class KomitesEngineClient;

/** One direction of sample-rate conversion (device <-> 48 kHz), stateful across calls. A
    windowed-sinc design is enough. Audio thread; no allocation after prepare(). */
class KomitesResampler final {
public:
    KomitesResampler();
    ~KomitesResampler();

    void prepare (double inputRate, double outputRate, int maxInputBlock);
    void reset() noexcept;
    bool isPassThrough() const noexcept; ///< true when the rates are equal (copy only)
    /** The resampler's delay, in output samples, that callers compensate. */
    double getLatencyOutputSamples() const noexcept;

    /** Converts `numInput` stereo samples; writes the produced samples to outL/outR (at most
        maxOutput) and returns how many. */
    int process (const float* inL, const float* inR, int numInput, float* outL, float* outR,
                 int maxOutput) noexcept;

    /** Converts `numInput` stereo samples and produces exactly `numOutputs` samples (up to
        maxOutput), holding the last input sample for the filter window past the newest input.
        Used for a continuous stream where each frame must yield its fixed sample count without
        resetting the filter state or padding zeros at frame boundaries. */
    int processExtended (const float* inL, const float* inR, int numInput, int numOutputs,
                         float* outL, float* outR, int maxOutput) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

/** SPSC ring of what a live player played, for KomitesController. The audio thread writes
    blocks; the message thread reads them. Preallocated in prepare(); never allocates after. */
class KomitesCaptureRing final {
public:
    /** Slack between the audio thread and the controller's drain (every timer tick). The
        controller keeps the 2-minute jam history and the pass files itself, so the ring only
        has to outlast a stalled message thread. Sized to the next power of two. */
    static constexpr double kSeconds = 60.0;

    struct BlockInfo {
        std::int64_t stream = 0;
        std::int64_t timelineSample = 0;
        std::uint32_t lap = 0;
        std::uint32_t epoch = 0;
        int numSamples = 0;
        /** The track's own recorded part was heard in place of this block. */
        bool covered = false;
    };

    KomitesCaptureRing();
    ~KomitesCaptureRing();

    void prepare (double deviceRate, int maxBlock);

    /** Audio thread. Returns false (and counts an overrun) when the reader is too far behind. */
    bool write (const BlockInfo& info, const float* left, const float* right) noexcept;

    /** Message thread. Reads the oldest block: fills `info`, and copies its audio into
        left/right (each at least info.numSamples long; `capacity` is their length). Returns
        false when nothing is waiting. */
    bool read (BlockInfo& info, float* left, float* right, int capacity) noexcept;

    int getOverruns() const noexcept;
    void clear() noexcept; ///< message thread, while no write is in flight

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

/** One segment of the section energy trim: a held gain from start to end (timeline device
    samples). Positions outside every segment play at 0 dB, with 50 ms linear ramps in dB
    centred on each boundary. */
struct SectionTrimTimeline {
    static constexpr int kMaxSegments = 256;
    struct Segment {
        std::int64_t start = 0; ///< timeline position, device samples
        std::int64_t end = 0;   ///< exclusive
        float gainDb = 0.0f;
    };
    std::array<Segment, kMaxSegments> segments {};
    int count = 0;
};

/** The trim at one timeline position, `rampSamples` being the 50 ms ramp. Audio-thread safe. */
float sectionTrimGainDbAt (const SectionTrimTimeline& trim, std::int64_t timeline, int rampSamples) noexcept;

/** Where the player's own track holds recorded parts (timeline device samples). There the
    listener hears the recording, as a bounce does; the player is heard in the gaps. */
struct OwnPartsTimeline {
    static constexpr int kMaxParts = 256;
    struct Part {
        std::int64_t start = 0;
        std::int64_t end = 0; ///< exclusive
        bool operator== (const Part&) const = default;
    };
    std::array<Part, kMaxParts> parts {};
    int count = 0;
};

class KomitesPlayerCore final {
public:
    static constexpr int kMaxSelectedSources = KomitesListenHub::kMaxSources;

    struct Block {
        std::int64_t timelineStart = 0; ///< device samples
        int numSamples = 0;
        bool playing = false;
        bool rendering = false; ///< Tracktion's offline render: never touch the client or the hub
        /** The block's device stream position (the plugins read it from the device manager).
            Keys jam blocks while the transport is stopped; -1 = unknown. */
        std::int64_t blockKey = -1;
    };

    struct Selection {
        int count = 0;
        std::array<KomitesListenHub::SourceId, kMaxSelectedSources> ids {};
        std::array<float, kMaxSelectedSources> gains {};
    };

    /** Atomic counters for the UI timer and the tests. */
    struct Counters {
        std::atomic<std::uint64_t> framesIn { 0 };       ///< frames pushed
        std::atomic<std::uint64_t> framesOut { 0 };      ///< answers placed
        std::atomic<std::uint64_t> lateFrames { 0 };     ///< frames that played silence (index >= 6)
        std::atomic<std::uint64_t> staleDropped { 0 };   ///< answers from an older epoch
        std::atomic<std::uint64_t> pushRefused { 0 };    ///< pushInput returned false (ring full)
        std::atomic<std::uint64_t> sourceTimeouts { 0 }; ///< frames sent with a source still behind
        std::atomic<std::uint64_t> lateSectionChanges { 0 }; ///< section sets that had to go at -1
        std::atomic<std::uint64_t> slowDetaches { 0 };     ///< setClient waits over 200 ms
    };

    /** Where the player is now: the engine epoch, its origin stream position, the newest block's
        stream and timeline positions, the lap, the newest input frame pushed, and whether it is
        playing. Written on the audio thread (seqlock), read on the message thread. */
    struct FrameClock {
        std::uint32_t epoch = 0;
        std::int64_t origin = 0;
        std::int64_t blockStream = 0;
        std::int64_t blockTimeline = 0;
        std::uint32_t lap = 0;
        std::int64_t newestFrame = -1;
        bool playing = false;
        double deviceRate = 48000.0;
    };

    explicit KomitesPlayerCore (KomitesListenHub& hub);
    ~KomitesPlayerCore();

    KomitesPlayerCore (const KomitesPlayerCore&) = delete;
    KomitesPlayerCore& operator= (const KomitesPlayerCore&) = delete;

    //==============================================================================================
    // Message thread

    /** Allocates every buffer (resamplers, frame assembly, output ring, capture ring). Call
        before process() and again when the rate or block size changes. */
    void prepare (double deviceRate, int maxBlockSize);

    /** The engine client and the voice slot this player feeds; nullptr / -1 to detach.
        Detaching waits until a process() call in flight has finished (spin with yield, bounded),
        so the caller may stop or destroy the client afterwards. */
    void setClient (KomitesEngineClient* client, int voice);
    int getVoice() const noexcept;

    /** Live: I on or R armed, a voice assigned, and the engine ready. Set by the service. */
    void setLive (bool live) noexcept;
    bool isLive() const noexcept;

    /** "Fresh start": the next live, playing block starts a new engine epoch (kFlagReset on
        frame 0, the old output crossfaded out over 10 ms), as a seek would. Ignored when not
        live. */
    void requestFreshStart() noexcept;

    void setSources (const Selection& selection) noexcept; ///< reader-slot protected, no lock on the audio side
    /** The Chord Guide timeline, copied into the same three-slot handshake as setSources. */
    void setChordGuide (const ChordGuideTimeline& timeline) noexcept;
    /** The beat the player hears while nothing else gives it the tempo, handed over the same way. */
    void setBeatGuide (const BeatGuideTimeline& timeline) noexcept;
    /** The section energy trim timeline, copied into the same three-slot handshake. */
    void setSectionTrim (const SectionTrimTimeline& timeline) noexcept;
    /** The track's recorded parts, copied into the same three-slot handshake. */
    void setOwnParts (const OwnPartsTimeline& timeline) noexcept;
    /** While the track records, the player is heard over its own recorded parts too. */
    void setPlaysOverOwnParts (bool on) noexcept;
    /** True while the track's recorded part is heard in place of the live player. */
    bool isOwnPartHeard() const noexcept;
    void setFollowChords (bool on) noexcept;
    void setInteract (float amount) noexcept; ///< 0..1
    void setPresenceDip (bool on) noexcept;
    /** How much later than its place in the song a live input comes in: the sound card's delays
        both ways plus the delay of the song's effects. */
    void setRtSamples (std::int64_t samples) noexcept;
    std::int64_t getRtSamplesForTesting() const noexcept;
    void setAutoLevel (bool on) noexcept;
    /** Peaks past full scale are held at it. On, unless a test reads exact sums. */
    void setHoldPeaks (bool on) noexcept;
    bool isAutoLevelOn() const noexcept;
    /** Details -> Timing: positive plays the output later by this many device samples. */
    void setTimingOffsetSamples (std::int64_t samples) noexcept;
    std::int64_t getTimingOffsetSamplesForTesting() const noexcept;
    float getDuckDbForTesting() const noexcept;
    float getSectionTrimDbForTesting() const noexcept;
    int getChordGuideSegmentCountForTesting() const noexcept;
    float getChordGuideToneHzForTesting (int segment, int tone) const noexcept;
    bool renderedGuideLastBlockForTesting() const noexcept;

    /** Test seams: hold the in-flight guard as process() would; hold the active selection as
        the audio thread would. */
    void setInProcessForTesting (bool held) noexcept;
    void beginSelectionReadForTesting() noexcept;
    void endSelectionReadForTesting() noexcept;
    Selection heldSelectionForTesting() const;

    KomitesCaptureRing& getCaptureRing() noexcept;
    /** The jam's summed input (the selection's mix at the device rate, before resampling),
        written with the same stream positions as the output capture while jamming. */
    KomitesCaptureRing& getInputCaptureRing() noexcept;
    const Counters& getCounters() const noexcept;
    std::uint32_t getEngineEpoch() const noexcept;
    FrameClock getFrameClock() const noexcept;
    /** Message thread: one section set had to be sent at -1 because its frame had already gone. */
    void noteLateSectionChange() noexcept;

    //==============================================================================================
    // Audio thread

    /** One block. `channels` holds the track's audio (its clip playback): left untouched when
        not live or rendering, replaced when live. Mono or stereo. */
    void process (float* const* channels, int numChannels, const Block& block) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace kantus::komites
