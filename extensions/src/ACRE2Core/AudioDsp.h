#pragma once
/*
 * TRE audio processing: radio voice (analog and digital), wall muffling and spatial filtering.
 *
 * Self-contained (standard library only) so it can be tested and rendered offline by
 * extensions/tests/tre_audio_lab.cpp. All processing is at 48 kHz, the TeamSpeak sample rate.
 *
 * Reference values used below:
 *  - Voice radio audio band roughly 300-3000 Hz, with AGC/compression on the microphone audio.
 *  - Analog FM below threshold: crackling clicks, fading ("picket fencing"), squelch tail at the end.
 *  - Digital voice (vocoder in 20 ms frames): clean until frame errors start, then repeated
 *    ("robotic") frames, then muting.
 *  - Walls attenuate high frequencies much more than low ones (about 6 dB per octave mass law).
 *  - Talker directivity: high frequencies drop behind a talker; low frequencies radiate all round.
 *  - Interaural time difference at most about 0.66 ms (Woodworth model, head radius 8.75 cm).
 */

#include "HrtfData.h"

#include <array>
#include <cstdint>
#include <vector>

#if defined(_M_X64) || defined(_M_AMD64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 1) || defined(__SSE__)
#include <xmmintrin.h>
#define TRE_DSP_MXCSR 1
#else
#define TRE_DSP_MXCSR 0
#endif

namespace tre {
namespace dsp {

constexpr float kSampleRate = 48000.0f;
constexpr float kPi = 3.14159265358979323846f;

// Flushes denormal floats to zero while in scope (SSE FTZ and DAZ), and puts the thread's previous setting back after.
// IIR filters and delay lines fading out in a pause between words reach denormal values (below about 1e-38), and
// many CPUs (Intel in particular) handle those 50-100 times slower: without this a radio voice costs over ten times
// more CPU during pauses. Flushing them changes the sound by nothing audible (they are about -750 dB).
// Used at every audio entry point; it is cheap and nests (the audio thread belongs to TeamSpeak, so it is restored).
class DenormalGuard {
public:
    DenormalGuard() {
#if TRE_DSP_MXCSR
        m_saved = _mm_getcsr();
        if ((m_saved & kFlushBits) != kFlushBits) {
            _mm_setcsr(m_saved | kFlushBits);
        }
#endif
    }
    ~DenormalGuard() {
#if TRE_DSP_MXCSR
        // Always: also puts back the status flags our processing raised, so the caller gets its MXCSR unchanged
        _mm_setcsr(m_saved);
#endif
    }
    DenormalGuard(const DenormalGuard &) = delete;
    DenormalGuard &operator=(const DenormalGuard &) = delete;
private:
    static constexpr unsigned kFlushBits = 0x8040u; // MXCSR bit 15: flush to zero, bit 6: denormals are zero
    unsigned m_saved = 0u;
};

// Small, fast random generator (xorshift32). Each instance gets its own sequence.
class Rng {
public:
    Rng();
    explicit Rng(uint32_t seed);
    uint32_t next();
    float uniform();  // [0, 1)
    float bipolar();  // [-1, 1)
private:
    uint32_t m_state;
};

// Second-order IIR filter (RBJ cookbook), transposed direct form II.
class Biquad {
public:
    void lowPass(float frequency, float q);
    void highPass(float frequency, float q);
    void peak(float frequency, float q, float gainDb);
    void reset();
    // Magnitude response at a frequency (Hz, at kSampleRate).
    float magnitude(float frequency) const;
    inline float process(float x) {
        const float y = m_b0 * x + m_z1;
        m_z1 = m_b1 * x - m_a1 * y + m_z2;
        m_z2 = m_b2 * x - m_a2 * y;
        return y;
    }
private:
    void set(float b0, float b1, float b2, float a0, float a1, float a2);
    float m_b0 = 1.0f, m_b1 = 0.0f, m_b2 = 0.0f, m_a1 = 0.0f, m_a2 = 0.0f;
    float m_z1 = 0.0f, m_z2 = 0.0f;
};

// Fourth-order Butterworth band (two cascaded biquads per edge).
class VoiceBand {
public:
    void setup(float lowCut, float highCut);
    void reset();
    inline float process(float x) {
        return m_lp2.process(m_lp1.process(m_hp2.process(m_hp1.process(x))));
    }
private:
    Biquad m_hp1, m_hp2, m_lp1, m_lp2;
};

// One-pole low-pass.
class OnePole {
public:
    void setCutoff(float frequency);
    void reset(float value = 0.0f) { m_z = value; }
    inline float process(float x) {
        m_z += m_a * (x - m_z);
        return m_z;
    }
private:
    float m_a = 1.0f;
    float m_z = 0.0f;
};

// Pink noise (Paul Kellet's economy filter), roughly -1..1.
class PinkNoise {
public:
    float tick(Rng &rng);
private:
    float m_b0 = 0.0f, m_b1 = 0.0f, m_b2 = 0.0f;
};

// Microphone AGC: brings quiet and loud speech to a similar level, like a radio's audio compressor.
class Agc {
public:
    void reset();
    float process(float x);
    // Gain for x from the level of voice, the talker's voice without the game sound that x also holds. The gain holds
    // while they do not speak ("hang"): turning up in the pauses would make distant shots as loud as close ones.
    float process(float x, float voice);
    float gain() const { return m_gain; }
private:
    float apply(float x, float level, bool raise);
    float m_envelope = 0.0f;
    float m_gain = 1.0f;
    float m_voiceFast = 0.0f; // voice level now (30 ms release)
    float m_voicePeak = 0.0f; // voice level while speaking (3 s release, faster during words)
    float m_voiceFloor = 0.0f; // microphone noise between the words (1 s rise)
};

// tanh for audio saturation: rational approximation (continued fraction, order 9/8), largest error 6.9e-6 (-103 dB,
// below 16-bit resolution), exactly +-1 beyond |x| 6.3. Several times faster than std::tanh, and branch free.
inline float fastTanh(float x) {
    x = x < -7.0f ? -7.0f : (x > 7.0f ? 7.0f : x); // also keeps x^9 far from overflow
    const float x2 = x * x;
    const float numerator = x * (34459425.0f + x2 * (4729725.0f + x2 * (135135.0f + x2 * (990.0f + x2))));
    const float denominator = 34459425.0f + x2 * (16216200.0f + x2 * (945945.0f + x2 * (13860.0f + x2 * 45.0f)));
    const float y = numerator / denominator;
    return y < -1.0f ? -1.0f : (y > 1.0f ? 1.0f : y);
}

// Dot product of two float arrays of any length, with the instruction set of activeSimdLevel().
float dotProduct(const float *a, const float *b, int count);

// Soft limiter: linear below 0.5, smooth saturation towards +-1 above.
float softClip(float x);
// Output safety limiter: linear below 0.9, so it only touches rare peaks.
float safetyClip(float x);

// A sample already scaled to 16-bit range (about +-32767) to a short: clamped, rounded to nearest in one instruction
// (std::lround is a library call per sample, a measurable share of the audio thread's time: tests/tre_perf.cpp).
inline short toShort(const float scaled) {
    const float clamped = scaled < -32768.0f ? -32768.0f : (scaled > 32767.0f ? 32767.0f : scaled);
    return static_cast<short>(_mm_cvtss_si32(_mm_set_ss(clamped)));
}

enum class RadioProfile : int {
    analog = 0,
    digital = 1
};

// Wall muffling: low-pass whose cutoff follows the occlusion value (1 = clear, 0 = fully blocked).
float occlusionCutoff(float occlusion);

class OcclusionFilter {
public:
    void process(float *samples, int count, float occlusion);
    void reset();
    float currentCutoff() const { return m_cutoff; }
private:
    Biquad m_lowPass;
    float m_cutoff = 20000.0f;
    float m_designedCutoff = -1.0f; // cutoff m_lowPass was last designed for (redesigned only when it changes)
    bool m_active = false;
};

// Vehicle cabin: the voice of someone in a closed vehicle heard from outside (or the other way round, or
// between two compartments). Glass and sheet metal pass the low voice and drop the highs steeply, the small
// cabin makes it boxy (low-mid boost, short reflections) and the panels ring a little. The amount is the
// vehicle's attenuation value (0 = open vehicle or none: untouched, 0.5 = car, 0.6 = tank, 1 = maximum).
float cabinCutoff(float amount);

class CabinFilter {
public:
    void process(float *samples, int count, float amount);
    void reset();
    float currentAmount() const { return m_amount; }
private:
    static constexpr int kDelaySize = 512; // power of two, longer than the longest reflection
    void design(float amount);
    Biquad m_lowPass1, m_lowPass2, m_boxy, m_ring;
    std::array<float, kDelaySize> m_delay{};
    int m_writePos = 0;
    float m_amount = 0.0f;
    float m_designed = -1.0f;
    float m_reflection1 = 0.0f, m_reflection2 = 0.0f, m_trim = 1.0f;
};

// Spatial tone: how bright a direct voice sounds for its distance and the directions involved.
//  distance: metres
//  talkerFacing: cosine of the angle between where the talker faces and the direction to the listener
//  listenerFacing: cosine of the angle between where the listener faces and the direction to the talker
float spatialCutoff(float distance, float talkerFacing, float listenerFacing);

// Interaural time difference in seconds for a source at the given lateral position:
// lateral = sine of the azimuth, -1 fully left, +1 fully right (Woodworth model).
float interauralDelay(float lateral);

// Per-voice spatial post filter for the interleaved output: low-pass (spatialCutoff) on all channels and,
// for stereo, the interaural delay on the far ear.
class SpatialPost {
public:
    static constexpr int kMaxChannels = 8;
    static constexpr int kDelayLength = 64; // 1.33 ms, more than the largest interaural delay

    SpatialPost();
    // samples: interleaved 16-bit audio. lateral: see interauralDelay (used only when channels == 2).
    void process(short *samples, int frames, int channels, float cutoff, float lateral);
    void reset();
    float currentDelaySamples(int channel) const { return m_delay[channel]; }
private:
    std::array<std::array<float, kDelayLength>, kMaxChannels> m_lines{};
    std::array<float, kMaxChannels> m_delay{};
    std::array<OnePole, kMaxChannels> m_lowPass{};
    int m_writePos = 0;
    float m_cutoff = 20000.0f;
    float m_designedCutoff = -1.0f; // cutoff m_lowPass was last set to (set again only when it changes)
};

// ------------------------------------------------------------------------------- 3D headphone audio

// Direction of a sound relative to the listener's head: unit vector, x right, y up, z forward.
struct HeadVector {
    float x = 0.0f;
    float y = 0.0f;
    float z = 1.0f;
};

// Instruction set used for the HRTF convolution. The best one the CPU and operating system support is picked on first
// use (AVX-512 in 64-bit builds only); every level gives the same sound, apart from float rounding.
enum class SimdLevel : int {
    scalar = 0,
    sse = 1,
    avx2 = 2,   // AVX2 + FMA
    avx512 = 3  // AVX-512F
};
// Best level of this CPU, operating system and build.
SimdLevel detectedSimdLevel();
// Level in use.
SimdLevel activeSimdLevel();
// For tests and benchmarks: use the given level, at most detectedSimdLevel(). Returns the level now in use.
SimdLevel setSimdLevel(SimdLevel level);
const char *simdLevelName(SimdLevel level);

// Interaural time difference from the HRTF table (seconds, positive: the left ear hears it later).
float hrtfItd(const HeadVector &direction);
// Left ear HRTF filter (hrtf::kTaps taps, minimum phase) for a direction, blended from the 4 nearest grid points.
// The right ear filter of a direction is the left ear filter of the mirrored direction (x negated).
void hrtfLeftEar(const HeadVector &direction, float *filter);

// Level of the binaural voice relative to X3DAudio's distance gain (the sum of its stereo matrix, which pans by
// amplitude). Chosen so the loudness averaged around the listener equals the panning it replaces.
constexpr float kBinauralLevel = 0.78f;

// Binaural rendering of one voice for headphones: places a mono voice at a direction and distance around the
// listener with the measured HRTF of a dummy head (SADIE II KU100). Per voice; keeps its state between calls.
//  - Filters blended between the 4 nearest measured directions and crossfaded every kBlock samples, so moving
//    sources and head turns are smooth. Direction, distance and gain glide between the game's updates.
//  - Interaural time difference applied separately with a fractional delay (no comb filtering when blending).
//  - Close to the head (< 1.2 m) each ear gets its own direction and distance (acoustic parallax), so a
//    whisper next to one ear is much louder in that ear.
//  - Tone (spatialCutoff) applied before the HRTF.
class Binaural {
public:
    static constexpr int kBlock = 32;
    static constexpr int kHistory = 128;     // mono history for the interaural delay (power of two)
    static constexpr float kBaseDelay = 2.0f; // samples on both ears, for the 4-point interpolation

    Binaural();
    void reset();
    bool primed() const { return m_primed; }
    // mono: input; left/right: output (frames samples each, may not alias mono).
    // direction: head-relative direction to the source; distance: metres; gain: distance attenuation and volume;
    // cutoff: tone low-pass in Hz (spatialCutoff).
    void process(const float *mono, float *left, float *right, int frames, const HeadVector &direction, float distance,
        float gain, float cutoff, float strength = 1.0f, const float *pan = nullptr);

    // Exposed for tests.
    float currentDelaySamples(int ear) const { return m_delay[ear]; }
    int filterUpdates() const { return m_filterUpdates; }
private:
    // A delay that stays the same for a block: whole-sample offset from m_monoPos and the 4 interpolation weights.
    struct FixedDelay {
        int offset = 0;
        float weight[4] = { 0.0f, 1.0f, 0.0f, 0.0f };
    };
    static FixedDelay fixedDelay(float delay);
    float readFixed(const FixedDelay &fixed) const;

    void updateFilters(bool snap);
    float readDelayed(float delay) const;

    bool m_primed = false;
    HeadVector m_targetDirection;
    HeadVector m_direction;
    float m_targetDistance = 1.0f;
    float m_distance = 1.0f;
    float m_targetGain = 0.0f;
    float m_gain[2] = { 0.0f, 0.0f };
    float m_nearGain[2] = { 1.0f, 1.0f };
    float m_targetDelay[2] = { 0.0f, 0.0f };
    float m_delay[2] = { 0.0f, 0.0f };
    float m_cutoff = 20000.0f;
    float m_toneCutoff = -1.0f; // cutoff m_tone was last set to (set again only when it changes)
    OnePole m_tone;

    std::array<float, kHistory> m_mono{};
    int m_monoPos = 0;
    // Per ear: the delayed input, oldest first. The first kTaps - 1 samples are the end of the previous block, the
    // current block follows, so every output sample of the block has its kTaps window in one contiguous run.
    std::array<std::array<float, hrtf::kTaps - 1 + kBlock>, 2> m_line{};
    // Per ear: current and previous filters, stored reversed (oldest sample first) for a straight dot product.
    // 16-byte aligned for SSE.
    struct alignas(16) Filter {
        std::array<float, hrtf::kTaps> taps;
    };
    std::array<Filter, 2> m_filter{};
    std::array<Filter, 2> m_previous{};
    HeadVector m_filterDirection[2];
    bool m_crossfade = false;
    // Direction and distance updateFilters last worked from (it does nothing while they stay the same)
    bool m_updated = false;
    HeadVector m_updatedDirection;
    float m_updatedDistance = 0.0f;
    int m_filterUpdates = 0;
};

// Shared room sound for the voices around the listener: early reflections and a late reverb tail, both stereo
// and decorrelated. Voices send a little of their sound to it; this is what makes headphone voices sound
// outside the head instead of inside it. One per mixer (not per voice).
//  enclosure: 0 open field .. 1 closed room; size: typical distance to the surrounding walls in metres.
class Room {
public:
    Room();
    void reset();
    void setEnvironment(float enclosure, float size);
    // Starts a mixer callback of the given length: clears the send buffer.
    void begin(int frames);
    // Adds a voice to the send buffer (frames up to the length given to begin).
    void send(const float *mono, int frames, float gain);
    // Renders the room sound for the current callback into left/right (overwrites). Returns false (and leaves the
    // buffers untouched) when there is nothing to hear: no sends and the tail has died away.
    bool process(float *left, float *right, int frames);

    // Exposed for tests.
    float rt60() const;
    float wetLevel() const;
private:
    static constexpr int kLines = 8;
    static constexpr int kEarlyTaps = 8;
    static constexpr int kInputLength = 16384; // early reflection delay line (341 ms)
    static constexpr int kLineLength = 8192;   // per late reverb delay line

    std::vector<float> m_send;
    bool m_hasSend = false;
    int m_idleSamples = 0;

    float m_targetEnclosure = 0.0f;
    float m_targetSize = 40.0f;
    float m_enclosure = 0.0f;
    float m_size = 40.0f;

    Biquad m_inputHighPass;
    Biquad m_inputLowPass;
    std::vector<float> m_input;
    int m_inputPos = 0;

    std::array<std::vector<float>, kLines> m_lines;
    std::array<int, kLines> m_lineLength{};
    std::array<float, kLines> m_damping{};
    int m_linePos = 0;
};

} // namespace dsp
} // namespace tre
