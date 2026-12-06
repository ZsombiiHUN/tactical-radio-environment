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

namespace tre {
namespace dsp {

constexpr float kSampleRate = 48000.0f;
constexpr float kPi = 3.14159265358979323846f;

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
    float gain() const { return m_gain; }
private:
    float m_envelope = 0.0f;
    float m_gain = 1.0f;
};

// Soft limiter: linear below 0.5, smooth saturation towards +-1 above.
float softClip(float x);
// Output safety limiter: linear below 0.9, so it only touches rare peaks.
float safetyClip(float x);

enum class RadioProfile : int {
    analog = 0,
    digital = 1
};

// Voice through a radio, from the microphone of the transmitter to the speaker of the receiver.
class RadioVoice {
public:
    RadioVoice();
    // samples: mono float audio in -1..1, processed in place.
    // quality: signal quality 0..1 from the game (1 = perfect).
    // noise: false removes hiss and clicks (setting, intercom).
    // loudSpeaker: radio heard through its external speaker.
    void process(float *samples, int count, float quality, RadioProfile profile, bool noise, bool loudSpeaker);
    void reset();

    // Exposed for tests: frames (20 ms) with errors and muted frames since the last reset.
    int digitalFrames() const { return m_framesTotal; }
    int digitalErrorFrames() const { return m_framesErrored; }
    int digitalMutedFrames() const { return m_framesMuted; }
    int analogClicks() const { return m_clickCount; }

    static constexpr int kFrameSamples = 960; // 20 ms vocoder frame

private:
    float processAnalog(float x, float quality, bool noise);
    float processDigital(float x, float quality);
    void startDigitalFrame(float quality);

    Rng m_rng;
    Agc m_agc;
    VoiceBand m_txBand;
    VoiceBand m_rxBandAnalog;
    VoiceBand m_rxBandDigital;
    Biquad m_speakerHighPass;
    Biquad m_speakerResonance;
    PinkNoise m_pink;
    RadioProfile m_lastProfile = RadioProfile::analog;
    bool m_primed = false;

    // analog channel
    float m_fadeTarget = 0.0f;
    float m_fade = 0.0f;
    int m_fadeCountdown = 0;
    float m_click = 0.0f;
    int m_clickCount = 0;
    OnePole m_qualitySmooth;

    // digital channel
    std::array<float, kFrameSamples> m_lastGood{};
    int m_framePos = 0;
    int m_frameMode = 0; // 0 good, 1 repeat, 2 mute
    int m_consecutiveErrors = 0;
    bool m_lastFrameErrored = false;
    float m_weightGood = 1.0f;
    float m_weightRepeat = 0.0f;
    float m_warblePhase = 0.0f;
    float m_hold = 0.0f;
    int m_holdCounter = 0;
    int m_framesTotal = 0;
    int m_framesErrored = 0;
    int m_framesMuted = 0;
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
};

// ------------------------------------------------------------------------------- 3D headphone audio

// Direction of a sound relative to the listener's head: unit vector, x right, y up, z forward.
struct HeadVector {
    float x = 0.0f;
    float y = 0.0f;
    float z = 1.0f;
};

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
        float gain, float cutoff);

    // Exposed for tests.
    float currentDelaySamples(int ear) const { return m_delay[ear]; }
    int filterUpdates() const { return m_filterUpdates; }
private:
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
    OnePole m_tone;

    std::array<float, kHistory> m_mono{};
    int m_monoPos = 0;
    // Per ear: delayed input history written twice so a contiguous window of kTaps samples is always available.
    std::array<std::array<float, 2 * hrtf::kTaps>, 2> m_history{};
    int m_historyPos = 0;
    // Per ear: current and previous filters, stored reversed (oldest sample first) for a straight dot product.
    // 16-byte aligned for SSE.
    struct alignas(16) Filter {
        std::array<float, hrtf::kTaps> taps;
    };
    std::array<Filter, 2> m_filter{};
    std::array<Filter, 2> m_previous{};
    HeadVector m_filterDirection[2];
    bool m_crossfade = false;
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
