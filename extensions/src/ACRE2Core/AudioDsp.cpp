#include "AudioDsp.h"

#include <algorithm>
#include <atomic>
#include <cmath>

namespace tre {
namespace dsp {

namespace {
    inline float clamp01(const float value) {
        return std::min(1.0f, std::max(0.0f, value));
    }

    // Smoothing coefficient for a one-pole follower with the given time constant.
    inline float timeCoefficient(const float seconds, const float rate = kSampleRate) {
        return 1.0f - std::exp(-1.0f / (seconds * rate));
    }

    std::atomic<uint32_t> g_seedCounter{0};

    const float kAgcAttack = timeCoefficient(0.002f);
    const float kAgcRelease = timeCoefficient(0.150f);
    const float kAgcGainSmooth = timeCoefficient(0.010f);
    constexpr float kAgcTarget = 0.25f;
    constexpr float kAgcGate = 0.004f;
    constexpr float kAgcMinGain = 0.25f;
    constexpr float kAgcMaxGain = 8.0f;

    constexpr float kTxDrive = 2.0f;         // into the transmitter's limiter
    constexpr float kRadioOutputGain = 0.85f; // receiver audio: peaks stay under the safety limiter, loudness like ACRE2
    constexpr float kSpeakerGain = 0.75f;    // loudspeaker a little quieter than the headset, like ACRE2's
    const float kFadeSmooth = timeCoefficient(0.035f);
    const float kFrameCrossfade = timeCoefficient(0.002f);
    constexpr float kDigitalQuantSteps = 96.0f;
    constexpr int kDigitalHold = 6; // 48 kHz / 6 = 8 kHz vocoder sample rate
    constexpr float kWarbleHz = 95.0f;

    constexpr int kSmoothBlock = 32;
    const float kCutoffSmooth = 1.0f - std::exp(-static_cast<float>(kSmoothBlock) / (0.05f * kSampleRate));

    constexpr float kHeadRadius = 0.0875f;
    constexpr float kSpeedOfSound = 343.0f;
    constexpr float kButterworthQ1 = 0.5412f;
    constexpr float kButterworthQ2 = 1.3066f;
}

// ---------------------------------------------------------------------------------------------- Rng

Rng::Rng() : Rng(0x9E3779B9u * (g_seedCounter.fetch_add(1) + 1u) ^ 0x6C8E9CF5u) {}

Rng::Rng(const uint32_t seed) : m_state(seed != 0u ? seed : 0x1234567u) {}

uint32_t Rng::next() {
    uint32_t x = m_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    m_state = x;
    return x;
}

float Rng::uniform() {
    return static_cast<float>(next() >> 8) * (1.0f / 16777216.0f);
}

float Rng::bipolar() {
    return uniform() * 2.0f - 1.0f;
}

// ------------------------------------------------------------------------------------------- Biquad

void Biquad::set(const float b0, const float b1, const float b2, const float a0, const float a1, const float a2) {
    m_b0 = b0 / a0;
    m_b1 = b1 / a0;
    m_b2 = b2 / a0;
    m_a1 = a1 / a0;
    m_a2 = a2 / a0;
}

void Biquad::lowPass(float frequency, const float q) {
    frequency = std::min(std::max(frequency, 10.0f), kSampleRate * 0.49f);
    const float w0 = 2.0f * kPi * frequency / kSampleRate;
    const float cosW = std::cos(w0);
    const float alpha = std::sin(w0) / (2.0f * q);
    set((1.0f - cosW) * 0.5f, 1.0f - cosW, (1.0f - cosW) * 0.5f, 1.0f + alpha, -2.0f * cosW, 1.0f - alpha);
}

void Biquad::highPass(float frequency, const float q) {
    frequency = std::min(std::max(frequency, 10.0f), kSampleRate * 0.49f);
    const float w0 = 2.0f * kPi * frequency / kSampleRate;
    const float cosW = std::cos(w0);
    const float alpha = std::sin(w0) / (2.0f * q);
    set((1.0f + cosW) * 0.5f, -(1.0f + cosW), (1.0f + cosW) * 0.5f, 1.0f + alpha, -2.0f * cosW, 1.0f - alpha);
}

void Biquad::peak(float frequency, const float q, const float gainDb) {
    frequency = std::min(std::max(frequency, 10.0f), kSampleRate * 0.49f);
    const float a = std::pow(10.0f, gainDb / 40.0f);
    const float w0 = 2.0f * kPi * frequency / kSampleRate;
    const float cosW = std::cos(w0);
    const float alpha = std::sin(w0) / (2.0f * q);
    set(1.0f + alpha * a, -2.0f * cosW, 1.0f - alpha * a, 1.0f + alpha / a, -2.0f * cosW, 1.0f - alpha / a);
}

void Biquad::reset() {
    m_z1 = 0.0f;
    m_z2 = 0.0f;
}

// ---------------------------------------------------------------------------------------- VoiceBand

void VoiceBand::setup(const float lowCut, const float highCut) {
    m_hp1.highPass(lowCut, kButterworthQ1);
    m_hp2.highPass(lowCut, kButterworthQ2);
    m_lp1.lowPass(highCut, kButterworthQ1);
    m_lp2.lowPass(highCut, kButterworthQ2);
}

void VoiceBand::reset() {
    m_hp1.reset();
    m_hp2.reset();
    m_lp1.reset();
    m_lp2.reset();
}

// ------------------------------------------------------------------------------------------ OnePole

void OnePole::setCutoff(const float frequency) {
    if (frequency >= kSampleRate * 0.5f) {
        m_a = 1.0f;
    } else {
        m_a = 1.0f - std::exp(-2.0f * kPi * std::max(frequency, 1.0f) / kSampleRate);
    }
}

// ---------------------------------------------------------------------------------------- PinkNoise

float PinkNoise::tick(Rng &rng) {
    const float white = rng.bipolar();
    m_b0 = 0.99765f * m_b0 + white * 0.0990460f;
    m_b1 = 0.96300f * m_b1 + white * 0.2965164f;
    m_b2 = 0.57000f * m_b2 + white * 1.0526913f;
    return (m_b0 + m_b1 + m_b2 + white * 0.1848f) * 0.25f;
}

// ---------------------------------------------------------------------------------------------- Agc

void Agc::reset() {
    m_envelope = 0.0f;
    m_gain = 1.0f;
}

float Agc::process(const float x) {
    const float level = std::fabs(x);
    m_envelope += (level - m_envelope) * (level > m_envelope ? kAgcAttack : kAgcRelease);
    if (m_envelope > kAgcGate) {
        const float desired = std::min(kAgcMaxGain, std::max(kAgcMinGain, kAgcTarget / m_envelope));
        m_gain += (desired - m_gain) * kAgcGainSmooth;
    }
    return x * m_gain;
}

float softClip(const float x) {
    const float magnitude = std::fabs(x);
    if (magnitude <= 0.5f) {
        return x;
    }
    const float limited = 0.5f + 0.5f * std::tanh((magnitude - 0.5f) / 0.5f);
    return x < 0.0f ? -limited : limited;
}

float safetyClip(const float x) {
    const float magnitude = std::fabs(x);
    if (magnitude <= 0.9f) {
        return x;
    }
    const float limited = 0.9f + 0.1f * std::tanh((magnitude - 0.9f) / 0.1f);
    return x < 0.0f ? -limited : limited;
}

// --------------------------------------------------------------------------------------- RadioVoice

RadioVoice::RadioVoice() {
    m_txBand.setup(250.0f, 3600.0f);
    m_rxBandAnalog.setup(300.0f, 3000.0f);
    m_rxBandDigital.setup(300.0f, 3400.0f);
    m_speakerHighPass.highPass(450.0f, 0.707f);
    m_speakerResonance.peak(2200.0f, 1.2f, 5.0f);
    m_qualitySmooth.setCutoff(5.0f);
}

void RadioVoice::reset() {
    m_agc.reset();
    m_txBand.reset();
    m_rxBandAnalog.reset();
    m_rxBandDigital.reset();
    m_speakerHighPass.reset();
    m_speakerResonance.reset();
    m_primed = false;
    m_fadeTarget = 0.0f;
    m_fade = 0.0f;
    m_fadeCountdown = 0;
    m_click = 0.0f;
    m_clickCount = 0;
    m_lastGood.fill(0.0f);
    m_framePos = 0;
    m_frameMode = 0;
    m_consecutiveErrors = 0;
    m_lastFrameErrored = false;
    m_weightGood = 1.0f;
    m_weightRepeat = 0.0f;
    m_warblePhase = 0.0f;
    m_hold = 0.0f;
    m_holdCounter = 0;
    m_framesTotal = 0;
    m_framesErrored = 0;
    m_framesMuted = 0;
}

void RadioVoice::process(float *samples, const int count, const float quality, const RadioProfile profile, const bool noise, const bool loudSpeaker) {
    if (profile != m_lastProfile) {
        m_lastProfile = profile;
        m_framePos = 0;
        m_frameMode = 0;
        m_consecutiveErrors = 0;
        m_lastFrameErrored = false;
        m_weightGood = 1.0f;
        m_weightRepeat = 0.0f;
    }
    const float target = clamp01(quality);
    if (!m_primed) {
        m_qualitySmooth.reset(target);
        m_primed = true;
    }
    for (int i = 0; i < count; ++i) {
        // Transmitter: AGC, peak limiter, then the audio filter (so the limiter adds no out-of-band distortion)
        float x = m_agc.process(samples[i]);
        x = m_txBand.process(softClip(x * kTxDrive));
        const float q = m_qualitySmooth.process(target);
        float y = (profile == RadioProfile::digital) ? processDigital(x, q) : processAnalog(x, q, noise);
        if (loudSpeaker) {
            y = m_speakerResonance.process(m_speakerHighPass.process(y)) * kSpeakerGain;
        }
        samples[i] = safetyClip(y * kRadioOutputGain);
    }
}

float RadioVoice::processAnalog(const float x, const float quality, const bool noise) {
    // Fading: a slowly wandering offset, deeper the weaker the signal ("picket fencing" when weak).
    if (--m_fadeCountdown <= 0) {
        m_fadeTarget = m_rng.bipolar();
        m_fadeCountdown = static_cast<int>(kSampleRate * (0.06f + 0.22f * m_rng.uniform()));
    }
    m_fade += (m_fadeTarget - m_fade) * kFadeSmooth;
    const float weakness = 1.0f - quality;
    const float depth = 0.45f * std::pow(weakness, 1.3f);
    const float instant = clamp01(quality + depth * m_fade);

    // FM capture: below threshold the voice sinks into the noise.
    const float s = clamp01((instant - 0.04f) / 0.26f);
    const float voiceGain = s * s * (3.0f - 2.0f * s);
    float y = x * voiceGain;

    if (noise) {
        const float instantWeakness = 1.0f - instant;
        const float hissLevel = 0.55f * instantWeakness * instantWeakness;
        const float hiss = m_pink.tick(m_rng) * 0.7f + m_rng.bipolar() * 0.3f;
        y += hiss * hissLevel;

        // FM threshold clicks
        if (instant < 0.35f) {
            const float r = (0.35f - instant) / 0.35f;
            const float rate = 45.0f * r * r;
            if (m_rng.uniform() < rate / kSampleRate) {
                m_click = (m_rng.uniform() < 0.5f ? -1.0f : 1.0f) * (0.4f + 0.5f * m_rng.uniform());
                ++m_clickCount;
            }
        }
        y += m_click;
        m_click *= 0.93f;
    }
    return m_rxBandAnalog.process(y);
}

void RadioVoice::startDigitalFrame(const float quality) {
    ++m_framesTotal;
    float errorRate = clamp01((0.55f - quality) / 0.45f);
    errorRate = errorRate * std::sqrt(errorRate);
    if (m_lastFrameErrored) {
        errorRate = std::min(1.0f, errorRate * 1.8f); // errors come in bursts
    }
    if (quality < 0.08f) {
        errorRate = 1.0f;
    }
    const bool errored = errorRate > 0.0f && m_rng.uniform() < errorRate;
    if (errored) {
        ++m_framesErrored;
        ++m_consecutiveErrors;
        // Vocoders repeat the last good frame for a couple of frames, then mute.
        m_frameMode = (m_consecutiveErrors <= 2) ? 1 : 2;
        if (m_frameMode == 2) {
            ++m_framesMuted;
        }
    } else {
        m_consecutiveErrors = 0;
        m_frameMode = 0;
    }
    m_lastFrameErrored = errored;
}

float RadioVoice::processDigital(const float x, const float quality) {
    if (m_framePos == 0) {
        startDigitalFrame(quality);
    }

    // Vocoder character: 8 kHz sampling and coarse quantisation. Silence stays silent (no hiss).
    if (m_holdCounter == 0) {
        m_hold = std::round(x * kDigitalQuantSteps) / kDigitalQuantSteps;
    }
    m_holdCounter = (m_holdCounter + 1) % kDigitalHold;
    const float good = m_hold;

    const float goodTarget = (m_frameMode == 0) ? 1.0f : 0.0f;
    const float repeatTarget = (m_frameMode == 1) ? 1.0f : 0.0f;
    m_weightGood += (goodTarget - m_weightGood) * kFrameCrossfade;
    m_weightRepeat += (repeatTarget - m_weightRepeat) * kFrameCrossfade;

    const float warble = 1.0f + 0.6f * std::sin(2.0f * kPi * m_warblePhase);
    m_warblePhase += kWarbleHz / kSampleRate;
    if (m_warblePhase >= 1.0f) {
        m_warblePhase -= 1.0f;
    }
    const float repeated = m_lastGood[m_framePos] * 0.8f * warble;
    if (m_frameMode == 0) {
        m_lastGood[m_framePos] = good;
    }
    const float y = good * m_weightGood + repeated * m_weightRepeat;
    m_framePos = (m_framePos + 1) % kFrameSamples;
    return m_rxBandDigital.process(y);
}

// ---------------------------------------------------------------------------------------- Occlusion

float occlusionCutoff(const float occlusion) {
    // 1 -> 18 kHz (open), 0.5 -> about 2.1 kHz (one wall), 0 -> 250 Hz (heavily blocked)
    return 250.0f * std::pow(72.0f, clamp01(occlusion));
}

void OcclusionFilter::reset() {
    m_lowPass.reset();
    m_cutoff = 20000.0f;
    m_active = false;
}

void OcclusionFilter::process(float *samples, const int count, const float occlusion) {
    const float target = occlusionCutoff(occlusion);
    for (int start = 0; start < count; start += kSmoothBlock) {
        m_cutoff *= std::pow(target / m_cutoff, kCutoffSmooth);
        const bool bypass = (m_cutoff >= 16000.0f) && (target >= 16000.0f);
        m_lowPass.lowPass(std::min(m_cutoff, 20000.0f), 0.6f);
        m_active = !bypass;
        const int end = std::min(count, start + kSmoothBlock);
        for (int i = start; i < end; ++i) {
            const float filtered = m_lowPass.process(samples[i]); // keep the filter state running even when bypassed
            if (!bypass) {
                samples[i] = filtered;
            }
        }
    }
}

// ------------------------------------------------------------------------------------------ Spatial

float spatialCutoff(const float distance, const float talkerFacing, const float listenerFacing) {
    const float behindTalker = (1.0f - std::min(1.0f, std::max(-1.0f, talkerFacing))) * 0.5f;
    const float talker = 16000.0f * std::pow(3000.0f / 16000.0f, behindTalker * std::sqrt(behindTalker));

    const float behindListener = (1.0f - std::min(1.0f, std::max(-1.0f, listenerFacing))) * 0.5f;
    const float listener = 18000.0f * std::pow(7000.0f / 18000.0f, behindListener * behindListener);

    const float air = std::max(2500.0f, 18000.0f / (1.0f + std::max(0.0f, distance) / 40.0f));
    return std::min(talker, std::min(listener, air));
}

float interauralDelay(const float lateral) {
    const float sine = std::min(1.0f, std::max(-1.0f, lateral));
    const float azimuth = std::asin(sine);
    return (kHeadRadius / kSpeedOfSound) * (azimuth + sine);
}

SpatialPost::SpatialPost() {
    reset();
}

void SpatialPost::reset() {
    for (auto &line : m_lines) {
        line.fill(0.0f);
    }
    m_delay.fill(0.0f);
    for (auto &filter : m_lowPass) {
        filter.setCutoff(kSampleRate);
        filter.reset();
    }
    for (auto &filter : m_headShadow) {
        filter.setCutoff(kSampleRate);
        filter.reset();
    }
    m_shadowGain.fill(1.0f);
    m_writePos = 0;
    m_cutoff = 20000.0f;
}

void SpatialPost::process(short *samples, const int frames, const int channels, const float cutoff, const float lateral) {
    if (channels <= 0 || channels > kMaxChannels || samples == nullptr) {
        return;
    }

    std::array<float, kMaxChannels> targetDelay{};
    if (channels == 2) {
        const float delay = std::min(static_cast<float>(kDelayLength - 2), std::fabs(interauralDelay(lateral)) * kSampleRate);
        // Sound from the right reaches the left ear (channel 0) later, and the other way round.
        targetDelay[lateral > 0.0f ? 0 : 1] = delay;
    }
    const float targetCutoff = std::min(20000.0f, std::max(200.0f, cutoff));
    const float sideAmount = channels == 2 ? std::fabs(std::min(1.0f, std::max(-1.0f, lateral))) : 0.0f;
    // Head shadow is deliberately subtle: at 90 degrees the far ear loses about 2 dB
    // overall and upper frequencies are softened, while the near ear remains untouched.
    const int farEar = lateral > 0.0f ? 0 : 1;
    const float shadowGainTarget = 1.0f - 0.20f * sideAmount;
    const float shadowCutoff = 20000.0f - 12500.0f * sideAmount;
    constexpr float shadowGainSmooth = 1.0f - std::exp(-1.0f / (0.020f * kSampleRate));

    for (int start = 0; start < frames; start += kSmoothBlock) {
        m_cutoff *= std::pow(targetCutoff / m_cutoff, kCutoffSmooth);
        const bool bypass = m_cutoff >= 15500.0f && targetCutoff >= 15500.0f;
        for (int c = 0; c < channels; ++c) {
            m_lowPass[c].setCutoff(m_cutoff);
        }
        if (channels == 2) {
            for (auto &filter : m_headShadow) {
                filter.setCutoff(shadowCutoff);
            }
        }
        const int end = std::min(frames, start + kSmoothBlock);
        for (int f = start; f < end; ++f) {
            for (int c = 0; c < channels; ++c) {
                const int index = f * channels + c;
                auto &line = m_lines[c];
                line[m_writePos] = static_cast<float>(samples[index]) / 32768.0f;

                // Glide the delay so moving sources do not click (at most 0.01 samples per sample).
                const float step = std::min(0.01f, std::max(-0.01f, targetDelay[c] - m_delay[c]));
                m_delay[c] += step;
                const float readPos = static_cast<float>(m_writePos) - m_delay[c];
                const float floorPos = std::floor(readPos);
                const float fraction = readPos - floorPos;
                const int i0 = (static_cast<int>(floorPos) + kDelayLength) % kDelayLength;
                const int i1 = (i0 + 1) % kDelayLength;
                const float delayed = line[i0] + (line[i1] - line[i0]) * fraction;

                const float filtered = m_lowPass[c].process(delayed);
                float out = bypass ? delayed : filtered;
                if (channels == 2) {
                    // Run both filters continuously so crossing the listener's centre line does
                    // not expose stale filter state on the newly shadowed ear.
                    const float shadowed = m_headShadow[c].process(out);
                    const float gainTarget = c == farEar ? shadowGainTarget : 1.0f;
                    if (c == farEar && sideAmount > 0.001f) {
                        out = shadowed * m_shadowGain[c];
                    }
                    m_shadowGain[c] += (gainTarget - m_shadowGain[c]) * shadowGainSmooth;
                }
                samples[index] = static_cast<short>(std::lround(std::min(1.0f, std::max(-1.0f, out)) * 32767.0f));
            }
            m_writePos = (m_writePos + 1) % kDelayLength;
        }
    }
}

} // namespace dsp
} // namespace tre
