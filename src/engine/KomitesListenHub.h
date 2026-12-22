#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>

/** Komites Live L1: what a Komites player hears.

    Every listened track carries a KomitesTapPlugin, last in its plugin list (post-fader). Each
    audio block the tap writes its audio into its own ring here. A KomitesPlayerCore reads the sum
    of the sources it listens to for a range of the transport stream, builds 40 ms frames from it
    and sends them to the engine.

    The transport stream
    --------------------
    Timeline positions repeat in a cycle and jump on a seek, so the hub keys everything by one
    global **stream position**: a device-rate sample counter that only grows. The TransportClock
    turns each block's timeline position into a stream position. Every tap and every player calls
    stamp() at the start of each process call, with the block's timeline start and length; all of
    them see the same block in one audio callback (Tracktion splits a block at a loop wrap, so a
    block's timeline range is always contiguous), and all of them get the same answer:

      - contiguous (start == previous end): stream continues.
      - cycle wrap (looping, previous end == loop end and start == loop start, each within one
        sample): stream continues, lap + 1. Never a reset.
      - anything else while playing (a seek), or the first block after stopped: stream continues
        (it never goes back), epoch + 1, lap = 0, `reset` true for that block.

    The first caller for a new block computes the stamp; later callers for the same block get the
    stored one. Lock-free: a CAS on the block key plus a sequence counter (seqlock) around the
    stored stamp. Callers may sit on different Tracktion worker threads; nothing blocks for longer
    than the winner's few arithmetic operations.

    Threads
    -------
    - stamp, write (taps), read and writtenUpTo (players): the audio thread(s). Wait-free in the
      sense above, no allocation, no locks, no system calls.
    - addSource, removeSource, setLoop, setSampleRate: the message thread. addSource allocates
      the ring up front; removeSource retires it without freeing while the audio thread may still
      touch it (keep retired sources until the hub is destroyed or the device stops).
    - setInputFeed, isInputFeedOn, lastInputPushMs: message thread / any thread.
    - pushInput: the device callback thread. readInputAdd: graph threads. Both are lock-free, with
      no allocation, lock or logging.

    Raw input feed
    --------------
    A listened track whose input Kantus does not monitor can still feed the players: the service
    attaches a KomitesInputConsumer to the track's wave input, which stores each device
    callback's input here by callback key; the track's tap then adds it to the track audio it
    writes (see KomitesPlugins). Each source holds up to kInputCapacity frames of one callback,
    written before the key is published (release/acquire), and read by the tap's graph blocks
    through a running offset.

    Sizes: each source ring holds kRingSeconds of stereo audio at the device rate. */
namespace kantus::komites {

class KomitesListenHub final {
public:
    static constexpr double kRingSeconds = 2.0;
    /** A jam stamp's `timelineSample`: the transport was stopped, so there is no timeline
        position for the block. */
    static constexpr std::int64_t kNoTimeline = std::numeric_limits<std::int64_t>::min();
    static constexpr int kMaxSources = 128;
    static constexpr std::uint32_t kReuseAfterMs = 2000; ///< a retired slot is recycled after this
    /** Written runs remembered per source (a run is a contiguous stretch of stream it wrote). */
    static constexpr int kRunsPerSource = 32;
    /** Frames of one callback's raw input a source can hold. */
    static constexpr int kInputCapacity = 16384;
    /** The longest effect delay a source is put right for: two of the engine's frames. A track
        that is later than that is heard late by the rest. */
    static constexpr double kMaxSourceDelaySeconds = 0.08;

    using SourceId = int; ///< 0..kMaxSources-1; -1 = none

    struct Stamp {
        std::int64_t stream = 0;         ///< stream position of the block's first sample
        std::int64_t timelineSample = 0; ///< the block's timeline start, as given
        std::uint32_t epoch = 0;         ///< bumps on every seek and on play from stop
        std::uint32_t lap = 0;           ///< cycle laps since the epoch began
        bool reset = false;              ///< true for the first block of an epoch
        bool wrapped = false;            ///< true for the first block after a cycle wrap
    };

    /** The cycle as the transport has it, in device samples. Set from the message thread
        (KomitesEngineService polls the transport) and read by stamp(). */
    struct LoopRange {
        bool looping = false;
        std::int64_t start = 0;
        std::int64_t end = 0;
    };

    KomitesListenHub();
    ~KomitesListenHub();

    KomitesListenHub (const KomitesListenHub&) = delete;
    KomitesListenHub& operator= (const KomitesListenHub&) = delete;

    //==============================================================================================
    // Message thread

    /** The device rate. Builds fresh rings in new source objects, publishes them and retires
        the old ones without freeing while audio may still use them; clears the clock (the next
        block is a reset). Safe while audio is running. */
    void setSampleRate (double deviceRate);
    double getSampleRate() const noexcept;

    void setLoop (LoopRange loop) noexcept;
    LoopRange getLoop() const noexcept;

    /** Jam: with the transport stopped, blocks are keyed by their device stream position
        (stamp's `blockKey`) and the stream keeps advancing, so a live player can play along on
        a free-running clock. The first jam block starts a new epoch; turning Jam off or
        starting the transport ends it. Message thread. */
    void setJam (bool on) noexcept;
    bool isJam() const noexcept;

    /** Registers a listened track and allocates its ring. `live` marks a source that carries a
        live input (a track monitoring its input): players read it rt later, see
        KomitesPlayerCore. A track that already has a source gets it back (un-retired if it was
        retired); otherwise a free slot, else a slot retired at least kReuseAfterMs ago (its tap
        is long gone), else -1. */
    SourceId addSource (const juce::String& trackId, bool live);
    void removeSource (SourceId id);
    void setSourceLive (SourceId id, bool live) noexcept;
    bool isSourceLive (SourceId id) const noexcept;
    /** Turns the raw-input feed for `id` on or off. Message thread / any thread. An invalid id is
        a no-op. */
    void setInputFeed (SourceId id, bool on) noexcept;
    bool isInputFeedOn (SourceId id) const noexcept;
    /** -1 when no source has that track id. */
    SourceId findSource (const juce::String& trackId) const;
    juce::StringArray getSourceTrackIds() const;

    //==============================================================================================
    // Device callback thread

    /** Stores one device callback's raw input for source `id`, keyed by `callbackKey`. One
        channel goes to both sides; two or more keep the first two; more than kInputCapacity
        frames keep the first kInputCapacity. Writes the frames, then the length, then the key
        (release). Records the push time. No allocation, lock or logging. An invalid id or
        out-of-range source is a no-op. */
    void pushInput (SourceId id, std::int64_t callbackKey, const float* const* channels,
                    int numChannels, int numSamples) noexcept;

    /** Time of the last pushInput for `id`, or 0 before the first push. Any thread. */
    std::uint32_t lastInputPushMs (SourceId id) const noexcept;

    //==============================================================================================
    // Graph threads

    /** Adds (+=) frames [offset, offset + numSamples) of the stored input for `id` into
        left/right when the feed is on and the stored key (acquire) equals `callbackKey`. A range
        that runs past the stored length adds only the part inside it. Returns how many samples
        it added; 0 and no change otherwise. */
    int readInputAdd (SourceId id, std::int64_t callbackKey, int offset, int numSamples,
                      float* left, float* right) const noexcept;

    //==============================================================================================
    // Audio thread

    /** See the class comment. `playing` false returns a stamp with the stream unchanged and
        marks the clock stopped, so the next playing block is a reset. While stopped and Jam is
        on, a `blockKey` >= 0 keys the block instead (a new key advances the stream by the
        block's samples, `timelineSample` is kNoTimeline, lap 0). `blockKey` -1 means "use the
        timeline start": no jam keying, as for callers that stamp without a stream position. */
    Stamp stamp (std::int64_t timelineStart, int numSamples, bool playing,
                 std::int64_t blockKey = -1) noexcept;

    /** The tap of `id` writes one block: `numSamples` of `channels[0..numChannels-1]` (mono is
        written to both sides) at stream position `stream` (from stamp()). Extends the source's
        newest run when `stream` equals its end, otherwise starts a new run. Updates the peak
        meter. */
    void write (SourceId id, std::int64_t stream, const float* const* channels, int numChannels,
                int numSamples) noexcept;

    /** Adds (+=) the audio `id` wrote for stream range [stream, stream + numSamples) into
        left/right, scaled by `gain`. Parts it never wrote, or that the ring has overwritten,
        add nothing. Returns the number of samples that were covered. */
    int readAdd (SourceId id, std::int64_t stream, int numSamples, float gain, float* left,
                 float* right) const noexcept;

    /** The end of the newest run `id` wrote, or -1 before its first write. A player waits for
        this to pass a frame's end before it sends the frame (see KomitesPlayerCore). */
    std::int64_t writtenUpTo (SourceId id) const noexcept;

    /** How far behind the block `id` writes, in samples: the delay of the effects on its track,
        at most kMaxSourceDelaySeconds. The tap sets it with every block and writes that much
        earlier in the stream, so the audio lies where it belongs in the song. */
    void setSourceDelay (SourceId id, int samples) noexcept;
    int getSourceDelay (SourceId id) const noexcept;

    /** Peak of the source's last block, 0..1+ (for "Listens to" meters in L2). Any thread. */
    float getPeak (SourceId id) const noexcept;

    /** Test seam: the stored stamp of the current block. */
    Stamp lastStampForTesting() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

/** A slow automatic level on the summed listen feed so the model always hears a healthy level:
    target -18 dBFS RMS, 3 s time constant, gain clamped to +/-12 dB. One per player. Audio
    thread; no allocation. */
class KomitesAutoLeveller final {
public:
    void prepare (double sampleRate) noexcept;
    void reset() noexcept;
    /** Measures and applies the gain in place. */
    void process (float* left, float* right, int numSamples) noexcept;
    float currentGainDb() const noexcept;

private:
    double sampleRate = 48000.0;
    double meanSquare = 0.0;
    double coeff = 0.0;
    double gainSmoothCoeff = 0.0;
    float gainDb = 0.0f;
    float gainLinear = 1.0f;
};

} // namespace kantus::komites
