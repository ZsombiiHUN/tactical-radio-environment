#include "RadioVoice.h"

#include <algorithm>
#include <cmath>

namespace tre {
namespace dsp {

namespace {
    inline float clamp01(const float value) {
        return std::min(1.0f, std::max(0.0f, value));
    }

    inline float timeCoefficient(const float seconds, const float rate = kSampleRate) {
        return 1.0f - std::exp(-1.0f / (seconds * rate));
    }

    inline float dbToGain(const float db) {
        return std::pow(10.0f, db / 20.0f);
    }

    // Roughly Gaussian (sum of 4 uniforms), unit variance.
    inline float gaussian(Rng &rng) {
        return (rng.uniform() + rng.uniform() + rng.uniform() + rng.uniform() - 2.0f) * 1.7320508f;
    }

    constexpr float kRadioOutputGain = 1.35f; // receiver audio: loudness like ACRE2's radio
    constexpr float kLimiterThreshold = 0.7f; // receiver audio peak limiter: keeps consonant peaks off the safety clipper
    const float kLimiterRelease = std::exp(-1.0f / (0.06f * kSampleRate));
    constexpr float kSpeakerGain = 0.75f;     // loudspeaker a little quieter than the headset, like ACRE2's
    constexpr float kDigitalDrive = 1.6f;     // digital radios limit their microphone audio too
    constexpr float kCvsdGain = 1.5f;         // codec output levels matched to the analog voice
    constexpr float kLpcGain = 1.12f;
    const float kSmooth2ms = timeCoefficient(0.002f);
    const float kSmooth5ms = timeCoefficient(0.005f);

    // FM: 750 us pre-emphasis (corner 212 Hz), both filters normalised to unity at 1 kHz so together they are flat.
    const float kEmphasisPole = std::exp(-2.0f * kPi * 212.0f / kSampleRate);
    float emphasisAt1k() {
        const float w = 2.0f * kPi * 1000.0f / kSampleRate;
        const float re = 1.0f - kEmphasisPole * std::cos(w);
        const float im = kEmphasisPole * std::sin(w);
        return std::sqrt(re * re + im * im);
    }
    const float kPreEmphasisNorm = 1.0f / emphasisAt1k();
    const float kDeEmphasisNorm = emphasisAt1k() / (1.0f - kEmphasisPole);

    constexpr float kFmReferenceRms = 0.2f; // 1 kHz tone at 60 % deviation (SINAD reference) at this chain's levels
    constexpr float kWhiteInBand = 0.335f;                // RMS of unit white noise inside a 300-3000 Hz band
    // A discriminator click is a full cycle of phase (2 pi), i.e. an impulse of area 1 / (5 kHz deviation) seconds
    // in deviation units: 48000 / 5000 = 9.6 as a single sample. Scaled down a little so it pops rather than bangs.
    constexpr float kClickImpulse = 9.6f * 0.6f;
    constexpr float kFadeDoppler = 2.5f; // Hz, walking pace / slow vehicle at VHF

    // Butterworth sections
    constexpr float kQ1 = 0.5412f;
    constexpr float kQ2 = 1.3066f;

    // Characters of the radios. See RadioCharacter for the fields.
    const RadioCharacter kCharacters[static_cast<int>(RadioModel::count)] = {
        //  name             mic lo  hi      peak    dB    drive  digital             only    rx lo  hi      hiss   spk lo  peak    Q     dB    hi      drive  trim
        { "generic",         250.0f, 3400.0f, 2000.0f, 0.0f, 2.0f, VoiceCodec::lpc,   false,  300.0f, 3000.0f, 1.0f, 450.0f, 2200.0f, 1.2f, 5.0f, 5000.0f, 1.0f, 1.00f },
        // Personal role radio: 2.4 GHz DSSS with CVSD voice (no analog mode), boom microphone, earpiece radio
        { "PRC-343",         300.0f, 3400.0f, 2500.0f, 2.0f, 1.6f, VoiceCodec::cvsd,  true,   250.0f, 3400.0f, 1.0f, 600.0f, 2600.0f, 1.4f, 6.0f, 5000.0f, 1.5f, 1.00f },
        // MBITR: plain FM or CVSD secure voice (SINCGARS compatible)
        { "PRC-148",         250.0f, 3200.0f, 2200.0f, 2.0f, 2.0f, VoiceCodec::cvsd,  false,  300.0f, 3000.0f, 1.0f, 500.0f, 1900.0f, 1.2f, 5.0f, 4800.0f, 1.3f, 1.00f },
        // PRC-152: modern radio, low noise receiver, MELPe vocoder on secure channels, clean front speaker
        { "PRC-152",         250.0f, 3300.0f, 2400.0f, 2.0f, 1.8f, VoiceCodec::lpc,   false,  300.0f, 3100.0f, 0.9f, 450.0f, 1800.0f, 1.1f, 4.0f, 5200.0f, 1.1f, 1.06f },
        // PRC-117F manpack: H-250 handset microphone, vocoder on secure channels, larger speaker
        { "PRC-117F",        250.0f, 3000.0f, 1800.0f, 3.0f, 2.2f, VoiceCodec::lpc,   false,  300.0f, 3000.0f, 0.9f, 300.0f, 1500.0f, 1.0f, 3.0f, 4200.0f, 0.8f, 0.91f },
        // PRC-77: 1960s FM, carbon-like H-189 handset (honky, narrow), noisier receiver, hard limiter
        { "PRC-77",          350.0f, 2700.0f, 1400.0f, 5.0f, 3.0f, VoiceCodec::cvsd,  false,  350.0f, 2700.0f, 1.6f, 400.0f, 1200.0f, 1.6f, 6.0f, 3200.0f, 1.6f, 0.79f },
        // SEM 52 SL: 1980s VHF FM handheld
        { "SEM 52 SL",       300.0f, 3000.0f, 2000.0f, 3.0f, 2.4f, VoiceCodec::cvsd,  false,  300.0f, 3000.0f, 1.2f, 500.0f, 2000.0f, 1.3f, 5.0f, 4500.0f, 1.3f, 0.86f },
        // SEM 70: vehicle VHF FM set, vehicle speaker
        { "SEM 70",          300.0f, 3000.0f, 1600.0f, 3.0f, 2.2f, VoiceCodec::cvsd,  false,  300.0f, 3000.0f, 1.1f, 280.0f, 1400.0f, 1.0f, 3.0f, 4000.0f, 0.8f, 0.91f },
        // BF-888S: cheap UHF handheld, hot microphone, hissy receiver, small honky speaker that distorts
        { "BF-888S",         200.0f, 3600.0f, 2800.0f, 4.0f, 3.5f, VoiceCodec::fm,    false,  250.0f, 3400.0f, 1.5f, 650.0f, 1000.0f, 1.8f, 7.0f, 4500.0f, 2.5f, 0.64f },
        // Vehicle intercom: noise-cancelling boom microphone, wired, wide band
        { "intercom",        150.0f, 5000.0f, 3000.0f, 2.0f, 1.3f, VoiceCodec::wired, false, 120.0f, 5500.0f, 0.0f, 300.0f, 2000.0f, 1.0f, 2.0f, 5500.0f, 1.0f, 1.32f },
        // Loudspeaker of a vehicle radio rack (LS-671 / LS-454 class): only the speaker fields are used
        { "vehicle speaker", 250.0f, 3400.0f, 2000.0f, 0.0f, 2.0f, VoiceCodec::lpc,   false,  300.0f, 3000.0f, 1.0f, 220.0f, 1300.0f, 1.0f, 3.0f, 4500.0f, 1.0f, 1.00f },
        // PRC-163: current generation (2019+), low noise wideband receiver, MELPe/TSM vocoder on secure channels,
        // small high-mounted speaker (brighter and thinner than the PRC-152's front speaker)
        { "PRC-163",         250.0f, 3400.0f, 2600.0f, 1.5f, 1.7f, VoiceCodec::lpc,   false,  280.0f, 3200.0f, 0.8f, 520.0f, 2300.0f, 1.2f, 4.5f, 5600.0f, 1.15f, 1.06f },
    };
    static_assert(sizeof(kCharacters) / sizeof(kCharacters[0]) == static_cast<size_t>(RadioModel::count), "one character per radio model");
    static_assert(static_cast<int>(RadioModel::count) <= 16, "packRadioSetup stores 4 bits per model");

    RadioModel validModel(const int value) {
        return (value >= 0 && value < static_cast<int>(RadioModel::count)) ? static_cast<RadioModel>(value) : RadioModel::generic;
    }

    // Average magnitude of a loudspeaker's filters over the voice band (for level normalisation).
    float speakerBandGain(const RadioCharacter &speaker) {
        Biquad low1, low2, peak, high;
        low1.highPass(speaker.speakerLow, 0.9f);
        low2.highPass(speaker.speakerLow * 0.8f, 0.6f);
        peak.peak(speaker.speakerPeakHz, speaker.speakerPeakQ, speaker.speakerPeakDb);
        high.lowPass(speaker.speakerHigh, 0.8f);
        float sum = 0.0f;
        int points = 0;
        for (float f = 400.0f; f <= 3000.0f; f *= 1.2f) {
            sum += low1.magnitude(f) * low2.magnitude(f) * peak.magnitude(f) * high.magnitude(f);
            ++points;
        }
        return sum / static_cast<float>(points);
    }

    // Biquads running at 8 kHz: the designs take 48 kHz frequencies, so scale by the rate ratio.
    constexpr float kLowRateScale = 6.0f;
}

// --------------------------------------------------------------------------------------- characters

const RadioCharacter &radioCharacter(const RadioModel model) {
    return kCharacters[static_cast<int>(validModel(static_cast<int>(model)))];
}

float packRadioSetup(const RadioSetup &setup) {
    const int value = static_cast<int>(setup.profile) + 2 * static_cast<int>(setup.transmitter) + 32 * static_cast<int>(setup.receiver)
        + 512 * static_cast<int>(setup.speaker);
    return static_cast<float>(value);
}

RadioSetup unpackRadioSetup(const float value) {
    RadioSetup setup;
    if (!std::isfinite(value) || value < 0.0f || value > 8191.0f) {
        return setup;
    }
    const int packed = static_cast<int>(std::lround(value));
    setup.profile = (packed & 1) ? RadioProfile::digital : RadioProfile::analog;
    setup.transmitter = validModel((packed >> 1) & 15);
    setup.receiver = validModel((packed >> 5) & 15);
    setup.speaker = validModel((packed >> 9) & 15);
    return setup;
}

VoiceCodec codecFor(const RadioSetup &setup) {
    const RadioCharacter &transmitter = radioCharacter(setup.transmitter);
    if (transmitter.digitalCodec == VoiceCodec::wired) {
        return VoiceCodec::wired;
    }
    if (transmitter.digitalOnly || setup.profile == RadioProfile::digital) {
        return transmitter.digitalCodec;
    }
    return VoiceCodec::fm;
}

// ------------------------------------------------------------------------------------------ FM link

float fmCarrierToNoise(const float quality) {
    // 1 -> 32 dB (fully quieted), 0.27 -> the FM threshold (10 dB), 0 -> 2 dB. Weighted towards clear audio: a
    // link the game still calls usable should be understandable.
    return 2.0f + 30.0f * clamp01(quality);
}

float fmQuieting(const float carrierToNoiseDb) {
    // Typical narrowband FM receiver: output SNR rises quickly above the threshold, then flattens out.
    static const float points[][2] = {
        { -5.0f, -3.0f }, { 0.0f, 2.0f }, { 3.0f, 7.0f }, { 6.0f, 13.0f }, { 9.0f, 20.0f }, { 12.0f, 27.0f },
        { 16.0f, 34.0f }, { 20.0f, 39.0f }, { 25.0f, 44.0f }, { 30.0f, 48.0f }, { 40.0f, 52.0f }
    };
    constexpr int count = sizeof(points) / sizeof(points[0]);
    if (carrierToNoiseDb <= points[0][0]) {
        return points[0][1];
    }
    for (int i = 1; i < count; ++i) {
        if (carrierToNoiseDb <= points[i][0]) {
            const float t = (carrierToNoiseDb - points[i - 1][0]) / (points[i][0] - points[i - 1][0]);
            return points[i - 1][1] + t * (points[i][1] - points[i - 1][1]);
        }
    }
    return points[count - 1][1];
}

float fmClickRate(const float carrierToNoiseDb) {
    // Rice: N = B / (2 sqrt 3) * erfc(sqrt(rho)) with a 12.5 kHz IF bandwidth
    const float rho = std::pow(10.0f, carrierToNoiseDb / 10.0f);
    return 3600.0f * static_cast<float>(std::erfc(std::sqrt(static_cast<double>(rho))));
}

void FmLink::configure(const RadioCharacter &transmitter, const RadioCharacter &receiver) {
    m_drive = transmitter.limiterDrive;
    m_splatter.setup(transmitter.micLow, transmitter.micHigh);
    m_rxBand.setup(receiver.rxLow, receiver.rxHigh);
    m_hissScale = receiver.hiss;
    m_fadeCoefficient = 1.0f - std::exp(-2.0f * kPi * kFadeDoppler * static_cast<float>(kChannelBlock) / kSampleRate);
}

void FmLink::reset() {
    m_preState = 0.0f;
    m_splatter.reset();
    m_blockPos = 0;
    m_fadeI = 0.0f;
    m_fadeQ = 0.0f;
    m_cnrDb = 30.0f;
    m_voiceGain = -1.0f; // primed by the first channel update
    m_hiss = -1.0f;
    m_clickRate = 0.0f;
    m_clickCount = 0;
    m_keyUp = static_cast<int>(0.04f * kSampleRate);
    m_deState = 0.0f;
    m_rxBand.reset();
}

void FmLink::updateChannel(const float quality, Rng &rng) {
    // Multipath fading (Rician): strong links are mostly line of sight, weak ones mostly scattered paths.
    const float scale = std::sqrt((2.0f - m_fadeCoefficient) / m_fadeCoefficient) * 0.70710678f;
    m_fadeI += m_fadeCoefficient * (gaussian(rng) * scale - m_fadeI);
    m_fadeQ += m_fadeCoefficient * (gaussian(rng) * scale - m_fadeQ);
    const float k = std::pow(10.0f, (6.0f + 12.0f * quality) / 10.0f);
    const float direct = std::sqrt(k / (k + 1.0f));
    const float scattered = std::sqrt(1.0f / (k + 1.0f));
    const float re = direct + scattered * m_fadeI;
    const float im = scattered * m_fadeQ;
    const float power = std::max(1e-4f, re * re + im * im);
    m_cnrDb = fmCarrierToNoise(quality) + 10.0f * std::log10(power);

    const float rho = std::pow(10.0f, m_cnrDb / 10.0f);
    m_voiceGainTarget = 1.0f - std::exp(-rho); // below the threshold the noise captures the discriminator
    m_hissTarget = kFmReferenceRms * dbToGain(-fmQuieting(m_cnrDb)) / kWhiteInBand * m_hissScale;
    m_clickRate = fmClickRate(m_cnrDb) * std::min(1.5f, m_hissScale);
    if (m_voiceGain < 0.0f) {
        m_voiceGain = m_voiceGainTarget;
        m_hiss = m_hissTarget;
    }
}

float FmLink::process(const float x, const float quality, const float noise, Rng &rng) {
    if (m_blockPos == 0) {
        updateChannel(quality, rng);
    }
    m_blockPos = (m_blockPos + 1) % kChannelBlock;
    m_voiceGain += (m_voiceGainTarget - m_voiceGain) * kSmooth2ms;
    m_hiss += (m_hissTarget - m_hiss) * kSmooth5ms;

    // Transmitter: pre-emphasis, deviation limiter, splatter filter
    const float emphasised = (x - kEmphasisPole * m_preState) * kPreEmphasisNorm;
    m_preState = x;
    float deviation = m_splatter.process(softClip(emphasised * m_drive));

    // Channel and discriminator
    deviation *= m_voiceGain;
    if (noise && m_clickRate > 0.0f && rng.uniform() < m_clickRate / kSampleRate) {
        deviation += noise * (rng.uniform() < 0.5f ? -kClickImpulse : kClickImpulse);
        ++m_clickCount;
    }

    // Receiver: de-emphasis, hiss, audio filter
    m_deState = kEmphasisPole * m_deState + (1.0f - kEmphasisPole) * deviation;
    float y = m_deState * kDeEmphasisNorm;
    if (noise) {
        y += noise * rng.bipolar() * 1.7320508f * m_hiss;
        if (m_keyUp > 0) {
            // squelch opens on the carrier a moment before the receiver is fully quieted
            const float t = static_cast<float>(m_keyUp) / (0.04f * kSampleRate);
            y += noise * rng.bipolar() * 0.2f * t * t * t * std::min(1.0f, m_hissScale);
            --m_keyUp;
        }
    }
    return m_rxBand.process(y);
}

// ---------------------------------------------------------------------------------------- Resampler

Resampler::Resampler(const int factor) : m_factor(factor), m_length(kTapsPerPhase * factor) {
    const int length = m_length;
    m_taps.resize(length);
    const float cutoff = 3750.0f / kSampleRate;
    const float centre = 0.5f * static_cast<float>(length - 1);
    float sum = 0.0f;
    for (int n = 0; n < length; ++n) {
        const float t = static_cast<float>(n) - centre;
        const float sinc = (std::fabs(t) < 1e-6f) ? 2.0f * cutoff : std::sin(2.0f * kPi * cutoff * t) / (kPi * t);
        const float phase = 2.0f * kPi * static_cast<float>(n) / static_cast<float>(length - 1);
        const float blackman = 0.42f - 0.5f * std::cos(phase) + 0.08f * std::cos(2.0f * phase);
        m_taps[n] = sinc * blackman;
        sum += m_taps[n];
    }
    for (float &tap : m_taps) {
        tap /= sum;
    }
    // Interpolation: output phase p uses taps p, p + F, p + 2F, ... against the low-rate samples newest first.
    // The history window is oldest first, so store each phase's taps reversed.
    m_phaseTaps.assign(static_cast<size_t>(length), 0.0f);
    for (int p = 0; p < factor; ++p) {
        for (int k = 0; k < kTapsPerPhase; ++k) {
            m_phaseTaps[static_cast<size_t>(p) * kTapsPerPhase + (kTapsPerPhase - 1 - k)] = m_taps[p + k * factor] * static_cast<float>(factor);
        }
    }
    m_decimHistory.assign(2 * static_cast<size_t>(length), 0.0f);
}

float Resampler::dot(const float *a, const float *b, const int count) {
    // SSE / AVX2 / AVX-512 as the CPU allows (MSVC does not vectorise a float sum by itself without /fp:fast)
    return dotProduct(a, b, count);
}

void Resampler::reset() {
    std::fill(m_decimHistory.begin(), m_decimHistory.end(), 0.0f);
    m_decimPos = 0;
    m_decimPhase = 0;
    m_interpHistory.fill(0.0f);
    m_interpPos = 0;
    m_interpPhase = 0;
}

bool Resampler::decimate(const float x, float &out) {
    m_decimHistory[m_decimPos] = x;
    m_decimHistory[m_decimPos + m_length] = x;
    m_decimPos = (m_decimPos + 1) % m_length;
    if (++m_decimPhase < m_factor) {
        return false;
    }
    m_decimPhase = 0;
    out = dot(m_taps.data(), &m_decimHistory[m_decimPos], m_length);
    return true;
}

// ---------------------------------------------------------------------------------------- FrameLink

float digitalFrameErrorRate(const float quality) {
    if (quality < 0.09f) {
        return 1.0f;
    }
    // Clean down to about 0.34, then frames start to go; mostly lost by 0.12 (FEC keeps a digital link clean about as
    // long as analog stays clear, then it falls off a cliff).
    const float r = clamp01((0.34f - quality) / 0.26f);
    return r * std::sqrt(r);
}

void FrameLink::reset() {
    m_frames = 0;
    m_errored = 0;
    m_muted = 0;
    m_consecutive = 0;
    m_lastErrored = false;
}

FrameLink::State FrameLink::next(const float quality, Rng &rng) {
    ++m_frames;
    float rate = digitalFrameErrorRate(quality);
    if (m_lastErrored) {
        // Preserve the usual burst rate, but retain at least 35% of the normal
        // recovery chance. A true outage (rate == 1) still drops every frame.
        rate = std::min(1.8f * rate, 0.65f + 0.35f * rate);
    }
    const bool hit = rate > 0.0f && rng.uniform() < rate;
    m_lastErrored = hit;
    if (!hit) {
        m_consecutive = 0;
        return good;
    }
    ++m_errored;
    ++m_consecutive;
    // The decoder conceals a couple of lost frames, then mutes until the link is back.
    if (m_consecutive <= 2) {
        return errored;
    }
    ++m_muted;
    return muted;
}

// --------------------------------------------------------------------------------------------- CVSD

namespace {
    constexpr float kCvsdRate = 16000.0f;
    const float kCvsdLeak = std::exp(-1.0f / (kCvsdRate * 0.001f));     // principal integrator, 1 ms
    const float kCvsdSyllabic = std::exp(-1.0f / (kCvsdRate * 0.005f)); // syllabic filter, 5 ms
    constexpr float kCvsdStepMin = 0.004f;
    constexpr float kCvsdStepMax = 0.5f;
}

void CvsdCodec::Delta::reset() {
    integrator = 0.0f;
    step = 0.0f;
    history = 0x2u;
}

float CvsdCodec::Delta::decode(const bool bit) {
    history = ((history << 1) | (bit ? 1u : 0u)) & 0x7u;
    const bool coincidence = (history == 0x7u) || (history == 0x0u);
    step = kCvsdSyllabic * step + (coincidence ? (1.0f - kCvsdSyllabic) * kCvsdStepMax : 0.0f);
    integrator = kCvsdLeak * integrator + (bit ? 1.0f : -1.0f) * (step + kCvsdStepMin);
    return integrator;
}

CvsdCodec::CvsdCodec() : m_down(3), m_up(3) {
    reset();
}

void CvsdCodec::reset() {
    m_down.reset();
    m_up.reset();
    m_encoder.reset();
    m_decoder.reset();
    m_decoded = 0.0f;
    m_outHp.highPass(150.0f, 0.707f);
    m_outHp.reset();
}

float CvsdCodec::process(const float x, const float errorRate, const bool mute, Rng &rng) {
    float low = 0.0f;
    if (m_down.decimate(x, low)) {
        const bool bit = low >= m_encoder.integrator;
        m_encoder.decode(bit);
        const bool flipped = errorRate > 0.0f && rng.uniform() < errorRate;
        m_decoded = m_decoder.decode(bit != flipped);
        if (mute) {
            m_decoded = 0.0f;
        }
    }
    const float out = m_up.interpolate([this]() { return m_decoded; });
    return m_outHp.process(out);
}

// ---------------------------------------------------------------------------------------------- LPC

namespace {
    constexpr float kLpcPreEmphasis = 0.9f;
    constexpr float kLarStep = 0.2f;
    constexpr float kLarLimit = 5.0f; // |k| < 0.987
    constexpr int kSubframe = LpcVocoder::kFrame / LpcVocoder::kSubframes;
    constexpr int kHistory = LpcVocoder::kWindow - LpcVocoder::kFrame;
    constexpr int kPitchMin = 20;  // 400 Hz
    constexpr int kPitchMax = 150; // 53 Hz
    constexpr float kBaseband = 1400.0f; // true excitation kept below this, rebuilt above

    float larToReflection(const float lar) {
        return std::tanh(0.5f * lar);
    }
}

LpcVocoder::LpcVocoder() : m_down(6), m_up(6) {
    for (int n = 0; n < kWindow; ++n) {
        m_window[n] = 0.54f - 0.46f * std::cos(2.0f * kPi * static_cast<float>(n) / static_cast<float>(kWindow - 1));
    }
    m_baseLow1.lowPass(kBaseband * kLowRateScale, kQ1);
    m_baseLow2.lowPass(kBaseband * kLowRateScale, kQ2);
    m_highOfBase1.highPass(kBaseband * kLowRateScale, kQ1);
    m_highOfBase2.highPass(kBaseband * kLowRateScale, kQ2);
    m_highOfResidual1.highPass(kBaseband * kLowRateScale, kQ1);
    m_highOfResidual2.highPass(kBaseband * kLowRateScale, kQ2);
    reset();
}

void LpcVocoder::reset() {
    m_down.reset();
    m_up.reset();
    m_speech.fill(0.0f);
    m_inputCount = 0;
    m_preState = 0.0f;
    m_lar.fill(0.0f);
    m_previousLar.fill(0.0f);
    m_analysisState.fill(0.0f);
    m_baseLow1.reset();
    m_baseLow2.reset();
    m_highOfBase1.reset();
    m_highOfBase2.reset();
    m_highOfResidual1.reset();
    m_highOfResidual2.reset();
    m_noiseFloorDb = -70.0f;
    m_gate = 1.0f;
    m_pitch = 80.0f;
    m_voiced = false;
    m_pitchKnown = false;
    m_lastGain = 0.0f;
    m_pulsePhase = 0.0f;
    m_concealGain = 1.0f;
    m_synthesisState.fill(0.0f);
    m_deState = 0.0f;
    m_output.fill(0.0f);
    m_outRead = 0;
    m_outWrite = kFrame; // one frame of latency
    m_decodedLar.fill(0.0f);
    m_decodedPreviousLar.fill(0.0f);
    m_basebandHistory.fill(0.0f);
}

float LpcVocoder::takeOutput() {
    if (m_outRead == m_outWrite) {
        return 0.0f;
    }
    const float value = m_output[m_outRead];
    m_outRead = (m_outRead + 1) % static_cast<int>(m_output.size());
    return value;
}

float LpcVocoder::process(const float x, const float quality, FrameLink &link, Rng &rng) {
    float low = 0.0f;
    if (m_down.decimate(x, low)) {
        const float emphasised = low - kLpcPreEmphasis * m_preState;
        m_preState = low;
        m_speech[kHistory + m_inputCount] = emphasised;
        if (++m_inputCount == kFrame) {
            encodeDecodeFrame(link.next(quality, rng), link.consecutiveErrors(), rng);
            std::copy(m_speech.end() - kHistory, m_speech.end(), m_speech.begin());
            m_inputCount = 0;
        }
    }
    return m_up.interpolate([this]() { return takeOutput(); });
}

void LpcVocoder::encodeDecodeFrame(const FrameLink::State state, const int consecutiveErrors, Rng &rng) {
    // ---- encoder: spectral envelope (autocorrelation method, Levinson-Durbin)
    std::array<float, kOrder + 1> r{};
    for (int lag = 0; lag <= kOrder; ++lag) {
        double sum = 0.0;
        for (int n = lag; n < kWindow; ++n) {
            sum += static_cast<double>(m_speech[n] * m_window[n]) * (m_speech[n - lag] * m_window[n - lag]);
        }
        r[lag] = static_cast<float>(sum);
    }
    r[0] = r[0] * 1.0001f + 1e-9f; // white noise correction (40 dB)
    for (int lag = 1; lag <= kOrder; ++lag) {
        const float x = 2.0f * kPi * 60.0f * static_cast<float>(lag) / 8000.0f; // 60 Hz bandwidth expansion
        r[lag] *= std::exp(-0.5f * x * x);
    }
    std::array<float, kOrder + 1> a{};
    std::array<float, kOrder> reflection{};
    a[0] = 1.0f;
    float error = r[0];
    for (int i = 1; i <= kOrder; ++i) {
        float acc = r[i];
        for (int j = 1; j < i; ++j) {
            acc += a[j] * r[i - j];
        }
        const float k = (error > 1e-12f) ? std::max(-0.99f, std::min(0.99f, -acc / error)) : 0.0f;
        std::array<float, kOrder + 1> previous = a;
        for (int j = 1; j < i; ++j) {
            a[j] = previous[j] + k * previous[i - j];
        }
        a[i] = k;
        reflection[i - 1] = k;
        error *= (1.0f - k * k);
    }
    m_previousLar = m_lar;
    for (int i = 0; i < kOrder; ++i) {
        const float k = reflection[i];
        const float lar = std::log((1.0f + k) / (1.0f - k));
        m_lar[i] = std::max(-kLarLimit, std::min(kLarLimit, std::round(lar / kLarStep) * kLarStep));
    }

    // ---- encoder: noise pre-processor (MELPe has one): background noise between words is gated out
    float energy = 0.0f;
    for (int n = kHistory; n < kWindow; ++n) {
        energy += m_speech[n] * m_speech[n];
    }
    const float frameDb = 10.0f * std::log10(energy / static_cast<float>(kFrame) + 1e-12f);
    if (frameDb < m_noiseFloorDb) {
        m_noiseFloorDb = frameDb;
    } else {
        m_noiseFloorDb = std::min(m_noiseFloorDb + 0.08f, frameDb);
    }
    m_noiseFloorDb = std::max(m_noiseFloorDb, -90.0f);
    const float open = clamp01((frameDb - m_noiseFloorDb - 4.0f) / 10.0f);
    float gateTarget = 0.1f + 0.9f * open;
    if (frameDb < -70.0f) {
        gateTarget = 0.0f;
    }
    const float gateStart = m_gate;
    m_gate = (gateTarget > m_gate) ? gateTarget : 0.5f * (m_gate + gateTarget);

    // ---- encoder: residual (inverse filter), baseband kept, high band rebuilt from it
    std::array<float, kFrame> excitation{};
    float frameEnergy = 0.0f;
    for (int s = 0; s < kSubframes; ++s) {
        const float t = static_cast<float>(s + 1) / static_cast<float>(kSubframes);
        std::array<float, kOrder> k{};
        for (int i = 0; i < kOrder; ++i) {
            k[i] = larToReflection(m_previousLar[i] + (m_lar[i] - m_previousLar[i]) * t);
        }
        std::array<float, kSubframe> baseband{}, regenerated{}, trueHigh{};
        float baseEnergy = 0.0f, regenEnergy = 0.0f, highEnergy = 0.0f;
        for (int n = 0; n < kSubframe; ++n) {
            float f = m_speech[kHistory + s * kSubframe + n];
            float bPrevious = f;
            for (int i = 0; i < kOrder; ++i) {
                const float delayed = m_analysisState[i];
                const float fNew = f + k[i] * delayed;
                const float bNew = delayed + k[i] * f;
                m_analysisState[i] = bPrevious;
                bPrevious = bNew;
                f = fNew;
            }
            const float residual = f;
            baseband[n] = m_baseLow2.process(m_baseLow1.process(residual));
            trueHigh[n] = m_highOfResidual2.process(m_highOfResidual1.process(residual));
            regenerated[n] = m_highOfBase2.process(m_highOfBase1.process(std::fabs(baseband[n])));
            baseEnergy += baseband[n] * baseband[n];
            highEnergy += trueHigh[n] * trueHigh[n];
            regenEnergy += regenerated[n] * regenerated[n];
        }
        // Baseband coded with 4 bits per sample (adaptive step): a little roughness, like the real thing
        const float step = std::sqrt(baseEnergy / static_cast<float>(kSubframe)) * 0.35f + 1e-9f;
        const float highGain = (regenEnergy > 1e-12f) ? std::min(4.0f, std::sqrt(highEnergy / regenEnergy)) : 0.0f;
        for (int n = 0; n < kSubframe; ++n) {
            const float coded = std::max(-7.0f, std::min(7.0f, std::round(baseband[n] / step))) * step;
            const float value = coded + highGain * regenerated[n];
            excitation[s * kSubframe + n] = value;
            frameEnergy += value * value;
        }
    }

    // Pitch of the last good frames, for concealment: the decoder only has what it received before this frame.
    if (state != FrameLink::good && !m_pitchKnown) {
        estimatePitch();
        m_pitchKnown = true;
    }
    if (state == FrameLink::good) {
        m_pitchKnown = false;
        m_lastGain = std::sqrt(frameEnergy / static_cast<float>(kFrame));
    }
    std::copy(m_basebandHistory.begin() + kFrame, m_basebandHistory.end(), m_basebandHistory.begin());
    {
        // low-passed excitation is a good enough pitch signal; store it at the end of the history
        Biquad smooth;
        smooth.lowPass(900.0f * kLowRateScale, 0.707f);
        for (int n = 0; n < kFrame; ++n) {
            m_basebandHistory[m_basebandHistory.size() - kFrame + n] = smooth.process(excitation[n]);
        }
    }

    // ---- decoder
    m_decodedPreviousLar = m_decodedLar;
    if (state == FrameLink::good) {
        m_decodedLar = m_lar;
        m_concealGain = 1.0f;
    } else if (state == FrameLink::errored) {
        // Parameters of the last good frame, damaged a little by the bit errors that got through: the buzz
        // of a vocoder that is guessing.
        for (int i = 0; i < 3; ++i) {
            const int index = static_cast<int>(rng.uniform() * kOrder) % kOrder;
            m_decodedLar[index] = std::max(-kLarLimit, std::min(kLarLimit, m_decodedLar[index] + rng.bipolar() * 0.6f));
        }
        m_concealGain *= (consecutiveErrors <= 1) ? 0.8f : 0.6f;
    } else {
        m_concealGain = 0.0f;
    }

    for (int s = 0; s < kSubframes; ++s) {
        const float t = static_cast<float>(s + 1) / static_cast<float>(kSubframes);
        std::array<float, kOrder> k{};
        for (int i = 0; i < kOrder; ++i) {
            k[i] = larToReflection(m_decodedPreviousLar[i] + (m_decodedLar[i] - m_decodedPreviousLar[i]) * t);
        }
        const float gate = gateStart + (m_gate - gateStart) * t;
        for (int n = 0; n < kSubframe; ++n) {
            float e = 0.0f;
            if (state == FrameLink::good) {
                e = excitation[s * kSubframe + n];
            } else if (state == FrameLink::errored) {
                if (m_voiced) {
                    m_pulsePhase += 1.0f;
                    if (m_pulsePhase >= m_pitch) {
                        m_pulsePhase -= m_pitch;
                        e = m_lastGain * std::sqrt(m_pitch);
                    }
                } else {
                    e = rng.bipolar() * 1.7320508f * m_lastGain;
                }
                e *= m_concealGain;
            }
            e *= gate;

            // synthesis lattice (all-pole)
            std::array<float, kOrder + 1> f{};
            f[kOrder] = e;
            for (int i = kOrder - 1; i >= 0; --i) {
                f[i] = f[i + 1] - k[i] * m_synthesisState[i];
            }
            for (int i = kOrder - 2; i >= 0; --i) {
                m_synthesisState[i + 1] = m_synthesisState[i] + k[i] * f[i];
            }
            m_synthesisState[0] = f[0];
            m_deState = f[0] + kLpcPreEmphasis * m_deState;
            const float y = std::max(-4.0f, std::min(4.0f, m_deState));
            m_output[m_outWrite] = y;
            m_outWrite = (m_outWrite + 1) % static_cast<int>(m_output.size());
        }
    }
}

void LpcVocoder::estimatePitch() {
    // Normalised autocorrelation of the low-passed excitation of the last good frame, 53-400 Hz
    const int end = static_cast<int>(m_basebandHistory.size());
    const int start = end - kFrame;
    float best = 0.0f;
    int bestLag = 0;
    for (int lag = kPitchMin; lag <= kPitchMax; ++lag) {
        float xy = 0.0f, xx = 0.0f, yy = 0.0f;
        for (int n = start; n < end; ++n) {
            const float x = m_basebandHistory[n];
            const float y = m_basebandHistory[n - lag];
            xy += x * y;
            xx += x * x;
            yy += y * y;
        }
        const float c = (xx > 1e-12f && yy > 1e-12f) ? xy / std::sqrt(xx * yy) : 0.0f;
        if (c > best) {
            best = c;
            bestLag = lag;
        }
    }
    m_voiced = best > 0.45f;
    if (m_voiced) {
        m_pitch = static_cast<float>(bestLag);
    }
}

// --------------------------------------------------------------------------------------- RadioVoice

RadioVoice::RadioVoice() {
    m_qualitySmooth.setCutoff(5.0f);
    configure(m_setup);
}

void RadioVoice::configureSpeaker(const RadioCharacter &speaker) {
    m_speakerLow1.highPass(speaker.speakerLow, 0.9f);
    m_speakerLow2.highPass(speaker.speakerLow * 0.8f, 0.6f);
    m_speakerPeak.peak(speaker.speakerPeakHz, speaker.speakerPeakQ, speaker.speakerPeakDb);
    m_speakerHigh.lowPass(speaker.speakerHigh, 0.8f);
    m_speakerDrive = std::max(0.0f, (speaker.speakerDrive - 1.0f) * 1.2f);
    static const float genericGain = speakerBandGain(radioCharacter(RadioModel::generic));
    m_speakerNorm = genericGain / std::max(1e-3f, speakerBandGain(speaker));
}

void RadioVoice::configure(const RadioSetup &setup) {
    const bool linkChanged = !m_configured || setup.profile != m_setup.profile || setup.transmitter != m_setup.transmitter
        || setup.receiver != m_setup.receiver;
    const RadioCharacter &transmitter = radioCharacter(setup.transmitter);
    const RadioCharacter &receiver = radioCharacter(setup.receiver);
    if (linkChanged) {
        m_codec = codecFor(setup);
        // digital: the transmitter's own microphone high cut before the codec (FM has it in its splatter filter)
        const bool digital = m_codec == VoiceCodec::cvsd || m_codec == VoiceCodec::lpc;
        m_micBand.setup(transmitter.micLow, digital ? transmitter.micHigh : 5500.0f);
        m_micPeak.peak(transmitter.micPeakHz, 1.0f, transmitter.micPeakDb);
        m_agcBand.setup(transmitter.micLow, digital ? transmitter.micHigh : 5500.0f);
        m_agcPeak.peak(transmitter.micPeakHz, 1.0f, transmitter.micPeakDb);
        m_fm.configure(transmitter, receiver);
        m_digitalBand.setup(std::max(200.0f, receiver.rxLow - 50.0f), std::min(3500.0f, receiver.rxHigh + 200.0f));
        m_wiredBand.setup(transmitter.micLow, transmitter.micHigh);
        m_trim = transmitter.trim;
        m_micBand.reset();
        m_micPeak.reset();
        m_agcBand.reset();
        m_agcPeak.reset();
        m_fm.reset();
        m_link.reset();
        m_cvsd.reset();
        m_lpc.reset();
        m_digitalBand.reset();
        m_wiredBand.reset();
        m_cvsdFramePos = 0;
        m_cvsdState = FrameLink::good;
        m_cvsdMute = 1.0f;
    }
    if (!m_configured || setup.speaker != m_setup.speaker) {
        configureSpeaker(radioCharacter(setup.speaker));
    }
    m_setup = setup;
    m_configured = true;
}

void RadioVoice::reset() {
    m_agc.reset();
    m_limiterEnvelope = 0.0f;
    m_primed = false;
    m_configured = false;
    configure(m_setup);
    m_speakerLow1.reset();
    m_speakerLow2.reset();
    m_speakerPeak.reset();
    m_speakerHigh.reset();
}

float RadioVoice::processCvsd(const float x, const float quality, const float noise) {
    if (m_cvsdFramePos == 0) {
        m_cvsdState = m_link.next(quality, m_rng);
    }
    m_cvsdFramePos = (m_cvsdFramePos + 1) % kCvsdFrame;
    float errorRate = 0.0f;
    if (m_cvsdState == FrameLink::errored) {
        errorRate = 0.05f + 0.08f * (1.0f - quality); // a burst of bit errors: crackle
    } else if (m_cvsdState == FrameLink::good && quality < 0.45f) {
        errorRate = 0.004f * (0.45f - quality) / 0.45f; // scattered errors on a weak link
    }
    if (!noise) {
        errorRate = 0.0f; // noise setting off: no crackle (drop-outs stay)
    }
    const bool muted = m_cvsdState == FrameLink::muted;
    m_cvsdMute += ((muted ? 0.0f : 1.0f) - m_cvsdMute) * kSmooth2ms;
    return m_cvsd.process(x, errorRate * noise, false, m_rng) * m_cvsdMute;
}

void RadioVoice::process(float *samples, const int count, const float quality, const RadioProfile profile, const float noise, const bool loudSpeaker) {
    RadioSetup setup;
    setup.profile = profile;
    process(samples, count, quality, setup, noise, loudSpeaker);
}

void RadioVoice::process(float *samples, const int count, const float quality, const RadioSetup &setup, const float noise, const bool loudSpeaker,
    const float *voice) {
    const DenormalGuard denormals; // see AudioDsp.h: no denormal slowdown in fading filters
    if (!m_configured || setup != m_setup) {
        configure(setup);
    }
    const float target = clamp01(quality);
    if (!m_primed) {
        m_qualitySmooth.reset(target);
        m_primed = true;
    }
    const float drive = radioCharacter(m_setup.transmitter).limiterDrive;
    for (int i = 0; i < count; ++i) {
        // Microphone and the radio's audio AGC
        float x = m_micPeak.process(m_micBand.process(samples[i]));
        // The voice filters always run, so they are settled when the game sound starts during a transmission
        const float key = m_agcPeak.process(m_agcBand.process(voice != nullptr ? voice[i] : samples[i]));
        x = m_agc.process(x, voice != nullptr ? key : x);
        const float q = m_qualitySmooth.process(target);

        float y = 0.0f;
        switch (m_codec) {
            case VoiceCodec::fm:
                y = m_fm.process(x, q, noise, m_rng) * m_trim;
                break;
            case VoiceCodec::cvsd:
                y = m_digitalBand.process(processCvsd(softClip(x * kDigitalDrive), q, noise)) * kCvsdGain;
                break;
            case VoiceCodec::lpc:
                y = m_digitalBand.process(m_lpc.process(softClip(x * kDigitalDrive), q, m_link, m_rng)) * kLpcGain;
                break;
            case VoiceCodec::wired:
            default:
                y = m_wiredBand.process(softClip(x * drive)) * m_trim;
                break;
        }

        if (loudSpeaker) {
            y = m_speakerHigh.process(m_speakerPeak.process(m_speakerLow2.process(m_speakerLow1.process(y))));
            if (m_speakerDrive > 0.0f) {
                y = fastTanh(m_speakerDrive * y) / m_speakerDrive;
            }
            y *= kSpeakerGain * m_speakerNorm;
        }
        y *= kRadioOutputGain;
        m_limiterEnvelope = std::max(std::fabs(y), m_limiterEnvelope * kLimiterRelease);
        if (m_limiterEnvelope > kLimiterThreshold) {
            y *= kLimiterThreshold / m_limiterEnvelope;
        }
        samples[i] = safetyClip(y);
    }
}

} // namespace dsp
} // namespace tre
