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

#include <array>
#include <cstdint>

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

// Spatial tone: how bright a direct voice sounds for its distance and the directions involved.
//  distance: metres
//  talkerFacing: cosine of the angle between where the talker faces and the direction to the listener
//  listenerFacing: cosine of the angle between where the listener faces and the direction to the talker
float spatialCutoff(float distance, float talkerFacing, float listenerFacing);

// Interaural time difference in seconds for a source at the given lateral position:
// lateral = sine of the azimuth, -1 fully left, +1 fully right (Woodworth model).
float interauralDelay(float lateral);

// Per-voice spatial post filter for the interleaved output: distance/directivity low-pass on all
// channels and, for stereo headphones, interaural delay plus a subtle far-ear head-shadow cue.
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
    // Additional far-ear filtering and level attenuation for stereo headphone playback.
    std::array<OnePole, 2> m_headShadow{};
    std::array<float, 2> m_shadowGain{{1.0f, 1.0f}};
    int m_writePos = 0;
    float m_cutoff = 20000.0f;
};

} // namespace dsp
} // namespace tre
