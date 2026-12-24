#pragma once
/*
 * TRE radio voice: the whole path of a voice through a radio link, from the microphone of the transmitting radio to
 * the earpiece or loudspeaker of the receiving one. Every radio has its own character (RadioCharacter): microphone,
 * transmitter audio, voice coding, receiver and speaker.
 *
 * Voice coding (VoiceCodec):
 *  - fm: analog narrowband FM. Pre-emphasis (750 us), deviation limiter and splatter filter in the transmitter.
 *    The link has a carrier-to-noise ratio from the game's signal quality, with slow multipath fading (Rician,
 *    a few Hz). The receiver's output noise follows a typical FM quieting curve, and below the FM threshold
 *    (about 10 dB) the discriminator produces clicks at the rate given by Rice's formula, which merge into
 *    crackle; the voice itself is suppressed as the noise takes over. De-emphasis, receiver audio filter.
 *  - cvsd: 16 kbit/s continuously variable slope delta modulation (the legacy military secure voice of SINCGARS,
 *    VINSON and the PRC-343 personal role radio). 1 bit per sample with syllabic companding (3-bit run
 *    detection). Slightly gritty but very intelligible; bit errors on a weak link sound like crackle, and the
 *    radio mutes when it loses sync.
 *  - lpc: a low-rate linear predictive vocoder at 8 kHz in 22.5 ms frames (like MELPe, STANAG 4591), here as a
 *    residual-excited LPC: the spectral envelope is quantised per frame and interpolated, the true excitation is
 *    kept below 1 kHz and rebuilt above, so it sounds clearly "digital" (smooth, slightly metallic, no
 *    background noise) yet stays easy to understand. On a weak link frames are lost: the decoder conceals them
 *    with the last frame's parameters (the robotic buzz of a vocoder), repeats them fading out, then mutes,
 *    as P25 IMBE and MELPe decoders do.
 *  - wired: vehicle intercom, no radio link: wider band, no noise.
 *
 * The plugin gets the radios as one number per received radio (packRadioSetup), in the existing "signal model"
 * value of the speaking update, so the message layout does not change: 0 and 1 (old mod versions) still mean a
 * generic analog or digital radio.
 */

#include "AudioDsp.h"

#include <array>
#include <cstdint>
#include <vector>

namespace tre {
namespace dsp {

enum class RadioModel : int {
    generic = 0,        // radios without a TRE sound (other mods' radios, old mod versions)
    prc343 = 1,         // AN/PRC-343 personal role radio (2.4 GHz, CVSD voice only)
    prc148 = 2,         // AN/PRC-148 MBITR
    prc152 = 3,         // AN/PRC-152
    prc117f = 4,        // AN/PRC-117F manpack (H-250 handset)
    prc77 = 5,          // AN/PRC-77 (1960s VHF FM manpack, H-189 handset)
    sem52sl = 6,        // SEM 52 SL
    sem70 = 7,          // SEM 70
    bf888s = 8,         // Baofeng BF-888S (cheap UHF handheld)
    intercom = 9,       // vehicle intercom (wired)
    vehicleSpeaker = 10, // loudspeaker of a vehicle radio rack
    prc163 = 11,        // AN/PRC-163 two-channel handheld
    // New radios go here (CfgWeapons tre_soundModel). The setup packs 4 bits per model (packRadioSetup): 12-15 free.
    count
};

// Models that carry a voice (all but the vehicle rack loudspeaker, which only has a speaker).
constexpr bool isVoiceModel(const RadioModel model) {
    return model != RadioModel::vehicleSpeaker && model != RadioModel::count;
}

enum class VoiceCodec : int {
    fm = 0,
    cvsd = 1,
    lpc = 2,
    wired = 3
};

struct RadioCharacter {
    const char *name;
    // Transmitter: microphone band and presence peak, how hard the deviation limiter is driven, digital voice
    float micLow, micHigh;
    float micPeakHz, micPeakDb;
    float limiterDrive;
    VoiceCodec digitalCodec; // voice coding on encrypted channels
    bool digitalOnly;        // no analog voice at all
    // Receiver: audio band and noise (1 = a good receiver)
    float rxLow, rxHigh;
    float hiss;
    // Loudspeaker: low cut (resonance), presence/honk peak, high roll-off, cone distortion (1 = clean)
    float speakerLow, speakerPeakHz, speakerPeakQ, speakerPeakDb, speakerHigh, speakerDrive;
    // Level trim of the analog/wired voice so every radio is equally loud despite its limiter (tre_audio_lab analyze)
    float trim;
};

const RadioCharacter &radioCharacter(RadioModel model);

struct RadioSetup {
    RadioProfile profile = RadioProfile::analog; // encrypted channel: digital voice
    RadioModel transmitter = RadioModel::generic;
    RadioModel receiver = RadioModel::generic;
    RadioModel speaker = RadioModel::generic;    // whose loudspeaker (the receiver's, or a vehicle rack's)

    bool operator==(const RadioSetup &other) const {
        return profile == other.profile && transmitter == other.transmitter && receiver == other.receiver && speaker == other.speaker;
    }
    bool operator!=(const RadioSetup &other) const { return !(*this == other); }
};

// profile + 2 * transmitter + 32 * receiver + 512 * speaker (exact in a float). Unknown models decode as generic.
float packRadioSetup(const RadioSetup &setup);
RadioSetup unpackRadioSetup(float value);
// The voice coding used for a link.
VoiceCodec codecFor(const RadioSetup &setup);

// Carrier-to-noise ratio (dB) of an analog link for the game's signal quality (0..1).
float fmCarrierToNoise(float quality);
// Receiver output signal-to-noise ratio (dB, 60 % deviation tone against the hiss) for a carrier-to-noise ratio.
float fmQuieting(float carrierToNoiseDb);
// Discriminator clicks per second below the FM threshold (Rice), for a carrier-to-noise ratio in dB.
float fmClickRate(float carrierToNoiseDb);

// FIR resampler between 48 kHz and 48/factor kHz for the digital voice codecs (windowed sinc, about 3.7 kHz).
class Resampler {
public:
    explicit Resampler(int factor);
    void reset();
    int factor() const { return m_factor; }
    // Decimation: push every 48 kHz sample; returns true when a low-rate sample is ready (in `out`).
    bool decimate(float x, float &out);
    // Interpolation: call once per 48 kHz sample; `next` supplies the low-rate sample when one is needed.
    template <typename Next> float interpolate(Next next) {
        if (m_interpPhase == 0) {
            const float value = next();
            m_interpHistory[m_interpPos] = value;
            m_interpHistory[m_interpPos + kTapsPerPhase] = value;
            m_interpPos = (m_interpPos + 1) % kTapsPerPhase;
        }
        // history window oldest first; per-phase taps stored newest-first reversed to match
        const float sum = dot(&m_phaseTaps[static_cast<size_t>(m_interpPhase) * kTapsPerPhase], &m_interpHistory[m_interpPos], kTapsPerPhase);
        m_interpPhase = (m_interpPhase + 1) % m_factor;
        return sum;
    }
private:
    static constexpr int kTapsPerPhase = 40;
    static float dot(const float *a, const float *b, int count);
    int m_factor;
    int m_length;
    std::vector<float> m_taps;      // symmetric (linear phase), so the window order does not matter
    std::vector<float> m_phaseTaps; // interpolation taps per phase, contiguous, scaled by the factor
    std::vector<float> m_decimHistory; // written twice: a contiguous window is always available
    int m_decimPos = 0;
    int m_decimPhase = 0;
    std::array<float, 2 * kTapsPerPhase> m_interpHistory{};
    int m_interpPos = 0;
    int m_interpPhase = 0;
};

// Frame loss on a digital link: per frame, good, errored (concealed) or muted (sync lost).
class FrameLink {
public:
    enum State { good = 0, errored = 1, muted = 2 };
    void reset();
    State next(float quality, Rng &rng);
    int frames() const { return m_frames; }
    int erroredFrames() const { return m_errored; }
    int mutedFrames() const { return m_muted; }
    int consecutiveErrors() const { return m_consecutive; }
private:
    int m_frames = 0;
    int m_errored = 0;
    int m_muted = 0;
    int m_consecutive = 0;
    bool m_lastErrored = false;
};

// Frame error probability of a digital link for the game's signal quality.
float digitalFrameErrorRate(float quality);

// Analog FM link: transmitter audio processing, channel and receiver.
class FmLink {
public:
    void configure(const RadioCharacter &transmitter, const RadioCharacter &receiver);
    void reset();
    // x: microphone audio after the AGC. Returns the receiver's audio.
    float process(float x, float quality, float noise, Rng &rng);
    int clicks() const { return m_clickCount; }
    float carrierToNoise() const { return m_cnrDb; }
private:
    void updateChannel(float quality, Rng &rng);

    // transmitter
    float m_drive = 2.0f;
    float m_preState = 0.0f;
    VoiceBand m_splatter;
    // channel
    static constexpr int kChannelBlock = 32;
    int m_blockPos = 0;
    float m_fadeCoefficient = 0.0f;
    float m_fadeI = 0.0f, m_fadeQ = 0.0f;
    float m_cnrDb = 30.0f;
    float m_voiceGain = 1.0f, m_voiceGainTarget = 1.0f;
    float m_hiss = 0.0f, m_hissTarget = 0.0f;
    float m_clickRate = 0.0f;
    int m_clickCount = 0;
    int m_keyUp = 0;
    // receiver
    float m_hissScale = 1.0f;
    float m_deState = 0.0f;
    VoiceBand m_rxBand;
};

// 16 kbit/s CVSD encoder + decoder, with bit errors in between.
class CvsdCodec {
public:
    CvsdCodec();
    void reset();
    // x: 48 kHz audio. errorRate: bit error rate. mute: decoder muted (sync lost).
    float process(float x, float errorRate, bool mute, Rng &rng);
private:
    struct Delta {
        float integrator = 0.0f;
        float step = 0.0f;
        unsigned history = 0;
        void reset();
        float decode(bool bit);
    };
    Resampler m_down;
    Resampler m_up;
    Delta m_encoder, m_decoder;
    float m_decoded = 0.0f;
    float m_gain = 1.0f;
    Biquad m_outHp;
};

// Low-rate LPC vocoder (encoder + decoder) at 8 kHz, with frame loss concealment.
class LpcVocoder {
public:
    static constexpr int kOrder = 10;
    static constexpr int kFrame = 180;    // 22.5 ms at 8 kHz
    static constexpr int kSubframes = 4;
    static constexpr int kWindow = 240;

    LpcVocoder();
    void reset();
    float process(float x, float quality, FrameLink &link, Rng &rng);
    float lastPitch() const { return m_pitch; }
    bool lastVoiced() const { return m_voiced; }
private:
    void encodeDecodeFrame(FrameLink::State state, int consecutiveErrors, Rng &rng);
    void estimatePitch();
    float takeOutput();

    Resampler m_down;
    Resampler m_up;

    // analysis
    std::array<float, kWindow> m_window{};
    std::array<float, kWindow> m_speech{};  // pre-emphasised input: previous 60 samples + the current frame
    int m_inputCount = 0;
    float m_preState = 0.0f;
    std::array<float, kOrder> m_lar{};      // quantised log area ratios of the current frame
    std::array<float, kOrder> m_previousLar{};
    std::array<float, kOrder + 1> m_analysisState{};
    Biquad m_baseLow1, m_baseLow2, m_highOfBase1, m_highOfBase2, m_highOfResidual1, m_highOfResidual2;
    float m_noiseFloorDb = -70.0f;
    float m_gate = 1.0f;

    // concealment
    float m_pitch = 80.0f;
    bool m_voiced = false;
    bool m_pitchKnown = false; // pitch is only needed (and estimated) when a frame is lost
    float m_lastGain = 0.0f;
    float m_pulsePhase = 0.0f;
    float m_concealGain = 1.0f;
    std::array<float, kOrder> m_decodedLar{};
    std::array<float, kOrder> m_decodedPreviousLar{};
    std::array<float, 360> m_basebandHistory{}; // longer than a frame plus the longest pitch period

    // synthesis
    std::array<float, kOrder + 1> m_synthesisState{};
    float m_deState = 0.0f;
    std::array<float, 512> m_output{};
    int m_outRead = 0;
    int m_outWrite = 0;
};

// Voice through a radio, from the microphone of the transmitter to the speaker of the receiver.
class RadioVoice {
public:
    RadioVoice();
    // samples: mono float audio in -1..1, processed in place.
    // quality: signal quality 0..1 from the game (1 = perfect).
    // noise: false removes hiss and clicks (setting, intercom).
    // loudSpeaker: radio heard through its external speaker.
    // voice (optional): the talker's voice alone, count samples, when samples also holds the sound of their game (radio
    // background). The AGC follows the voice then: a distant shot stays quiet instead of being turned up like speech.
    void process(float *samples, int count, float quality, const RadioSetup &setup, float noise, bool loudSpeaker, const float *voice = nullptr);
    // Generic radio (old mod versions, other mods' radios).
    void process(float *samples, int count, float quality, RadioProfile profile, float noise, bool loudSpeaker);
    void reset();

    VoiceCodec codec() const { return m_codec; }
    // Exposed for tests: digital frames (20 or 22.5 ms) since the last reset, and analog threshold clicks.
    int digitalFrames() const { return m_link.frames(); }
    int digitalErrorFrames() const { return m_link.erroredFrames(); }
    int digitalMutedFrames() const { return m_link.mutedFrames(); }
    int analogClicks() const { return m_fm.clicks(); }

    static constexpr int kCvsdFrame = 960; // 20 ms

private:
    void configure(const RadioSetup &setup);
    void configureSpeaker(const RadioCharacter &speaker);
    float processCvsd(float x, float quality, float noise);

    RadioSetup m_setup;
    bool m_configured = false;
    VoiceCodec m_codec = VoiceCodec::fm;
    float m_trim = 1.0f;

    Rng m_rng;
    Agc m_agc;
    VoiceBand m_micBand;
    Biquad m_micPeak;
    VoiceBand m_agcBand; // the same microphone filters for the voice the AGC follows
    Biquad m_agcPeak;
    OnePole m_qualitySmooth;
    bool m_primed = false;

    FmLink m_fm;
    FrameLink m_link;
    CvsdCodec m_cvsd;
    LpcVocoder m_lpc;
    int m_cvsdFramePos = 0;
    FrameLink::State m_cvsdState = FrameLink::good;
    float m_cvsdMute = 1.0f;
    VoiceBand m_digitalBand;

    // wired intercom
    VoiceBand m_wiredBand;

    // loudspeaker
    Biquad m_speakerLow1, m_speakerLow2, m_speakerPeak, m_speakerHigh;
    float m_speakerDrive = 1.0f;
    float m_speakerNorm = 1.0f;

    // output peak limiter (receiver audio stage)
    float m_limiterEnvelope = 0.0f;
};

} // namespace dsp
} // namespace tre
