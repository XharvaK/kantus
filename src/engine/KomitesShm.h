#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

/** Komites Live shared-memory layout, protocol v1 (docs/komites-live-protocol.md).

    Kantus creates one named file mapping per engine (`Local\KantusKomites-<pid>-<n>`) holding a
    SharedBlock. The engine process (engine/komites_live/server.py) maps the same name. Offsets
    are fixed by the static_asserts below; the Python side (engine/komites_live/shm.py) uses the
    same numbers. Change one, change both, and bump kProtocolVersion.

    Each voice has two single-producer single-consumer rings of kRingFrames 40 ms frames:
      in:  Kantus (audio thread) writes, the engine reads.
      out: the engine writes, Kantus (audio thread) reads.
    A producer writes the frame's audio and header first, then advances `write`. A consumer reads
    while read < write, then advances `read`. Counters only grow; slot = counter % kRingFrames.
    Neither side ever blocks: a producer whose ring is full drops the frame and counts it. */
namespace kantus::komites {

constexpr std::uint32_t kMagic = 0x53544D4Bu; // "KMTS", little-endian
constexpr std::uint32_t kProtocolVersion = 1;
constexpr std::uint32_t kSampleRate = 48000;
constexpr std::uint32_t kFrameSamples = 1920; // 40 ms at 48 kHz
constexpr std::uint32_t kChannels = 2;
constexpr std::uint32_t kMaxVoices = 4;
constexpr std::uint32_t kRingFrames = 32; // 1.28 s each way

/** The engine's answer to input frame c belongs at stream frame c + kOutputLeadFrames. */
constexpr int kOutputLeadFrames = 6;
/** A control applied before input frame c is first heard at stream frame c + kControlLeadFrames. */
constexpr int kControlLeadFrames = 7;

enum FrameFlags : std::uint32_t {
    kFlagReset = 1u << 0,       ///< input: reset this voice's model state before this frame (new epoch)
    kFlagSilentInput = 1u << 1, ///< input: the frame is silence on purpose (nothing to listen to)
};

enum EngineState : std::uint32_t {
    kStateStarting = 0, ///< mapping created, process not attached yet
    kStateLoading = 1,  ///< engine attached, loading or compiling the model
    kStateReady = 2,    ///< engine processes frames
    kStateFailed = 3,   ///< engine hit an error it cannot recover from; see the pipe's "error" line
    kStateStopped = 4,  ///< engine exited cleanly
};

struct alignas(64) FrameHeader {
    std::int64_t streamFrame = 0;    ///< input: c. output: the c this frame answers
    std::int64_t timelineSample = 0; ///< input: Kantus's timeline sample of frame c. output: echoed
    std::uint32_t lap = 0;           ///< cycle lap. output: echoed
    std::uint32_t epoch = 0;         ///< bumps on every reset. output: echoed
    std::uint32_t flags = 0;         ///< FrameFlags. output: kFlagReset echoed on the first frame after a reset
    std::uint32_t reserved0 = 0;
    float engineMs = 0.0f;           ///< output only: the engine's compute time for this frame
    std::uint8_t pad[28] {};
};

struct alignas(64) RingCounters {
    std::atomic<std::uint64_t> write { 0 };
    std::uint8_t pad0[56] {};
    std::atomic<std::uint64_t> read { 0 };
    std::uint8_t pad1[56] {};
};

struct alignas(64) VoiceStats {
    std::atomic<std::uint64_t> inDropped { 0 };  ///< input frames Kantus dropped: ring full (engine behind)
    std::atomic<std::uint64_t> outOverrun { 0 }; ///< output frames the engine dropped: ring full (Kantus not reading)
    std::atomic<std::uint32_t> active { 0 };     ///< 1 while Kantus feeds this voice
    std::uint32_t reserved0 = 0;
    std::uint8_t pad[40] {};
};

struct alignas(64) VoiceBlock {
    RingCounters in;
    RingCounters out;
    VoiceStats stats;
    FrameHeader inHeaders[kRingFrames];
    FrameHeader outHeaders[kRingFrames];
    float inAudio[kRingFrames][kFrameSamples * kChannels];  ///< interleaved stereo float32
    float outAudio[kRingFrames][kFrameSamples * kChannels]; ///< interleaved stereo float32
};

struct alignas(64) SharedHeader {
    std::uint32_t magic = kMagic;
    std::uint32_t version = kProtocolVersion;
    std::uint32_t sampleRate = kSampleRate;
    std::uint32_t frameSamples = kFrameSamples;
    std::uint32_t channels = kChannels;
    std::uint32_t voices = 1;            ///< voices in use, 1..kMaxVoices
    std::uint32_t ringFrames = kRingFrames;
    std::uint32_t reserved0 = 0;
    std::atomic<std::uint32_t> engineState { kStateStarting };
    std::uint32_t reserved1 = 0;
    std::atomic<std::uint64_t> heartbeat { 0 }; ///< the engine bumps it at least every 100 ms
    float lastFrameMs = 0.0f;                   ///< the engine's last frame time
    float p95FrameMs = 0.0f;                    ///< over its last 250 frames
    std::uint64_t vramBytes = 0;                ///< CUDA memory the engine holds
    std::uint8_t pad[4096 - 64] {};
};

struct SharedBlock {
    SharedHeader header;
    VoiceBlock voices[kMaxVoices];
};

static_assert (sizeof (FrameHeader) == 64);
static_assert (offsetof (FrameHeader, timelineSample) == 8);
static_assert (offsetof (FrameHeader, lap) == 16);
static_assert (offsetof (FrameHeader, epoch) == 20);
static_assert (offsetof (FrameHeader, flags) == 24);
static_assert (offsetof (FrameHeader, engineMs) == 32);
static_assert (sizeof (RingCounters) == 128);
static_assert (offsetof (RingCounters, read) == 64);
static_assert (sizeof (VoiceStats) == 64);
static_assert (offsetof (VoiceStats, active) == 16);
static_assert (offsetof (VoiceBlock, out) == 128);
static_assert (offsetof (VoiceBlock, stats) == 256);
static_assert (offsetof (VoiceBlock, inHeaders) == 320);
static_assert (offsetof (VoiceBlock, outHeaders) == 2368);
static_assert (offsetof (VoiceBlock, inAudio) == 4416);
static_assert (offsetof (VoiceBlock, outAudio) == 495936);
static_assert (sizeof (VoiceBlock) == 987456);
static_assert (sizeof (SharedHeader) == 4096);
static_assert (offsetof (SharedHeader, engineState) == 32);
static_assert (offsetof (SharedHeader, heartbeat) == 40);
static_assert (offsetof (SharedHeader, lastFrameMs) == 48);
static_assert (offsetof (SharedHeader, p95FrameMs) == 52);
static_assert (offsetof (SharedHeader, vramBytes) == 56);
static_assert (offsetof (SharedBlock, voices) == 4096);
static_assert (sizeof (SharedBlock) == 4096 + 4 * 987456);
static_assert (std::atomic<std::uint64_t>::is_always_lock_free);

} // namespace kantus::komites
