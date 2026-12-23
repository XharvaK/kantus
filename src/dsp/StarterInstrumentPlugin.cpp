#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/PluginParameterDetach.h"

#include "dsp/FourPointRead.h"
#include "engine/BankCache.h"
#include "engine/Profiling.h"
#include "dsp/SoundFontLoader.h"
#include "dsp/DspOpCounters.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace kantus {

namespace {

const juce::Identifier kPresetIndexProp { "presetIndex" };
const juce::Identifier kSfzFilePathProp { "sfzFilePath" };
const juce::Identifier kSfzNoteOffsetProp { "sfzNoteOffset" };
const juce::Identifier kSfzGainDbProp { "sfzGainDb" };

/** The patch level range in dB. A gain of exactly 0 dB is linear 1, so it changes no sample. */
float sfzGainLinearFor(float gainDb) noexcept
{
    const float clamped = std::clamp(std::isfinite(gainDb) ? gainDb : 0.0f, -48.0f, 12.0f);
    return clamped == 0.0f ? 1.0f : juce::Decibels::decibelsToGain(clamped);
}
const juce::Identifier kSfzMissingProp { "sfzMissing" };
const juce::Identifier kSampleBankKindProp { "sampleBankKind" };
const juce::Identifier kSf2PresetIndexProp { "sf2PresetIndex" };

const juce::Identifier kCutoffProp { "cutoffHz" };
const juce::Identifier kResonanceProp { "resonance" };
const juce::Identifier kFilterTypeProp { "filterType" };
const juce::Identifier kFilterEnvProp { "filterEnv" };
const juce::Identifier kBrightnessProp { "brightness" };
const juce::Identifier kDriveProp { "drive" };
const juce::Identifier kWidthProp { "width" };
const juce::Identifier kLfoRateProp { "lfoRateHz" };
const juce::Identifier kLfoDepthProp { "lfoDepth" };
const juce::Identifier kLfoTargetProp { "lfoTarget" };
const juce::Identifier kEnvAttackProp { "envAttack" };
const juce::Identifier kEnvDecayProp { "envDecay" };
const juce::Identifier kEnvSustainProp { "envSustain" };
const juce::Identifier kEnvReleaseProp { "envRelease" };
const juce::Identifier kLayerBModeProp { "layerBMode" };
const juce::Identifier kLayerBMixProp { "layerBMix" };
const juce::Identifier kLayerBOctaveProp { "layerBOctave" };
const juce::Identifier kSpaceMixProp { "spaceMix" };
const juce::Identifier kMorphXProp { "morphX" };
const juce::Identifier kMorphYProp { "morphY" };

float polyBlep(double t, double dt) noexcept;

float renderLayerBOsc(double phase, double inc, int mode, float noiseSample) noexcept
{
    switch (mode) {
        case 1: return static_cast<float>(std::sin(phase * 6.28318530717958647692));
        case 2: return 1.0f - 4.0f * std::abs(static_cast<float>(phase) - 0.5f);
        case 3: return static_cast<float>(2.0 * phase - 1.0) - polyBlep(phase, inc);
        case 4: {
            float sq = (phase < 0.5) ? 1.0f : -1.0f;
            sq += polyBlep(phase, inc);
            sq -= polyBlep(std::fmod(phase + 0.5, 1.0), inc);
            return sq;
        }
        case 5: return static_cast<float>(std::sin(phase * 6.28318530717958647692)) * 0.75f
                       + ((phase < 0.5) ? 0.25f : -0.25f);
        case 6: return noiseSample * 0.65f;
        default: return 0.0f;
    }
}

constexpr double kTwoPi = 6.28318530717958647692;
constexpr float kPiFloat = 3.14159265358979323846f;
/** Steal, choke and All-Choke fades (dsp-spec 4): 5 ms, on the smoothstep curve. */
constexpr double kChokeFadeSec = 0.005;
/** Sample decode budget: 24 seconds at the reader's own sample rate. */
constexpr double kMaxSfzSampleSeconds = 24.0;

/** Counts every real bank decode, so the cache tests can prove a reload was skipped. */
std::atomic<std::uint64_t> bankDecodeCount { 0 };

/** Test record of SFZ sample-region checks: how many parsed and whether the last ran on the message thread. */
std::atomic<std::uint64_t> sfzHasSamplesScanCount { 0 };
std::atomic<bool> sfzHasSamplesLastScanOnMessageThread { false };

/** Test hook: how long the loader thread waits before a claimed decode (see setLoadDelayForTest). */
std::atomic<int> loadDelayMsForTest { 0 };

/** Test hook: keep SFZ samples as float even when the file is 16-bit PCM (see setForceFloatSfzSamplesForTest). */
std::atomic<bool> forceFloatSfzSamplesForTest { false };

enum DrumType : int {
    kDrumKick = 0,
    kDrumSnare = 1,
    kDrumClap = 2,
    kDrumClosedHat = 3,
    kDrumOpenHat = 4,
    kDrumCrash = 5,
    kDrumRim = 6,
    kDrumLowTom = 7,
    kDrumMidTom = 8,
    kDrumHighTom = 9,
    kDrumRide = 10,
    kDrumTambourine = 11,
    kDrumShaker = 12,
    kDrumChina = 13,
    kDrumCowbell = 14
};

int mapMidiNoteToDrumType(int note) noexcept
{
    switch (note) {
        case 35:
        case 36: return kDrumKick;
        case 37: return kDrumRim;
        case 38:
        case 40: return kDrumSnare;
        case 39: return kDrumClap;
        case 41:
        case 43: return kDrumLowTom;
        case 42:
        case 44: return kDrumClosedHat;
        case 45:
        case 47: return kDrumMidTom;
        case 46: return kDrumOpenHat;
        case 48:
        case 50: return kDrumHighTom;
        case 49:
        case 57: return kDrumCrash;
        case 51:
        case 53:
        case 59: return kDrumRide;
        case 52:
        case 55: return kDrumChina;
        case 54: return kDrumTambourine;
        case 56: return kDrumCowbell;
        case 70:
        case 82: return kDrumShaker;
        default: return kDrumMidTom;
    }
}

double midiNoteToHz(double midiNote) noexcept
{
    tests::countPowCall();
    return 440.0 * std::pow(2.0, (midiNote - 69.0) / 12.0);
}

float expDecayCoeff(double timeSeconds, double sampleRate) noexcept
{
    const double safeSr = std::max(8000.0, sampleRate);
    const double safeTime = std::max(0.001, timeSeconds);
    // Decays to ~e^-6.9 (~0.001) over safeTime seconds
    return static_cast<float>(std::exp(-6.907755278982137 / (safeTime * safeSr)));
}

/** Per-sample factor that takes a envelope from 1 down to 1e-5 (the voice-end floor) in `seconds`. */
float decayCoeffToFloor(double seconds, double sampleRate) noexcept
{
    const double safeSr = std::max(8000.0, sampleRate);
    const double safeTime = std::max(0.001, seconds);
    return static_cast<float>(std::exp(-11.512925464970229 / (safeTime * safeSr)));
}

/** Per-sample factor that drops an envelope by `db` decibels over `seconds`. */
float decayCoeffForDb(double seconds, double sampleRate, double db) noexcept
{
    const double safeSr = std::max(8000.0, sampleRate);
    const double safeTime = std::max(0.001, seconds);
    return static_cast<float>(std::exp(-(db / 20.0 * 2.302585092994046) / (safeTime * safeSr)));
}

float polyBlep(double t, double dt) noexcept
{
    if (dt <= 0.0)
        return 0.0f;
    if (t < dt) {
        const double x = t / dt;
        return static_cast<float>(x + x - x * x - 1.0);
    }
    if (t > 1.0 - dt) {
        const double x = (t - 1.0) / dt;
        return static_cast<float>(x * x + x + x + 1.0);
    }
    return 0.0f;
}

/** Gain of an additive partial at freqHz: full below 0.40 fs, zero from 0.45 fs (dsp-spec 2), so a partial
    fades out before it can alias. */
float partialFadeGain(double freqHz, double sampleRate) noexcept
{
    return static_cast<float>(std::clamp((0.45 * sampleRate - freqHz) / (0.05 * sampleRate), 0.0, 1.0));
}

/** ln(cosh x) without overflow: |x| + log1p(exp(-2|x|)) - ln 2. Adapted from DSP for Vibecoders (github.com/georgi/dsp-for-vibecoders), MIT */
inline double lnCoshD(double x) noexcept
{
    const double ax = std::abs(x);
    // Below |x| = 0.01 the two ln 2 terms cancel to about u^2/2 and lose their digits, which ADAA1 would
    // divide by a tiny step (Neon 67 A). The Taylor series ln cosh x = x^2/2 - x^4/12 + x^6/45 is exact there.
    if (ax < 1.0e-2) {
        const double x2 = x * x;
        return x2 * (0.5 - x2 * (1.0 / 12.0 - x2 / 45.0));
    }
    return ax + std::log1p(std::exp(-2.0 * ax)) - 0.693147180559945309417;
}

/** ADAA1 step with cached endpoint antiderivatives: caller passes F(u0) and F(u1) so each
    sample evaluates lnCoshD once instead of twice. Adapted from DSP for Vibecoders
    (github.com/georgi/dsp-for-vibecoders), MIT */
inline double adaaTanhCached(double u0, double f0, double u1, double f1) noexcept
{
    const double du = u1 - u0;
    if (std::abs(du) < 1.0e-5) {
        tests::countTanhCall();
        return std::tanh(0.5 * (u0 + u1));
    }
    return (f1 - f0) / du;
}

float computePanLeft(float pan) noexcept
{
    const float clamped = std::clamp(pan, -1.0f, 1.0f);
    const float angle = (clamped + 1.0f) * (kPiFloat * 0.25f);
    return std::cos(angle);
}

float computePanRight(float pan) noexcept
{
    const float clamped = std::clamp(pan, -1.0f, 1.0f);
    const float angle = (clamped + 1.0f) * (kPiFloat * 0.25f);
    return std::sin(angle);
}

int parseSfzNoteToken(const juce::String& rawToken, int fallback)
{
    const auto tok = rawToken.trim().toLowerCase();
    if (tok.isEmpty())
        return fallback;

    bool allDigits = true;
    for (int i = 0; i < tok.length(); ++i) {
        const auto ch = tok[i];
        if (i == 0 && (ch == '-' || ch == '+'))
            continue;
        if (!juce::CharacterFunctions::isDigit(ch)) {
            allDigits = false;
            break;
        }
    }
    if (allDigits)
        return std::clamp(tok.getIntValue(), 0, 127);

    // Note name such as c4, f#1, bb3, c-1 (SFZ convention: c4 = 60, c-1 = 0)
    int semitone = -1;
    switch (tok[0]) {
        case 'c': semitone = 0; break;
        case 'd': semitone = 2; break;
        case 'e': semitone = 4; break;
        case 'f': semitone = 5; break;
        case 'g': semitone = 7; break;
        case 'a': semitone = 9; break;
        case 'b': semitone = 11; break;
        default: return fallback;
    }

    int idx = 1;
    if (idx < tok.length()) {
        if (tok[idx] == '#') {
            semitone += 1;
            ++idx;
        } else if (tok[idx] == 'b') {
            semitone -= 1;
            ++idx;
        }
    }

    if (idx >= tok.length())
        return fallback;

    const int octave = tok.substring(idx).getIntValue();
    return std::clamp((octave + 1) * 12 + semitone, 0, 127);
}

bool isValidOpcodeChar(juce::juce_wchar ch) noexcept
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')
           || (ch >= '0' && ch <= '9') || ch == '_';
}

/** Built-in velocity law for `v` in 0..1: `veltrack` is the share of the velocity response. At veltrack
    1 the gain is v squared, at 0 it is flat. At v = 1 the gain is 1 for any veltrack, so the top of the
    range keeps its level and the presets quieten below it. */
inline float velocityGain(float v, float veltrack) noexcept
{
    return 1.0f - veltrack * (1.0f - v * v);
}

/** The choke and steal fade curve (dsp-spec 4): fadeGain falls linearly from 1 to 0, and the output follows
    smoothstep t^2 (3 - 2t), whose slope is zero at both ends, so the fade has no slope corner to click. T5
    reads a full-scale tone choked this way at -71.7 dBFS through its 2 kHz high-pass (2026-12-08). */
inline float chokeFadeCurve(float fadeGain) noexcept
{
    const float t = std::clamp(fadeGain, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

/** SFZ *_curvecc shape of a controller value x in 0..1 (the default curves of the SFZ spec). */
float sfzCcCurveValue(int curve, float x) noexcept
{
    switch (curve) {
        case 1: return 2.0f * x - 1.0f;            // bipolar -1 to 1
        case 2: return 1.0f - x;                   // inverted 1 to 0
        case 3: return 1.0f - 2.0f * x;            // inverted bipolar 1 to -1
        case 4: return x * x;                      // concave
        case 5: return std::sqrt(x);               // square root
        case 6: return 1.0f - std::sqrt(1.0f - x); // 1 minus the square root of (1 - x)
        default: return x;                         // linear 0 to 1
    }
}

struct SfzOpcodeScope {
    int loKey = 0;
    int hiKey = 127;
    int pitchKeycenter = -1;
    int loVel = 0;
    int hiVel = 127;
    float volumeDb = 0.0f;
    float pan = 0.0f;
    float attackSec = 0.004f;
    float releaseSec = 0.28f;
    // K2: the envelope, tuning, offset, filter and polyphony opcodes (SFZ v1 defaults).
    float delaySec = 0.0f;
    float holdSec = 0.0f;
    float decaySec = 0.0f;
    float sustainPct = 100.0f;
    float tuneCents = 0.0f;
    int transpose = 0;
    int offsetFrames = 0;
    int filterType = -1;      // -1 not given; set to low pass when only a cutoff is given
    float cutoffHz = 0.0f;
    float resonanceDb = 0.0f;
    float filVeltrackCents = 0.0f;
    int notePolyphony = 0;
    float bendUpCents = -1.0f;
    bool loopContinuous = false;
    bool releaseTrigger = false;
    bool rtDead = false;
    int loopStartFrame = 0;
    int loopEndFrame = -1;
    juce::String sampleRelPath;
    int group = 0;
    int offBy = 0;
    bool offNormal = false;
    float loRand = 0.0f;
    float hiRand = 1.0f;
    int seqLength = 1;
    int seqPosition = 1;
    int swLow = -1;
    int swHigh = -1;
    int swLast = -1;
    int swDefault = -1;
    bool oneShot = false;
    float ampVeltrack = 100.0f;
    std::map<int, int> ampVeltrackCurveCc;
    /** `amplitude` (percent) and the ARIA `global_`, `master_`, `group_` volume (dB, summed) and
        amplitude (percent, multiplied) opcodes. */
    float amplitudePct = 100.0f;
    float ariaVolumeDb = 0.0f;
    float ariaAmplitudeScale = 1.0f;
    /** `amp_velcurve_N` points (velocity N to gain 0 to 1) and the velocity crossfades. */
    std::map<int, float> velCurvePoints;
    int xfInLo = 0;
    int xfInHi = 0;
    int xfOutLo = 127;
    int xfOutHi = 127;
    bool xfPower = false;
    std::map<int, std::pair<int, int>> ccRanges;
    std::map<int, float> volumeOnCc;
    std::map<int, int> volumeCurveCc;
    std::map<int, float> panOnCc;
    std::map<int, int> panCurveCc;
    std::map<int, float> amplitudeOnCc;
    std::map<int, int> amplitudeCurveCc;
    std::map<int, float> ampVeltrackOnCc;
    std::map<int, float> releaseOnCc;
    std::map<int, float> tuneOnCc;
    /** `cutoff_onccN` / `cutoff_ccN`: cents per full CC. These no longer bypass the filter (dsp-spec 4). */
    std::map<int, float> cutoffOnCc;
    // K2: the region moves its cutoff by CC, var, envelope, LFO or keytrack, which the player
    // cannot follow. Its filter is then bypassed: a static cutoff alone would be wrong (Black
    // And Blue sets cutoff=250 and opens it to about 9 kHz through var02_oncc90).
    bool filterModulated = false;
};

/** Control section values that belong to the whole bank rather than to one region. */
struct SfzControlState {
    juce::String defaultPath;
    std::array<std::uint8_t, 128> ccInit {};
    int swDefault = -1;
    /** `note_offset` (semitones, -127 to 127) and `octave_offset` (octaves, -10 to 10) of the bank (N6d). */
    int noteOffset = 0;
    int octaveOffset = 0;
};

/** Matches `prefix` followed by a controller or index number, such as "locc" + "64". */
bool parseNumberedOpcode(const juce::String& key, const char* prefix, int& number)
{
    const juce::String head(prefix);
    if (!key.startsWith(head))
        return false;

    const auto digits = key.substring(head.length());
    if (digits.isEmpty())
        return false;

    for (int i = 0; i < digits.length(); ++i) {
        if (!juce::CharacterFunctions::isDigit(digits[i]))
            return false;
    }

    number = std::clamp(digits.getIntValue(), 0, 127);
    return true;
}

void applyOpcodeToScope(SfzOpcodeScope& scope,
                        SfzControlState& control,
                        bool inControlSection,
                        const juce::String& keyLower,
                        const juce::String& valueTrimmed)
{
    int number = 0;

    if (inControlSection) {
        if (keyLower == "default_path") {
            control.defaultPath = valueTrimmed;
        } else if (keyLower == "sw_default") {
            control.swDefault = parseSfzNoteToken(valueTrimmed, -1);
        } else if (keyLower == "note_offset") {
            control.noteOffset = std::clamp(valueTrimmed.getIntValue(), -127, 127);
        } else if (keyLower == "octave_offset") {
            control.octaveOffset = std::clamp(valueTrimmed.getIntValue(), -10, 10);
        } else if (parseNumberedOpcode(keyLower, "set_cc", number)) {
            control.ccInit[static_cast<std::size_t>(number)]
                = static_cast<std::uint8_t>(std::clamp(valueTrimmed.getIntValue(), 0, 127));
        } else if (parseNumberedOpcode(keyLower, "set_hdcc", number)) {
            control.ccInit[static_cast<std::size_t>(number)]
                = static_cast<std::uint8_t>(std::clamp(
                    static_cast<int>(std::lround(valueTrimmed.getFloatValue() * 127.0f)), 0, 127));
        }
        return;
    }

    if (keyLower == "sample") {
        scope.sampleRelPath = valueTrimmed;
    } else if (keyLower == "key") {
        const int note = parseSfzNoteToken(valueTrimmed, 60);
        scope.loKey = note;
        scope.hiKey = note;
        scope.pitchKeycenter = note;
    } else if (keyLower == "lokey") {
        scope.loKey = parseSfzNoteToken(valueTrimmed, scope.loKey);
    } else if (keyLower == "hikey") {
        scope.hiKey = parseSfzNoteToken(valueTrimmed, scope.hiKey);
    } else if (keyLower == "pitch_keycenter") {
        scope.pitchKeycenter = parseSfzNoteToken(valueTrimmed, 60);
    } else if (keyLower == "lovel") {
        scope.loVel = std::clamp(valueTrimmed.getIntValue(), 0, 127);
    } else if (keyLower == "hivel") {
        scope.hiVel = std::clamp(valueTrimmed.getIntValue(), 0, 127);
    } else if (keyLower == "volume") {
        scope.volumeDb = std::clamp(valueTrimmed.getFloatValue(), -60.0f, 18.0f);
    } else if (keyLower == "pan") {
        scope.pan = std::clamp(valueTrimmed.getFloatValue() * 0.01f, -1.0f, 1.0f);
    } else if (keyLower == "ampeg_attack") {
        scope.attackSec = std::clamp(valueTrimmed.getFloatValue(), 0.001f, 5.0f);
    } else if (keyLower == "ampeg_release") {
        scope.releaseSec = std::clamp(valueTrimmed.getFloatValue(), 0.005f, 10.0f);
    } else if (keyLower == "ampeg_delay") {
        scope.delaySec = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 10.0f);
    } else if (keyLower == "ampeg_hold") {
        scope.holdSec = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 10.0f);
    } else if (keyLower == "ampeg_decay") {
        scope.decaySec = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 20.0f);
    } else if (keyLower == "ampeg_sustain") {
        scope.sustainPct = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 100.0f);
    } else if (keyLower == "tune" || keyLower == "pitch") {
        scope.tuneCents = std::clamp(valueTrimmed.getFloatValue(), -2400.0f, 2400.0f);
    } else if (keyLower == "transpose") {
        scope.transpose = std::clamp(valueTrimmed.getIntValue(), -127, 127);
    } else if (keyLower == "offset") {
        scope.offsetFrames = std::max(0, valueTrimmed.getIntValue());
    } else if (keyLower == "fil_type" || keyLower == "filtype") {
        const auto t = valueTrimmed.toLowerCase();
        scope.filterType = t.startsWith("hpf") ? 2 : (t.startsWith("bpf") ? 3 : (t.startsWith("lpf") ? 1 : 0));
    } else if (keyLower == "cutoff") {
        scope.cutoffHz = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 22000.0f);
    } else if (keyLower == "resonance") {
        scope.resonanceDb = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 40.0f);
    } else if (keyLower == "fil_veltrack") {
        scope.filVeltrackCents = std::clamp(valueTrimmed.getFloatValue(), -9600.0f, 9600.0f);
    } else if (keyLower == "note_polyphony") {
        scope.notePolyphony = std::clamp(valueTrimmed.getIntValue(), 0, 64);
    } else if (keyLower == "bend_up") {
        scope.bendUpCents = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 9600.0f);
    } else if (keyLower == "loop_mode") {
        const auto lm = valueTrimmed.toLowerCase();
        scope.loopContinuous = (lm == "loop_continuous" || lm == "loop_sustain");
        scope.oneShot = (lm == "one_shot");
    } else if (keyLower == "loop_start") {
        scope.loopStartFrame = std::max(0, valueTrimmed.getIntValue());
    } else if (keyLower == "loop_end") {
        scope.loopEndFrame = std::max(-1, valueTrimmed.getIntValue());
    } else if (keyLower == "trigger") {
        const auto trig = valueTrimmed.toLowerCase();
        scope.releaseTrigger = (trig == "release" || trig == "release_key");
    } else if (keyLower == "rt_dead") {
        const auto rd = valueTrimmed.toLowerCase();
        scope.rtDead = (rd == "on" || rd == "1" || rd == "true");
    } else if (keyLower == "group") {
        scope.group = std::max(0, valueTrimmed.getIntValue());
    } else if (keyLower == "off_by" || keyLower == "offby") {
        scope.offBy = std::max(0, valueTrimmed.getIntValue());
    } else if (keyLower == "off_mode") {
        scope.offNormal = valueTrimmed.toLowerCase() == "normal";
    } else if (keyLower == "lorand") {
        scope.loRand = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 1.0f);
    } else if (keyLower == "hirand") {
        scope.hiRand = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 1.0f);
    } else if (keyLower == "seq_length") {
        scope.seqLength = std::max(1, valueTrimmed.getIntValue());
    } else if (keyLower == "seq_position") {
        scope.seqPosition = std::max(1, valueTrimmed.getIntValue());
    } else if (keyLower == "sw_lokey") {
        scope.swLow = parseSfzNoteToken(valueTrimmed, -1);
    } else if (keyLower == "sw_hikey") {
        scope.swHigh = parseSfzNoteToken(valueTrimmed, -1);
    } else if (keyLower == "sw_last") {
        scope.swLast = parseSfzNoteToken(valueTrimmed, -1);
    } else if (keyLower == "sw_default") {
        scope.swDefault = parseSfzNoteToken(valueTrimmed, -1);
    } else if (keyLower == "amp_veltrack") {
        scope.ampVeltrack = std::clamp(valueTrimmed.getFloatValue(), -100.0f, 100.0f);
    } else if (parseNumberedOpcode(keyLower, "amp_veltrack_curvecc", number)) {
        scope.ampVeltrackCurveCc[number] = std::max(0, valueTrimmed.getIntValue());
    } else if (keyLower == "amplitude") {
        scope.amplitudePct = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 400.0f);
    } else if (keyLower == "global_volume" || keyLower == "master_volume" || keyLower == "group_volume") {
        scope.ariaVolumeDb += std::clamp(valueTrimmed.getFloatValue(), -144.0f, 24.0f);
    } else if (keyLower == "global_amplitude" || keyLower == "master_amplitude"
               || keyLower == "group_amplitude") {
        scope.ariaAmplitudeScale *= std::clamp(valueTrimmed.getFloatValue(), 0.0f, 400.0f) * 0.01f;
    } else if (parseNumberedOpcode(keyLower, "amp_velcurve_", number)) {
        scope.velCurvePoints[number] = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 1.0f);
    } else if (keyLower == "xfin_lovel") {
        scope.xfInLo = std::clamp(valueTrimmed.getIntValue(), 0, 127);
    } else if (keyLower == "xfin_hivel") {
        scope.xfInHi = std::clamp(valueTrimmed.getIntValue(), 0, 127);
    } else if (keyLower == "xfout_lovel") {
        scope.xfOutLo = std::clamp(valueTrimmed.getIntValue(), 0, 127);
    } else if (keyLower == "xfout_hivel") {
        scope.xfOutHi = std::clamp(valueTrimmed.getIntValue(), 0, 127);
    } else if (keyLower == "xf_velcurve") {
        scope.xfPower = valueTrimmed.toLowerCase() == "power";
    } else if (parseNumberedOpcode(keyLower, "locc", number)) {
        scope.ccRanges.try_emplace(number, std::pair<int, int>(0, 127)).first->second.first
            = std::clamp(valueTrimmed.getIntValue(), 0, 127);
    } else if (parseNumberedOpcode(keyLower, "hicc", number)) {
        scope.ccRanges.try_emplace(number, std::pair<int, int>(0, 127)).first->second.second
            = std::clamp(valueTrimmed.getIntValue(), 0, 127);
    } else if (parseNumberedOpcode(keyLower, "volume_oncc", number)) {
        scope.volumeOnCc[number] = std::clamp(valueTrimmed.getFloatValue(), -144.0f, 144.0f);
    } else if (parseNumberedOpcode(keyLower, "volume_curvecc", number)) {
        scope.volumeCurveCc[number] = std::max(0, valueTrimmed.getIntValue());
    } else if (parseNumberedOpcode(keyLower, "pan_oncc", number)) {
        scope.panOnCc[number] = std::clamp(valueTrimmed.getFloatValue(), -100.0f, 100.0f);
    } else if (parseNumberedOpcode(keyLower, "pan_curvecc", number)) {
        scope.panCurveCc[number] = std::max(0, valueTrimmed.getIntValue());
    } else if (parseNumberedOpcode(keyLower, "amplitude_oncc", number)) {
        scope.amplitudeOnCc[number] = std::clamp(valueTrimmed.getFloatValue(), 0.0f, 200.0f);
    } else if (parseNumberedOpcode(keyLower, "amplitude_curvecc", number)) {
        scope.amplitudeCurveCc[number] = std::max(0, valueTrimmed.getIntValue());
    } else if (parseNumberedOpcode(keyLower, "amp_veltrack_oncc", number)) {
        scope.ampVeltrackOnCc[number] = std::clamp(valueTrimmed.getFloatValue(), -100.0f, 100.0f);
    } else if (parseNumberedOpcode(keyLower, "ampeg_release_oncc", number)
               || parseNumberedOpcode(keyLower, "ampeg_releasecc", number)) {
        scope.releaseOnCc[number] = std::clamp(valueTrimmed.getFloatValue(), -10.0f, 20.0f);
    } else if (parseNumberedOpcode(keyLower, "tune_oncc", number)
               || parseNumberedOpcode(keyLower, "pitch_oncc", number)) {
        scope.tuneOnCc[number] = std::clamp(valueTrimmed.getFloatValue(), -9600.0f, 9600.0f);
    } else if (parseNumberedOpcode(keyLower, "cutoff_oncc", number)
               || parseNumberedOpcode(keyLower, "cutoff_cc", number)) {
        // Plain cutoff CC modulation is applied at note on, so it does not bypass the region's filter.
        scope.cutoffOnCc[number] = std::clamp(valueTrimmed.getFloatValue(), -9600.0f, 9600.0f);
    } else if ((keyLower.contains("cutoff") && keyLower != "cutoff") || keyLower.startsWith("fileg_")
               || keyLower == "fil_keytrack" || keyLower.startsWith("fil2_") || keyLower == "fil_random") {
        scope.filterModulated = true;
    }
}

/** The `opcode=value` pairs of one section, in order. A value lasts until the next opcode: file names have spaces. */
std::vector<std::pair<juce::String, juce::String>> readSfzOpcodes(const juce::String& text)
{
    // In bytes: a juce::String counts its characters from the start each time one is asked for.
    const std::string_view chars(text.toRawUTF8(), text.getNumBytesAsUTF8());
    const auto part = [&chars](std::size_t from, std::size_t to) {
        return juce::String::fromUTF8(chars.data() + from, static_cast<int>(to - from));
    };
    const auto at = [&chars](std::size_t i) { return static_cast<juce::juce_wchar>(static_cast<unsigned char>(chars[i])); };

    std::vector<std::pair<juce::String, juce::String>> opcodes;
    std::size_t valueStart = 0;
    for (std::size_t i = 0; i < chars.size(); ++i) {
        if (chars[i] != '=')
            continue;
        auto start = i;
        while (start > 0 && isValidOpcodeChar(at(start - 1)))
            --start;
        // Must be at start of string or preceded by whitespace
        if (start == i || (start > 0 && ! juce::CharacterFunctions::isWhitespace(at(start - 1))))
            continue;
        if (! opcodes.empty())
            opcodes.back().second = part(valueStart, start).trim();
        opcodes.emplace_back(part(start, i).toLowerCase(), juce::String());
        valueStart = i + 1;
    }
    if (! opcodes.empty())
        opcodes.back().second = part(valueStart, chars.size()).trim();
    return opcodes;
}

void parseOpcodesFromText(const juce::String& text,
                          SfzOpcodeScope& scope,
                          SfzControlState& control,
                          bool inControlSection)
{
    for (const auto& [opcode, value] : readSfzOpcodes(text))
        applyOpcodeToScope(scope, control, inControlSection, opcode, value);
}

struct ScopedAudioFlight {
    std::atomic<int>& counter;
    explicit ScopedAudioFlight(std::atomic<int>& c) noexcept : counter(c)
    {
        counter.fetch_add(1, std::memory_order_seq_cst);
    }
    ~ScopedAudioFlight() noexcept
    {
        counter.fetch_sub(1, std::memory_order_seq_cst);
    }
};

} // namespace

//==============================================================================
std::shared_ptr<const SfzVelocityTables> sfzDefaultVelocityTables()
{
    static const std::shared_ptr<const SfzVelocityTables> defaults = [] {
        auto tables = std::make_shared<SfzVelocityTables>();
        for (int i = 0; i < 128; ++i) {
            const float v = static_cast<float>(i) * (1.0f / 127.0f);
            tables->curve[static_cast<std::size_t>(i)] = v * v;
            tables->fade[static_cast<std::size_t>(i)] = 1.0f;
        }
        return std::shared_ptr<const SfzVelocityTables>(std::move(tables));
    }();
    return defaults;
}

//==============================================================================
const char* StarterInstrumentPlugin::xmlTypeName = "kantusStarterInstrument";

juce::ValueTree StarterInstrumentPlugin::create()
{
    juce::ValueTree v(te::IDs::PLUGIN);
    v.setProperty(te::IDs::type, xmlTypeName, nullptr);
    return v;
}

//==============================================================================
void StarterInstrumentPlugin::TptSvf::process(float input,
                                              float cutoffHz,
                                              float q,
                                              float sr,
                                              float& outLow,
                                              float& outBand,
                                              float& outHigh) noexcept
{
    if (bypass) {
        outLow = input;
        outBand = 0.0f;
        outHigh = 0.0f;
        return;
    }

    const float safeSr = std::max(8000.0f, sr);
    const float safeCutoff = std::clamp(cutoffHz, 25.0f, safeSr * 0.40f);
    const float safeQ = std::clamp(q, 0.35f, 8.0f);

    if (!coefficientsValid
        || safeCutoff != cachedCutoff
        || safeQ != cachedQ
        || safeSr != cachedSr) {
        tests::countTanCall();
        const float g = std::tan(kPiFloat * (safeCutoff / safeSr));
        const float k = 1.0f / safeQ;
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        cachedK = k;
        cachedA1 = a1;
        cachedA2 = a2;
        cachedA3 = a3;
        cachedCutoff = safeCutoff;
        cachedQ = safeQ;
        cachedSr = safeSr;
        coefficientsValid = true;
    }

    const float k = cachedK;
    const float a1 = cachedA1;
    const float a2 = cachedA2;
    const float a3 = cachedA3;

    const float v3 = input - ic2eq;
    const float v1 = a1 * ic1eq + a2 * v3;
    const float v2 = ic2eq + a2 * ic1eq + a3 * v3;

    ic1eq = 2.0f * v1 - ic1eq;
    ic2eq = 2.0f * v2 - ic2eq;

    if (!std::isfinite(ic1eq))
        ic1eq = 0.0f;
    if (!std::isfinite(ic2eq))
        ic2eq = 0.0f;

    outLow = v2;
    outBand = v1;
    outHigh = input - k * v1 - v2;
}

void StarterInstrumentPlugin::TptSvf::processStereo(TptSvf& left,
                                                    TptSvf& right,
                                                    float inL,
                                                    float inR,
                                                    float cutoffHz,
                                                    float q,
                                                    float sr,
                                                    float& outLowL,
                                                    float& outBandL,
                                                    float& outHighL,
                                                    float& outLowR,
                                                    float& outBandR,
                                                    float& outHighR) noexcept
{
    if (left.bypass && right.bypass) {
        outLowL = inL;
        outBandL = 0.0f;
        outHighL = 0.0f;
        outLowR = inR;
        outBandR = 0.0f;
        outHighR = 0.0f;
        return;
    }

    const float safeSr = std::max(8000.0f, sr);
    const float safeCutoff = std::clamp(cutoffHz, 25.0f, safeSr * 0.40f);
    const float safeQ = std::clamp(q, 0.35f, 8.0f);

    if (! left.coefficientsValid
        || safeCutoff != left.cachedCutoff
        || safeQ != left.cachedQ
        || safeSr != left.cachedSr) {
        tests::countTanCall();
        const float g = std::tan(kPiFloat * (safeCutoff / safeSr));
        const float k = 1.0f / safeQ;
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;
        left.cachedK = right.cachedK = k;
        left.cachedA1 = right.cachedA1 = a1;
        left.cachedA2 = right.cachedA2 = a2;
        left.cachedA3 = right.cachedA3 = a3;
        left.cachedCutoff = right.cachedCutoff = safeCutoff;
        left.cachedQ = right.cachedQ = safeQ;
        left.cachedSr = right.cachedSr = safeSr;
        left.coefficientsValid = right.coefficientsValid = true;
    }

    const float k = left.cachedK;
    const float a1 = left.cachedA1;
    const float a2 = left.cachedA2;
    const float a3 = left.cachedA3;

    if (left.bypass) {
        outLowL = inL;
        outBandL = 0.0f;
        outHighL = 0.0f;
    } else {
        const float v3 = inL - left.ic2eq;
        const float v1 = a1 * left.ic1eq + a2 * v3;
        const float v2 = left.ic2eq + a2 * left.ic1eq + a3 * v3;
        left.ic1eq = 2.0f * v1 - left.ic1eq;
        left.ic2eq = 2.0f * v2 - left.ic2eq;
        if (! std::isfinite(left.ic1eq)) left.ic1eq = 0.0f;
        if (! std::isfinite(left.ic2eq)) left.ic2eq = 0.0f;
        outLowL = v2;
        outBandL = v1;
        outHighL = inL - k * v1 - v2;
    }

    if (right.bypass) {
        outLowR = inR;
        outBandR = 0.0f;
        outHighR = 0.0f;
    } else {
        const float v3 = inR - right.ic2eq;
        const float v1 = a1 * right.ic1eq + a2 * v3;
        const float v2 = right.ic2eq + a2 * right.ic1eq + a3 * v3;
        right.ic1eq = 2.0f * v1 - right.ic1eq;
        right.ic2eq = 2.0f * v2 - right.ic2eq;
        if (! std::isfinite(right.ic1eq)) right.ic1eq = 0.0f;
        if (! std::isfinite(right.ic2eq)) right.ic2eq = 0.0f;
        outLowR = v2;
        outBandR = v1;
        outHighR = inR - k * v1 - v2;
    }
}

void StarterInstrumentPlugin::Voice::clear() noexcept
{
    active = false;
    coreTest = false;
    filterL.bypass = false;
    filterR.bypass = false;
    sustainedByPedal = false;
    oneShot = false;
    spare = false;
    fading = false;
    fadeGain = 1.0f;
    fadeStep = 0.0f;
    envStage = EnvStage::idle;
    velocity = 0.0f;
    phase1 = 0.0;
    phase2 = 0.0;
    phase3 = 0.0;
    phase4 = 0.0;
    phase5 = 0.0;
    phase6 = 0.0;
    samplePos = 0.0;
    sampleLooped = false;
    elapsedSeconds = 0.0;
    baseHz = 440.0;
    baseHzB = 440.0;
    baseHzBOctave = std::numeric_limits<int>::min();
    phaseB = 0.0;
    sfzRateBase = 1.0;
    envLevel = 0.0f;
    filterEnv = 0.0f;
    sfzRegionIndex = -1;
    envDelaySamples = 0;
    envHoldSamples = 0;
    sfzFilterType = 0;
    satPrevInput = 0.0;
    satPrevF = 0.0;
    satValid = false;
    filterL.reset();
    filterR.reset();
}

float StarterInstrumentPlugin::Voice::nextNoise() noexcept
{
    if (coreTest)
        return 0.0f;
    std::uint32_t x = rngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState = (x != 0u) ? x : 0x9e3779b9u;
    // Map upper 24 bits to [-1.0, +1.0]
    const float normalized = static_cast<float>(rngState >> 8) * (1.0f / 8388608.0f) - 1.0f;
    return normalized;
}

//==============================================================================
StarterInstrumentPlugin::StarterInstrumentPlugin(te::PluginCreationInfo info)
    : te::Plugin(info)
{
    auto* um = getUndoManager();
    presetIndexValue.referTo(state, kPresetIndexProp, um, 0);
    sfzPathValue.referTo(state, kSfzFilePathProp, um, juce::String {});
    sfzNoteOffsetValue.referTo(state, kSfzNoteOffsetProp, um, 0);
    sfzNoteOffsetSemitones.store(std::clamp(sfzNoteOffsetValue.get(), -127, 127), std::memory_order_release);
    sfzGainDbValue.referTo(state, kSfzGainDbProp, um, 0.0f);
    sfzGainLinear.store(sfzGainLinearFor(sfzGainDbValue.get()), std::memory_order_release);

    juce::NormalisableRange<float> cutoffRange { 20.0f, 20000.0f, 0.1f };
    cutoffRange.setSkewForCentre(1500.0f);
    cutoffValue.referTo(state, kCutoffProp, um, 18000.0f);
    cutoffParam = addParam("cutoffHz", "Filter Cutoff", cutoffRange,
                           [](float v) { return v >= 1000.0f ? juce::String(v / 1000.0f, 2) + " kHz" : juce::String(juce::roundToInt(v)) + " Hz"; },
                           [](const juce::String& s) { return std::clamp(s.getFloatValue(), 20.0f, 20000.0f); });
    cutoffParam->attachToCurrentValue(cutoffValue);

    resonanceValue.referTo(state, kResonanceProp, um, 0.0f);
    resonanceParam = addParam("resonance", "Resonance", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                              [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                              [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    resonanceParam->attachToCurrentValue(resonanceValue);

    filterTypeValue.referTo(state, kFilterTypeProp, um, 0.0f);
    filterTypeParam = addParam("filterType", "Filter Type", juce::NormalisableRange<float> { 0.0f, 2.0f, 1.0f },
                               [](float v) { return getFilterTypeNames()[juce::jlimit(0, 2, juce::roundToInt(v))]; },
                               [](const juce::String& s) { return static_cast<float>(std::max(0, getFilterTypeNames().indexOf(s.trim(), true))); });
    filterTypeParam->attachToCurrentValue(filterTypeValue);

    filterEnvValue.referTo(state, kFilterEnvProp, um, 0.0f);
    filterEnvParam = addParam("filterEnv", "Filter Env", juce::NormalisableRange<float> { -100.0f, 100.0f, 0.1f },
                              [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                              [](const juce::String& s) { return std::clamp(s.getFloatValue(), -100.0f, 100.0f); });
    filterEnvParam->attachToCurrentValue(filterEnvValue);

    brightnessValue.referTo(state, kBrightnessProp, um, 0.0f);
    brightnessParam = addParam("brightness", "Brightness", juce::NormalisableRange<float> { -50.0f, 50.0f, 0.1f },
                               [](float v) { return (v > 0.0f ? "+" : "") + juce::String(juce::roundToInt(v)) + " %"; },
                               [](const juce::String& s) { return std::clamp(s.getFloatValue(), -50.0f, 50.0f); });
    brightnessParam->attachToCurrentValue(brightnessValue);

    driveValue.referTo(state, kDriveProp, um, 0.0f);
    driveParam = addParam("drive", "Drive", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                          [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                          [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    driveParam->attachToCurrentValue(driveValue);

    widthValue.referTo(state, kWidthProp, um, 100.0f);
    widthParam = addParam("width", "Stereo Width", juce::NormalisableRange<float> { 0.0f, 200.0f, 0.5f },
                          [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                          [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 200.0f); });
    widthParam->attachToCurrentValue(widthValue);

    juce::NormalisableRange<float> lfoRateRange { 0.1f, 16.0f, 0.01f };
    lfoRateRange.setSkewForCentre(2.5f);
    lfoRateValue.referTo(state, kLfoRateProp, um, 2.2f);
    lfoRateParam = addParam("lfoRateHz", "LFO Rate", lfoRateRange,
                            [](float v) { return juce::String(v, 2) + " Hz"; },
                            [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.1f, 16.0f); });
    lfoRateParam->attachToCurrentValue(lfoRateValue);

    lfoDepthValue.referTo(state, kLfoDepthProp, um, 0.0f);
    lfoDepthParam = addParam("lfoDepth", "LFO Depth", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                             [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                             [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    lfoDepthParam->attachToCurrentValue(lfoDepthValue);

    lfoTargetValue.referTo(state, kLfoTargetProp, um, 0.0f);
    lfoTargetParam = addParam("lfoTarget", "LFO Target", juce::NormalisableRange<float> { 0.0f, 2.0f, 1.0f },
                              [](float v) { return getLfoTargetNames()[juce::jlimit(0, 2, juce::roundToInt(v))]; },
                              [](const juce::String& s) { return static_cast<float>(std::max(0, getLfoTargetNames().indexOf(s.trim(), true))); });
    lfoTargetParam->attachToCurrentValue(lfoTargetValue);

    juce::NormalisableRange<float> envScaleRange { 0.1f, 4.0f, 0.01f };
    envScaleRange.setSkewForCentre(1.0f);
    envAttackValue.referTo(state, kEnvAttackProp, um, 1.0f);
    envAttackParam = addParam("envAttack", "Attack", envScaleRange,
                              [](float v) { return juce::String(v, 2) + " x"; },
                              [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.1f, 4.0f); });
    envAttackParam->attachToCurrentValue(envAttackValue);

    envDecayValue.referTo(state, kEnvDecayProp, um, 1.0f);
    envDecayParam = addParam("envDecay", "Decay", envScaleRange,
                             [](float v) { return juce::String(v, 2) + " x"; },
                             [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.1f, 4.0f); });
    envDecayParam->attachToCurrentValue(envDecayValue);

    envSustainValue.referTo(state, kEnvSustainProp, um, 1.0f);
    envSustainParam = addParam("envSustain", "Sustain", juce::NormalisableRange<float> { 0.0f, 2.0f, 0.01f },
                               [](float v) { return juce::String(juce::roundToInt(v * 100.0f)) + " %"; },
                               [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 2.0f); });
    envSustainParam->attachToCurrentValue(envSustainValue);

    envReleaseValue.referTo(state, kEnvReleaseProp, um, 1.0f);
    envReleaseParam = addParam("envRelease", "Release", envScaleRange,
                               [](float v) { return juce::String(v, 2) + " x"; },
                               [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.1f, 4.0f); });
    envReleaseParam->attachToCurrentValue(envReleaseValue);

    layerBModeValue.referTo(state, kLayerBModeProp, um, 0.0f);
    layerBModeParam = addParam("layerBMode", "Layer B Wave", juce::NormalisableRange<float> { 0.0f, 6.0f, 1.0f },
                               [](float v) { return getLayerBModeNames()[juce::jlimit(0, 6, juce::roundToInt(v))]; },
                               [](const juce::String& s) { return static_cast<float>(std::max(0, getLayerBModeNames().indexOf(s.trim(), true))); });
    layerBModeParam->attachToCurrentValue(layerBModeValue);

    layerBMixValue.referTo(state, kLayerBMixProp, um, 0.0f);
    layerBMixParam = addParam("layerBMix", "Layer B Mix", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                              [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                              [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    layerBMixParam->attachToCurrentValue(layerBMixValue);

    layerBOctaveValue.referTo(state, kLayerBOctaveProp, um, 0.0f);
    layerBOctaveParam = addParam("layerBOctave", "Layer B Octave", juce::NormalisableRange<float> { -2.0f, 2.0f, 1.0f },
                                 [](float v) { const int oct = juce::roundToInt(v); return (oct > 0 ? "+" : "") + juce::String(oct) + " oct"; },
                                 [](const juce::String& s) { return static_cast<float>(std::clamp(s.getIntValue(), -2, 2)); });
    layerBOctaveParam->attachToCurrentValue(layerBOctaveValue);

    spaceMixValue.referTo(state, kSpaceMixProp, um, 0.0f);
    spaceMixParam = addParam("spaceMix", "Space", juce::NormalisableRange<float> { 0.0f, 100.0f, 0.1f },
                             [](float v) { return juce::String(juce::roundToInt(v)) + " %"; },
                             [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 100.0f); });
    spaceMixParam->attachToCurrentValue(spaceMixValue);

    morphXValue.referTo(state, kMorphXProp, um, 0.0f);
    morphXParam = addParam("morphX", "Morph X", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.005f },
                           [](float v) { return juce::String(juce::roundToInt(v * 100.0f)) + " %"; },
                           [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 1.0f); });
    morphXParam->attachToCurrentValue(morphXValue);

    morphYValue.referTo(state, kMorphYProp, um, 0.0f);
    morphYParam = addParam("morphY", "Morph Y", juce::NormalisableRange<float> { 0.0f, 1.0f, 0.005f },
                           [](float v) { return juce::String(juce::roundToInt(v * 100.0f)) + " %"; },
                           [](const juce::String& s) { return std::clamp(s.getFloatValue(), 0.0f, 1.0f); });
    morphYParam->attachToCurrentValue(morphYValue);

    spaceBufL.fill(0.0f);
    spaceBufR.fill(0.0f);

    const int initialPreset = std::clamp(presetIndexValue.get(), 0, kNumBuiltInPresets - 1);
    activePreset.store(initialPreset, std::memory_order_release);
    lastAudioPreset = initialPreset;

    for (std::size_t i = 0; i < voices.size(); ++i) {
        voices[i].clear();
        voices[i].rngState = 0x13579bdfu ^ static_cast<std::uint32_t>((i + 1u) * 0x9e3779b9u);
    }

    const auto persistedSfz = sfzPathValue.get();
    if (persistedSfz.isNotEmpty()) {
        const juce::File bankFile(persistedSfz);
        const juce::String kind = state.getProperty(kSampleBankKindProp).toString();
        const bool isSf2 = kind == "sf2"
                           || (kind.isEmpty() && persistedSfz.endsWithIgnoreCase(".sf2"));
        if (bankFile.existsAsFile()) {
            const int presetIndex = static_cast<int>(state.getProperty(kSf2PresetIndexProp, 0));
            // Project open builds the instrument on the message thread; decode on
            // the loader thread so a large SFZ or SF2 never stalls the open.
            const bool started = isSf2 ? loadSf2FileAsync(bankFile, presetIndex)
                                       : loadSfzFileAsync(bankFile);
            if (! started) {
                if (isSf2)
                    loadSf2File(bankFile, presetIndex);
                else
                    loadSfzFile(bankFile);
            }
        } else {
            lastSfzError = "Missing SFZ file: " + bankFile.getFullPathName();
            sfzMissing = true;
            if (!static_cast<bool>(state.getProperty(kSfzMissingProp)))
                state.setProperty(kSfzMissingProp, true, nullptr);
        }
    }
}

StarterInstrumentPlugin::~StarterInstrumentPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);

    activeSfzBank.store(nullptr, std::memory_order_seq_cst);
    sfzActive.store(false, std::memory_order_seq_cst);
    // D-10: mark shared state dead without joining detached worker threads on the message thread.
    sfzAsyncState->requestId.fetch_add(1u, std::memory_order_acq_rel);
    sfzAsyncState->alive.store(false, std::memory_order_release);
    notifyListenersOfDeletion();

    std::lock_guard<std::mutex> lock(sfzManageMutex);
    ownedCurrentBank.reset();
    retiredBanks.clear();
}

//==============================================================================
void StarterInstrumentPlugin::setPreset(int presetIndex)
{
    const int clamped = std::clamp(presetIndex, 0, kNumBuiltInPresets - 1);
    sfzAsyncState->requestId.fetch_add(1u, std::memory_order_acq_rel);
    activePreset.store(clamped, std::memory_order_release);
    sfzActive.store(false, std::memory_order_release);

    if (presetIndexValue.get() != clamped)
        presetIndexValue = clamped;
    if (sfzPathValue.get().isNotEmpty())
        sfzPathValue = juce::String {};

    changed();
}

int StarterInstrumentPlugin::getPreset() const noexcept
{
    return std::clamp(activePreset.load(std::memory_order_acquire), 0, kNumBuiltInPresets - 1);
}

juce::StringArray StarterInstrumentPlugin::getPresetNames()
{
    return {
        "Warm Electric Piano",
        "Acoustic Keys",
        "Analog Synth Pad",
        "Studio Drum Kit",
        "Studio Electric Bass",
        "Wurlitzer Reed EP",
        "Drawbar Tonewheel Organ",
        "Funky Clavinet",
        "Warm Poly Saw Pad",
        "Juno Chorus Brass",
        "Sub Synth Bass",
        "Plucked Nylon Guitar",
        "Warm Ensemble Strings",
        "Acoustic Brass Section"
    };
}

juce::StringArray StarterInstrumentPlugin::getFilterTypeNames()
{
    return { "Low Pass", "Band Pass", "High Pass" };
}

juce::StringArray StarterInstrumentPlugin::getLfoTargetNames()
{
    return { "Filter", "Vibrato", "Tremolo" };
}

juce::StringArray StarterInstrumentPlugin::getLayerBModeNames()
{
    return { "Off", "Sine", "Triangle", "Saw", "Square", "Sub", "Noise" };
}

const std::array<StarterInstrumentPlugin::TransformCell, 8>& StarterInstrumentPlugin::getTransformCells() noexcept
{
    // Cell 0 ("Pure") has zero deltas so default (morphX=0, morphY=0) is 100% transparent.
    static constexpr std::array<TransformCell, 8> kCells {{
        { "Pure",          0.0f,  0.0f,   0.0f,  0.0f,   0.0f,  0.0f,  0.0f,  0.0f },
        { "Bright Air",    0.5f, 12.0f,  24.0f,  4.0f,  20.0f, 10.0f, 12.0f, 18.0f },
        { "Pluck Bite",   -1.2f, 22.0f,  15.0f, 16.0f,  10.0f,  0.0f, 18.0f,  8.0f },
        { "Lush Space",   -0.6f,  8.0f,  10.0f,  0.0f,  45.0f, 22.0f, 24.0f, 42.0f },
        { "Warm Tape",    -1.6f, 10.0f, -15.0f, 26.0f,  -8.0f,  8.0f,  8.0f, 14.0f },
        { "Detuned Grit", -0.8f, 28.0f,  18.0f, 42.0f,  25.0f, 18.0f, 35.0f, 12.0f },
        { "Glass Shimmer", 0.4f, 16.0f,  32.0f,  6.0f,  38.0f, 28.0f, 26.0f, 36.0f },
        { "Wide Sub",     -2.1f, 18.0f, -10.0f, 20.0f,  60.0f, 14.0f, 45.0f, 28.0f }
    }};
    return kCells;
}

void StarterInstrumentPlugin::setTransformPad(float x, float y)
{
    if (morphXParam != nullptr)
        morphXParam->setParameter(std::clamp(x, 0.0f, 1.0f), juce::sendNotificationSync);
    if (morphYParam != nullptr)
        morphYParam->setParameter(std::clamp(y, 0.0f, 1.0f), juce::sendNotificationSync);
}

void StarterInstrumentPlugin::resetSynthControls()
{
    auto setDefault = [](te::AutomatableParameter::Ptr& p, float v) {
        if (p != nullptr)
            p->setParameter(v, juce::sendNotificationSync);
    };
    setDefault(cutoffParam, 18000.0f);
    setDefault(resonanceParam, 0.0f);
    setDefault(filterTypeParam, 0.0f);
    setDefault(filterEnvParam, 0.0f);
    setDefault(brightnessParam, 0.0f);
    setDefault(driveParam, 0.0f);
    setDefault(widthParam, 100.0f);
    setDefault(lfoRateParam, 2.2f);
    setDefault(lfoDepthParam, 0.0f);
    setDefault(lfoTargetParam, 0.0f);
    setDefault(envAttackParam, 1.0f);
    setDefault(envDecayParam, 1.0f);
    setDefault(envSustainParam, 1.0f);
    setDefault(envReleaseParam, 1.0f);
    setDefault(layerBModeParam, 0.0f);
    setDefault(layerBMixParam, 0.0f);
    setDefault(layerBOctaveParam, 0.0f);
    setDefault(spaceMixParam, 0.0f);
    setDefault(morphXParam, 0.0f);
    setDefault(morphYParam, 0.0f);
}

void StarterInstrumentPlugin::triggerAuditionNote(int midiNote, float velocity, bool noteOn) noexcept
{
    const std::uint32_t w = auditionWrite.load(std::memory_order_relaxed);
    const std::uint32_t r = auditionRead.load(std::memory_order_acquire);
    if ((w - r) >= kAuditionQueueCap)
        return;
    auditionQueue[w % kAuditionQueueCap] = {
        std::clamp(midiNote, 0, 127),
        std::clamp(velocity, 0.01f, 1.0f),
        noteOn
    };
    auditionWrite.store(w + 1u, std::memory_order_release);
}

//==============================================================================
// SFZ preprocessing: #include and $macros
//
// The curated pianos ship SFZ v2 with ARIA macros and included region files.
// Expand includes against the main SFZ folder, collect #define values in order
// and substitute them before the section parser runs. Without this the piano
// files contain no <region> in the main file and decode as empty.
//==============================================================================

struct SfzMacroTable
{
    std::map<juce::String, juce::String> values;
};

juce::String expandSfzMacros (const juce::String& text, const SfzMacroTable& macros)
{
    if (macros.values.empty() || ! text.containsChar ('$'))
        return text;

    juce::String result = text;

    for (int pass = 0; pass < 8; ++pass)
    {
        // Only the names that are written here: a library has hundreds, and thousands of lines.
        std::vector<std::pair<juce::String, juce::String>> used;
        const std::string_view chars (result.toRawUTF8(), result.getNumBytesAsUTF8());

        for (auto dollar = chars.find ('$'); dollar != std::string_view::npos; dollar = chars.find ('$', dollar + 1))
        {
            auto end = dollar + 1;

            while (end < chars.size() && isValidOpcodeChar (static_cast<juce::juce_wchar> (static_cast<unsigned char> (chars[end]))))
                ++end;

            for (; end > dollar + 1; --end)
                if (const auto found = macros.values.find (juce::String::fromUTF8 (chars.data() + dollar + 1, static_cast<int> (end - dollar - 1)));
                    found != macros.values.end())
                    used.emplace_back ("$" + found->first, found->second);
        }

        if (used.empty())
            break;

        // Longest names first so $OFF01 is not clipped by a shorter prefix.
        std::sort (used.begin(), used.end(),
                   [] (const auto& a, const auto& b) { return a.first.length() > b.first.length(); });

        for (const auto& [token, value] : used)
            result = result.replace (token, value, false);
    }

    return result;
}

/** Consumes one #define on the line. `line` must start at the directive. */
bool consumeSfzDefine (juce::String& line, SfzMacroTable& macros)
{
    const int start = line.indexOfIgnoreCase ("#define");

    if (start < 0)
        return false;

    int pos = start + 7;

    while (pos < line.length() && (line[pos] == ' ' || line[pos] == '\t'))
        ++pos;

    if (pos >= line.length() || line[pos] != '$')
    {
        line = line.substring (0, start) + line.substring (start + 7);
        return false;
    }

    ++pos;
    const int nameStart = pos;

    while (pos < line.length())
    {
        const auto c = line[pos];
        const bool valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
                           || (c >= '0' && c <= '9') || c == '_';

        if (! valid)
            break;

        ++pos;
    }

    const auto name = line.substring (nameStart, pos);

    if (name.isEmpty())
    {
        line = line.substring (0, start) + line.substring (start + 7);
        return false;
    }

    int valueEnd = line.length();
    const auto rest = line.substring (pos);
    const int nextInclude = rest.indexOfIgnoreCase ("#include");
    const int nextDefine = rest.indexOfIgnoreCase ("#define");

    if (nextInclude >= 0)
        valueEnd = juce::jmin (valueEnd, pos + nextInclude);

    if (nextDefine >= 0)
        valueEnd = juce::jmin (valueEnd, pos + nextDefine);

    auto value = line.substring (pos, valueEnd).trim();
    const int comment = value.indexOf ("//");

    if (comment >= 0)
        value = value.substring (0, comment).trim();

    if (value.length() >= 2 && value.startsWithChar ('"') && value.endsWithChar ('"'))
        value = value.substring (1, value.length() - 1);

    macros.values[name] = expandSfzMacros (value, macros);
    line = line.substring (0, start) + line.substring (valueEnd);
    return true;
}

/** `out` grows to megabytes in the big libraries. A std::string knows its length, while a juce::String
    looks for its own end each time something is added. */
bool preprocessSfzFile (const juce::File& file,
                        const juce::File& root,
                        SfzMacroTable& macros,
                        juce::StringArray& includeStack,
                        int depth,
                        std::string& out,
                        juce::String& error,
                        const std::function<bool()>& shouldCancel)
{
    if (shouldCancel && shouldCancel())
    {
        error = "Cancelled";
        return false;
    }

    if (depth > 16)
    {
        error = "SFZ include depth exceeded at " + file.getFullPathName();
        return false;
    }

    const auto path = file.getFullPathName();

    if (includeStack.contains (path))
    {
        error = "SFZ include cycle at " + path;
        return false;
    }

    if (! file.existsAsFile())
    {
        error = "Missing SFZ include: " + path;
        return false;
    }

    const auto text = file.loadFileAsString();

    if (text.isEmpty())
        return true;

    const auto add = [&out] (const juce::String& more) { out.append (more.toRawUTF8(), more.getNumBytesAsUTF8()); };

    includeStack.add (path);

    struct StackPop
    {
        juce::StringArray& stack;
        juce::String value;
        ~StackPop() { stack.removeString (value); }
    } stackPop { includeStack, path };

    juce::StringArray lines;
    lines.addLines (text);

    for (auto line : lines)
    {
        if (shouldCancel && shouldCancel())
        {
            error = "Cancelled";
            return false;
        }

        const int comment = line.indexOf ("//");

        if (comment >= 0)
            line = line.substring (0, comment);

        int guard = 0;

        while (guard++ < 128)
        {
            const int definePos = line.indexOfIgnoreCase ("#define");
            const int includePos = line.indexOfIgnoreCase ("#include");
            int first = -1;
            bool isInclude = false;

            if (definePos >= 0 && includePos >= 0)
            {
                if (includePos < definePos)
                {
                    first = includePos;
                    isInclude = true;
                }
                else
                {
                    first = definePos;
                }
            }
            else if (definePos >= 0)
            {
                first = definePos;
            }
            else if (includePos >= 0)
            {
                first = includePos;
                isInclude = true;
            }

            if (first < 0)
            {
                add (expandSfzMacros (line, macros));
                break;
            }

            add (expandSfzMacros (line.substring (0, first), macros));

            if (isInclude)
            {
                const int quote1 = line.indexOfChar (first + 8, '"');
                const int quote2 = quote1 >= 0 ? line.indexOfChar (quote1 + 1, '"') : -1;

                if (quote1 < 0 || quote2 < 0)
                {
                    error = "Malformed SFZ include in " + path;
                    return false;
                }

                const auto includePath = expandSfzMacros (line.substring (quote1 + 1, quote2).trim(),
                                                          macros);

                if (includePath.isEmpty())
                {
                    error = "Empty SFZ include in " + path;
                    return false;
                }

                if (! preprocessSfzFile (root.getChildFile (includePath), root, macros,
                                         includeStack, depth + 1, out, error, shouldCancel))
                    return false;

                line = line.substring (quote2 + 1);
            }
            else
            {
                line = line.substring (first);
                consumeSfzDefine (line, macros);
            }
        }

        out += '\n';
    }

    return true;
}

/** One header of an SFZ file with the opcodes that follow it. */
struct SfzSection
{
    juce::String header, body;
};

/** Takes the comments out and cuts the text up at its <headers>, in one go from start to end. */
std::vector<SfzSection> splitSfzSections (const std::string& text)
{
    std::string cleaned;
    cleaned.reserve (text.size() + 16);

    for (std::size_t start = 0; start < text.size();)
    {
        const auto end = std::min (text.find_first_of ("\r\n", start), text.size());
        const auto line = std::string_view (text).substr (start, end - start);
        cleaned += line.substr (0, line.find ("//"));
        cleaned += '\n';
        start = end + (text.compare (end, 2, "\r\n") == 0 ? 2 : 1);
    }

    const auto part = [&cleaned] (std::size_t from, std::size_t to) {
        return juce::String::fromUTF8 (cleaned.data() + from, static_cast<int> (to - from));
    };

    std::vector<SfzSection> sections;

    for (auto open = cleaned.find ('<'); open != std::string::npos;)
    {
        const auto close = cleaned.find ('>', open + 1);

        if (close == std::string::npos)
            break;

        const auto next = cleaned.find ('<', close + 1);
        sections.push_back ({ part (open + 1, close).trim().toLowerCase(),
                              part (close + 1, std::min (next, cleaned.size())) });
        open = next;
    }

    return sections;
}

/** Velocity tables of one region. A region with no amp_velcurve_N and no crossfade keeps the shared
    default (velocity squared, unfaded). Otherwise the curve is linear between the given points, with
    (0, 0) and (127, 1) unless the file gives them, and the fade follows the xfin and xfout opcodes. */
std::shared_ptr<const SfzVelocityTables> buildSfzVelocityTables(const SfzOpcodeScope& rs)
{
    const bool crossfaded = rs.xfInLo != 0 || rs.xfInHi != 0 || rs.xfOutLo != 127 || rs.xfOutHi != 127;
    if (rs.velCurvePoints.empty() && !crossfaded)
        return sfzDefaultVelocityTables();

    auto tables = std::make_shared<SfzVelocityTables>();

    // Knots run from velocity 0 to 127 with strictly rising velocities.
    std::vector<std::pair<float, float>> knots;
    if (rs.velCurvePoints.count(0) == 0)
        knots.emplace_back(0.0f, 0.0f);
    for (const auto& [velocity, gain] : rs.velCurvePoints)
        knots.emplace_back(static_cast<float>(velocity), gain);
    if (rs.velCurvePoints.count(127) == 0)
        knots.emplace_back(127.0f, 1.0f);

    if (rs.velCurvePoints.empty()) {
        for (int i = 0; i < 128; ++i) {
            const float v = static_cast<float>(i) * (1.0f / 127.0f);
            tables->curve[static_cast<std::size_t>(i)] = v * v;
        }
    } else {
        for (int i = 0; i < 128; ++i) {
            float value = knots.back().second;
            for (std::size_t k = 0; k + 1 < knots.size(); ++k) {
                const auto [x0, y0] = knots[k];
                const auto [x1, y1] = knots[k + 1];
                if (static_cast<float>(i) <= x1) {
                    const float t = (static_cast<float>(i) - x0) / (x1 - x0);
                    value = y0 + t * (y1 - y0);
                    break;
                }
            }
            tables->curve[static_cast<std::size_t>(i)] = std::clamp(value, 0.0f, 1.0f);
        }
    }

    // Crossfades: the fade-in ramps 0 to 1 between xfin_lovel and xfin_hivel, the fade-out ramps
    // 1 to 0 between xfout_lovel and xfout_hivel. Gain is linear, power is the square root of that.
    for (int i = 0; i < 128; ++i) {
        float fadeIn = 1.0f;
        if (i >= rs.xfInHi) {
            fadeIn = 1.0f;
        } else if (i <= rs.xfInLo) {
            fadeIn = 0.0f;
        } else {
            const float t = static_cast<float>(i - rs.xfInLo) / static_cast<float>(rs.xfInHi - rs.xfInLo);
            fadeIn = rs.xfPower ? std::sqrt(t) : t;
        }

        float fadeOut = 1.0f;
        if (i <= rs.xfOutLo) {
            fadeOut = 1.0f;
        } else if (i >= rs.xfOutHi) {
            fadeOut = 0.0f;
        } else {
            const float t = static_cast<float>(rs.xfOutHi - i) / static_cast<float>(rs.xfOutHi - rs.xfOutLo);
            fadeOut = rs.xfPower ? std::sqrt(t) : t;
        }

        tables->fade[static_cast<std::size_t>(i)] = fadeIn * fadeOut;
    }

    return tables;
}

/** Some libraries give their names, such as where the samples are, in a bank file beside the folder with
    the sounds, for the player they were made for: <Define name="$sample_dir" value="../Samples"/>.
    Read as text, as these files are often no valid XML. */
static SfzMacroTable readBankDefines(const juce::File& sfzFile)
{
    SfzMacroTable macros;
    const auto folder = sfzFile.getParentDirectory();

    for (const auto& place : { folder.getParentDirectory(), folder })
        for (const auto& bank : place.findChildFiles(juce::File::findFiles, false, "*.bank.xml")) {
            const auto text = bank.loadFileAsString();
            for (int at = text.indexOf("<Define "); at >= 0; at = text.indexOf(at + 8, "<Define ")) {
                const auto define = text.substring(at, text.indexOfChar(at, '>') + 1);
                const auto valueOf = [&define](const char* name) {
                    return define.fromFirstOccurrenceOf(juce::String(name) + "=\"", false, false).upToFirstOccurrenceOf("\"", false, false);
                };
                if (const auto name = valueOf("name"); name.length() > 1 && name.startsWithChar('$'))
                    macros.values[name.substring(1)] = valueOf("value");
            }
        }

    return macros;
}

/** Path of a region's sample on disk, with the control section's default_path applied. */
static juce::String sfzNormalisedDefaultPath(const SfzControlState& control)
{
    if (control.defaultPath.isEmpty())
        return {};

    auto normDefault = control.defaultPath.replaceCharacter('\\', '/');
    if (!normDefault.endsWithChar('/'))
        normDefault += "/";
    return normDefault;
}

static juce::File sfzRegionSampleFile(const SfzOpcodeScope& rs,
                                      const juce::String& normDefault,
                                      const juce::File& baseDir)
{
    juce::String relPath = rs.sampleRelPath.replaceCharacter('\\', '/');
    if (normDefault.isNotEmpty())
        relPath = normDefault + relPath;
    return baseDir.getChildFile(relPath);
}

static juce::String sfzFileCacheKey(const juce::File& sfzFile)
{
    return sfzFile.getFullPathName() + "|" + juce::String(sfzFile.getSize()) + "|"
           + juce::String(sfzFile.getLastModificationTime().toMilliseconds());
}

static juce::CriticalSection& sfzHasSamplesCacheLock()
{
    static juce::CriticalSection lock;
    return lock;
}

static std::map<juce::String, bool>& sfzHasSamplesCacheMap()
{
    static std::map<juce::String, bool> cache;
    return cache;
}

static juce::CriticalSection& sfzKeyLayoutCacheLock()
{
    static juce::CriticalSection lock;
    return lock;
}

static std::map<juce::String, StarterInstrumentPlugin::SfzKeyLayout>& sfzKeyLayoutCacheMap()
{
    static std::map<juce::String, StarterInstrumentPlugin::SfzKeyLayout> cache;
    return cache;
}

template <typename SampleExistsFn>
static StarterInstrumentPlugin::SfzKeyLayout computeSfzKeyLayout(const SfzControlState& control,
                                                                 const std::vector<SfzOpcodeScope>& parsedRegions,
                                                                 SampleExistsFn&& sampleExistsAt)
{
    StarterInstrumentPlugin::SfzKeyLayout layout;
    layout.noteOffset = control.noteOffset + 12 * control.octaveOffset;

    for (const auto& rs : parsedRegions) {
        if (rs.swLow >= 0) {
            layout.swLow = std::min(rs.swLow, rs.swHigh >= 0 ? rs.swHigh : rs.swLow);
            layout.swHigh = std::max(rs.swLow, rs.swHigh >= 0 ? rs.swHigh : rs.swLow);
            break;
        }
    }

    for (std::size_t i = 0; i < parsedRegions.size(); ++i) {
        const auto& rs = parsedRegions[i];
        if (rs.releaseTrigger || !sampleExistsAt(i))
            continue;

        const int lo = std::clamp(std::min(rs.loKey, rs.hiKey), 0, 127);
        const int hi = std::clamp(std::max(rs.loKey, rs.hiKey), 0, 127);
        for (int k = lo; k <= hi; ++k)
            layout.sampleKeys[static_cast<std::size_t>(k)] = true;

        if (!layout.valid) {
            layout.valid = true;
            layout.lowKey = lo;
            layout.highKey = hi;
        } else {
            layout.lowKey = std::min(layout.lowKey, lo);
            layout.highKey = std::max(layout.highKey, hi);
        }
    }

    return layout;
}

/** Preprocesses an SFZ file (includes, macros), then reads its control values and one opcode scope per
    region that names a sample. Returns false with `error` set when the file cannot be read. */
static bool readSfzRegionScopes(const juce::File& sfzFile,
                                SfzControlState& control,
                                std::vector<SfzOpcodeScope>& parsedRegions,
                                juce::String& error,
                                const std::function<bool()>& shouldCancel,
                                bool stopAtFirstExistingSample = false)
{
    auto macros = readBankDefines(sfzFile); // the file's own come later and win
    juce::StringArray includeStack;
    std::string text;
    juce::String preprocessError;

    if (! preprocessSfzFile (sfzFile, sfzFile.getParentDirectory(), macros,
                             includeStack, 0, text, preprocessError, shouldCancel))
    {
        error = preprocessError.isNotEmpty() ? preprocessError
                                             : ("Could not preprocess SFZ: " + sfzFile.getFullPathName());
        return false;
    }

    if (text.empty()) {
        error = "SFZ file is empty: " + sfzFile.getFullPathName();
        return false;
    }

    SfzOpcodeScope globalScope;
    SfzOpcodeScope masterScope;
    SfzOpcodeScope groupScope;

    // Scope chain: global, then master, then group, then region. Each level inherits the one above.
    for (const auto& sec : splitSfzSections(text)) {
        if (sec.header == "control") {
            SfzOpcodeScope unused;
            parseOpcodesFromText(sec.body, unused, control, true);
        } else if (sec.header == "global") {
            globalScope = SfzOpcodeScope {};
            parseOpcodesFromText(sec.body, globalScope, control, false);
            masterScope = globalScope;
            groupScope = globalScope;
        } else if (sec.header == "master") {
            masterScope = globalScope;
            parseOpcodesFromText(sec.body, masterScope, control, false);
            groupScope = masterScope;
        } else if (sec.header == "group") {
            groupScope = masterScope;
            parseOpcodesFromText(sec.body, groupScope, control, false);
        } else if (sec.header == "region") {
            SfzOpcodeScope regionScope = groupScope;
            parseOpcodesFromText(sec.body, regionScope, control, false);
            if (regionScope.sampleRelPath.isNotEmpty()) {
                if (stopAtFirstExistingSample) {
                    const auto normDefault = sfzNormalisedDefaultPath(control);
                    if (sfzRegionSampleFile(regionScope, normDefault, sfzFile.getParentDirectory()).existsAsFile()) {
                        parsedRegions.push_back(std::move(regionScope));
                        return true;
                    }
                } else {
                    parsedRegions.push_back(std::move(regionScope));
                }
            }
        }
    }

    return true;
}

bool StarterInstrumentPlugin::sfzFileHasSampleRegions(const juce::File& sfzFile)
{
    if (!sfzFile.existsAsFile())
        return false;

    const juce::String key = sfzFileCacheKey(sfzFile);
    {
        const juce::ScopedLock lock(sfzHasSamplesCacheLock());
        const auto& cache = sfzHasSamplesCacheMap();
        if (const auto found = cache.find(key); found != cache.end())
            return found->second;
    }

    {
        auto* mm = juce::MessageManager::getInstanceWithoutCreating();
        sfzHasSamplesLastScanOnMessageThread.store(mm != nullptr && mm->isThisTheMessageThread(),
                                                   std::memory_order_release);
        sfzHasSamplesScanCount.fetch_add(1u, std::memory_order_acq_rel);
    }

    bool hasSample = false;
    SfzControlState control;
    std::vector<SfzOpcodeScope> parsedRegions;
    juce::String error;
    if (readSfzRegionScopes(sfzFile, control, parsedRegions, error, {}, true)) {
        const auto normDefault = sfzNormalisedDefaultPath(control);
        const auto baseDir = sfzFile.getParentDirectory();
        for (const auto& rs : parsedRegions) {
            if (sfzRegionSampleFile(rs, normDefault, baseDir).existsAsFile()) {
                hasSample = true;
                break;
            }
        }
    }

    const juce::ScopedLock lock(sfzHasSamplesCacheLock());
    sfzHasSamplesCacheMap()[key] = hasSample;
    return hasSample;
}

StarterInstrumentPlugin::SfzKeyLayout StarterInstrumentPlugin::sfzFileKeyLayout(const juce::File& sfzFile)
{
    if (!sfzFile.existsAsFile())
        return {};

    // Cached per file version, so repeated player regenerations and knob drags never re-parse or stat files.
    const juce::String key = sfzFileCacheKey(sfzFile);
    {
        const juce::ScopedLock lock(sfzKeyLayoutCacheLock());
        const auto& layoutCache = sfzKeyLayoutCacheMap();
        if (const auto found = layoutCache.find(key); found != layoutCache.end())
            return found->second;
    }

    SfzKeyLayout layout;
    SfzControlState control;
    std::vector<SfzOpcodeScope> parsedRegions;
    juce::String error;
    if (readSfzRegionScopes(sfzFile, control, parsedRegions, error, {})) {
        const auto normDefault = sfzNormalisedDefaultPath(control);
        const auto baseDir = sfzFile.getParentDirectory();
        std::unordered_map<std::string, bool> existsCache;
        existsCache.reserve(parsedRegions.size());
        layout = computeSfzKeyLayout(control, parsedRegions, [&] (std::size_t idx) {
            const auto samplePath = sfzRegionSampleFile(parsedRegions[idx], normDefault, baseDir).getFullPathName().toStdString();
            if (const auto it = existsCache.find(samplePath); it != existsCache.end())
                return it->second;
            const bool exists = juce::File(juce::String(samplePath)).existsAsFile();
            existsCache.emplace(samplePath, exists);
            return exists;
        });
    }

    const juce::ScopedLock lock(sfzKeyLayoutCacheLock());
    sfzKeyLayoutCacheMap()[key] = layout;
    return layout;
}

void StarterInstrumentPlugin::setSfzNoteOffset(int semitones)
{
    const int clamped = std::clamp(semitones, -127, 127);
    sfzNoteOffsetValue = clamped;
    sfzNoteOffsetSemitones.store(clamped, std::memory_order_release);
}

int StarterInstrumentPlugin::getSfzNoteOffset() const noexcept
{
    return sfzNoteOffsetSemitones.load(std::memory_order_acquire);
}

void StarterInstrumentPlugin::setSfzGainDb(float gainDb)
{
    const float clamped = std::clamp(std::isfinite(gainDb) ? gainDb : 0.0f, -48.0f, 12.0f);
    sfzGainDbValue = clamped;
    sfzGainLinear.store(sfzGainLinearFor(clamped), std::memory_order_release);
}

float StarterInstrumentPlugin::getSfzGainDb() const noexcept
{
    return sfzGainDbValue.get();
}

bool StarterInstrumentPlugin::decodeSfzBank(const juce::File& sfzFile,
                                            std::shared_ptr<SfzBank>& outBank,
                                            juce::String& error,
                                            std::atomic<float>* progress,
                                            const std::function<bool()>& shouldCancel)
{
    bankDecodeCount.fetch_add(1u, std::memory_order_relaxed);
    outBank.reset();

    if (shouldCancel && shouldCancel()) {
        error = "Cancelled";
        return false;
    }

    if (!sfzFile.existsAsFile()) {
        error = "Missing SFZ file: " + sfzFile.getFullPathName();
        return false;
    }

    SfzControlState control;
    std::vector<SfzOpcodeScope> parsedRegions;
    if (! readSfzRegionScopes(sfzFile, control, parsedRegions, error, shouldCancel))
        return false;

    if (progress != nullptr)
        progress->store(0.1f, std::memory_order_release);

    if (parsedRegions.empty()) {
        error = "SFZ file has no regions: " + sfzFile.getFullPathName();
        return false;
    }

    if (shouldCancel && shouldCancel()) {
        error = "Cancelled";
        return false;
    }

    if (progress != nullptr)
        progress->store(0.2f, std::memory_order_release);

    const juce::File baseDir = sfzFile.getParentDirectory();
    struct DecodedSample {
        double sampleRate = 44100.0;
        std::shared_ptr<const juce::AudioBuffer<float>> buffer;
        std::shared_ptr<const SfzPcm16> pcm16;
    };
    struct UniqueSampleJob {
        juce::String cacheKey;
        juce::File sampleFile;
        bool anyLooped = false;
    };

    std::vector<UniqueSampleJob> uniqueJobs;
    std::map<juce::String, std::size_t> jobIndexByKey;
    std::vector<juce::String> regionSampleKeys(parsedRegions.size());

    const juce::String normDefault = sfzNormalisedDefaultPath(control);

    for (std::size_t i = 0; i < parsedRegions.size(); ++i) {
        const auto& rs = parsedRegions[i];
        const juce::File sampleFile = sfzRegionSampleFile(rs, normDefault, baseDir);
        if (!sampleFile.existsAsFile())
            continue;

        const juce::String cacheKey = sampleFile.getFullPathName();
        regionSampleKeys[i] = cacheKey;
        const bool looped = rs.loopContinuous || (rs.loopEndFrame > rs.loopStartFrame && rs.loopEndFrame > 0);
        auto [it, inserted] = jobIndexByKey.emplace(cacheKey, uniqueJobs.size());
        if (inserted) {
            uniqueJobs.push_back({ cacheKey, sampleFile, looped });
        } else if (looped) {
            uniqueJobs[it->second].anyLooped = true;
        }
    }

    std::vector<DecodedSample> decodedJobs(uniqueJobs.size());
    std::atomic<std::size_t> nextJob { 0 };
    std::atomic<std::size_t> completedJobs { 0 };
    const std::size_t totalJobs = uniqueJobs.size();

    auto decodeWorker = [&]() {
        juce::AudioFormatManager formatManager;
        formatManager.registerBasicFormats();

        for (;;) {
            if (shouldCancel && shouldCancel())
                break;

            const std::size_t idx = nextJob.fetch_add(1, std::memory_order_relaxed);
            if (idx >= totalJobs)
                break;

            const auto& job = uniqueJobs[idx];
            std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(job.sampleFile));
            if (reader != nullptr && reader->lengthInSamples > 0 && reader->numChannels > 0) {
                const double readerRate = (std::isfinite(reader->sampleRate) && reader->sampleRate > 0.0)
                                              ? reader->sampleRate
                                              : 48000.0;
                const auto maxFrames = static_cast<juce::int64>(std::llround(readerRate * kMaxSfzSampleSeconds));
                const int rawSamples = static_cast<int>(
                    std::min<juce::int64>(reader->lengthInSamples, maxFrames));
                const int numCh = std::min<int>(static_cast<int>(reader->numChannels), 2);
                if (rawSamples > 0 && numCh > 0) {
                    auto buf = std::make_shared<juce::AudioBuffer<float>>(numCh, rawSamples);
                    if (reader->read(buf.get(), 0, rawSamples, 0, true, numCh > 1)) {
                        // Trim trailing digital silence on unlooped one-shot/sustained samples
                        // to keep large FLAC piano banks responsive and lightweight in RAM.
                        int activeSamples = rawSamples;
                        if (!job.anyLooped && rawSamples > 64) {
                            constexpr float kSilenceThreshold = 1.0e-5f;
                            int lastNonSilent = 63;
                            for (int ch = 0; ch < numCh; ++ch) {
                                const float* data = buf->getReadPointer(ch);
                                for (int s = rawSamples - 1; s > lastNonSilent; --s) {
                                    if (std::abs(data[s]) >= kSilenceThreshold) {
                                        lastNonSilent = s;
                                        break;
                                    }
                                }
                            }
                            const int trimmed = std::min(rawSamples, lastNonSilent + 64);
                            if (trimmed < rawSamples)
                                activeSamples = trimmed;
                        }
                        if (activeSamples < rawSamples)
                            buf->setSize(numCh, activeSamples, true, false, true);

                        decodedJobs[idx].sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;

                        // 16-bit integer PCM (or narrower) is stored packed when every sample survives
                        // the float round trip bit for bit. More bits get a scale for each short block.
                        // Floating-point files keep their float buffer.
                        const bool canPackPcm16 = ! forceFloatSfzSamplesForTest.load(std::memory_order_acquire)
                                                  && ! reader->usesFloatingPointData
                                                  && reader->bitsPerSample > 0
                                                  && reader->bitsPerSample <= 16;
                        std::shared_ptr<const SfzPcm16> pcm16;
                        if (canPackPcm16) {
                            auto packed = std::make_shared<SfzPcm16>();
                            packed->numChannels = numCh;
                            packed->numFrames = activeSamples;
                            packed->samples.resize(static_cast<std::size_t>(numCh)
                                                   * static_cast<std::size_t>(activeSamples));
                            bool exact = true;
                            for (int ch = 0; ch < numCh && exact; ++ch) {
                                const float* data = buf->getReadPointer(ch);
                                auto* dst = packed->samples.data()
                                            + static_cast<std::size_t>(ch) * static_cast<std::size_t>(activeSamples);
                                for (int s = 0; s < activeSamples; ++s) {
                                    const float f = data[s];
                                    if (! std::isfinite(f) || f < -1.0f || f >= 1.0f) {
                                        exact = false;
                                        break;
                                    }
                                    const auto value = static_cast<std::int16_t>(
                                        juce::jlimit(-32768, 32767, juce::roundToInt(f * 32768.0f)));
                                    if (static_cast<float>(value) * (1.0f / 32768.0f) != f) {
                                        exact = false;
                                        break;
                                    }
                                    dst[s] = value;
                                }
                            }
                            if (exact)
                                pcm16 = std::move(packed);
                        }

                        if (reader->bitsPerSample > 16 && ! reader->usesFloatingPointData
                            && ! forceFloatSfzSamplesForTest.load(std::memory_order_acquire))
                            pcm16 = packScaled(*buf);

                        if (pcm16 != nullptr)
                            decodedJobs[idx].pcm16 = std::move(pcm16);
                        else
                            decodedJobs[idx].buffer = std::move(buf);
                    }
                }
            }

            const std::size_t doneCount = completedJobs.fetch_add(1, std::memory_order_relaxed) + 1;
            if (progress != nullptr && totalJobs > 0) {
                const float fraction = static_cast<float>(doneCount) / static_cast<float>(totalJobs);
                progress->store(0.2f + 0.7f * fraction, std::memory_order_release);
            }
        }
    };

    const unsigned int hwThreads = std::thread::hardware_concurrency();
    const std::size_t workerCount = totalJobs >= 8
                                        ? std::min<std::size_t>(std::clamp(hwThreads, 2u, 8u), totalJobs)
                                        : 1u;
    if (workerCount <= 1u) {
        decodeWorker();
    } else {
        std::vector<std::thread> workers;
        workers.reserve(workerCount - 1u);
        for (std::size_t w = 1; w < workerCount; ++w)
            workers.emplace_back(decodeWorker);
        decodeWorker();
        for (auto& worker : workers) {
            if (worker.joinable())
                worker.join();
        }
    }

    if (shouldCancel && shouldCancel()) {
        error = "Cancelled";
        return false;
    }

    auto newBank = std::make_shared<SfzBank>();
    newBank->sourceFile = sfzFile;
    newBank->regions.reserve(parsedRegions.size());
    newBank->ccDefaults = control.ccInit;
    newBank->swDefault = control.swDefault;
    newBank->controlNoteOffset = control.noteOffset + 12 * control.octaveOffset;
    for (const auto& rs : parsedRegions) {
        if (newBank->swLow < 0 && rs.swLow >= 0) {
            newBank->swLow = std::min(rs.swLow, rs.swHigh >= 0 ? rs.swHigh : rs.swLow);
            newBank->swHigh = std::max(rs.swLow, rs.swHigh >= 0 ? rs.swHigh : rs.swLow);
        }
        if (newBank->swDefault < 0 && rs.swDefault >= 0)
            newBank->swDefault = rs.swDefault;
        if (newBank->bendRangeSemitones <= 0.0f && rs.bendUpCents > 0.0f)
            newBank->bendRangeSemitones = std::clamp(rs.bendUpCents / 100.0f, 1.0f, 24.0f);
    }

    for (std::size_t i = 0; i < parsedRegions.size(); ++i) {
        if (shouldCancel && shouldCancel()) {
            error = "Cancelled";
            return false;
        }

        const auto& key = regionSampleKeys[i];
        if (key.isEmpty())
            continue;

        const auto jobIt = jobIndexByKey.find(key);
        if (jobIt == jobIndexByKey.end())
            continue;

        const auto& decoded = decodedJobs[jobIt->second];
        const bool hasDecoded = decoded.pcm16 != nullptr
                                    ? (decoded.pcm16->numFrames > 0 && decoded.pcm16->numChannels > 0)
                                    : (decoded.buffer != nullptr && decoded.buffer->getNumSamples() > 0);
        if (! hasDecoded)
            continue;

        const auto& rs = parsedRegions[i];
        SfzRegion region;
        region.loKey = std::min(rs.loKey, rs.hiKey);
        region.hiKey = std::max(rs.loKey, rs.hiKey);
        region.pitchKeycenter = (rs.pitchKeycenter >= 0)
                                    ? rs.pitchKeycenter
                                    : ((region.loKey == region.hiKey) ? region.loKey : 60);
        region.loVel = std::min(rs.loVel, rs.hiVel);
        region.hiVel = std::max(rs.loVel, rs.hiVel);
        region.gainLinear = juce::Decibels::decibelsToGain(rs.volumeDb + rs.ariaVolumeDb)
                            * (rs.amplitudePct * 0.01f) * rs.ariaAmplitudeScale;
        region.pan = rs.pan;
        region.attackSec = rs.attackSec;
        region.releaseSec = rs.releaseSec;
        region.decaySec = rs.decaySec;
        region.sustainGain = rs.sustainPct * 0.01f;
        region.delaySec = rs.delaySec;
        region.holdSec = rs.holdSec;
        region.tuneCents = rs.tuneCents + 100.0f * static_cast<float>(rs.transpose);
        region.offsetFrames = rs.offsetFrames;
        region.filterType = rs.filterModulated ? 0 : (rs.filterType >= 0 ? rs.filterType : (rs.cutoffHz > 0.0f ? 1 : 0));
        region.cutoffHz = rs.cutoffHz;
        region.resonanceDb = rs.resonanceDb;
        region.filVeltrackCents = rs.filVeltrackCents;
        region.notePolyphony = rs.notePolyphony;
        region.loopContinuous = rs.loopContinuous;
        region.releaseTrigger = rs.releaseTrigger;
        region.rtDead = rs.rtDead;
        region.loopStartFrame = rs.loopStartFrame;
        region.loopEndFrame = rs.loopEndFrame;
        region.group = rs.group;
        region.offBy = rs.offBy;
        region.offFadeSec = rs.offNormal ? 0.040f : 0.005f;
        region.loRand = rs.loRand;
        region.hiRand = rs.hiRand;
        region.seqLength = rs.seqLength;
        region.seqPosition = std::clamp(rs.seqPosition, 1, rs.seqLength);
        region.swLast = rs.swLast;
        region.oneShot = rs.oneShot;
        region.ampVeltrack = rs.ampVeltrack;
        region.velTables = buildSfzVelocityTables(rs);
        for (const auto& [cc, range] : rs.ccRanges) {
            if (range.first > 0 || range.second < 127)
                region.ccGates.push_back({ cc, range.first, range.second });
        }
        for (const auto& [cc, db] : rs.volumeOnCc) {
            const auto cit = rs.volumeCurveCc.find(cc);
            region.ccVolume.push_back({ cc, db, cit != rs.volumeCurveCc.end() ? cit->second : 0 });
        }
        for (const auto& [cc, percent] : rs.panOnCc) {
            const auto cit = rs.panCurveCc.find(cc);
            region.ccPan.push_back({ cc, percent, cit != rs.panCurveCc.end() ? cit->second : 0 });
        }
        for (const auto& [cc, amp] : rs.amplitudeOnCc) {
            const auto cit = rs.amplitudeCurveCc.find(cc);
            region.ccAmplitude.push_back({ cc, amp, cit != rs.amplitudeCurveCc.end() ? cit->second : 0 });
        }
        for (const auto& [cc, vt] : rs.ampVeltrackOnCc) {
            const auto cit = rs.ampVeltrackCurveCc.find(cc);
            region.ccVeltrack.push_back({ cc, vt, cit != rs.ampVeltrackCurveCc.end() ? cit->second : 0 });
        }
        for (const auto& [cc, rel] : rs.releaseOnCc)
            region.ccRelease.push_back({ cc, rel, 0 });
        for (const auto& [cc, cents] : rs.tuneOnCc)
            region.ccTune.push_back({ cc, cents, 0 });
        for (const auto& [cc, cents] : rs.cutoffOnCc)
            region.ccCutoff.push_back({ cc, cents, 0 });
        region.sampleRate = decoded.sampleRate;
        region.sharedAudioData = decoded.buffer;
        region.sharedPcm16 = decoded.pcm16;
        newBank->regions.push_back(std::move(region));
    }

    if (newBank->regions.empty()) {
        error = "SFZ samples could not be decoded: " + sfzFile.getFullPathName();
        return false;
    }

    for (int regionIndex = 0; regionIndex < static_cast<int>(newBank->regions.size()); ++regionIndex) {
        const auto& region = newBank->regions[static_cast<std::size_t>(regionIndex)];
        const int firstKey = std::clamp(region.loKey, 0, 127);
        const int lastKey = std::clamp(region.hiKey, 0, 127);
        for (int key = firstKey; key <= lastKey; ++key)
            newBank->keyRegions[static_cast<std::size_t>(key)].push_back(regionIndex);
    }

    if (progress != nullptr)
        progress->store(0.95f, std::memory_order_release);

    // Pre-populate key-layout and has-samples caches off the message thread so subsequent player edits
    // and knob drags hit in-memory layout data with zero synchronous filesystem stats.
    {
        const juce::String cacheKey = sfzFileCacheKey(sfzFile);
        auto precomputedLayout = computeSfzKeyLayout(control, parsedRegions, [&] (std::size_t idx) {
            return ! regionSampleKeys[idx].isEmpty();
        });
        {
            const juce::ScopedLock lock(sfzHasSamplesCacheLock());
            sfzHasSamplesCacheMap()[cacheKey] = true;
        }
        {
            const juce::ScopedLock lock(sfzKeyLayoutCacheLock());
            sfzKeyLayoutCacheMap()[cacheKey] = std::move(precomputedLayout);
        }
    }

    outBank = std::move(newBank);
    return true;
}

bool StarterInstrumentPlugin::decodeSf2Bank(const juce::File& sf2File,
                                            int presetIndex,
                                            std::shared_ptr<SfzBank>& outBank,
                                            juce::String& error,
                                            std::atomic<float>* progress,
                                            const std::function<bool()>& shouldCancel)
{
    bankDecodeCount.fetch_add(1u, std::memory_order_relaxed);
    outBank.reset();

    if (shouldCancel && shouldCancel()) {
        error = "Cancelled";
        return false;
    }

    if (progress != nullptr)
        progress->store(0.05f, std::memory_order_release);

    soundfont::Preset preset;
    if (! soundfont::loadPreset(sf2File, presetIndex, preset, error, progress, shouldCancel))
        return false;

    if (shouldCancel && shouldCancel()) {
        error = "Cancelled";
        return false;
    }

    auto newBank = std::make_shared<SfzBank>();
    newBank->kind = SfzBank::Kind::sf2;
    newBank->sourceFile = sf2File;
    newBank->sf2PresetIndex = preset.listIndex;
    newBank->presetName = preset.name;
    newBank->regions.reserve(preset.zones.size());

    for (auto& sourceZone : preset.zones) {
        SfzRegion region;
        region.loKey = juce::jlimit(0, 127, std::min(sourceZone.loKey, sourceZone.hiKey));
        region.hiKey = juce::jlimit(0, 127, std::max(sourceZone.loKey, sourceZone.hiKey));
        region.pitchKeycenter = juce::jlimit(0, 127, sourceZone.rootKey);
        region.loVel = juce::jlimit(0, 127, std::min(sourceZone.loVel, sourceZone.hiVel));
        region.hiVel = juce::jlimit(0, 127, std::max(sourceZone.loVel, sourceZone.hiVel));
        region.gainLinear = sourceZone.gainLinear;
        region.pan = sourceZone.pan;
        region.attackSec = sourceZone.attackSec;
        region.decaySec = sourceZone.decaySec;
        region.sustainGain = sourceZone.sustainGain;
        region.releaseSec = sourceZone.releaseSec;
        if (sourceZone.exclusiveClass > 0) {
            region.group = sourceZone.exclusiveClass;
            region.offBy = sourceZone.exclusiveClass;
            region.offFadeSec = 0.008f;
        }
        region.loopContinuous = sourceZone.loop;
        region.loopStartFrame = sourceZone.loopStart;
        region.loopEndFrame = sourceZone.loopEnd;
        region.tuneCents = sourceZone.tuneCents;
        region.sampleRate = sourceZone.sampleRate;
        region.sharedAudioData = sourceZone.audio;

        if (region.sharedAudioData != nullptr && region.sharedAudioData->getNumSamples() > 1)
            newBank->regions.push_back(std::move(region));
    }

    if (newBank->regions.empty()) {
        if (error.isEmpty())
            error = "SoundFont preset produced no playable regions: " + sf2File.getFullPathName();
        return false;
    }

    for (int regionIndex = 0; regionIndex < static_cast<int>(newBank->regions.size()); ++regionIndex) {
        const auto& region = newBank->regions[static_cast<std::size_t>(regionIndex)];
        const int firstKey = std::clamp(region.loKey, 0, 127);
        const int lastKey = std::clamp(region.hiKey, 0, 127);
        for (int key = firstKey; key <= lastKey; ++key)
            newBank->keyRegions[static_cast<std::size_t>(key)].push_back(regionIndex);
    }

    if (progress != nullptr)
        progress->store(0.99f, std::memory_order_release);

    outBank = std::move(newBank);
    return true;
}

std::size_t StarterInstrumentPlugin::estimateBankBytes(const SfzBank& bank)
{
    std::size_t bytes = bank.regions.size() * sizeof(SfzRegion);
    std::unordered_set<const juce::AudioBuffer<float>*> countedSharedBuffers;
    std::unordered_set<const SfzPcm16*> countedSharedPcm16;
    auto addBufferBytes = [&bytes](const juce::AudioBuffer<float>& buffer) {
        const int samples = std::max(0, buffer.getNumSamples());
        const int channels = std::max(0, buffer.getNumChannels());
        bytes += static_cast<std::size_t>(samples) * static_cast<std::size_t>(channels) * sizeof(float);
    };

    for (const auto& region : bank.regions) {
        if (region.sharedAudioData != nullptr
            && countedSharedBuffers.insert(region.sharedAudioData.get()).second) {
            addBufferBytes(*region.sharedAudioData);
        }
        if (region.sharedPcm16 != nullptr
            && countedSharedPcm16.insert(region.sharedPcm16.get()).second) {
            bytes += region.sharedPcm16->samples.size() * sizeof(std::int16_t)
                     + region.sharedPcm16->scales.size() * sizeof(float);
        }
        if (region.audioData.getNumSamples() > 0 && region.audioData.getNumChannels() > 0)
            addBufferBytes(region.audioData);
    }

    return bytes;
}

std::shared_ptr<const StarterInstrumentPlugin::SfzPcm16> StarterInstrumentPlugin::packScaled(const juce::AudioBuffer<float>& audio)
{
    auto packed = std::make_shared<SfzPcm16>();
    packed->numChannels = audio.getNumChannels();
    packed->numFrames = audio.getNumSamples();
    const int blocks = packed->blocksPerChannel();
    packed->samples.resize(static_cast<std::size_t>(packed->numChannels) * static_cast<std::size_t>(packed->numFrames));
    packed->scales.resize(static_cast<std::size_t>(packed->numChannels) * static_cast<std::size_t>(blocks));

    for (int ch = 0; ch < packed->numChannels; ++ch) {
        const float* data = audio.getReadPointer(ch);
        auto* out = packed->samples.data() + static_cast<std::size_t>(ch) * static_cast<std::size_t>(packed->numFrames);
        auto* scales = packed->scales.data() + static_cast<std::size_t>(ch) * static_cast<std::size_t>(blocks);
        for (int block = 0; block < blocks; ++block) {
            const int from = block << SfzPcm16::kBlockShift;
            const int to = std::min(from + (1 << SfzPcm16::kBlockShift), packed->numFrames);
            float peak = 0.0f;
            for (int i = from; i < to; ++i)
                if (std::isfinite(data[i]))
                    peak = std::max(peak, std::abs(data[i]));
            scales[block] = peak / 32767.0f;
            const float up = peak > 1.0e-20f ? 32767.0f / peak : 0.0f;
            for (int i = from; i < to; ++i)
                out[i] = std::isfinite(data[i]) ? static_cast<std::int16_t>(juce::roundToInt(data[i] * up)) : std::int16_t { 0 };
        }
    }
    return packed;
}

StarterInstrumentPlugin::SfzSampleView StarterInstrumentPlugin::viewOf(const SfzRegion& region) noexcept
{
    SfzSampleView view;
    if (region.sharedPcm16 != nullptr) {
        const auto& pcm = *region.sharedPcm16;
        view.pcm16 = true;
        view.channels = pcm.numChannels;
        view.frames = pcm.numFrames;
        const std::int16_t* data = pcm.samples.data();
        if (data != nullptr && pcm.numChannels > 0 && pcm.numFrames > 0) {
            view.s[0] = data;
            if (pcm.numChannels > 1)
                view.s[1] = data + pcm.numFrames;
            if (! pcm.scales.empty()) {
                view.scale[0] = pcm.scales.data();
                if (pcm.numChannels > 1)
                    view.scale[1] = pcm.scales.data() + pcm.blocksPerChannel();
            }
        }
        return view;
    }

    const juce::AudioBuffer<float>& audio = region.sharedAudioData != nullptr
                                                ? *region.sharedAudioData
                                                : region.audioData;
    view.channels = audio.getNumChannels();
    view.frames = audio.getNumSamples();
    if (view.channels > 0 && view.frames > 0) {
        view.f[0] = audio.getReadPointer(0);
        if (view.channels > 1)
            view.f[1] = audio.getReadPointer(1);
    }
    return view;
}

juce::StringArray StarterInstrumentPlugin::readSf2PresetNames(const juce::File& sf2File,
                                                             juce::String* error)
{
    return soundfont::readPresetNames(sf2File, error);
}

int StarterInstrumentPlugin::findSf2Preset(const juce::File& sf2File, int bank, int program)
{
    for (const auto& preset : soundfont::readPresetInfo(sf2File)) {
        if (preset.bank == bank && preset.program == program)
            return preset.index;
    }

    return -1;
}

bool StarterInstrumentPlugin::loadSfzFile(const juce::File& sfzFile)
{
    return loadBankSync(sfzFile, false, 0);
}

bool StarterInstrumentPlugin::loadSf2File(const juce::File& sf2File, int presetIndex)
{
    return loadBankSync(sf2File, true, presetIndex);
}

bool StarterInstrumentPlugin::loadSfzFileAsync(const juce::File& sfzFile,
                                              std::function<void(bool)> callback)
{
    return startAsyncBankLoad(sfzFile, false, 0, std::move(callback));
}

bool StarterInstrumentPlugin::loadSf2FileAsync(const juce::File& sf2File, int presetIndex,
                                              std::function<void(bool)> callback)
{
    return startAsyncBankLoad(sf2File, true, presetIndex, std::move(callback));
}

bool StarterInstrumentPlugin::loadBankSync(const juce::File& file, bool isSf2, int presetIndex)
{
    // A synchronous load supersedes any async decode still running.
    sfzAsyncState->requestId.fetch_add(1u, std::memory_order_acq_rel);
    sfzLoadInProgress.store(false, std::memory_order_release);
    sfzAsyncState->progress.store(0.0f, std::memory_order_release);

    const BankCacheKey cacheKey = makeBankCacheKey(file, isSf2 ? presetIndex : -1, false);
    auto& cache = DecodedBankCache<SfzBank>::getInstance();

    if (auto cached = cache.find(cacheKey)) {
        publishBankFromCache(file, isSf2, std::move(cached));
        return true;
    }

    std::shared_ptr<SfzBank> newBank;
    juce::String error;
    const bool decoded = isSf2
                             ? decodeSf2Bank(file, presetIndex, newBank, error, nullptr)
                             : decodeSfzBank(file, newBank, error, nullptr);

    if (! decoded)
        return recordBankFailure(file, isSf2, presetIndex, error);

    cache.store(cacheKey, newBank, newBank != nullptr ? estimateBankBytes(*newBank) : 0u);
    {
        std::lock_guard<std::mutex> lock(sfzManageMutex);
        lastSfzError.clear();
        sfzMissing = false;
    }
    const int loadedPreset = newBank != nullptr ? newBank->sf2PresetIndex : -1;
    publishSfzBank(std::move(newBank));
    sfzActive.store(true, std::memory_order_seq_cst);
    state.setProperty(kSfzMissingProp, false, nullptr);
    state.setProperty(kSampleBankKindProp, isSf2 ? "sf2" : "sfz", nullptr);
    state.setProperty(kSf2PresetIndexProp, isSf2 ? loadedPreset : -1, nullptr);
    sfzPathValue = file.getFullPathName();
    changed();
    return true;
}

void StarterInstrumentPlugin::publishBankFromCache(const juce::File& file, bool isSf2,
                                                   std::shared_ptr<const SfzBank> bank)
{
    // Cached banks are created as non-const SfzBank objects; the cache only hands
    // them out as const so no caller can change shared state.
    std::shared_ptr<SfzBank> shared = std::const_pointer_cast<SfzBank>(std::move(bank));
    const int loadedPreset = shared != nullptr ? shared->sf2PresetIndex : -1;

    {
        std::lock_guard<std::mutex> lock(sfzManageMutex);
        lastSfzError.clear();
        sfzMissing = false;
    }

    publishSfzBank(std::move(shared));
    sfzActive.store(true, std::memory_order_seq_cst);
    state.setProperty(kSfzMissingProp, false, nullptr);
    state.setProperty(kSampleBankKindProp, isSf2 ? "sf2" : "sfz", nullptr);
    state.setProperty(kSf2PresetIndexProp, isSf2 ? loadedPreset : -1, nullptr);
    sfzPathValue = file.getFullPathName();
    changed();
}

bool StarterInstrumentPlugin::startAsyncBankLoad(const juce::File& file, bool isSf2,
                                                int presetIndex,
                                                std::function<void(bool)> callback)
{
    // Publisher runs on the message thread, so async loads require one.
    auto* mm = juce::MessageManager::getInstanceWithoutCreating();
    if (mm == nullptr || !mm->isThisTheMessageThread())
        return false;

    // D-10: supersede via requestId without joining the previous worker thread on the message thread.
    const std::uint32_t requestId = sfzAsyncState->requestId.fetch_add(1u, std::memory_order_acq_rel) + 1u;

    // The superseded decode may have left the flag set; its publish is dropped, so nothing
    // else clears it (plan 22 item 2H-B02).
    sfzLoadInProgress.store(false, std::memory_order_release);
    sfzAsyncState->progress.store(0.0f, std::memory_order_release);

    const BankCacheKey cacheKey = makeBankCacheKey(file, isSf2 ? presetIndex : -1, false);
    auto& cache = DecodedBankCache<SfzBank>::getInstance();

    if (auto cached = cache.find(cacheKey)) {
        {
            std::lock_guard<std::mutex> lock(sfzManageMutex);
            pendingBankDisplayName.clear();
        }
        publishBankFromCache(file, isSf2, std::move(cached));
        sfzAsyncState->progress.store(1.0f, std::memory_order_release);
        sfzLoadInProgress.store(false, std::memory_order_release);
        if (callback)
            callback(true);
        return true;
    }

    sfzLoadInProgress.store(true, std::memory_order_release);
    sfzAsyncState->progress.store(0.0f, std::memory_order_release);
    sfzAsyncState->decodeOffMessageThread.store(false, std::memory_order_release);
    {
        std::lock_guard<std::mutex> lock(sfzManageMutex);
        pendingBankDisplayName = file.getFileNameWithoutExtension();
        sfzMissing = false;
    }

    // The song has the choice from now on. A big bank takes seconds, and a song saved, or a track
    // copied, in the meantime would come back without its sound.
    state.setProperty(kSfzMissingProp, false, nullptr);
    state.setProperty(kSampleBankKindProp, isSf2 ? "sf2" : "sfz", nullptr);
    state.setProperty(kSf2PresetIndexProp, isSf2 ? presetIndex : -1, nullptr);
    sfzPathValue = file.getFullPathName();
    changed();

    // Two instances loading one file at the same time share one decode: the second waits
    // on its worker thread for the first and then takes the published bank from the cache
    // (plan 22 item 2H-B02). The message thread never waits here.
    const bool claimedDecode = cache.beginLoad(cacheKey);
    auto asyncState = sfzAsyncState;

    try {
        std::thread([this, file, isSf2, presetIndex,
                     callback = std::move(callback), asyncState, requestId,
                     cacheKey, claimedDecode]() mutable {
            asyncState->decodeOffMessageThread.store(true, std::memory_order_release);

            auto shouldCancel = [asyncState, requestId]() -> bool {
                return !asyncState->alive.load(std::memory_order_acquire)
                       || asyncState->requestId.load(std::memory_order_acquire) != requestId;
            };

            bool haveClaim = claimedDecode;

            // A bank with no sample file (only generators, or missing files) has nothing to play.
            // Check it here, off the message thread, so a large SFZ never stalls the UI.
            if (! isSf2 && ! shouldCancel()) {
                const bool hasSampleRegions = sfzFileHasSampleRegions(file);
                if (! hasSampleRegions && ! shouldCancel()) {
                    if (haveClaim)
                        DecodedBankCache<SfzBank>::getInstance().endLoad(cacheKey);

                    auto publishMissing = [this, file, isSf2, presetIndex,
                                           error = "SFZ has no sample regions: " + file.getFullPathName(),
                                           callback = std::move(callback), asyncState, requestId]() mutable {
                        if (! asyncState->alive.load(std::memory_order_acquire))
                            return;

                        const bool current = asyncState->requestId.load(std::memory_order_acquire) == requestId;
                        if (current) {
                            {
                                std::lock_guard<std::mutex> lock(sfzManageMutex);
                                pendingBankDisplayName.clear();
                            }
                            recordBankFailure(file, isSf2, presetIndex, error);
                            asyncState->progress.store(1.0f, std::memory_order_release);
                            sfzLoadInProgress.store(false, std::memory_order_release);
                        }

                        if (callback)
                            callback(false);
                    };

                    juce::MessageManager::callAsync(std::move(publishMissing));
                    return;
                }
            }

            if (! haveClaim) {
                auto& bankCache = DecodedBankCache<SfzBank>::getInstance();
                // W1-FIX2: the wait gives up as soon as this plugin is destroyed or superseded, so the
                // destructor never stalls behind another instance's decode.
                bankCache.waitForLoad(cacheKey, 30000, shouldCancel);

                if (auto cached = bankCache.find(cacheKey)) {
                    auto publishCached = [this, file, isSf2, callback = std::move(callback),
                                          asyncState, requestId, cached = std::move(cached)]() mutable {
                        if (! asyncState->alive.load(std::memory_order_acquire))
                            return;

                        const bool current = asyncState->requestId.load(std::memory_order_acquire) == requestId;
                        if (current) {
                            {
                                std::lock_guard<std::mutex> lock(sfzManageMutex);
                                pendingBankDisplayName.clear();
                            }
                            publishBankFromCache(file, isSf2, std::move(cached));
                            asyncState->progress.store(1.0f, std::memory_order_release);
                            sfzLoadInProgress.store(false, std::memory_order_release);
                        }

                        if (callback)
                            callback(current);
                    };

                    juce::MessageManager::callAsync(std::move(publishCached));
                    return;
                }

                // The other decode failed or timed out; this instance decodes on its own.
                haveClaim = bankCache.beginLoad(cacheKey);
                if (! haveClaim) {
                    juce::MessageManager::callAsync([this, callback = std::move(callback), asyncState, requestId]() mutable {
                        if (! asyncState->alive.load(std::memory_order_acquire))
                            return;
                        const bool current = asyncState->requestId.load(std::memory_order_acquire) == requestId;
                        if (current) {
                            sfzLoadInProgress.store(false, std::memory_order_release);
                            asyncState->progress.store(0.0f, std::memory_order_release);
                        }
                        if (callback)
                            callback(false);
                    });
                    return;
                }
            }

            // W1-FIX2 test hook: keep the decode in flight long enough for a test to destroy the plugin.
            for (int waited = 0, delayMs = loadDelayMsForTest.load(std::memory_order_relaxed);
                 waited < delayMs && !shouldCancel(); waited += 5)
                std::this_thread::sleep_for(std::chrono::milliseconds(5));

            std::shared_ptr<SfzBank> bank;
            juce::String error;
            const bool decoded = isSf2
                                     ? decodeSf2Bank(file, presetIndex, bank, error, &asyncState->progress, shouldCancel)
                                     : decodeSfzBank(file, bank, error, &asyncState->progress, shouldCancel);

            // Publish into the shared cache before the claim is released, so a waiting
            // instance finds the bank instead of decoding it again.
            if (decoded && bank != nullptr)
                DecodedBankCache<SfzBank>::getInstance().store(cacheKey, bank, estimateBankBytes(*bank));

            DecodedBankCache<SfzBank>::getInstance().endLoad(cacheKey);

            auto publish = [this, file, isSf2, presetIndex, error, decoded,
                            bank = std::move(bank), callback = std::move(callback),
                            asyncState, requestId]() mutable {
                if (!asyncState->alive.load(std::memory_order_acquire))
                    return;

                const bool current = asyncState->requestId.load(std::memory_order_acquire) == requestId;
                if (current) {
                    if (decoded) {
                        {
                            std::lock_guard<std::mutex> lock(sfzManageMutex);
                            lastSfzError.clear();
                            sfzMissing = false;
                            pendingBankDisplayName.clear();
                        }
                        const int loadedPreset = bank != nullptr ? bank->sf2PresetIndex : -1;
                        publishSfzBank(std::move(bank));
                        sfzActive.store(true, std::memory_order_seq_cst);
                        state.setProperty(kSfzMissingProp, false, nullptr);
                        state.setProperty(kSampleBankKindProp, isSf2 ? "sf2" : "sfz", nullptr);
                        state.setProperty(kSf2PresetIndexProp, isSf2 ? loadedPreset : -1, nullptr);
                        sfzPathValue = file.getFullPathName();
                        changed();
                    } else {
                        {
                            std::lock_guard<std::mutex> lock(sfzManageMutex);
                            pendingBankDisplayName.clear();
                        }
                        recordBankFailure(file, isSf2, presetIndex, error);
                    }

                    asyncState->progress.store(1.0f, std::memory_order_release);
                    sfzLoadInProgress.store(false, std::memory_order_release);
                }

                if (callback)
                    callback(current && decoded);
            };

            juce::MessageManager::callAsync(std::move(publish));
        }).detach();
    } catch (...) {
        {
            std::lock_guard<std::mutex> lock(sfzManageMutex);
            pendingBankDisplayName.clear();
        }
        if (claimedDecode)
            DecodedBankCache<SfzBank>::getInstance().endLoad(cacheKey);
        sfzLoadInProgress.store(false, std::memory_order_release);
        sfzAsyncState->progress.store(0.0f, std::memory_order_release);
        return false;
    }

    return true;
}

void StarterInstrumentPlugin::finishLoading(int timeoutMs)
{
    if (! isBankLoading())
        return;

    const juce::File file(sfzPathValue.get());
    const bool isSf2 = state.getProperty(kSampleBankKindProp).toString() == "sf2";
    const auto key = makeBankCacheKey(file, isSf2 ? static_cast<int>(state.getProperty(kSf2PresetIndexProp, 0)) : -1, false);
    auto& cache = DecodedBankCache<SfzBank>::getInstance();
    cache.waitForLoad(key, timeoutMs);

    if (auto cached = cache.find(key))
        publishBankFromCache(file, isSf2, std::move(cached));
}

bool StarterInstrumentPlugin::recordBankFailure(const juce::File& file, bool isSf2,
                                                int presetIndex, const juce::String& message)
{
    {
        std::lock_guard<std::mutex> lock(sfzManageMutex);
        lastSfzError = message;
        sfzMissing = true;
    }

    state.setProperty(kSfzFilePathProp, file.getFullPathName(), nullptr);
    state.setProperty(kSfzMissingProp, true, nullptr);
    state.setProperty(kSampleBankKindProp, isSf2 ? "sf2" : "sfz", nullptr);
    state.setProperty(kSf2PresetIndexProp, isSf2 ? presetIndex : -1, nullptr);
    sfzPathValue.forceUpdateOfCachedValue();
    changed();
    return false;
}

void StarterInstrumentPlugin::clearSfz()
{
    // Invalidate any async decode so it cannot publish after the clear.
    sfzAsyncState->requestId.fetch_add(1u, std::memory_order_acq_rel);
    // The superseded decode never publishes, so this is the only place the loading state
    // is cleared (plan 22 item 2H-B02).
    sfzLoadInProgress.store(false, std::memory_order_release);
    sfzAsyncState->progress.store(0.0f, std::memory_order_release);
    sfzActive.store(false, std::memory_order_seq_cst);
    publishSfzBank(nullptr);
    {
        std::lock_guard<std::mutex> lock(sfzManageMutex);
        lastSfzError.clear();
        sfzMissing = false;
    }
    state.setProperty(kSfzMissingProp, false, nullptr);
    state.setProperty(kSampleBankKindProp, {}, nullptr);
    state.setProperty(kSf2PresetIndexProp, -1, nullptr);
    if (sfzPathValue.get().isNotEmpty())
        sfzPathValue = juce::String {};
    changed();
}

std::pair<juce::File, int> StarterInstrumentPlugin::getChosenSf2Preset() const
{
    if (state.getProperty(kSampleBankKindProp).toString() != "sf2" || sfzPathValue.get().isEmpty())
        return { juce::File(), -1 };
    return { juce::File(sfzPathValue.get()), static_cast<int>(state.getProperty(kSf2PresetIndexProp, 0)) };
}

bool StarterInstrumentPlugin::isSf2Loaded() const noexcept
{
    const auto* bank = activeSfzBank.load(std::memory_order_acquire);
    return sfzActive.load(std::memory_order_acquire)
           && bank != nullptr
           && bank->kind == SfzBank::Kind::sf2;
}

int StarterInstrumentPlugin::getLoadedSf2Preset() const
{
    std::lock_guard<std::mutex> lock(sfzManageMutex);
    if (ownedCurrentBank != nullptr
        && ownedCurrentBank->kind == SfzBank::Kind::sf2
        && sfzActive.load(std::memory_order_acquire)) {
        return ownedCurrentBank->sf2PresetIndex;
    }

    return -1;
}

juce::String StarterInstrumentPlugin::getLoadedSf2PresetName() const
{
    std::lock_guard<std::mutex> lock(sfzManageMutex);
    if (ownedCurrentBank != nullptr
        && ownedCurrentBank->kind == SfzBank::Kind::sf2
        && sfzActive.load(std::memory_order_acquire)) {
        return ownedCurrentBank->presetName;
    }

    return {};
}

bool StarterInstrumentPlugin::isSfzLoaded() const noexcept
{
    return sfzActive.load(std::memory_order_acquire)
           && activeSfzBank.load(std::memory_order_acquire) != nullptr;
}

juce::File StarterInstrumentPlugin::getLoadedSfzFile() const
{
    std::lock_guard<std::mutex> lock(sfzManageMutex);
    if (ownedCurrentBank != nullptr && sfzActive.load(std::memory_order_acquire))
        return ownedCurrentBank->sourceFile;
    return {};
}

StarterInstrumentPlugin::SfzLoadStatus StarterInstrumentPlugin::getLastSfzLoadStatus() const
{
    std::lock_guard<std::mutex> lock(sfzManageMutex);
    SfzLoadStatus status;
    status.success = sfzActive.load(std::memory_order_acquire)
                     && activeSfzBank.load(std::memory_order_acquire) != nullptr;
    status.missing = sfzMissing;
    status.error = lastSfzError;
    status.path = sfzPathValue.get();
    return status;
}

juce::String StarterInstrumentPlugin::getLastSfzError() const
{
    std::lock_guard<std::mutex> lock(sfzManageMutex);
    return lastSfzError;
}

juce::String StarterInstrumentPlugin::getSfzPath() const
{
    return sfzPathValue.get();
}

int StarterInstrumentPlugin::getLoadedBankUseCountForTest() const
{
    std::lock_guard<std::mutex> lock(sfzManageMutex);
    return ownedCurrentBank != nullptr ? static_cast<int>(ownedCurrentBank.use_count()) : 0;
}

std::size_t StarterInstrumentPlugin::getBankCacheSizeForTest()
{
    return DecodedBankCache<SfzBank>::getInstance().size();
}

void StarterInstrumentPlugin::clearBankCacheForTest()
{
    DecodedBankCache<SfzBank>::getInstance().clear();
}

std::uint64_t StarterInstrumentPlugin::getBankDecodeCountForTest()
{
    return bankDecodeCount.load(std::memory_order_relaxed);
}

std::uint64_t StarterInstrumentPlugin::getSfzHasSamplesScanCountForTest()
{
    return sfzHasSamplesScanCount.load(std::memory_order_acquire);
}

bool StarterInstrumentPlugin::wasLastSfzHasSamplesScanOnMessageThreadForTest()
{
    return sfzHasSamplesLastScanOnMessageThread.load(std::memory_order_acquire);
}

void StarterInstrumentPlugin::resetSfzHasSamplesScanRecordForTest()
{
    sfzHasSamplesScanCount.store(0u, std::memory_order_release);
    sfzHasSamplesLastScanOnMessageThread.store(false, std::memory_order_release);
}

void StarterInstrumentPlugin::setLoadDelayForTest(int milliseconds)
{
    loadDelayMsForTest.store(std::max(0, milliseconds), std::memory_order_relaxed);
}

void StarterInstrumentPlugin::setForceFloatSfzSamplesForTest(bool force)
{
    forceFloatSfzSamplesForTest.store(force, std::memory_order_release);
}

std::size_t StarterInstrumentPlugin::getLoadedBankBytesForTest() const
{
    std::lock_guard<std::mutex> lock(sfzManageMutex);
    return ownedCurrentBank != nullptr ? estimateBankBytes(*ownedCurrentBank) : 0u;
}

bool StarterInstrumentPlugin::isLoadedRegionScaledForTest(int regionIndex) const
{
    return isLoadedRegionPcm16ForTest(regionIndex)
           && ! ownedCurrentBank->regions[static_cast<std::size_t>(regionIndex)].sharedPcm16->scales.empty();
}

bool StarterInstrumentPlugin::isLoadedRegionPcm16ForTest(int regionIndex) const
{
    std::lock_guard<std::mutex> lock(sfzManageMutex);
    if (ownedCurrentBank == nullptr || regionIndex < 0
        || regionIndex >= static_cast<int>(ownedCurrentBank->regions.size()))
        return false;
    return ownedCurrentBank->regions[static_cast<std::size_t>(regionIndex)].sharedPcm16 != nullptr;
}

bool StarterInstrumentPlugin::isSfzMissing() const
{
    std::lock_guard<std::mutex> lock(sfzManageMutex);
    return sfzMissing;
}

juce::String StarterInstrumentPlugin::getPendingBankDisplayName() const
{
    if (!sfzLoadInProgress.load(std::memory_order_acquire))
        return {};

    std::lock_guard<std::mutex> lock(sfzManageMutex);
    return pendingBankDisplayName;
}

void StarterInstrumentPlugin::publishSfzBank(std::shared_ptr<SfzBank> newBank)
{
    std::lock_guard<std::mutex> lock(sfzManageMutex);

    const SfzBank* rawPtr = newBank != nullptr ? newBank.get() : nullptr;

    // The bank pointer becomes visible with sequential consistency before checking
    // audioInFlight, forming a seq_cst store-load barrier with applyToBuffer.
    activeSfzBank.store(rawPtr, std::memory_order_seq_cst);

    const std::uint32_t nextGen = sfzGeneration.fetch_add(1u, std::memory_order_acq_rel) + 1u;
    publishedBankGeneration.store(nextGen, std::memory_order_release);

    if (ownedCurrentBank != nullptr)
        retiredBanks.push_back(std::move(ownedCurrentBank));

    ownedCurrentBank = std::move(newBank);

    reclaimRetiredSfzBanks();
    if (!retiredBanks.empty())
        scheduleRetiredBankReclaim();
}

void StarterInstrumentPlugin::reclaimRetiredSfzBanks()
{
    // Safe to reclaim once no audio thread is inside applyToBuffer after activeSfzBank was updated.
    if (audioInFlight.load(std::memory_order_seq_cst) == 0)
        retiredBanks.clear();
}

void StarterInstrumentPlugin::scheduleRetiredBankReclaim()
{
    auto asyncState = sfzAsyncState;
    juce::Timer::callAfterDelay(50, [this, asyncState] {
        if (!asyncState->alive.load(std::memory_order_acquire))
            return;

        std::lock_guard<std::mutex> lock(sfzManageMutex);
        reclaimRetiredSfzBanks();
        if (!retiredBanks.empty())
            scheduleRetiredBankReclaim();
    });
}

//==============================================================================
juce::String StarterInstrumentPlugin::getName() const
{
    return getPluginName();
}

juce::String StarterInstrumentPlugin::getShortName(int suggestedLength)
{
    if (suggestedLength <= 6)
        return "Instr";
    return "Starter";
}

int StarterInstrumentPlugin::getNumOutputChannelsGivenInputs(int)
{
    return 2;
}

te::Plugin::BusLayout StarterInstrumentPlugin::getBusses() const
{
    return BusLayout::singleStereoInOut();
}

void StarterInstrumentPlugin::initialise(const te::PluginInitialisationInfo& info)
{
    currentSampleRate = (info.sampleRate > 0.0) ? info.sampleRate : 48000.0;
    invSampleRate = 1.0 / currentSampleRate;
    sampleRate = currentSampleRate;
    blockSizeSamples = (info.blockSizeSamples > 0) ? info.blockSizeSamples : 512;
    masterFilterL.reset();
    masterFilterR.reset();
    spaceBufL.fill(0.0f);
    spaceBufR.fill(0.0f);
    spaceWritePos = 0;
    spaceLpL = 0.0f;
    spaceLpR = 0.0f;
    spaceBufActive = false;
    tailSamplesLeft = 0;
    // dsp-spec 2: the echo taps are 59.2 ms and 87.0 ms, and the taps low-pass at 3.3 kHz, all from fs.
    spaceDelayLSamples = static_cast<float>(std::min(0.0592 * currentSampleRate, kSpaceBufSize - 2.0));
    spaceDelayRSamples = static_cast<float>(std::min(0.0870 * currentSampleRate, kSpaceBufSize - 2.0));
    spaceTapLpCoeff = static_cast<float>(1.0 - std::exp(-kTwoPi * 3300.0 / currentSampleRate));
    driveDcCoeff = std::exp(-kTwoPi * 7.0 / currentSampleRate);
    cutoffAlpha = 1.0 - std::exp(-1.0 / (0.020 * currentSampleRate));
    alpha20 = static_cast<float>(cutoffAlpha);
    alpha10 = static_cast<float>(1.0 - std::exp(-1.0 / (0.010 * currentSampleRate)));
    gateStep = static_cast<float>(1.0 / std::max(1.0, 0.010 * currentSampleRate));
    smoothAlpha = static_cast<float>(1.0 - std::exp(-1.0 / std::max(1.0, 0.008 * currentSampleRate)));
    drivePrevInL = 0.0;
    drivePrevInR = 0.0;
    drivePrevFL = 0.0;
    drivePrevFR = 0.0;
    drivePrevFGain = -1.0;
    driveDcInL = driveDcOutL = driveDcInR = driveDcOutR = 0.0;
    driveGateMix = 0.0f;
    filterGateMix = 0.0f;
    smoothersNeedSnap = true;
    resetVoicesAudioThread();
}

void StarterInstrumentPlugin::deinitialise()
{
    resetVoicesAudioThread();
    std::lock_guard<std::mutex> lock(sfzManageMutex);
    reclaimRetiredSfzBanks();
}

void StarterInstrumentPlugin::reset()
{
    panicRequested.store(true, std::memory_order_release);
}

void StarterInstrumentPlugin::midiPanic()
{
    panicRequested.store(true, std::memory_order_release);
}

void StarterInstrumentPlugin::flushPluginStateToValueTree()
{
    state.setProperty(kPresetIndexProp, getPreset(), nullptr); // what already is: nothing to undo
    te::Plugin::flushPluginStateToValueTree();
}

void StarterInstrumentPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v,
                                     cutoffValue, resonanceValue, filterTypeValue, filterEnvValue,
                                     brightnessValue, driveValue, widthValue,
                                     lfoRateValue, lfoDepthValue, lfoTargetValue,
                                     envAttackValue, envDecayValue, envSustainValue, envReleaseValue,
                                     layerBModeValue, layerBMixValue, layerBOctaveValue,
                                     spaceMixValue, morphXValue, morphYValue, sfzNoteOffsetValue, sfzGainDbValue);
    sfzNoteOffsetSemitones.store(std::clamp(sfzNoteOffsetValue.get(), -127, 127), std::memory_order_release);
    sfzGainLinear.store(sfzGainLinearFor(sfzGainDbValue.get()), std::memory_order_release);
    for (auto* param : getAutomatableParameters())
        if (param != nullptr)
            param->updateFromAttachedValue();

    if (v.hasProperty(kPresetIndexProp)) {
        const int p = std::clamp(static_cast<int>(v.getProperty(kPresetIndexProp)), 0, kNumBuiltInPresets - 1);
        presetIndexValue = p;
        activePreset.store(p, std::memory_order_release);
    }

    if (v.hasProperty(kSfzFilePathProp)) {
        const juce::String path = v.getProperty(kSfzFilePathProp).toString();
        const juce::String kind = v.getProperty(kSampleBankKindProp).toString();
        const bool isSf2 = kind == "sf2"
                           || (kind.isEmpty() && path.endsWithIgnoreCase(".sf2"));
        const int presetIndex = static_cast<int>(v.getProperty(kSf2PresetIndexProp, isSf2 ? 0 : -1));

        const juce::String currentPath = sfzPathValue.get();
        const juce::String currentKind = state.getProperty(kSampleBankKindProp).toString();
        const int currentPreset = static_cast<int>(state.getProperty(kSf2PresetIndexProp, -1));
        const bool sameBank = path.isNotEmpty()
                              && path == currentPath
                              && kind == currentKind
                              && (! isSf2 || presetIndex == currentPreset);

        // A/B snapshots and project reloads reach this with the same bank request.
        // The loaded bank (or the load already in progress) is kept instead of
        // decoding the file again.
        if (! sameBank) {
            sfzPathValue = path;

            if (path.isNotEmpty() && juce::File(path).existsAsFile()) {
                // The old bank goes silent until the loader thread publishes the
                // new one; the existing RCU-style audioInFlight swap does the switch.
                sfzActive.store(false, std::memory_order_release);

                const juce::File file(path);
                const bool started = isSf2 ? loadSf2FileAsync(file, presetIndex)
                                           : loadSfzFileAsync(file);
                if (! started) {
                    if (isSf2)
                        loadSf2File(file, presetIndex);
                    else
                        loadSfzFile(file);
                }
            } else {
                sfzActive.store(false, std::memory_order_release);
            }
        }
    }
}

bool StarterInstrumentPlugin::isDrumKit() const
{
    if (!isSfzLoaded())
        return getPreset() == 3;

    // Banks don't say what they are, but they live in folders that do: SFZ/Drums/BlackPearl.
    auto place = getLoadedSfzFile();
    for (int level = 0; level < 6 && place != juce::File(); ++level) {
        const auto name = level == 0 ? place.getFileNameWithoutExtension() : place.getFileName();
        for (const auto* word : { "drum", "percussion", " kit", "-kit", "_kit" })
            if (name.containsIgnoreCase(word))
                return true;
        if (place.getParentDirectory() == place)
            break;
        place = place.getParentDirectory();
    }
    return false;
}

bool StarterInstrumentPlugin::hasNameForMidiNoteNumber(int note, int midiChannel, juce::String& name)
{
    if (midiChannel != 10 || !isSfzLoaded()) {
        if (!isDrumKit())
            return false;

        // A kit has names only for the drums it has.
        if (isSfzLoaded()) {
            const auto layout = sfzFileKeyLayout(getLoadedSfzFile());
            if (layout.valid && !layout.soundsAt(note + getSfzNoteOffset() + layout.noteOffset))
                return false;
        }
    }

    switch (note) {
        case 35: name = "Acoustic Kick"; return true;
        case 36: name = "Kick"; return true;
        case 37: name = "Rimshot"; return true;
        case 38: name = "Snare"; return true;
        case 39: name = "Clap"; return true;
        case 40: name = "Electric Snare"; return true;
        case 41:
        case 43: name = "Low Tom"; return true;
        case 42: name = "Closed Hat"; return true;
        case 44: name = "Pedal Hat"; return true;
        case 45:
        case 47: name = "Mid Tom"; return true;
        case 46: name = "Open Hat"; return true;
        case 48:
        case 50: name = "High Tom"; return true;
        case 49: name = "Crash"; return true;
        case 51: name = "Ride"; return true;
        case 52: name = "China Cymbal"; return true;
        case 53: name = "Ride Bell"; return true;
        case 54: name = "Tambourine"; return true;
        case 55: name = "Splash Cymbal"; return true;
        case 56: name = "Cowbell"; return true;
        case 57: name = "Crash 2"; return true;
        case 59: name = "Ride 2"; return true;
        case 70:
        case 82: name = "Shaker"; return true;
        default: return false;
    }
}

void StarterInstrumentPlugin::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property)
{
    if (tree == state && property == kPresetIndexProp) {
        const int clamped = std::clamp(static_cast<int>(state.getProperty(kPresetIndexProp, 0)),
                                       0,
                                       kNumBuiltInPresets - 1);
        activePreset.store(clamped, std::memory_order_release);
    }
    if (tree == state && property == kSfzNoteOffsetProp)
        sfzNoteOffsetSemitones.store(std::clamp(static_cast<int>(state.getProperty(kSfzNoteOffsetProp, 0)), -127, 127),
                                     std::memory_order_release);
    if (tree == state && property == kSfzGainDbProp)
        sfzGainLinear.store(sfzGainLinearFor(static_cast<float>(state.getProperty(kSfzGainDbProp, 0.0f))),
                            std::memory_order_release);
    te::Plugin::valueTreePropertyChanged(tree, property);
}

//==============================================================================
void StarterInstrumentPlugin::resetVoicesAudioThread() noexcept
{
    for (auto& voice : voices)
        voice.clear();

    liveVoiceCount.store(0, std::memory_order_relaxed);
    smoothersNeedSnap = true;
    sustainPedalDown = false;
    pitchBendTarget = 0.0f;
    pitchBendSmoothed = 0.0f;
    pitchBendRangeSemitones = bankBendRangeSemitones;
    rpnMsb = 127;
    rpnLsb = 127;
    modWheelTarget = 0.0f;
    modWheelSmoothed = 0.0f;
    expressionTarget = 1.0f;
    expressionSmoothed = 1.0f;
    cc74Target = 0.0f;
    cc74Smoothed = 0.0f;
    lfoPhase = 0.0;
}

void StarterInstrumentPlugin::releaseAllVoicesAudioThread(bool fastRelease) noexcept
{
    const float fastCoeff = expDecayCoeff(0.015, currentSampleRate);
    for (auto& voice : voices) {
        if (!voice.active)
            continue;
        voice.sustainedByPedal = false;
        voice.envStage = EnvStage::release;
        if (fastRelease)
            voice.releaseCoeff = fastCoeff;
    }
}

int StarterInstrumentPlugin::allocateVoiceIndex() noexcept
{
    // 1. An inactive voice.
    for (int i = 0; i < kMaxVoices; ++i) {
        if (!voices[static_cast<std::size_t>(i)].active)
            return i;
    }

    // 2. The oldest released voice. A voice already fading out counts as released.
    int oldestReleased = -1;
    std::uint64_t oldestReleasedAge = 0;
    for (int i = 0; i < kMaxVoices; ++i) {
        const auto& v = voices[static_cast<std::size_t>(i)];
        if ((v.envStage == EnvStage::release || v.fading) && (oldestReleased < 0 || v.age < oldestReleasedAge)) {
            oldestReleased = i;
            oldestReleasedAge = v.age;
        }
    }
    if (oldestReleased >= 0)
        return oldestReleased;

    // 3. The quietest held voice; among equally quiet voices, the oldest.
    int quietest = 0;
    for (int i = 1; i < kMaxVoices; ++i) {
        const auto& v = voices[static_cast<std::size_t>(i)];
        const auto& best = voices[static_cast<std::size_t>(quietest)];
        if (v.envLevel < best.envLevel - 1.0e-4f
            || (std::abs(v.envLevel - best.envLevel) <= 1.0e-4f && v.age < best.age)) {
            quietest = i;
        }
    }
    return quietest;
}

void StarterInstrumentPlugin::fadeOutVoiceAudioThread(Voice& voice, double fadeSec) noexcept
{
    if (voice.fading)
        return;

    voice.fading = true;
    voice.fadeGain = 1.0f;
    voice.fadeStep = static_cast<float>(1.0 / std::max(1.0, std::max(kChokeFadeSec, fadeSec) * currentSampleRate));
    voice.sustainedByPedal = false;
}

int StarterInstrumentPlugin::claimFadeSlotAudioThread() noexcept
{
    // An inactive spare first. When every spare is still fading, the one nearest silence is cut.
    int quietest = kMaxVoices;
    float lowestGain = 2.0f;
    for (int i = kMaxVoices; i < kMaxVoices + kFadeVoices; ++i) {
        const auto& spare = voices[static_cast<std::size_t>(i)];
        if (!spare.active)
            return i;
        if (spare.fadeGain < lowestGain) {
            lowestGain = spare.fadeGain;
            quietest = i;
        }
    }
    return quietest;
}

int StarterInstrumentPlugin::claimVoiceSlotAudioThread() noexcept
{
    const int index = allocateVoiceIndex();
    auto& victim = voices[static_cast<std::size_t>(index)];
    if (victim.active) {
        // The stolen voice is not cut: its copy fades out in a spare slot over 5 ms while the new note
        // takes its slot (dsp-spec 4). Spares are not counted, so only the victim leaves the count here.
        auto& spare = voices[static_cast<std::size_t>(claimFadeSlotAudioThread())];
        spare = victim;
        spare.spare = true;
        fadeOutVoiceAudioThread(spare);
        liveVoiceCount.fetch_sub(1, std::memory_order_relaxed);
    }
    victim.clear();
    return index;
}

void StarterInstrumentPlugin::fadeOutAllVoicesAudioThread() noexcept
{
    for (auto& voice : voices)
        if (voice.active)
            fadeOutVoiceAudioThread(voice);
}

void StarterInstrumentPlugin::startVoiceAudioThread(int midiNote,
                                                    float velocity,
                                                    int preset,
                                                    const SfzBank* bank) noexcept
{
    const int clampedNote = std::clamp(midiNote, 0, 127);
    const float clampedVel = std::clamp(velocity, 0.01f, 1.0f);
    // Check SFZ bank first when active. The bank's and the plugin's offsets move the note first (N6d),
    // and a note that leaves 0 to 127 is dropped.
    if (bank != nullptr && !bank->regions.empty()) {
        const int sounding = sfzSoundingNoteAudioThread(clampedNote, *bank);
        if (sounding >= 0)
            startSfzNoteAudioThread(sounding, clampedVel, bank);
        return;
    }

    const auto mode = static_cast<VoiceMode>(std::clamp(preset, 0, kNumBuiltInPresets - 1));

    if (mode == VoiceMode::electricBass) {
        startElectricBassVoiceAudioThread(clampedNote, clampedVel);
        return;
    }

    if (mode == VoiceMode::subSynthBass) {
        const float glideCoeff = decayCoeffToFloor(0.014, currentSampleRate);
        for (auto& existing : voices) {
            if (existing.active && existing.mode == VoiceMode::subSynthBass) {
                existing.sustainedByPedal = false;
                existing.envStage = EnvStage::release;
                existing.releaseCoeff = glideCoeff;
            }
        }
    }

    // In Studio Drum Kit, Closed Hat chokes any ringing Open Hat cleanly
    if (mode == VoiceMode::drumKit) {
        const int drumType = mapMidiNoteToDrumType(clampedNote);
        if (drumType == kDrumClosedHat) {
            for (auto& existing : voices) {
                if (existing.active && existing.mode == VoiceMode::drumKit && existing.drumType == kDrumOpenHat)
                    fadeOutVoiceAudioThread(existing);
            }
        }
    }

    const int idx = claimVoiceSlotAudioThread();
    auto& v = voices[static_cast<std::size_t>(idx)];

    v.clear();
    v.active = true;
    v.coreTest = oscillatorCoreTest.load(std::memory_order_relaxed);
    v.filterL.bypass = v.coreTest;
    v.filterR.bypass = v.coreTest;
    liveVoiceCount.fetch_add(1, std::memory_order_relaxed);
    v.mode = mode;
    v.midiNote = clampedNote;
    v.velocity = clampedVel;
    v.age = ++voiceAgeCounter;
    v.envStage = EnvStage::attack;
    v.envLevel = 0.0f;
    v.filterEnv = 1.0f;
    v.baseHz = midiNoteToHz(static_cast<double>(v.midiNote));

    const float keyPan = std::clamp(static_cast<float>(clampedNote - 60) * 0.012f, -0.35f, 0.35f);
    v.panLeft = computePanLeft(keyPan);
    v.panRight = computePanRight(keyPan);

    switch (mode) {
        case VoiceMode::electricPiano: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.003 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(2.1, currentSampleRate);
            v.sustainLevel = 0.10f;
            v.releaseCoeff = expDecayCoeff(0.28, currentSampleRate);
            break;
        }
        case VoiceMode::acousticKeys: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.004 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(2.4, currentSampleRate);
            v.sustainLevel = 0.07f;
            v.releaseCoeff = expDecayCoeff(0.32, currentSampleRate);
            break;
        }
        case VoiceMode::analogPad: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.22 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(0.65, currentSampleRate);
            v.sustainLevel = 0.78f;
            v.releaseCoeff = expDecayCoeff(0.85, currentSampleRate);
            v.phase2 = 0.31; // offset second oscillator phase to avoid initial cancellation
            break;
        }
        case VoiceMode::drumKit: {
            v.oneShot = true;
            v.drumType = mapMidiNoteToDrumType(clampedNote);
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.0012 * currentSampleRate));
            v.sustainLevel = 0.0f;
            v.panLeft = 0.7071f;
            v.panRight = 0.7071f;

            switch (v.drumType) {
                case kDrumKick:
                    v.decayCoeff = expDecayCoeff(0.30, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.08, currentSampleRate);
                    break;
                case kDrumSnare:
                    v.decayCoeff = expDecayCoeff(0.19, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.06, currentSampleRate);
                    break;
                case kDrumClap:
                    v.decayCoeff = expDecayCoeff(0.18, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.06, currentSampleRate);
                    break;
                case kDrumClosedHat:
                    v.decayCoeff = expDecayCoeff(0.055, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.02, currentSampleRate);
                    v.panLeft = computePanLeft(-0.18f);
                    v.panRight = computePanRight(-0.18f);
                    break;
                case kDrumOpenHat:
                    v.decayCoeff = expDecayCoeff(0.42, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.04, currentSampleRate);
                    v.panLeft = computePanLeft(-0.18f);
                    v.panRight = computePanRight(-0.18f);
                    break;
                case kDrumCrash:
                    v.decayCoeff = expDecayCoeff(1.45, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.25, currentSampleRate);
                    v.panLeft = computePanLeft(0.22f);
                    v.panRight = computePanRight(0.22f);
                    break;
                case kDrumRide:
                    v.decayCoeff = expDecayCoeff(0.95, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.20, currentSampleRate);
                    v.panLeft = computePanLeft(0.25f);
                    v.panRight = computePanRight(0.25f);
                    break;
                case kDrumRim:
                    v.decayCoeff = expDecayCoeff(0.045, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.02, currentSampleRate);
                    break;
                case kDrumTambourine:
                    v.decayCoeff = expDecayCoeff(0.24, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.06, currentSampleRate);
                    v.panLeft = computePanLeft(0.18f);
                    v.panRight = computePanRight(0.18f);
                    break;
                case kDrumShaker:
                    v.decayCoeff = expDecayCoeff(0.14, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.04, currentSampleRate);
                    v.panLeft = computePanLeft(-0.22f);
                    v.panRight = computePanRight(-0.22f);
                    break;
                case kDrumChina:
                    v.decayCoeff = expDecayCoeff(1.15, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.22, currentSampleRate);
                    v.panLeft = computePanLeft(-0.26f);
                    v.panRight = computePanRight(-0.26f);
                    break;
                case kDrumCowbell:
                    v.decayCoeff = expDecayCoeff(0.26, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.05, currentSampleRate);
                    v.panLeft = computePanLeft(0.12f);
                    v.panRight = computePanRight(0.12f);
                    break;
                case kDrumLowTom:
                    v.decayCoeff = expDecayCoeff(0.34, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.08, currentSampleRate);
                    v.panLeft = computePanLeft(0.25f);
                    v.panRight = computePanRight(0.25f);
                    break;
                case kDrumMidTom:
                    v.decayCoeff = expDecayCoeff(0.28, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.08, currentSampleRate);
                    v.panLeft = computePanLeft(0.05f);
                    v.panRight = computePanRight(0.05f);
                    break;
                case kDrumHighTom:
                default:
                    v.decayCoeff = expDecayCoeff(0.24, currentSampleRate);
                    v.releaseCoeff = expDecayCoeff(0.08, currentSampleRate);
                    v.panLeft = computePanLeft(-0.22f);
                    v.panRight = computePanRight(-0.22f);
                    break;
            }
            break;
        }
        case VoiceMode::wurliReed: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.0025 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(1.65, currentSampleRate);
            v.sustainLevel = 0.08f;
            v.releaseCoeff = expDecayCoeff(0.22, currentSampleRate);
            break;
        }
        case VoiceMode::drawbarOrgan: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.004 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(0.04, currentSampleRate);
            v.sustainLevel = 0.92f;
            v.releaseCoeff = expDecayCoeff(0.06, currentSampleRate);
            break;
        }
        case VoiceMode::funkyClav: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.0015 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(0.75, currentSampleRate);
            v.sustainLevel = 0.05f;
            v.releaseCoeff = expDecayCoeff(0.10, currentSampleRate);
            break;
        }
        case VoiceMode::polySawPad: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.28 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(0.85, currentSampleRate);
            v.sustainLevel = 0.82f;
            v.releaseCoeff = expDecayCoeff(0.95, currentSampleRate);
            v.phase2 = 0.27;
            v.phase3 = 0.63;
            break;
        }
        case VoiceMode::junoBrass: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.025 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(0.45, currentSampleRate);
            v.sustainLevel = 0.62f;
            v.releaseCoeff = expDecayCoeff(0.26, currentSampleRate);
            v.phase2 = 0.41;
            break;
        }
        case VoiceMode::subSynthBass: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.002 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(0.55, currentSampleRate);
            v.sustainLevel = 0.65f;
            v.releaseCoeff = decayCoeffToFloor(0.090, currentSampleRate);
            v.panLeft = computePanLeft(0.0f);
            v.panRight = computePanRight(0.0f);
            break;
        }
        case VoiceMode::pluckedNylon: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.002 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(1.35, currentSampleRate);
            v.sustainLevel = 0.02f;
            v.releaseCoeff = expDecayCoeff(0.18, currentSampleRate);
            break;
        }
        case VoiceMode::ensembleStrings: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.18 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(0.90, currentSampleRate);
            v.sustainLevel = 0.85f;
            v.releaseCoeff = expDecayCoeff(0.65, currentSampleRate);
            v.phase2 = 0.19;
            v.phase3 = 0.57;
            break;
        }
        case VoiceMode::brassSection: {
            v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.042 * currentSampleRate));
            v.decayCoeff = expDecayCoeff(0.50, currentSampleRate);
            v.sustainLevel = 0.72f;
            v.releaseCoeff = expDecayCoeff(0.22, currentSampleRate);
            v.phase2 = 0.37;
            break;
        }
        case VoiceMode::sfzSample:
        case VoiceMode::electricBass:
            break;
    }

    // Apply Perform / Shape envelope scaling around neutral 1.0f defaults.
    if (v.mode != VoiceMode::sfzSample) {
        const float atkScale = envAttackParam != nullptr ? std::clamp(envAttackParam->getCurrentValue(), 0.1f, 4.0f) : 1.0f;
        const float decScale = envDecayParam != nullptr ? std::clamp(envDecayParam->getCurrentValue(), 0.1f, 4.0f) : 1.0f;
        const float susScale = envSustainParam != nullptr ? std::clamp(envSustainParam->getCurrentValue(), 0.0f, 2.0f) : 1.0f;
        const float relScale = envReleaseParam != nullptr ? std::clamp(envReleaseParam->getCurrentValue(), 0.1f, 4.0f) : 1.0f;
        if (std::abs(atkScale - 1.0f) > 1.0e-3f)
            v.attackRate = std::clamp(v.attackRate / atkScale, 1.0e-6f, 1.0f);
        if (std::abs(decScale - 1.0f) > 1.0e-3f)
            v.decayCoeff = static_cast<float>(std::pow(static_cast<double>(v.decayCoeff), 1.0 / static_cast<double>(decScale)));
        if (std::abs(susScale - 1.0f) > 1.0e-3f)
            v.sustainLevel = std::clamp(v.sustainLevel * susScale, 0.0f, 1.0f);
        if (std::abs(relScale - 1.0f) > 1.0e-3f)
            v.releaseCoeff = static_cast<float>(std::pow(static_cast<double>(v.releaseCoeff), 1.0 / static_cast<double>(relScale)));
    }
}

float StarterInstrumentPlugin::nextRandomUnitAudioThread() noexcept
{
    // xorshift32: one step per call, never allocates, seeded per bank switch.
    std::uint32_t x = randomState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    randomState = (x != 0u) ? x : 0x2545F491u;
    return static_cast<float>(randomState >> 8) * (1.0f / 16777216.0f);
}

int StarterInstrumentPlugin::sfzSoundingNoteAudioThread(int incomingNote, const SfzBank& bank) const noexcept
{
    const int sounding = incomingNote + bank.controlNoteOffset
                         + sfzNoteOffsetSemitones.load(std::memory_order_acquire);
    return (sounding >= 0 && sounding <= 127) ? sounding : -1;
}

void StarterInstrumentPlugin::recordNoteVelocityAudioThread(int midiNote, float velocity, const SfzBank* bank) noexcept
{
    const int note = std::clamp(midiNote, 0, 127);
    const int vel7 = std::clamp(static_cast<int>(std::lround(velocity * 127.0f)), 1, 127);
    lastNoteVelocity[static_cast<std::size_t>(note)] = static_cast<std::uint8_t>(vel7);
    // The stop path maps the incoming note through the same offset before reading the velocity,
    // so a loaded bank stores it under the sounding key as well.
    if (bank != nullptr && !bank->regions.empty()) {
        const int sounding = sfzSoundingNoteAudioThread(note, *bank);
        if (sounding >= 0)
            lastNoteVelocity[static_cast<std::size_t>(sounding)] = static_cast<std::uint8_t>(vel7);
    }
}

void StarterInstrumentPlugin::startSfzNoteAudioThread(int midiNote, float velocity, const SfzBank* bank) noexcept
{
    // Keyswitch notes select an articulation and never sound.
    if (bank->swLow >= 0 && midiNote >= bank->swLow && midiNote <= bank->swHigh) {
        activeKeyswitch = midiNote;
        return;
    }

    const int vel7 = std::clamp(static_cast<int>(std::lround(velocity * 127.0f)), 1, 127);
    const auto& candidates = bank->keyRegions[static_cast<std::size_t>(midiNote)];
    lastNoteOnCandidates.store(static_cast<int>(candidates.size()), std::memory_order_relaxed);

    // Decided once per note on, so every region of this note sees the same draw and round robin slot.
    const float randomDraw = nextRandomUnitAudioThread();
    const std::uint32_t sequenceSlot = roundRobinCounter[static_cast<std::size_t>(midiNote)];
    // Voices started by this note get a larger age, so the choke below never touches them.
    const std::uint64_t ageBeforeNote = voiceAgeCounter;
    bool sequenced = false;

    for (const int regionIndex : candidates) {
        if (regionIndex < 0 || regionIndex >= static_cast<int>(bank->regions.size()))
            continue;

        const auto& reg = bank->regions[static_cast<std::size_t>(regionIndex)];
        const bool hasAudio = viewOf(reg).frames > 0;
        if (reg.releaseTrigger || !hasAudio)
            continue;
        if (vel7 < reg.loVel || vel7 > reg.hiVel)
            continue;
        if (randomDraw < reg.loRand || randomDraw >= reg.hiRand)
            continue;

        if (reg.seqLength > 1) {
            sequenced = true;
            const int position = static_cast<int>(sequenceSlot % static_cast<std::uint32_t>(reg.seqLength)) + 1;
            if (position != reg.seqPosition)
                continue;
        }

        if (reg.swLast >= 0 && activeKeyswitch != reg.swLast)
            continue;

        bool gatesOpen = true;
        for (const auto& gate : reg.ccGates) {
            const int value = ccState[static_cast<std::size_t>(gate.cc)];
            if (value < gate.lo || value > gate.hi) {
                gatesOpen = false;
                break;
            }
        }
        if (!gatesOpen)
            continue;

        if (reg.group > 0)
            chokeSfzGroupAudioThread(reg.group, ageBeforeNote, bank);

        startSfzRegionVoiceAudioThread(midiNote, velocity, regionIndex, bank, ageBeforeNote);
    }

    if (sequenced)
        roundRobinCounter[static_cast<std::size_t>(midiNote)] = sequenceSlot + 1u;
}

void StarterInstrumentPlugin::chokeSfzGroupAudioThread(int group, std::uint64_t maxAge, const SfzBank* bank) noexcept
{
    // A voice whose region has off_by equal to this group fades out linearly over its region's off_mode
    // time (dsp-spec 4). Nothing is hard stopped.
    const auto bankGeneration = publishedBankGeneration.load(std::memory_order_acquire);

    for (auto& v : voices) {
        if (!v.active || v.fading || v.mode != VoiceMode::sfzSample || v.age > maxAge
            || v.sfzBankGen != bankGeneration)
            continue;

        if (v.sfzRegionIndex < 0 || v.sfzRegionIndex >= static_cast<int>(bank->regions.size()))
            continue;

        const auto& victim = bank->regions[static_cast<std::size_t>(v.sfzRegionIndex)];
        if (victim.offBy != group)
            continue;

        // The region's own off_mode sets the fade: fast 5 ms, normal 40 ms, SF2 exclusive class 8 ms.
        fadeOutVoiceAudioThread(v, static_cast<double>(victim.offFadeSec));
    }
}

void StarterInstrumentPlugin::startSfzRegionVoiceAudioThread(int midiNote,
                                                             float velocity,
                                                             int regionIndex,
                                                             const SfzBank* bank,
                                                             std::uint64_t maxAge) noexcept
{
    if (bank == nullptr || regionIndex < 0
        || regionIndex >= static_cast<int>(bank->regions.size()))
        return;

    const auto& reg = bank->regions[static_cast<std::size_t>(regionIndex)];
    const auto view = viewOf(reg);
    if (view.frames <= 0)
        return;

    auto evalCc = [&](const CcMod& mod) noexcept {
        const float ccNorm = static_cast<float>(ccState[static_cast<std::size_t>(mod.cc)]) * (1.0f / 127.0f);
        return mod.amount * sfzCcCurveValue(mod.curve, ccNorm);
    };

    float volumeOffsetDb = 0.0f;
    for (const auto& mod : reg.ccVolume)
        volumeOffsetDb += evalCc(mod);

    float panOffset = 0.0f;
    for (const auto& mod : reg.ccPan)
        panOffset += evalCc(mod) * 0.01f;

    float ampScale = 1.0f;
    if (!reg.ccAmplitude.empty()) {
        for (const auto& mod : reg.ccAmplitude)
            ampScale *= std::clamp(evalCc(mod) * 0.01f, 0.0f, 2.0f);
    }

    float veltrackPct = reg.ampVeltrack;
    for (const auto& mod : reg.ccVeltrack)
        veltrackPct += evalCc(mod);
    const float veltrack = std::clamp(veltrackPct, -100.0f, 100.0f) * 0.01f;

    float releaseSec = reg.releaseSec;
    for (const auto& mod : reg.ccRelease)
        releaseSec += evalCc(mod);
    releaseSec = std::clamp(releaseSec, 0.005f, 20.0f);

    float tuneOffsetCents = 0.0f;
    for (const auto& mod : reg.ccTune)
        tuneOffsetCents += evalCc(mod);

    // SFZ spec velocity response: the curve (velocity squared unless amp_velcurve says otherwise) is
    // weighted by amp_veltrack. A negative veltrack inverts the response.
    const float clampedVel = std::clamp(velocity, 0.01f, 1.0f);
    const int velIndex = std::clamp(static_cast<int>(std::lround(clampedVel * 127.0f)), 1, 127);
    const auto& velTables = *reg.velTables;
    const float velCurve = velTables.curve[static_cast<std::size_t>(velIndex)];
    const float velGain = veltrack >= 0.0f ? 1.0f - veltrack * (1.0f - velCurve)
                                           : -veltrack * (1.0f - velCurve);
    const float velFade = velTables.fade[static_cast<std::size_t>(velIndex)];

    // K2: note_polyphony. The oldest sounding voices of this note beyond the limit fade out over 5 ms.
    // Only voices started before this note on count (dsp-spec 4), and a voice already fading is not sounding.
    if (reg.notePolyphony > 0) {
        int sounding = 0;
        for (const auto& other : voices)
            if (other.active && !other.fading && !other.spare && other.mode == VoiceMode::sfzSample
                && other.midiNote == midiNote && other.envStage != EnvStage::release && other.age <= maxAge)
                ++sounding;
        while (sounding >= reg.notePolyphony) {
            Voice* oldest = nullptr;
            for (auto& other : voices)
                if (other.active && !other.fading && !other.spare && other.mode == VoiceMode::sfzSample
                    && other.midiNote == midiNote && other.envStage != EnvStage::release
                    && other.age <= maxAge && (oldest == nullptr || other.age < oldest->age))
                    oldest = &other;
            if (oldest == nullptr)
                break;
            fadeOutVoiceAudioThread(*oldest);
            --sounding;
        }
    }

    const int idx = claimVoiceSlotAudioThread();
    auto& v = voices[static_cast<std::size_t>(idx)];

    v.clear();
    v.active = true;
    liveVoiceCount.fetch_add(1, std::memory_order_relaxed);
    v.mode = VoiceMode::sfzSample;
    v.midiNote = midiNote;
    v.velocity = velGain;
    v.age = ++voiceAgeCounter;
    v.sfzBankGen = publishedBankGeneration.load(std::memory_order_acquire);
    v.sfzRegionIndex = regionIndex;
    // The sample step is (bank rate / engine rate) times the note's shift from the
    // region key centre, fixed for the life of the voice. The render loop only
    // multiplies it by the pitch bend.
    v.baseHz = 0.0;
    const double semitoneShift = static_cast<double>(midiNote - reg.pitchKeycenter)
                                 + static_cast<double>(reg.tuneCents + tuneOffsetCents) / 100.0;
    v.sfzRateBase = (reg.sampleRate * invSampleRate)
                    * std::pow(2.0, semitoneShift / 12.0);
    v.oneShot = reg.oneShot || reg.releaseTrigger;
    // The patch level (sfzGainDb) is fixed at note on with the region gain; at 0 dB it is exactly 1.
    v.sfzGain = ((volumeOffsetDb != 0.0f)
                     ? reg.gainLinear * juce::Decibels::decibelsToGain(volumeOffsetDb)
                     : reg.gainLinear)
                * ampScale * velFade * sfzGainLinear.load(std::memory_order_relaxed);
    v.envStage = EnvStage::attack;
    v.envLevel = 0.0f;
    v.attackRate = static_cast<float>(1.0 / std::max(1.0, static_cast<double>(reg.attackSec) * currentSampleRate));
    if (reg.sustainGain < 0.999f) {
        // K2: with no ampeg_decay SFZ goes straight to the sustain level; 2 ms avoids a click.
        v.decayCoeff = expDecayCoeff(std::max(0.002, static_cast<double>(reg.decaySec)), currentSampleRate);
        v.sustainLevel = std::clamp(reg.sustainGain, 0.0f, 1.0f);
    } else {
        v.decayCoeff = 1.0f;
        v.sustainLevel = 1.0f;
    }
    v.releaseCoeff = expDecayCoeff(static_cast<double>(releaseSec), currentSampleRate);
    const float pan = std::clamp(reg.pan + panOffset, -1.0f, 1.0f);
    v.panLeft = computePanLeft(pan);
    v.panRight = computePanRight(pan);

    // K2: envelope delay and hold, sample offset and the per-voice filter.
    v.envDelaySamples = static_cast<int>(std::lround(static_cast<double>(reg.delaySec) * currentSampleRate));
    v.envHoldSamples = static_cast<int>(std::lround(static_cast<double>(reg.holdSec) * currentSampleRate));
    v.samplePos = static_cast<double>(std::clamp(reg.offsetFrames, 0, std::max(0, view.frames - 2)));
    v.sampleLooped = false;
    v.sfzFilterType = (reg.filterType > 0 && reg.cutoffHz > 0.0f) ? reg.filterType : 0;
    if (v.sfzFilterType > 0) {
        v.sfzCutoffHz = reg.cutoffHz * std::pow(2.0f, reg.filVeltrackCents * clampedVel / 1200.0f);
        // cutoff_onccN moves the cutoff by cents at note on, from the controller's current value (set_ccN
        // by default). It no longer bypasses the filter (dsp-spec 4).
        float cutoffCents = 0.0f;
        for (const auto& mod : reg.ccCutoff)
            cutoffCents += evalCc(mod);
        v.sfzCutoffHz *= std::pow(2.0f, cutoffCents / 1200.0f);
        v.sfzFilterQ = std::clamp(0.7071f * juce::Decibels::decibelsToGain(reg.resonanceDb), 0.35f, 8.0f);
        // A low pass at or above 0.4 of the sample rate (cutoff=22050 in some GM banks) is open.
        if (v.sfzFilterType == 1 && v.sfzCutoffHz >= 0.4f * static_cast<float>(currentSampleRate))
            v.sfzFilterType = 0;
    }
}

void StarterInstrumentPlugin::startElectricBassVoiceAudioThread(int midiNote, float velocity) noexcept
{
    // Monophonic: every ringing bass voice fades out over about 12 ms when a new note starts.
    const float glideCoeff = decayCoeffToFloor(0.012, currentSampleRate);
    for (auto& existing : voices) {
        if (existing.active && existing.mode == VoiceMode::electricBass) {
            existing.sustainedByPedal = false;
            existing.envStage = EnvStage::release;
            existing.releaseCoeff = glideCoeff;
        }
    }

    const float clampedVel = std::clamp(velocity, 0.01f, 1.0f);
    const int idx = claimVoiceSlotAudioThread();
    auto& v = voices[static_cast<std::size_t>(idx)];

    v.clear();
    v.active = true;
    liveVoiceCount.fetch_add(1, std::memory_order_relaxed);
    v.mode = VoiceMode::electricBass;
    v.midiNote = midiNote;
    v.velocity = clampedVel;
    v.age = ++voiceAgeCounter;
    v.envStage = EnvStage::attack;
    v.envLevel = 0.0f;
    v.filterEnv = 1.0f;
    v.baseHz = midiNoteToHz(static_cast<double>(v.midiNote));
    // 2 ms attack, then a finger-bass decay of 30 dB over 1.8 s while held, and an 80 ms release.
    v.attackRate = static_cast<float>(1.0 / std::max(1.0, 0.002 * currentSampleRate));
    v.decayCoeff = decayCoeffForDb(1.8, currentSampleRate, 30.0);
    v.sustainLevel = 0.0f;
    v.releaseCoeff = decayCoeffToFloor(0.080, currentSampleRate);
    v.panLeft = computePanLeft(0.0f);
    v.panRight = computePanRight(0.0f);
}

void StarterInstrumentPlugin::startReleaseVoicesAudioThread(int midiNote, const SfzBank* bank) noexcept
{
    if (bank == nullptr || midiNote < 0 || midiNote > 127)
        return;

    const int vel7 = std::clamp(static_cast<int>(lastNoteVelocity[static_cast<std::size_t>(midiNote)]), 1, 127);
    const float velocity = static_cast<float>(vel7) * (1.0f / 127.0f);
    for (const int regionIndex : bank->keyRegions[static_cast<std::size_t>(midiNote)]) {
        if (regionIndex < 0 || regionIndex >= static_cast<int>(bank->regions.size()))
            continue;

        const auto& reg = bank->regions[static_cast<std::size_t>(regionIndex)];
        if (reg.releaseTrigger && vel7 >= reg.loVel && vel7 <= reg.hiVel)
            startSfzRegionVoiceAudioThread(midiNote, velocity, regionIndex, bank, voiceAgeCounter);
    }
}

void StarterInstrumentPlugin::markVoiceActive(Voice& voice) noexcept
{
    if (!voice.active)
        liveVoiceCount.fetch_add(1, std::memory_order_relaxed);
}

void StarterInstrumentPlugin::deactivateVoice(Voice& voice) noexcept
{
    if (voice.active) {
        voice.active = false;
        if (!voice.spare)
            liveVoiceCount.fetch_sub(1, std::memory_order_relaxed);
    }
}

void StarterInstrumentPlugin::stopNoteAudioThread(int midiNote, const SfzBank* bank) noexcept
{
    if (bank != nullptr && !bank->regions.empty()) {
        // The note off takes the same offset as its note on, so it finds the same voices (N6d).
        midiNote = sfzSoundingNoteAudioThread(midiNote, *bank);
        if (midiNote < 0)
            return;
    }

    // A one-shot attack ignores the note off but still counts as sounding for rt_dead.
    bool attackSounding = false;
    for (auto& v : voices) {
        // A voice already fading out has no note to release.
        if (!v.active || v.fading || v.midiNote != midiNote)
            continue;

        attackSounding = true;
        if (v.oneShot)
            continue;

        if (sustainPedalDown) {
            v.sustainedByPedal = true;
        } else {
            v.sustainedByPedal = false;
            v.envStage = EnvStage::release;
        }
    }

    if (!sustainPedalDown && bank != nullptr) {
        const int vel7 = std::clamp(static_cast<int>(lastNoteVelocity[static_cast<std::size_t>(midiNote)]), 1, 127);
        const float velocity = static_cast<float>(vel7) * (1.0f / 127.0f);
        const auto& keyRegions = bank->keyRegions[static_cast<std::size_t>(midiNote)];

        // rt_dead=off skips the release when the key's attack has died. A key with no attack
        // region at all (a release-only key, key-off noise) has no attack to wait for, so its
        // release always plays; requiring a stopped voice silenced it (regression from 30e2910).
        bool keyHasAttack = false;
        for (const int regionIndex : keyRegions) {
            if (regionIndex < 0 || regionIndex >= static_cast<int>(bank->regions.size()))
                continue;
            const auto& reg = bank->regions[static_cast<std::size_t>(regionIndex)];
            if (!reg.releaseTrigger && vel7 >= reg.loVel && vel7 <= reg.hiVel) {
                keyHasAttack = true;
                break;
            }
        }

        for (const int regionIndex : keyRegions) {
            if (regionIndex < 0 || regionIndex >= static_cast<int>(bank->regions.size()))
                continue;
            const auto& reg = bank->regions[static_cast<std::size_t>(regionIndex)];
            if (reg.releaseTrigger && (attackSounding || reg.rtDead || !keyHasAttack)
                && vel7 >= reg.loVel && vel7 <= reg.hiVel)
                startSfzRegionVoiceAudioThread(midiNote, velocity, regionIndex, bank, voiceAgeCounter);
        }
    }
}

void StarterInstrumentPlugin::handleMidiMessageAudioThread(const juce::MidiMessage& msg,
                                                           int preset,
                                                           const SfzBank* bank) noexcept
{
    if (msg.isNoteOn()) {
        recordNoteVelocityAudioThread(msg.getNoteNumber(), msg.getFloatVelocity(), bank);
        startVoiceAudioThread(msg.getNoteNumber(), msg.getFloatVelocity(), preset, bank);
    } else if (msg.isNoteOff()) {
        stopNoteAudioThread(msg.getNoteNumber(), bank);
    } else if (msg.isPitchWheel()) {
        const float norm = (static_cast<float>(msg.getPitchWheelValue()) - 8192.0f) * (1.0f / 8192.0f);
        pitchBendTarget = std::clamp(norm, -1.0f, 1.0f) * pitchBendRangeSemitones;
    } else if (msg.isController()) {
        const int cc = std::clamp(msg.getControllerNumber(), 0, 127);
        const int val = std::clamp(msg.getControllerValue(), 0, 127);
        ccState[static_cast<std::size_t>(cc)] = static_cast<std::uint8_t>(val);
        if (cc == 64) {
            const bool down = (val >= 64);
            if (sustainPedalDown && !down) {
                bool releasedNotes[128] {};
                for (auto& v : voices) {
                    if (v.active && v.sustainedByPedal) {
                        v.sustainedByPedal = false;
                        v.envStage = EnvStage::release;
                        if (v.midiNote >= 0 && v.midiNote < 128)
                            releasedNotes[v.midiNote] = true;
                    }
                }
                sustainPedalDown = false;
                for (int n = 0; n < 128; ++n)
                    if (releasedNotes[n])
                        startReleaseVoicesAudioThread(n, bank);
            } else {
                sustainPedalDown = down;
            }
        } else if (cc == 1) {
            modWheelTarget = std::clamp(static_cast<float>(val) * (1.0f / 127.0f), 0.0f, 1.0f);
        } else if (cc == 11) {
            expressionTarget = std::clamp(static_cast<float>(val) * (1.0f / 127.0f), 0.0f, 1.0f);
        } else if (cc == 74) {
            cc74Target = std::clamp((static_cast<float>(val) - 64.0f) * (1.0f / 63.0f), -1.0f, 1.0f) * 2.5f;
        } else if (cc == 101) {
            rpnMsb = val;
        } else if (cc == 100) {
            rpnLsb = val;
        } else if (cc == 6 && rpnMsb == 0 && rpnLsb == 0) {
            pitchBendRangeSemitones = static_cast<float>(std::clamp(val, 1, 24));
        } else if (cc == kChokeController && val == 127) {
            // Kantus choke (dsp-spec 4): every sounding voice fades out over 5 ms. KitPadFilterPlugin sends it
            // for a sibling pad's choke. It is not CC 120, which stays a hard clear.
            fadeOutAllVoicesAudioThread();
        } else if (cc == 120) {
            resetVoicesAudioThread();
        } else if (cc == 123) {
            releaseAllVoicesAudioThread(false);
        }
    } else if (msg.isAllNotesOff()) {
        releaseAllVoicesAudioThread(false);
    } else if (msg.isAllSoundOff()) {
        resetVoicesAudioThread();
    }
}

void StarterInstrumentPlugin::renderVoiceSample(Voice& v,
                                                const SfzBank* bank,
                                                std::uint32_t bankGeneration,
                                                const BlockParams& params,
                                                float pitchBendRatio,
                                                float modWheelAmount,
                                                float vibratoSin,
                                                float tremoloLfo,
                                                float& outL,
                                                float& outR) noexcept
{
    const double invSr = invSampleRate;
    v.elapsedSeconds += invSr;

    tests::countVoiceSample();

    // Advance ADSR envelope. The T6 core test holds it at 1.
    if (v.coreTest)
        v.envLevel = 1.0f;
    else switch (v.envStage) {
        case EnvStage::idle:
            deactivateVoice(v);
            return;
        case EnvStage::attack:
            // K2: ampeg_delay holds the envelope shut, ampeg_hold keeps it open at the top.
            if (v.envDelaySamples > 0) {
                --v.envDelaySamples;
                break;
            }
            if (v.envLevel < 1.0f) {
                v.envLevel += v.attackRate;
                if (v.envLevel < 1.0f)
                    break;
                v.envLevel = 1.0f;
            }
            if (v.envHoldSamples > 0) {
                --v.envHoldSamples;
                break;
            }
            v.envStage = EnvStage::decay;
            break;
        case EnvStage::decay:
            v.envLevel = v.sustainLevel + (v.envLevel - v.sustainLevel) * v.decayCoeff;
            if (v.oneShot) {
                if (v.envLevel < 1.0e-4f) {
                    v.envLevel = 0.0f;
                    v.envStage = EnvStage::idle;
                    deactivateVoice(v);
                    return;
                }
            } else if (std::abs(v.envLevel - v.sustainLevel) < 1.0e-4f) {
                v.envLevel = v.sustainLevel;
                v.envStage = EnvStage::sustain;
            }
            break;
        case EnvStage::sustain:
            if (v.sustainLevel <= 1.0e-5f) {
                v.envLevel = 0.0f;
                v.envStage = EnvStage::idle;
                deactivateVoice(v);
                return;
            }
            break;
        case EnvStage::release:
            v.envLevel *= v.releaseCoeff;
            if (v.envLevel < 1.0e-5f) {
                v.envLevel = 0.0f;
                v.envStage = EnvStage::idle;
                deactivateVoice(v);
                return;
            }
            break;
    }

    const float srF = static_cast<float>(currentSampleRate);
    float sampleL = 0.0f;
    float sampleR = 0.0f;

    switch (v.mode) {
        case VoiceMode::electricPiano: {
            const double vibratoRatio = 1.0 + static_cast<double>(vibratoSin * modWheelAmount * 0.008f);
            const double freq = v.baseHz * static_cast<double>(pitchBendRatio) * vibratoRatio;
            const double inc = freq * invSr;
            v.phase1 += inc;
            if (v.phase1 >= 1.0)
                v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc * 7.0; // Rhodes tine bell partial
            if (v.phase2 >= 1.0)
                v.phase2 -= std::floor(v.phase2);
            v.phase3 += inc * 2.0; // Warm 2nd harmonic body
            if (v.phase3 >= 1.0)
                v.phase3 -= std::floor(v.phase3);

            const float tineEnv = static_cast<float>(std::exp(-v.elapsedSeconds * 11.5));
            const float bodyModEnv = static_cast<float>(std::exp(-v.elapsedSeconds * 2.2));
            const float velBright = v.velocity * v.velocity;
            // Each partial fades before it can alias (dsp-spec 2). The 7x tine partial is the one that reaches
            // Nyquist first.
            const float gain1 = partialFadeGain(freq, currentSampleRate);
            const float gain2 = partialFadeGain(freq * 2.0, currentSampleRate);
            const float gain7 = partialFadeGain(freq * 7.0, currentSampleRate);
            const float sinPhase2 = static_cast<float>(std::sin(v.phase2 * kTwoPi));
            const float tineMod = sinPhase2 * (0.20f + 1.15f * velBright) * tineEnv * gain7;
            const float bodyMod = static_cast<float>(std::sin(v.phase3 * kTwoPi)) * (0.18f + 0.55f * v.velocity) * bodyModEnv * gain2;

            const float carrier = static_cast<float>(std::sin(v.phase1 * kTwoPi + static_cast<double>(tineMod + bodyMod))) * gain1;
            const float tineClick = sinPhase2 * 0.14f * velBright * tineEnv * gain7;
            const float tremolo = 1.0f - (0.35f * modWheelAmount * (0.5f - 0.5f * tremoloLfo));
            const float amp = v.envLevel * velocityGain(v.velocity, 0.80f) * 0.42f * tremolo;

            const float mono = (carrier + tineClick) * amp;
            sampleL = mono * v.panLeft;
            sampleR = mono * v.panRight;
            break;
        }

        case VoiceMode::acousticKeys: {
            const double vibratoRatio = 1.0 + static_cast<double>(vibratoSin * modWheelAmount * 0.010f);
            const double baseFreq = v.baseHz * static_cast<double>(pitchBendRatio) * vibratoRatio;
            const double inc1 = baseFreq * invSr;
            const double inc2 = (baseFreq * 1.00045) * invSr; // subtle unison string warmth

            v.phase1 += inc1;
            if (v.phase1 >= 1.0)
                v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc2;
            if (v.phase2 >= 1.0)
                v.phase2 -= std::floor(v.phase2);

            const double p1 = v.phase1 * kTwoPi;
            const double p2 = v.phase2 * kTwoPi;

            // Warm harmonic series with natural high-partial rolloff
            // Each partial fades before Nyquist (dsp-spec 2).
            const double sr = currentSampleRate;
            const float str1 = static_cast<float>(
                std::sin(p1) * 0.58 * partialFadeGain(baseFreq, sr)
                + std::sin(2.0 * p1) * 0.27 * partialFadeGain(2.0 * baseFreq, sr)
                + std::sin(3.0 * p1) * 0.12 * partialFadeGain(3.0 * baseFreq, sr)
                + std::sin(4.0 * p1) * 0.05 * partialFadeGain(4.0 * baseFreq, sr));
            const double baseFreq2 = baseFreq * 1.00045;
            const float str2 = static_cast<float>(
                std::sin(p2) * 0.52 * partialFadeGain(baseFreq2, sr)
                + std::sin(2.0 * p2) * 0.22 * partialFadeGain(2.0 * baseFreq2, sr)
                + std::sin(3.0 * p2) * 0.08 * partialFadeGain(3.0 * baseFreq2, sr));

            // Soft wooden hammer attack burst
            const float hammerEnv = static_cast<float>(std::exp(-v.elapsedSeconds * 140.0));
            const float hammer = v.nextNoise() * hammerEnv * (0.06f + 0.16f * v.velocity);

            const float raw = (str1 * 0.60f + str2 * 0.40f + hammer);
            const float cutoffDecay = static_cast<float>(std::exp(-v.elapsedSeconds * 1.65));
            const float keyTrack = static_cast<float>(std::min(baseFreq * 2.5, 4500.0));
            const float cutoffHz = 550.0f + keyTrack + (1200.0f + 5600.0f * v.velocity * v.velocity) * cutoffDecay;

            float lp = 0.0f, bp = 0.0f, hp = 0.0f;
            v.filterL.process(raw, cutoffHz, 0.72f, srF, lp, bp, hp);

            const float amp = v.envLevel * velocityGain(v.velocity, 0.78f) * 0.44f;
            sampleL = lp * amp * v.panLeft;
            sampleR = lp * amp * v.panRight;
            break;
        }

        case VoiceMode::analogPad: {
            const double vibratoRatio = 1.0 + static_cast<double>(vibratoSin * (0.002f + modWheelAmount * 0.012f));
            const double baseFreq = v.baseHz * static_cast<double>(pitchBendRatio) * vibratoRatio;

            // Symmetrically detuned dual oscillators (+7 / -7 cents) + sub octave
            const double inc1 = (baseFreq * 1.00405) * invSr;
            const double inc2 = (baseFreq * 0.99596) * invSr;
            const double incSub = (baseFreq * 0.5) * invSr;

            v.phase1 += inc1;
            if (v.phase1 >= 1.0)
                v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc2;
            if (v.phase2 >= 1.0)
                v.phase2 -= std::floor(v.phase2);
            v.phase3 += incSub;
            if (v.phase3 >= 1.0)
                v.phase3 -= std::floor(v.phase3);

            const float saw1 = static_cast<float>(2.0 * v.phase1 - 1.0) - polyBlep(v.phase1, inc1);
            const float saw2 = static_cast<float>(2.0 * v.phase2 - 1.0) - polyBlep(v.phase2, inc2);
            const float tri1 = 1.0f - 4.0f * std::abs(static_cast<float>(v.phase1) - 0.5f);
            const float tri2 = 1.0f - 4.0f * std::abs(static_cast<float>(v.phase2) - 0.5f);
            const float sub = static_cast<float>(std::sin(v.phase3 * kTwoPi)) * 0.24f * partialFadeGain(baseFreq * 0.5, currentSampleRate);

            const float oscL = (saw1 * 0.65f + tri1 * 0.35f) * 0.55f + (saw2 * 0.65f + tri2 * 0.35f) * 0.25f + sub;
            const float oscR = (saw2 * 0.65f + tri2 * 0.35f) * 0.55f + (saw1 * 0.65f + tri1 * 0.35f) * 0.25f + sub;

            const float filterOpen = 420.0f
                                     + 1750.0f * v.envLevel * (0.45f + 0.55f * v.velocity)
                                     + 2600.0f * modWheelAmount
                                     + 180.0f * tremoloLfo;
            float lpL = 0.0f, bpL = 0.0f, hpL = 0.0f;
            float lpR = 0.0f, bpR = 0.0f, hpR = 0.0f;
            TptSvf::processStereo(v.filterL, v.filterR, oscL, oscR, filterOpen, 1.15f, srF,
                                  lpL, bpL, hpL, lpR, bpR, hpR);

            const float amp = v.envLevel * velocityGain(v.velocity, 0.72f) * 0.34f;
            sampleL = lpL * amp;
            sampleR = lpR * amp;
            break;
        }

        case VoiceMode::drumKit: {
            const float t = static_cast<float>(v.elapsedSeconds);
            const float velGain = velocityGain(v.velocity, 0.75f);
            float drumMono = 0.0f;

            switch (v.drumType) {
                case kDrumKick: {
                    const double sweepHz = 46.0 + 135.0 * std::exp(-v.elapsedSeconds * 48.0);
                    v.phase1 += sweepHz * invSr;
                    if (v.phase1 >= 1.0)
                        v.phase1 -= std::floor(v.phase1);
                    const float body = static_cast<float>(std::sin(v.phase1 * kTwoPi));
                    const float click = v.nextNoise() * static_cast<float>(std::exp(-v.elapsedSeconds * 420.0)) * 0.25f;
                    const double kickIn = static_cast<double>((body * 1.35f + click) * v.envLevel);
                    const double kickF = lnCoshD(kickIn);
                    const double kickShaped = v.satValid ? adaaTanhCached(v.satPrevInput, v.satPrevF, kickIn, kickF)
                                                         : std::tanh(kickIn);
                    v.satPrevInput = kickIn;
                    v.satPrevF = kickF;
                    v.satValid = true;
                    drumMono = static_cast<float>(kickShaped) * 0.72f * velGain;
                    break;
                }
                case kDrumSnare: {
                    const double shellHz = 148.0 + 62.0 * std::exp(-v.elapsedSeconds * 55.0);
                    v.phase1 += shellHz * invSr;
                    if (v.phase1 >= 1.0)
                        v.phase1 -= std::floor(v.phase1);
                    const float shellGate = std::min(1.0f, v.envLevel * 20.0f);
                    const float shell = static_cast<float>(std::sin(v.phase1 * kTwoPi))
                                        * static_cast<float>(std::exp(-v.elapsedSeconds * 26.0))
                                        * 0.65f * shellGate;
                    float lp = 0.0f, bp = 0.0f, hp = 0.0f;
                    v.filterL.process(v.nextNoise(), 2400.0f, 0.9f, srF, lp, bp, hp);
                    const float wires = (bp * 0.75f + hp * 0.45f) * v.envLevel;
                    drumMono = (shell + wires) * 0.65f * velGain;
                    break;
                }
                case kDrumClap: {
                    // 3 staggered micro-bursts + resonant noise tail
                    float burst = 0.0f;
                    if (t < 0.036f) {
                        const float b1 = std::exp(-std::abs(t - 0.002f) * 340.0f);
                        const float b2 = std::exp(-std::abs(t - 0.012f) * 340.0f);
                        const float b3 = std::exp(-std::abs(t - 0.023f) * 300.0f);
                        burst = std::max(b1, std::max(b2, b3));
                    }
                    const float tail = (t >= 0.020f) ? v.envLevel * 0.75f : 0.0f;
                    float lp = 0.0f, bp = 0.0f, hp = 0.0f;
                    v.filterL.process(v.nextNoise(), 1250.0f, 1.5f, srF, lp, bp, hp);
                    drumMono = bp * (burst + tail) * 0.75f * velGain;
                    break;
                }
                case kDrumClosedHat:
                case kDrumOpenHat: {
                    // 6-partial metallic square cluster + crisp high-passed noise
                    static constexpr double kHatFreqs[6] = { 296.0, 412.0, 563.0, 748.0, 991.0, 1340.0 };
                    v.phase1 += kHatFreqs[0] * invSr;
                    v.phase2 += kHatFreqs[1] * invSr;
                    v.phase3 += kHatFreqs[2] * invSr;
                    v.phase4 += kHatFreqs[3] * invSr;
                    v.phase5 += kHatFreqs[4] * invSr;
                    v.phase6 += kHatFreqs[5] * invSr;
                    if (v.phase1 >= 1.0) v.phase1 -= 1.0;
                    if (v.phase2 >= 1.0) v.phase2 -= 1.0;
                    if (v.phase3 >= 1.0) v.phase3 -= 1.0;
                    if (v.phase4 >= 1.0) v.phase4 -= 1.0;
                    if (v.phase5 >= 1.0) v.phase5 -= 1.0;
                    if (v.phase6 >= 1.0) v.phase6 -= 1.0;

                    float metal = 0.0f;
                    metal += (v.phase1 < 0.5) ? 1.0f : -1.0f;
                    metal += (v.phase2 < 0.5) ? 1.0f : -1.0f;
                    metal += (v.phase3 < 0.5) ? 1.0f : -1.0f;
                    metal += (v.phase4 < 0.5) ? 1.0f : -1.0f;
                    metal += (v.phase5 < 0.5) ? 1.0f : -1.0f;
                    metal += (v.phase6 < 0.5) ? 1.0f : -1.0f;
                    metal *= (1.0f / 6.0f);

                    const float rawHat = metal * 0.45f + v.nextNoise() * 0.55f;
                    float lp = 0.0f, bp = 0.0f, hp = 0.0f;
                    const float hpFreq = (v.drumType == kDrumClosedHat) ? 7200.0f : 6200.0f;
                    v.filterL.process(rawHat, hpFreq, 0.9f, srF, lp, bp, hp);
                    drumMono = hp * v.envLevel * 0.55f * velGain;
                    break;
                }
                case kDrumCrash:
                case kDrumRide: {
                    static constexpr double kCymFreqs[6] = { 340.0, 513.0, 687.0, 922.0, 1277.0, 1791.0 };
                    const double scale = (v.drumType == kDrumRide) ? 1.25 : 1.0;
                    v.phase1 += (kCymFreqs[0] * scale) * invSr;
                    v.phase2 += (kCymFreqs[1] * scale) * invSr;
                    v.phase3 += (kCymFreqs[2] * scale) * invSr;
                    v.phase4 += (kCymFreqs[3] * scale) * invSr;
                    v.phase5 += (kCymFreqs[4] * scale) * invSr;
                    v.phase6 += (kCymFreqs[5] * scale) * invSr;
                    if (v.phase1 >= 1.0) v.phase1 -= 1.0;
                    if (v.phase2 >= 1.0) v.phase2 -= 1.0;
                    if (v.phase3 >= 1.0) v.phase3 -= 1.0;
                    if (v.phase4 >= 1.0) v.phase4 -= 1.0;
                    if (v.phase5 >= 1.0) v.phase5 -= 1.0;
                    if (v.phase6 >= 1.0) v.phase6 -= 1.0;

                    float metal = 0.0f;
                    metal += (v.phase1 < 0.5) ? 1.0f : -1.0f;
                    metal += (v.phase2 < 0.5) ? 1.0f : -1.0f;
                    metal += (v.phase3 < 0.5) ? 1.0f : -1.0f;
                    metal += (v.phase4 < 0.5) ? 1.0f : -1.0f;
                    metal += (v.phase5 < 0.5) ? 1.0f : -1.0f;
                    metal += (v.phase6 < 0.5) ? 1.0f : -1.0f;
                    metal *= (1.0f / 6.0f);

                    const float rawCym = metal * 0.42f + v.nextNoise() * 0.58f;
                    float lp = 0.0f, bp = 0.0f, hp = 0.0f;
                    v.filterL.process(rawCym, 4200.0f, 0.85f, srF, lp, bp, hp);
                    drumMono = (hp * 0.72f + bp * 0.28f) * v.envLevel * 0.52f * velGain;
                    break;
                }
                case kDrumRim: {
                    v.phase1 += 820.0 * invSr;
                    if (v.phase1 >= 1.0) v.phase1 -= 1.0;
                    drumMono = (static_cast<float>(std::sin(v.phase1 * kTwoPi)) * 0.65f + v.nextNoise() * 0.35f)
                               * v.envLevel * 0.55f * velGain;
                    break;
                }
                case kDrumTambourine: {
                    v.phase1 += 3650.0 * invSr;
                    v.phase2 += 5120.0 * invSr;
                    if (v.phase1 >= 1.0) v.phase1 -= 1.0;
                    if (v.phase2 >= 1.0) v.phase2 -= 1.0;
                    const float jingle = (static_cast<float>(std::sin(v.phase1 * kTwoPi))
                                          + static_cast<float>(std::sin(v.phase2 * kTwoPi))) * 0.25f
                                         + v.nextNoise() * 0.50f;
                    float lp = 0.0f, bp = 0.0f, hp = 0.0f;
                    v.filterL.process(jingle, 6800.0f, 0.9f, srF, lp, bp, hp);
                    drumMono = hp * v.envLevel * 0.50f * velGain;
                    break;
                }
                case kDrumShaker: {
                    float lp = 0.0f, bp = 0.0f, hp = 0.0f;
                    v.filterL.process(v.nextNoise(), 7800.0f, 1.3f, srF, lp, bp, hp);
                    drumMono = (hp * 0.55f + bp * 0.45f) * v.envLevel * 0.42f * velGain;
                    break;
                }
                case kDrumChina: {
                    static constexpr double kChinaFreqs[4] = { 385.0, 577.0, 819.0, 1183.0 };
                    v.phase1 += kChinaFreqs[0] * invSr;
                    v.phase2 += kChinaFreqs[1] * invSr;
                    v.phase3 += kChinaFreqs[2] * invSr;
                    v.phase4 += kChinaFreqs[3] * invSr;
                    if (v.phase1 >= 1.0) v.phase1 -= 1.0;
                    if (v.phase2 >= 1.0) v.phase2 -= 1.0;
                    if (v.phase3 >= 1.0) v.phase3 -= 1.0;
                    if (v.phase4 >= 1.0) v.phase4 -= 1.0;
                    float metal = ((v.phase1 < 0.5) ? 1.0f : -1.0f) + ((v.phase2 < 0.5) ? 1.0f : -1.0f)
                                  + ((v.phase3 < 0.5) ? 1.0f : -1.0f) + ((v.phase4 < 0.5) ? 1.0f : -1.0f);
                    metal *= 0.25f;
                    float lp = 0.0f, bp = 0.0f, hp = 0.0f;
                    v.filterL.process(metal * 0.52f + v.nextNoise() * 0.48f, 3400.0f, 1.1f, srF, lp, bp, hp);
                    drumMono = (bp * 0.55f + hp * 0.45f) * v.envLevel * 0.52f * velGain;
                    break;
                }
                case kDrumCowbell: {
                    v.phase1 += 540.0 * invSr;
                    v.phase2 += 800.0 * invSr;
                    if (v.phase1 >= 1.0) v.phase1 -= 1.0;
                    if (v.phase2 >= 1.0) v.phase2 -= 1.0;
                    const float bell = ((v.phase1 < 0.5) ? 1.0f : -1.0f) + ((v.phase2 < 0.5) ? 1.0f : -1.0f);
                    float lp = 0.0f, bp = 0.0f, hp = 0.0f;
                    v.filterL.process(bell * 0.5f, 1200.0f, 1.2f, srF, lp, bp, hp);
                    drumMono = bp * v.envLevel * 0.46f * velGain;
                    break;
                }
                case kDrumLowTom:
                case kDrumMidTom:
                case kDrumHighTom:
                default: {
                    const double endHz = (v.drumType == kDrumLowTom) ? 74.0 : (v.drumType == kDrumMidTom ? 108.0 : 148.0);
                    const double tomHz = endHz + endHz * 0.65 * std::exp(-v.elapsedSeconds * 32.0);
                    v.phase1 += tomHz * invSr;
                    if (v.phase1 >= 1.0) v.phase1 -= 1.0;
                    drumMono = static_cast<float>(std::sin(v.phase1 * kTwoPi)) * v.envLevel * 0.62f * velGain;
                    break;
                }
            }

            sampleL = drumMono * v.panLeft;
            sampleR = drumMono * v.panRight;
            break;
        }

        case VoiceMode::electricBass: {
            // Sine fundamental with velocity scaled 2nd and 3rd harmonics and a short pluck,
            // through a low-pass whose cutoff opens with velocity and closes over about 250 ms.
            const double inc = v.baseHz * static_cast<double>(pitchBendRatio) * invSr;
            v.phase1 += inc;
            if (v.phase1 >= 1.0)
                v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc * 2.0;
            if (v.phase2 >= 1.0)
                v.phase2 -= std::floor(v.phase2);
            v.phase3 += inc * 3.0;
            if (v.phase3 >= 1.0)
                v.phase3 -= std::floor(v.phase3);

            const double bassHz = v.baseHz * static_cast<double>(pitchBendRatio);
            const float fundamental = static_cast<float>(std::sin(v.phase1 * kTwoPi))
                                      * partialFadeGain(bassHz, currentSampleRate);
            const float second = static_cast<float>(std::sin(v.phase2 * kTwoPi))
                                 * partialFadeGain(2.0 * bassHz, currentSampleRate);
            const float third = static_cast<float>(std::sin(v.phase3 * kTwoPi))
                                * partialFadeGain(3.0 * bassHz, currentSampleRate);
            const float pluckEnv = static_cast<float>(std::exp(-v.elapsedSeconds * 160.0));
            const float pluck = v.nextNoise() * pluckEnv * (0.10f + 0.30f * v.velocity);
            const float raw = fundamental * 0.80f
                              + second * (0.30f * v.velocity)
                              + third * (0.12f * v.velocity)
                              + pluck;

            const float closingEnv = static_cast<float>(std::exp(-v.elapsedSeconds * 4.0)); // 250 ms
            const float cutoffHz = 240.0f
                                   + (360.0f + 2400.0f * v.velocity * v.velocity) * closingEnv
                                   + 1800.0f * modWheelAmount;
            float lp = 0.0f, bp = 0.0f, hp = 0.0f;
            v.filterL.process(raw, cutoffHz, 0.75f, srF, lp, bp, hp);

            const float amp = v.envLevel * velocityGain(v.velocity, 0.55f) * 0.60f;
            sampleL = lp * amp * v.panLeft * 1.41421356f;
            sampleR = lp * amp * v.panRight * 1.41421356f;
            break;
        }

        case VoiceMode::wurliReed: {
            const double vibratoRatio = 1.0 + static_cast<double>(vibratoSin * modWheelAmount * 0.008f);
            const double freq = v.baseHz * static_cast<double>(pitchBendRatio) * vibratoRatio;
            const double inc = freq * invSr;
            v.phase1 += inc;
            if (v.phase1 >= 1.0) v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc * 3.0;
            if (v.phase2 >= 1.0) v.phase2 -= std::floor(v.phase2);
            v.phase3 += inc * 5.0;
            if (v.phase3 >= 1.0) v.phase3 -= std::floor(v.phase3);

            const float reedEnv = static_cast<float>(std::exp(-v.elapsedSeconds * 7.0));
            const float barkEnv = static_cast<float>(std::exp(-v.elapsedSeconds * 16.0));
            const float velDrive = v.velocity * v.velocity;
            const float modSignal = static_cast<float>(std::sin(v.phase2 * kTwoPi)) * (0.28f + 0.85f * velDrive) * reedEnv
                                        * partialFadeGain(freq * 3.0, currentSampleRate)
                                    + static_cast<float>(std::sin(v.phase3 * kTwoPi)) * (0.14f + 0.45f * velDrive) * barkEnv
                                          * partialFadeGain(freq * 5.0, currentSampleRate);
            const float reedRaw = static_cast<float>(std::sin(v.phase1 * kTwoPi + static_cast<double>(modSignal)));
            const double reedIn = static_cast<double>(reedRaw) * (1.15 + 0.95 * static_cast<double>(velDrive));
            const double reedF = lnCoshD(reedIn);
            const double reedShaped = v.satValid ? adaaTanhCached(v.satPrevInput, v.satPrevF, reedIn, reedF)
                                                 : std::tanh(reedIn);
            v.satPrevInput = reedIn;
            v.satPrevF = reedF;
            v.satValid = true;
            const float driven = static_cast<float>(reedShaped);
            const float tremolo = 1.0f - (0.30f * (0.25f + 0.75f * modWheelAmount) * (0.5f - 0.5f * tremoloLfo));
            const float amp = v.envLevel * velocityGain(v.velocity, 0.78f) * 0.40f * tremolo
                              * partialFadeGain(freq, currentSampleRate);

            sampleL = driven * amp * v.panLeft;
            sampleR = driven * amp * v.panRight;
            break;
        }

        case VoiceMode::drawbarOrgan: {
            const double freq = v.baseHz * static_cast<double>(pitchBendRatio);
            const double inc = freq * invSr;
            v.phase1 += inc * 0.5;   // 16'
            if (v.phase1 >= 1.0) v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc;         // 8'
            if (v.phase2 >= 1.0) v.phase2 -= std::floor(v.phase2);
            v.phase3 += inc * 1.5;   // 5 1/3'
            if (v.phase3 >= 1.0) v.phase3 -= std::floor(v.phase3);
            v.phase4 += inc * 2.0;   // 4'
            if (v.phase4 >= 1.0) v.phase4 -= std::floor(v.phase4);
            v.phase5 += inc * 3.0;   // 2 2/3'
            if (v.phase5 >= 1.0) v.phase5 -= std::floor(v.phase5);
            v.phase6 += inc * 4.0;   // 2'
            if (v.phase6 >= 1.0) v.phase6 -= std::floor(v.phase6);

            const float percEnv = static_cast<float>(std::exp(-v.elapsedSeconds * 18.0));
            const float keyClick = v.nextNoise() * static_cast<float>(std::exp(-v.elapsedSeconds * 240.0)) * 0.14f;
            // Drawbar partials at 0.5, 1, 1.5, 2, 3 and 4 times the pitch, each faded before Nyquist (dsp-spec 2).
            const float tone = static_cast<float>(std::sin(v.phase1 * kTwoPi)) * 0.24f * partialFadeGain(freq * 0.5, currentSampleRate)
                               + static_cast<float>(std::sin(v.phase2 * kTwoPi)) * 0.34f * partialFadeGain(freq, currentSampleRate)
                               + static_cast<float>(std::sin(v.phase3 * kTwoPi)) * 0.14f * partialFadeGain(freq * 1.5, currentSampleRate)
                               + static_cast<float>(std::sin(v.phase4 * kTwoPi)) * (0.20f + 0.25f * percEnv) * partialFadeGain(freq * 2.0, currentSampleRate)
                               + static_cast<float>(std::sin(v.phase5 * kTwoPi)) * 0.08f * partialFadeGain(freq * 3.0, currentSampleRate)
                               + static_cast<float>(std::sin(v.phase6 * kTwoPi)) * 0.10f * partialFadeGain(freq * 4.0, currentSampleRate);
            const float rotaryAmt = 0.10f + 0.18f * modWheelAmount;
            const float panModL = 1.0f + rotaryAmt * tremoloLfo;
            const float panModR = 1.0f - rotaryAmt * tremoloLfo;
            const float amp = v.envLevel * velocityGain(v.velocity, 0.65f) * 0.34f;

            sampleL = (tone + keyClick) * amp * panModL;
            sampleR = (tone + keyClick) * amp * panModR;
            break;
        }

        case VoiceMode::funkyClav: {
            const double freq = v.baseHz * static_cast<double>(pitchBendRatio);
            const double inc = freq * invSr;
            v.phase1 += inc;
            if (v.phase1 >= 1.0) v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc;
            if (v.phase2 >= 1.0) v.phase2 -= std::floor(v.phase2);

            const double pwmWidth = 0.22;
            // Rising edge at phase 0 adds polyBlep, falling edge at pwmWidth subtracts it (dsp-spec 2).
            const float pulse = ((v.phase1 < pwmWidth) ? 1.0f : -1.0f)
                                + polyBlep(v.phase1, inc)
                                - polyBlep(std::fmod(v.phase1 + (1.0 - pwmWidth), 1.0), inc);
            const float saw = static_cast<float>(2.0 * v.phase2 - 1.0) - polyBlep(v.phase2, inc);
            const float raw = pulse * 0.65f + saw * 0.35f;

            const float clavEnv = static_cast<float>(std::exp(-v.elapsedSeconds * 7.5));
            const float cutoffHz = 520.0f + (1800.0f + 4200.0f * v.velocity * v.velocity) * clavEnv;
            float lp = 0.0f, bp = 0.0f, hp = 0.0f;
            v.filterL.process(raw, cutoffHz, 1.8f, srF, lp, bp, hp);

            const float tone = lp * 0.65f + bp * 0.45f;
            const float amp = v.envLevel * velocityGain(v.velocity, 0.72f) * 0.42f;
            sampleL = tone * amp * v.panLeft;
            sampleR = tone * amp * v.panRight;
            break;
        }

        case VoiceMode::polySawPad: {
            const double vibratoRatio = 1.0 + static_cast<double>(vibratoSin * (0.002f + modWheelAmount * 0.010f));
            const double baseFreq = v.baseHz * static_cast<double>(pitchBendRatio) * vibratoRatio;
            const double inc1 = (baseFreq * 1.0052) * invSr;
            const double inc2 = (baseFreq * 0.9948) * invSr;
            const double inc3 = (baseFreq * 1.0014) * invSr;
            v.phase1 += inc1; if (v.phase1 >= 1.0) v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc2; if (v.phase2 >= 1.0) v.phase2 -= std::floor(v.phase2);
            v.phase3 += inc3; if (v.phase3 >= 1.0) v.phase3 -= std::floor(v.phase3);

            const float s1 = static_cast<float>(2.0 * v.phase1 - 1.0) - polyBlep(v.phase1, inc1);
            const float s2 = static_cast<float>(2.0 * v.phase2 - 1.0) - polyBlep(v.phase2, inc2);
            const float s3 = static_cast<float>(2.0 * v.phase3 - 1.0) - polyBlep(v.phase3, inc3);
            const float leftIn = s1 * 0.50f + s3 * 0.35f + s2 * 0.15f;
            const float rightIn = s2 * 0.50f + s3 * 0.35f + s1 * 0.15f;

            const float cutoffHz = 520.0f + 2400.0f * v.envLevel * (0.4f + 0.6f * v.velocity) + 2800.0f * modWheelAmount;
            float lpL = 0.0f, bpL = 0.0f, hpL = 0.0f;
            float lpR = 0.0f, bpR = 0.0f, hpR = 0.0f;
            TptSvf::processStereo(v.filterL, v.filterR, leftIn, rightIn, cutoffHz, 1.05f, srF,
                                  lpL, bpL, hpL, lpR, bpR, hpR);

            const float amp = v.envLevel * velocityGain(v.velocity, 0.72f) * 0.32f;
            sampleL = lpL * amp;
            sampleR = lpR * amp;
            break;
        }

        case VoiceMode::junoBrass: {
            const double baseFreq = v.baseHz * static_cast<double>(pitchBendRatio);
            const double inc1 = (baseFreq * 1.0032) * invSr;
            const double inc2 = (baseFreq * 0.9968) * invSr;
            const double incSub = (baseFreq * 0.5) * invSr;
            v.phase1 += inc1; if (v.phase1 >= 1.0) v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc2; if (v.phase2 >= 1.0) v.phase2 -= std::floor(v.phase2);
            v.phase3 += incSub; if (v.phase3 >= 1.0) v.phase3 -= std::floor(v.phase3);

            const float s1 = static_cast<float>(2.0 * v.phase1 - 1.0) - polyBlep(v.phase1, inc1);
            const float s2 = static_cast<float>(2.0 * v.phase2 - 1.0) - polyBlep(v.phase2, inc2);
            // Rising edge at phase 0 adds polyBlep, falling edge at 0.5 subtracts it (dsp-spec 2).
            const float subSq = ((v.phase3 < 0.5) ? 1.0f : -1.0f) + polyBlep(v.phase3, incSub) - polyBlep(std::fmod(v.phase3 + 0.5, 1.0), incSub);
            const float rawL = s1 * 0.55f + s2 * 0.25f + subSq * 0.25f;
            const float rawR = s2 * 0.55f + s1 * 0.25f + subSq * 0.25f;

            const float envOpen = static_cast<float>(1.0 - std::exp(-v.elapsedSeconds * 28.0))
                                  * static_cast<float>(std::exp(-v.elapsedSeconds * 1.4));
            const float cutoffHz = 480.0f + (1600.0f + 3600.0f * v.velocity) * envOpen + 1800.0f * modWheelAmount;
            float lpL = 0.0f, bpL = 0.0f, hpL = 0.0f;
            float lpR = 0.0f, bpR = 0.0f, hpR = 0.0f;
            TptSvf::processStereo(v.filterL, v.filterR, rawL, rawR, cutoffHz, 1.45f, srF,
                                  lpL, bpL, hpL, lpR, bpR, hpR);

            const float amp = v.envLevel * velocityGain(v.velocity, 0.72f) * 0.36f;
            sampleL = lpL * amp;
            sampleR = lpR * amp;
            break;
        }

        case VoiceMode::subSynthBass: {
            const double inc = v.baseHz * static_cast<double>(pitchBendRatio) * invSr;
            v.phase1 += inc;
            if (v.phase1 >= 1.0) v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc * 0.5;
            if (v.phase2 >= 1.0) v.phase2 -= std::floor(v.phase2);

            const double subHz = v.baseHz * static_cast<double>(pitchBendRatio);
            const float subSine = static_cast<float>(std::sin(v.phase1 * kTwoPi))
                                  * partialFadeGain(subHz, currentSampleRate);
            const float lowSub = static_cast<float>(std::sin(v.phase2 * kTwoPi)) * 0.30f
                                 * partialFadeGain(0.5 * subHz, currentSampleRate);
            const float saw = static_cast<float>(2.0 * v.phase1 - 1.0) - polyBlep(v.phase1, inc);
            const float raw = subSine * 0.55f + lowSub + saw * 0.45f;

            const float filterSnap = static_cast<float>(std::exp(-v.elapsedSeconds * 9.5));
            const float cutoffHz = 180.0f + (320.0f + 2100.0f * v.velocity * v.velocity) * filterSnap + 1600.0f * modWheelAmount;
            float lp = 0.0f, bp = 0.0f, hp = 0.0f;
            v.filterL.process(raw, cutoffHz, 1.35f, srF, lp, bp, hp);

            const float amp = v.envLevel * velocityGain(v.velocity, 0.55f) * 0.56f;
            sampleL = lp * amp * v.panLeft * 1.41421356f;
            sampleR = lp * amp * v.panRight * 1.41421356f;
            break;
        }

        case VoiceMode::pluckedNylon: {
            const double inc = v.baseHz * static_cast<double>(pitchBendRatio) * invSr;
            v.phase1 += inc;
            if (v.phase1 >= 1.0) v.phase1 -= std::floor(v.phase1);

            const double p = v.phase1 * kTwoPi;
            const float highTrim = static_cast<float>(std::exp(-v.elapsedSeconds * 5.2));
            const double stringHz = v.baseHz * static_cast<double>(pitchBendRatio);
            const float stringWave = static_cast<float>(
                std::sin(p) * 0.62 * partialFadeGain(stringHz, currentSampleRate)
                + std::sin(2.0 * p) * 0.28 * partialFadeGain(2.0 * stringHz, currentSampleRate)
                + std::sin(3.0 * p) * (0.14 * highTrim) * partialFadeGain(3.0 * stringHz, currentSampleRate)
                + std::sin(4.0 * p) * (0.06 * highTrim) * partialFadeGain(4.0 * stringHz, currentSampleRate));
            const float fingerThump = v.nextNoise() * static_cast<float>(std::exp(-v.elapsedSeconds * 190.0)) * (0.08f + 0.18f * v.velocity);
            const float raw = stringWave + fingerThump;

            const float cutoffHz = 420.0f + (1100.0f + 3400.0f * v.velocity) * highTrim;
            float lp = 0.0f, bp = 0.0f, hp = 0.0f;
            v.filterL.process(raw, cutoffHz, 0.80f, srF, lp, bp, hp);

            const float amp = v.envLevel * velocityGain(v.velocity, 0.76f) * 0.44f;
            sampleL = lp * amp * v.panLeft;
            sampleR = lp * amp * v.panRight;
            break;
        }

        case VoiceMode::ensembleStrings: {
            const double vibratoRatio = 1.0 + static_cast<double>(vibratoSin * (0.004f + modWheelAmount * 0.010f));
            const double baseFreq = v.baseHz * static_cast<double>(pitchBendRatio) * vibratoRatio;
            const double inc1 = (baseFreq * 1.0062) * invSr;
            const double inc2 = (baseFreq * 0.9938) * invSr;
            const double inc3 = baseFreq * invSr;
            v.phase1 += inc1; if (v.phase1 >= 1.0) v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc2; if (v.phase2 >= 1.0) v.phase2 -= std::floor(v.phase2);
            v.phase3 += inc3; if (v.phase3 >= 1.0) v.phase3 -= std::floor(v.phase3);

            const float s1 = static_cast<float>(2.0 * v.phase1 - 1.0) - polyBlep(v.phase1, inc1);
            const float s2 = static_cast<float>(2.0 * v.phase2 - 1.0) - polyBlep(v.phase2, inc2);
            const float s3 = static_cast<float>(2.0 * v.phase3 - 1.0) - polyBlep(v.phase3, inc3);
            const float bowL = s1 * 0.48f + s3 * 0.34f + s2 * 0.18f;
            const float bowR = s2 * 0.48f + s3 * 0.34f + s1 * 0.18f;

            const float cutoffHz = 900.0f + 2200.0f * v.envLevel * (0.35f + 0.65f * v.velocity) + 1800.0f * modWheelAmount;
            float lpL = 0.0f, bpL = 0.0f, hpL = 0.0f;
            float lpR = 0.0f, bpR = 0.0f, hpR = 0.0f;
            TptSvf::processStereo(v.filterL, v.filterR, bowL, bowR, cutoffHz, 0.85f, srF,
                                  lpL, bpL, hpL, lpR, bpR, hpR);

            const float amp = v.envLevel * velocityGain(v.velocity, 0.72f) * 0.30f;
            sampleL = lpL * amp;
            sampleR = lpR * amp;
            break;
        }

        case VoiceMode::brassSection: {
            const float scoop = static_cast<float>(1.0 - 0.025 * std::exp(-v.elapsedSeconds * 35.0));
            const double baseFreq = v.baseHz * static_cast<double>(pitchBendRatio * scoop);
            const double inc1 = (baseFreq * 1.0035) * invSr;
            const double inc2 = (baseFreq * 0.9965) * invSr;
            v.phase1 += inc1; if (v.phase1 >= 1.0) v.phase1 -= std::floor(v.phase1);
            v.phase2 += inc2; if (v.phase2 >= 1.0) v.phase2 -= std::floor(v.phase2);

            const float s1 = static_cast<float>(2.0 * v.phase1 - 1.0) - polyBlep(v.phase1, inc1);
            const float s2 = static_cast<float>(2.0 * v.phase2 - 1.0) - polyBlep(v.phase2, inc2);
            // 0.35 pulse: rising edge at phase 0 adds polyBlep; the falling edge at 0.35 subtracts it (dsp-spec 2).
            const float p1 = ((v.phase1 < 0.35) ? 1.0f : -1.0f) + polyBlep(v.phase1, inc1)
                             - polyBlep(std::fmod(v.phase1 + 0.65, 1.0), inc1);
            const float brassL = s1 * 0.50f + s2 * 0.30f + p1 * 0.20f;
            const float brassR = s2 * 0.50f + s1 * 0.30f + p1 * 0.20f;

            const float bloom = static_cast<float>(1.0 - std::exp(-v.elapsedSeconds * 16.0));
            const float cutoffHz = 450.0f + (1400.0f + 3400.0f * v.velocity * v.velocity) * bloom;
            float lpL = 0.0f, bpL = 0.0f, hpL = 0.0f;
            float lpR = 0.0f, bpR = 0.0f, hpR = 0.0f;
            TptSvf::processStereo(v.filterL, v.filterR, brassL, brassR, cutoffHz, 1.30f, srF,
                                  lpL, bpL, hpL, lpR, bpR, hpR);

            const float amp = v.envLevel * velocityGain(v.velocity, 0.72f) * 0.34f;
            sampleL = lpL * amp * v.panLeft * 1.41421356f;
            sampleR = lpR * amp * v.panRight * 1.41421356f;
            break;
        }

        case VoiceMode::sfzSample: {
            if (bank == nullptr
                || v.sfzBankGen != bankGeneration
                || v.sfzRegionIndex < 0
                || v.sfzRegionIndex >= static_cast<int>(bank->regions.size())) {
                deactivateVoice(v);
                return;
            }

            const auto& reg = bank->regions[static_cast<std::size_t>(v.sfzRegionIndex)];
            const auto sampleView = viewOf(reg);
            const int totalFrames = sampleView.frames;
            if (totalFrames <= 1) {
                deactivateVoice(v);
                return;
            }

            // Loop points apply only to regions that actually loop (loop_mode has loop_continuous
            // or loop_sustain). A region without loop_mode plays its whole sample to the end.
            // The loop end frame is inclusive: the read head wraps after loopEnd + 1 and the
            // interpolation neighbour past loopEnd is loopStart.
            const bool looping = reg.loopContinuous;
            int loopStart = 0;
            int loopEnd = totalFrames - 1;
            if (looping && reg.loopEndFrame > reg.loopStartFrame) {
                loopStart = std::clamp(reg.loopStartFrame, 0, totalFrames - 2);
                loopEnd = std::clamp(reg.loopEndFrame, loopStart + 1, totalFrames - 1);
            }

            const double endPosition = looping ? static_cast<double>(loopEnd + 1)
                                               : static_cast<double>(totalFrames);
            if (v.samplePos >= endPosition) {
                if (looping) {
                    const double loopStartPos = static_cast<double>(loopStart);
                    const double span = static_cast<double>(loopEnd + 1 - loopStart);
                    v.samplePos = loopStartPos + std::fmod(v.samplePos - loopStartPos, span);
                    if (v.samplePos < loopStartPos)
                        v.samplePos += span;
                    v.sampleLooped = true;
                } else {
                    deactivateVoice(v);
                    return;
                }
            }

            const int i0 = std::clamp(static_cast<int>(v.samplePos), 0, totalFrames - 1);
            const auto next = [&](int i) { return looping && i >= loopEnd ? loopStart : std::min(i + 1, totalFrames - 1); };
            const int before = v.sampleLooped && i0 == loopStart ? loopEnd : std::max(i0 - 1, 0);
            const int i1 = next(i0);
            const int after = next(i1);
            const float frac = static_cast<float>(v.samplePos - static_cast<double>(i0));

            const auto read = [&](int ch) {
                return dsp::readBetween(sampleView.at(ch, before), sampleView.at(ch, i0),
                                        sampleView.at(ch, i1), sampleView.at(ch, after), frac);
            };
            const float s0 = read(0);
            const float s1 = sampleView.channels > 1 ? read(1) : s0;

            float f0 = s0, f1 = s1;
            if (v.sfzFilterType > 0) {
                const float sr = static_cast<float>(currentSampleRate);
                float lo = 0.0f, band = 0.0f, hi = 0.0f;
                v.filterL.process(s0, v.sfzCutoffHz, v.sfzFilterQ, sr, lo, band, hi);
                f0 = v.sfzFilterType == 1 ? lo : (v.sfzFilterType == 2 ? hi : band);
                v.filterR.process(s1, v.sfzCutoffHz, v.sfzFilterQ, sr, lo, band, hi);
                f1 = v.sfzFilterType == 1 ? lo : (v.sfzFilterType == 2 ? hi : band);
                if (v.sfzFilterType == 3) {
                    // The SVF band output peaks at q; SFZ's band pass is unity at the centre.
                    f0 /= v.sfzFilterQ;
                    f1 /= v.sfzFilterQ;
                }
            }

            const float gain = v.envLevel * v.velocity * v.sfzGain;
            sampleL = f0 * gain * v.panLeft * 1.41421356f;
            sampleR = f1 * gain * v.panRight * 1.41421356f;

            const double rate = v.sfzRateBase * static_cast<double>(pitchBendRatio);
            v.samplePos += std::max(0.01, rate);
            break;
        }
    }

    // The layer runs whenever its mode is set; the mix scales it, so a mix sweep through zero does not
    // switch the stage (dsp-spec 7).
    if (params.layerBMode > 0
        && v.mode != VoiceMode::drumKit && v.mode != VoiceMode::sfzSample) {
        if (v.baseHzBOctave != params.layerBOctave) {
            v.baseHzB = midiNoteToHz(static_cast<double>(v.midiNote + params.layerBOctave * 12));
            v.baseHzBOctave = params.layerBOctave;
        }

        const double incB = v.baseHzB
                            * static_cast<double>(pitchBendRatio) * invSr;
        v.phaseB += incB;
        if (v.phaseB >= 1.0)
            v.phaseB -= std::floor(v.phaseB);
        const float bOsc = renderLayerBOsc(v.phaseB, incB, params.layerBMode, v.nextNoise());
        // Layer mode 1 is a sine partial, faded before Nyquist like the other partials (dsp-spec 2).
        const float bPartial = params.layerBMode == 1
                                   ? partialFadeGain(v.baseHzB * static_cast<double>(pitchBendRatio), currentSampleRate)
                                   : 1.0f;
        const float bGain = v.envLevel * velocityGain(v.velocity, 0.76f) * 0.28f * params.layerBMix * bPartial;
        sampleL += bOsc * bGain * v.panLeft;
        sampleR += bOsc * bGain * v.panRight;
    }


    if (std::isfinite(sampleL))
        outL += sampleL;
    if (std::isfinite(sampleR))
        outR += sampleR;
}

//==============================================================================
void StarterInstrumentPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    KANTUS_ZONE("Kantus Synth applyToBuffer");
    juce::ScopedNoDenormals noDenormals;

    if (fc.destBuffer == nullptr || fc.bufferNumSamples <= 0)
        return;

    const int bufTotal = fc.destBuffer->getNumSamples();
    const int startSample = std::clamp(fc.bufferStartSample, 0, bufTotal);
    const int numSamples = std::clamp(fc.bufferNumSamples, 0, bufTotal - startSample);
    if (numSamples <= 0)
        return;

    const int numChannels = fc.destBuffer->getNumChannels();
    for (int ch = 0; ch < numChannels; ++ch)
        fc.destBuffer->clear(ch, startSample, numSamples);

    if (!isEnabled() || numChannels <= 0)
        return;

    ScopedAudioFlight flightGuard(audioInFlight);

    if (panicRequested.exchange(false, std::memory_order_acq_rel))
        resetVoicesAudioThread();

    const int preset = std::clamp(activePreset.load(std::memory_order_acquire), 0, kNumBuiltInPresets - 1);
    const SfzBank* bank = sfzActive.load(std::memory_order_seq_cst)
                              ? activeSfzBank.load(std::memory_order_seq_cst)
                              : nullptr;

    if (preset != lastAudioPreset) {
        releaseAllVoicesAudioThread(true);
        lastAudioPreset = preset;
    }

    if (bank != lastAudioSfzBank) {
        for (auto& v : voices) {
            if (v.active && v.mode == VoiceMode::sfzSample) {
                deactivateVoice(v);
                v.clear();
            }
        }

        // A newly loaded bank starts from its own set_cc values, random seed and keyswitch.
        if (bank != nullptr) {
            ccState = bank->ccDefaults;
            randomState = bank->randomSeed;
            activeKeyswitch = bank->swDefault;
            roundRobinCounter.fill(0u);
        }
        bankBendRangeSemitones = (bank != nullptr && bank->bendRangeSemitones > 0.0f) ? bank->bendRangeSemitones : 2.0f;
        pitchBendRangeSemitones = bankBendRangeSemitones;
        rpnMsb = 127;
        rpnLsb = 127;
        lastAudioSfzBank = bank;
    }

    // Drain lock-free UI audition queue before scheduled MIDI block events.
    std::uint32_t audR = auditionRead.load(std::memory_order_relaxed);
    const std::uint32_t audW = auditionWrite.load(std::memory_order_acquire);
    while (audR != audW) {
        const auto ev = auditionQueue[audR % kAuditionQueueCap];
        ++audR;
        if (ev.noteOn) {
            recordNoteVelocityAudioThread(ev.note, ev.velocity, bank);
            startVoiceAudioThread(ev.note, ev.velocity, preset, bank);
        } else
            stopNoteAudioThread(ev.note, bank);
    }
    auditionRead.store(audR, std::memory_order_release);

    const auto readParam = [](const te::AutomatableParameter::Ptr& p, float fallback) noexcept {
        return p != nullptr ? p->getCurrentValue() : fallback;
    };
    const float mx = std::clamp(readParam(morphXParam, 0.0f), 0.0f, 1.0f);
    const float my = std::clamp(readParam(morphYParam, 0.0f), 0.0f, 1.0f);
    const auto& cells = getTransformCells();
    const float gx = mx * 3.0f;
    const int x0 = std::clamp(static_cast<int>(std::floor(gx)), 0, 2);
    const int x1 = std::min(3, x0 + 1);
    const float tx = gx - static_cast<float>(x0);
    const float ty = my;
    auto interpCell = [&](auto member) noexcept {
        const float top = (cells[static_cast<std::size_t>(x0)].*member) * (1.0f - tx)
                          + (cells[static_cast<std::size_t>(x1)].*member) * tx;
        const float bot = (cells[static_cast<std::size_t>(x0 + 4)].*member) * (1.0f - tx)
                          + (cells[static_cast<std::size_t>(x1 + 4)].*member) * tx;
        return top * (1.0f - ty) + bot * ty;
    };

    const float effCutoffBase = std::clamp(readParam(cutoffParam, 18000.0f) * std::pow(2.0f, interpCell(&TransformCell::cutoffOctaves)), 20.0f, 20000.0f);
    const float effResPct = std::clamp(readParam(resonanceParam, 0.0f) + interpCell(&TransformCell::resonanceDelta), 0.0f, 100.0f);
    const int filterType = std::clamp(juce::roundToInt(readParam(filterTypeParam, 0.0f)), 0, 2);
    const float filterEnvAmt = std::clamp(readParam(filterEnvParam, 0.0f) * 0.01f, -1.0f, 1.0f);
    const float effBright = std::clamp(readParam(brightnessParam, 0.0f) + interpCell(&TransformCell::brightnessDelta), -50.0f, 75.0f);
    const float effDrive = std::clamp(readParam(driveParam, 0.0f) + interpCell(&TransformCell::driveDelta), 0.0f, 100.0f) * 0.01f;
    const float effWidth = std::clamp(readParam(widthParam, 100.0f) + interpCell(&TransformCell::widthDelta), 0.0f, 200.0f) * 0.01f;
    const float lfoRateHz = std::clamp(readParam(lfoRateParam, 2.2f), 0.1f, 16.0f);
    const float effLfoDepth = std::clamp(readParam(lfoDepthParam, 0.0f) + interpCell(&TransformCell::lfoDepthDelta), 0.0f, 100.0f) * 0.01f;
    const int lfoTarget = std::clamp(juce::roundToInt(readParam(lfoTargetParam, 0.0f)), 0, 2);
    const int layerBMode = std::clamp(juce::roundToInt(readParam(layerBModeParam, 0.0f)), 0, 6);
    const float effLayerBMix = std::clamp(readParam(layerBMixParam, 0.0f) + interpCell(&TransformCell::layerBMixDelta), 0.0f, 100.0f) * 0.01f;
    const int layerBOctave = std::clamp(juce::roundToInt(readParam(layerBOctaveParam, 0.0f)), -2, 2);
    const float effSpaceMix = std::clamp(readParam(spaceMixParam, 0.0f) + interpCell(&TransformCell::spaceMixDelta), 0.0f, 100.0f) * 0.01f;

    const float brightCutoff = std::clamp(effCutoffBase * std::pow(2.0f, effBright * 0.025f), 20.0f, 20000.0f);

    // Block targets. Each smoothed parameter moves toward its target one sample at a time (dsp-spec 3).
    // The gates read the targets: a gated stage crossfades over 10 ms when its gate flips.
    const double cutoffTargetOct = std::log2(static_cast<double>(brightCutoff));
    const bool filterBlockWanted = (brightCutoff < 17900.0f)
                                   || (effResPct > 0.5f)
                                   || (filterType != 0)
                                   || (lfoTarget == 0 && effLfoDepth > 0.005f)
                                   || (std::abs(filterEnvAmt) > 0.005f);
    const bool driveWanted = effDrive > 0.005f;

    // Snap to the targets on prepare and reset, and while the instrument is silent, so nothing glides
    // when playback starts.
    const auto snapToTargets = [&]() noexcept {
        smoothCutoffOct = cutoffTargetOct;
        smoothResonance = effResPct;
        smoothDrive = effDrive;
        smoothWidth = effWidth;
        smoothLfoDepth = effLfoDepth;
        smoothLayerBMix = effLayerBMix;
        smoothSpaceMix = effSpaceMix;
        driveGateMix = driveWanted ? 1.0f : 0.0f;
        filterGateMix = filterBlockWanted ? 1.0f : 0.0f;
        smoothersNeedSnap = false;
    };
    if (smoothersNeedSnap)
        snapToTargets();

    // The instrument goes idle once no voice sounds and the post-chain tail has run out. The output stays at
    // exact zero from then on; the smoothers follow their targets so nothing glides when the next note
    // starts, and the drive history and the master filter start the next note from a true zero.
    const auto goIdle = [&]() noexcept {
        snapToTargets();
        drivePrevInL = 0.0;
        drivePrevInR = 0.0;
        drivePrevFL = 0.0;
        drivePrevFR = 0.0;
        drivePrevFGain = -1.0;
        driveDcInL = driveDcOutL = driveDcInR = driveDcOutR = 0.0;
        masterFilterL.reset();
        masterFilterR.reset();
    };

    // The post chain rings on after the last voice stops: 50 ms for the master filter and the DC blocker,
    // or, with Space on, until the echo loop has fallen 120 dB. Each pass through the loop scales the echo
    // by its feedback and takes at most 87 ms. The old fixed 1.1 s cut the echo off near -40 dB.
    const double spaceFeedback = 0.45 + 0.30 * static_cast<double>(effSpaceMix);
    const int tailLength = effSpaceMix > 0.005f
                               ? static_cast<int>(currentSampleRate * 0.087 * (120.0 / (-20.0 * std::log10(spaceFeedback))))
                               : static_cast<int>(currentSampleRate * 0.05);

    // Everything the voice renderer needs that is constant for the whole block, except the layer B mix,
    // which is smoothed per sample.
    BlockParams blockParams { layerBMode, layerBOctave, effLayerBMix };

    int eventCount = 0;
    int firstOverflow = -1;

    if (fc.bufferForMidiMessages != nullptr) {
        if (fc.bufferForMidiMessages->isAllNotesOff)
            releaseAllVoicesAudioThread(false);

        const int totalMsgs = fc.bufferForMidiMessages->size();
        for (int i = 0; i < totalMsgs; ++i) {
            const auto& msg = (*fc.bufferForMidiMessages)[i];
            const int offset = std::clamp(
                juce::roundToInt(msg.getTimeStamp() * currentSampleRate),
                0,
                numSamples - 1);

            if (eventCount < kMaxBlockEvents) {
                blockEvents[static_cast<std::size_t>(eventCount++)] = { offset, i };
            } else if (firstOverflow < 0) {
                firstOverflow = i;
            }
        }

        // The events keep their exact sample positions. A deterministic sort on (position, message order)
        // is the stable order, and it never allocates.
        std::sort(blockEvents.begin(), blockEvents.begin() + eventCount,
                  [](const BlockEvent& a, const BlockEvent& b) noexcept {
                      return a.sampleOffset != b.sampleOffset ? a.sampleOffset < b.sampleOffset
                                                              : a.msgIndex < b.msgIndex;
                  });

        // Past the capacity (dsp-spec 4): note-offs go first and are never dropped. They take effect at the
        // block start, then the rest of the overflow follows in message order.
        if (firstOverflow >= 0) {
            for (int i = firstOverflow; i < totalMsgs; ++i) {
                const auto& msg = (*fc.bufferForMidiMessages)[i];
                if (msg.isNoteOff())
                    handleMidiMessageAudioThread(msg, preset, bank);
            }
            for (int i = firstOverflow; i < totalMsgs; ++i) {
                const auto& msg = (*fc.bufferForMidiMessages)[i];
                if (!msg.isNoteOff())
                    handleMidiMessageAudioThread(msg, preset, bank);
            }
        }
    }

    float* outL = fc.destBuffer->getWritePointer(0, startSample);
    float* outR = (numChannels > 1) ? fc.destBuffer->getWritePointer(1, startSample) : nullptr;
    const auto bankGeneration = publishedBankGeneration.load(std::memory_order_acquire);

    const float srF = static_cast<float>(currentSampleRate);

    // A gate's crossfade moves toward 0 or 1 by one 10 ms step per sample.
    const auto stepToward = [](float current, float target, float step) noexcept {
        if (current < target)
            return std::min(target, current + step);
        if (current > target)
            return std::max(target, current - step);
        return current;
    };

    // Reads a fractional echo tap, linear interpolation between the two neighbouring samples (dsp-spec 2).
    const auto readEchoTap = [](const std::array<float, kSpaceBufSize>& buffer, int writePos, float delaySamples) noexcept {
        const float pos = static_cast<float>(writePos) - delaySamples;
        const float wrapped = pos < 0.0f ? pos + static_cast<float>(kSpaceBufSize) : pos;
        const float floorPos = std::floor(wrapped);
        const int i0 = static_cast<int>(floorPos) & (kSpaceBufSize - 1);
        const int i1 = (i0 + 1) & (kSpaceBufSize - 1);
        const float frac = wrapped - floorPos;
        return buffer[static_cast<std::size_t>(i0)]
               + frac * (buffer[static_cast<std::size_t>(i1)] - buffer[static_cast<std::size_t>(i0)]);
    };

    int cursor = 0;
    int nextEventIdx = 0;

    while (cursor < numSamples) {
        while (nextEventIdx < eventCount
               && blockEvents[static_cast<std::size_t>(nextEventIdx)].sampleOffset <= cursor) {
            const int msgIdx = blockEvents[static_cast<std::size_t>(nextEventIdx)].msgIndex;
            handleMidiMessageAudioThread((*fc.bufferForMidiMessages)[msgIdx], preset, bank);
            ++nextEventIdx;
        }

        const int segmentEnd = (nextEventIdx < eventCount)
                                   ? std::min(numSamples, blockEvents[static_cast<std::size_t>(nextEventIdx)].sampleOffset)
                                   : numSamples;

        std::array<int, kMaxVoices + kFadeVoices> activeVoiceIndices {};
        int activeVoiceCount = 0;
        bool anyFreeVibratoVoice = false;
        bool anyTremoloVoice = false;
        bool anyElectricPianoVoice = false;
        for (int vi = 0; vi < static_cast<int>(voices.size()); ++vi) {
            const auto& v = voices[static_cast<std::size_t>(vi)];
            if (v.active) {
                activeVoiceIndices[static_cast<std::size_t>(activeVoiceCount++)] = vi;
                // These modes keep a small constant vibrato term, so their pitch
                // moves even with the mod wheel at zero.
                if (v.mode == VoiceMode::analogPad
                    || v.mode == VoiceMode::polySawPad
                    || v.mode == VoiceMode::ensembleStrings)
                    anyFreeVibratoVoice = true;
                if (v.mode == VoiceMode::electricPiano)
                    anyElectricPianoVoice = true;
                else if (v.mode == VoiceMode::analogPad
                         || v.mode == VoiceMode::wurliReed
                         || v.mode == VoiceMode::drawbarOrgan)
                    anyTremoloVoice = true;
            }
        }

        if (activeVoiceCount == 0 && tailSamplesLeft <= 0) {
            // Buffer is already cleared to exact 0.0f: advance cursor with zero CPU work.
            goIdle();
            masterFilterWasActive = false;
            cursor = segmentEnd;
            continue;
        }

        bool voicesSounding = activeVoiceCount > 0;
        for (int s = cursor; s < segmentEnd; ++s) {
            if (!voicesSounding && tailSamplesLeft <= 0) {
                // The tail ran out inside this segment: go idle on this exact sample, before any state moves,
                // just as a segment start would. The rest of the buffer stays at exact zero.
                goIdle();
                masterFilterWasActive = false;
                break;
            }

            pitchBendSmoothed += (pitchBendTarget - pitchBendSmoothed) * smoothAlpha;
            modWheelSmoothed += (modWheelTarget - modWheelSmoothed) * smoothAlpha;
            expressionSmoothed += (expressionTarget - expressionSmoothed) * smoothAlpha;
            cc74Smoothed += (cc74Target - cc74Smoothed) * smoothAlpha;

            // One smoothing stage per parameter, per sample (dsp-spec 3). The cutoff moves in octaves.
            smoothCutoffOct += (cutoffTargetOct - smoothCutoffOct) * cutoffAlpha;
            if (std::abs(cutoffTargetOct - smoothCutoffOct) < 1.0e-6)
                smoothCutoffOct = cutoffTargetOct;
            smoothResonance += (effResPct - smoothResonance) * alpha20;
            smoothDrive += (effDrive - smoothDrive) * alpha10;
            smoothWidth += (effWidth - smoothWidth) * alpha10;
            smoothLfoDepth += (effLfoDepth - smoothLfoDepth) * alpha10;
            smoothLayerBMix += (effLayerBMix - smoothLayerBMix) * alpha10;
            smoothSpaceMix += (effSpaceMix - smoothSpaceMix) * alpha10;

            // The converged cutoff is the block target itself, so a static cutoff costs no pow.
            float cutoffS = brightCutoff;
            if (smoothCutoffOct != cutoffTargetOct) {
                tests::countPowCall();
                cutoffS = static_cast<float>(std::pow(2.0, smoothCutoffOct));
            }
            const float resS = smoothResonance;
            const float filterQ = 0.55f + (resS * 0.01f) * 5.2f;
            const float driveS = smoothDrive;
            // g = 5.5 d, floored so the shaper never divides by zero (dsp-spec 2).
            const double driveG = std::max(5.5 * static_cast<double>(driveS), 1.0e-6);
            const float widthS = smoothWidth;
            const float depthS = smoothLfoDepth;
            const float spaceS = smoothSpaceMix;
            blockParams.layerBMix = smoothLayerBMix;

            // The LFO runs at its chosen rate with a depth, and at 5.2 Hz when idle. The rate eases between
            // the two over the 0 to 0.5 % depth range, so no gate switches the phase speed (dsp-spec 3).
            const double lfoRateNow = 5.2 + (static_cast<double>(lfoRateHz) - 5.2)
                                                * std::clamp(static_cast<double>(depthS) * 200.0, 0.0, 1.0);
            lfoPhase += lfoRateNow / std::max(8000.0, currentSampleRate);
            if (lfoPhase >= 1.0)
                lfoPhase -= 1.0;

            const bool lfoDrivesFilter = (lfoTarget == 0) && (depthS > 1.0e-6f);
            const float effectiveVibProbe = modWheelSmoothed + (lfoTarget == 1 ? depthS * 0.85f : 0.0f);
            const float lfoSin = [&] {
                // The sine advances the phase every sample, but is only evaluated when
                // something multiplies it by a non zero value.
                const bool needed = anyFreeVibratoVoice
                                    || (effectiveVibProbe != 0.0f)
                                    || lfoDrivesFilter;
                if (!needed)
                    return 0.0f;

                tests::countLfoSinCall();
                return static_cast<float>(std::sin(lfoPhase * kTwoPi));
            }();
            const float effectiveVibMod = modWheelSmoothed + (lfoTarget == 1 ? depthS * 0.85f : 0.0f);
            const bool tremoloNeeded = anyTremoloVoice
                                       || (anyElectricPianoVoice && modWheelSmoothed != 0.0f)
                                       || (lfoTarget == 2 && depthS != 0.0f);
            const float tremoloLfo = tremoloNeeded
                                         ? static_cast<float>(std::sin(lfoPhase * kTwoPi * (lfoTarget == 2 ? 1.0 : 0.72)))
                                         : 0.0f;
            const float pitchBendRatio = (std::abs(pitchBendSmoothed) > 1.0e-5f)
                                             ? static_cast<float>(std::pow(2.0, static_cast<double>(pitchBendSmoothed) / 12.0))
                                             : 1.0f;

            float sumL = 0.0f;
            float sumR = 0.0f;
            float envAccum = 0.0f;
            int envCount = 0;

            for (int idx = 0; idx < activeVoiceCount;) {
                const int vi = activeVoiceIndices[static_cast<std::size_t>(idx)];
                auto& v = voices[static_cast<std::size_t>(vi)];

                envAccum += v.envLevel;
                ++envCount;
                if (v.fading) {
                    // A choked or stolen voice: its output follows the smoothstep fade curve down to silence
                    // over 5 ms (or its off_mode time), and then the voice is deactivated (dsp-spec 4).
                    float voiceL = 0.0f;
                    float voiceR = 0.0f;
                    renderVoiceSample(v, bank, bankGeneration, blockParams, pitchBendRatio, effectiveVibMod, lfoSin, tremoloLfo, voiceL, voiceR);
                    const float fadeGain = chokeFadeCurve(v.fadeGain);
                    sumL += voiceL * fadeGain;
                    sumR += voiceR * fadeGain;
                    v.fadeGain -= v.fadeStep;
                    if (v.fadeGain <= 0.0f)
                        deactivateVoice(v);
                } else {
                    renderVoiceSample(v, bank, bankGeneration, blockParams, pitchBendRatio, effectiveVibMod, lfoSin, tremoloLfo, sumL, sumR);
                }

                if (!v.active) {
                    for (int k = idx; k + 1 < activeVoiceCount; ++k)
                        activeVoiceIndices[static_cast<std::size_t>(k)] = activeVoiceIndices[static_cast<std::size_t>(k + 1)];
                    --activeVoiceCount;
                } else {
                    ++idx;
                }
            }

            const bool stillSounding = activeVoiceCount > 0;

            // The tail restarts on every sample a voice is left sounding, and counts down once none is.
            voicesSounding = stillSounding;
            if (stillSounding)
                tailSamplesLeft = tailLength;
            else if (tailSamplesLeft > 0)
                --tailSamplesLeft;

            // The post-shaping chain (dsp-spec 2 and 3). It runs whenever the instrument sounds. Its gated
            // stages crossfade in and out over 10 ms, so no threshold makes a step.
            if (lfoTarget == 2) {
                const float trem = 1.0f - depthS * 0.55f * (0.5f - 0.5f * tremoloLfo);
                sumL *= trem;
                sumR *= trem;
            }

            // Drive (dsp-spec 2): y = (1 + g^2)^(1/4) * tanh(g x) / g, with ADAA1 in double, then a 7 Hz DC
            // blocker. When the gate is closed (0), skip ADAA1/DC arithmetic and track input directly.
            driveGateMix = stepToward(driveGateMix, driveWanted ? 1.0f : 0.0f, gateStep);
            const double dryInL = static_cast<double>(sumL);
            const double dryInR = static_cast<double>(sumR);
            if (driveGateMix > 0.0f) {
                const double outScale = std::sqrt(std::sqrt(1.0 + driveG * driveG)) / driveG;
                if (driveG != drivePrevFGain) {
                    drivePrevFL = lnCoshD(driveG * drivePrevInL);
                    drivePrevFR = lnCoshD(driveG * drivePrevInR);
                    drivePrevFGain = driveG;
                }
                const double u1L = driveG * dryInL;
                const double u1R = driveG * dryInR;
                const double f1L = lnCoshD(u1L);
                const double f1R = lnCoshD(u1R);
                const double shapedL = adaaTanhCached(driveG * drivePrevInL, drivePrevFL, u1L, f1L) * outScale;
                const double shapedR = adaaTanhCached(driveG * drivePrevInR, drivePrevFR, u1R, f1R) * outScale;
                drivePrevFL = f1L;
                drivePrevFR = f1R;
                driveDcOutL = shapedL - driveDcInL + driveDcCoeff * driveDcOutL;
                driveDcInL = shapedL;
                driveDcOutR = shapedR - driveDcInR + driveDcCoeff * driveDcOutR;
                driveDcInR = shapedR;
                const float wetL = static_cast<float>(driveDcOutL);
                const float wetR = static_cast<float>(driveDcOutR);
                sumL += (wetL - sumL) * driveGateMix;
                sumR += (wetR - sumR) * driveGateMix;
            } else {
                driveDcInL = dryInL;
                driveDcInR = dryInR;
                driveDcOutL = dryInL;
                driveDcOutR = dryInR;
                drivePrevFGain = -1.0;
            }
            drivePrevInL = dryInL;
            drivePrevInR = dryInR;

            // Master filter (dsp-spec 3). Skip processing while the gate is 0.
            const float cc74Gate = std::abs(cc74Smoothed) > 0.005f ? 1.0f : 0.0f;
            filterGateMix = stepToward(filterGateMix, (filterBlockWanted || cc74Gate > 0.0f) ? 1.0f : 0.0f, gateStep);
            if (filterGateMix > 0.0f) {
                masterFilterWasActive = true;
                const float avgEnv = envCount > 0 ? (envAccum / static_cast<float>(envCount)) : 0.0f;
                const float lfoOct = (lfoTarget == 0) ? (lfoSin * depthS * 2.5f) : 0.0f;
                const float envOct = avgEnv * filterEnvAmt * 3.0f;
                const float ccOct = cc74Smoothed;
                // With no modulation the pow is the identity, so a static cutoff costs
                // no transcendental call (plan 22 item 2H-B10).
                float dynCut = std::clamp(cutoffS, 20.0f, 20000.0f);
                if (std::abs(lfoOct) + std::abs(envOct) + std::abs(ccOct) > 1.0e-6f) {
                    tests::countPowCall();
                    dynCut = std::clamp(cutoffS * std::pow(2.0f, lfoOct + envOct + ccOct), 20.0f, 20000.0f);
                }
                float lpL = 0.0f, bpL = 0.0f, hpL = 0.0f;
                float lpR = 0.0f, bpR = 0.0f, hpR = 0.0f;
                TptSvf::processStereo(masterFilterL, masterFilterR, sumL, sumR, dynCut, filterQ, srF,
                                      lpL, bpL, hpL, lpR, bpR, hpR);
                const float filteredL = (filterType == 1) ? bpL : ((filterType == 2) ? hpL : lpL);
                const float filteredR = (filterType == 1) ? bpR : ((filterType == 2) ? hpR : lpR);
                sumL += (filteredL - sumL) * filterGateMix;
                sumR += (filteredR - sumR) * filterGateMix;
            } else if (masterFilterWasActive) {
                masterFilterL.reset();
                masterFilterR.reset();
                masterFilterWasActive = false;
            }

            // Stereo width (dsp-spec 3). It always runs; at width 1 it passes the signal through.
            {
                const float mid = 0.5f * (sumL + sumR);
                const float side = 0.5f * (sumL - sumR) * widthS;
                sumL = mid + side;
                sumR = mid - side;
            }

            // Space echo (dsp-spec 2): taps at 59.2 ms (left) and 87.0 ms (right), low-passed at 3.3 kHz. The
            // feedback is one continuous function of the mix, so no threshold changes the loop.
            if (spaceS != 0.0f || effSpaceMix != 0.0f) {
                spaceBufActive = true;
                const float tapL = readEchoTap(spaceBufL, spaceWritePos, spaceDelayLSamples);
                const float tapR = readEchoTap(spaceBufR, spaceWritePos, spaceDelayRSamples);
                spaceLpL += spaceTapLpCoeff * (tapL - spaceLpL);
                spaceLpR += spaceTapLpCoeff * (tapR - spaceLpR);
                const float fb = 0.45f + spaceS * 0.30f;
                const float inMixL = sumL * 0.55f + spaceLpR * fb;
                const float inMixR = sumR * 0.55f + spaceLpL * fb;
                spaceBufL[static_cast<std::size_t>(spaceWritePos)] = std::isfinite(inMixL) ? inMixL : 0.0f;
                spaceBufR[static_cast<std::size_t>(spaceWritePos)] = std::isfinite(inMixR) ? inMixR : 0.0f;
                spaceWritePos = (spaceWritePos + 1) & (kSpaceBufSize - 1);
                const float wetScale = spaceS * 0.65f;
                sumL = sumL * (1.0f - spaceS * 0.25f) + tapL * wetScale;
                sumR = sumR * (1.0f - spaceS * 0.25f) + tapR * wetScale;
            } else if (spaceBufActive) {
                spaceBufL.fill(0.0f);
                spaceBufR.fill(0.0f);
                spaceLpL = 0.0f;
                spaceLpR = 0.0f;
                spaceWritePos = 0;
                spaceBufActive = false;
            }

            sumL *= expressionSmoothed;
            sumR *= expressionSmoothed;

            // No output soft clipper (dsp-spec 2): the master limiter is the only safety stage. The finite
            // guard stays.
            const float finalL = std::isfinite(sumL) ? sumL : 0.0f;
            const float finalR = std::isfinite(sumR) ? sumR : 0.0f;

            if (outR != nullptr) {
                outL[s] = finalL;
                outR[s] = finalR;
            } else {
                outL[s] = 0.5f * (finalL + finalR);
            }
        }

        cursor = segmentEnd;
    }
}

} // namespace kantus
