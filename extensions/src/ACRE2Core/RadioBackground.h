#pragma once
/*
 * TRE radio background: the sound of the talker's game goes out on the radio with their voice.
 *
 * While a player transmits on a radio, the TeamSpeak plugin captures the sound of their Arma (GameAudioCapture) and
 * sends it in the same voice stream as their voice, moved above it:
 *
 *     voice 0-9 kHz | gap | game sound 250-3800 Hz shifted up by 11.5 kHz to 11.75-15.3 kHz
 *
 * (single sideband, Weaver method). Every listener takes the two apart again (BackgroundDecoder):
 *  - players near the talker hear the voice only: they hear the game sound themselves, so no echo;
 *  - radios get the voice and the game sound, which then goes through the radio's sound like the voice does.
 * The radio voice band ends around 3.5 kHz, so the game sound needs no more than 250-3800 Hz. TeamSpeak's Opus codec
 * carries the shifted band (tested with libopus at TeamSpeak's bit rates; the codec check is in the TS3 client).
 *
 * Standard library only, so extensions/tests/tre_audio_lab.cpp can test it. 48 kHz, the TeamSpeak sample rate.
 */

#include "RadioBackgroundData.h"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace tre {
namespace dsp {

// Cascade of second-order sections (transposed direct form II, double: the narrow Weaver low-pass needs it).
template <int Sections>
class SosFilter {
public:
    void setup(const double (*coefficients)[5]) {
        m_coefficients = coefficients;
        reset();
    }
    void reset() {
        for (auto &state : m_state) {
            state[0] = state[1] = 0.0;
        }
    }
    inline double process(double x) {
        for (int i = 0; i < Sections; ++i) {
            const double *c = m_coefficients[i];
            double *z = m_state[i];
            const double y = c[0] * x + z[0];
            z[0] = c[1] * x - c[3] * y + z[1];
            z[1] = c[2] * x - c[4] * y;
            x = y;
        }
        return x;
    }
private:
    const double (*m_coefficients)[5] = nullptr;
    double m_state[Sections][2] = {};
};

// Quadrature oscillator (cos, sin) by rotating a unit vector; renormalised now and then so it does not drift.
class Phasor {
public:
    void setFrequency(double frequency);
    void reset();
    inline void step() {
        const double c = m_cos * m_stepCos - m_sin * m_stepSin;
        m_sin = m_sin * m_stepCos + m_cos * m_stepSin;
        m_cos = c;
        if (++m_count == 4096) {
            renormalise();
        }
    }
    double cosine() const { return m_cos; }
    double sine() const { return m_sin; }
private:
    void renormalise();
    double m_cos = 1.0, m_sin = 0.0;
    double m_stepCos = 1.0, m_stepSin = 0.0;
    int m_count = 0;
};

// Talker side: removes the voice above 9 kHz and adds the game sound, shifted up, to the microphone audio.
class BackgroundEncoder {
public:
    BackgroundEncoder();
    void reset();
    // samples: interleaved 16-bit audio (1 or 2 channels; every channel gets the same game sound).
    // game: frames samples of mono game sound, -1..1 full scale, already levelled (BackgroundLeveller); null = silence.
    void process(short *samples, int frames, int channels, const float *game);
private:
    SosFilter<background::kVoiceLowPassSections> m_voice[2];
    SosFilter<background::kWeaverLowPassSections> m_lowPassI, m_lowPassQ;
    Phasor m_down; // band centre to 0 Hz
    Phasor m_up;   // 0 Hz to shift + band centre
};

// Listener side: splits a talker's audio into voice (for direct speech) and game sound (only for radios).
class BackgroundDecoder {
public:
    BackgroundDecoder();
    void reset();
    // in: interleaved 16-bit audio, the first channel is used. voice and game: frames mono samples each.
    void process(const short *in, int frames, int channels, short *voice, short *game);
private:
    SosFilter<background::kListenerLowPassSections> m_voice;
    SosFilter<background::kWeaverLowPassSections> m_lowPassI, m_lowPassQ;
    Phasor m_down; // shift + band centre to 0 Hz
    Phasor m_up;   // 0 Hz to band centre
};

// Single producer (the capture thread), single consumer (TeamSpeak's capture thread) buffer of mono game sound.
// Keeps the delay between kTargetLatency and kMaxLatency: when the two sound cards' clocks drift apart or the
// consumer stalls, the oldest audio is dropped; after running dry it waits until kTargetLatency is buffered again.
// When it fills up (nobody reads), new audio is dropped and the consumer is told: it throws the old audio away.
class BackgroundRing {
public:
    static constexpr int kCapacity = 1 << 15;  // 0.68 s
    static constexpr int kTargetLatency = 1440; // 30 ms
    static constexpr int kMaxLatency = 4800;    // 100 ms

    // Producer
    void push(const float *samples, int count);
    // Consumer: always fills count samples (silence where there is no game sound). Returns the samples of real audio;
    // first (optional) gets the position of the first of them (see writePosition).
    int pop(float *out, int count, uint32_t *first = nullptr, int primeSamples = kTargetLatency);
    // Consumer: forget what is buffered (start of a transmission: no stale audio).
    void flush();
    int available() const;
    // Position after the newest sample pushed so far: samples popped from here on were captured after this call.
    uint32_t writePosition() const { return m_write.load(std::memory_order_acquire); }
private:
    std::vector<float> m_buffer = std::vector<float>(kCapacity, 0.0f);
    std::atomic<uint32_t> m_write{0};
    std::atomic<uint32_t> m_read{0};
    std::atomic<bool> m_overflow{false}; // set by the producer when it had to drop audio
    bool m_primed = false;
};

// Level of the game sound before it is sent: the gain the game asks for (setRadioBackground: compensates the
// player's own volume settings and earplugs, times the background level setting), opened and closed with a short
// fade (gate: map, dialogs, ear ringing... see tre_sys_core_fnc_radioBackgroundPFH) and a peak limiter, so loud
// explosions cannot overload the voice stream or drown the voice.
class BackgroundLeveller {
public:
    // Highest game sound sample (full scale 1): about 6 dB under typical voice peaks after TeamSpeak's AGC, so bangs
    // come through loud but the voice stays understandable
    static constexpr float kPeak = 0.25f;

    void reset();
    void setTarget(bool open, float gain);
    void process(float *samples, int count);
    float currentGain() const { return m_gain; }
private:
    float m_targetGain = 0.0f;
    float m_gain = 0.0f;
    float m_envelope = 0.0f;
};

// Balances game sound against the talker's own voice. The leveller alone sends it at the same level for
// everyone, so a player with a quiet microphone was buried and steady noise (rotors, engines) came out about as loud
// as the voice. This follows each talker's voice level instead:
//  - steady sound (wind, distant fire, engines) stays kSteadyBelowVoiceDb under the talker's average voice loudness,
//  - shots stay below voice peaks, but a loud blast nearby (bass far over its average of the last second, so not an
//    engine) can briefly exceed them. Without a crack it is not lifted: air and distance take that first, so far
//    explosions stay far,
//  - while the talker is speaking it is kDuckDb quieter still (held for a moment after each word, so it does not
//    pump); between words and with the button held in silence it comes back,
//  - headset (crew on a vehicle intercom: pilots, tank crew...): a noise-cancelling microphone. Sound at the steady
//    noise floor (rotor, engine) is turned down by kHeadsetCutDb, sound well above it (shots, bangs, blade slap) passes.
// The level setting moves all of these together: 0.5 (default) gives the values below, 1 is 6 dB louder.
class BackgroundShaper {
public:
    // Of the part the radio can carry
    static constexpr float kSteadyBelowVoiceDb = 14.0f;
    static constexpr float kPeakBelowVoicePeakDb = 6.0f;
    static constexpr float kDuckDb = 6.0f;
    static constexpr float kHeadsetCutDb = 12.0f;
    // Before the talker has said anything: a typical voice after TeamSpeak's processing (RMS, full scale 1)
    static constexpr float kDefaultVoiceLevel = 0.1f;

    BackgroundShaper() { restart(); }
    // Start of a transmission: forget the sound of the last one, keep what was learned about the voice
    void restart();
    // voice: the microphone block (interleaved 16-bit, the first channel is measured). game: frames mono samples of
    // game sound, already levelled (BackgroundLeveller), changed in place. level: the level setting (0.1-1).
    // open: the game sound is let through (gate open, sending); while it is not, the noise floor is not measured.
    void process(const short *voice, int frames, int channels, float *game, float level, bool headset, bool open = true);
    // Average loudness of the talker's voice while speaking (RMS, full scale 1)
    float voiceLevel() const { return std::pow(10.0f, m_voiceDb / 20.0f); }
    // Typical peaks of the talker's voice (full scale 1)
    float voicePeak() const { return std::pow(10.0f, m_voicePeakDb / 20.0f); }
private:
    static constexpr int kFloorParts = 8;
    static constexpr float kNoFloor = 1e9f;
    static constexpr int kWarmupFrames = 8;     // 80 ms after silence: 30 ms fade-in, 20 ms smoothing, margin
    static constexpr int kSettle = 9600;        // 200 ms: buffering, warm-up, margin
    // Forget the measured noise floor (start of a transmission, the gate opening again)
    static constexpr int kFrame = 480; // 10 ms at 48 kHz
    static constexpr float kVoiceGate = 0.003f * 0.003f; // -50 dBFS
    static constexpr float kGameGate = 1e-9f;
    struct VoiceLimits {
        float speakingPower;
        float steadyCeiling;
        float peakCeiling;
    };
    VoiceLimits voiceLimits(float scale) const;
    bool learnVoiceFrame(float speakingPower);
    void updateFloor();
    float noiseFloor() const;
    void restartFloor();
    // Voice (learned levels are kept from one transmission to the next)
    float m_voiceFast = 0.0f;               // power, 10 ms
    float m_voiceDb = -20.0f;               // level while speaking, dBFS (kDefaultVoiceLevel)
    float m_voicePeakDb = -6.0f;            // peaks while speaking, dBFS
    float m_voiceFrame = 0.0f;              // power summed over the current 10 ms frame
    float m_voicePeakFrame = 0.0f;
    int m_voiceFrameSamples = 0;
    int m_learnedFrames = 0;                // speech frames learned from (the first ones learn fast)
    int m_speakingHold = 0;                 // samples left of "speaking"
    // Speech quieter than the learned level by more than the speech threshold (a quiet microphone from the start, or
    // a talker who was much louder before): the threshold comes down to it after a while, so it is learned too.
    // Only sound that rises and falls like speech counts, not steady noise from the microphone.
    static constexpr float kNoQuietSpeech = 0.0f; // over any learned level: the threshold follows m_voiceDb only
    static constexpr int kMicWindow = 50;         // 10 ms frames: 0.5 s of microphone frame levels
    float m_quietSpeechDb = kNoQuietSpeech; // level of the missed speech, dBFS
    int m_quietSpeechFrames = 0;            // speech frames learned since the threshold came down
    int m_missedFrames = 0;                 // speech-like frames under the threshold since the last speech
    float m_missedPeakDb = -120.0f;         // loudest of them, dBFS
    float m_micWindow[kMicWindow] = {};     // microphone frame levels, dBFS
    int m_micWindowPos = 0;
    int m_micWindowFill = 0;                // frames in the window since the transmission started
    // Game
    float m_carriedBass = 0.0f;             // high-pass states: what the radio can carry
    float m_carriedBass2 = 0.0f;
    float m_gamePower = 0.0f;               // power of what the radio can carry, 20 ms
    float m_gameEnvelope = 0.0f;            // power, 5 ms (headset: onsets)
    float m_gameSlow = 0.0f;                // power, 100 ms (headset: onsets)
    int m_onsetHold = 0;                    // samples left of the headset kept open for a sudden sound
    float m_bass = 0.0f;
    float m_bassPower = 0.0f;
    float m_bassAverage = 0.0f;             // power, 1 s: an engine is about as loud as its own average, a blast far over it
    int m_blastWarmup = 0;
    int m_blastHold = 0;
    float m_blastMix = 0.0f;
    float m_blastNear = 0.0f;               // 0-1: how much of the boost this blast gets (none without a crack: far away)
    float m_blastDull = 0.0f;               // high-pass states: its crack, over 1.2 kHz
    float m_blastDull2 = 0.0f;
    float m_blastPower = 0.0f;              // power of the crack, 5 ms
    float m_blastCrack = 0.0f;              // the same, held for a moment: the crack comes before the bass
    float m_delayedBass = 0.0f;
    float m_residualBass = 0.0f;
    static constexpr int kLookahead = 240;  // 5 ms: the game sound goes out this much later
    float m_lookahead[kLookahead] = {};
    int m_lookaheadPos = 0;
    float m_floorMin[kFloorParts] = {};     // minimum statistics: minimum of each 190 ms part of the last 1.5 s
    float m_floorCurrent = kNoFloor;
    int m_floorFrames = 0;                  // 10 ms frames in the current part
    int m_floorPart = 0;
    int m_floorWarmup = 0;                  // 10 ms frames left before the floor is tracked again
    int m_silentFrames = 0;                 // 10 ms frames of silence in a row
    int m_settle = 0;                       // samples left in which sound without a known floor counts as steady
    bool m_gameOpen = false;                // the game sound was let through in the last block
    float m_headsetGain = 1.0f;
    float m_steadyGain = 1.0f;
    float m_duckGain = 1.0f;
    float m_peakEnvelope = 0.0f;
};

// TeamSpeak's capture thread: the game sound for one block of microphone audio, taken from the ring and levelled.
// Only sound captured while the gate was open goes out: when the gate closes (map opened...) audio that reaches the
// ring afterwards is silenced at once, and audio from before is faded out by the leveller; after the gate opens again,
// sound captured while it was closed is not sent either.
class BackgroundFeed {
public:
    // Start of a transmission: no old audio, gate closed until the first read says otherwise.
    void restart(BackgroundRing &ring);
    // open: gate open now; gain: from the game; send: the band may carry game sound now (false: silence, for example
    // when a listener that cannot take it apart joins the channel during the transmission). Fills count samples.
    void read(BackgroundRing &ring, float *out, int count, bool open, float gain, bool send);
private:
    BackgroundLeveller m_leveller;
    bool m_open = false;
    uint32_t m_openedAt = 0; // ring position where the gate last opened
    uint32_t m_closedAt = 0; // ring position where the gate last closed
};

// Level of the game sound in a transmission, for the plugin log: the talker measures what it sends, every listener
// what arrives (silence there while the talker sent sound means the band was lost on the way).
class BandMeter {
public:
    void reset() { m_peak = 0.0f; m_sumSquares = 0.0; m_frames = 0; }
    // Full scale 1
    void add(const float *samples, int count);
    // 16-bit samples, full scale 32767
    void add(const short *samples, int count);
    int64_t frames() const { return m_frames; }
    // dBFS, kSilence when nothing was measured or all was silent
    float peakDb() const;
    float rmsDb() const;
    static constexpr float kSilence = -120.0f;
private:
    float m_peak = 0.0f;
    double m_sumSquares = 0.0;
    int64_t m_frames = 0;
};

} // namespace dsp
} // namespace tre
